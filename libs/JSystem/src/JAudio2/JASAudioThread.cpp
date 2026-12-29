#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JAudio2/JASAudioThread.h"
#include "JSystem/JAudio2/JASAiCtrl.h"
#include "JSystem/JAudio2/JASDriverIF.h"
#include "JSystem/JAudio2/JASChannel.h"
#include "JSystem/JAudio2/JASDSPChannel.h"
#include "JSystem/JAudio2/JASDSPInterface.h"
#include "JSystem/JAudio2/JASHeapCtrl.h"
#include "JSystem/JAudio2/JASProbe.h"
#include "JSystem/JAudio2/JASReport.h"
#include "JSystem/JKernel/JKRSolidHeap.h"
#include "m_Do/m_Do_hd_system.h"
#include <os.h>
#include <stdint.h>

JASAudioThread::JASAudioThread(int stackSize, int msgCount, u32 threadPriority)
    : 
    JKRThread(JASDram, threadPriority, msgCount, stackSize, 4),
    JASGlobalInstance<JASAudioThread>(true)
{
    sbPauseFlag = false;
    OSSetThreadName(getThreadRecord(), "JASAudioThread");
    OSInitThreadQueue(&sThreadQueue);
    OSInitEvent(&sInitEvent, 0, 0);
}

void JASAudioThread::create(s32 threadPriority) {
#if PLATFORM_GCN
    const int size = 0x1400;
#else
    const int size = 0x2800;
#endif
    JASAudioThread* pAudioThread = new (JASDram, 0) JASAudioThread(threadPriority, 0x10, size);
    JUT_ASSERT(46, pAudioThread);
    JKRHeap* pCurrentHeap = JKRGetSystemHeap();
    JUT_ASSERT(48, pCurrentHeap);
    pAudioThread->setCurrentHeap(pCurrentHeap);
    pAudioThread->resume();
}

void JASAudioThread::stop() {
    jamMessageBlock((void*)AUDIOMSG_STOP);
}

volatile int JASAudioThread::snIntCount;

OSEvent JASAudioThread::sInitEvent;

// HD: the callbacks of AX and of the change between foreground and background
void JASAudioThread::DSPCallback(void*) {
    getInstance()->sendMessage((void*)AUDIOMSG_DSP);
}

// HD: until the thread has set up the sound
void JASAudioThread::waitInit() {
    OSWaitEvent(&sInitEvent);
}

void JASAudioThread::DMACallback(AXDeviceFinalMixData* mix) {
    JASDriver::updateTvDac(mix);
    JASDriver::updateDacCallback();
    getInstance()->sendMessage((void*)AUDIOMSG_DMA);
}

void JASAudioThread::padDMACallback(AXDeviceFinalMixData* mix) {
    JASDriver::updatePadDac(mix);
}

#undef OSSendMessage
extern "C" int OSSendMessage(OSMessageQueue* mq, void* msg, s32 flags);

void JASAudioThread::wakeCallback(void* queue) {
    OSMessageSlot slot;
    slot.message = (void*)AUDIOMSG_WAKE;
    OSSendMessage((OSMessageQueue*)queue, &slot, 3);
}

void* JASAudioThread::run() {
    JKRHeap::setCurrentHeap(JKRGetSystemHeap());
    OSInitFastCast();
    JASDriver::initAI();
    JASDsp::boot(DSPCallback);
    JASDriver::startDMA(DMACallback, padDMACallback);
    JASDsp::initBuffer();
    JASDSPChannel::initAll();

    JASPoolAllocObject_MultiThreaded<JASChannel>::newMemPool(0x48);
    OSSignalEvent(&sInitEvent);

    mDoHdThreadListener_c listener(wakeCallback, getMessageQueue());
    while (true) {
        u32 msg = (u32)waitMessageBlock();
        if (mDoHdThreadListener_c::sIsPause) {
            JASDriver::stopDMA();
            JASProbe::stop(4);
            if (mDoHdThreadListener_c::sIsPause) {
                listener.wait();
            }
            if (mDoHdThreadListener_c::sIsExit) {
                msg = AUDIOMSG_STOP;
            } else {
                JASDriver::startDMA(DMACallback, padDMACallback);
            }
        }
        switch (msg) {
        case AUDIOMSG_DMA:
            if (snIntCount == 0) {
                JASDriver::finishDSPFrame();
            }
            break;

        case AUDIOMSG_DSP:
            snIntCount -= 1;
            if (snIntCount == 0) {
                JASProbe::stop(7);
                JASDriver::finishDSPFrame();
            } else {
                JASProbe::start(2, "SFR_DSP");
                JASDriver::updateDSP();
                JASProbe::stop(2);
            }
            break;

        case AUDIOMSG_STOP:
            return NULL;
        }
    }
}
