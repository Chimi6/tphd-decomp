#ifndef D_MENU_D_MENU_SAVE_H
#define D_MENU_D_MENU_SAVE_H

#include "d/d_drawlist.h"
#include "d/d_save.h"

class CPaneMgr;
class CPaneMgrAlpha;
struct CSTControl;
class J2DAnmColorKey;
class J2DAnmTransformKey;
class JUTFont;
class STControl;
class dMsgString_c;
class dFile_warning_c;
class dFile_info_c;
class dMsgScrnExplain_c;
class dSelect_cursor_c;
class mDoDvdThd_mountArchive_c;
class J2DAnmTransform;
class J2DPane;
class J2DTextBox;
class J2DPicture;
class dHdDialog_c;
class dFile_amiibo_c;
class dLos_record_c;

class dDlst_MenuSaveExplain_c : public dDlst_base_c {
public:
    dDlst_MenuSaveExplain_c() {
        mpScrn = NULL;
        field_0x8 = NULL;
    }

    virtual void draw();
    virtual ~dDlst_MenuSaveExplain_c();

    // HD: the guide of the buttons instead of the message window
    /* 0x4 */ J2DScreen* mpScrn;
    /* 0x8 */ void* field_0x8;
};

class dDlst_MenuSave_c : public dDlst_base_c {
public:
    dDlst_MenuSave_c() {
        Scr = NULL;
        mMsgString = NULL;
        field_0x14 = NULL;
    }

    virtual void draw();
    virtual ~dDlst_MenuSave_c() {}

    /* 0x04 */ J2DScreen* Scr;
    /* 0x08 */ JUTFont* font[2];
    /* 0x10 */ dMsgString_c* mMsgString;
    /* 0x14 */ J2DTextBox* field_0x14;  // HD: new, the last text box with a question
};

class dMs_HIO_c {
public:
    dMs_HIO_c();
    virtual ~dMs_HIO_c() {}

    /* 0x4 */ s8 field_0x4;
    /* 0x5 */ u8 mDisplayWaitFrames;
    /* 0x6 */ u8 mCardWaitFrames;
    /* 0x7 */ u8 mEffectDispFrames;
    /* 0x8 */ u8 mCharSwitchFrames;
    /* 0x9 */ u8 mSelectIcon;
    /* 0xA */ u8 mSelectFrames;
    /* 0xB */ u8 mFadeOutTimer;
    /* 0xC */ bool mTitleMsgCheck;
    /* 0xD */ u8 field_0xd;
    /* 0xE */ bool mErrorMsgCheck;
    /* 0xF */ u8 field_0xf;
};

// HD: what a figure (amiibo) remembers
struct dFigureData_c {
    /* 0x00 */ u8 field_0x0[0x11];
    /* 0x11 */ s8 mLevel;
    /* 0x12 */ s8 mMaxLife;
    /* 0x13 */ s8 mLife;
};

// HD: the pictures of the amiibo and the window for the report, only what this menu needs
class dFile_amiibo_c {
public:
    dFile_amiibo_c(JKRArchive*);
    bool setNum(dFigureData_c* i_data, bool i_isForce);
    void draw();

    /* 0x00 */ u8 field_0x0;
    /* 0x08 */ OSTime field_0x8;
    /* 0x10 */ JKRArchive* mpArchive;
    /* 0x14 */ u8 field_0x14[0xC];
    /* 0x20 */ J2DPane* mBasePane;
    /* 0x24 */ u8 field_0x24[0x2C];
    /* 0x50 */ virtual ~dFile_amiibo_c();
};

class dLos_record_c {
public:
    dLos_record_c(JKRArchive*, u8);
    void init();
    void setMessage(int);
    void draw();

    /* 0x00 */ u8 field_0x0[0x10];
    /* 0x10 */ J2DPane* mBasePane;
    /* 0x14 */ u8 field_0x14[0x30];
    /* 0x44 */ dFile_amiibo_c* mpAmiibo;
    /* 0x48 */ u8 field_0x48[0x5C];
    /* 0xA4 */ virtual ~dLos_record_c();
};

class dMenu_save_c {
public:
    enum {
        // HD: other numbers, 2 and from 6 on are new
        TYPE_DEFAULT = 1,
        TYPE_ENDING,
        TYPE_RETRY,
        TYPE_WHITE_EVENT,
        TYPE_BLACK_EVENT,
        TYPE_AMIIBO,
        TYPE_REPORT
    };

    enum {
        CURSOR_NO,
        CURSOR_YES,
    };

    enum {
        // HD: another list, most messages have their own place now
        /* 0x00 */ PROC_SAVE_QUESTION0,
        /* 0x01 */ PROC_SAVE_QUESTION,
        /* 0x02 */ PROC_SAVE_QUESTION2,
        /* 0x03 */ PROC_SAVE_QUESTION21,
        /* 0x04 */ PROC_SAVE_QUESTION3,
        /* 0x05 */ PROC_SAVE_QUESTION4,
        /* 0x06 */ PROC_SAVE_GUIDE_OPEN,
        /* 0x07 */ PROC_SAVE_GUIDE_FADE,
        /* 0x08 */ PROC_SAVE_GUIDE,
        /* 0x09 */ PROC_MEMCARD_CHECK,
        /* 0x0A */ PROC_BACK_SAVE_QUESTION,
        /* 0x0B */ PROC_BACK_SAVE_QUESTION2,
        /* 0x0C */ PROC_MEMCARD_ERRMSG_WAIT_KEY,
        /* 0x0D */ PROC_IPL_SELECT_DISP1,
        /* 0x0E */ PROC_IPL_SELECT_DISP2,
        /* 0x0F */ PROC_MEMCARD_ERR_GO_IPL_SEL,
        /* 0x10 */ PROC_IPL_SELECT2_DISP,
        /* 0x11 */ PROC_MEMCARD_ERR_GO_IPL_SEL2,
        /* 0x12 */ PROC_MEMCARD_ERR_GOTO_IPL,
        /* 0x13 */ PROC_MAKE_GAME_FILE_SEL_DISP,
        /* 0x14 */ PROC_MEMCARD_MAKE_GAME_FILE_SEL,
        /* 0x15 */ PROC_MAKE_GAME_FILE_DISP,
        /* 0x16 */ PROC_MEMCARD_MAKE_GAME_FILE,
        /* 0x17 */ PROC_MEMCARD_MAKE_GAME_FILE_WAIT,
        /* 0x18 */ PROC_MEMCARD_COMMAND_END,
        /* 0x19 */ PROC_MEMCARD_COMMAND_END2,
        /* 0x1A */ PROC_MEMCARD_DATA_LOAD_WAIT,
        /* 0x1B */ PROC_MEMCARD_DATA_SAVE_WAIT,
        /* 0x1C */ PROC_MEMCARD_DATA_SAVE_WAIT2,
        /* 0x1D */ PROC_GAME_CONTINUE_DISP,
        /* 0x1E */ PROC_GAME_CONTINUE,
        /* 0x1F */ PROC_GAME_CONTINUE2,
        /* 0x20 */ PROC_GAME_CONTINUE3,
        /* 0x21 */ PROC_OVERWRITE_DISP,
        /* 0x22 */ PROC_OVERWRITE_SELECT,
        /* 0x23 */ PROC_QUIT_DISP,
        /* 0x24 */ PROC_SAVE_END,
        /* 0x25 */ PROC_ENDING_NO_SAVE,
        /* 0x26 */ PROC_ENDING_NO_SAVE2,
        /* 0x27 */ PROC_ENDING_DATA_CHECK,
        /* 0x28 */ PROC_SAVE_WAIT,
        /* 0x29 */ PROC_MANUAL_OPEN,
        /* 0x2A */ PROC_MESSAGE_CHANGE,
        /* 0x2B */ PROC_RETRY_QUESTION0,
        /* 0x2C */ PROC_RETRY_QUESTION1,
        /* 0x2D */ PROC_RETRY_QUESTION2,
        /* 0x2E */ PROC_OPEN_SAVE_SELECT,
        /* 0x2F */ PROC_OPEN_SAVE_SELECT2,
        /* 0x30 */ PROC_OPEN_SAVE_SELECT3,
        /* 0x31 */ PROC_SAVE_SELECT,
        /* 0x32 */ PROC_SAVE_SELECT_MOVE_ANM,
        /* 0x33 */ PROC_SELECT_DATA_OPEN_MOVE,
        /* 0x34 */ PROC_SAVE_YES_NO_SELECT,
        /* 0x35 */ PROC_YES_NO_CURSOR_MOVE_ANM,
        /* 0x36 */ PROC_SAVE_YES_NO_CANCEL_MOVE,
        /* 0x37 */ PROC_SAVE_MOVE_DISP,
        /* 0x38 */ PROC_SAVE_MOVE_DISP2,
        /* 0x39 */ PROC_MSG_WINDOW_INIT_OPEN,
        /* 0x3A */ PROC_MSG_WINDOW_OPEN,
        /* 0x3B */ PROC_MSG_WINDOW_CLOSE,
        /* 0x3C */ PROC_ERR_YES_NO_CURSOR_MOVE_ANM,
        /* 0x3D */ PROC_AMIIBO_OPEN,
        /* 0x3E */ PROC_AMIIBO_SELECT,
        /* 0x3F */ PROC_AMIIBO_LOAD,
        /* 0x40 */ PROC_AMIIBO_CLOSE,
        /* 0x41 */ PROC_REPORT_OPEN,
        /* 0x42 */ PROC_REPORT_WAIT,
        /* 0x43 */ PROC_REPORT_SELECT,
        /* 0x44 */ PROC_REPORT_CURSOR_SHOW,
        /* 0x45 */ PROC_REPORT_QUESTION,
        /* 0x46 */ PROC_REPORT_CANCEL,
        /* 0x47 */ PROC_REPORT_SEND,
        /* 0x48 */ PROC_REPORT_WAIT_NONE,
        /* 0x49 */ PROC_REPORT_CURSOR_SHOW2,
        /* 0x4A */ PROC_REPORT_QUESTION2,
        /* 0x4B */ PROC_REPORT_ACCEPT,
        /* 0x4C */ PROC_NAND_STATE_CHECK,
        /* 0x4D */ PROC_DATA_INIT_SEL,
        /* 0x4E */ PROC_DATA_INIT_DISP,
        /* 0x4F */ PROC_DATA_INIT_WAIT,
        /* 0x50 */ PROC_DATA_INIT_END,
        /* 0x51 */ PROC_DATA_ERROR,
        /* 0x52 */ PROC_CLOSE,  // no place of its own: closeSelect()
    };

    dMenu_save_c();
    void _create();
    void screenSet();
    void initialize();
    void displayInit();
    bool _open();
    int _close();
    void _delete();
    void _move();
    void saveSelAnm();
    void selFileWakuAnm();
    void bookIconAnm();
    void saveQuestion();
    void saveQuestion2();
    void saveQuestion21();
    void saveQuestion3();
    void saveQuestion4();
    void saveGuide();
    void memCardCheck();
    void memCardErrMsgWaitKey();
    void backSaveQuestionInitSet();
    void backSaveQuestion();
    void backSaveQuestion2();
    void closeSelect();
    void closeSelect2();
    void iplSelInitSet();
    void IPLSelectDisp1();
    void IPLSelectDisp2();
    void memCardErrGoIPLSel();
    void IPLSelect2Disp();
    void memCardErrGoIPLSel2();
    void memCardErrGotoIPL();
    void gameFileMakeSelInitSet();
    void makeGameFileSelDisp();
    void memCardMakeGameFileSel();
    void makeGameFileDisp();
    void memCardMakeGameFile();
    void memCardMakeGameFileWait();
    void memCardCommandEnd();
    void memCardCommandEnd2();
    void memCardDataLoadWait();
    void dataWrite();
    void memCardDataSaveWait();
    void memCardDataSaveWait2();
    void gameContinueDisp();
    void gameContinue();
    void gameContinue2();
    void gameContinue3();
    void saveEnd();
    void endingNoSave();
    void endingNoSave2();
    void endingDataCheck();
    void retryQuestion0();
    void retryQuestion1();
    void retryQuestion2();
    void restartInit();
    void saveWait();
    void messageChange();
    int YesNoSelect();
    void msgTxtSet(u16, bool);
    void openSaveSelect();
    void openSaveSelect2();
    void openSaveSelect3();
    void saveSelect();
    void saveSelectStart();
    void selectDataOpenMove();
    void dataSelectAnmSet();
    void saveSelectMoveAnime();
    void saveYesNoSelect();
    void yesnoSelectStart();
    void saveMoveDisp();
    void saveMoveDisp2();
    void yesnoSelectAnmSet(u8);
    void yesNoCursorMoveAnm();
    void yesnoCancelAnmSet();
    void saveYesNoCancelMove();
    void headerTxtSet(u16);
    bool headerTxtChangeAnm();
    void errDispInitSet(int);
    void msgWindowInitOpen();
    void msgWindowOpen();
    void msgWindowClose();
    bool errYesNoSelect(u8, u8);
    void errCurMove(u8, u8);
    void errYesNoCursorMoveAnm();
    void errorTxtSet(u16);
    bool errorTxtChangeAnm();
    void saveSelectOpenInit();
    void selectDataBaseMoveAnmInitSet(int, int);
    bool selectDataBaseMoveAnm();
    void saveSelectOpenAnmSet();
    void selectDataMoveAnmInitSet(int, int);
    bool selectDataMoveAnm();
    void yesnoMenuMoveAnmInitSet(int anmFrame, int frameMax, u8 param_2);
    bool yesnoMenuMoveAnm();
    bool yesnoSelectMoveAnm(u8);
    void yesnoCursorShow();
    void errorMoveAnmInitSet(int, int);
    bool errorMoveAnm();
    void modoruTxtDispAnmInit(u8);
    bool modoruTxtDispAnm();
    void ketteiTxtDispAnmInit(u8);
    bool ketteiTxtDispAnm();
    void selectWakuAlpahAnmInit(u8, u8, u8, u8);
    bool selectWakuAlpahAnm(u8);
    void selFileCursorShow();
    void yesnoWakuAlpahAnmInit(u8, u8, u8, u8);
    bool yesnoWakuAlpahAnm(u8);
    void dataSave();
    void setSaveData(int i_slot);  // HD: one slot at a time
    void setInitSaveData();
    // HD: new, the names are ours
    void saveQuestion0();
    void saveGuideOpen();
    void saveGuideFade();
    void overwriteDisp();
    void overwriteSelect();
    void quitDisp();
    void manualOpen();
    void nandStateCheck();
    void dataInitSel();
    void dataInitDisp();
    void dataInitWait();
    void dataInitEnd();
    void dataError();
    void amiiboOpen();
    void amiiboSelect();
    void amiiboLoad();
    void amiiboClose();
    void reportOpen();
    void reportWait();
    void reportSelect();
    void reportCursorShow();
    void reportQuestion();
    void reportCancel();
    void reportSend();
    void reportWaitNone();
    void reportCursorShow2();
    void reportQuestion2();
    void reportAccept();
    void screenSetGuide();
    void acceptTxtSet(u16);
    void backTxtSet(u16);
    void questionTxtSet(u16);
    void questionMoveAnmInitSet(int, int);
    bool questionMoveAnm();
    void amiiboMoveAnmInitSet(int, int);
    bool amiiboMoveAnm();
    void reportMoveAnmInitSet(int, int);
    bool reportMoveAnm();
    void yesnoReset(u8 i_type);
    bool getTouchTag(u64* o_tag);
    u8 setTouchYesNo(u64 i_tag);
    u8 setTouchFile(u64 i_tag);
    void errMsgClose();
    static bool isTouch();
    void _draw();
    void _draw2();


    u8 getSaveStatus() { return mSaveStatus; }
    u8 getUseType() { return mUseType; }
    u8 getEndStatus() { return mEndStatus; }
    void setUseType(u8 type);

    /* 0x0000 */ JKRArchive* mpArchive;
    /* 0x0004 */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x0008 */ STControl* stick;
    /* 0x000C */ dDlst_MenuSave_c mSaveSel;
    /* 0x0024 */ dDlst_MenuSaveExplain_c mMenuSaveExplain;
    /* 0x0030 */ dSelect_cursor_c* mSelIcon;
    /* 0x0034 */ dFile_warning_c* mWarning;
    /* 0x0038 */ dFile_info_c* mFileInfo[3];
    /* 0x0044 */ dFile_amiibo_c* mpAmiibo;
    /* 0x0048 */ dLos_record_c* mpReport;
    /* 0x004C */ dHdDialog_c* mpDialog;
    /* 0x0050 */ J2DAnmTransform* field_0x40;
    /* 0x0054 */ J2DAnmTransform* field_0x44;
    /* 0x0058 */ J2DAnmTransform* field_hd_0x58;
    /* 0x005C */ J2DAnmTransform* field_0x48;
    /* 0x0060 */ J2DAnmTransform* field_0x4c;
    /* 0x0064 */ s32 field_0x50;
    /* 0x0068 */ u8 mSelectedFile;
    /* 0x0069 */ u8 mLastSelFile;
    /* 0x006A */ u8 mPrevSelFile;
    /* 0x006C */ CPaneMgr* mpSelectMoveBase;
    /* 0x0070 */ int mDataBaseMoveAnmFrame;
    /* 0x0074 */ int mDataBaseMoveFrameMax;
    /* 0x0078 */ u8 field_0x64;
    /* 0x007C */ CPaneMgr* mpSelData[5];
    /* 0x0090 */ int field_0x74[5];
    /* 0x00A4 */ int field_0x80;
    /* 0x00A8 */ CPaneMgr* mpNoYes[2];
    /* 0x00B0 */ int field_0x8c[2];
    /* 0x00B8 */ int mYesNoMoveAnmFrame;
    /* 0x00BC */ int mYesNoMoveAnmMax;
    /* 0x00C0 */ u8 field_0x9c;
    /* 0x00C1 */ u8 field_0x9e;
    /* 0x00C4 */ J2DPane* field_0xa0;
    /* 0x00C8 */ u8 field_0xa4[0x10];
    /* 0x00D8 */ J2DAnmTransform* mQuestionBck;
    /* 0x00DC */ int mQuestionFrame;
    /* 0x00E0 */ int mQuestionFrameMax;
    /* 0x00E4 */ J2DPane* mQuestionPane;
    /* 0x00E8 */ J2DTextBox* mQuestionTxt;
    /* 0x00EC */ J2DTextBox* mGameOverTxt;
    /* 0x00F0 */ J2DPane* field_0xb4;
    /* 0x00F4 */ int field_0xb8;
    /* 0x00F8 */ int field_0xbc;
    /* 0x00FC */ CPaneMgrAlpha* mpErrTxtPane[2];
    /* 0x0104 */ char* mpErrTxt[2];
    /* 0x010C */ u8 mErrTxtType;
    /* 0x010D */ u8 mErrTxtAnmComplete;
    /* 0x010E */ u8 field_0xd2;
    /* 0x0110 */ CPaneMgr* mpSelWakuMoyo[5];
    /* 0x0124 */ CPaneMgr* mpSelWakuGold[5];
    /* 0x0138 */ CPaneMgr* mpSelWakuGold2[5];
    /* 0x014C */ CPaneMgr* mpBookWaku[5];
    /* 0x0160 */ u8 field_0x104[5];
    /* 0x0165 */ u8 field_0x107[5];
    /* 0x016A */ u8 field_0x10a[5];
    /* 0x0170 */ J2DAnmTransform* mAmiiboBck;
    /* 0x0174 */ J2DPane* mAmiiboPane;
    /* 0x0178 */ int mAmiiboFrame;
    /* 0x017C */ int mAmiiboFrameMax;
    /* 0x0180 */ J2DAnmTransform* mReportBck;
    /* 0x0184 */ J2DPane* mReportPane;
    /* 0x0188 */ int mReportFrame;
    /* 0x018C */ int mReportFrameMax;
    /* 0x0190 */ J2DPane* mAmiiboTitlePane;
    /* 0x0194 */ CPaneMgrAlpha* mHeaderTxtPane2;
    /* 0x0198 */ u8 mIsPopHeader;
    /* 0x019C */ int field_hd_0x19c;
    /* 0x01A0 */ int field_hd_0x1a0;
    /* 0x01A4 */ CPaneMgr* mNoYesBase[2];
    /* 0x01AC */ CPaneMgr* mNoYesGold[2];
    /* 0x01B4 */ CPaneMgr* mNoYesGold2[2];
    /* 0x01BC */ u8 mNoYesWakuStartAlpha[2];
    /* 0x01BE */ u8 mNoYesWakuEndAlpha[2];
    /* 0x01C0 */ u8 mNoYesWakuAnmTimer[2];
    /* 0x01C4 */ CPaneMgr* mpNoYesTxt[2];
    /* 0x01CC */ J2DAnmColor* mpFileWakuAnm;
    /* 0x01D0 */ int mFileWakuAnmFrame;
    /* 0x01D4 */ J2DAnmTextureSRTKey* mpFileWakuRotAnm;
    /* 0x01D8 */ int mFileWakuRotAnmFrame;
    /* 0x01DC */ J2DAnmColor* field_0x150;
    /* 0x01E0 */ int field_0x154;
    /* 0x01E4 */ J2DAnmTextureSRTKey* field_0x158;
    /* 0x01E8 */ int field_0x15c;
    /* 0x01EC */ J2DAnmTevRegKey* field_0x160;
    /* 0x01F0 */ int field_0x164;
    /* 0x01F4 */ CPaneMgrAlpha* mpHeaderTxtPane[2];
    /* 0x01FC */ char* mpHeaderTxt[2];
    /* 0x0204 */ u8 mHeaderTxtType;
    /* 0x0205 */ u8 mHeaderAnmComplete;
    /* 0x0206 */ u8 field_0x17a;
    /* 0x0208 */ CPaneMgrAlpha* mpDataBase[3];
    /* 0x0214 */ CPaneMgrAlpha* mpNoDataBase[3];
    /* 0x0220 */ CPaneMgr* mEManualTxtPane;
    /* 0x0224 */ CPaneMgr* mExitTxtPane;
    /* 0x0228 */ CPaneMgrAlpha* mpBBtnIcon;
    /* 0x022C */ CPaneMgrAlpha* mpABtnIcon;
    /* 0x0230 */ u8 field_0x19c;
    /* 0x0231 */ u8 field_0x19d;
    /* 0x0234 */ CPaneMgrAlpha* mpBackTxt;
    /* 0x0238 */ CPaneMgrAlpha* mpConfirmTxt;
    /* 0x023C */ u8 field_0x1a8;
    /* 0x023D */ u8 field_0x1a9;
    /* 0x023E */ u8 field_0x1aa[3];
    /* 0x0241 */ u8 field_0x1ad[3];
    /* 0x0244 */ u8 mDisplayMenu;
    /* 0x0245 */ u8 field_0x1b1;
    /* 0x0246 */ u8 mMenuProc;
    /* 0x0247 */ u8 field_0x1b3;
    /* 0x0248 */ u8 field_0x1b4;
    /* 0x0249 */ u8 mErrProc;
    /* 0x024A */ u8 mYesNoCursor;
    /* 0x024B */ u8 mYesNoPrevCursor;
    /* 0x024C */ u8 field_0x1b9;
    /* 0x024D */ u8 mSaveStatus;
    /* 0x024E */ u8 mEndStatus;
    /* 0x024F */ u8 mUseType;
    /* 0x0250 */ u8 mWaitTimer;
    /* 0x0251 */ u8 mAmiiboTimer;  // HD: new
    /* 0x0252 */ u8 field_0x1bf;
    /* 0x0253 */ u8 field_0x1c0;
    /* 0x0254 */ void (dMenu_save_c::*mpErrFunc)();
    /* 0x025C */ u8 mSaveBuffer[0xE00];
    /* 0x105C */ u8 field_0x2190;
    /* 0x105D */ u8 field_hd_0x105d;
    /* 0x105E */ u8 field_0x2195;
    /* 0x1060 */ int mCmdState;
    /* 0x1064 */ u8 field_hd_0x1064[2];
    /* 0x1066 */ u8 field_0x21a0;
    /* 0x1067 */ u8 field_0x21a1;
    /* 0x1068 */ u8 mTouchNum;
    /* 0x1069 */ u8 field_0x21a2;
    /* 0x106A */ u8 field_hd_0x106a;
    /* 0x106C */ int field_hd_0x106c;
    /* 0x1070 */ J2DTextBox* mAcceptTxt[5];
    /* 0x1084 */ J2DTextBox* mBackTxt[5];
    /* 0x1098 */ J2DPicture* mAcceptBtn;
    /* 0x109C */ J2DPicture* mBackBtn;
    /* 0x10A0 */ CPaneMgr* mGuideAbtnPane;
    /* 0x10A4 */ CPaneMgr* mGuideBbtnPane;
    /* 0x10A8 */ CPaneMgr* mGuideAtxtPane;
    /* 0x10AC */ CPaneMgr* mGuideBtxtPane;

    /* 0x10B0 */ virtual ~dMenu_save_c();
};

#endif /* D_MENU_D_MENU_SAVE_H */
