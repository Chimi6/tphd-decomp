/*
 * HD: the picture drawn so far, seen as a texture, and drawn over the whole screen again with its depth.
 */
#include <RVL_Wrap/GXHDSystem.h>

extern "C" {
/* the channels of each surface format, as GX2 sets them for a new texture */
extern const u32 GXHD_defaultCompMap[];
extern GX2Sampler GXHD_copySampler;
extern GX2Sampler GXHD_copyDepthSampler;
extern GX2Texture GXHD_mainColorTexture;
extern u32 GXHD_copyTexMode[2];

void GXHD_initTexture(GX2Texture* o_texture, u32 i_width, u32 i_height, u32 i_depth, u32 i_mipLevels, u32 i_format,
                      u32 i_dim) {
    o_texture->surface.dim = i_dim;
    o_texture->surface.width = i_width;
    o_texture->surface.height = i_height;
    o_texture->surface.depth = i_depth;
    o_texture->surface.mipLevels = i_mipLevels;
    o_texture->surface.format = i_format;
    o_texture->surface.aa = 0;
    o_texture->surface.use = GX2_SURFACE_USE_TEXTURE;
    o_texture->surface.tileMode = GX2_TILE_MODE_DEFAULT;
    o_texture->surface.swizzle = 0;
    o_texture->viewFirstMip = 0;
    o_texture->viewNumMips = i_mipLevels;
    o_texture->viewFirstSlice = 0;
    o_texture->viewNumSlices = i_depth;
    o_texture->compMap = GXHD_defaultCompMap[i_format & 0x3F];
    GX2CalcSurfaceSizeAndAlignment(&o_texture->surface);
    GX2InitTextureRegs(o_texture);
}

void GXHD_initCopy() {
    GXHD_initTexture(&GXHD_mainColorTexture, GXHD_mainColorBuffer.surface.width, GXHD_mainColorBuffer.surface.height,
                     1, 1, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, GX2_SURFACE_DIM_TEXTURE_2D);
    GXHD_mainColorTexture.surface.use = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER;
    GX2CalcSurfaceSizeAndAlignment(&GXHD_mainColorTexture.surface);
    GX2InitTextureRegs(&GXHD_mainColorTexture);
    /* the same memory */
    GX2InitTexturePtrs(&GXHD_mainColorTexture.surface, GXHD_mainColorBuffer.surface.image);

    GX2InitSampler(&GXHD_copySampler, GX2_TEX_CLAMP_CLAMP, GX2_TEX_XY_FILTER_LINEAR);
    GX2InitSamplerXYFilter(&GXHD_copySampler, GX2_TEX_XY_FILTER_LINEAR, GX2_TEX_XY_FILTER_LINEAR, 2);
    GX2InitSamplerZMFilter(&GXHD_copySampler, GX2_TEX_Z_FILTER_POINT, GX2_TEX_MIP_FILTER_NONE);
    GX2InitSampler(&GXHD_copyDepthSampler, GX2_TEX_CLAMP_CLAMP, GX2_TEX_XY_FILTER_POINT);
    GX2InitSamplerXYFilter(&GXHD_copyDepthSampler, GX2_TEX_XY_FILTER_POINT, GX2_TEX_XY_FILTER_POINT, 0);
    GX2InitSamplerZMFilter(&GXHD_copyDepthSampler, GX2_TEX_Z_FILTER_POINT, GX2_TEX_MIP_FILTER_NONE);
}

void GXHD_exitCopy() {}

void GXHD_drawCopy() {
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    GXHD_setShader(GXHD_getCopyShader(GXHD_copyShaders, 0));
    GX2SetPixelTexture(&GXHD_mainColorTexture, 0);
    GX2SetPixelSampler(&GXHD_copySampler, 0);
    GX2SetPixelTexture(&GXHD_depthTexture, 1);
    GX2SetPixelSampler(&GXHD_copyDepthSampler, 1);
    GX2DrawEx(GX2_PRIMITIVE_TRIANGLES, 3, 0, 1);
    GXHD_countDraw(8);

    /* what the game set for these two textures and for the shader is no longer true */
    for (int i = 0; i < 2; i++) {
        GXHD_texture[i] = NULL;
        GXHD_boundTexture[i] = NULL;
        GXHD_texMode[i] = GXHD_copyTexMode[i];
        GXHD_boundTexMode[i] = GXHD_copyTexMode[i];
    }
    GXHD_shaderDirty = 1;
}

void GXHD_initCopyTexMode() {
    GXHD_copyTexMode[0] = 0x230;
    GXHD_copyTexMode[1] = 0;
}

}
