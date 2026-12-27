#ifndef D_D_HD_SCREEN_H
#define D_D_HD_SCREEN_H

#include "JSystem/JUtility/JUTTexture.h"
#include "SSystem/SComponent/c_xyz.h"
#include "d/d_cursor_mng.h"
#include "d/d_drawlist.h"
#include "d/d_hd_nfp.h"
#include "d/d_input_action.h"
#include "m_Do/m_Do_hd_controller.h"

// HD: the GamePad's screen, the controllers and the system messages. Names are ours if not said otherwise.

class CPaneMgr;
class J2DOrthoGraph;
class J2DPane;
class J2DPicture;
class J2DScreen;
class J2DTextBox;
class JKRExpHeap;
class dGamepad_Dmap_c;
class dGamepad_Fmap_c;
class dKantera_icon_c;
class dMenu_ItemExplain_c;
class dMsgString_c;
class dSelect_cursor_c;
class mDoDvdThd_mountArchive_c;
struct ResTIMG;

// The items as a grid on the GamePad. The class names are the original's, the members ours.
class ZeldaItemScreen : public dDlst_base_c {
public:
    enum {
        SLOT_MAX_e = 21,
        BUTTON_e = SLOT_MAX_e,  // first of the three panes with the items of the buttons
        BUTTON_MAX_e = 3,
        ITEM_MAX_e = BUTTON_e + BUTTON_MAX_e,
        COMBO_e = ITEM_MAX_e,
        INFO_e,
        PANE_MAX_e,
        LAYER_MAX_e = 3,
    };

    enum State_e {
        STATE_HIDE_e,
        STATE_SHOW_e,
        STATE_SHOW_ALONE_e,  // shown and used with the buttons, not only by touch
    };

    enum Action_e {
        ACTION_NONE_e,
        ACTION_EXPLAIN_e,  // the text about an item is open
        ACTION_TOUCH_e,    // an item is dragged
        ACTION_FLY_e,      // it goes back to its place
    };

    enum Use_e {
        USE_NONE_e,
        USE_COMBINE_e,
        USE_SEPARATE_e,
        USE_ITEM_e,
    };

    ZeldaItemScreen(const char* i_layout);
    ~ZeldaItemScreen();

    int checkUse(int* o_button);
    void setButtonColor(J2DPane* i_button, J2DTextBox* i_text, bool i_enable);
    void updateUseText();
    void setState(u8 i_state);
    void close();
    bool setSlots(const u8* i_slots, int i_slotNum, const u8* i_panes, int i_paneNum);
    void setItem(u8 i_pane, u8 i_item);
    void updateFrames();
    bool update();
    void openExplain(u8 i_slot);
    void move();
    void drawNumber(int i_num, int i_max, f32 i_x, f32 i_y, f32 i_size);
    void drawItemInfo(J2DOrthoGraph* i_graf, u8 i_pane, u8 i_slot, u8 i_mixSlot, f32 i_scale);
    void drawSelf(J2DOrthoGraph* i_graf);
    void updateName();
    bool select(int i_pane);
    void show(int i_state, ZeldaItemScreen* i_other);

    virtual void draw();
    virtual void selectPane(int i_pane);
    virtual void setButtonItem(u8 i_button, u8 i_slot, u8 i_mixSlot);

    u8 getPane() const { return mPane; }
    bool isTouched() const { return mAction >= ACTION_TOUCH_e; }

    /* 0x004 */ JKRExpHeap* mpHeap;
    /* 0x008 */ ZeldaItemScreen* mpOther;  // the one on the other screen that shows the same
    /* 0x00C */ dMsgString_c* mpString;
    /* 0x010 */ dMenu_ItemExplain_c* mpExplain;
    /* 0x014 */ u8 mSlotNo[SLOT_MAX_e];
    /* 0x029 */ u8 mItemNo[SLOT_MAX_e];
    /* 0x040 */ void* mpTexBuf[ITEM_MAX_e][LAYER_MAX_e];
    /* 0x160 */ J2DScreen* mpScreen;
    /* 0x164 */ J2DPane* mpItemPane[PANE_MAX_e];
    /* 0x1CC */ J2DPane* mpFramePane[PANE_MAX_e];
    /* 0x234 */ J2DPicture* mpPicture[ITEM_MAX_e][LAYER_MAX_e];
    /* 0x354 */ dSelect_cursor_c* mpCursor;
    /* 0x358 */ J2DPane* mpInvalidButton;  // its colours are those of a button that does nothing
    /* 0x35C */ const ResTIMG* mpFrameSelect;
    /* 0x360 */ const ResTIMG* mpFrame;
    /* 0x364 */ const ResTIMG* mpFrameSelectLast;
    /* 0x368 */ const ResTIMG* mpFrameLast;
    /* 0x36C */ J2DTextBox* mpNameTop;
    /* 0x370 */ J2DTextBox* mpNameBottom;
    /* 0x374 */ J2DPane* mpComboButton;
    /* 0x378 */ J2DTextBox* mpComboText;
    /* 0x37C */ J2DPane* mpInfoButton;
    /* 0x380 */ J2DTextBox* mpInfoText;
    /* 0x384 */ dKantera_icon_c* mpKantera;
    /* 0x388 */ J2DPicture* mpNumber[3];
    /* 0x394 */ f32 mPikari;
    /* 0x398 */ u8 mPane;      // the chosen one, 0xFF for none
    /* 0x399 */ u8 mPrevPane;
    /* 0x39A */ u8 mSlot;      // the item slots behind it
    /* 0x39B */ u8 mMixSlot;
    /* 0x39C */ u8 mState;
    /* 0x39D */ u8 mAction;
    /* 0x39E */ bool mHasOil;
    /* 0x39F */ bool mCopyRodTop;
};

// the one beside the item ring, where an item flies to its button
class ZeldaProItems : public ZeldaItemScreen {
public:
    ZeldaProItems();
    ~ZeldaProItems();

    void endFly();
    void move();
    void startFly(u8 i_button, u8 i_slot, u8 i_mixSlot, u8 i_fromPane);
    void drawFly(J2DOrthoGraph* i_graf);

    virtual void draw();
    virtual void setButtonItem(u8 i_button, u8 i_slot, u8 i_mixSlot);

    /* 0x3A0 */ u8 mFlyPane;  // 0xFF for none
    /* 0x3A1 */ u8 mFlySlot;
    /* 0x3A2 */ u8 mFlyMixSlot;
    /* 0x3A4 */ f32 mFlyX;
    /* 0x3A8 */ f32 mFlyY;
    /* 0x3AC */ f32 mFlyScaleX;
    /* 0x3B0 */ f32 mFlyScaleY;
};

// the item page of the GamePad
class ZeldaDRCItems : public ZeldaItemScreen {
public:
    enum {
        TARGET_MAX_e = PANE_MAX_e - BUTTON_e,  // the buttons, "Combine" and "Info"
    };

    ZeldaDRCItems();
    ~ZeldaDRCItems();

    void updateTargets(int i_target);
    void refresh();
    void endDrag(J2DPane* i_pane);
    void drop(J2DPane* i_pane, J2DPane* i_target);
    void move(dCsr_mng_c::csr_c* i_csr);
    void drawDrag(J2DOrthoGraph* i_graf);

    virtual void selectPane(int i_pane);

    /* 0x3A0 */ dCsr_mng_c::bloObj_c mTouchObj;
    /* 0x3C0 */ J2DPane* mpSlotPane[TARGET_MAX_e];
    /* 0x3D4 */ J2DPane* mpLightPane[TARGET_MAX_e];
    /* 0x3E8 */ const ResTIMG* mpSlotTarget;
    /* 0x3EC */ const ResTIMG* mpSlotFrame;
    /* 0x3F0 */ const ResTIMG* mpInfoTarget;
    /* 0x3F4 */ const ResTIMG* mpInfoFrame;
    /* 0x3F8 */ f32 mTouchX;  // from the finger to the item
    /* 0x3FC */ f32 mTouchY;
    /* 0x400 */ f32 mHomeX;   // where the chosen item belongs
    /* 0x404 */ f32 mHomeY;
    /* 0x408 */ f32 mScale;
};

// what the GamePad shows while the game is on the TV: the items or one of the two maps, and the buttons for them
class dHdPadScreen_c {
public:
    enum {
        MAP_NONE_e,
        MAP_DUNGEON_e,
        MAP_FIELD_e,
    };

    enum Mode_e {
        MODE_MAP_e,
        MODE_ITEMS_e,
        MODE_RING_e,  // the items, opened by the item ring
    };

    dHdPadScreen_c();
    ~dHdPadScreen_c();

    static void create();
    static void remove();

    void setMode(int i_mode, bool i_se);
    void setMapType(int i_type);
    void updateItems();
    void setMirror();
    void openRing();
    void closeRing();
    void moveButtons();
    void move();
    void draw();
    void drawLogo();
    void setDemoName(const char* i_name);
    bool checkMetamorphoseTouch();  // "Z" on the touch screen

    /* 0x00 */ int mMode;
    /* 0x04 */ ZeldaDRCItems* mpItems;
    /* 0x08 */ J2DScreen* mpLogoScreen;
    /* 0x0C */ J2DScreen* mpScreen;
    /* 0x10 */ bool mIsActive;
    /* 0x11 */ bool mIsDraw;  // set by the menus, for one frame
    /* 0x14 */ dMsgString_c* mpString;
    /* 0x18 */ J2DPane* mpItemButton;
    /* 0x1C */ J2DPane* mpItemButtonText;
    /* 0x20 */ J2DPane* mpMapButton;
    /* 0x24 */ J2DPane* mpMapButtonText;
    /* 0x28 */ J2DPane* mpTransformButton;
    /* 0x2C */ J2DPicture* mpLinkPicture;
    /* 0x30 */ J2DPicture* mpWolfPicture;
    /* 0x34 */ J2DPane* mpArrow;
    /* 0x38 */ J2DTextBox* mpItemText;
    /* 0x3C */ J2DTextBox* mpMapText;
    /* 0x40 */ J2DTextBox* mpLogoText;
    /* 0x44 */ f32 mItemTextY;
    /* 0x48 */ f32 mMapTextY;
    /* 0x4C */ f32 mLinkScale;
    /* 0x50 */ f32 mWolfScale;
    /* 0x54 */ f32 mArrowAngle;
    /* 0x58 */ s16 mLogoTextAngle;
    /* 0x5A */ u8 mDarkness;
    /* 0x5B */ s8 mItemsLock;
    /* 0x5C */ s8 mBlackLock;
    /* 0x5D */ s8 mFadeWait;
    /* 0x5E */ bool mIsTransformTouch;
    /* 0x5F */ bool mIsSaveDemo;  // the scene in which the game is saved: the screen is locked
    /* 0x60 */ dGamepad_Dmap_c* mpDmap;
    /* 0x64 */ dGamepad_Fmap_c* mpFmap;
};

extern dHdPadScreen_c* g_padScreen;

// which controller plays
class dHdController_c {
public:
    enum {
        NONE_e,
        WIIMOTE_e,
        DRC_e = 3,  // the GamePad
        PRO_e,
        HYBRID_ALL_e,
        HYBRID_PRO_e,
    };

    dHdController_c();
    ~dHdController_c();

    static dHdController_c* getInstance();
    static void connectCallback(s32 i_channel, s32 i_reason);
    bool isConnected(int i_type);
    void select(int i_type);
    void updateMotor();
    int getType() { return mType; }

    static int getRequest();
    static void setRequest(int i_type);

    // the GamePad plays, and it answers
    bool isDRCActive() { return (mType == DRC_e || mType == HYBRID_ALL_e) && mpDRC != NULL && mpDRC->mStatus[0].headphone != 0; }

    /* 0x00 */ SRInput::Controller_HybridALL* mpAll;
    /* 0x04 */ SRInput::Controller_HybridPro* mpHybridPro;
    /* 0x08 */ SRInput::Controller_CafeDRC* mpDRC;
    /* 0x0C */ SRInput::Controller_CafePro* mpPro;
    /* 0x10 */ SRInput::Controller_WiiMote* mpWiiMote;
    /* 0x14 */ int mType;
    /* 0x18 */ int field_0x18;
};

// the window of the message box: a text and up to three buttons
class dHdDialogWindow_c {
public:
    enum {
        BUTTON_MAX_e = 3,
        POPUP_MAX_e = 5,
        TEXT_NONE_e = 0x5F3,
        TEXT_FIRST_e = 0x5F4,  // the 50 texts of the figures
        TEXT_NUM_e = 0x32,
    };

    enum Popup_e {
        POPUP_FRAME_e,
        POPUP_SMALL_e,
        POPUP_SMALL_BACK_e,
        POPUP_LARGE_e,
        POPUP_LARGE_BACK_e,
    };

    // The waves behind the text: small ones for a question, large ones while a figure is wanted.
    enum Anm_e {
        ANM_NONE_e,
        ANM_1_e,
        ANM_SMALL_OPEN_e,
        ANM_SMALL_e,
        ANM_SMALL_CLOSE_e,
        ANM_SMALL_TO_LARGE_e,
        ANM_LARGE_TO_SMALL_e,
        ANM_LARGE_OPEN_e,
        ANM_LARGE_e,
        ANM_LARGE_CLOSE_e,
    };

    // on which screen the window is
    enum Screen_e {
        SCREEN_TV_e,
        SCREEN_PAD_e,
        SCREEN_BOTH_e,
    };

    dHdDialogWindow_c();
    ~dHdDialogWindow_c();

    void setAnm(int i_anm);
    void setAnmGoal(u32 i_goal);
    void fadePopup(int i_popup, int i_isIn, int i_time, int i_length);
    void swingPopup(int i_popup, int i_time, int i_length, f32 i_start, f32 i_end);
    void deletePopups();
    void createPopups();
    void updateAnm();
    void move();
    void setString(J2DTextBox* i_pane, int i_message);
    void setText(int i_message);
    void setScreen(int i_screen);
    void setButtons(int i_text0, int i_text1, int i_text2, int i_select);
    void setSelect(int i_button);
    void setArrow(bool i_show);  // the sign that a button can be pressed
    void setOpen(bool i_open);
    bool isClosed();
    int getTouchButton(f32 i_x, f32 i_y);
    void createScreens();
    void draw();

    int getMessage() { return mMessage; }
    int getSelect() { return mSelect; }

    /* 0x00 */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x04 */ J2DScreen* mpScreen;
    /* 0x08 */ J2DScreen* mpOtherScreen;  // for the other screen: "look at the GamePad"
    /* 0x0C */ int mScreen;               // Screen_e
    /* 0x10 */ int mMessage;
    /* 0x14 */ J2DTextBox* mpText;
    /* 0x18 */ J2DTextBox* mpOtherText;
    /* 0x1C */ CPaneMgr* mpButton[BUTTON_MAX_e];
    /* 0x28 */ CPaneMgr* mpButtonLight[BUTTON_MAX_e];
    /* 0x34 */ int mButtonMessage[BUTTON_MAX_e];
    /* 0x40 */ J2DTextBox* mpButtonText[BUTTON_MAX_e];
    /* 0x4C */ dMsgString_c* mpString;
    /* 0x50 */ int mButtonNum;
    /* 0x54 */ int mSelect;
    /* 0x58 */ dSelect_cursor_c* mpCursor;
    /* 0x5C */ bool mIsOpen;
    /* 0x60 */ J2DPane* mpArrow;
    /* 0x64 */ bool mIsArrow;
    /* 0x68 */ int mArrowTimer;
    /* 0x6C */ int mAnm;      // Anm_e
    /* 0x70 */ int mAnmGoal;  // Anm_e
    /* 0x74 */ CPaneMgr* mpPopup[POPUP_MAX_e];
    /* 0x88 */ int mSwingTimer;
    /* 0x8C */ int mAnmTimer;
};  // Size: 0x90

// the sign of the figures in a corner of the GamePad
class dHdDialogIcon_c {
public:
    dHdDialogIcon_c(int i_type, f32 i_x, f32 i_y);
    ~dHdDialogIcon_c();
    void setShow(bool i_show);
    void move();
    void draw();

    /* 0x00 */ JUTTexture mTexture;
    /* 0x40 */ f32 mLeft;
    /* 0x44 */ f32 mTop;
    /* 0x48 */ f32 mRight;
    /* 0x4C */ f32 mBottom;
    /* 0x50 */ bool mIsShow;
    /* 0x54 */ int mTimer;
    /* 0x58 */ int mAlpha;
    /* 0x5C */ int mBrightness;
};  // Size: 0x60

// a message box of the system
class dHdDialog_c {
public:
    typedef int (*callback)(dHdDialog_c*, void*);

    enum State_e {
        STATE_WAIT_e,
        STATE_START_e,
        STATE_RUN_e,
        STATE_RESULT_e,  // the message about the end
        STATE_CLOSE_e,
        STATE_MESSAGE_e,  // only a message
    };

    dHdDialog_c(int i_iconType, int, f32 i_x, f32 i_y);
    ~dHdDialog_c();
    void setCallback(callback i_func, void* i_arg);
    void setMessage(int i_message, int i_text0, int i_text1, int i_text2);
    bool isOpen();
    bool isActive();
    bool isClosed();
    void open(int);
    void setType(int i_type);
    void setWriteData(int i_kind, const void* i_data);
    void setState(int i_state);
    void finish();
    void end();
    bool checkDecide();
    static void startSe(int i_no);  // not again before it is over
    static BOOL isSeWait();
    static void moveSe();
    void move(bool i_isAccept);
    void updateTimers();
    void draw();

    int getMessage() { return mpWindow->getMessage(); }
    void setText(int i_message) { mpWindow->setText(i_message); }
    void setButtons(int i_text0, int i_text1, int i_text2, int i_select) {
        mpWindow->setButtons(i_text0, i_text1, i_text2, i_select);
    }
    int getSelect() { return mpWindow->getSelect(); }
    void setDelay(int i_time) { mDelay = i_time < 0 ? 0 : i_time; }
    void setContinue() { mIsContinue = true; }
    void openSettings(const nn::nfp::AmiiboSettingsArgsIn& i_args);

    /* 0x000 */ int mType;
    /* 0x004 */ callback mCallback;
    /* 0x008 */ void* mCallbackArg;
    /* 0x00C */ int mPlace;
    /* 0x010 */ dHdDialogWindow_c* mpWindow;
    /* 0x014 */ dHdDialogIcon_c* mpIcon;
    /* 0x018 */ int mState;
    /* 0x01C */ nn::Result mResult;
    /* 0x020 */ int mTimer;
    /* 0x024 */ int mDelay;
    /* 0x028 */ int mWriteKind;
    /* 0x02C */ int mActiveTimer;
    /* 0x030 */ bool mIsContinue;  // the callback put up something else
    /* 0x034 */ int mSettingsState;
    /* 0x038 */ u8 mWriteData[0x20];
    /* 0x058 */ nn::nfp::TagId mTag;  // the figure that is waited for
    /* 0x078 */ dInputAction_c mAction;
    /* 0x084 */ nn::nfp::AmiiboSettingsArgsIn mSettings;
    /* 0x1E8 */ bool mIsIcon;  // the sign is there all the time
    /* 0x1E9 */ bool mIsMenuUi;
};

// what the message box does with a result if nobody else decides
int l_defaultCallback(dHdDialog_c* i_dialog, void* i_arg);

// what the two screens (index: TV, GamePad) show under the menus
void dHdScreen_setMenuOnly(int);
void dHdScreen_setMapOnly(int);
int func_02BDE9B0();
void func_02BDE9A4(bool);

#endif /* D_D_HD_SCREEN_H */
