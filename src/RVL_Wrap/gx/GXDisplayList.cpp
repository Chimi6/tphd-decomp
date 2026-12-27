/*
 * HD: display lists. One of vertices is drawn as a finished shape. In one of settings (materials) the commands for the
 * GameCube's registers are read one by one and handed to the layer's setters; registers that only make sense together
 * (indirect matrices, fog) are collected and set at the end.
 */
#include <RVL_Wrap/GXHDSystem.h>

extern "C" {

/* what the registers in a list said last */
struct GXHD_ListState {
    /* 0x00 */ u32 mask;  // which bits of the next register change
    /* 0x04 */ int fogShift;
    /* 0x08 */ GXColor fogColor;
    /* 0x0C */ GXFogType fogType;
    /* 0x10 */ u8 isFogChanged;
    /* 0x11 */ u8 indScale[3];
    /* 0x14 */ u8 isIndMtxChanged[3];
    /* 0x18 */ f32 fogA;
    /* 0x1C */ u32 fogB;  // 0x800000 is 1.0
    /* 0x20 */ f32 fogC;
    /* 0x24 */ f32 indMtx[3][2][3];
};

extern GXHD_ListState GXHD_listState;

/* the names of these four are ours; they are not written yet */
void GXHD_readPixelCommand(u32 i_command, GXHD_ListState* io_state);
void GXHD_readVertexCommand(u8 i_register, u32 i_value);
const u8* GXHD_readTransformCommand(u32 i_register, u32 i_num, const u8* i_data);
const u8* GXHD_readPrimitive(u32 i_primitive, u32 i_format, u32 i_num, const u8* i_data);

static inline u32 countAttributes(u32 i_first, u32 i_last) {
    u32 num = 0;
    for (u32 attr = i_first; attr <= i_last; attr++) {
        num += GXHD_vtxDesc[attr] != GX_NONE;
    }
    return num;
}

/* the second buffer holds what each instance has of its own, or the positions of a bent model for each vertex */
void GXHD_drawShape(const GXHD_Shape* i_shape) {
    GXHD_flushState(GXHD_vtxDesc[GX_VA_NRM] != GX_NONE, countAttributes(GX_VA_CLR0, GX_VA_CLR1),
                    countAttributes(GX_VA_TEX0, GX_VA_TEX7), i_shape->mtxMode, i_shape->texMtxMode);
    if (!GXHD_shaderReady) {
        return;
    }
    GX2SetAttribBuffer(0, i_shape->stride * i_shape->vertexNum, i_shape->stride, i_shape->vertices);
    u32 num = GXHD_getInstanceFlags() != 0 ? GXHD_getInstanceNum() : i_shape->vertexNum;
    GX2SetAttribBuffer(1, GXHD_getInstanceStride() * num, GXHD_getInstanceStride(), GXHD_getInstanceArray());
    if (i_shape->indexNum != 0) {
        GX2DrawIndexedEx(4, i_shape->indexNum, 4, i_shape->indices, 0, GXHD_getInstanceNum());
    } else {
        GX2DrawEx(4, i_shape->vertexNum, 0, GXHD_getInstanceNum());
    }
    GXHD_countDraw(8);
}

void GXCallDisplayList(void* i_list, u32 i_size) {
    const u8* p = (const u8*)i_list;
    if (GXHD_isImageKey(p) || (i_size != 0 && (*p & 0x80))) {
        GXHD_Shape* shape = GXHD_getShape(p, i_size);
        if (shape != NULL) {
            GXHD_drawShape(shape);
        }
        return;
    }

    const u8* end = p + i_size;
    while (p < end) {
        u32 command = *p;
        if (command & 0x80) {
            u32 primitive = command & 0xF8;
            switch (primitive) {
            case GX_QUADS:
            case GX_TRIANGLES:
            case GX_TRIANGLESTRIP:
            case GX_TRIANGLEFAN:
            case GX_LINES:
            case GX_LINESTRIP:
            case GX_POINTS:
                break;
            default:
                return;
            }
            p = GXHD_readPrimitive(primitive, command & 7, *(const u16*)(p + 1), p + 3);
            continue;
        }
        switch (command) {
        case GX_NOP:
            p += 1;
            break;
        case GX_LOAD_BP_REG:
            GXHD_readPixelCommand(*(const u32*)(p + 1), &GXHD_listState);
            p += 5;
            break;
        case GX_LOAD_CP_REG:
            GXHD_readVertexCommand(p[1], *(const u32*)(p + 2));
            p += 6;
            break;
        case GX_LOAD_XF_REG:
            p = GXHD_readTransformCommand(*(const u16*)(p + 3), *(const u16*)(p + 1), p + 5);
            break;
        /* the original gives the number and the place of the matrix in the wrong order here */
        case GX_LOAD_INDX_A:
            GXLoadPosMtxIndx(p[4] >> 2, *(const u16*)(p + 1));
            p += 5;
            break;
        case GX_LOAD_INDX_B:
            GXLoadNrmMtxIndx3x3(p[4] / 3, *(const u16*)(p + 1));
            p += 5;
            break;
        case GX_LOAD_INDX_C: {
            u32 target = *(const u16*)(p + 3);
            u32 first = (target & 0xF00) == 0x500 ? GX_PTTEXMTX0 : 0;
            GXLoadTexMtxIndx((target >> 2 & 0x3F) + first, *(const u16*)(p + 1),
                             (target & 0xF000) != 0xB000 ? GX_MTX2x4 : GX_MTX3x4);
            p += 5;
            break;
        }
        case GX_LOAD_INDX_D:
            p += 5;
            break;
        case GX_CMD_CALL_DL:
            GXCallDisplayList(*(void* const*)(p + 1), *(const u32*)(p + 5));
            p += 9;
            break;
        default:
            return;
        }
    }

    GXHD_ListState& state = GXHD_listState;
    for (u32 i = 0; i < 3; i++) {
        if (state.isIndMtxChanged[i]) {
            GXSetIndTexMtx((GXIndTexMtxID)(i + GX_ITM_0), state.indMtx[i], (s8)(state.indScale[i] - 17));
            state.isIndMtxChanged[i] = false;
        }
    }
    if (state.isFogChanged) {
        GXHD_setFog(state.fogType, state.fogA * (f32)(1 << state.fogShift),
                    state.fogB / 8388608.0f * (f32)(1 << (state.fogShift - 1)), state.fogC, state.fogColor);
        state.isFogChanged = false;
    }
}

}
