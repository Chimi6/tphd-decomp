#ifndef M_DO_M_DO_HD_ERREULA_H
#define M_DO_M_DO_HD_ERREULA_H

#include "m_Do/m_Do_hd_fs.h"
#include "m_Do/m_Do_hd_vpad.h"

// HD: the part of the Wii U's error viewer library that the game's own code calls. The names are ours.

enum mDoHdErrState {
    ERR_STATE_HIDDEN,
    ERR_STATE_APPEAR,
    ERR_STATE_SHOWN,
    ERR_STATE_DISAPPEAR,
};

struct mDoHdErrInit {
    /* 0x0 */ void* mpWork;
    /* 0x4 */ int mRegion;
    /* 0x8 */ int mLanguage;
    /* 0xC */ FSClient* mpClient;
};

struct mDoHdErrArg {
    enum {
        CODE_e,
        TEXT_e,         // one button
        TEXT_BUTTON_e,  // the button has a text of its own
    };

    mDoHdErrArg();

    /* 0x00 */ int mType;
    /* 0x04 */ int mScreen;
    /* 0x08 */ int mController;
    /* 0x0C */ int field_0xc;
    /* 0x10 */ u32 mErrorCode;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ const char16_t* mpText;
    /* 0x1C */ const char16_t* mpButton;
    /* 0x20 */ const char16_t* mpButton2;
    /* 0x24 */ const char16_t* mpTitle;
    /* 0x28 */ bool field_0x28;
};  // Size: 0x2C

struct mDoHdErrInput {
    mDoHdErrInput() : mpVpad(NULL) {
        mpKpad[0] = mpKpad[1] = mpKpad[2] = mpKpad[3] = NULL;
    }

    /* 0x00 */ VPADStatus* mpVpad;
    /* 0x04 */ KPADStatusHD* mpKpad[4];
};

struct mDoHdHomeNixArg {
    /* 0x0 */ int mScreen;
};

u32 mDoHdErr_getWorkSize();
bool mDoHdErr_create(const mDoHdErrInit& i_init);
void mDoHdErr_destroy();
int mDoHdErr_getState();
void mDoHdErr_calc(const mDoHdErrInput& i_input);
void mDoHdErr_drawTV();
void mDoHdErr_drawDRC();
void mDoHdErr_appear(const mDoHdErrArg& i_arg);
void mDoHdErr_disappear();
bool mDoHdErr_isDecided();
bool mDoHdErr_isRightDecided();
int mDoHdErr_getResultType();
u32 mDoHdErr_getResultCode();
void mDoHdErr_appearHomeNix(const mDoHdHomeNixArg& i_arg);
void mDoHdErr_clearHomeNix();
void mDoHdErr_jump(const char* i_data, u32 i_size);

#endif /* M_DO_M_DO_HD_ERREULA_H */
