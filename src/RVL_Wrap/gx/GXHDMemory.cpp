/*
 * HD: starts GX2 with the picture buffers of both screens and hands out the console's two fast heaps. They belong
 * to the program in front, so the layer stops drawing while the HOME menu is open.
 */
#include <RVL_Wrap/GXHDSystem.h>

enum {
    COMMAND_BUFFER_SIZE = 0x400000,
    CONTEXT_SIZE = 0xA100,
    PRIORITY = 100,

    HEAP_FAST = 0,
    HEAP_FRONT = 8,

    TV_MODE_1080P = 5,
    DRC_MODE_SINGLE = 1,
    BUFFERING_DOUBLE = 2,

};

/* flags of GX2's resources: buffers that are drawn into, and where they have to be */
enum {
    RESOURCE_TARGET = 0x40E,
    RESOURCE_FAST = 0x20000,
    RESOURCE_SLOW = 0x40000,
};

extern "C" {

extern GXHD_PageHeap GXHD_fastHeap;
extern GXHD_PageHeap GXHD_frontHeap;

extern void* GXHD_commandBuffer;
extern void* GXHD_tvScanBuffer;
extern void* GXHD_drcScanBuffer;
extern u32 GXHD_isInFront;
extern OSTime GXHD_releaseTime;
extern OSTime GXHD_awayTime;

/* the helper library's state for clearing the second part of a colour buffer with samples, and the clearing itself */
void GX2UTSetClearState(BOOL i_isOn);
void GX2UTClearAuxBuffer(GX2ColorBuffer* i_buffer);

void* GXHD_allocMem(u32 i_size, u32) { return GXHD_fastHeap.alloc(i_size); }

void* GXHD_allocSlowMem(u32 i_size, u32 i_align) { return MEMAllocFromDefaultHeapEx(i_size, i_align < 4 ? 4 : i_align); }

void* GXHD_allocResource(u32 i_flags, u32 i_size, u32 i_align) {
    if ((i_flags & (RESOURCE_TARGET | RESOURCE_FAST)) && !(i_flags & RESOURCE_SLOW)) {
        return GXHD_allocMem(i_size, i_align);
    }
    return GXHD_allocSlowMem(i_size, i_align);
}

void GXHD_freeMem(void* i_mem) { GXHD_fastHeap.free(i_mem); }

void GXHD_freeSlowMem(void* i_mem) { MEMFreeToDefaultHeap(i_mem); }

void GXHD_freeResource(u32 i_flags, void* i_mem) {
    if ((i_flags & (RESOURCE_TARGET | RESOURCE_FAST)) && !(i_flags & RESOURCE_SLOW)) {
        GXHD_freeMem(i_mem);
    } else {
        GXHD_freeSlowMem(i_mem);
    }
}

void* GXHD_allocFrontMem(u32 i_size, u32) { return GXHD_frontHeap.alloc(i_size); }

void GXHD_freeFrontMem(void* i_mem) { GXHD_frontHeap.free(i_mem); }

/* the game comes back to the front */
u32 GXHD_acquire(void*) {
    if (GXHD_releaseTime > 0) {
        GXHD_awayTime += OSGetTime() - GXHD_releaseTime;
    }
    GXHD_isInFront = TRUE;
    OSMemoryBarrier();
    GX2SetContextState(GXHD_mainContext);
    return 0;
}

u32 GXHD_release(void*) {
    GX2DrawDone();
    GXHD_releaseTime = OSGetTime();
    GXHD_isInFront = FALSE;
    OSMemoryBarrier();
    return 0;
}

/* the game stops when a buffer does not fit */
static inline void checkMem(const void* i_mem, int i_line, const char* i_message) {
    if (i_mem == NULL) {
        OSPanic(__FILE__, i_line, "%s\n", i_message);
    }
}

static inline void initHeap(GXHD_PageHeap& o_heap, u32 i_no) {
    MEMExpHeap* heap = MEMGetBaseHeapHandle(i_no);
    o_heap.init((u32)heap->start, heap->end - heap->start);
}

static inline void initColorMemory(GX2ColorBuffer* o_buffer, const char* i_message, const char* i_auxMessage) {
    void* image = GXHD_allocMem(o_buffer->surface.imageSize, o_buffer->surface.alignment);
    checkMem(image, __LINE__, i_message);
    GX2Invalidate(GX2_INVALIDATE_CPU, image, o_buffer->surface.imageSize);
    o_buffer->surface.image = image;
    if (o_buffer->surface.aa != 0) {
        u32 size, align;
        GX2CalcColorBufferAuxInfo(o_buffer, &size, &align);
        void* aux = GXHD_allocMem(size, align);
        checkMem(aux, __LINE__, i_auxMessage);
        o_buffer->aaBuffer = aux;
        GX2Invalidate(GX2_INVALIDATE_CPU, aux, size);
        GX2SetContextState(NULL);
        GX2UTSetClearState(TRUE);
        GX2UTClearAuxBuffer(o_buffer);
        GX2UTSetClearState(FALSE);
    }
}

void GXHD_initMemory() {
    GXHD_commandBuffer = GXHD_allocSlowMem(COMMAND_BUFFER_SIZE, 0x40);
    checkMem(GXHD_commandBuffer, __LINE__, "Failed to alloc command buffer");
    /* pairs of a number and a value: the buffer for commands and its size */
    u32 attributes[] = {1, (u32)GXHD_commandBuffer, 2, COMMAND_BUFFER_SIZE, 0};
    GX2Init(attributes);
    initHeap(GXHD_fastHeap, HEAP_FAST);
    initHeap(GXHD_frontHeap, HEAP_FRONT);
    GX2RSetAllocator(GXHD_allocResource, GXHD_freeResource);

    u32 size, scale;
    GX2CalcTVSize(TV_MODE_1080P, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, BUFFERING_DOUBLE, &size, &scale);
    GXHD_tvScanBuffer = GXHD_allocFrontMem(size, 0x1000);
    checkMem(GXHD_tvScanBuffer, __LINE__, "Scan buffer alloc failed");
    OSBlockSet(GXHD_tvScanBuffer, 0, size);
    GX2Invalidate(GX2_INVALIDATE_CPU, GXHD_tvScanBuffer, size);
    GX2SetTVBuffer(GXHD_tvScanBuffer, size, TV_MODE_1080P, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, BUFFERING_DOUBLE);

    GXHD_initColorBuffer(&GXHD_mainColorBuffer, 1920, 1080, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, 0);
    initColorMemory(&GXHD_mainColorBuffer, "Color buffer alloc failed", "Color aux buffer alloc failed");

    GXHD_initDepthBuffer(&GXHD_mainDepthBuffer, 1920, 1080, GX2_SURFACE_FORMAT_UNORM_R24_X8, 0);
    void* depth = GXHD_allocMem(GXHD_mainDepthBuffer.surface.imageSize, GXHD_mainDepthBuffer.surface.alignment);
    checkMem(depth, __LINE__, "Depth buffer alloc failed");
    GX2Invalidate(GX2_INVALIDATE_CPU, depth, GXHD_mainDepthBuffer.surface.imageSize);
    GXHD_mainDepthBuffer.surface.image = depth;
    u32 hiZSize, hiZAlign;
    GX2CalcDepthBufferHiZInfo(&GXHD_mainDepthBuffer, &hiZSize, &hiZAlign);
    void* hiZ = GXHD_allocMem(hiZSize, hiZAlign);
    checkMem(hiZ, __LINE__, "Depth Hi-Z buffer alloc failed");
    GX2Invalidate(GX2_INVALIDATE_CPU, hiZ, hiZSize);
    GXHD_mainDepthBuffer.hiZPtr = hiZ;
    GX2InitDepthBufferHiZEnable(&GXHD_mainDepthBuffer, hiZ != NULL);

    GX2CalcDRCSize(DRC_MODE_SINGLE, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, BUFFERING_DOUBLE, &size, &scale);
    GXHD_drcScanBuffer = GXHD_allocFrontMem(size, 0x1000);
    checkMem(GXHD_drcScanBuffer, __LINE__, "DRC Scan buffer alloc failed");
    OSBlockSet(GXHD_drcScanBuffer, 0, size);
    GX2Invalidate(GX2_INVALIDATE_CPU, GXHD_drcScanBuffer, size);
    GX2SetDRCBuffer(GXHD_drcScanBuffer, size, DRC_MODE_SINGLE, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8,
                    BUFFERING_DOUBLE);

    GXHD_padColorBuffer.surface.use = GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER;
    GXHD_initColorBufferSurface(&GXHD_padColorBuffer, 854, 480, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, 0);
    initColorMemory(&GXHD_padColorBuffer, "DRC Color buffer alloc failed", "DRC Color aux buffer alloc failed");

    GXHD_mainContext = (GX2ContextState*)GXHD_allocSlowMem(CONTEXT_SIZE, 0x100);
    checkMem(GXHD_mainContext, __LINE__, "Context state buffer alloc failed");
    GX2SetupContextStateEx(GXHD_mainContext, 1);
    GX2SetColorBuffer(&GXHD_mainColorBuffer, 0);
    GX2SetDepthBuffer(&GXHD_mainDepthBuffer);
    GX2SetViewport(0.0f, 0.0f, 1920.0f, 1080.0f, 0.0f, 1.0f);
    GX2SetScissor(0, 0, 1920, 1080);
    /* 30 pictures a second */
    GX2SetSwapInterval(2);
    GX2SetTVEnable(TRUE);
    GX2SetDRCEnable(TRUE);
    ProcUIRegisterCallback(0, GXHD_acquire, NULL, PRIORITY);
    ProcUIRegisterCallback(1, GXHD_release, NULL, PRIORITY);
}

static inline void freeColorMemory(GX2ColorBuffer* i_buffer) {
    if (i_buffer->aaBuffer != NULL) {
        GXHD_freeMem(i_buffer->aaBuffer);
        i_buffer->aaBuffer = NULL;
    }
    GXHD_freeMem(i_buffer->surface.image);
    i_buffer->surface.image = NULL;
}

void GXHD_exitMemory() {
    if (GXHD_isInFront && OSGetShutdownReason() != 2) {
        GX2SetDRCEnable(FALSE);
        GX2SetTVEnable(FALSE);
    }
    GXHD_freeSlowMem(GXHD_mainContext);
    GXHD_mainContext = NULL;
    GXHD_freeFrontMem(GXHD_drcScanBuffer);
    GXHD_drcScanBuffer = NULL;
    freeColorMemory(&GXHD_padColorBuffer);
    GXHD_freeFrontMem(GXHD_tvScanBuffer);
    GXHD_tvScanBuffer = NULL;
    if (GXHD_mainDepthBuffer.hiZPtr != NULL) {
        GXHD_freeMem(GXHD_mainDepthBuffer.hiZPtr);
        GXHD_mainDepthBuffer.hiZPtr = NULL;
    }
    GXHD_freeMem(GXHD_mainDepthBuffer.surface.image);
    GXHD_mainDepthBuffer.surface.image = NULL;
    freeColorMemory(&GXHD_mainColorBuffer);
    if (GXHD_isInFront) {
        GXHD_freeSlowMem(GXHD_commandBuffer);
        GXHD_commandBuffer = NULL;
    }
    GX2Shutdown();
    if ((GX2RGetDebugOptions() & 4) && GX2TempGetResourceCount() > 0) {
        OSReport("GX2 Resources still exist at shutdown:\n");
        GX2TempDumpResources();
        OSPanic(__FILE__, __LINE__, "%s\n", "GX2 Resources still exist at shutdown");
    }
    GX2RSetAllocator(NULL, NULL);
    GXHD_fastHeap.exit();
    GXHD_frontHeap.exit();
}

OSTime GXHD_getTime() { return OSGetTime() - GXHD_awayTime; }

void GXHD_debugTag(const char* i_format, ...) {
    va_list args;
    va_start(args, i_format);
    GX2DebugTagUserStringVA(0, i_format, args);
    va_end(args);
}

void GXHD_waitForSwap(u32 i_num) {
    GXHD_debugTag("TMGXWaitForSwap()");
    u32 frame = 0;
    if (GX2GetSwapInterval() != 0) {
        while (true) {
            u32 swapNum, flipNum;
            OSTime lastFlip, lastVsync;
            GX2GetSwapStatus(&swapNum, &flipNum, &lastFlip, &lastVsync);
            if (flipNum + i_num >= swapNum) {
                break;
            }
            if (frame++ > GX2GetGPUTimeout() * 60 / 1000) {
                OSReport("TMGXWaitForSwap timed out, possible GPU hang.\n");
                GX2SetMiscParam(0, 5);
                if (GX2GetMiscParam(1) == 1) {
                    GX2PrintGPUStatus();
                    OSPanic(__FILE__, __LINE__, "%s\n", "GPU Hang");
                }
                break;
            }
            GX2WaitForVsync();
        }
    }
    GX2DebugTagUserString(1, NULL);
}

}
