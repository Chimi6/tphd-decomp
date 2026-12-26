/**
 * m_Do_MemCard.cpp
 * Memory Card Control
 */

#include "m_Do/machine.h" // IWYU pragma: keep

#include "m_Do/m_Do_MemCard.h"
#include "JSystem/JKernel/JKRAssertHeap.h"
#include "JSystem/JKernel/JKRThread.h"
#include "d/d_com_inf_game.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_MemCardRWmng.h"
#include <cstdio>
#include <cstring>

// HD: every slot is a file in the storage of the console, reached through the Wii U's save library.
struct FSClient {
    u8 data[0x1700];
};

struct FSCmdBlock {
    u8 data[0xA80];
};

struct FSStateChangeParams {
    void (*callback)(FSClient* client, FSCmdBlock* block, s32 state, void* param);
    void* param;
    OSMessageQueue* queue;
};

#define FS_ERROR_FLAG_NONE 0
#define FS_ERROR_FLAG_OPEN 8

extern "C" {
extern void* (*MEMAllocFromDefaultHeapEx)(u32 size, s32 align);
extern void (*MEMFreeToDefaultHeap)(void* ptr);

void OSSetThreadName(OSThread* thread, const char* name);

s32 FSAddClient(FSClient* client, u32 errorFlags);
void FSInitCmdBlock(FSCmdBlock* block);
s32 FSCloseFile(FSClient* client, FSCmdBlock* block, s32 handle, u32 errorFlags);
s32 FSGetLastError(FSClient* client);
u32 FSGetErrorCodeForViewer(FSClient* client, FSCmdBlock* block);
void FSSetStateChangeNotification(FSClient* client, FSStateChangeParams* params);

s32 SAVEInit();
void SAVEShutdown();
s32 SAVEInitSaveDir(u8 accountSlot);
s32 SAVEOpenFile(FSClient* client, FSCmdBlock* block, u8 accountSlot, const char* path, const char* mode,
                 s32* handle, u32 errorFlags);
s32 SAVERemove(FSClient* client, FSCmdBlock* block, u8 accountSlot, const char* path, u32 errorFlags);
s32 SAVEFlushQuota(FSClient* client, FSCmdBlock* block, u8 accountSlot, u32 errorFlags);
s32 SAVERollbackQuota(FSClient* client, FSCmdBlock* block, u8 accountSlot, u32 errorFlags);

// nn::act::Initialize and nn::act::GetSlotNo
void Initialize__Q2_2nn3actFv();
u8 GetSlotNo__Q2_2nn3actFv();
}

static FSStateChangeParams l_stateChangeParams;
static u8 MemCardStack[0x2000];
static OSThread MemCardThread;
static FSClient l_client;
static FSCmdBlock l_cmdBlock;
mDoMemCd_Ctrl_c g_mDoMemCd_control;

// d_save.cpp: empties the data that all slots share
void initCommonData(void* o_buffer);

static void getFileName(s16 i_slot, char* o_name) {
    sprintf(o_name, "ZTP%02d.dat", i_slot);
}

static void stateChangeCallback(FSClient* i_client, FSCmdBlock*, s32, void*) {
    FSGetLastError(i_client);

    u32 errorCode = FSGetErrorCodeForViewer(i_client, &l_cmdBlock);
    if (errorCode != 0) {
        mDoHdErrorViewer_c::sInstance->show(errorCode, i_client, 0, 0);
    }
}

// wakes the thread up when the game ends
static void wakeUpCallback(void* i_control) {
    mDoMemCd_Ctrl_c* control = (mDoMemCd_Ctrl_c*)i_control;

    OSLockMutex(&control->mMutex);
    control->field_0x1fc8 = 0;
    control->mCardCommand = mDoMemCd_Ctrl_c::COMM_RESTORE_e;
    OSUnlockMutex(&control->mMutex);
    OSSignalCond(&control->mCond);
}

void mDoMemCd_Ctrl_c::restoreNAND(BOOL i_isCheck) {
    char fileName[20];
    s32 handle;

    field_0x1fc8 = 0;
    u8 account = GetSlotNo__Q2_2nn3actFv();
    getFileName(mSlot, fileName);

    if (SAVEOpenFile(&l_client, &l_cmdBlock, account, fileName, "r", &handle, FS_ERROR_FLAG_OPEN) == 0) {
        u32 size = i_isCheck ? SLOTFILE_CHECK_SIZE : SLOTFILE_SIZE;
        if (mDoMemCdRWm_RestoreNAND(handle, &l_client, &l_cmdBlock, mData, size) == 0) {
            mNandState = NAND_STATE_READ_e;
        } else {
            mNandState = NAND_STATE_AUTHENTICATION_e;
        }
        FSCloseFile(&l_client, &l_cmdBlock, handle, FS_ERROR_FLAG_NONE);
    } else {
        mNandState = NAND_STATE_NO_FILE_e;
    }

    field_0x1fc8 = 1;
}

void mDoMemCd_Ctrl_c::storeNAND() {
    char fileName[20];
    s32 handle;

    field_0x1fc8 = 0;
    u8 account = GetSlotNo__Q2_2nn3actFv();

    if (mNandState == NAND_STATE_NO_FILE_e || mNandState == NAND_STATE_READY_e) {
        getFileName(mSlot, fileName);

        if (SAVEOpenFile(&l_client, &l_cmdBlock, account, fileName, "w", &handle, FS_ERROR_FLAG_OPEN) == 0) {
            if (mDoMemCdRWm_StoreNAND(handle, &l_client, &l_cmdBlock, mData, SLOTFILE_SIZE) == 0) {
                mNandState = NAND_STATE_WRITE_e;
            } else {
                mNandState = NAND_STATE_INSSPACE_e;
            }
            FSCloseFile(&l_client, &l_cmdBlock, handle, FS_ERROR_FLAG_NONE);
        } else {
            mNandState = NAND_STATE_NO_FILE_e;
        }
        SAVEFlushQuota(&l_client, &l_cmdBlock, account, FS_ERROR_FLAG_NONE);
    }

    field_0x1fc8 = 1;
}

void mDoMemCd_Ctrl_c::storeSetUpNAND() {
    field_0x1fc8 = 1;
}

void mDoMemCd_Ctrl_c::eraseNAND() {
    char fileName[20];

    field_0x1fc8 = 0;
    u8 account = GetSlotNo__Q2_2nn3actFv();

    if (mNandState == NAND_STATE_NO_FILE_e || mNandState == NAND_STATE_READY_e) {
        getFileName(mSlot, fileName);

        if (SAVERemove(&l_client, &l_cmdBlock, account, fileName, FS_ERROR_FLAG_OPEN) == 0) {
            mNandState = NAND_STATE_WRITE_e;
        } else {
            mNandState = NAND_STATE_NO_FILE_e;
        }
        SAVEFlushQuota(&l_client, &l_cmdBlock, account, FS_ERROR_FLAG_NONE);
    }

    field_0x1fc8 = 1;
}

void mDoMemCd_Ctrl_c::copyNAND() {
    char fileName[20];
    s32 handle;

    field_0x1fc8 = 0;
    u8 account = GetSlotNo__Q2_2nn3actFv();

    if (mNandState == NAND_STATE_NO_FILE_e || mNandState == NAND_STATE_READY_e) {
        getFileName(mSlot, fileName);
        s32 result = SAVEOpenFile(&l_client, &l_cmdBlock, account, fileName, "r", &handle, FS_ERROR_FLAG_OPEN);
        mNandState = NAND_STATE_NOENT_e;

        if (result == 0) {
            result = mDoMemCdRWm_RestoreNAND(handle, &l_client, &l_cmdBlock, mData, SLOTFILE_SIZE);
            FSCloseFile(&l_client, &l_cmdBlock, handle, FS_ERROR_FLAG_NONE);

            if (result == 0) {
                mNandState = NAND_STATE_INSSPACE_e;
                getFileName(mCopyToSlot, fileName);

                if (SAVEOpenFile(&l_client, &l_cmdBlock, account, fileName, "w", &handle, FS_ERROR_FLAG_OPEN) == 0) {
                    result = mDoMemCdRWm_StoreNAND(handle, &l_client, &l_cmdBlock, mData, SLOTFILE_SIZE);
                    FSCloseFile(&l_client, &l_cmdBlock, handle, FS_ERROR_FLAG_NONE);

                    if (result == 0) {
                        mNandState = NAND_STATE_WRITE_e;
                        SAVEFlushQuota(&l_client, &l_cmdBlock, account, FS_ERROR_FLAG_NONE);
                        field_0x1fc8 = 1;
                        return;
                    }
                }
            }
        }

        SAVERollbackQuota(&l_client, &l_cmdBlock, account, FS_ERROR_FLAG_NONE);
    }

    field_0x1fc8 = 1;
}

void mDoMemCd_Ctrl_c::restoreCommonNAND() {
    s32 handle = -1;

    field_0x1fc8 = 0;
    u8 account = GetSlotNo__Q2_2nn3actFv();

    if (SAVEOpenFile(&l_client, &l_cmdBlock, account, "COMMON.dat", "r", &handle, FS_ERROR_FLAG_OPEN) == 0) {
        if (mDoMemCdRWm_RestoreNAND(handle, &l_client, &l_cmdBlock, mData, COMMONFILE_SIZE) == 0) {
            mNandState = NAND_STATE_READ_e;
        } else {
            mNandState = NAND_STATE_AUTHENTICATION_e;
        }
        FSCloseFile(&l_client, &l_cmdBlock, handle, FS_ERROR_FLAG_NONE);
    } else {
        mNandState = NAND_STATE_NO_FILE_e;
    }

    field_0x1fc8 = 1;
}

void mDoMemCd_Ctrl_c::storeCommonNAND() {
    s32 handle;

    if (mNandState == NAND_STATE_NO_FILE_e || mNandState == NAND_STATE_READY_e) {
        field_0x1fc8 = 0;
        u8 account = GetSlotNo__Q2_2nn3actFv();

        if (SAVEOpenFile(&l_client, &l_cmdBlock, account, "COMMON.dat", "w", &handle, FS_ERROR_FLAG_OPEN) == 0) {
            if (mDoMemCdRWm_StoreNAND(handle, &l_client, &l_cmdBlock, mData, COMMONFILE_SIZE) == 0) {
                mNandState = NAND_STATE_WRITE_e;
            } else {
                mNandState = NAND_STATE_INSSPACE_e;
            }
            FSCloseFile(&l_client, &l_cmdBlock, handle, FS_ERROR_FLAG_NONE);
        } else {
            mNandState = NAND_STATE_NO_FILE_e;
        }
        SAVEFlushQuota(&l_client, &l_cmdBlock, account, FS_ERROR_FLAG_NONE);
    }

    field_0x1fc8 = 1;
}

void mDoMemCd_Ctrl_c::main(mDoHdThreadListener_c* i_listener) {
    do {
        OSLockMutex(&mMutex);
        while (mCardCommand == COMM_NONE_e) {
            OSWaitCond(&mCond, &mMutex);
        }
        OSUnlockMutex(&mMutex);

        switch (mCardCommand) {
        case COMM_RESTORE_e:
            field_0x1fc8 = 1;
            break;
        case COMM_RESTORE_NAND_e:
            restoreNAND(FALSE);
            break;
        case COMM_CHECK_NAND_e:
            restoreNAND(TRUE);
            break;
        case COMM_STORE_NAND_e:
            storeNAND();
            break;
        case COMM_STORE_SETUP_NAND_e:
            storeSetUpNAND();
            break;
        case COMM_ERASE_NAND_e:
            eraseNAND();
            break;
        case COMM_COPY_NAND_e:
            copyNAND();
            break;
        case COMM_RESTORE_COMMON_NAND_e:
            restoreCommonNAND();
            break;
        case COMM_STORE_COMMON_NAND_e:
            storeCommonNAND();
            break;
        }

        OSLockMutex(&mMutex);
        mCardCommand = COMM_NONE_e;
        OSUnlockMutex(&mMutex);

        if (mDoHdThreadListener_c::sIsPause) {
            i_listener->wait();
        }
    } while (!mDoHdThreadListener_c::sIsExit);
}

static void startThread(mDoHdThreadListener_c* i_listener) {
    FSAddClient(&l_client, FS_ERROR_FLAG_NONE);
    l_stateChangeParams.callback = stateChangeCallback;
    l_stateChangeParams.param = NULL;
    l_stateChangeParams.queue = NULL;
    FSSetStateChangeNotification(&l_client, &l_stateChangeParams);
    FSInitCmdBlock(&l_cmdBlock);

    g_mDoMemCd_control.main(i_listener);

    mDoHdErrorViewer_c::remove();
    SAVEShutdown();
}

static int mDoMemCd_main(void*) {
    { JKRThread thread(OSGetCurrentThread(), 0); }
    JKRSetCurrentHeap(mDoExt_getAssertHeap());

    mDoHdThreadListener_c listener(wakeUpCallback, &g_mDoMemCd_control);
    Initialize__Q2_2nn3actFv();
    u8 account = GetSlotNo__Q2_2nn3actFv();
    SAVEInit();

    s32 result = SAVEInitSaveDir(account);
    if (result != 0) {
        OSReport("WiiUSaveStorageManager(): SAVEInitSaveDir() call FAILED! result=%d\n", result);

        u32 errorCode = FSGetErrorCodeForViewer(&l_client, &l_cmdBlock);
        if (errorCode != 0) {
            mDoHdErrorViewer_c::sInstance->show(errorCode, &l_client, 0, 0);
        }
    }

    startThread(&listener);
    return 0;
}

mDoMemCd_Ctrl_c::mDoMemCd_Ctrl_c() {
    mData = (u8*)MEMAllocFromDefaultHeapEx(SLOTFILE_SIZE, 0x200);
}

mDoMemCd_Ctrl_c::~mDoMemCd_Ctrl_c() {
    MEMFreeToDefaultHeap(mData);
}

void mDoMemCd_Ctrl_c::ThdInit() {
    mCopyToPos = 0;
    mProbeStat = 2;
    mDoHdErrorViewer_c::create();
    mCardState = CARD_STATE_NO_CARD_e;
    mSlot = -1;
    mCardCommand = COMM_NONE_e;
    mCopyToSlot = -1;
    mChannel = 0;

    OSInitMutex(&mMutex);
    OSInitCond(&mCond);

    OSPriority priority = OSGetThreadPriority(OSGetCurrentThread());
    OSCreateThread(&MemCardThread, (void* (*)(void*))mDoMemCd_main, NULL,
                   MemCardStack + sizeof(MemCardStack), sizeof(MemCardStack), priority + 1, 8);
    OSSetThreadName(&MemCardThread, "mDoMemCard");
    OSResumeThread(&MemCardThread);
}

void mDoMemCd_Ctrl_c::load(u16 i_slot, BOOL i_isCheck) {
    if (OSTryLockMutex(&mMutex)) {
        field_0x1fc8 = 0;
        mCardCommand = i_isCheck ? COMM_CHECK_NAND_e : COMM_RESTORE_NAND_e;
        mSlot = i_slot;
        OSUnlockMutex(&mMutex);
        OSSignalCond(&mCond);
    }
}

void mDoMemCd_Ctrl_c::save(u16 i_slot, void* i_buffer, u32 i_size) {
    if (OSTryLockMutex(&mMutex)) {
        memcpy(mData, i_buffer, i_size);
        mSlot = i_slot;
        field_0x1fc8 = 0;
        mCardCommand = COMM_STORE_NAND_e;
        OSUnlockMutex(&mMutex);
        OSSignalCond(&mCond);
    }
}

s32 mDoMemCd_Ctrl_c::SaveSyncNAND() {
    s32 result = 0;

    if (field_0x1fc8 == 0) {
        return 0;
    }

    if (OSTryLockMutex(&mMutex)) {
        if (mNandState == NAND_STATE_WRITE_e) {
            mNandState = NAND_STATE_READY_e;
            result = 1;
        } else {
            result = 2;
        }
        OSUnlockMutex(&mMutex);
    }

    return result;
}

s32 mDoMemCd_Ctrl_c::LoadSync(int* o_slot, void* i_buffer, u32 i_size) {
    s32 result = 0;
    *o_slot = mSlot;

    if (field_0x1fc8 == 0) {
        return 0;
    }

    if (OSTryLockMutex(&mMutex)) {
        if (mNandState == NAND_STATE_READ_e) {
            memcpy(i_buffer, mData, i_size);
            mNandState = NAND_STATE_READY_e;
            result = 1;
        } else if (mNandState == NAND_STATE_NO_FILE_e) {
            g_dComIfG_gameInfo.info.initdata_to_card((char*)i_buffer, 0);
            mDoMemCdRWm_SetCheckSumGameData((u8*)i_buffer);
            mNandState = NAND_STATE_READY_e;
            result = 1;
        } else {
            result = 2;
        }
        OSUnlockMutex(&mMutex);
    }

    return result;
}

s32 mDoMemCd_Ctrl_c::chekNANDFile() {
    mNandState = NAND_STATE_READY_e;
    return 1;
}

void mDoMemCd_Ctrl_c::erase(u16 i_slot) {
    if (OSTryLockMutex(&mMutex)) {
        mSlot = i_slot;
        field_0x1fc8 = 0;
        mCardCommand = COMM_ERASE_NAND_e;
        OSUnlockMutex(&mMutex);
        OSSignalCond(&mCond);
    }
}

void mDoMemCd_Ctrl_c::copy(u16 i_from, u16 i_to) {
    if (OSTryLockMutex(&mMutex)) {
        mSlot = i_from;
        mCopyToSlot = i_to;
        mCardCommand = COMM_COPY_NAND_e;
        field_0x1fc8 = 0;
        OSUnlockMutex(&mMutex);
        OSSignalCond(&mCond);
    }
}

u32 mDoMemCd_Ctrl_c::getStatusNAND() {
    u32 status;

    if (OSTryLockMutex(&mMutex)) {
        switch (mNandState) {
        case NAND_STATE_AUTHENTICATION_e:
            status = 4;
            break;
        case NAND_STATE_READY_e:
            status = 1;
            break;
        case NAND_STATE_NO_FILE_e:
            status = 0;
            break;
        case NAND_STATE_READ_e:
            status = 2;
            break;
        case NAND_STATE_WRITE_e:
            status = 3;
            break;
        case NAND_STATE_FORMAT_e:
            status = 6;
            break;
        case NAND_STATE_BROKEN_e:
            status = 5;
            break;
        case NAND_STATE_INSSPACE_e:
            status = 7;
            break;
        case NAND_STATE_NOENT_e:
            status = 8;
            break;
        case NAND_STATE_FATAL_ERROR_e:
            status = 9;
            break;
        case NAND_STATE_10_e:
            status = 10;
            break;
        }
        OSUnlockMutex(&mMutex);
        return status;
    }

    return 10;
}

void mDoMemCd_Ctrl_c::loadCommon() {
    if (OSTryLockMutex(&mMutex)) {
        field_0x1fc8 = 0;
        mCardCommand = COMM_RESTORE_COMMON_NAND_e;
        OSUnlockMutex(&mMutex);
        OSSignalCond(&mCond);
    }
}

void mDoMemCd_Ctrl_c::saveCommon(void* i_buffer) {
    if (OSTryLockMutex(&mMutex)) {
        memset(mData, 0, COMMONFILE_SIZE);
        memcpy(mData, i_buffer, COMMONDATA_SIZE);
        mDoMemCdRWm_SetCheckSumCommonData(mData);
        field_0x1fc8 = 0;
        mCardCommand = COMM_STORE_COMMON_NAND_e;
        OSUnlockMutex(&mMutex);
        OSSignalCond(&mCond);
    }
}

s32 mDoMemCd_Ctrl_c::SaveSyncCommon() {
    if (field_0x1fc8 == 0) {
        return 0;
    }

    s32 result = 0;
    if (OSTryLockMutex(&mMutex)) {
        if (mNandState == NAND_STATE_WRITE_e) {
            mNandState = NAND_STATE_READY_e;
            result = 1;
        } else {
            result = 2;
        }
        OSUnlockMutex(&mMutex);
    }

    return result;
}

s32 mDoMemCd_Ctrl_c::LoadSyncCommon(void* o_buffer) {
    if (field_0x1fc8 == 0) {
        return 0;
    }

    s32 result = 0;
    if (OSTryLockMutex(&mMutex)) {
        initCommonData(o_buffer);

        if (mNandState == NAND_STATE_READ_e || mNandState == NAND_STATE_NO_FILE_e) {
            if (mNandState == NAND_STATE_READ_e && mDoMemCdRWm_TestCheckSumCommonData(mData)) {
                memcpy(o_buffer, mData, COMMONDATA_SIZE);
            }
            mNandState = NAND_STATE_READY_e;
            result = 1;
        } else {
            result = 2;
        }
        OSUnlockMutex(&mMutex);
    }

    return result;
}

// puts the loaded slot, or a new one, right into the state of the game
s32 mDoMemCd_Ctrl_c::LoadSyncToGame(BOOL i_isInit) {
    s32 result = i_isInit;  // HD: what comes back when the thread is busy

    if (field_0x1fc8 == 0) {
        return 0;
    }

    if (OSTryLockMutex(&mMutex)) {
        if (i_isInit || mNandState == NAND_STATE_NO_FILE_e) {
            g_dComIfG_gameInfo.info.initdata_to_card((char*)mData, 0);
            g_dComIfG_gameInfo.info.card_to_memory((char*)mData, 0);
            result = 1;
        } else if (mNandState == NAND_STATE_READ_e || mNandState == NAND_STATE_READY_e) {
            g_dComIfG_gameInfo.info.card_to_memory((char*)mData, 0);
            result = 1;
        } else {
            result = 2;
        }
        OSUnlockMutex(&mMutex);
    }

    return result;
}
