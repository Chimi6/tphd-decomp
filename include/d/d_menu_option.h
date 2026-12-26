#ifndef D_MENU_D_MENU_OPTION_H
#define D_MENU_D_MENU_OPTION_H

#include "JSystem/J2DGraph/J2DPane.h"
#include "d/d_cursor_mng.h"
#include "d/d_drawlist.h"

// HD: this menu is new. It is one list of settings that is worked with the buttons or by touch.

class CPaneMgr;
class J2DPicture;
class J2DTextBox;
class JKRArchive;
class JUTFont;
class STControl;
class dMsgString_c;
class dSelect_cursor_c;
class mDoDvdThd_mountArchive_c;

// a line of the list; the class name is the game's
class dMenu_OptionRow {
public:
    enum {
        VALUE_MAX_e = 4,
    };

    enum Type_e {
        TYPE_UNSELECT_e,
        TYPE_SELECT_e,
        TYPE_HIDE_e,
    };

    enum TouchPane_e {
        TOUCH_ROW_e,
        TOUCH_LEFT_e,
        TOUCH_RIGHT_e,
        TOUCH_MAX_e,
    };

    dMenu_OptionRow(int i_index, int i_value, u32 i_nameID, const u32* i_valueID,
                    J2DScreen* i_screen, dMsgString_c* i_string);
    virtual ~dMenu_OptionRow();
    virtual void update();

    void setType(int i_type);
    void setValue(int i_value);
    void addPosY(f32 i_offset);
    J2DPane* getTouchPane(int i_no);

    int getType() { return mType; }
    J2DPane* getFrame() { return mpFrame; }

protected:
    /* 0x00 */ int mType;
    /* 0x04 */ int mValue;
    /* 0x08 */ int mIndex;
    /* 0x0C */ int mValueNum;
    /* 0x10 */ u32 mValueID[VALUE_MAX_e];
    /* 0x20 */ dMsgString_c* mpString;
    /* 0x24 */ J2DTextBox* mpNameText;
    /* 0x28 */ J2DTextBox* mpValueText;
    /* 0x2C */ J2DPane* mpSelectFrame;
    /* 0x30 */ J2DPane* mpFrame;
    /* 0x34 */ J2DPane* mpLeftArrow1;
    /* 0x38 */ J2DPane* mpLeftArrow0;
    /* 0x3C */ J2DPane* mpRightArrow1;
    /* 0x40 */ J2DPane* mpRightArrow0;
    /* 0x44 */ J2DPane* mpRoot;
    /* 0x48 */ J2DPane* mpTouchPane[TOUCH_MAX_e];
};

// a line with a slider; the class name is the game's
class dMenu_OptionRowSlider : public dMenu_OptionRow {
public:
    enum {
        VALUE_LAST_e = 5,
    };

    dMenu_OptionRowSlider(int i_index, int i_value, u32 i_nameID, const u32* i_valueID,
                          J2DScreen* i_screen, dMsgString_c* i_string);
    virtual ~dMenu_OptionRowSlider();
    virtual void update();

private:
    /* 0x58 */ J2DPane* mpSelectKnob;
    /* 0x5C */ J2DPane* mpKnob;
};

// what is needed to work with the list by touch; the name is ours
struct dMenu_OptionTouch_c {
    dMenu_OptionTouch_c() {
        mpScreen = NULL;
        mpBaseCsr = NULL;
        mpCsr = NULL;
        mpBloObj = NULL;
    }
    ~dMenu_OptionTouch_c();

    void create();
    void setScreen(J2DScreen* i_screen);
    bool update();
    bool isTouch(J2DPane* i_pane) { return i_pane->mInfoTag == mTag; }

    /* 0x00 */ J2DScreen* mpScreen;
    /* 0x04 */ dComIfG_inf_c::baseCsr_c* mpBaseCsr;
    /* 0x08 */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x0C */ dCsr_mng_c::bloObj_c* mpBloObj;
    /* 0x10 */ u8 field_0x10[8];
    /* 0x18 */ u64 mTag;  // of the pane that is touched
    /* 0x20 */ u8 field_0x20[0x10];
};

class dMenu_Option_c : public dDlst_base_c {
public:
    enum {
        ROW_ATTEN_e,
        ROW_RUBY_e,
        ROW_CAMERA_e,
        ROW_SWIM_e,
        ROW_AIM_e,
        ROW_VIB_e,
        ROW_MOTION_e,
        ROW_BRIGHT_e,
        ROW_MAX_e,

        PROC_CHANGE_e = ROW_MAX_e,
        PROC_END_e,
    };

    enum {
        BRIGHT_MIN_e = 1,
        BRIGHT_MAX_e = 6,
    };

    dMenu_Option_c(JKRArchive* i_archive, STControl* i_stick);
    void _create();
    void _delete();
    void _move();
    void _draw();
    bool isSync();
    bool _open();
    bool _close();

    void atten_init();
    void ruby_init();
    void camera_init();
    void swim_init();
    void aim_init();
    void vib_init();
    void motion_init();
    void bright_init();
    void change_init();
    void end_init();
    void atten_move();
    void ruby_move();
    void camera_move();
    void swim_move();
    void aim_move();
    void vib_move();
    void motion_move();
    void bright_move();
    void change_move();
    void end_move();

    void rowInit(u8 i_row);
    void rowMove(u8 i_row, u8 i_prev, u8 i_next);
    void touchMove(u8 i_row);
    bool checkLeftTrigger();
    bool checkRightTrigger();
    void changeValue(u8 i_row, u8 i_left);
    void loadConfig();
    void saveConfig();
    void initialize();
    void createRow(int i_row);
    void screenSet();
    void setHIO();
    u8 getSelectType();
    void setSelectRow(int i_row);
    void setCursorPos(u8 i_row);
    void update();
    void cursorAnime(f32 i_value);
    void setAButtonString(u16 i_stringID);
    void setBButtonString(u16 i_stringID);

    virtual void draw() { _draw(); }
    virtual ~dMenu_Option_c();

    u8 getQuitStatus() { return mQuitStatus; }

private:
    /* 0x04 */ CPaneMgr* mpParent[2];
    /* 0x0C */ J2DScreen* mpBackScreen;
    /* 0x10 */ J2DScreen* mpScreen;
    /* 0x14 */ J2DScreen* mpScreenIcon;
    /* 0x18 */ J2DPicture* mpBlackTex;
    /* 0x1C */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x20 */ dSelect_cursor_c* mpDrawCursor;
    /* 0x24 */ dMsgString_c* mpString;
    /* 0x28 */ JKRArchive* mpArchive;
    /* 0x2C */ JUTFont* mpFont;
    /* 0x30 */ STControl* mpStick;
    /* 0x34 */ CPaneMgr* mpButtonAB[2];
    /* 0x3C */ CPaneMgr* mpButtonText[2];
    /* 0x44 */ J2DTextBox* mpTitleText;
    /* 0x48 */ dMenu_OptionTouch_c* mpTouch;
    /* 0x4C */ dMenu_OptionRow* mpRow[ROW_MAX_e];
    /* 0x6C */ f32 field_0x6c;
    /* 0x70 */ JUtility::TColor field_0x70;
    /* 0x74 */ JUtility::TColor field_0x74;
    /* 0x78 */ JUtility::TColor field_0x78;
    /* 0x7C */ JUtility::TColor field_0x7c;
    /* 0x80 */ s16 mFrame;
    /* 0x82 */ s16 mChangeTimer;  // runs to 0 from both sides
    /* 0x84 */ int mTouchWait;
    /* 0x88 */ u16 mAButtonID;
    /* 0x8A */ u16 mBButtonID;
    /* 0x8C */ u8 mAttention;
    /* 0x8D */ u8 mRuby;
    /* 0x8E */ u8 mCameraInvert;  // bit 0: left and right, bit 1: up and down
    /* 0x8F */ u8 mSwimInvert;
    /* 0x90 */ u8 mAim;  // 0: first person, 1: third person
    /* 0x91 */ u8 mVibration;
    /* 0x92 */ u8 mMotionControl;
    /* 0x94 */ int mBrightness;
    /* 0x98 */ int mOldBrightness;
    /* 0x9C */ u8 mQuitStatus;
    /* 0x9D */ u8 mProcess;
    /* 0x9E */ u8 mSelectRow;
    /* 0x9F */ u8 mIsSave;
    /* 0xA0 */ u8 mIsLeft;
    /* 0xA1 */ u8 mIsRight;
    /* 0xA2 */ u8 field_0xa2;
    /* 0xA3 */ u8 mIsRubyRow;
};

#endif /* D_MENU_D_MENU_OPTION_H */
