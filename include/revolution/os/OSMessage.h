#ifndef _REVOLUTION_OSMESSAGE_H_
#define _REVOLUTION_OSMESSAGE_H_

#include <revolution/os/OSThread.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void* OSMessage;

// HD: a queue keeps 16 bytes a message, the game only uses the first word of them
typedef struct {
    OSMessage message;
    u32 args[3];
} OSMessageSlot;

#define OS_MESSAGE_NOBLOCK 0
#define OS_MESSAGE_BLOCK   1

typedef struct {
    u32 tag;  // the Wii U puts three words in front
    const char* name;
    u32 reserved;
    OSThreadQueue queueSend;
    OSThreadQueue queueReceive;
    void* msgArray;
    s32 msgCount;
    s32 firstIndex;
    s32 usedCount;
} OSMessageQueue;

void OSInitMessageQueue(OSMessageQueue* mq, void* msgArray, s32 msgCount);
int OSSendMessage(OSMessageQueue* mq, void* msg, s32 flags);
int OSReceiveMessage(OSMessageQueue* mq, void* msg, s32 flags);
// HD: the game calls these, which keep the Wii's messages of one word
int RVL_OSSendMessage(OSMessageQueue* mq, void* msg, s32 flags);
int RVL_OSReceiveMessage(OSMessageQueue* mq, OSMessage* msg, s32 flags);
#define OSSendMessage RVL_OSSendMessage
#define OSReceiveMessage RVL_OSReceiveMessage
int OSJamMessage(OSMessageQueue* mq, void* msg, s32 flags);

#ifdef __cplusplus
}
#endif

#endif // _REVOLUTION_OSMESSAGE_H_
