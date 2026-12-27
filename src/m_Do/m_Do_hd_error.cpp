/**
 * m_Do_hd_error.cpp
 * HD: the console's error viewer, and the sign that the HOME menu cannot be opened now
 */

#include "d/dolzel.h"

#include "d/d_com_inf_game.h"
#include "d/d_hd_screen.h"
#include "d/d_msg_scrn_base.h"
#include "m_Do/m_Do_hd_erreula.h"
#include "m_Do/m_Do_hd_system.h"

extern "C" {
void OSInitEvent(mDoHdEvent* i_event, int i_value, int i_mode);
void GX2SetContextState(void* i_state);
void IMEnableDim();
BOOL OSIsHomeButtonMenuEnabled();
BOOL OSEnableHomeButtonMenu(BOOL i_enable);
void ProcUIRegisterCallback(int i_type, u32 (*i_callback)(void*), void* i_data, int i_priority);
}

u32 mDoHdSys_getRegion(u32* o_region);
u32 mDoHdSys_getLanguage(u32* o_language);

mDoHdErrorViewer_c* mDoHdErrorViewer_c::sInstance;

static void* l_work;

// takes the controller away from the game while an error is shown
static dHdUiHandle_c l_blockInput;

// the library numbers the regions from 0
static int getErrRegion(u32 i_region) {
    switch (i_region) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 0x10:
        return 3;
    case 0x20:
        return 4;
    case 0x40:
        return 5;
    default:
        return 2;
    }
}

static int getErrLanguage(u32 i_language) {
    switch (i_language) {
    case 0:
        return 0;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        return (u8)i_language;
    default:
        return 1;
    }
}

void mDoHdErrorViewer_c::init() {
    mIsShown = 0;
    mIsHomeEnabled = true;
    mIsRightDecided = false;
    field_0x21a4 = 0;
    OSInitEvent(&mEvent, 1, 0);
    FSAddClient(&mClient, 0);
    FSInitCmdBlock(&mBlock);

    mDoHdErrInit init = {NULL, 0, 0, NULL};
    l_work = MEMAllocFromDefaultHeapEx(mDoHdErr_getWorkSize(), 0x20);

    u32 region;
    if (mDoHdSys_getRegion(&region) != 1) {
        region = dComIfGp_getRegion();
    }
    u32 language;
    if (mDoHdSys_getLanguage(&language) != 1) {
        language = dComIfGp_getLanguage();
    }
    init.mpWork = l_work;
    init.mpClient = &mClient;
    init.mRegion = getErrRegion(region);
    init.mLanguage = getErrLanguage(language);
    mDoHdErr_create(init);
}

void mDoHdErrorViewer_c::showHomeNix() {
    mDoHdHomeNixArg arg;
    arg.mScreen = 2;
    mDoHdErr_appearHomeNix(arg);
}

// The HOME button was pressed while the menu is locked.
u32 mDoHdErrorViewer_c::homeCallback(void*) {
    if (sInstance != NULL && sInstance->mIsShown != 0) {
        sInstance->showHomeNix();
    }
    return 0;
}

mDoHdErrorViewer_c::mDoHdErrorViewer_c() {
    sInstance = this;
    init();
    l_blockInput = dHdUiHandle_c("Block Input");
    ProcUIRegisterCallback(5, homeCallback, NULL, 200);
}

void mDoHdErrorViewer_c::create() {
    new mDoHdErrorViewer_c();
}

mDoHdErrorViewer_c::~mDoHdErrorViewer_c() {
    mDoHdErr_destroy();
    FSDelClient(&mClient, 0);
    MEMFreeToDefaultHeap(l_work);
    l_work = NULL;
    sInstance = NULL;
}

void mDoHdErrorViewer_c::remove() {
    delete sInstance;
}

mDoHdErrArg::mDoHdErrArg()
    : mType(CODE_e), mScreen(2), mController(0), field_0xc(0), mErrorCode(0), field_0x14(1), mpText(NULL),
      mpButton(NULL), mpButton2(NULL), mpTitle(NULL), field_0x28(true) {}

// Shows an error code, or a text of the game's own.
bool mDoHdErrorViewer_c::show(u32 i_errorCode, void* i_client, const char16_t* i_text, const char16_t* i_button) {
    if (mIsShown != 0) {
        return false;
    }

    IMEnableDim();
    mIsRightDecided = false;
    mIsHomeEnabled = OSIsHomeButtonMenuEnabled() != 0;
    OSEnableHomeButtonMenu(FALSE);

    mDoHdErrArg arg;
    dHdController_c* controller = dHdController_c::getInstance();
    if ((controller->mType == dHdController_c::PRO_e || controller->mType == dHdController_c::HYBRID_PRO_e) &&
        controller->mpPro != NULL && controller->mpPro->mChannel >= 0)
    {
        arg.mController = 0;
    } else {
        arg.mController = 4;
    }
    arg.mScreen = 2;

    if (i_text != NULL) {
        mIsShown = 1;
        arg.mType = i_button != NULL ? mDoHdErrArg::TEXT_BUTTON_e : mDoHdErrArg::TEXT_e;
        arg.mpText = i_text;
        arg.field_0x14 = 2;
        arg.mpButton = i_button;
    } else {
        mIsShown = i_errorCode;
        arg.mErrorCode = i_errorCode;
        arg.field_0x14 = 2;
    }

    mDoHdErr_appear(arg);
    g_dHdUiMgr->regist(&l_blockInput);
    return true;
}

void mDoHdErrorViewer_c::close() {
    if (mDoHdErr_getState() == ERR_STATE_SHOWN) {
        mDoHdErr_disappear();
    }
}

void mDoHdErrorViewer_c::drawTV() {
    GX2SetContextState(NULL);
    mDoHdErr_drawTV();
}

void mDoHdErrorViewer_c::drawPad() {
    GX2SetContextState(NULL);
    mDoHdErr_drawDRC();
}

void mDoHdErrorViewer_c::clearHomeNix() {
    mDoHdErr_clearHomeNix();
}

void mDoHdErrorViewer_c::move() {
    if (mIsShown == 0) {
        return;
    }

    int state = mDoHdErr_getState();
    switch (state) {
    case ERR_STATE_APPEAR:
    case ERR_STATE_SHOWN: {
        mDoHdErrInput input;
        VPADStatus status;
        dHdController_c* controller = dHdController_c::getInstance();
        if (controller->mpDRC != NULL) {
            status = controller->mpDRC->mStatus[0];
            VPADGetTPCalibratedPoint(0, &status.tp, &status.tp);
            input.mpVpad = &status;
        }
        if (controller->mpPro != NULL) {
            input.mpKpad[0] = controller->mpPro->mStatus;
        }
        mDoHdErr_calc(input);

        if (state == ERR_STATE_SHOWN && mDoHdErr_isDecided()) {
            mIsRightDecided = mDoHdErr_isRightDecided();
            mDoHdErr_disappear();
        }
        break;
    }
    case ERR_STATE_DISAPPEAR: {
        mDoHdErrInput input;
        mDoHdErr_calc(input);
        break;
    }
    case ERR_STATE_HIDDEN:
        g_dHdUiMgr->release(&l_blockInput);
        mIsShown = 0;
        clearHomeNix();
        OSEnableHomeButtonMenu(mIsHomeEnabled);

        switch (mDoHdErr_getResultType()) {
        case 2:
            show(mDoHdErr_getResultCode(), NULL, NULL, NULL);
            break;
        case 3:
        case 4:
            mDoHdErr_jump("ZTP", 4);
            break;
        }
        break;
    }
}
