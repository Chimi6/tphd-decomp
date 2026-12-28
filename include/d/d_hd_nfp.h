#ifndef D_D_HD_NFP_H
#define D_D_HD_NFP_H

#include <types.h>
#include <cstring>

// HD: the reader for figures (amiibo). The calls of the system's library are all in d_hd_nfp.cpp.
// The names of nn:: are the system's, the others ours.

namespace nn {

// what the system's libraries answer; negative: an error
class Result {
public:
    enum {
        MODULE_NFP_e = 0x1B,
        MODULE_GAME_e = 0x7E,  // our own errors
    };

    bool isSuccess() const { return (s32)mValue >= 0; }
    bool isOldForm() const { return ((mValue >> 27) & 3) == 3; }
    int getModule() const { return (int)(mValue & (isOldForm() ? 0x7F00000 : 0x1FF00000)) >> 20; }
    int getDescription() const { return mValue & (isOldForm() ? 0x3FF : 0xFFFFF); }

    // the errors come in ranges; i_end does not belong to it
    bool isIn(int i_module, int i_begin, int i_end) const {
        return getModule() == i_module && getDescription() >= i_begin && getDescription() < i_end;
    }

    // the figure was moved or the like: worth another try
    bool isNfpRetry() const { return isIn(MODULE_NFP_e, 0x9600, 0xC800); }
    // there is no data of this game on the figure
    bool isNfpNoArea() const { return isIn(MODULE_NFP_e, 0x10400, 0x10900); }

    /* 0x0 */ u32 mValue;
};

namespace nfp {

struct TagId {
    /* 0x00 */ u8 mSize;
    /* 0x01 */ u8 mId[10];
    /* 0x0B */ u8 field_0xb[0x20 - 0xB];
};  // Size: 0x20

struct TagInfo {
    /* 0x00 */ TagId mTagId;
    /* 0x20 */ u8 field_0x20[0x54 - 0x20];
};  // Size: 0x54

struct CommonInfo {
    /* 0x00 */ u8 field_0x0[6];
    /* 0x06 */ u8 mCharacter[3];
    /* 0x09 */ u8 field_0x9[0x40 - 9];
};  // Size: 0x40

struct RegisterInfo {
    /* 0x00 */ u32 field_0x0[0x60 / 4];
    /* 0x60 */ u16 mName[11];  // what the owner calls it, with a zero at the end
    /* 0x76 */ u8 field_0x76[0xA8 - 0x76];
};  // Size: 0xA8

struct ApplicationAreaCreateInfo {
    /* 0x00 */ u32 mAccessId;
    /* 0x04 */ const void* mpData;
    /* 0x08 */ u32 mSize;
    /* 0x0C */ u8 field_0xc[0x3C - 0xC];
};

// what the game tells the system's settings for figures
struct AmiiboSettingsArgsIn {
    enum {
        MODE_REGISTER_e,  // the owner and the name
        MODE_DELETE_e,    // the game's data on it
        MODE_RESTORE_e,
    };

    /* 0x000 */ int mMode;
    /* 0x004 */ TagInfo mTagInfo;
    /* 0x058 */ bool mIsRegistered;
    /* 0x05C */ RegisterInfo mRegisterInfo;
    /* 0x104 */ CommonInfo mCommonInfo;
    /* 0x144 */ u8 field_0x144[0x164 - 0x144];
};  // Size: 0x164

}  // namespace nfp
}  // namespace nn

// nn::nfp::InitializeAmiiboSettingsArgsIn and SwitchToAmiiboSettings
extern "C" {
void InitializeAmiiboSettingsArgsIn__Q2_2nn3nfpFPQ3_2nn3nfp20AmiiboSettingsArgsIn(
    nn::nfp::AmiiboSettingsArgsIn* o_args);
void SwitchToAmiiboSettings__Q2_2nn3nfpFRCQ3_2nn3nfp20AmiiboSettingsArgsInPCcUi(
    const nn::nfp::AmiiboSettingsArgsIn& i_args, const char* i_anchor, u32 i_anchorSize);
}

// the game's own data on a figure
struct dHdNfpData_c {
    dHdNfpData_c() { init(); }
    void init();

    /* 0x00 */ u8 mUserId[0x10];
    /* 0x10 */ s8 mPlace;  // low half: the file, high half: the controller; negative: none
    /* 0x11 */ s8 mLevel;   // what it brought home from the Cave of Shadows; negative: nothing yet
    /* 0x12 */ s8 mLife;    // in quarters of a heart
    /* 0x13 */ s8 mMaxLife;
    /* 0x14 */ u32 field_0x14[8];
};  // Size: 0x34

enum dHdNfpRequest_e {
    dHdNfp_REQUEST_END_e,
    dHdNfp_REQUEST_START_e,  // the thread was made
    dHdNfp_REQUEST_STOP_e,
    dHdNfp_REQUEST_SEARCH_e,  // only which figure it is
    dHdNfp_REQUEST_READ_e,
    dHdNfp_REQUEST_WRITE_e,
};

enum dHdNfpStatus_e {
    dHdNfp_STATUS_NONE_e,
    dHdNfp_STATUS_FOUND_e,
    dHdNfp_STATUS_OK_e,
    dHdNfp_STATUS_ERROR_e,
};

enum dHdNfpKind_e {
    dHdNfp_KIND_WOLF_LINK_e = 4,  // the only one that holds data of this game
    dHdNfp_KIND_UNKNOWN_e = 5,
};

// which parts of the data on the figure stay as they are
enum dHdNfpKeep_e {
    dHdNfp_WRITE_USER_e = 1,
    dHdNfp_WRITE_RECORD_e = 2,
    dHdNfp_WRITE_FIELD_14_e = 4,
    dHdNfp_WRITE_ALL_e = 7,
};

enum {
    dHdNfp_RESULT_UNKNOWN_e = 0xA7E00001,     // not a figure of this series
    dHdNfp_RESULT_NO_DATA_e = 0xA7E00002,     // one that holds no data of this game
    dHdNfp_RESULT_CANCEL_e = 0xA7E00003,
    dHdNfp_RESULT_OTHER_e = 0xA1B11D00,       // another figure than before
    dHdNfp_RESULT_RETRY_e = 0xA1B3E880,       // could not be read, once more
    dHdNfp_SETTINGS_NONE_e = -9999,           // the system's settings were not there
};

void dHdNfp_init();
void dHdNfp_end();
int dHdNfp_getState();
int dHdNfp_getResult();  // dHdNfpStatus_e
bool dHdNfp_isDone();
const nn::Result* dHdNfp_getError();
bool dHdNfp_start();  // false: the last request was given up
nn::nfp::TagInfo* dHdNfp_getTagInfo();
nn::nfp::CommonInfo* dHdNfp_getCommonInfo();
bool dHdNfp_isRegistered();
bool dHdNfp_isBusy();
nn::nfp::RegisterInfo* dHdNfp_getRegisterInfo();
int dHdNfp_getKind();
dHdNfpData_c* dHdNfp_getQuickStart();  // what was read from the figure, or is to be written
void dHdNfp_stop();
void dHdNfp_search();
void dHdNfp_read();
void dHdNfp_write(int i_kind, const nn::nfp::TagId* i_tag);
void dHdNfp_cancel();
bool dHdNfp_isRunning(int i_request);
int dHdNfp_getSettingsResult();
void dHdNfp_setSettingsResult(int i_result);
const nn::nfp::TagId* dHdFigure_getTagId();  // of the figure that opened the Cave of Shadows
bool dHdNfp_isSameTag(const nn::nfp::TagId& i_a, const nn::nfp::TagId& i_b);
const char* dHdNfp_getAnchor();

inline void dHdNfp_initSettings(nn::nfp::AmiiboSettingsArgsIn* o_args) {
    InitializeAmiiboSettingsArgsIn__Q2_2nn3nfpFPQ3_2nn3nfp20AmiiboSettingsArgsIn(o_args);
}

// Leaves the game; it comes back with i_anchor.
inline void dHdNfp_openSettings(const nn::nfp::AmiiboSettingsArgsIn& i_args, const char* i_anchor) {
    dHdNfp_setSettingsResult(dHdNfp_SETTINGS_NONE_e);
    SwitchToAmiiboSettings__Q2_2nn3nfpFRCQ3_2nn3nfp20AmiiboSettingsArgsInPCcUi(i_args, i_anchor,
                                                                               strlen(i_anchor) + 1);
}

#endif /* D_D_HD_NFP_H */
