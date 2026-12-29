/*
 * HD: what the Wii's system library did and the Wii U's does in another way: two areas of memory that are taken from
 * the console's heap, messages of one word, threads whose function has one argument. What has no meaning any more
 * (the disc's reset button, modules) answers with a constant.
 */
#include <revolution/os.h>
#include <stdint.h>
#include "m_Do/m_Do_hd_fs.h"
#include "m_Do/m_Do_hd_system.h"

/* the console's own functions; the names without RVL_ */
#undef OSSendMessage
#undef OSReceiveMessage
#undef OSCreateThread
#undef OSJoinThread

enum { ARENA_SIZE = 0x4000000, ARENA_ALIGN = 0x20 };
/* a message is put in front of the others */
enum { MESSAGE_FLAG_JAM = 2 };

extern "C" {
int OSCreateThread(OSThread* thread, void* (*func)(int argc, void* argv), int argc, void* argv, void* stack,
                   u32 stackSize, OSPriority priority, u16 attr);
int OSJoinThread(OSThread* thread, int* o_result);

extern u8* OS_arenaLo;
extern u8* OS_arenaHi;
extern u8* OS_mem2ArenaLo;
extern u8* OS_mem2ArenaHi;
extern OSPowerCallback OS_powerCallback;
extern s32 OS_schedulerCount;

int RVL_OSSendMessage(OSMessageQueue* i_queue, void* i_message, s32 i_flags) {
    OSMessageSlot slot = {NULL, {0, 0, 0}};
    slot.message = i_message;
    return OSSendMessage(i_queue, &slot, i_flags);
}

int OSJamMessage(OSMessageQueue* i_queue, void* i_message, s32 i_flags) {
    OSMessageSlot slot = {NULL, {0, 0, 0}};
    slot.message = i_message;
    return OSSendMessage(i_queue, &slot, i_flags | MESSAGE_FLAG_JAM);
}

int RVL_OSReceiveMessage(OSMessageQueue* i_queue, OSMessage* o_message, s32 i_flags) {
    OSMessageSlot slot = {NULL, {0, 0, 0}};
    int result = OSReceiveMessage(i_queue, &slot, i_flags);
    if (o_message != NULL) {
        *o_message = slot.message;
    }
    return result;
}

void* OSGetArenaHi() {
    return OS_arenaHi;
}

void* OSGetArenaLo() {
    return OS_arenaLo;
}

void* OSGetMEM2ArenaHi() {
    return OS_mem2ArenaHi;
}

void* OSGetMEM2ArenaLo() {
    return OS_mem2ArenaLo;
}

void OSSetArenaHi(void* i_hi) {
    OS_arenaHi = (u8*)((uintptr_t)i_hi & ~(uintptr_t)(ARENA_ALIGN - 1));
}

void OSSetArenaLo(void* i_lo) {
    OS_arenaLo = (u8*)(((uintptr_t)i_lo + ARENA_ALIGN - 1) & ~(uintptr_t)(ARENA_ALIGN - 1));
}

void* OSAllocFromMEM1ArenaLo(u32 i_size, u32 i_align) {
    uintptr_t start = ((uintptr_t)OS_arenaLo + i_align - 1) & ~(uintptr_t)(i_align - 1);
    uintptr_t end = (start + i_size + ARENA_ALIGN - 1) & ~(uintptr_t)(ARENA_ALIGN - 1);
    if (end > (uintptr_t)OS_arenaHi) {
        return NULL;
    }
    OS_arenaLo = (u8*)end;
    return (void*)start;
}

void* OSInitAlloc(void* i_start, void* i_end, int i_maxHeaps) {
    OSSetArenaLo(i_start);
    OSSetArenaHi(i_end);
    return OSGetArenaLo();
}

void OSInit() {}

u32 OSGetSoundMode() {
    return mDoAud_getTvOutputMode() != 0;
}

BOOL OSGetResetButtonState() {
    return FALSE;
}

OSPowerCallback OSSetPowerCallback(OSPowerCallback i_callback) {
    OSPowerCallback old = OS_powerCallback;
    OS_powerCallback = i_callback;
    return old;
}

/* the console asks the game to end */
void OSCallPowerCallback() {
    if (OS_powerCallback != NULL) {
        OS_powerCallback();
    }
}

BOOL OSGetResetSwitchState() {
    return FALSE;
}

void OSShutdownSystem() {}

void OSRestart(u32 i_code) {}

u32 OSGetResetCode() {
    return 0;
}

void OSSetStringTable(void* i_table) {}

BOOL OSLink(OSModuleInfo* i_module, void* i_bss) {
    return FALSE;
}

BOOL OSLinkFixed(OSModuleInfo* i_module, void* i_bss) {
    return FALSE;
}

u32 OSGetPhysicalMem1Size() {
    return ARENA_SIZE;
}

/* called before the program's start-up functions */
void OSInitArena() {
    OS_arenaLo = (u8*)MEMAllocFromDefaultHeapEx(ARENA_SIZE, ARENA_ALIGN);
    OS_arenaHi = OS_arenaLo + ARENA_SIZE;
    OS_mem2ArenaLo = (u8*)MEMAllocFromDefaultHeapEx(ARENA_SIZE, ARENA_ALIGN);
    OS_mem2ArenaHi = OS_mem2ArenaLo + ARENA_SIZE;
}

/* the console's threads get a number and a pointer: the number is the function that the game wants to run */
static void* threadEntry(int i_func, void* i_param) {
    return ((void* (*)(void*))i_func)(i_param);
}

int RVL_OSCreateThread(OSThread* i_thread, void* (*i_func)(void*), void* i_param, void* i_stack, u32 i_stackSize,
                       OSPriority i_priority, u16 i_attr) {
    return OSCreateThread(i_thread, threadEntry, (int)i_func, i_param, i_stack, i_stackSize, i_priority, i_attr);
}

int RVL_OSJoinThread(OSThread* i_thread, void* o_result) {
    int result = 0;
    OSJoinThread(i_thread, &result);
    if (o_result != NULL) {
        *(int*)o_result = result;
    }
    return TRUE;
}

/* only counts: the game's threads go on running */
s32 OSDisableScheduler() {
    return ++OS_schedulerCount;
}

s32 OSEnableScheduler() {
    return --OS_schedulerCount;
}
}
