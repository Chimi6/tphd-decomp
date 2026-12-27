#ifndef JASBASICWAVEBANK_H
#define JASBASICWAVEBANK_H

#include "JSystem/JAudio2/JASWaveArcLoader.h"
#include "JSystem/JAudio2/JASWaveInfo.h"

/**
 * @ingroup jsystem-jaudio
 * 
 */
struct JASBasicWaveBank : public JASWaveBank {
    struct TWaveHandle : public JASWaveHandle {
        TWaveHandle() { mHeap = NULL; }
        virtual int getWavePtr() const;
        virtual const JASWaveInfo* getWaveInfo() const { return &field_0x4; }
        bool compareHeap(JASHeap* heap) const { return mHeap == heap;}

        /* 0x04 */ JASWaveInfo field_0x4;
        /* 0x2C */ JASHeap* mHeap;
    };

    // HD: every group has handles of its own; those of one wave ID form a list
    struct TGroupWaveInfo {
        TGroupWaveInfo() {
            mWaveID = 0;
            mNext = NULL;
            mPrev = NULL;
        }

        /* 0x00 */ TWaveHandle mHandle;
        /* 0x30 */ u32 mWaveID;
        /* 0x34 */ TGroupWaveInfo* mNext;
        /* 0x38 */ TGroupWaveInfo* mPrev;
    };

    struct TWaveGroup : JASWaveArc {
        TWaveGroup(JASBasicWaveBank*);
        virtual ~TWaveGroup();
        void setWaveCount(u32, JKRHeap*);
        void setWaveInfo(int, u16, JASWaveInfo const&);
        virtual void onLoadDone();
        virtual void onEraseDone();
        u32 getWaveID(int) const;

        /* 0x9C */ JASBasicWaveBank* mBank;
        /* 0xA0 */ TGroupWaveInfo* mCtrlWaveArray;
        /* 0xA4 */ u32 mWaveCount;

        u32 getWaveCount() const { return mWaveCount; }
    };

    JASBasicWaveBank();
    ~JASBasicWaveBank();
    TWaveGroup* getWaveGroup(u32);
    void setGroupCount(u32, JKRHeap*);
    void setWaveTableSize(u32, JKRHeap*);
    void incWaveTable(JASBasicWaveBank::TWaveGroup const*);
    void decWaveTable(JASBasicWaveBank::TWaveGroup const*);
    JASWaveHandle* getWaveHandle(u32) const;
    JASWaveArc* getWaveArc(u32 param_0) { return getWaveGroup(param_0); }
    u32 getArcCount() const { return mGroupCount; }

    /* 0x04 */ OSMutex field_0x4;
    /* 0x30 */ TGroupWaveInfo** mWaveTable;
    /* 0x34 */ u32 mHandleCount;
    /* 0x38 */ TWaveGroup** mWaveGroupArray;
    /* 0x3C */ u32 mGroupCount;
};

#endif /* JASBASICWAVEBANK_H */
