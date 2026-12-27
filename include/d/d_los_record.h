#ifndef D_D_LOS_RECORD_H
#define D_D_LOS_RECORD_H

#include "d/d_com_inf_game.h"
#include "d/d_drawlist.h"

class CPaneMgrAlpha;
class dFile_amiibo_c;
class J2DPane;
class J2DScreen;
class J2DTextBox;
class JKRArchive;
class JUTFont;

class dDlst_LosRecord_c : public dDlst_base_c {
public:
    virtual void draw();
    virtual ~dDlst_LosRecord_c() {}

    /* 0x04 */ J2DScreen* Scr;
    /* 0x08 */ JUTFont* mFont;
    /* 0x0C */ J2DPane* mBasePane;
    /* 0x10 */ J2DPane* mMenuPane;
};

// HD: new, the window at the end of the Cave of Shadows. It counts up from the last record to the new one.
class dLos_record_c {
public:
    enum {
        /* 0 */ MODE_COUNT,
        /* 1 */ MODE_END,
    };

    // the names of the functions are ours
    dLos_record_c(JKRArchive* i_archive, u8 param_1);
    void screenSet();
    void init();
    void move();
    void draw();
    void setMessage(int i_message);
    void clearMessage();
    void showCloseButton();
    J2DPane* getCloseButton();
    bool isNewRecord();
    void setFigure(int i_kind, int i_num);
    void setTime(u32 i_time);
    void setCombo(int i_combo);
    void setDamage(int i_damage, bool i_isCounting);
    void count();
    void end();

    static int getFigureNum(int i_kind);
    void setBasePane(J2DPane* i_pane) { mDraw.mBasePane = i_pane; }

    struct counter_s {
        void init(int i_start, int i_end, int i_frameNum) {
            mStart = i_start;
            mEnd = i_end;
            mFrame = 0;
            mFrameNum = i_frameNum;
        }

        /* 0x0 */ int mStart;
        /* 0x4 */ int mEnd;
        /* 0x8 */ int mFrame;
        /* 0xC */ int mFrameNum;
    };
    bool countUp(u32* o_value, BOOL i_isSkip);

    /* 0x00 */ JKRArchive* mpArchive;
    /* 0x04 */ dDlst_LosRecord_c mDraw;
    /* 0x18 */ u8 field_0x18[8];
    /* 0x20 */ u16 mWaitTimer;
    /* 0x22 */ u8 mMode;
    /* 0x23 */ u8 mStep;
    /* 0x24 */ u8 mFigure;
    /* 0x25 */ u8 mShownFigureNum;
    /* 0x28 */ u32 mStartLife;  // what the figure had when it opened the cave
    /* 0x2C */ int mStartMaxLife;
    /* 0x30 */ int mStartLevel;
    /* 0x34 */ int mTime;  // the old record; negative: there is none
    /* 0x38 */ u32 mCombo;
    /* 0x3C */ u32 mDamage;
    /* 0x40 */ CPaneMgrAlpha* mMenuBase;
    /* 0x44 */ dFile_amiibo_c* mpAmiibo;
    /* 0x48 */ J2DPane* mFigurePane[3];
    /* 0x54 */ J2DPane* mFigureLabel[3];
    /* 0x60 */ J2DPane* mFigureIcon[3];
    /* 0x6C */ J2DTextBox* mFigureText[3];
    /* 0x78 */ f32 mFigureX[3];
    /* 0x84 */ char* mTimeText;
    /* 0x88 */ char* mComboText;
    /* 0x8C */ char* mDamageText;
    /* 0x90 */ char* mMessageText;
    /* 0x94 */ counter_s mCounter;
    /* 0xA4 */ virtual ~dLos_record_c();
};

// how much a kind of figure helped in this visit
inline int dLos_record_c::getFigureNum(int i_kind) {
    const dHdTrial_c* trial = dComIfG_getHdTrial();
    int num = 0;

    switch (i_kind) {
    case 0:
        num = trial->mFigureNum[0];
        break;
    case 1:
        num = trial->mFigureNum[1];
        break;
    case 2:
        // a list with ten places, the free ones are negative
        while (num < 10 && trial->mFigureList[num] >= 0) {
            num++;
        }
        break;
    }
    return num;
}

#endif /* D_D_LOS_RECORD_H */
