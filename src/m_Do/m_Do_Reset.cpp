/**
 * m_Do_Reset.cpp
 * Game Reset Management
 */

#include "m_Do/machine.h" // IWYU pragma: keep

#include "m_Do/m_Do_Reset.h"
#include "JSystem/JAudio2/JASDvdThread.h"
#include "JSystem/JUtility/JUTGamePad.h"
#include "JSystem/JUtility/JUTXfb.h"
#include "SSystem/SComponent/c_API_controller_pad.h"
#include <gx.h>
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_DVDError.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_MemCard.h"

#if !PLATFORM_GCN
#include <revolution/os.h>
#endif

static void my_OSCancelAlarmAll() {}

static void destroyVideo() {
    JUTDestroyVideoManager();
    GXSetDrawDoneCallback(NULL);
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    return;
}

mDoRstData* mDoRst::mResetData;

void mDoRst_reset(int reset, u32 resetCode, int forceMenu) {
    // HD: the console itself starts the game again, so this only stops what is running
    Z2AudioMgr::getInterface()->bgmStop(0, 0);
    Z2AudioMgr::getInterface()->resetProcess(16, true);
    JUTXfb::getManager()->clearIndex();
    mDoDvdErr_ThdCleanup();
    cAPICPad_recalibrate();

    if (mDoAud_zelAudio_c::isInitFlag()) {
        do {
        } while (!Z2AudioMgr::getInterface()->hasReset());
    }

    if (DVDGetDriveStatus() == DVD_STATE_BUSY) {
        OSAttention("DVD_STATE_BUSY\n");
    }

    delete JASDvd::getThreadPointer();
    destroyVideo();

    while (!mDoMemCd_isCardCommNone()) {
        VIWaitForRetrace();
    }
}

void checkDiskCallback(s32 result, DVDCommandBlock* block) {
    block->userData = (void*)(intptr_t)result;
}

void mDoRst_resetCallBack(int port, void*) {
    if (mDoRst::isReset()) {
        return;
    }
    if (port == -1) {
        cAPICPad_recalibrate();
    } else {
        if (mDoRst::is3ButtonReset()) {
#if PLATFORM_GCN
            JUTGamePad::C3ButtonReset::sResetOccurred = false;
            JUTGamePad::C3ButtonReset::sCallback = mDoRst_resetCallBack;
            JUTGamePad::C3ButtonReset::sCallbackArg = NULL;
#endif
            return;
        }
        mDoRst::on3ButtonReset();
        mDoRst::set3ButtonResetPort(port);
        cAPICPad_recalibrate();
    }

    int check;
#if PLATFORM_GCN
    check = DVDCheckDisk();
#else
    DVDCommandBlock block;
    block.userData = (void*)-1;
    while (DVDCheckDiskAsync(&block, checkDiskCallback));
    do {
        check = (int)block.userData;
    } while (check == -1);
#endif
    if (check == 0) {
        s32 status = DVDGetDriveStatus();
        if (status != DVD_STATE_FATAL_ERROR) {
            mDoRst::onReturnToMenu();
        }
    }
    mDoRst::onReset();
}

void mDoRst_shutdownCallBack() {
    mDoRst::onShutdown();
}
