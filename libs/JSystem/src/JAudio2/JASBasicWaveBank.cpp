#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JAudio2/JASBasicWaveBank.h"
#include "JSystem/JAudio2/JASCalc.h"
#include "JSystem/JAudio2/JASMutex.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "JSystem/JUtility/JUTAssert.h"
#include <stdint.h>

JASBasicWaveBank::JASBasicWaveBank() {
    mWaveTable = NULL;
    mWaveGroupArray = NULL;
    mHandleCount = 0;
    mGroupCount = 0;
    OSInitMutex(&field_0x4);
}

JASBasicWaveBank::~JASBasicWaveBank() {
    delete[] mWaveTable;
    for (u32 i = 0; i < mGroupCount; i++) {
        delete mWaveGroupArray[i];
    }
    delete[] mWaveGroupArray;
}

JASBasicWaveBank::TWaveGroup* JASBasicWaveBank::getWaveGroup(u32 param_0) {
    if (param_0 >= mGroupCount) {
        return NULL;
    }
    return mWaveGroupArray[param_0];
}

void JASBasicWaveBank::setGroupCount(u32 param_0, JKRHeap* param_1) {
    for (u32 i = 0; i < mGroupCount; i++) {
        delete mWaveGroupArray[i];
    }
    delete[] mWaveGroupArray;
    mGroupCount = (u16)param_0;
    mWaveGroupArray = new (param_1, 0) TWaveGroup*[param_0];
    JUT_ASSERT(62, mWaveGroupArray != NULL);
    for (u32 i = 0; i < mGroupCount; i++) {
        mWaveGroupArray[i] = new (param_1, 0) TWaveGroup(this);
    }
}

void JASBasicWaveBank::setWaveTableSize(u32 param_0, JKRHeap* param_1) {
    delete[] mWaveTable;
    mWaveTable = new (param_1, 0) TGroupWaveInfo*[param_0];
    JUT_ASSERT(92, mWaveTable != NULL);
    JASCalc::bzero(mWaveTable, param_0 * sizeof(TGroupWaveInfo*));
    mHandleCount = (u16)param_0;
}

void JASBasicWaveBank::incWaveTable(JASBasicWaveBank::TWaveGroup const* param_0) {
    JASMutexLock lock(&field_0x4);
    for (u32 i = 0; i < param_0->getWaveCount(); i++) {
        TGroupWaveInfo** head = &mWaveTable[param_0->getWaveID(i)];
        TGroupWaveInfo* info = &param_0->mCtrlWaveArray[i];
        info->mPrev = NULL;
        info->mNext = *head;
        if (*head != NULL) {
            (*head)->mPrev = info;
        }
        *head = info;
    }
}

void JASBasicWaveBank::decWaveTable(JASBasicWaveBank::TWaveGroup const* param_0) {
    JASMutexLock lock(&field_0x4);
    for (u32 i = 0; i < param_0->getWaveCount(); i++) {
        TGroupWaveInfo** head = &mWaveTable[param_0->getWaveID(i)];
        for (TGroupWaveInfo* info = *head; info != NULL; info = info->mNext) {
            if (info == &param_0->mCtrlWaveArray[i]) {
                if (info->mPrev == NULL) {
                    *head = info->mNext;
                } else {
                    info->mPrev->mNext = info->mNext;
                }
                if (info->mNext != NULL) {
                    info->mNext->mPrev = info->mPrev;
                }
                break;
            }
        }
    }
}

JASWaveHandle* JASBasicWaveBank::getWaveHandle(u32 param_0) const {
    if (param_0 >= mHandleCount) {
        return NULL;
    }
    if (mWaveTable[param_0] == NULL) {
        return NULL;
    }
    return &mWaveTable[param_0]->mHandle;
}

JASBasicWaveBank::TWaveGroup::TWaveGroup(JASBasicWaveBank* bank) {
    mBank = bank;
    mCtrlWaveArray = NULL;
    mWaveCount = 0;
}

JASBasicWaveBank::TWaveGroup::~TWaveGroup() {
    delete[] mCtrlWaveArray;
}

void JASBasicWaveBank::TWaveGroup::setWaveCount(u32 param_0, JKRHeap* param_1) {
    delete[] mCtrlWaveArray;
    mWaveCount = (u16)param_0;
    mCtrlWaveArray = new (param_1, 0) TGroupWaveInfo[param_0];
    JUT_ASSERT(255, mCtrlWaveArray != NULL);
    for (u32 i = 0; i < param_0; i++) {
        mCtrlWaveArray[i].mHandle.mHeap = &mHeap;
        mCtrlWaveArray[i].mHandle.field_0x4.field_0x20 = &_48;
    }
}

void JASBasicWaveBank::TWaveGroup::setWaveInfo(int index, u16 waveID, JASWaveInfo const& info) {
    TGroupWaveInfo* wave = &mCtrlWaveArray[index];
    wave->mWaveID = waveID;
    wave->mHandle.field_0x4 = info;
    wave->mHandle.field_0x4.field_0x20 = &_48;
}

void JASBasicWaveBank::TWaveGroup::onLoadDone() {
    JUT_ASSERT(286, mBank);
    mBank->incWaveTable(this);
}

void JASBasicWaveBank::TWaveGroup::onEraseDone() {
    JUT_ASSERT(292, mBank);
    mBank->decWaveTable(this);
}


u32 JASBasicWaveBank::TWaveGroup::getWaveID(int index) const {
    JUT_ASSERT(298, index < mWaveCount);
    JUT_ASSERT(299, index >= 0);
    return mCtrlWaveArray[index].mWaveID;
}

int JASBasicWaveBank::TWaveHandle::getWavePtr() const {
    JUT_ASSERT(313, mHeap);
    void* base = mHeap->getBase();
    if (base == 0) {
        return 0;
    }
    return (intptr_t)base + field_0x4.mOffsetStart;
}
