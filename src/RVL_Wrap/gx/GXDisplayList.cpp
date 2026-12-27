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

/* the bits i_shift and up of a command, i_num of them */
static inline u32 bits(u32 i_command, u32 i_shift, u32 i_num) { return i_command >> i_shift & ((1 << i_num) - 1); }

/* the same for a number with a sign in 11 bits */
static inline s16 signed11(u32 i_command, u32 i_shift) { return (s16)(i_command >> i_shift << 5) >> 5; }

/* the numbers of the hardware in GX's order */
static const u8 l_normalFrac[8] = {6, 6, 14, 14, 0, 0, 0, 0};
static const GXChannelID l_channel[8] = {GX_COLOR0A0,   GX_COLOR1A1,   GX_COLOR_NULL, GX_COLOR_NULL,
                                         GX_COLOR_NULL, GX_ALPHA_BUMP, GX_ALPHA_BUMPN, GX_COLOR_NULL};
static const GXAttnFn l_attnFn[4] = {GX_AF_NONE, GX_AF_SPEC, GX_AF_NONE, GX_AF_SPOT};
static const GXCullMode l_cullMode[4] = {GX_CULL_NONE, GX_CULL_BACK, GX_CULL_FRONT, GX_CULL_ALL};
static const u32 l_texGenSrc[13] = {GX_TG_POS,  GX_TG_NRM,  GX_TG_COLOR0, GX_TG_TANGENT, GX_TG_BINRM, GX_TG_TEX0, GX_TG_TEX1,
                                    GX_TG_TEX2, GX_TG_TEX3, GX_TG_TEX4,   GX_TG_TEX5,    GX_TG_TEX6,  GX_TG_TEX7};

/* one column of an indirect matrix: three registers a matrix, each with two bits of the scale */
static void setIndMtxColumn(u8 i_register, s16 i_value0, s16 i_value1, u32 i_scale) {
    u32 id = i_register / 3;
    u32 column = i_register % 3;
    GXHD_listState.indMtx[id][0][column] = i_value0 * (1.0f / 1024.0f);
    GXHD_listState.indMtx[id][1][column] = i_value1 * (1.0f / 1024.0f);
    GXHD_listState.indScale[id] = (GXHD_listState.indScale[id] & ~(3 << column * 2)) | i_scale << column * 2;
    GXHD_listState.isIndMtxChanged[id] = true;
}

/* the names of the four readers are ours. This one: pixels, textures and stages (BP) */
void GXHD_readPixelCommand(u32 i_command, u32* io_mask) {
    u32 no = i_command >> 24;
    u32 value = i_command & 0xFFFFFF;

    switch (no) {
    case 0x00:
        if (*io_mask & 0x3C00) {
            GXSetNumTevStages(bits(value, 10, 4) + 1);
        }
        if (*io_mask & 0xC000) {
            GXSetCullMode(l_cullMode[bits(value, 14, 2)]);
        }
        if (*io_mask & 0x70000) {
            GXSetNumIndStages(bits(value, 16, 3));
        }
        break;
    case 0x06: case 0x07: case 0x08:
    case 0x09: case 0x0A: case 0x0B:
    case 0x0C: case 0x0D: case 0x0E:
        setIndMtxColumn(no - 0x06, signed11(value, 0), signed11(value, 11), bits(value, 22, 2));
        break;
    case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17:
    case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E: case 0x1F:
        GXSetTevIndirect((GXTevStageID)(no - 0x10), (GXIndTexStageID)bits(value, 0, 2),
                         (GXIndTexFormat)bits(value, 2, 2), (GXIndTexBiasSel)bits(value, 4, 3),
                         (GXIndTexMtxID)bits(value, 9, 4), (GXIndTexWrap)bits(value, 13, 3),
                         (GXIndTexWrap)bits(value, 16, 3), bits(value, 20, 1), bits(value, 19, 1),
                         (GXIndTexAlphaSel)bits(value, 7, 2));
        break;
    case 0x25: case 0x26: {
        u32 stage = (no - 0x25) * 2;
        GXSetIndTexCoordScale((GXIndTexStageID)stage, (GXIndTexScale)bits(value, 0, 4),
                              (GXIndTexScale)bits(value, 4, 4));
        GXSetIndTexCoordScale((GXIndTexStageID)(stage + 1), (GXIndTexScale)bits(value, 8, 4),
                              (GXIndTexScale)bits(value, 12, 4));
        break;
    }
    case 0x27:
        GXSetIndTexOrder(GX_INDTEXSTAGE0, (GXTexCoordID)bits(value, 3, 3), (GXTexMapID)bits(value, 0, 3));
        GXSetIndTexOrder(GX_INDTEXSTAGE1, (GXTexCoordID)bits(value, 9, 3), (GXTexMapID)bits(value, 6, 3));
        GXSetIndTexOrder(GX_INDTEXSTAGE2, (GXTexCoordID)bits(value, 15, 3), (GXTexMapID)bits(value, 12, 3));
        GXSetIndTexOrder(GX_INDTEXSTAGE3, (GXTexCoordID)bits(value, 21, 3), (GXTexMapID)bits(value, 18, 3));
        break;
    case 0x28: case 0x29: case 0x2A: case 0x2B:
    case 0x2C: case 0x2D: case 0x2E: case 0x2F: {
        u32 stage = (no - 0x28) * 2;
        GXSetTevOrder((GXTevStageID)stage, (GXTexCoordID)bits(value, 3, 3),
                      bits(value, 6, 1) ? (GXTexMapID)bits(value, 0, 3) : GX_TEXMAP_NULL,
                      l_channel[bits(value, 7, 3)]);
        GXSetTevOrder((GXTevStageID)(stage + 1), (GXTexCoordID)bits(value, 15, 3),
                      bits(value, 18, 1) ? (GXTexMapID)bits(value, 12, 3) : GX_TEXMAP_NULL,
                      l_channel[bits(value, 19, 3)]);
        break;
    }
    case 0x40:
        GXSetZMode(bits(value, 0, 1), (GXCompare)bits(value, 1, 3), bits(value, 4, 1));
        break;
    case 0x41:
        if (*io_mask & 0x8) {
            GXSetColorUpdate(bits(value, 3, 1));
        }
        if (*io_mask & 0x10) {
            GXSetAlphaUpdate(bits(value, 4, 1));
        }
        if (*io_mask & 0xFFE3) {
            GXBlendMode mode;
            if (bits(value, 0, 1)) {
                mode = bits(value, 11, 1) ? GX_BM_SUBTRACT : GX_BM_BLEND;
            } else {
                mode = bits(value, 1, 1) ? GX_BM_LOGIC : GX_BM_NONE;
            }
            GXSetBlendMode(mode, (GXBlendFactor)bits(value, 8, 3), (GXBlendFactor)bits(value, 5, 3),
                           (GXLogicOp)bits(value, 12, 4));
        }
        break;
    case 0x42:
        GXSetDstAlpha(bits(value, 8, 1), value);
        break;
    /* registers that the GameCube does not have: the number of a texture */
    case 0x9C: case 0x9D: case 0x9E: case 0x9F:
    case 0xBC: case 0xBD: case 0xBE: case 0xBF: {
        u32 bit = no - 0x9C;
        u32 map = (bit | bit >> 3) & 7;
        GXHD_texture[map] = GXHD_getTextureByNo(value);
        GXHD_texMode[map] = GXHD_getTextureMode(value);
        GXHD_texSize[map] = GXHD_getTextureSize(value);
        break;
    }
    case 0xC0: case 0xC2: case 0xC4: case 0xC6: case 0xC8: case 0xCA: case 0xCC: case 0xCE:
    case 0xD0: case 0xD2: case 0xD4: case 0xD6: case 0xD8: case 0xDA: case 0xDC: case 0xDE: {
        GXTevStageID stage = (GXTevStageID)((no - 0xC0) / 2);
        GXSetTevColorIn(stage, (GXTevColorArg)bits(value, 12, 4), (GXTevColorArg)bits(value, 8, 4),
                        (GXTevColorArg)bits(value, 4, 4), (GXTevColorArg)bits(value, 0, 4));
        /* this bias means a comparison: the scale is a part of the operation then */
        if (bits(value, 16, 2) == 3) {
            GXSetTevColorOp(stage, (GXTevOp)(bits(value, 18, 1) | 8 | bits(value, 20, 2) << 1), GX_TB_ZERO,
                            GX_CS_SCALE_1, bits(value, 19, 1), (GXTevRegID)bits(value, 22, 2));
        } else {
            GXSetTevColorOp(stage, (GXTevOp)bits(value, 18, 1), (GXTevBias)bits(value, 16, 2),
                            (GXTevScale)bits(value, 20, 2), bits(value, 19, 1), (GXTevRegID)bits(value, 22, 2));
        }
        break;
    }
    case 0xC1: case 0xC3: case 0xC5: case 0xC7: case 0xC9: case 0xCB: case 0xCD: case 0xCF:
    case 0xD1: case 0xD3: case 0xD5: case 0xD7: case 0xD9: case 0xDB: case 0xDD: case 0xDF: {
        GXTevStageID stage = (GXTevStageID)((no - 0xC1) / 2);
        GXSetTevSwapMode(stage, (GXTevSwapSel)bits(value, 0, 2), (GXTevSwapSel)bits(value, 2, 2));
        GXSetTevAlphaIn(stage, (GXTevAlphaArg)bits(value, 13, 3), (GXTevAlphaArg)bits(value, 10, 3),
                        (GXTevAlphaArg)bits(value, 7, 3), (GXTevAlphaArg)bits(value, 4, 3));
        if (bits(value, 16, 2) == 3) {
            GXSetTevAlphaOp(stage, (GXTevOp)(bits(value, 18, 1) | 8 | bits(value, 20, 2) << 1), GX_TB_ZERO,
                            GX_CS_SCALE_1, bits(value, 19, 1), (GXTevRegID)bits(value, 22, 2));
        } else {
            GXSetTevAlphaOp(stage, (GXTevOp)bits(value, 18, 1), (GXTevBias)bits(value, 16, 2),
                            (GXTevScale)bits(value, 20, 2), bits(value, 19, 1), (GXTevRegID)bits(value, 22, 2));
        }
        break;
    }
    /* the colours of the stages: red and alpha, then blue and green */
    case 0xE0: case 0xE2: case 0xE4: case 0xE6: {
        f32* color = bits(value, 23, 1) ? GXHD_tevKColor[(no - 0xE0) / 2] : GXHD_tevColor[(no - 0xE0) / 2];
        color[3] = signed11(value, 12) * (1.0f / 255.0f);
        color[0] = signed11(value, 0) * (1.0f / 255.0f);
        break;
    }
    case 0xE1: case 0xE3: case 0xE5: case 0xE7: {
        f32* color = bits(value, 23, 1) ? GXHD_tevKColor[(no - 0xE1) / 2] : GXHD_tevColor[(no - 0xE1) / 2];
        color[2] = signed11(value, 0) * (1.0f / 255.0f);
        color[1] = signed11(value, 12) * (1.0f / 255.0f);
        break;
    }
    /* the fog; its two decimal numbers have lost their last 12 bits */
    case 0xEE:
        *(u32*)&GXHD_listState.fogA = value << 12;
        GXHD_listState.isFogChanged = true;
        break;
    case 0xEF:
        GXHD_listState.fogB = value;
        GXHD_listState.isFogChanged = true;
        break;
    case 0xF0:
        GXHD_listState.fogShift = value;
        GXHD_listState.isFogChanged = true;
        break;
    case 0xF1:
        *(u32*)&GXHD_listState.fogC = value << 12;
        GXHD_listState.fogType = (GXFogType)(bits(value, 20, 1) << 3 | bits(value, 21, 3));
        GXHD_listState.isFogChanged = true;
        break;
    case 0xF2:
        *(u32*)&GXHD_listState.fogColor = value << 8;
        GXHD_listState.isFogChanged = true;
        break;
    case 0xF3:
        GXSetAlphaCompare((GXCompare)bits(value, 16, 3), value, (GXAlphaOp)bits(value, 22, 2),
                          (GXCompare)bits(value, 19, 3), value >> 8);
        break;
    /* half of a swap table, and the constants that two stages use */
    case 0xF6: case 0xF7: case 0xF8: case 0xF9:
    case 0xFA: case 0xFB: case 0xFC: case 0xFD: {
        u32 half = no - 0xF6;
        if (*io_mask & 0xF) {
            const u8* table = GXHD_swapTable[half / 2];
            GXTevColorChan first = (GXTevColorChan)bits(value, 0, 2);
            GXTevColorChan second = (GXTevColorChan)bits(value, 2, 2);
            if (half & 1) {
                GXSetTevSwapModeTable((GXTevSwapSel)(half / 2), (GXTevColorChan)table[0], (GXTevColorChan)table[1],
                                      first, second);
            } else {
                GXSetTevSwapModeTable((GXTevSwapSel)(half / 2), first, second, (GXTevColorChan)table[2],
                                      (GXTevColorChan)table[3]);
            }
        }
        if (*io_mask & 0x1F0) {
            GXSetTevKColorSel((GXTevStageID)(half * 2), (GXTevKColorSel)bits(value, 4, 5));
        }
        if (*io_mask & 0x3E00) {
            GXSetTevKAlphaSel((GXTevStageID)(half * 2), (GXTevKAlphaSel)bits(value, 9, 5));
        }
        if (*io_mask & 0x7C000) {
            GXSetTevKColorSel((GXTevStageID)(half * 2 + 1), (GXTevKColorSel)bits(value, 14, 5));
        }
        if (*io_mask & 0xF80000) {
            GXSetTevKAlphaSel((GXTevStageID)(half * 2 + 1), (GXTevKAlphaSel)bits(value, 19, 5));
        }
        break;
    }
    case 0xFE:
        *io_mask = value;
        return;
    }
    *io_mask = 0xFFFFFF;
}

static inline void setVertexFormat(u32 i_format, u32 i_attr, u32 i_cnt, u32 i_type, u32 i_frac) {
    GXHD_vtxCnt[i_format][i_attr] = i_cnt;
    GXHD_vtxType[i_format][i_attr] = i_type;
    GXHD_vtxFrac[i_format][i_attr] = i_frac;
    GXHD_vtxScale[i_format][i_attr] = 1.0f / (f32)(1 << i_frac);
}

/* what a vertex holds, its formats and arrays (CP) */
void GXHD_readVertexCommand(u8 i_register, u32 i_value) {
    switch (i_register) {
    case 0x30:
        GXSetCurrentMtx(bits(i_value, 0, 6));
        GXHD_setTexCoordMtx(0, bits(i_value, 6, 6));
        GXHD_setTexCoordMtx(1, bits(i_value, 12, 6));
        GXHD_setTexCoordMtx(2, bits(i_value, 18, 6));
        GXHD_setTexCoordMtx(3, bits(i_value, 24, 6));
        break;
    case 0x40:
        GXHD_setTexCoordMtx(4, bits(i_value, 0, 6));
        GXHD_setTexCoordMtx(5, bits(i_value, 6, 6));
        GXHD_setTexCoordMtx(6, bits(i_value, 12, 6));
        GXHD_setTexCoordMtx(7, bits(i_value, 18, 6));
        break;
    case 0x50:
        GXHD_vtxDesc[GX_VA_PNMTXIDX] = bits(i_value, 0, 1);
        GXHD_vtxDesc[GX_VA_TEX0MTXIDX] = bits(i_value, 1, 1);
        GXHD_vtxDesc[GX_VA_TEX1MTXIDX] = bits(i_value, 2, 1);
        GXHD_vtxDesc[GX_VA_TEX2MTXIDX] = bits(i_value, 3, 1);
        GXHD_vtxDesc[GX_VA_TEX3MTXIDX] = bits(i_value, 4, 1);
        GXHD_vtxDesc[GX_VA_TEX4MTXIDX] = bits(i_value, 5, 1);
        GXHD_vtxDesc[GX_VA_TEX5MTXIDX] = bits(i_value, 6, 1);
        GXHD_vtxDesc[GX_VA_TEX6MTXIDX] = bits(i_value, 7, 1);
        GXHD_vtxDesc[GX_VA_TEX7MTXIDX] = bits(i_value, 8, 1);
        GXHD_vtxDesc[GX_VA_POS] = bits(i_value, 9, 2);
        GXHD_vtxDesc[GX_VA_NRM] = bits(i_value, 11, 2);
        GXHD_vtxDesc[GX_VA_CLR0] = bits(i_value, 13, 2);
        GXHD_vtxDesc[GX_VA_CLR1] = bits(i_value, 15, 2);
        break;
    case 0x60:
        GXHD_vtxDesc[GX_VA_TEX0] = bits(i_value, 0, 2);
        GXHD_vtxDesc[GX_VA_TEX1] = bits(i_value, 2, 2);
        GXHD_vtxDesc[GX_VA_TEX2] = bits(i_value, 4, 2);
        GXHD_vtxDesc[GX_VA_TEX3] = bits(i_value, 6, 2);
        GXHD_vtxDesc[GX_VA_TEX4] = bits(i_value, 8, 2);
        GXHD_vtxDesc[GX_VA_TEX5] = bits(i_value, 10, 2);
        GXHD_vtxDesc[GX_VA_TEX6] = bits(i_value, 12, 2);
        GXHD_vtxDesc[GX_VA_TEX7] = bits(i_value, 14, 2);
        break;
    case 0x70: case 0x71: case 0x72: case 0x73: case 0x74: case 0x75: case 0x76: case 0x77: {
        u32 format = i_register - 0x70;
        u32 normalType = bits(i_value, 10, 3);
        setVertexFormat(format, GX_VA_POS, bits(i_value, 0, 1), bits(i_value, 1, 3), bits(i_value, 4, 5));
        setVertexFormat(format, GX_VA_NRM, bits(i_value, 9, 1), normalType, l_normalFrac[normalType]);
        setVertexFormat(format, GX_VA_CLR0, bits(i_value, 13, 1), bits(i_value, 14, 3), 0);
        setVertexFormat(format, GX_VA_CLR1, bits(i_value, 17, 1), bits(i_value, 18, 3), 0);
        setVertexFormat(format, GX_VA_TEX0, bits(i_value, 21, 1), bits(i_value, 22, 3), bits(i_value, 25, 5));
        break;
    }
    case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85: case 0x86: case 0x87: {
        u32 format = i_register - 0x80;
        setVertexFormat(format, GX_VA_TEX1, bits(i_value, 0, 1), bits(i_value, 1, 3), bits(i_value, 4, 5));
        setVertexFormat(format, GX_VA_TEX2, bits(i_value, 9, 1), bits(i_value, 10, 3), bits(i_value, 13, 5));
        setVertexFormat(format, GX_VA_TEX3, bits(i_value, 18, 1), bits(i_value, 19, 3), bits(i_value, 22, 5));
        /* its fraction comes with the next register */
        GXHD_vtxCnt[format][GX_VA_TEX4] = bits(i_value, 27, 1);
        GXHD_vtxType[format][GX_VA_TEX4] = bits(i_value, 28, 3);
        break;
    }
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x96: case 0x97: {
        u32 format = i_register - 0x90;
        GXHD_vtxFrac[format][GX_VA_TEX4] = bits(i_value, 0, 5);
        GXHD_vtxScale[format][GX_VA_TEX4] = 1.0f / (f32)(1 << bits(i_value, 0, 5));
        setVertexFormat(format, GX_VA_TEX5, bits(i_value, 5, 1), bits(i_value, 6, 3), bits(i_value, 9, 5));
        setVertexFormat(format, GX_VA_TEX6, bits(i_value, 14, 1), bits(i_value, 15, 3), bits(i_value, 18, 5));
        setVertexFormat(format, GX_VA_TEX7, bits(i_value, 23, 1), bits(i_value, 24, 3), bits(i_value, 27, 5));
        break;
    }
    case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5: case 0xA6: case 0xA7:
    case 0xA8: case 0xA9: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xAE: case 0xAF:
        GXHD_array[i_register - 0xA0 + GX_VA_POS] = (const void*)i_value;
        break;
    case 0xB0: case 0xB1: case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: case 0xB7:
    case 0xB8: case 0xB9: case 0xBA: case 0xBB: case 0xBC: case 0xBD: case 0xBE: case 0xBF:
        GXHD_arrayStride[i_register - 0xB0 + GX_VA_POS] = i_value;
        break;
    }
}

/* the kind and the source of a texture coordinate; its matrix is kept */
static void setTexGen(u32 i_coord, u32 i_value) {
    u32 type;
    u32 src;
    switch (bits(i_value, 4, 3)) {
    case 0:
        type = bits(i_value, 1, 1) ? GX_TG_MTX3x4 : GX_TG_MTX2x4;
        src = l_texGenSrc[bits(i_value, 7, 5)];
        break;
    case 1:
        type = bits(i_value, 15, 3) + GX_TG_BUMP0;
        src = bits(i_value, 12, 3) + GX_TG_TEXCOORD0;
        break;
    case 2:
        type = GX_TG_SRTG;
        src = GX_TG_COLOR0;
        break;
    case 3:
        type = GX_TG_SRTG;
        src = GX_TG_COLOR1;
        break;
    default:
        type = GX_TG_MTX2x4;
        src = l_texGenSrc[bits(i_value, 7, 5)];
        break;
    }
    GXHD_TexGen& gen = GXHD_texGen[i_coord];
    gen.src = src;
    gen.func = (gen.func & 1) | type << 1;
    GXHD_shaderDirty |= 1;
}

/* matrices, lights, channels and texture coordinates (XF). i_num is one less than the number of words */
const u8* GXHD_readTransformCommand(u32 i_register, int i_num, const u8* i_data) {
    const u32* words = (const u32*)i_data;
    if ((i_register & 0xF000) == 0) {
        switch (i_register & 0xF00) {
        case 0x000:
            if (i_register < GX_TEXMTX0 * 4) {
                GXLoadPosMtxImm((const f32(*)[4])i_data, i_register >> 2 & 0x3F);
            } else {
                GXLoadTexMtxImm((const f32(*)[4])i_data, i_register >> 2 & 0x3F, i_num != 11 ? GX_MTX2x4 : GX_MTX3x4);
            }
            break;
        case 0x400:
            GXLoadNrmMtxImm3x3((const f32(*)[3])i_data, (i_register & 0xFF) / 3);
            break;
        case 0x500:
            GXLoadTexMtxImm((const f32(*)[4])i_data, (i_register >> 2 & 0x3F) + GX_PTTEXMTX0,
                            i_num != 11 ? GX_MTX2x4 : GX_MTX3x4);
            break;
        case 0x600:
            for (int i = 0; i <= i_num; i++) {
                u16 target = i_register + i;
                ((u32*)&GXHD_light[(target - 0x600) >> 4])[target & 0xF] = words[i];
            }
            break;
        }
        return i_data + (i_num + 1) * 4;
    }

    switch (i_register) {
    case 0x1009:
        GXSetNumChans(words[0]);
        break;
    case 0x100A: case 0x100B:
        for (int i = 0; i <= i_num; i++) {
            GXSetChanAmbColor((GXChannelID)((i_register & 1) + i + GX_COLOR0A0), ((const GXColor*)words)[i]);
        }
        break;
    case 0x100C: case 0x100D:
        for (int i = 0; i <= i_num; i++) {
            GXSetChanMatColor((GXChannelID)((i_register & 1) + i + GX_COLOR0A0), ((const GXColor*)words)[i]);
        }
        break;
    case 0x100E: case 0x100F: case 0x1010: case 0x1011:
        for (int i = 0; i <= i_num; i++) {
            u32 value = words[i];
            GXSetChanCtrl((GXChannelID)(i_register - 0x100E + i), bits(value, 1, 1), (GXColorSrc)bits(value, 6, 1),
                          (GXColorSrc)bits(value, 0, 1), bits(value, 2, 4) | bits(value, 11, 4) << 4,
                          (GXDiffuseFn)bits(value, 7, 2), l_attnFn[bits(value, 9, 2)]);
        }
        break;
    case 0x1020:
        GXSetProjectionv((const f32*)i_data);
        break;
    case 0x103F:
        GXSetNumTexGens(words[0]);
        break;
    case 0x1040: case 0x1041: case 0x1042: case 0x1043: case 0x1044: case 0x1045: case 0x1046: case 0x1047:
        for (int i = 0; i <= i_num; i++) {
            setTexGen(i_register - 0x1040 + i, words[i]);
        }
        break;
    case 0x1050: case 0x1051: case 0x1052: case 0x1053: case 0x1054: case 0x1055: case 0x1056: case 0x1057:
        for (int i = 0; i <= i_num; i++) {
            GXHD_TexGen& gen = GXHD_texGen[i_register - 0x1050 + i];
            gen.postMtx = bits(words[i], 0, 8) + GX_PTTEXMTX0;
            gen.func = (gen.func & ~1) | bits(words[i], 8, 1);
            GXHD_shaderDirty |= 1;
        }
        break;
    }
    return i_data + (i_num + 1) * 4;
}

/* a list of settings can hold vertices in between: they are drawn like the game's own */
const u8* GXHD_readPrimitive(GXPrimitive i_primitive, GXVtxFmt i_format, u16 i_num, const u8* i_data) {
    const u8* p = i_data;
    GXBegin(i_primitive, i_format, i_num);
    for (int i = 0; i < i_num; i++) {
        for (int attr = GX_VA_PNMTXIDX; attr <= GX_VA_TEX7MTXIDX; attr++) {
            if (GXHD_vtxDesc[attr] != GX_NONE) {
                GXHD_matrixIndex(*p);
                p += 1;
            }
        }

        const s8* bytes = (const s8*)p;
        const u16* halves = (const u16*)p;
        const s16* shorts = (const s16*)p;
        const f32* floats = (const f32*)p;
        if (GXHD_vtxDesc[GX_VA_POS] == GX_INDEX16) {
            GXPosition1x16(halves[0]);
            p += 2;
        } else if (GXHD_vtxDesc[GX_VA_POS] == GX_INDEX8) {
            GXPosition1x8(p[0]);
            p += 1;
        } else if (GXHD_vtxDesc[GX_VA_POS] != GX_NONE) {
            if (GXHD_vtxCnt[i_format][GX_VA_POS] == GX_POS_XYZ) {
                switch (GXHD_vtxType[i_format][GX_VA_POS]) {
                case GX_U8:
                    GXPosition3u8(p[0], p[1], p[2]);
                    p += 3;
                    break;
                case GX_S8:
                    GXPosition3s8(bytes[0], bytes[1], bytes[2]);
                    p += 3;
                    break;
                case GX_U16:
                    GXPosition3u16(halves[0], halves[1], halves[2]);
                    p += 6;
                    break;
                case GX_S16:
                    GXPosition3s16(shorts[0], shorts[1], shorts[2]);
                    p += 6;
                    break;
                case GX_F32:
                    GXPosition3f32(floats[0], floats[1], floats[2]);
                    p += 12;
                    break;
                }
            } else {
                switch (GXHD_vtxType[i_format][GX_VA_POS]) {
                case GX_U8:
                    GXPosition2u8(p[0], p[1]);
                    p += 2;
                    break;
                case GX_S8:
                    GXPosition2s8(bytes[0], bytes[1]);
                    p += 2;
                    break;
                case GX_U16:
                    GXPosition2u16(halves[0], halves[1]);
                    p += 4;
                    break;
                case GX_S16:
                    GXPosition2s16(shorts[0], shorts[1]);
                    p += 4;
                    break;
                case GX_F32:
                    GXPosition2f32(floats[0], floats[1]);
                    p += 8;
                    break;
                }
            }
        }

        bytes = (const s8*)p;
        halves = (const u16*)p;
        shorts = (const s16*)p;
        floats = (const f32*)p;
        if (GXHD_vtxDesc[GX_VA_NRM] == GX_INDEX16) {
            GXNormal1x16(halves[0]);
            p += 2;
        } else if (GXHD_vtxDesc[GX_VA_NRM] == GX_INDEX8) {
            GXNormal1x8(p[0]);
            p += 1;
        } else if (GXHD_vtxDesc[GX_VA_NRM] != GX_NONE) {
            switch (GXHD_vtxType[i_format][GX_VA_NRM]) {
            case GX_S8:
                GXNormal3s8(bytes[0], bytes[1], bytes[2]);
                p += 3;
                break;
            case GX_S16:
                GXNormal3s16(shorts[0], shorts[1], shorts[2]);
                p += 6;
                break;
            case GX_F32:
                GXNormal3f32(floats[0], floats[1], floats[2]);
                p += 12;
                break;
            }
        }

        for (int attr = GX_VA_CLR0; attr <= GX_VA_CLR1; attr++) {
            if (GXHD_vtxDesc[attr] == GX_INDEX16) {
                GXColor1x16(*(const u16*)p);
                p += 2;
            } else if (GXHD_vtxDesc[attr] == GX_INDEX8) {
                GXColor1x8(*p);
                p += 1;
            } else if (GXHD_vtxDesc[attr] != GX_NONE) {
                switch (GXHD_vtxType[i_format][attr]) {
                /* colours of 16 bits are left out */
                case GX_RGB565:
                case GX_RGBA4:
                    p += 2;
                    break;
                case GX_RGB8:
                case GX_RGBA6:
                    GXColor4u8(p[0], p[1], p[2], 0xFF);
                    p += 3;
                    break;
                case GX_RGBX8:
                case GX_RGBA8:
                    GXColor1u32(*(const u32*)p);
                    p += 4;
                    break;
                }
            }
        }

        for (int attr = GX_VA_TEX0; attr <= GX_VA_TEX7; attr++) {
            bytes = (const s8*)p;
            halves = (const u16*)p;
            shorts = (const s16*)p;
            floats = (const f32*)p;
            if (GXHD_vtxDesc[attr] == GX_INDEX16) {
                GXTexCoord1x16(halves[0]);
                p += 2;
            } else if (GXHD_vtxDesc[attr] == GX_INDEX8) {
                GXTexCoord1x8(p[0]);
                p += 1;
            } else if (GXHD_vtxDesc[attr] != GX_NONE) {
                if (GXHD_vtxCnt[i_format][attr] == GX_TEX_ST) {
                    switch (GXHD_vtxType[i_format][attr]) {
                    case GX_U8:
                        GXTexCoord2u8(p[0], p[1]);
                        p += 2;
                        break;
                    case GX_S8:
                        GXTexCoord2s8(bytes[0], bytes[1]);
                        p += 2;
                        break;
                    case GX_U16:
                        GXTexCoord2u16(halves[0], halves[1]);
                        p += 4;
                        break;
                    case GX_S16:
                        GXTexCoord2s16(shorts[0], shorts[1]);
                        p += 4;
                        break;
                    case GX_F32:
                        GXTexCoord2f32(floats[0], floats[1]);
                        p += 8;
                        break;
                    }
                } else {
                    /* one coordinate: the other one is 0 */
                    f32 scale = GXHD_attrScale[GXHD_attrNow];
                    switch (GXHD_vtxType[i_format][attr]) {
                    case GX_U8:
                        GXHD_write2(scale * p[0], 0.0f);
                        p += 1;
                        break;
                    case GX_S8:
                        GXHD_write2(scale * bytes[0], 0.0f);
                        p += 1;
                        break;
                    case GX_U16:
                        GXHD_write2(scale * halves[0], 0.0f);
                        p += 2;
                        break;
                    case GX_S16:
                        GXHD_write2(scale * shorts[0], 0.0f);
                        p += 2;
                        break;
                    case GX_F32:
                        GXHD_write2(floats[0], 0.0f);
                        p += 4;
                        break;
                    }
                }
            }
        }
    }
    GXHD_end();
    return p;
}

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
            p = GXHD_readPrimitive((GXPrimitive)primitive, (GXVtxFmt)(command & 7), *(const u16*)(p + 1), p + 3);
            continue;
        }
        switch (command) {
        case GX_NOP:
            p += 1;
            break;
        case GX_LOAD_BP_REG:
            GXHD_readPixelCommand(*(const u32*)(p + 1), &GXHD_listState.mask);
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
