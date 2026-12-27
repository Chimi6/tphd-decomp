#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_nfp.h"
#include "m_Do/m_Do_hd_system.h"
#include <cstring>
#include <revolution/os.h>

// HD: this file is new. A thread of its own asks the system for the figure (amiibo) on the GamePad.
// The game sends it requests and looks at the counters: a request is done when all three are equal.

struct SYSArgDataBlock_c {
    /* 0x0 */ const void* mpData;
    /* 0x4 */ u32 mSize;
};

struct SYSArguments_c {
    /* 0x00 */ char* mpArgument;
    /* 0x04 */ u32 mArgumentSize;
    /* 0x08 */ const char* mpAnchor;
    /* 0x0C */ u32 mAnchorSize;
    /* 0x10 */ SYSArgDataBlock_c mBlock;
    /* 0x18 */ u32 field_0x18[6];
};  // Size: 0x30

extern "C" {
void OSCoherencyBarrier();
BOOL OSWaitEventWithTimeout(void* i_event, s64 i_time);
void OSInitMessageQueueEx(OSMessageQueue* o_queue, OSMessage* i_buffer, s32 i_num, const char* i_name);
void OSSetThreadName(OSThread* i_thread, const char* i_name);
void OSSleepTicks(s64 i_time);
extern void* (*MEMAllocFromDefaultHeap)(u32 i_size);
extern void (*MEMFreeToDefaultHeap)(void* i_ptr);
s32 SYSGetArguments(SYSArguments_c* o_args, u32* o_mode);

// nn::nfp
nn::Result Initialize__Q2_2nn3nfpFv();
nn::Result Finalize__Q2_2nn3nfpFv();
nn::Result SetActivateEvent__Q2_2nn3nfpFP7OSEvent(void* i_event);
nn::Result SetDeactivateEvent__Q2_2nn3nfpFP7OSEvent(void* i_event);
nn::Result StartDetection__Q2_2nn3nfpFv();
nn::Result StopDetection__Q2_2nn3nfpFv();
nn::Result GetTagInfo__Q2_2nn3nfpFPQ3_2nn3nfp7TagInfo(nn::nfp::TagInfo* o_info);
nn::Result Mount__Q2_2nn3nfpFv();
nn::Result Unmount__Q2_2nn3nfpFv();
nn::Result Flush__Q2_2nn3nfpFv();
nn::Result GetNfpCommonInfo__Q2_2nn3nfpFPQ3_2nn3nfp10CommonInfo(nn::nfp::CommonInfo* o_info);
nn::Result GetNfpRegisterInfo__Q2_2nn3nfpFPQ3_2nn3nfp12RegisterInfo(nn::nfp::RegisterInfo* o_info);
nn::Result OpenApplicationArea__Q2_2nn3nfpFUi(u32 i_accessId);
nn::Result InitializeCreateInfo__Q2_2nn3nfpFPQ3_2nn3nfp25ApplicationAreaCreateInfo(
    nn::nfp::ApplicationAreaCreateInfo* o_info);
nn::Result CreateApplicationArea__Q2_2nn3nfpFRCQ3_2nn3nfp25ApplicationAreaCreateInfo(
    const nn::nfp::ApplicationAreaCreateInfo& i_info);
nn::Result ReadApplicationArea__Q2_2nn3nfpFPvUi(void* o_data, u32 i_size);
nn::Result WriteApplicationArea__Q2_2nn3nfpFPCvUiRCQ3_2nn3nfp5TagId(const void* i_data, u32 i_size,
                                                                     const nn::nfp::TagId& i_tag);
void InitializeAmiiboSettingsArgsIn__Q2_2nn3nfpFPQ3_2nn3nfp20AmiiboSettingsArgsIn(
    nn::nfp::AmiiboSettingsArgsIn* o_args);
void GetAmiiboSettingsResult__Q2_2nn3nfpFPQ3_2nn3nfp20AmiiboSettingsResultRC15SysArgDataBlock(
    int* o_result, const SYSArgDataBlock_c& i_block);
void SwitchToAmiiboSettings__Q2_2nn3nfpFRCQ3_2nn3nfp20AmiiboSettingsArgsInPCcUi(
    const nn::nfp::AmiiboSettingsArgsIn& i_args, const char* i_anchor, u32 i_anchorSize);
}

static const u32 ACCESS_ID = 0x1019C800;  // the game's own number on the figures
static const u32 STACK_SIZE = 0x10000;

struct dHdEvent_c {
    u8 field_0x0[0x24];
};

static int l_state;                   // the last request
static int l_status;                  // dHdNfpStatus_e of it
static volatile u32 l_requestCount;   // sent by the game
static volatile u32 l_beginCount;     // begun by the thread
static volatile u32 l_endCount;       // finished by the thread
static void* l_stack;
static int l_kind;
static u32 l_cancelCount;
static int l_settingsResult;
static bool l_isDetect;
static bool l_isPresent;
static bool l_isRegistered;
static nn::nfp::TagId l_wantedTag;

static nn::Result l_result;
static int l_writeKind;
static OSMessage l_messages[4];
static nn::nfp::CommonInfo l_commonInfo;
static dHdEvent_c l_activateEvent;
static dHdEvent_c l_deactivateEvent;
static OSMessageQueue l_queue;
static const dHdNfpData_c l_emptyData;
static dHdNfpData_c l_data;
static OSThread l_thread;
static nn::nfp::TagInfo l_tagInfo;
static nn::nfp::RegisterInfo l_registerInfo;

extern const u8 l_kindTable[4];  // 10000140, for the four figures of the series

void dHdNfpData_c::init() {
    memset(this, 0, sizeof(*this));
    mPlace = -1;
    field_0x11[0] = -1;
    field_0x11[1] = -1;
    field_0x11[2] = -1;
}

// Only one thread changes each counter.
static void countUp(volatile u32* io_count) {
    *io_count = *io_count + 1;
}

static void beginRequest() {
    l_status = dHdNfp_STATUS_NONE_e;
    OSCoherencyBarrier();
    countUp(&l_beginCount);
}

static void endRequest(const nn::Result& i_result) {
    l_result = i_result;
    l_status = i_result.isSuccess() ? dHdNfp_STATUS_OK_e : dHdNfp_STATUS_ERROR_e;
    OSCoherencyBarrier();
    countUp(&l_endCount);
}

static nn::Result setEvents() {
    nn::Result result = SetActivateEvent__Q2_2nn3nfpFP7OSEvent(&l_activateEvent);
    if (result.isSuccess()) {
        result = SetDeactivateEvent__Q2_2nn3nfpFP7OSEvent(&l_deactivateEvent);
    }
    return result;
}

static void initLibrary() {
    beginRequest();
    nn::Result result = Initialize__Q2_2nn3nfpFv();
    if (result.isSuccess()) {
        result = setEvents();
    }
    endRequest(result);
}

// the name under which the system's settings come back to the game
static const char* getAnchor() {
    return "AMIIBO SETTINGS ANCHOR";
}

void dHdNfp_setSettingsResult(int i_result) {
    l_settingsResult = i_result;
}

int dHdNfp_getSettingsResult() {
    return l_settingsResult;
}

// The game was in the background: did it come back from the settings?
static void pause() {
    if (l_isDetect) {
        StopDetection__Q2_2nn3nfpFv();
    }
    if (mDoHdThreadListener_c::sIsPause) {
        mDoHdThreadListener_c::wait();
    }

    SYSArguments_c args = {};
    u32 mode[4];
    s32 error = 1;
    if (!mDoHdThreadListener_c::sIsExit) {
        error = SYSGetArguments(&args, mode);
    }
    const char* anchor = getAnchor();
    if (error == 0 && args.mpAnchor != NULL && args.mAnchorSize == strlen(anchor) + 1 &&
        strcmp(args.mpAnchor, anchor) == 0)
    {
        int result[8];
        GetAmiiboSettingsResult__Q2_2nn3nfpFPQ3_2nn3nfp20AmiiboSettingsResultRC15SysArgDataBlock(result, args.mBlock);
        dHdNfp_setSettingsResult(result[0]);
        SetActivateEvent__Q2_2nn3nfpFP7OSEvent(&l_activateEvent);
        SetDeactivateEvent__Q2_2nn3nfpFP7OSEvent(&l_deactivateEvent);
    }

    if (l_isDetect) {
        l_isDetect = StartDetection__Q2_2nn3nfpFv().isSuccess();
    }
}

bool dHdNfp_isSameTag(const nn::nfp::TagId& i_a, const nn::nfp::TagId& i_b) {
    if (i_a.mSize == 0 || i_a.mSize != i_b.mSize) {
        return false;
    }
    int size = i_a.mSize > sizeof(i_a.mId) ? sizeof(i_a.mId) : i_a.mSize;
    return memcmp(i_a.mId, i_b.mId, size) == 0;
}

// worth another try
static bool isRetry(const nn::Result& i_result) {
    return i_result.isIn(nn::Result::MODULE_NFP_e, 0x9600, 0xC800);
}

static bool isNoArea(const nn::Result& i_result) {
    return i_result.isIn(nn::Result::MODULE_NFP_e, 0x10400, 0x10900);
}

// one error for all of those that did not go away
static nn::Result getFinalResult(const nn::Result& i_result) {
    nn::Result result = i_result;
    if (isRetry(result)) {
        result.mValue = dHdNfp_RESULT_RETRY_e;
    }
    return result;
}

static int getKind(const nn::nfp::CommonInfo* i_info) {
    int character = ((i_info->mCharacter[0] << 16) | (i_info->mCharacter[1] << 8) | i_info->mCharacter[2]) >> 8;
    if (character >= 0x100 && character <= 0x103) {
        return l_kindTable[character - 0x100];
    }
    return dHdNfp_KIND_UNKNOWN_e;
}

static bool isDataKind(int i_kind) {
    return i_kind == dHdNfp_KIND_WOLF_LINK_e;
}

static nn::Result mount() {
    nn::Result result;
    int count = 0;
    do {
        result = Mount__Q2_2nn3nfpFv();
        count++;
    } while (count < 2 && isRetry(result));
    return getFinalResult(result);
}

static nn::Result flush() {
    nn::Result result;
    int count = 0;
    do {
        result = Flush__Q2_2nn3nfpFv();
        count++;
    } while (count < 2 && isRetry(result));
    return getFinalResult(result);
}

// Makes a place for the game's data and opens it.
static nn::Result createArea() {
    nn::nfp::ApplicationAreaCreateInfo info;
    nn::Result result = InitializeCreateInfo__Q2_2nn3nfpFPQ3_2nn3nfp25ApplicationAreaCreateInfo(&info);
    if (!result.isSuccess()) {
        return result;
    }
    info.mAccessId = ACCESS_ID;
    info.mSize = sizeof(l_emptyData);
    info.mpData = &l_emptyData;
    int count = 0;
    do {
        result = CreateApplicationArea__Q2_2nn3nfpFRCQ3_2nn3nfp25ApplicationAreaCreateInfo(info);
        count++;
    } while (count < 2 && isRetry(result));
    result = getFinalResult(result);
    if (result.isSuccess()) {
        result = OpenApplicationArea__Q2_2nn3nfpFUi(ACCESS_ID);
    }
    return result;
}

// Fills the parts that are not to be written with what is on the figure.
static nn::Result mergeData() {
    dHdNfpData_c old;
    nn::Result result = ReadApplicationArea__Q2_2nn3nfpFPvUi(&old, sizeof(old));
    if (result.isSuccess()) {
        if (!(l_writeKind & dHdNfp_WRITE_USER_e)) {
            l_data.mUserId[0] = old.mUserId[0];
            l_data.mUserId[1] = old.mUserId[1];
            l_data.mUserId[2] = old.mUserId[2];
            l_data.mUserId[3] = old.mUserId[3];
            l_data.mPlace = old.mPlace;
        }
        if (!(l_writeKind & dHdNfp_WRITE_FIELD_11_e)) {
            l_data.field_0x11[0] = old.field_0x11[0];
            l_data.field_0x11[1] = old.field_0x11[1];
            l_data.field_0x11[2] = old.field_0x11[2];
        }
        if (!(l_writeKind & dHdNfp_WRITE_FIELD_14_e)) {
            for (int i = 0; i < 8; i++) {
                l_data.field_0x14[i] = old.field_0x14[i];
            }
        }
        l_writeKind = dHdNfp_WRITE_ALL_e;
    }
    return result;
}

// What the request wants from a figure that is mounted.
static nn::Result accessTag(u32 i_request) {
    nn::Result result = GetNfpCommonInfo__Q2_2nn3nfpFPQ3_2nn3nfp10CommonInfo(&l_commonInfo);
    if (!result.isSuccess()) {
        return result;
    }

    l_kind = getKind(&l_commonInfo);
    if (l_kind == dHdNfp_KIND_UNKNOWN_e) {
        result.mValue = dHdNfp_RESULT_UNKNOWN_e;
        return result;
    }
    if (i_request != dHdNfp_REQUEST_READ_e && i_request != dHdNfp_REQUEST_WRITE_e) {
        return result;
    }
    if (!isDataKind(l_kind)) {
        result.mValue = dHdNfp_RESULT_NO_DATA_e;
        return result;
    }

    result = GetNfpRegisterInfo__Q2_2nn3nfpFPQ3_2nn3nfp12RegisterInfo(&l_registerInfo);
    l_isRegistered = result.isSuccess();
    if (!result.isSuccess()) {
        return result;
    }

    result = OpenApplicationArea__Q2_2nn3nfpFUi(ACCESS_ID);
    if (i_request == dHdNfp_REQUEST_WRITE_e) {
        l_status = dHdNfp_STATUS_FOUND_e;
        OSCoherencyBarrier();
        if (isNoArea(result)) {
            result = createArea();
        }
    }
    if (!result.isSuccess()) {
        if (i_request != dHdNfp_REQUEST_WRITE_e && isNoArea(result)) {
            // nothing on it yet is no error
            result.mValue = 0;
        }
        return result;
    }

    if (i_request == dHdNfp_REQUEST_READ_e) {
        return ReadApplicationArea__Q2_2nn3nfpFPvUi(&l_data, sizeof(l_data));
    }

    if (l_writeKind != dHdNfp_WRITE_ALL_e) {
        result = mergeData();
        if (!result.isSuccess()) {
            return result;
        }
    }
    result = WriteApplicationArea__Q2_2nn3nfpFPCvUiRCQ3_2nn3nfp5TagId(&l_data, sizeof(l_data), l_tagInfo.mTagId);
    if (!result.isSuccess()) {
        return result;
    }
    return flush();
}

// One step of a request; true: it is over.
static bool updateRequest(u32 i_request) {
    if (l_cancelCount == l_beginCount) {
        if (l_isDetect) {
            StopDetection__Q2_2nn3nfpFv();
            l_isDetect = false;
            l_isPresent = false;
        }
        nn::Result result = {(u32)dHdNfp_RESULT_CANCEL_e};
        endRequest(result);
        return true;
    }

    if (!l_isDetect) {
        l_isDetect = StartDetection__Q2_2nn3nfpFv().isSuccess();
    }

    if (OSWaitEventWithTimeout(&l_activateEvent, 0)) {
        l_isPresent = true;
        if (i_request == dHdNfp_REQUEST_READ_e) {
            l_status = dHdNfp_STATUS_FOUND_e;
            OSCoherencyBarrier();
        }

        nn::Result result = GetTagInfo__Q2_2nn3nfpFPQ3_2nn3nfp7TagInfo(&l_tagInfo);
        if (result.isSuccess()) {
            if (i_request == dHdNfp_REQUEST_WRITE_e && l_wantedTag.mSize != 0 &&
                !dHdNfp_isSameTag(l_wantedTag, l_tagInfo.mTagId))
            {
                result.mValue = dHdNfp_RESULT_OTHER_e;
            } else {
                result = mount();
                if (result.isSuccess()) {
                    result = accessTag(i_request);
                    Unmount__Q2_2nn3nfpFv();
                }
            }
        }
        endRequest(result);
        return true;
    }

    if (OSWaitEventWithTimeout(&l_deactivateEvent, 0)) {
        l_isDetect = false;
        l_isPresent = false;
        OSCoherencyBarrier();
    }
    return false;
}

// Nothing to do: only looks whether the figure was taken away.
static void updateIdle() {
    if (l_isPresent && OSWaitEventWithTimeout(&l_deactivateEvent, 0)) {
        l_isPresent = false;
        l_isDetect = false;
        OSCoherencyBarrier();
    }
}

static void sleep() {
    OSSleepTicks((u64)OS_TIMER_CLOCK * 16 / 1000);
}

static void* threadMain(void*) {
    mDoHdThreadBusy_c busy;
    initLibrary();

    bool isDone = true;
    u32 request = dHdNfp_REQUEST_START_e;
    do {
        if (mDoHdThreadListener_c::sIsPause) {
            pause();
        }

        u32 message[4];
        if (OSReceiveMessage(&l_queue, (OSMessage*)message, OS_MESSAGE_NOBLOCK)) {
            if (l_isDetect && request != message[1]) {
                StopDetection__Q2_2nn3nfpFv();
                l_isDetect = false;
            }
            if (!isDone) {
                nn::Result result = {0};
                endRequest(result);
            }
            beginRequest();
            request = message[1];
            isDone = false;
        }

        if (isDone) {
            updateIdle();
        } else if (request >= dHdNfp_REQUEST_SEARCH_e && request <= dHdNfp_REQUEST_WRITE_e) {
            isDone = updateRequest(request);
        } else {
            nn::Result result = {0};
            endRequest(result);
            isDone = true;
        }
        sleep();
    } while (request != dHdNfp_REQUEST_END_e);

    Finalize__Q2_2nn3nfpFv();
    return NULL;
}

void dHdNfp_init() {
    if (l_state == 0) {
        l_state = dHdNfp_REQUEST_START_e;
        l_isDetect = false;
        l_endCount = 0;
        l_status = dHdNfp_STATUS_NONE_e;
        l_isPresent = false;
        l_requestCount = 1;
        l_beginCount = 0;
        l_result.mValue = 0;
        OSCoherencyBarrier();
        OSInitMessageQueueEx(&l_queue, l_messages, ARRAY_SIZE(l_messages), "AmiiboInterfaceMessageQueue");
        l_stack = MEMAllocFromDefaultHeap(STACK_SIZE);
        OSCreateThread(&l_thread, threadMain, NULL, (u8*)l_stack + STACK_SIZE, STACK_SIZE, 16, 9);
        OSSetThreadName(&l_thread, "AmiiboInterfaceThread");
        OSResumeThread(&l_thread);
    }
}

static void sendRequest(int i_request) {
    u32 message[4] = {0, (u32)i_request, 0, 0};
    countUp(&l_requestCount);
    l_state = i_request;
    OSSendMessage(&l_queue, (OSMessage)message, OS_MESSAGE_NOBLOCK);
}

void dHdNfp_end() {
    if (l_state != 0) {
        void* value = NULL;
        sendRequest(dHdNfp_REQUEST_END_e);
        OSJoinThread(&l_thread, &value);
        MEMFreeToDefaultHeap(l_stack);
        l_stack = NULL;
    }
}

int dHdNfp_getState() {
    return l_state;
}

int dHdNfp_getResult() {
    return l_requestCount == l_beginCount ? l_status : dHdNfp_STATUS_NONE_e;
}

bool dHdNfp_isDone() {
    return l_requestCount == l_endCount;
}

const nn::Result* dHdNfp_getError() {
    return &l_result;
}

bool dHdNfp_start() {
    return l_cancelCount == l_requestCount;
}

nn::nfp::TagInfo* dHdNfp_getTagInfo() {
    return &l_tagInfo;
}

nn::nfp::CommonInfo* dHdNfp_getCommonInfo() {
    return &l_commonInfo;
}

bool dHdNfp_isRegistered() {
    return l_isRegistered;
}

bool dHdNfp_isBusy() {
    return l_isPresent;
}

nn::nfp::RegisterInfo* dHdNfp_getRegisterInfo() {
    return &l_registerInfo;
}

int dHdNfp_getKind() {
    return l_kind;
}

dHdNfpData_c* dHdNfp_getQuickStart() {
    return &l_data;
}

void dHdNfp_stop() {
    if (l_state != 0) {
        sendRequest(dHdNfp_REQUEST_STOP_e);
    }
}

void dHdNfp_search() {
    if (l_state != 0) {
        l_isRegistered = false;
        l_kind = 0;
        sendRequest(dHdNfp_REQUEST_SEARCH_e);
    }
}

void dHdNfp_read() {
    if (l_state != 0) {
        l_data.init();
        l_isRegistered = false;
        l_kind = 0;
        sendRequest(dHdNfp_REQUEST_READ_e);
    }
}

void dHdNfp_write(int i_kind, const nn::nfp::TagId* i_tag) {
    if (l_state != 0) {
        l_isRegistered = false;
        l_writeKind = i_kind;
        l_kind = 0;
        memset(&l_wantedTag, 0, sizeof(l_wantedTag));
        if (i_tag != NULL && i_tag->mSize != 0) {
            memcpy(&l_wantedTag, i_tag, sizeof(l_wantedTag));
        }
        sendRequest(dHdNfp_REQUEST_WRITE_e);
    }
}

void dHdNfp_cancel() {
    if (l_state >= dHdNfp_REQUEST_SEARCH_e && l_state <= dHdNfp_REQUEST_WRITE_e) {
        l_cancelCount = l_requestCount;
        OSCoherencyBarrier();
    }
}

bool dHdNfp_isRunning(int i_request) {
    return dHdNfp_getState() == i_request && !dHdNfp_isDone();
}

void dHdNfp_initSettings(nn::nfp::AmiiboSettingsArgsIn* o_args) {
    InitializeAmiiboSettingsArgsIn__Q2_2nn3nfpFPQ3_2nn3nfp20AmiiboSettingsArgsIn(o_args);
}

void dHdNfp_openSettings(const nn::nfp::AmiiboSettingsArgsIn& i_args) {
    const char* anchor = getAnchor();
    dHdNfp_setSettingsResult(dHdNfp_SETTINGS_NONE_e);
    SwitchToAmiiboSettings__Q2_2nn3nfpFRCQ3_2nn3nfp20AmiiboSettingsArgsInPCcUi(i_args, anchor, strlen(anchor) + 1);
}
