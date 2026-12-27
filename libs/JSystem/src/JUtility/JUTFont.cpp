/**
 * JUTFont.cpp
 * JUtility - Font Management
 */

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JUtility/JUTFont.h"
#include <gx.h>

u32 JUTFont::sBatchNum;
JUTFont::TBatchChar JUTFont::sBatch[BATCH_SIZE];

// HD: draws the characters that drawChar_scale has collected
void JUTFont::flushBatch() {
    if (sBatchNum == 0) {
        return;
    }

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, sBatchNum * 4);
    for (u32 i = 0; i < sBatchNum; i++) {
        const TBatchChar& c = sBatch[i];
        GXPosition3f32(c.mLeft, c.mTop, 0.0f);
        GXColor1u32(c.mColor[0]);
        GXTexCoord2u16(c.mU1, c.mV1);

        GXPosition3f32(c.mRight, c.mTop, 0.0f);
        GXColor1u32(c.mColor[1]);
        GXTexCoord2u16(c.mU2, c.mV1);

        GXPosition3f32(c.mRight, c.mBottom, 0.0f);
        GXColor1u32(c.mColor[2]);
        GXTexCoord2u16(c.mU2, c.mV2);

        GXPosition3f32(c.mLeft, c.mBottom, 0.0f);
        GXColor1u32(c.mColor[3]);
        GXTexCoord2u16(c.mU1, c.mV2);
    }
    GXEnd();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    sBatchNum = 0;
}

JUTFont::JUTFont() : mColor1(), mColor2(), mColor3(), mColor4() {
    mValid = false;
}

void JUTFont::initialize_state() {
    setCharColor(-1);
    setFixedWidth(false, 0);
    mValid = false;
}

void JUTFont::setCharColor(JUtility::TColor col1) {
    mColor1 = col1;
    mColor2 = col1;
    mColor3 = col1;
    mColor4 = col1;
}

void JUTFont::setGradColor(JUtility::TColor col1, JUtility::TColor col2) {
    mColor1 = col1;
    mColor2 = col1;
    mColor3 = col2;
    mColor4 = col2;
}

f32 JUTFont::drawString_size_scale(f32 a1, f32 a2, f32 a3, f32 a4, const char* str, u32 usz,
                                   bool a7) {
    f32 temp = a1;

    for (; usz != 0; --usz, ++str) {
        s32 b = (u8)*str;
        if (isLeadByte(b)) {
            JUT_ASSERT(114, usz >= 2);
            usz--;
            str++;
            b <<= 8;
            b |= (u8)*str;
        }

        a1 += drawChar_scale(a1, a2, a3, a4, b, a7);
        a7 = 1;
    }

    flushBatch();
    return a1 - temp;
}
