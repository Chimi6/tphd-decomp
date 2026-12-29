#ifndef JASAUDIOTHREAD_H
#define JASAUDIOTHREAD_H

#include "JSystem/JAudio2/JASGadget.h"
#include "JSystem/JAudio2/JASAiCtrl.h"
#include "JSystem/JKernel/JKRThread.h"

extern "C" {
struct OSEvent {
    u32 tag;
    const char* name;
    u32 reserved;
    s32 value;
    OSThreadQueue queue;
    s32 mode;
};

void OSInitEvent(OSEvent* event, int value, int mode);
void OSSignalEvent(OSEvent* event);
void OSWaitEvent(OSEvent* event);
void OSSetThreadName(OSThread* thread, const char* name);
}

enum JASAudioMessage {
	AUDIOMSG_DSP  = 1,  // HD: one higher than before
	AUDIOMSG_DMA  = 2,
	AUDIOMSG_STOP = 3,
	AUDIOMSG_WAKE = 4,  // HD: the game leaves or enters the foreground
};

/**
 * @ingroup jsystem-jaudio
 * 
 */
struct JASAudioThread : public JKRThread, public JASGlobalInstance<JASAudioThread> {
    JASAudioThread(int, int, u32);
    static void create(s32);
    void stop();
    virtual void* run();
    static void DMACallback(AXDeviceFinalMixData*);
    static void padDMACallback(AXDeviceFinalMixData*);  // HD: new
    static void wakeCallback(void*);  // HD: new
    static void DSPCallback(void*);
    static void waitInit();  // HD: new
    virtual ~JASAudioThread() {}

    static JASAudioThread* getThreadPointer() { return getInstance(); }
    static int getDSPSyncCount() { return snIntCount; }
    static void setDSPSyncCount(u32 param_0) { snIntCount = param_0; }

	/* 0x7c */ OSThreadQueue sThreadQueue;
	/* 0x84 */ bool sbPauseFlag;        // type unsure
	
    static volatile int snIntCount; // type unsure
    static OSEvent sInitEvent;  // HD: new, set when the thread is ready
};

#endif /* JASAUDIOTHREAD_H */
