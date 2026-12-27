/*
 * HD: takes a picture of one or both screens for the HOME menu.
 */
#include <RVL_Wrap/GXHDSystem.h>

extern "C" {

enum { CAPTURE_BY_MENU, CAPTURE_TV, CAPTURE_PAD, CAPTURE_BOTH };

extern u32 GXHD_captureWait;
extern u32 GXHD_captureCount;
extern u32 GXHD_captureIsKept;
extern int GXHD_captureSize;  // 1: small, else as large as the screen
extern int GXHD_captureMode;
extern u8 GXHD_captureIsOn;
extern u8 GXHD_captureIsBoth;
extern u8 GXHD_captureIsMenu;
extern GX2Surface GXHD_captureTv;
extern GX2Surface GXHD_capturePad;

/* the wrapper that GX2's helper library puts around its copies, for the debugger */
void GX2UTDebugTagIndent(const char* i_format, ...) {
    va_list args;
    va_start(args, i_format);
    GX2DebugTagUserStringVA(0, i_format, args);
    va_end(args);
}

static inline u32 getLevelSize(u32 i_size, u32 i_level) {
    u32 size = i_size >> i_level;
    return size >= 1 ? size : 1;
}

/* a whole surface into another one, scaled */
void GX2UTCopySurface(const GX2Surface* i_src, u32 i_srcLevel, u32 i_srcSlice, GX2Surface* i_dst, u32 i_dstLevel,
                      u32 i_dstSlice) {
    GX2Rect srcRect = {0, 0, (s32)getLevelSize(i_src->width, i_srcLevel), (s32)getLevelSize(i_src->height, i_srcLevel)};
    GX2Rect dstRect = {0, 0, (s32)getLevelSize(i_dst->width, i_dstLevel), (s32)getLevelSize(i_dst->height, i_dstLevel)};
    GX2UTDebugTagIndent("GX2UTCopySurface");
    GX2SetContextState(NULL);
    GX2UTSetCopyState(TRUE);
    GX2UTCopySurfaceRectOp(i_src, i_srcLevel, i_srcSlice, &srcRect, i_dst, i_dstLevel, i_dstSlice, &dstRect);
    GX2UTSetCopyState(FALSE);
    GX2DebugTagUserString(1, NULL);
}

void GXHD_initCapture() {}
void GXHD_exitCapture() {}
void GXHD_beginCapture() {}

static inline void invalidateSurface(const GX2Surface* i_surface) {
    GX2Invalidate(GX2_INVALIDATE_COLOR_BUFFER, i_surface->image, i_surface->imageSize);
    GX2Invalidate(GX2_INVALIDATE_TEXTURE, i_surface->image, i_surface->imageSize);
}

int GXHD_captureScreen(int i_isPad, GX2Surface* io_surface) {
    if (io_surface == NULL || (GXHD_captureCount == 0) != (io_surface->image == NULL)) {
        return FALSE;
    }
    const GX2Surface* src = i_isPad ? &GXHD_padColorBuffer.surface : &GXHD_mainColorBuffer.surface;
    u32 width = src->width;
    u32 height = src->height;
    if (io_surface->image == NULL) {
        io_surface->dim = GX2_SURFACE_DIM_TEXTURE_2D;
        io_surface->tileMode = 1;
        io_surface->format = GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8;
        if (GXHD_captureSize == 1) {
            io_surface->width = 800;
            io_surface->height = 450;
        } else {
            io_surface->width = width;
            io_surface->height = height;
        }
        io_surface->depth = 1;
        io_surface->mipLevels = 0;
        io_surface->aa = 0;
        io_surface->use = GX2_SURFACE_USE_TEXTURE;
        io_surface->mipmaps = NULL;
        io_surface->swizzle = 0;
        GX2CalcSurfaceSizeAndAlignment(io_surface);
        io_surface->image = MEMAllocFromDefaultHeapEx(io_surface->imageSize, io_surface->alignment);
        if (io_surface->image == NULL) {
            return FALSE;
        }
        OSBlockSet(io_surface->image, 0, io_surface->imageSize);
        DCFlushRange(io_surface->image, io_surface->imageSize);
    }

    if (GXHD_captureSize == 1) {
        GX2SetContextState(NULL);
        GX2UTSetCopyState(TRUE);
        invalidateSurface(src);
        GX2UTCopySurface(src, 0, 0, io_surface, 0, 0);
    } else {
        /* one under the other when there are several */
        GX2Point dst = {0, (s32)(GXHD_captureCount * src->height)};
        GX2Rect rect = {0, 0, (s32)src->width, (s32)src->height};
        invalidateSurface(src);
        GX2CopySurfaceEx(src, 0, 0, io_surface, 0, 0, 1, &rect, &dst);
    }
    invalidateSurface(io_surface);
    GXHD_restoreContext();
    return TRUE;
}

void GXHD_endCapture() {
    if (GXHD_captureIsOn) {
        if (GXHD_captureTv.image != NULL) {
            MEMFreeToDefaultHeap(GXHD_captureTv.image);
            GXHD_captureTv.image = NULL;
        }
        if (GXHD_capturePad.image != NULL) {
            MEMFreeToDefaultHeap(GXHD_capturePad.image);
            GXHD_capturePad.image = NULL;
        }
        GXHD_captureIsOn = false;
    }
}

void GXHD_capture(bool i_isMenuOnly) {
    if (GXHD_captureIsOn && GXHD_captureCount == 0) {
        GXHD_captureIsMenu = GXHD_captureIsMenu != 0 || (!GXHD_captureIsBoth && i_isMenuOnly);
    }
    if (GXHD_captureWait != 0) {
        GXHD_captureWait--;
        return;
    }
    if (!GXHD_captureIsOn || GXHD_captureCount != 0) {
        return;
    }

    GX2Flush();
    GX2DrawDone();
    switch (GXHD_captureMode) {
    case CAPTURE_BY_MENU:
        if (GXHD_captureIsBoth) {
            GXHD_captureScreen(FALSE, &GXHD_captureTv);
        } else {
            GXHD_captureScreen(FALSE, &GXHD_captureTv);
            if (!GXHD_captureIsMenu) {
                GXHD_captureScreen(TRUE, &GXHD_capturePad);
            }
        }
        break;
    case CAPTURE_TV:
        GXHD_captureScreen(FALSE, &GXHD_captureTv);
        break;
    case CAPTURE_PAD:
        GXHD_captureScreen(TRUE, &GXHD_capturePad);
        break;
    case CAPTURE_BOTH:
        GXHD_captureScreen(FALSE, &GXHD_captureTv);
        GXHD_captureScreen(TRUE, &GXHD_capturePad);
        break;
    }
    if (GXHD_captureIsKept == 0) {
        if (GXHD_captureCount == 0) {
            GX2Flush();
            GX2DrawDone();
        }
        GXHD_captureCount++;
    } else {
        GXHD_captureCount++;
        if (GXHD_captureCount == 1) {
            GXHD_endCapture();
            GXHD_captureIsOn = false;
        }
    }
}

}
