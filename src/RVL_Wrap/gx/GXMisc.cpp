/*
 * HD: calls of the Wii that have nothing to do any more. There is no FIFO of our own and no copy to an external
 * frame buffer, and nobody is told when the drawing is done.
 */
#include <revolution/gx.h>

extern "C" {
void GXInitFifoBase(GXFifoObj*, void*, u32) {}

void GXInitFifoPtrs(GXFifoObj*, void*, void*) {}

void GXSetDispCopySrc(u16, u16, u16, u16) {}

void GXSetDispCopyDst(u16, u16) {}

void GXSetCopyClamp(GXFBClamp) {}

void GXSetCopyFilter(GXBool, const u8[12][2], GXBool, const u8[7]) {}

void GXSetDispCopyGamma(GXGamma) {}

void GXCopyDisp(void*, GXBool) {}

void GXDrawDone() {}

void GXSetDrawDone() {}

GXDrawDoneCallback GXSetDrawDoneCallback(GXDrawDoneCallback) {
    return NULL;
}

void GXPixModeSync() {}

void GXSetMisc(GXMiscToken, u32) {}

void GXSetPixelFmt(GXPixelFmt, GXZFmt16) {}

void GXSetDstAlpha(GXBool, u8) {}

void GXSetZTexture(GXZTexOp, GXTexFmt, u32) {}

void GXInvalidateTexAll() {}
}
