/*
 * HD: copies out of the picture that is being drawn. They go into the texture that the layer keeps for the
 * destination's address; the game's 640 x 456 places become those of the real picture.
 */
#include <RVL_Wrap/GXHDSystem.h>

enum { OPTION_REAL_SIZE = 0, OPTION_KEEP_DEPTH = 1 };
enum { SHADER_COPY_DEPTH = 3 };

extern "C" {
extern GXHD_TexObj GXHD_copyTexObj;
extern u32 GXHD_texCopyFmt;
extern f32 GXHD_clearColor[4];
extern f32 GXHD_clearDepth;
extern u16 GXHD_texCopyLeft, GXHD_texCopyTop, GXHD_texCopySrcWidth, GXHD_texCopySrcHeight;
extern u16 GXHD_texCopyWidth, GXHD_texCopyHeight;
}

/* scale and offset of the picture on a triangle over the whole screen: as it is, and with left and right swapped */
static const f32 l_screenTexScale[2][4] = {{0.5f, -0.5f, 0.5f, 0.5f}, {-0.5f, -0.5f, 0.5f, 0.5f}};

static inline s32 toTvX(s32 i_x) { return (f32)i_x * 1920.0f / 640.0f + 0.5f; }
static inline s32 toTvY(s32 i_y) { return (f32)i_y * 1080.0f / 456.0f + 0.5f; }

extern "C" {

/* the wrapper that GX2's helper library puts around its copies, for the debugger */
void GX2UTDebugTagIndent(const char* i_format, ...) {
    va_list args;
    va_start(args, i_format);
    GX2DebugTagUserStringVA(0, i_format, args);
    va_end(args);
}

static inline void GX2UTCopySurfaceRect(const GX2Surface* i_src, const GX2Rect* i_srcRect, GX2Surface* i_dst,
                                        const GX2Rect* i_dstRect) {
    GX2UTDebugTagIndent("GX2UTCopySurfaceRect");
    GX2SetContextState(NULL);
    GX2UTSetCopyState(TRUE);
    GX2UTCopySurfaceRectOp(i_src, 0, 0, i_srcRect, i_dst, 0, 0, i_dstRect);
    GX2UTSetCopyState(FALSE);
    GX2DebugTagUserString(1, NULL);
}

/* the picture on the television has its size whatever the game wants */
u32 GXSetDispCopyYScale(f32 i_scale) { return (u32)(i_scale * 456.0f); }

void GXSetCopyClear(GXColor i_color, u32 i_depth) {
    GXHD_clearColor[0] = i_color.r * (1.0f / 255.0f);
    GXHD_clearColor[1] = i_color.g * (1.0f / 255.0f);
    GXHD_clearColor[2] = i_color.b * (1.0f / 255.0f);
    GXHD_clearColor[3] = i_color.a * (1.0f / 255.0f);
    GXHD_clearDepth = i_depth * (1.0f / 16777215.0f);
}

void GXSetTexCopySrc(u16 i_left, u16 i_top, u16 i_width, u16 i_height) {
    GXHD_texCopyLeft = i_left;
    GXHD_texCopyTop = i_top;
    GXHD_texCopySrcWidth = i_width;
    GXHD_texCopySrcHeight = i_height;
}

void GXSetTexCopyDst(u16 i_width, u16 i_height, GXTexFmt i_format, GXBool) {
    GXHD_texCopyWidth = i_width;
    GXHD_texCopyHeight = i_height;
    GXHD_texCopyFmt = i_format;
}

void GXCopyTex(void* i_dest, GXBool i_clear) {
    GXHD_TexObj texObj = GXHD_copyTexObj;
    texObj.image = (u32)i_dest;
    texObj.size = GXHD_texCopyWidth << 16 | GXHD_texCopyHeight;
    texObj.format = GXHD_texCopyFmt;

    GX2ColorBuffer* src = GXHD_getColorBuffer();
    GX2Texture* dst = GXHD_getTexture(&texObj);

    GX2Rect srcRect;
    GX2Rect dstRect;
    srcRect.left = GXHD_texCopyLeft;
    srcRect.top = GXHD_texCopyTop;
    srcRect.right = GXHD_texCopyLeft + GXHD_texCopySrcWidth;
    srcRect.bottom = GXHD_texCopyTop + GXHD_texCopySrcHeight;
    dstRect.left = 0;
    dstRect.top = 0;
    dstRect.right = GXHD_texCopyWidth;
    dstRect.bottom = GXHD_texCopyHeight;
    if (!GXHD_getOption(OPTION_REAL_SIZE)) {
        srcRect.left = toTvX(srcRect.left);
        srcRect.top = toTvY(srcRect.top);
        srcRect.right = toTvX(srcRect.right);
        srcRect.bottom = toTvY(srcRect.bottom);
    }

    int screen = dHd_getDrawScreen();
    GX2ColorBuffer* colorBuffer = GXHD_getColorBuffer();
    GX2DepthBuffer* depthBuffer = GXHD_getDepthBuffer();
    GXHD_setDrawScreen(2);

    if (GXHD_texCopyFmt == GX_TF_Z16) {
        /* depth is drawn into the texture by a shader */
        GX2SetDepthOnlyControl(FALSE, FALSE, GX2_COMPARE_ALWAYS);
        GX2SetColorControl(GX2_LOGIC_OP_COPY, 0, FALSE, TRUE);
        GX2SetCullOnlyControl(1, FALSE, FALSE);
        GX2SetTargetChannelMasks(0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF);

        GX2ColorBuffer target;
        target.surface = dst->surface;
        target.surface.use = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER;
        target.viewMip = 0;
        target.viewFirstSlice = 0;
        target.viewNumSlices = 1;
        target.aaBuffer = NULL;
        target.aaSize = 0;
        GX2InitColorBufferRegs(&target);
        GX2SetColorBuffer(&target, 0);
        GX2SetViewport(0.0f, 0.0f, target.surface.width, target.surface.height, 0.0f, 1.0f);
        GX2SetScissor(0, 0, target.surface.width, target.surface.height);
        GXHD_setShader(GXHD_getCopyShader(GXHD_copyShaders, SHADER_COPY_DEPTH));
        GX2SetVertexUniformReg(0, 4, l_screenTexScale[GXHD_isMirror != 0]);

        GX2Sampler sampler;
        GX2InitSampler(&sampler, GX2_TEX_CLAMP_CLAMP, GX2_TEX_XY_FILTER_LINEAR);
        GX2SetPixelSampler(&sampler, 0);
        GX2Invalidate(GX2_INVALIDATE_TEXTURE | GX2_INVALIDATE_COLOR_BUFFER, GXHD_depthTexture.surface.image,
                      GXHD_depthTexture.surface.imageSize);
        GX2SetPixelTexture(&GXHD_depthTexture, 0);
        GX2DrawEx(GX2_PRIMITIVE_TRIANGLES, 3, 0, 1);
        GXHD_countDraw(8);
    } else if (srcRect.left == 0 && srcRect.top == 0 && srcRect.right == src->surface.width &&
               srcRect.bottom == src->surface.height) {
        GXHD_drawColorCopy(src, dst, GXHD_isMirror != 0, 0);
    } else {
        GX2UTCopySurfaceRect(&src->surface, &srcRect, &dst->surface, &dstRect);
    }
    GX2Invalidate(GX2_INVALIDATE_TEXTURE | GX2_INVALIDATE_COLOR_BUFFER, dst->surface.image, dst->surface.imageSize);

    if (i_clear) {
        if (depthBuffer != NULL && !GXHD_getOption(OPTION_KEEP_DEPTH)) {
            GX2ClearBuffersEx(colorBuffer, depthBuffer, 0, 3, GXHD_clearColor[0], GXHD_clearColor[1],
                              GXHD_clearColor[2], GXHD_clearColor[3], GXHD_clearDepth);
        } else {
            GX2ClearColor(colorBuffer, GXHD_clearColor[0], GXHD_clearColor[1], GXHD_clearColor[2],
                          GXHD_clearColor[3]);
        }
    }
    GXHD_setDrawScreen(screen);
}

}
