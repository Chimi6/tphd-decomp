/**
 * d_hd_2d_capture.cpp
 * HD: takes a part of the drawn picture as a texture
 */

#include "d/dolzel.h"  // IWYU pragma: keep

#include "d/d_hd_2d_capture.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "d/d_com_inf_game.h"

dDlst_2DCapture_c::~dDlst_2DCapture_c() {
    JKRHeap::free(mpImage, NULL);
    mpImage = NULL;
}

void dDlst_2DCapture_c::draw() {
    if (mpImage != NULL) {
        GXSetTexCopySrc((u16)mPosX, (u16)mPosY, (u16)mWidth, (u16)mHeight);
        GXSetTexCopyDst((u16)mWidth, (u16)mHeight, GX_TF_RGB565, GX_FALSE);
        GXCopyTex(mpImage, GX_TRUE);
        GXPixModeSync();
        GXSetClipMode(GX_CLIP_ENABLE);
        GXSetDither(GX_TRUE);
        dComIfGp_getCurrentGrafPort()->setup2D();
    }
}
