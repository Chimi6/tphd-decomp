/*
 * HD: texture objects. They keep what GX was told; GXLoadTexObj looks up the GX2 texture that the layer made
 * from the same picture (or that came with the file, already in GX2's own format).
 */
#include <RVL_Wrap/GXHD.h>

#define TEX(obj) ((GXHD_TexObj*)(obj))

enum { MAGIC_TEXTURE = 0xFAB0000A, MAGIC_PALETTE = 0xFAB0000B };

static inline void initTexObj(GXHD_TexObj* o_tex, u32 i_image, u32 i_width, u32 i_height, u32 i_format, u32 i_wrapS,
                              u32 i_wrapT, u8 i_mipmap) {
    o_tex->magic = MAGIC_TEXTURE;
    o_tex->image = i_image;
    o_tex->size = i_width << 16 | i_height;
    o_tex->format = i_format;
    o_tex->mode = i_wrapS | i_wrapT << 2 | GX_LINEAR << 4 | (i_mipmap ? GX_LIN_MIP_LIN : GX_LINEAR) << 5;
    /* the smallest picture is one pixel */
    o_tex->lod = i_mipmap ? (31 - __builtin_clz(i_width | i_height)) << 12 : 0;
    for (u32 i = 0; i < 2; i++) {
        o_tex->field_0x18[i] = 0;
    }
}

extern "C" {

void GXInitTexObj(GXTexObj* o_tex, void* i_image, u16 i_width, u16 i_height, GXTexFmt i_format,
                  GXTexWrapMode i_wrapS, GXTexWrapMode i_wrapT, u8 i_mipmap) {
    initTexObj(TEX(o_tex), (u32)i_image, i_width, i_height, i_format, i_wrapS, i_wrapT, i_mipmap);
}

void GXInitTexObjCI(GXTexObj* o_tex, void* i_image, u16 i_width, u16 i_height, GXCITexFmt i_format,
                    GXTexWrapMode i_wrapS, GXTexWrapMode i_wrapT, u8 i_mipmap, u32 i_tlut) {
    initTexObj(TEX(o_tex), (u32)i_image | i_tlut, i_width, i_height, i_format, i_wrapS, i_wrapT, i_mipmap);
}

void GXInitTexObjLOD(GXTexObj* o_tex, GXTexFilter i_min, GXTexFilter i_mag, f32 i_minLod, f32 i_maxLod, f32 i_bias,
                     GXBool, GXBool, GXAnisotropy i_aniso) {
    s32 bias = i_bias * 10.0f + (i_bias >= 0.0f ? 0.5f : -0.5f);
    if (bias < -0x80) {
        bias = -0x80;
    } else if (bias > 0x7F) {
        bias = 0x7F;
    }
    TEX(o_tex)->mode = (TEX(o_tex)->mode & 0xFFFC000F) | i_mag << 4 | i_min << 5 | i_aniso << 8 | (bias & 0xFF) << 10;
    u32 max = i_maxLod * 16.0f;
    u32 min = i_minLod * 16.0f;
    TEX(o_tex)->lod = (max & 0xFF) << 8 | (min & 0xFF);
}

void GXLoadTexObj(GXTexObj* i_tex, GXTexMapID i_map) {
    GXHD_texture[i_map] = GXHD_getTexture(i_tex);
    GXHD_texMode[i_map] = TEX(i_tex)->mode;
    GXHD_texSize[i_map] = TEX(i_tex)->size;
}

void GXInitTlutObj(GXTlutObj* o_tlut, void* i_lut, GXTlutFmt i_format, u16 i_num) {
    GXHD_TlutObj* tlut = (GXHD_TlutObj*)o_tlut;
    tlut->magic = MAGIC_PALETTE;
    tlut->lut = i_lut;
    tlut->format = i_format | i_num << 16;
}

void GXLoadTlut(GXTlutObj* i_tlut, u32 i_name) {
    GXHD_tlut[i_name] = i_tlut;
}

}
