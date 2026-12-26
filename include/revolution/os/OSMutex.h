#ifndef _REVOLUTION_OSMUTEX_H_
#define _REVOLUTION_OSMUTEX_H_

#include <revolution/os/OSThread.h>

#ifdef __cplusplus
extern "C" {
#endif

struct OSMutex {
    u32 tag;  // the Wii U puts three words in front
    const char* name;
    u32 reserved;
    /* 0x0C */ OSThreadQueue queue;
    /* 0x1C */ OSThread* thread;
    /* 0x20 */ s32 count;
    /* 0x24 */ OSMutexLink link;
};

typedef struct OSCond {
    u32 tag;
    const char* name;
    u32 reserved;
    OSThreadQueue queue;
} OSCond;

void OSInitMutex(OSMutex* mutex);
void OSLockMutex(OSMutex* mutex);
void OSUnlockMutex(OSMutex* mutex);
BOOL OSTryLockMutex(OSMutex* mutex);
void OSInitCond(OSCond* cond);
void OSWaitCond(OSCond* cond, OSMutex* mutex);
void OSSignalCond(OSCond* cond);

#ifdef __cplusplus
}
#endif

#endif
