/**
 * m_Do_hd_process.cpp
 * HD: the game between the console's foreground and background (HOME menu, power button). The threads that work on
 * their own are told, and the console gets the screen only when none of them is in the middle of something.
 */

#include "m_Do/m_Do_hd_system.h"
#include <RVL_Wrap/GXHDSystem.h>

enum ProcUIStatus {
    PROCUI_STATUS_IN_FOREGROUND = 0,
    PROCUI_STATUS_IN_BACKGROUND = 1,
    PROCUI_STATUS_RELEASE_FOREGROUND = 2,
    PROCUI_STATUS_EXIT = 3
};

enum ProcUICallback { PROCUI_CALLBACK_ACQUIRE = 0, PROCUI_CALLBACK_RELEASE = 1, PROCUI_CALLBACK_EXIT = 2 };

extern "C" {
void ProcUIInitEx(u32 (*saveCallback)(void*), void* arg);
void ProcUIRegisterCallback(u32 type, u32 (*callback)(void*), void* arg, u32 priority);
u32 ProcUIProcessMessages(BOOL block);
void ProcUIDrawDoneRelease();
void OSSavesDone_ReadyToRelease();
s32 IMIsDimEnabled(BOOL* o_isEnabled);
s32 IMEnableDim();
s32 IMDisableDim();
void OSInitEvent(mDoHdEvent* i_event, int i_value, int i_mode);
void OSSignalEvent(mDoHdEvent* i_event);
void OSSignalEventAll(mDoHdEvent* i_event);
void OSResetEvent(mDoHdEvent* i_event);
void OSWaitEvent(mDoHdEvent* i_event);
void OSCallPowerCallback();
}

extern mDoHdEvent mDoHdProc_foregroundEvent;  // the game has the screen
extern mDoHdEvent mDoHdProc_idleEvent;        // no thread is busy
extern OSMutex mDoHdProc_mutex;               // for the list of the listeners
extern s32 mDoHdProc_busyNum;
extern bool mDoHdProc_isReleaseWaiting;

static inline void addBusy() {
    __atomic_fetch_add(&mDoHdProc_busyNum, 1, __ATOMIC_RELAXED);
    OSResetEvent(&mDoHdProc_idleEvent);
}

static inline void removeBusy() {
    if (__atomic_fetch_sub(&mDoHdProc_busyNum, 1, __ATOMIC_RELAXED) <= 1) {
        OSSignalEvent(&mDoHdProc_idleEvent);
    }
}

mDoHdThreadBusy_c::mDoHdThreadBusy_c() {
    addBusy();
}

mDoHdThreadBusy_c::~mDoHdThreadBusy_c() {
    removeBusy();
}

static u32 saveCallback(void*) {
    OSSavesDone_ReadyToRelease();
    return 0;
}

static u32 releaseCallback(void*) {
    return 0;
}

static void resume() {
    mDoHdThreadListener_c::sIsPause = false;
    OSSignalEventAll(&mDoHdProc_foregroundEvent);
}

static u32 acquireCallback(void*) {
    GX2SetTVEnable(1);
    GX2SetDRCEnable(1);
    resume();
    return 0;
}

static u32 exitCallback(void*) {
    OSCallPowerCallback();
    mDoHdThreadListener_c::sIsExit = true;
    resume();
    return 0;
}

extern "C" void GXHD_initLibrary() {
    ProcUIInitEx(saveCallback, NULL);
    ProcUIRegisterCallback(PROCUI_CALLBACK_RELEASE, releaseCallback, NULL, 200);
    ProcUIRegisterCallback(PROCUI_CALLBACK_ACQUIRE, acquireCallback, NULL, 200);
    ProcUIRegisterCallback(PROCUI_CALLBACK_EXIT, exitCallback, NULL, 200);
    OSInitEvent(&mDoHdProc_foregroundEvent, TRUE, 0);
    OSInitEvent(&mDoHdProc_idleEvent, TRUE, 0);
    OSInitMutex(&mDoHdProc_mutex);
}

/* waits until no thread is busy any more */
extern "C" void GXHD_exitLibrary() {
    OSWaitEvent(&mDoHdProc_idleEvent);
}

void mDoHdThreadListener_c::callAll() {
    OSLockMutex(&mDoHdProc_mutex);
    for (mDoHdThreadListener_c* i = sFirst; i != NULL; i = i->mNext) {
        i->mCallback(i->mData);
    }
    OSUnlockMutex(&mDoHdProc_mutex);
}

/* tells the threads and waits until they have come to a point where they can be stopped */
static void pause() {
    OSResetEvent(&mDoHdProc_foregroundEvent);
    mDoHdThreadListener_c::sIsPause = true;
    mDoHdThreadListener_c::callAll();
    OSWaitEvent(&mDoHdProc_idleEvent);
}

/* once a frame. i_isReady can put off giving up the screen. True: the game is in the foreground again */
bool mDoHdProc_update(BOOL (*i_isReady)(void*), void* i_work) {
    bool result = false;
    u32 status = ProcUIProcessMessages(TRUE);
    if ((status == PROCUI_STATUS_IN_FOREGROUND && mDoHdProc_isReleaseWaiting) ||
        status == PROCUI_STATUS_RELEASE_FOREGROUND)
    {
        if (i_isReady != NULL && !i_isReady(i_work)) {
            mDoHdProc_isReleaseWaiting = true;
        } else {
            mDoHdProc_isReleaseWaiting = false;
            BOOL isDimEnabled;
            if (IMIsDimEnabled(&isDimEnabled) != 0) {
                isDimEnabled = TRUE;
            }
            IMEnableDim();
            GX2DrawDone();
            pause();
            ProcUIDrawDoneRelease();
            result = ProcUIProcessMessages(TRUE) == PROCUI_STATUS_IN_FOREGROUND;
            if (result && !isDimEnabled) {
                IMDisableDim();
            }
        }
    }
    return result;
}

bool mDoHdThreadListener_c::wait() {
    removeBusy();
    OSWaitEvent(&mDoHdProc_foregroundEvent);
    addBusy();
    return true;
}

mDoHdThreadListener_c::mDoHdThreadListener_c(callback_func i_callback, void* i_data) {
    mPrev = NULL;
    mNext = NULL;
    mCallback = i_callback;
    mData = i_data;
    OSLockMutex(&mDoHdProc_mutex);
    mPrev = sFirst;
    if (mPrev != NULL) {
        while (mPrev->mNext != NULL) {
            mPrev = mPrev->mNext;
        }
        mPrev->mNext = this;
    } else {
        sFirst = this;
    }
    OSUnlockMutex(&mDoHdProc_mutex);
}

mDoHdThreadListener_c::~mDoHdThreadListener_c() {
    OSLockMutex(&mDoHdProc_mutex);
    if (mPrev != NULL) {
        mPrev->mNext = mNext;
    } else {
        sFirst = mNext;
    }
    if (mNext != NULL) {
        mNext->mPrev = mPrev;
    }
    OSUnlockMutex(&mDoHdProc_mutex);
}
