/*
 * HD: vertices given by their number in an array. The layer reads the array itself and writes floats, like the
 * inlines of GXVert.h do. Matrix numbers are only taken for the position.
 */
#include <RVL_Wrap/GXHD.h>

template <typename T>
static inline const T* getElement(u32 i_attr, u16 i_index) {
    return (const T*)((const u8*)GXHD_array[i_attr] + i_index * GXHD_arrayStride[i_attr]);
}

template <typename T>
static inline void writePosition(u16 i_index, bool i_isFlat) {
    const T* p = getElement<T>(GX_VA_POS, i_index);
    f32 scale = GXHD_attrScale[GXHD_attrNow];
    GXHD_write3(scale * p[0], scale * p[1], i_isFlat ? 0.0f : scale * p[2]);
}

template <typename T>
static inline void writeNormal(u16 i_index) {
    const T* p = getElement<T>(GX_VA_NRM, i_index);
    f32 scale = GXHD_attrScale[GXHD_attrNow];
    GXHD_write3(scale * p[0], scale * p[1], scale * p[2]);
}

template <typename T>
static inline void writeTexCoord(u16 i_index, bool i_isOne) {
    const T* p = getElement<T>(GXHD_attrNow, i_index);
    f32 scale = GXHD_attrScale[GXHD_attrNow];
    GXHD_write2(scale * p[0], i_isOne ? 0.0f : scale * p[1]);
}

/* 4, 5 and 6 bits become 8 with the usual rounding */
static inline u32 expand5(u32 i_value) { return (i_value * 527 + 23) >> 6; }
static inline u32 expand6(u32 i_value) { return (i_value * 259 + 33) >> 6; }
static inline u32 expand4(u32 i_value) { return i_value * 0x11; }

extern "C" {

void GXPosition1x16(const u16 i_index) {
    bool isFlat = GXHD_nowCnt[GX_VA_POS] != GX_POS_XYZ;
    switch (GXHD_nowType[GX_VA_POS]) {
    case GX_U8:
        writePosition<u8>(i_index, isFlat);
        break;
    case GX_S8:
        writePosition<s8>(i_index, isFlat);
        break;
    case GX_U16:
        writePosition<u16>(i_index, isFlat);
        break;
    case GX_S16:
        writePosition<s16>(i_index, isFlat);
        break;
    case GX_F32: {
        const f32* p = getElement<f32>(GX_VA_POS, i_index);
        GXHD_write3(p[0], p[1], isFlat ? 0.0f : p[2]);
        break;
    }
    }
}

void GXPosition1x8(const u8 i_index) { GXPosition1x16(i_index); }

void GXNormal1x16(const u16 i_index) {
    switch (GXHD_nowType[GX_VA_NRM]) {
    case GX_S8:
        writeNormal<s8>(i_index);
        break;
    case GX_S16:
        writeNormal<s16>(i_index);
        break;
    case GX_F32: {
        const f32* p = getElement<f32>(GX_VA_NRM, i_index);
        GXHD_write3(p[0], p[1], p[2]);
        break;
    }
    }
}

void GXNormal1x8(const u8 i_index) { GXNormal1x16(i_index); }

void GXColor1x16(const u16 i_index) {
    const u8* p = getElement<u8>(GXHD_attrNow, i_index);
    switch (GXHD_nowType[GXHD_attrNow]) {
    case GX_RGB565: {
        u32 color = *(const u16*)p;
        GXHD_writeColor(expand5(color >> 11) << 24 | expand6(color >> 5 & 0x3F) << 16 | expand5(color & 0x1F) << 8 |
                        0xFF);
        break;
    }
    case GX_RGB8:
    case GX_RGBX8:
        /* really the first byte three times: the game has no such colours */
        GXHD_writeColor(p[0] << 24 | p[0] << 16 | p[0] << 8 | 0xFF);
        break;
    case GX_RGBA4: {
        u32 color = *(const u16*)p;
        GXHD_writeColor(expand4(color >> 12) << 24 | expand4(color >> 8 & 0xF) << 16 | expand4(color >> 4 & 0xF) << 8 |
                        expand4(color & 0xF));
        break;
    }
    case GX_RGBA6:
        /* the game has none */
        GXHD_writeColor(0xFFFFFFFF);
        break;
    case GX_RGBA8:
        GXHD_writeColor(*(const u32*)p);
        break;
    }
}

void GXColor1x8(const u8 i_index) { GXColor1x16(i_index); }

void GXTexCoord1x16(const u16 i_index) {
    bool isOne = GXHD_nowCnt[GXHD_attrNow] != GX_TEX_ST;
    switch (GXHD_nowType[GXHD_attrNow]) {
    case GX_U8:
        writeTexCoord<u8>(i_index, isOne);
        break;
    case GX_S8:
        writeTexCoord<s8>(i_index, isOne);
        break;
    case GX_U16:
        writeTexCoord<u16>(i_index, isOne);
        break;
    case GX_S16:
        writeTexCoord<s16>(i_index, isOne);
        break;
    case GX_F32: {
        const f32* p = getElement<f32>(GXHD_attrNow, i_index);
        GXHD_write2(p[0], isOne ? 0.0f : p[1]);
        break;
    }
    }
}

void GXTexCoord1x8(const u8 i_index) { GXTexCoord1x16(i_index); }

/* the number of the matrix instead of the place of its first row; the numbers of texture matrices are left out */
void GXHD_matrixIndex(u8 i_id) {
    if (GXHD_attrNow == GX_VA_PNMTXIDX) {
        GXHD_writeColor(i_id / 3);
    } else {
        GXHD_nextAttr();
    }
}

}
