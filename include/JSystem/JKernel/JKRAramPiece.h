#ifndef JKRARAMPIECE_H
#define JKRARAMPIECE_H

#include "JSystem/JSupport/JSUList.h"
#ifdef __REVOLUTION_SDK__
#include <revolution/aralt.h>
#include <revolution/os.h>
#else
#include <dolphin/ar.h>
#include <dolphin/os.h>
#endif

class JKRAramBlock;
class JKRDecompCommand;

/**
 * @ingroup jsystem-jkernel
 * 
 */
class JKRAMCommand {
public:
    typedef void (*AsyncCallback)(u32);

    JKRAMCommand();
    ~JKRAMCommand();

public:
    /* 0x00 */ u32 mRequest;  // HD: nothing of the ARAM queue is left
    /* 0x04 */ JSULink<JKRAMCommand> mPieceLink;
    /* 0x14 */ JSULink<JKRAMCommand> field_0x30;

    /* 0x24 */ s32 mTransferDirection;
    /* 0x28 */ u32 mDataLength;
    /* 0x2C */ u32 mSrc;
    /* 0x30 */ u32 mDst;
    /* 0x34 */ JKRAramBlock* mAramBlock;
    /* 0x38 */ u32 field_0x54;
    /* 0x3C */ AsyncCallback mCallback;
    /* 0x40 */ OSMessageQueue* field_0x5C;
    /* 0x44 */ s32 field_0x60;
    /* 0x48 */ JKRDecompCommand* mDecompCommand;
    /* 0x4C */ OSMessageQueue mMessageQueue;
    /* 0x88 */ OSMessageSlot mMessage;
    /* 0x98 */ void* field_0x8C;
    /* 0x9C */ void* field_0x90;
    /* 0xA0 */ void* field_0x94;
};

struct JKRAramCommand {
    s32 field_0x00;
    void* command;

    void setting(int param_1, void* param_2) {
        field_0x00 = param_1;
        command = param_2;
    }
};

/**
 * @ingroup jsystem-jkernel
 * 
 */
class JKRAramPiece {
public:
    static OSMutex mMutex;
    // TODO: fix type
    static JSUList<JKRAMCommand> sAramPieceCommandList;

public:
    static JKRAMCommand* prepareCommand(int, u32, u32, u32, JKRAramBlock*,
                                        JKRAMCommand::AsyncCallback);
    static void sendCommand(JKRAMCommand*);

    static JKRAMCommand* orderAsync(int, u32, u32, u32, JKRAramBlock*, JKRAMCommand::AsyncCallback);
    static BOOL sync(JKRAMCommand*, int);
    static BOOL orderSync(int, u32, u32, u32, JKRAramBlock*);
    static void startDMA(JKRAMCommand*);
    static void doneDMA(u32);

private:
    static void lock() { OSLockMutex(&mMutex); }
    static void unlock() { OSUnlockMutex(&mMutex); }
};

inline void JKRAramPcs_SendCommand(JKRAMCommand* command) {
    JKRAramPiece::sendCommand(command);
}

inline BOOL JKRAramPcs(int direction, u32 source, u32 destination, u32 length,
                       JKRAramBlock* block) {
    return JKRAramPiece::orderSync(direction, source, destination, length, block);
}

#endif /* JKRARAMPIECE_H */
