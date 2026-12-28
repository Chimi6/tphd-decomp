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

extern "C" u32 GXHD_getImageSize(u32 i_width, u32 i_height, u32 i_bits, u32 i_blockWidth, u32 i_blockHeight);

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

/* a picture is never smaller than one block */
u32 GXHD_getImageSize(u32 i_width, u32 i_height, u32 i_bits, u32 i_blockWidth, u32 i_blockHeight) {
    if (i_width < i_blockWidth) {
        i_width = i_blockWidth;
    }
    if (i_height < i_blockHeight) {
        i_height = i_blockHeight;
    }
    return (i_width * i_bits >> 3) * i_height;
}

u32 GXGetTexBufferSize(u16 i_width, u16 i_height, u32 i_format, u8 i_mipmap, u8 i_maxLod) {
    u32 width = i_width;
    u32 height = i_height;
    u32 bits = 8;  // HD: what an unknown format goes on with is left open there
    u32 blockWidth = 4;
    u32 blockHeight = 4;
    switch (i_format) {
    case GX_TF_I4:
    case GX_TF_CMPR:
    case GX_CTF_R4:
    case GX_CTF_Z4:
        bits = 4;
        blockWidth = 8;
        blockHeight = 8;
        break;
    case GX_TF_I8:
    case GX_TF_IA4:
    case GX_TF_C8:
    case GX_TF_Z8:
    case GX_CTF_RA4:
    case GX_CTF_A8:
    case GX_CTF_R8:
    case GX_CTF_G8:
    case GX_CTF_B8:
    case GX_CTF_Z8M:
    case GX_CTF_Z8L:
        bits = 8;
        blockWidth = 8;
        blockHeight = 4;
        break;
    case GX_TF_IA8:
    case GX_TF_RGB565:
    case GX_TF_RGB5A3:
    case GX_TF_Z16:
    case GX_CTF_RA8:
    case GX_CTF_RG8:
    case GX_CTF_GB8:
    case GX_CTF_Z16L:
        bits = 16;
        blockWidth = 4;
        blockHeight = 4;
        break;
    case GX_TF_RGBA8:
    case GX_TF_Z24X8:
        bits = 32;
        blockWidth = 4;
        blockHeight = 4;
        break;
    default:
        OSPanic(__FILE__, __LINE__, "Unsupported texture format");
        break;
    }

    u32 size = GXHD_getImageSize(width, height, bits, blockWidth, blockHeight);
    if (i_mipmap) {
        while (width > 1 && height > 1 && i_maxLod != 0) {
            i_maxLod--;
            size = (size + 0x1F) & ~0x1F;
            width >>= 1;
            height >>= 1;
            size += GXHD_getImageSize(width, height, bits, blockWidth, blockHeight);
        }
    }
    return size;
}

}
