/**
 * d_hd_error.cpp
 * HD: what makes the game stop and show an error: the game's files, the GamePad or controller, and
 * the reader for figures. Names are ours, except those of the system's library.
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_error.h"
#include "d/d_hd_nfp.h"
#include "d/d_hd_screen.h"
#include "d/d_input_action.h"
#include "m_Do/m_Do_hd_controller.h"
#include "m_Do/m_Do_hd_system.h"

SRInput::Controller* dInputMap_getPad(dInputMap_c* i_map);
FSClient* DVDGetFSClient();  // the one all files of the game are read with

struct SYSSettingsArgsIn {
    /* 0x0 */ void* mpArgument;
    /* 0x4 */ u32 mArgumentSize;
    /* 0x8 */ int mPage;
};

extern "C" {
u32 FSGetLastErrorCodeForViewer(FSClient* i_client);
int SYSLaunchSettings(SYSSettingsArgsIn* i_args);
u32 GetErrorCode__Q2_2nn3nfpFRCQ2_2nn6Result(const nn::Result& i_result);  // nn::nfp::GetErrorCode
}

enum {
    ERROR_CODE_DRC_LOST = 1650101,
    ERROR_CODE_PRO_LOST = 1510101,
};

static u32 l_discError;
static int l_padFoundTime;
static int l_padLostTime;
static bool l_isPadError;
int g_dHdPadCheckOff;  // 1: no GamePad needed, 2: until it is there again

bool dHdError_checkDisc() {
    FSClient* client = DVDGetFSClient();
    if (client == NULL) {
        return false;
    }

    u32 error = FSGetLastErrorCodeForViewer(client);
    if (l_discError == 0) {
        if (error != 0 && !mDoHdErrorViewer_c::sInstance->isShown()) {
            mDoHdErrorViewer_c::sInstance->show(error, NULL, NULL, NULL);
            l_discError = error;
        }
    } else if (mDoHdErrorViewer_c::sInstance->isShown()) {
        if (error == 0 || error != l_discError) {
            mDoHdErrorViewer_c::sInstance->close();
        }
    } else {
        l_discError = 0;
    }

    return l_discError != 0 || error != 0;
}

bool dHdError_checkPad() {
    SRInput::Controller* pad = dInputMap_getPad(g_inputMaps[0]);
    u32 error = 0;

    if (g_dHdPadCheckOff == 2 && pad != NULL && pad->isConnected()) {
        g_dHdPadCheckOff = 0;
    }

    if (!func_02BDE9B0() && (g_dHdPadCheckOff == 1 || g_dHdPadCheckOff == 2)) {
        return false;
    }

    if (pad == NULL) {
        return false;
    }

    if (!pad->isConnected()) {
        l_padFoundTime = 0;
        l_padLostTime++;
        if (l_padLostTime > 20) {
            switch (pad->getKind()) {
            case SRInput::Controller::KIND_DRC_e:
                error = ERROR_CODE_DRC_LOST;
                break;
            case SRInput::Controller::KIND_HYBRID_PRO_e:
                error = ERROR_CODE_PRO_LOST;
                break;
            }
        }
    } else {
        l_padLostTime = 0;
        l_padFoundTime++;
    }

    if (!l_isPadError) {
        if (error != 0) {
            mDoHdErrorViewer_c::sInstance->show(error, NULL, NULL, NULL);
            l_isPadError = true;
        }
    } else if (mDoHdErrorViewer_c::sInstance->isShown()) {
        if (l_padFoundTime > 2) {
            mDoHdErrorViewer_c::sInstance->close();
        }
        l_isPadError = true;
    } else {
        l_isPadError = false;
    }

    return l_isPadError;
}

static nn::Result l_result;

void dHdError_setResult(const nn::Result& i_result) {
    l_result = i_result;
}

static void initSettings(nn::nfp::AmiiboSettingsArgsIn* o_args, int i_mode) {
    dHdNfp_initSettings(o_args);
    o_args->mMode = i_mode;
    memmove(&o_args->mTagInfo, dHdNfp_getTagInfo(), sizeof(o_args->mTagInfo));
}

static void openSettings(const nn::nfp::AmiiboSettingsArgsIn& i_args) {
    const char* anchor = dHdNfp_getAnchor();
    SwitchToAmiiboSettings__Q2_2nn3nfpFRCQ3_2nn3nfp20AmiiboSettingsArgsInPCcUi(i_args, anchor,
                                                                               strlen(anchor) + 1);
}

bool dHdError_checkResult() {
    typedef nn::nfp::AmiiboSettingsArgsIn Settings;
    static nn::Result l_shown;
    static int l_isInit;

    if (!l_isInit) {
        l_isInit = 1;
        l_shown.mValue = 0;
    }

    if (!l_shown.isSuccess()) {
        if (mDoHdErrorViewer_c::sInstance->isShown()) {
            return true;
        }

        // The window is closed: some errors lead to the system's settings.
        if (l_shown.isIn(nn::Result::MODULE_NFP_e, 0x38480, 0x38680)) {
            SYSSettingsArgsIn args;
            memset(&args, 0, sizeof(args));
            args.mPage = 2;
            SYSLaunchSettings(&args);
            l_shown.mValue = 0;
            return false;
        }

        if ((l_shown.isIn(nn::Result::MODULE_NFP_e, 0xFF00, 0x10400) ||
             l_shown.isIn(nn::Result::MODULE_NFP_e, 0xFA00, 0xFF00)) &&
            mDoHdErrorViewer_c::sInstance->isRightDecided())
        {
            Settings args;
            initSettings(&args, Settings::MODE_RESTORE_e);
            args.mIsRegistered = false;
            openSettings(args);
            l_shown.mValue = 0;
            return false;
        }

        if (l_shown.isIn(nn::Result::MODULE_NFP_e, 0x10900, 0x10E00) &&
            mDoHdErrorViewer_c::sInstance->isRightDecided())
        {
            Settings args;
            initSettings(&args, Settings::MODE_REGISTER_e);
            args.mIsRegistered = false;
            args.mCommonInfo = *dHdNfp_getCommonInfo();
            openSettings(args);
            l_shown.mValue = 0;
            return false;
        }

        if (l_shown.isIn(nn::Result::MODULE_NFP_e, 0x11300, 0x11800) &&
            mDoHdErrorViewer_c::sInstance->isRightDecided())
        {
            Settings args;
            initSettings(&args, Settings::MODE_DELETE_e);
            args.mIsRegistered = dHdNfp_isRegistered();
            if (args.mIsRegistered) {
                args.mRegisterInfo = *dHdNfp_getRegisterInfo();
            }
            args.mCommonInfo = *dHdNfp_getCommonInfo();
            openSettings(args);
            l_shown.mValue = 0;
            return false;
        }

        l_shown.mValue = 0;
        return false;
    }

    if (!l_result.isSuccess()) {
        l_shown = l_result;
        l_result.mValue = 0;
        dHdDialog_c::startSe(1);
        u32 error = GetErrorCode__Q2_2nn3nfpFRCQ2_2nn6Result(l_shown);
        mDoHdErrorViewer_c::sInstance->show(error, NULL, NULL, NULL);
    }

    return !l_shown.isSuccess();
}
