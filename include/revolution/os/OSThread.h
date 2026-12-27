#ifndef _REVOLUTION_OSTHREAD_H_
#define _REVOLUTION_OSTHREAD_H_

#include <revolution/os/OSContext.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef s32 OSPriority;

typedef struct OSThread OSThread;
typedef struct OSMutex OSMutex;
typedef struct OSThreadQueue OSThreadQueue;
typedef struct OSMutexQueue OSMutexQueue;
typedef struct OSThreadLink OSThreadLink;
typedef struct OSMutexLink OSMutexLink;

struct OSThreadQueue {
    OSThread* head;
    OSThread* tail;
    void* parent;  // the Wii U's four words
    u32 reserved;
};

struct OSThreadLink {
    OSThread* next;
    OSThread* prev;
};

struct OSMutexQueue {
    OSMutex* head;
    OSMutex* tail;
};

struct OSMutexLink {
    OSMutex* next;
    OSMutex* prev;
};

struct OSThread {  // as on the Wii U
    /* 0x000 */ OSContext context;
    /* 0x320 */ u32 tag;
    /* 0x324 */ u8 state;
    /* 0x325 */ u8 attr;
    /* 0x326 */ u16 id;
    /* 0x328 */ s32 suspend;
    /* 0x32C */ OSPriority priority;
    /* 0x330 */ OSPriority base;
    /* 0x334 */ void* val;
    /* 0x338 */ u8 field_0x338[0x35C - 0x338];
    /* 0x35C */ OSThreadQueue* queue;
    /* 0x360 */ OSThreadLink link;
    /* 0x368 */ OSThreadQueue queueJoin;
    /* 0x378 */ OSMutex* mutex;
    /* 0x37C */ OSMutexQueue queueMutex;
    /* 0x384 */ u8 field_0x384[0x38C - 0x384];
    /* 0x38C */ OSThreadLink linkActive;
    /* 0x394 */ u8* stackBase;
    /* 0x398 */ u32* stackEnd;
    /* 0x39C */ u8 field_0x39c[0x6A0 - 0x39C];
};

enum OS_THREAD_STATE {
    OS_THREAD_STATE_READY = 1,
    OS_THREAD_STATE_RUNNING = 2,
    OS_THREAD_STATE_WAITING = 4,
    OS_THREAD_STATE_MORIBUND = 8,
};

#define OS_PRIORITY_MIN 0  // highest
#define OS_PRIORITY_MAX 31 // lowest
#define OS_PRIORITY_IDLE OS_PRIORITY_MAX

#define OS_THREAD_SPECIFIC_MAX 2

#define OS_THREAD_ATTR_DETACH 0x0001u

#define OS_THREAD_STACK_MAGIC 0xDEADBABE

typedef void (*OSSwitchThreadCallback)(OSThread*, OSThread*);
typedef void (*OSIdleFunction)(void*);

void OSInitThreadQueue(OSThreadQueue* queue);
void OSSleepThread(OSThreadQueue* queue);
void OSWakeupThread(OSThreadQueue* queue);
s32 OSSuspendThread(OSThread* thread);
s32 OSResumeThread(OSThread* thread);
OSThread* OSGetCurrentThread(void);
s32 OSEnableScheduler(void);
s32 OSDisableScheduler(void);
void OSCancelThread(OSThread* thread);
void OSClearStack(u8 val);
BOOL OSIsThreadSuspended(OSThread* thread);
BOOL OSIsThreadTerminated(OSThread* thread);
void OSYieldThread(void);
int RVL_OSCreateThread(OSThread* thread, void* (*func)(void*), void* param, void* stack, u32 stackSize, OSPriority priority, u16 attr);
#define OSCreateThread RVL_OSCreateThread
void OSExitThread(void* val);
int RVL_OSJoinThread(OSThread* thread, void* val);  // HD: the one of the Wii U wants another type for val
#define OSJoinThread RVL_OSJoinThread
void OSDetachThread(OSThread* thread);
int OSSetThreadPriority(OSThread* thread, OSPriority priority);
s32 OSGetThreadPriority(OSThread* thread);
OSThread* OSSetIdleFunction(OSIdleFunction idleFunction, void* param, void* stack, u32 stackSize);
OSThread* OSGetIdleFunction(void);
s32 OSCheckActiveThreads(void);
void OSSetThreadSpecific(s32 index, void* ptr);
void* OSGetThreadSpecific(s32 index);

OSSwitchThreadCallback OSSetSwitchThreadCallback(OSSwitchThreadCallback callback);

#define IsSuspended(suspend) (suspend > 0)

#ifdef __cplusplus
}
#endif

#endif
