#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_screen.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "d/d_hd_pad.h"
#include "d/d_input_action.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include <cstring>

// HD: this file is new. It is the message box of the menus. move() and the texts for each result,
// which belong to the figures (amiibo), are not written yet.

// the reader for figures
int dHdNfp_getState();
bool dHdNfp_start();
void dHdNfp_stop();
bool dHdNfp_isBusy();
int dHdNfp_getResult();

void dMw_openMenuUi();
void dMw_closeMenuUi();

static dHdDialog_c* l_dialog;

int l_defaultCallback(dHdDialog_c* i_dialog, void* i_arg);  // a text for each result, not written yet

void dHdDialog_c::setCallback(callback i_func, void* i_arg) {
    mCallback = i_func != NULL ? i_func : l_defaultCallback;
    mCallbackArg = i_arg;
}

dHdDialog_c::dHdDialog_c(int i_iconType, int param_1, f32 i_x, f32 i_y) : mResult(-1) {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getJ2dHeap());
    l_dialog = this;
    mpWindow = new dHdDialogWindow_c();
    mpIcon = new dHdDialogIcon_c(i_iconType, i_x, i_y);
    mType = 0;
    field_0xc = param_1;
    setCallback(NULL, NULL);
    mState = STATE_WAIT_e;
    field_0x24 = 0;
    mWriteKind = 7;
    mResult = 0;
    mTimer = 0;
    memset(mWriteData, 0, sizeof(mWriteData));
    memset(mReadData, 0, sizeof(mReadData));
    field_0x30 = false;
    field_0x34 = 0;
    mActiveTimer = 0;
    field_0x1e8 = 0;
    mAction = dInputAction_c("LEGACY_cursor");
    mIsMenuUi = false;
    mDoExt_setCurrentHeap(heap);
}

dHdDialog_c::~dHdDialog_c() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getJ2dHeap());
    if (dHdNfp_getState() != 2) {
        dHdNfp_stop();
    }
    delete mpWindow;
    mpWindow = NULL;
    delete mpIcon;
    mpIcon = NULL;
    l_dialog = NULL;
    mDoExt_setCurrentHeap(heap);
    if (mIsMenuUi) {
        dMw_closeMenuUi();
    }
}

void dHdDialog_c::setType(int i_type) {
    memset(mReadData, 0, sizeof(mReadData));
    mType = i_type;
    field_0x30 = false;
}

void dHdDialog_c::setWriteData(int i_kind, const void* i_data) {
    mWriteKind = i_kind;
    memset(mWriteData, 0, sizeof(mWriteData));
    if (i_data != NULL && *(const u8*)i_data != 0) {
        memcpy(mWriteData, i_data, sizeof(mWriteData));
    }
}

void dHdDialog_c::setState(int i_state) {
    bool isMenuUi = i_state == STATE_RESULT_e || i_state == STATE_MESSAGE_e || field_0x30;
    if (isMenuUi) {
        if (!mIsMenuUi) {
            dMw_openMenuUi();
        }
    } else if (mIsMenuUi) {
        dMw_closeMenuUi();
    }
    mIsMenuUi = isMenuUi;
    mpWindow->setArrow(false);

    bool isWrite = mType == 5;
    switch (i_state) {
    case STATE_RUN_e:
        mpWindow->setOpen(isWrite || field_0x30);
        mTimer = isWrite ? 60 : 0;
        if (isWrite && !dHdNfp_start()) {
            startSe(0);
            startSe(8);
        }
        break;
    case STATE_RESULT_e:
    case STATE_MESSAGE_e:
        mpWindow->setOpen(field_0x24 == 0);
        mTimer = 10;
        break;
    case STATE_CLOSE_e:
        memset(mReadData, 0, sizeof(mReadData));
        mpWindow->setText(dHdDialogWindow_c::TEXT_NONE_e);
        mpWindow->setOpen(false);
        mTimer = 90;
        break;
    default:
        mpWindow->setOpen((isWrite || field_0x30) && mType != 0);
        if (i_state == STATE_START_e && field_0x30 && !isWrite) {
            mTimer = 10;
        } else {
            mTimer = 0;
        }
        break;
    }
    mState = i_state;
}

void dHdDialog_c::finish() {
    int type = mType;
    field_0x30 = false;
    field_0x24 = 0;

    if (mCallback(this, mCallbackArg)) {
        // the callback may have started something else
        field_0x30 |= mType != type;
        if (field_0x30) {
            setState(STATE_WAIT_e);
        } else if (mState == STATE_MESSAGE_e) {
            setState(STATE_MESSAGE_e);
        } else {
            setState(STATE_RESULT_e);
        }
    } else if (mState == STATE_MESSAGE_e) {
        mpWindow->setOpen(false);
        field_0x30 = false;
        setState(STATE_WAIT_e);
    } else {
        setState(STATE_CLOSE_e);
    }
}

void dHdDialog_c::end() {
    if (mType == 5) {
        if (dHdNfp_getResult() == 3) {
            setState(STATE_RUN_e);
            mTimer = 0;
            return;
        }
        mpWindow->setText(0x5F4);
        mpWindow->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                             dHdDialogWindow_c::TEXT_NONE_e, -1);
    }
    setState(STATE_RUN_e);
}

// Moves the choice, and says whether it was made.
bool dHdDialog_c::checkDecide() {
    if (mpWindow->mMessage == 0x605 || mpWindow->mMessage == 0x621) {
        return mTimer == 0 && !dHdNfp_isBusy();
    }

    if (mTimer == 0 && (dMw_A_TRIGGER() || (mpWindow->mButtonNum == 0 && dMw_B_TRIGGER()))) {
        return true;
    }

    if (mpWindow->mButtonNum > 0) {
        if (dHdPad_isMenuLeft() && mpWindow->mSelect > 0) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mpWindow->setSelect(mpWindow->mSelect - 1);
        }
        if (dHdPad_isMenuRight() && mpWindow->mSelect + 1 < mpWindow->mButtonNum) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mpWindow->setSelect(mpWindow->mSelect + 1);
        }
        if ((mAction.get()->mButton & dCsr_mng_c::csr_c::TOUCH_END_e) != 0) {
            dInputStick_c pos = mAction.get()->getStick();
            mDoGph_touchToScreen(&pos.x, &pos.y);
            int button = mpWindow->getTouchButton(pos.x, pos.y);
            if (button >= 0) {
                if (mpWindow->mSelect == button) {
                    return true;
                }
                mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
                mpWindow->setSelect(button);
            }
        }
    } else {
        mpWindow->setArrow(mTimer == 0 && !mDoRst::isReset());
    }

    if (mpWindow->mMessage == 0x156) {
        // "connect a controller" goes away by itself
        return dHdController_c::getInstance()->isConnected(dHdController_c::PRO_e);
    }
    return false;
}

bool dHdDialog_c::isOpen() {
    return mpWindow->mIsOpen;
}

bool dHdDialog_c::isClosed() {
    return mpWindow != NULL && mpWindow->isClosed() && mpIcon != NULL;
}

bool dHdDialog_c::isActive() {
    return mActiveTimer > 0 || !isClosed();
}

void dHdDialog_c::setMessage(int i_message, int i_text0, int i_text1, int i_text2) {
    if (mState == STATE_WAIT_e) {
        mpWindow->setText(i_message);
        mpWindow->setButtons(i_text0, i_text1, i_text2, -1);
        mpWindow->setOpen(true);
        mType = 0;
        setState(STATE_MESSAGE_e);
    }
}
