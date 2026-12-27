#ifndef M_DO_M_DO_GX2_H
#define M_DO_M_DO_GX2_H

#include <types.h>

/*
 * HD: the parts of the system's graphics library (GX2) that the game uses itself, to draw into buffers of
 * its own. Everything else goes through the layer that runs GX on top of it (d/d_map_gx.h).
 */
struct GX2Surface {
    /* 0x00 */ u32 dim;
    /* 0x04 */ u32 width;
    /* 0x08 */ u32 height;
    /* 0x0C */ u32 depth;
    /* 0x10 */ u32 mipLevels;
    /* 0x14 */ u32 format;
    /* 0x18 */ u32 aa;
    /* 0x1C */ u32 use;
    /* 0x20 */ u32 imageSize;
    /* 0x24 */ void* image;
    /* 0x28 */ u32 mipmapSize;
    /* 0x2C */ void* mipmaps;
    /* 0x30 */ u32 tileMode;
    /* 0x34 */ u32 swizzle;
    /* 0x38 */ u32 alignment;
    /* 0x3C */ u32 pitch;
    /* 0x40 */ u32 mipLevelOffset[13];
};

struct GX2ColorBuffer {
    /* 0x00 */ GX2Surface surface;
    /* 0x74 */ u32 viewMip;
    /* 0x78 */ u32 viewFirstSlice;
    /* 0x7C */ u32 viewNumSlices;
    /* 0x80 */ void* aaBuffer;
    /* 0x84 */ u32 aaSize;
    /* 0x88 */ u32 regs[5];
};

struct GX2DepthBuffer {
    /* 0x00 */ GX2Surface surface;
    /* 0x74 */ u32 viewMip;
    /* 0x78 */ u32 viewFirstSlice;
    /* 0x7C */ u32 viewNumSlices;
    /* 0x80 */ void* hiZPtr;
    /* 0x84 */ u32 hiZSize;
    /* 0x88 */ f32 clearDepth;
    /* 0x8C */ u32 clearStencil;
    /* 0x90 */ u32 regs[7];
};

struct GX2Texture {
    /* 0x00 */ GX2Surface surface;
    /* 0x74 */ u32 viewFirstMip;
    /* 0x78 */ u32 viewNumMips;
    /* 0x7C */ u32 viewFirstSlice;
    /* 0x80 */ u32 viewNumSlices;
    /* 0x84 */ u32 compMap;
    /* 0x88 */ u32 regs[5];
};

struct GX2Sampler {
    /* 0x0 */ u32 regs[3];
};

enum {
    GX2_SURFACE_DIM_TEXTURE_2D = 1,
    GX2_TILE_MODE_DEFAULT = 0,

    GX2_SURFACE_USE_TEXTURE = 1 << 0,
    GX2_SURFACE_USE_COLOR_BUFFER = 1 << 1,
    GX2_SURFACE_USE_DEPTH_BUFFER = 1 << 2,

    GX2_SURFACE_FORMAT_UNORM_R8_G8 = 0x07,
    GX2_SURFACE_FORMAT_UNORM_R24_X8 = 0x11,
    GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8 = 0x1A,
    GX2_SURFACE_FORMAT_FLOAT_D24_S8 = 0x811,

    GX2_INVALIDATE_TEXTURE = 1 << 1,
    GX2_INVALIDATE_COLOR_BUFFER = 1 << 4,
    GX2_INVALIDATE_DEPTH_BUFFER = 1 << 5,

    GX2_TEX_CLAMP_CLAMP = 2,
    GX2_TEX_XY_FILTER_POINT = 0,
    GX2_TEX_XY_FILTER_LINEAR = 1,
    GX2_TEX_Z_FILTER_POINT = 1,
    GX2_TEX_MIP_FILTER_NONE = 0,

    GX2_PRIMITIVE_TRIANGLES = 4,
    GX2_COMPARE_ALWAYS = 7,
    GX2_LOGIC_OP_COPY = 0xCC,
    GX2_BLEND_ZERO = 0,
    GX2_BLEND_ONE = 1,
    GX2_BLEND_SRC_ALPHA = 4,
    GX2_BLEND_INV_SRC_ALPHA = 5,
    GX2_BLEND_INV_DST_COLOR = 9,
};

extern "C" {
void GX2CalcSurfaceSizeAndAlignment(GX2Surface*);
void GX2InitColorBufferRegs(GX2ColorBuffer*);
void GX2InitDepthBufferRegs(GX2DepthBuffer*);
void GX2InitTextureRegs(GX2Texture*);
void GX2CalcDepthBufferHiZInfo(const GX2DepthBuffer*, u32* o_size, u32* o_align);
void GX2InitDepthBufferHiZEnable(GX2DepthBuffer*, BOOL);
void GX2InitSampler(GX2Sampler*, u32 clamp, u32 filter);
void GX2InitSamplerXYFilter(GX2Sampler*, u32 mag, u32 min, u32 aniso);
void GX2InitSamplerZMFilter(GX2Sampler*, u32 z, u32 mip);
void GX2SetColorBuffer(const GX2ColorBuffer*, u32 target);
void GX2SetDepthBuffer(const GX2DepthBuffer*);
void GX2SetViewport(f32 x, f32 y, f32 width, f32 height, f32 near_z, f32 far_z);
void GX2SetScissor(u32 x, u32 y, u32 width, u32 height);
void GX2SetColorControl(u32 op, u32 blendEnable, u32 multiWrite, u32 colorWrite);
void GX2SetDepthOnlyControl(u32 test, u32 write, u32 compare);
void GX2SetBlendControl(u32 target, u32 colorSrc, u32 colorDst, u32 colorOp, u32 separate, u32 alphaSrc,
                        u32 alphaDst, u32 alphaOp);
void GX2SetTargetChannelMasks(u32, u32, u32, u32, u32, u32, u32, u32);
void GX2SetPixelTexture(const GX2Texture*, u32 unit);
void GX2SetPixelSampler(const GX2Sampler*, u32 unit);
void GX2SetPixelUniformReg(u32 offset, u32 count, const void* data);
void GX2SetVertexUniformReg(u32 offset, u32 count, const void* data);
void GX2DrawEx(u32 primitive, u32 count, u32 offset, u32 numInstances);
void GX2ClearColor(GX2ColorBuffer*, f32 r, f32 g, f32 b, f32 a);

/* the layer's */
void* GXHD_allocMem(u32 size, u32 align);
GX2ColorBuffer* GXHD_getColorBuffer();
/* one of the shaders that only copy something */
void* GXHD_getCopyShader(void* i_shaders, int i_no);
void GXHD_setShader(void* i_shader);
/* the texture that a GXTexObj stands for */
GX2Texture* GXHD_getTexture(const void* i_texObj);
/* whether left and right are swapped (GXHD_setMirror) */
extern u8 GXHD_isMirror;
/* empty in the game that was sold: it leaves r3 as it is, so what it returns is not known */
int GXHD_getDrawCount();
/* where the following is drawn: 0 television, 1 GamePad, 2 a buffer of our own */
void GXHD_setDrawScreen(int i_screen);
/* both screens show the same picture */
void GXHD_copyScreen();
/* left and right are swapped: the other sides of the triangles are culled */
void GXHD_setMirror(bool i_mirror);
/* makes a texture of the depth that has been drawn */
void GXHD_copyDepth();
/* draws the copied picture and its depth over the whole screen */
void GXHD_drawCopy();
extern int GXHD_fetchMode;
extern int GXHD_fetchOption;
extern void* GXHD_copyShaders;
extern GX2ColorBuffer GXHD_mainColorBuffer;
extern GX2Texture GXHD_depthTexture;
}

int dHd_getDrawScreen();
int func_02BDE9B0();
bool func_02BDE9BC();

#endif /* M_DO_M_DO_GX2_H */
