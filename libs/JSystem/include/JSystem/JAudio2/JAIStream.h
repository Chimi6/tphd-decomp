#ifndef JAISTREAM_H
#define JAISTREAM_H

#include "JSystem/JAudio2/JAISound.h"
#include "JSystem/JAudio2/JASAramStream.h"
#include "JSystem/JSupport/JSUList.h"

class JAIStreamMgr;

/**
 * @ingroup jsystem-jaudio
 * 
 */
class JAIStream : public JAISound, public JSULink<JAIStream>, public JASPoolAllocObject<JAIStream> {
public:
    struct TInner {
        JASAramStream aramStream_;
    };

    JAIStream(JAIStreamMgr* streamMgr, JAISoundStrategyMgr<JAIStream>* soundStrategyMgr);
    void JAIStreamMgr_startID_(JAISoundID id, s32 streamFileEntry,
                                              const JGeometry::TVec3<f32>* posPtr, JAIAudience* audience,
                                              int category);
    bool prepare_prepareStream_();
    void prepare_();
    void prepare_startStream_();
    void JAIStreamMgr_mixOut_(const JASSoundParams& inParams, JAISoundActivity activity);
    void die_JAIStream_();
    bool JAISound_tryDie_();
    void JAIStreamMgr_calc_();
    s32 getNumChild() const;
    JAISoundChild* getChild(int index);
    void releaseChild(int index);
    JASTrack* getTrack();
    JASTrack* getChildTrack(int);
    JAIStream* asStream();
    JAITempoMgr* getTempoMgr();

    void* JAIStreamMgr_getAramAddr_() const { return streamAramAddr_; }

    static const int NUM_CHILDREN = 6;

    /* 0x0A8 */ TInner inner_;
    /* 0x3AC */ int field_0x290;
    /* 0x3B0 */ s32 field_0x294;
    /* 0x3B4 */ int field_0x298;
    /* 0x3B8 */ void* streamAramAddr_;
    /* 0x3BC */ JAISoundChild* children_[NUM_CHILDREN];
    /* 0x3D4 */ JAIStreamMgr* streamMgr_;
    /* 0x3D8 */ JAISoundStrategyMgr__unknown<JAIStream>* field_0x2bc;
    /* 0x3DC */ JAISoundStrategyMgr<JAIStream>* field_0x2c0;
    /* 0x3E0 */ bool field_0x2c4;
    /* 0x3E1 */ u8 field_0x2c5;
    /* 0x3E2 */ u8 field_0x2c6;
};

#endif /* JAISTREAM_H */
