/**
 * m_Do_DVDError.cpp
 * DVD Error Handling
 */

#include "m_Do/machine.h" // IWYU pragma: keep

#include "m_Do/m_Do_DVDError.h"
#include <os.h>

// HD: the system watches the drive itself. The thread is never made, only its flag is left

bool mDoDvdErr_initialized;

static OSThread DvdErr_thread;

static OSAlarm Alarm;

void mDoDvdErr_ThdInit() {
    if (mDoDvdErr_initialized) {
        return;
    }

    mDoDvdErr_initialized = true;
}

void mDoDvdErr_ThdCleanup() {
    if (mDoDvdErr_initialized) {
        OSCancelThread(&DvdErr_thread);
        OSCancelAlarm(&Alarm);
        mDoDvdErr_initialized = false;
    }
}
