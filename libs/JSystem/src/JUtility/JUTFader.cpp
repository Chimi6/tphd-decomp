/**
 * JUTFader.cpp
 * JUtility - Color Fader
 */

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JUtility/JUTFader.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"

JUTFader::JUTFader(int x, int y, int width, int height, JUtility::TColor pColor)
    : mColor(pColor), mBox(x, y, x + width, y + height) {
    mStatus = 0;
    field_0x8 = 0;
    field_0xa = 0;
    field_0x24 = 0;
    mEStatus = UNKSTATUS_M1;
}

void JUTFader::control() {
    if (0 <= mEStatus && mEStatus-- == 0) {
		mStatus = field_0x24;
	}

	if (mStatus == 1) {
		return;
	}
    
	switch (mStatus) {
    case 0:
        mColor.a = 0xFF;
        break;
    case 2:
        mColor.a = 0xFF - ((++field_0xa * 0xFF) / field_0x8);

        if (field_0xa >= field_0x8) {
            mStatus = 1;
        }

        break;
    case 3:
        mColor.a = ((++field_0xa * 0xFF) / field_0x8);

        if (field_0xa >= field_0x8) {
            mStatus = 0;
        }

        break;
    case 4:  // HD: draws nothing until another status is set
        return;
	}
	draw();
}

void JUTFader::draw() {
    if (mColor.a != 0) {
        J2DOrthoGraph orthograph;
        orthograph.setColor(mColor);
        orthograph.fillBox(mBox);
    }
}

bool JUTFader::startFadeIn(int param_0) {
    bool statusCheck = mStatus == 0;

    if (statusCheck) {
        mStatus = 2;
        field_0xa = 0;
        field_0x8 = param_0;
    }

    return statusCheck;
}

bool JUTFader::startFadeOut(int param_0) {
    bool statusCheck = mStatus == 1;

    if (statusCheck) {
        mStatus = 3;
        field_0xa = 0;
        field_0x8 = param_0;
    }

    // HD: status 4 counts as faded out already
    return statusCheck || mStatus == 4;
}

void JUTFader::setStatus(JUTFader::EStatus i_status, int param_1) {
    switch (i_status) {
    case 0: 
        if (param_1 != 0) {
            field_0x24 = 0;
            mEStatus = param_1;
            break;
        }

        mStatus = 0;
        field_0x24 = 0;
        mEStatus = 0;
        break;
    case 1: 
        if (param_1 != 0) {
            field_0x24 = 1;
            mEStatus = param_1;
            break;
        }

        mStatus = 1;
        field_0x24 = 1;
        mEStatus = 0;
        break;
    // HD: draws nothing until another status is set
    case 2:
        if (param_1 != 0) {
            field_0x24 = 4;
            mEStatus = param_1;
            break;
        }

        field_0x24 = 4;
        mStatus = 4;
        mEStatus = 0;
        break;
    }
}

JUTFader::~JUTFader() {}

// HD: new (name is a guess). Draws the fader for the GamePad as control() will draw it next, without
// counting on.
void dHdFader_drawPad(JUTFader* i_fader) {
    JUtility::TColor color = i_fader->mColor;
    u32 status = i_fader->mEStatus == 0 ? i_fader->field_0x24 : i_fader->mStatus;

    switch (status) {
    case 1:
    case 4:
        return;
    case 0:
        color.a = 0xFF;
        break;
    case 2:
        color.a = 0xFF - (i_fader->field_0xa * 0xFF + 0xFF) / i_fader->field_0x8;
        break;
    case 3:
        color.a = (i_fader->field_0xa * 0xFF + 0xFF) / i_fader->field_0x8;
        break;
    }

    if (color.a != 0) {
        J2DOrthoGraph orthograph(0.0f, 0.0f, 640.0f, 456.0f, -1.0f, 1.0f);
        orthograph.setPort();
        orthograph.setColor(color);
        orthograph.fillBox(i_fader->mBox);
    }
}
