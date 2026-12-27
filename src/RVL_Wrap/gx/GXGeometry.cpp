/*
 * HD: vertex formats, and the draws of GXBegin. There is no FIFO: the vertices go as floats into a buffer that
 * lives until the frame has been drawn (the inlines of GXVert.h write them), and GXHD_end draws it with GX2.
 */
#include <RVL_Wrap/GXHD.h>

/* bytes of an attribute in the buffer: position, normal, two colours, eight texture coordinates */
static const u8 l_attrSize[12] = {12, 12, 4, 4, 8, 8, 8, 8, 8, 8, 8, 8};
/* fraction bits of a normal, by GXCompType */
static const u8 l_normalFrac[8] = {6, 6, 14, 14, 0, 0, 0, 0};

enum {
    PRIM_POINTS = 1,
    PRIM_LINES = 2,
    PRIM_LINE_STRIP = 3,
    PRIM_TRIANGLES = 4,
    PRIM_TRIANGLE_FAN = 5,
    PRIM_TRIANGLE_STRIP = 6,
    PRIM_QUADS = 0x13,
};

extern "C" {

void GXClearVtxDesc() {
    for (u32 i = 0; i < 26; i++) {
        GXHD_vtxDesc[i] = GX_NONE;
    }
}

void GXSetVtxDesc(GXAttr i_attr, GXAttrType i_type) {
    GXHD_vtxDesc[i_attr] = i_type;
}

void GXSetVtxDescv(const GXVtxDescList* i_list) {
    for (u32 i = 0; i_list[i].attr != GX_VA_NULL; i++) {
        GXSetVtxDesc(i_list[i].attr, i_list[i].type);
    }
}

void GXSetVtxAttrFmt(GXVtxFmt i_fmt, GXAttr i_attr, GXCompCnt i_cnt, GXCompType i_type, u8 i_frac) {
    u32 frac = i_frac;
    if (i_attr == GX_VA_NRM || i_attr == GX_VA_NBT) {
        frac = l_normalFrac[i_type];
    }
    GXHD_vtxCnt[i_fmt][i_attr] = i_cnt;
    GXHD_vtxType[i_fmt][i_attr] = i_type;
    GXHD_vtxFrac[i_fmt][i_attr] = frac;
    GXHD_vtxScale[i_fmt][i_attr] = 1.0f / (f32)(1 << frac);
}

void GXSetVtxAttrFmtv(GXVtxFmt i_fmt, const GXVtxAttrFmtList* i_list) {
    for (u32 i = 0; i_list[i].attr != GX_VA_NULL; i++) {
        GXSetVtxAttrFmt(i_fmt, i_list[i].attr, i_list[i].cnt, i_list[i].type, i_list[i].frac);
    }
}

void GXSetArray(GXAttr i_attr, void* i_array, u8 i_stride) {
    GXHD_array[i_attr] = i_array;
    GXHD_arrayStride[i_attr] = i_stride;
}

void GXBegin(GXPrimitive i_type, GXVtxFmt i_fmt, u16 i_num) {
    GXHD_vertexCount = i_num;
    GXHD_isDrawing = true;
    GXHD_hasVertices = i_num != 0;

    u32 size = 0;
    u32 mask = 0;
    u32 mtxMode = 0;
    for (u32 attr = 0; attr < 26; attr++) {
        if (GXHD_vtxDesc[attr] == GX_NONE) {
            continue;
        }
        mask |= 1 << (31 - attr);
        if (attr == GX_VA_PNMTXIDX) {
            size += 4;
            mtxMode = 10;
        } else if (attr < GX_VA_POS) {
            mtxMode = 20;
        } else if (attr <= GX_VA_TEX7) {
            size += l_attrSize[attr - GX_VA_POS];
        }
    }
    GXHD_vertexSize = size;
    GXHD_attrMask = mask;
    GXHD_mtxMode = mtxMode;

    switch (i_type) {
    case GX_QUADS:
        GXHD_primitive = PRIM_QUADS;
        break;
    case GX_TRIANGLES:
        GXHD_primitive = PRIM_TRIANGLES;
        break;
    case GX_TRIANGLESTRIP:
        GXHD_primitive = PRIM_TRIANGLE_STRIP;
        break;
    case GX_TRIANGLEFAN:
        GXHD_primitive = PRIM_TRIANGLE_FAN;
        break;
    case GX_LINES:
        GXHD_primitive = PRIM_LINES;
        break;
    case GX_LINESTRIP:
        GXHD_primitive = PRIM_LINE_STRIP;
        break;
    case GX_POINTS:
        GXHD_primitive = PRIM_POINTS;
        break;
    default:
        GXHD_hasVertices = false;
        break;
    }

    u32 bufferSize = (size * i_num + 0x1F) & ~0x1F;
    GXHD_vertexBuffer = GXHD_allocFrame(bufferSize, 0x40);
    GXHD_vertexPtr = (f32*)GXHD_vertexBuffer;
    DCZeroRange(GXHD_vertexBuffer, bufferSize);

    GXHD_nowCnt = GXHD_vtxCnt[i_fmt];
    GXHD_nowType = GXHD_vtxType[i_fmt];
    GXHD_attrScale = GXHD_vtxScale[i_fmt];
    GXHD_attrNow = GXHD_attrMask != 0 ? __builtin_clz(GXHD_attrMask) : 32;
}

/* GXEnd */
void GXHD_end() {
    u32 size = GXHD_vertexSize * GXHD_vertexCount;
    if (GXHD_hasVertices) {
        int normal = GXHD_vtxDesc[GX_VA_NRM] != GX_NONE;
        int colors = 0;
        for (u32 i = GX_VA_CLR0; i <= GX_VA_CLR1; i++) {
            colors += GXHD_vtxDesc[i] != GX_NONE;
        }
        int texCoords = 0;
        for (u32 i = GX_VA_TEX0; i <= GX_VA_TEX7; i++) {
            texCoords += GXHD_vtxDesc[i] != GX_NONE;
        }
        GXHD_flushState(normal, colors, texCoords, GXHD_mtxMode, 0);

        if (GXHD_shaderReady) {
            GX2Invalidate(0x41, GXHD_vertexBuffer, size);
            GX2SetAttribBuffer(0, size, GXHD_vertexSize, GXHD_vertexBuffer);
            GX2DrawEx(GXHD_primitive, GXHD_vertexCount, 0, 1);
            GXHD_countDraw(8);
            GXHD_hasVertices = false;
        }
    }
    GXHD_isDrawing = false;
}

static void setTexGenMtx(u32 i_coord, u32 i_mtx) {
    GXHD_store(GXHD_texGen[i_coord].mtx, i_mtx, GXHD_shaderDirty);
}

static void setTexGen(u32 i_coord, u32 i_func, u32 i_src, u32 i_normalize, u32 i_postMtx) {
    GXHD_TexGen& gen = GXHD_texGen[i_coord];
    GXHD_store(gen.func, i_func << 1 | i_normalize, GXHD_shaderDirty);
    GXHD_store(gen.src, i_src, GXHD_shaderDirty);
    GXHD_store(gen.postMtx, i_postMtx, GXHD_shaderDirty);
}

void GXSetTexCoordGen2(GXTexCoordID i_coord, GXTexGenType i_func, GXTexGenSrc i_src, u32 i_mtx, GXBool i_normalize,
                       u32 i_postMtx) {
    setTexGenMtx(i_coord, i_mtx);
    setTexGen(i_coord, i_func, i_src, i_normalize, i_postMtx);
}

void GXSetNumTexGens(u8 i_num) {
    GXHD_store(GXHD_numTexGens, i_num, GXHD_shaderDirty);
}

void GXInvalidateVtxCache() {}
void GXSetLineWidth(u8, GXTexOffset) {}
void GXSetPointSize(u8, GXTexOffset) {}
void GXEnableTexOffsets(GXTexCoordID, GXBool, GXBool) {}

static inline void setPolygonControl() {
    GX2SetPolygonControl(!GXHD_isMirror, GXHD_cullFront, GXHD_cullBack, GXHD_polygonMode, GXHD_polygonModeFront,
                         GXHD_polygonModeBack, GXHD_polygonOffsetFront, GXHD_polygonOffsetBack,
                         GXHD_polygonOffsetPoint);
}

void GXSetCullMode(GXCullMode i_mode) {
    GXHD_cullFront = i_mode & 1;
    GXHD_cullBack = i_mode >> 1 & 1;
    setPolygonControl();
}

void GXSetCoPlanar(GXBool) {}

void GXHD_setPolygonOffsetEnable(BOOL i_front, BOOL i_back) {
    GXHD_polygonOffsetFront = i_front;
    GXHD_polygonOffsetBack = i_back;
    setPolygonControl();
}

}
