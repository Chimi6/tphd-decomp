/*
 * HD: start and end of the layer, the frame, and the two screens. The television's picture is 1920 x 1080 with
 * depth, the GamePad's 854 x 480 without. Which of them is shown where is decided for the next frame.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <revolution/os.h>

enum { FRAME_NUM = 2, FRAME_MEMORY_SIZE = 0xA00000, LOCKED_CACHE_SIZE = 0x4000, DEPTH_COPY_NUM = 3 };
enum { SCREEN_TV, SCREEN_PAD, SCREEN_OTHER };

extern "C" {
extern const u32 GXHD_defaultCompMap2[];

/* memory of the vertices and uniform blocks, one half for each of two frames; [no] and where it is free */
extern u8* GXHD_frameMemory[FRAME_NUM];
extern u8* GXHD_frameMemoryFree[FRAME_NUM];
extern u32 GXHD_frameNo;
extern void* GXHD_lockedCache;
extern int GXHD_drawScreen;
extern GX2ColorBuffer* GXHD_nowColorBuffer;
extern GX2DepthBuffer* GXHD_nowDepthBuffer;
extern GX2ContextState* GXHD_nowContext;
/* the copies of the depth, used in turn: the one that the processor reads and the one that is written */
extern u32 GXHD_depthReadNo;
extern u32 GXHD_depthWriteNo;
extern GX2Texture GXHD_depthCopy[DEPTH_COPY_NUM];
extern u32 GXHD_depthAperture;
extern void* GXHD_depthPixels;
extern u32 GXHD_options;
/* by frame: the GamePad shows only its menu, only its map */
extern u8 GXHD_isMenuOnly[FRAME_NUM];
extern u8 GXHD_isMapOnly[FRAME_NUM];
/* the game is played on the GamePad; the television's picture is on both screens; each for the next frame first */
extern u8 GXHD_isPadPlayNext;
extern u8 GXHD_isPadPlay;
extern u8 GXHD_isSamePictureNext;
extern u8 GXHD_isSamePicture;
extern u8 GXHD_isShaderDelete;
extern u8 GXHD_isShaderReload;
extern u8 GXHD_isInFrame;
/* whether the depth copy has left and right swapped */
extern u8 GXHD_isDepthMirror;
extern GX2ContextState GXHD_otherContext;

void GXHD_shadersEndFrame(void* i_shaders, int);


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

void GXHD_initDepthTexture(GX2Texture* o_texture, u32 i_width, u32 i_height, u32 i_depth, u32 i_mipLevels,
                           u32 i_format, u32 i_dim) {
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
    o_texture->compMap = GXHD_defaultCompMap2[i_format & 0x3F];
    GX2CalcSurfaceSizeAndAlignment(&o_texture->surface);
    GX2InitTextureRegs(o_texture);
}

static inline void initDepth(GX2Texture* o_texture) {
    GXHD_initDepthTexture(o_texture, 1920, 1080, 1, 1, GX2_SURFACE_FORMAT_UNORM_R24_X8, GX2_SURFACE_DIM_TEXTURE_2D);
    o_texture->surface.use = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER;
    o_texture->compMap = 0x00040405;
    GX2InitTextureRegs(o_texture);
}

void GXHD_init() {
    GXHD_initLibrary();
    GXHD_initMemory();
    GX2SetTVEnable(TRUE);
    GX2SetDRCEnable(TRUE);
    GXHD_initTimer();

    GXHD_frameNo = 0;
    for (int i = 0; i < FRAME_NUM; i++) {
        u8* memory = (u8*)MEMAllocFromDefaultHeapEx(FRAME_MEMORY_SIZE, 0x100);
        GXHD_frameMemoryFree[i] = memory;
        GXHD_frameMemory[i] = memory;
    }
    /* takes only a size on the Wii U and finds the place itself */
    GXHD_lockedCache = ((void* (*)(u32))LCAlloc)(LOCKED_CACHE_SIZE);
    LCEnableDMA();

    GX2SetupContextStateEx(&GXHD_otherContext, 1);
    GX2UTSetCopyState(TRUE);
    GX2SetContextState(GXHD_mainContext);

    GXHD_depthReadNo = 0;
    GXHD_depthWriteNo = 2;
    for (int i = 0; i < DEPTH_COPY_NUM; i++) {
        initDepth(&GXHD_depthCopy[i]);
        GX2InitTexturePtrs(&GXHD_depthCopy[i].surface,
                           MEMAllocFromDefaultHeapEx(GXHD_depthCopy[i].surface.imageSize,
                                                     GXHD_depthCopy[i].surface.alignment));
    }
    initDepth(&GXHD_depthTexture);
    GX2InitTexturePtrs(&GXHD_depthTexture.surface, GXHD_allocMem(GXHD_depthTexture.surface.imageSize,
                                                               GXHD_depthTexture.surface.alignment));

    GXHD_initShaders();
    GXHD_initState();
    GXHD_initTextures();
    GXHD_initShapes();
    GXHD_initCopy();
    GXHD_initCapture();
}

void GXHD_exit() {
    GXHD_exitCapture();
    GXHD_exitCopy();
    GXHD_exitShapes();
    GXHD_exitTextures();
    GXHD_exitState();
    GXHD_exitShaders();
    LCDisableDMA();
    LCDealloc(GXHD_lockedCache);
    GXHD_lockedCache = NULL;
    for (int i = 0; i < FRAME_NUM; i++) {
        MEMFreeToDefaultHeap(GXHD_frameMemory[i]);
        GXHD_frameMemory[i] = NULL;
        GXHD_frameMemoryFree[i] = NULL;
    }
    for (int i = 0; i < DEPTH_COPY_NUM; i++) {
        MEMFreeToDefaultHeap(GXHD_depthCopy[i].surface.image);
        GXHD_depthCopy[i].surface.image = NULL;
    }
    GXHD_freeMem(GXHD_depthTexture.surface.image);
    GXHD_depthTexture.surface.image = NULL;
    GXHD_exitMemory();
    GXHD_exitLibrary();
}

static inline void setFullViewport(const GX2ColorBuffer* i_buffer) {
    GX2SetViewport(0.0f, 0.0f, i_buffer->surface.width, i_buffer->surface.height, 0.0f, 1.0f);
    GX2SetScissor(0, 0, i_buffer->surface.width, i_buffer->surface.height);
}

void GXHD_setDrawScreen(int i_screen) {
    GXHD_drawScreen = i_screen;
    switch (i_screen) {
    case SCREEN_TV:
        GXHD_nowContext = GXHD_mainContext;
        GX2SetContextState(GXHD_mainContext);
        GXHD_nowColorBuffer = &GXHD_mainColorBuffer;
        GX2SetColorBuffer(GXHD_nowColorBuffer, 0);
        GXHD_nowDepthBuffer = &GXHD_mainDepthBuffer;
        GX2SetDepthBuffer(GXHD_nowDepthBuffer);
        setFullViewport(&GXHD_mainColorBuffer);
        break;
    case SCREEN_PAD:
        GXHD_nowContext = GXHD_mainContext;
        GX2SetContextState(GXHD_mainContext);
        GXHD_nowColorBuffer = &GXHD_padColorBuffer;
        GX2SetColorBuffer(GXHD_nowColorBuffer, 0);
        GXHD_nowDepthBuffer = NULL;
        GX2SetDepthOnlyControl(FALSE, FALSE, GX2_COMPARE_ALWAYS);
        setFullViewport(&GXHD_padColorBuffer);
        break;
    case SCREEN_OTHER:
        GX2SetContextState(&GXHD_otherContext);
        GXHD_nowContext = NULL;
        GX2SetContextState(NULL);
        GXHD_nowColorBuffer = NULL;
        GXHD_nowDepthBuffer = NULL;
        break;
    }
}

void GXHD_beginFrame() {
    GXHD_waitForSwap(1);
    GXHD_isInFrame = true;
    GXHD_beginCapture();
    GXHD_endTimer();
    GXHD_beginTimer();
    GX2AllocateTilingApertureEx(&GXHD_depthCopy[GXHD_depthReadNo].surface, 0, 0, 2, &GXHD_depthAperture,
                                &GXHD_depthPixels);
    GX2ClearColor(&GXHD_padColorBuffer, 0.0f, 0.0f, 0.0f, 1.0f);
    GX2ClearBuffersEx(&GXHD_mainColorBuffer, &GXHD_mainDepthBuffer, GXHD_mainDepthBuffer.clearStencil, 3, 0.0f, 0.0f,
                      0.0f, 0.0f, GXHD_mainDepthBuffer.clearDepth);
    GXHD_setDrawScreen(SCREEN_TV);
    GX2SetShaderModeEx(1, 0x30, 0x40, 0, 0, 0xC8, 0xC0);
}

void GXHD_restoreContext() {
    GX2SetContextState(GXHD_nowContext);
}

void GXHD_copyScreen() {
    if (GXHD_isPadPlay) {
        GX2CopyColorBufferToScanBuffer(&GXHD_mainColorBuffer, GX2_SCAN_TARGET_TV);
        GXHD_restoreContext();
    } else if (GXHD_isSamePicture) {
        GX2CopyColorBufferToScanBuffer(&GXHD_padColorBuffer, GX2_SCAN_TARGET_DRC);
        GXHD_restoreContext();
    }
}

void GXHD_endFrame() {
    GXHD_capture(GXHD_isMenuOnly[GXHD_frameNo] != 0);

    const GX2ColorBuffer* buffer = &GXHD_mainColorBuffer;
    u32 target;
    if (GXHD_isPadPlay) {
        if (GXHD_isMapOnly[GXHD_frameNo]) {
            buffer = &GXHD_padColorBuffer;
        }
        target = GX2_SCAN_TARGET_DRC;
    } else if (GXHD_isSamePicture) {
        target = GX2_SCAN_TARGET_TV;
    } else {
        GX2CopyColorBufferToScanBuffer(buffer, GX2_SCAN_TARGET_TV);
        buffer = GXHD_isMenuOnly[GXHD_frameNo] ? &GXHD_mainColorBuffer : &GXHD_padColorBuffer;
        target = GX2_SCAN_TARGET_DRC;
    }
    GX2CopyColorBufferToScanBuffer(buffer, target);
    GXHD_restoreContext();
    GXHD_isMenuOnly[GXHD_frameNo] = false;
    GXHD_isMapOnly[GXHD_frameNo] = false;
    GX2SwapScanBuffers();

    GXHD_frameNo ^= 1;
    GXHD_frameMemoryFree[GXHD_frameNo] = GXHD_frameMemory[GXHD_frameNo];
    GXHD_depthReadNo = (GXHD_depthReadNo + 1) % DEPTH_COPY_NUM;
    GXHD_depthWriteNo = (GXHD_depthWriteNo + 1) % DEPTH_COPY_NUM;
    GX2FreeTilingAperture(GXHD_depthAperture);
    GXHD_depthPixels = NULL;
    GX2Flush();

    GXHD_isPadPlay = GXHD_isPadPlayNext;
    GXHD_isSamePicture = GXHD_isSamePictureNext;
    GXHD_isInFrame = false;
    if (GXHD_isShaderDelete) {
        GXHD_shadersEndFrame(GXHD_copyShaders, 0);
        GXHD_isShaderDelete = false;
    }
    if (GXHD_isShaderReload) {
        ((GXHD_ShaderTable*)GXHD_copyShaders)->reload();
        GXHD_isShaderReload = false;
    }
}

void* GXHD_allocFrame(u32 i_size, u32 i_align) {
    u32 memory = ((u32)GXHD_frameMemoryFree[GXHD_frameNo] + i_align - 1) & ~(i_align - 1);
    GXHD_frameMemoryFree[GXHD_frameNo] = (u8*)(memory + i_size);
    return (void*)memory;
}

GX2ColorBuffer* GXHD_getColorBuffer() { return GXHD_nowColorBuffer; }
GX2DepthBuffer* GXHD_getDepthBuffer() { return GXHD_nowDepthBuffer; }

void GXHD_setOption(int i_no, int i_on) {
    if (i_on) {
        GXHD_options |= 1 << i_no;
    } else {
        GXHD_options &= ~(1 << i_no);
    }
}

int GXHD_getOption(int i_no) { return (GXHD_options & 1 << i_no) != 0; }

void GXHD_copyDepth() {
    int screen = dHd_getDrawScreen();
    GX2Texture* copy = &GXHD_depthCopy[GXHD_depthWriteNo];
    GX2Rect rect = {0, 0, 1920, 1080};
    GX2ConvertDepthBufferToTextureSurface(&GXHD_mainDepthBuffer, &GXHD_depthTexture.surface, 0, 0);
    GXHD_setDrawScreen(SCREEN_OTHER);
    GX2UTCopySurfaceRect(&GXHD_depthTexture.surface, &rect, &copy->surface, &rect);
    GX2Invalidate(GX2_INVALIDATE_TEXTURE, copy->surface.image, copy->surface.imageSize);
    GXHD_setDrawScreen(screen);
    GXHD_isDepthMirror = GXHD_isMirror;
}

}

int dHd_getDrawScreen() { return GXHD_drawScreen; }

void func_02BDE9A4(bool i_isPadPlay) { GXHD_isPadPlayNext = i_isPadPlay; }
int func_02BDE9B0() { return GXHD_isPadPlay; }
bool func_02BDE9BC() { return GXHD_isSamePicture; }

void func_02BDE9C8(bool i_isMenuOnly) { GXHD_isMenuOnly[GXHD_frameNo] = i_isMenuOnly; }
void dHdScreen_setMenuOnly(int i_isMenuOnly) { GXHD_isMenuOnly[GXHD_frameNo ^ 1] = i_isMenuOnly; }
int func_02BDE9F8() { return GXHD_isMenuOnly[GXHD_frameNo]; }
void dHdScreen_setMapOnly(int i_isMapOnly) { GXHD_isMapOnly[GXHD_frameNo ^ 1] = i_isMapOnly; }
int func_02BDEA28() { return GXHD_isMapOnly[GXHD_frameNo]; }

// the depth comes from the copy of the screen that the processor can read; the place is given as on the GameCube
void GXPeekZ(u16 i_x, u16 i_y, u32* o_z) {
    if (GXHD_depthPixels == NULL) {
        *o_z = 0xFFFFFF;
        return;
    }

    int x = (f32)i_x * 1920.0f / 640.0f + 0.5f;
    int y = (f32)i_y * 1080.0f / 456.0f + 0.5f;
    if (GXHD_isDepthMirror) {
        x = 1919 - x;
    }
    *o_z = ((u32*)GXHD_depthPixels)[y * 1920 + x] & 0xFFFFFF;
}
