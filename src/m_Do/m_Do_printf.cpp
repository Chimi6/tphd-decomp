/**
 * m_Do_printf.cpp
 * OSReport and printf Helper Functions
 */

#include "m_Do/machine.h" // IWYU pragma: keep

#include "m_Do/m_Do_printf.h"
#include <cstdio>
#include <base/PPCArch.h>
#include "m_Do/m_Do_ext.h"

u8 __OSReport_disable;

u8 __OSReport_Error_disable;

u8 __OSReport_Warning_disable;

u8 __OSReport_System_disable;

u8 __OSReport_enable;

// HD: from the system's library
extern "C" void OSSwitchFiberEx(uintptr_t param_0, uintptr_t param_1, uintptr_t param_2, uintptr_t param_3,
                                uintptr_t code, uintptr_t stack);

void my_PutString(const char* string) {
    fputs(string, stdout);
}

void OSVAttention(const char* fmt, va_list args) {
    mDoPrintf_vprintf(fmt, args);
}

void OSAttention(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    mDoPrintf_vprintf(fmt, args);
    va_end(args);
}

void OSReportDisable() {
    __OSReport_disable = true;
}

void OSReportEnable() {
    __OSReport_disable = false;
}

void OSReportForceEnableOn() {
    __OSReport_enable = true;
}

void OSReportForceEnableOff() {
    __OSReport_enable = false;
}

u32 print_errors;

u32 print_warings;

u32 print_systems;

u8 print_initialized;

static bool data_80450BB5;

void OSReportInit() {
    BOOL enabled;

    if (!print_initialized) {

        print_initialized = true;
    }
}

static u8 mDoPrintf_FiberStack[2048] ATTRIBUTE_ALIGN(32);

void mDoPrintf_vprintf_Interrupt(char const* fmt, va_list args) {
    BOOL interruptStatus = OSDisableInterrupts();
    if (!data_80450BB5) {
        data_80450BB5 = true;
        uintptr_t var_r29 = (uintptr_t)&mDoPrintf_FiberStack + sizeof(mDoPrintf_FiberStack);
        OSSwitchFiberEx((uintptr_t)fmt, (uintptr_t)args, 0, 0, (uintptr_t)vprintf,
                        var_r29);
        data_80450BB5 = false;
    }
    OSRestoreInterrupts(interruptStatus);
}

void mDoPrintf_vprintf_Thread(char const* fmt, va_list args) {

    vprintf(fmt, args);

}

void mDoPrintf_vprintf(char const* fmt, va_list args) {
    OSThread* currentThread = mDoExt_GetCurrentRunningThread();
    if (currentThread == NULL) {
        mDoPrintf_vprintf_Interrupt(fmt, args);
    } else {
        // HD: the stack is not looked at any more
        mDoPrintf_vprintf_Thread(fmt, args);
    }
}

void OSVReport(const char* fmt, va_list args) {
    mDoPrintf_vprintf(fmt, args);  // HD: always, OSReportDisable has no use
}

void OSReport_FatalError(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    OSReportForceEnableOn();
    my_PutString("\x1B[41;37m***** FATAL ERROR *****\n");
    OSVAttention(fmt, args);
    my_PutString("***** FATAL ERROR *****\n\x1B[m");
    OSReportForceEnableOff();
    fflush(stdout);
    print_errors++;

    va_end(args);
}

void OSReport_Error(const char* fmt, ...) {
    print_errors++;
    if (__OSReport_Error_disable) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    OSReportForceEnableOn();
    my_PutString("\x1B[41;37m[ERROR]");
    OSVReport(fmt, args);
    my_PutString("\x1B[m");
    OSReportForceEnableOff();
    fflush(stdout);
    va_end(args);

}

void OSReport_Warning(const char* fmt, ...) {
    print_warings++;
    if (__OSReport_Warning_disable) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    OSReportForceEnableOn();
    my_PutString("\x1B[43;30m[WARN]");
    OSVAttention(fmt, args);
    my_PutString("\x1B[m");
    OSReportForceEnableOff();
    fflush(stdout);
    va_end(args);
}

void OSReport_System(const char* fmt, ...) {
    print_systems++;
    if (__OSReport_System_disable) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    OSReportForceEnableOn();
    OSVAttention(fmt, args);
    OSReportForceEnableOff();
    va_end(args);
}
