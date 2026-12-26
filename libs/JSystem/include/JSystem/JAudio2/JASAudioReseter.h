#ifndef JASAUDIORESETER_H
#define JASAUDIORESETER_H

#include <types.h>

/**
 * @ingroup jsystem-jaudio
 * 
 */
struct JASAudioReseter {
    JASAudioReseter();
    ~JASAudioReseter();
    bool start(u32, bool);
    void resume();
    s32 checkDone() const;
    void finish();  // HD: new
    s32 calc();
    static s32 callback(void*);

    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ f32 mChannelLevel;  // HD: new
    /* 0x8 */ f32 mDSPLevel;
    /* 0xC */ s32 mDoneFlag;
    /* 0x10 */ bool mThreadStopFlag;
};  // Size: 0x14

#endif /* JASAUDIORESETER_H */
