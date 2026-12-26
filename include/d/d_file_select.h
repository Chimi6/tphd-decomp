#ifndef D_FILE_D_FILE_SELECT_H
#define D_FILE_D_FILE_SELECT_H

#include "d/d_com_inf_game.h"
#include "m_Do/m_Do_MemCard.h"
#include "d/d_file_sel_warning.h"
#include "d/d_msg_string.h"
#include "d/d_name.h"
#include "JSystem/J3DGraphLoader/J3DModelLoader.h"
#include "JSystem/J3DGraphLoader/J3DAnmLoader.h"

class dFile_info_c;

// HD: new, shows whether an amiibo can be read; named after what it seems to be
class dAmiiboIcon_c {
public:
    dAmiiboIcon_c(int, int, f32, f32);
    ~dAmiiboIcon_c();
    void move(bool i_isHidden);

    /* 0x00 */ u8 field_0x00[0x18];
};

// HD: new, the screen that comes up over the file menu (state in mState)
class dFile_amiibo_c : public dDlst_base_c {
public:
    dFile_amiibo_c(u8, u8);

    void open();
    void close();
    void move();

    virtual void draw();
    virtual ~dFile_amiibo_c();

    /* 0x004 */ u8 field_0x004[0x3dc];
    /* 0x3E0 */ int field_0x3e0;
    /* 0x3E4 */ int field_0x3e4;
    /* 0x3E8 */ u8 field_0x3e8[0x5c];
    /* 0x444 */ int mState;
    /* 0x448 */ u8 field_0x448[8];
};

class dDlst_FileSel_c : public dDlst_base_c {
public:
    void draw();
    virtual ~dDlst_FileSel_c() {
        delete Scr;
        delete mMessageString;
        delete mpAmiiboIcon;
    }

    dDlst_FileSel_c() {
        font[0] = mDoExt_getMesgFont();
        JUT_ASSERT(104, font[0] != NULL);

        font[1] = mDoExt_getSubFont();
        JUT_ASSERT(107, font[1] != NULL);

        mMessageString = new dMsgString_c();
        JUT_ASSERT(110, mMessageString != NULL);

        mpAmiiboIcon = new dAmiiboIcon_c(2, 2, -77.5f, 441.0f);
    }

    /* 0x04 */ J2DScreen* Scr;
    /* 0x08 */ JUTFont* font[2];
    /* 0x10 */ dMsgString_c* mMessageString;
    /* 0x14 */ dAmiiboIcon_c* mpAmiiboIcon;  // HD: new
};

class dFile_select3D_c {
public:
    dFile_select3D_c();
    virtual ~dFile_select3D_c();
    void _create(u8, u8);
    void _delete();
    void freeHeap();
    void _move();
    void draw();
    void setJ3D(char const*, char const*, char const*);
    void set_mtx();
    void animePlay();
    void animeEntry();
    void createMaskModel();
    void createMirrorModel();
    void toItem3Dpos(f32, f32, f32, cXyz*);
    void calcViewMtx(Mtx);

    void drawOff() { mpModel = 0; }
    void setBasePane(CPaneMgr* paneMgr) { mPaneMgr = paneMgr; }
    void setBase2Pane(J2DPane* pane) { mPane = pane; }

    /* 0x0004 */ JKRSolidHeap* mpSolidHeap;
    /* 0x0008 */ J3DModel* mpModel;
    /* 0x000C */ mDoExt_bckAnm* mBckAnm;
    /* 0x0010 */ mDoExt_brkAnm* mBrkAnm;
    /* 0x0014 */ dKy_tevstr_c mTevstr;
    /* 0x039C */ CPaneMgr* mPaneMgr;
    /* 0x03A0 */ J2DPane* mPane;
    /* 0x03A4 */ cXyz field_0x03a4;
    /* 0x03B0 */ csXyz field_0x03b0;
    /* 0x03B6 */ u8 padding[2];
    /* 0x03B8 */ cXyz field_0x03b8;
    /* 0x03C4 */ f32 field_0x03c4;
    /* 0x03C8 */ f32 field_0x03c8;
    /* 0x03CC */ u8 field_0x03CC[0x03CE - 0x03CC];
    /* 0x03CE */ u8 mMirrorIdx;
    /* 0x03CF */ u8 mMaskIdx;
};

class dDlst_FileSelYn_c : public dDlst_base_c {
public:
    void draw();
    virtual ~dDlst_FileSelYn_c() { delete ScrYn; }

    /* 0x04 */ J2DScreen* ScrYn;
    /* 0x08 */ u8 field_0x08[4];
};

class dDlst_FileSelDt_c : public dDlst_base_c {
public:
    void draw();
    virtual ~dDlst_FileSelDt_c() { delete ScrDt; }

    /* 0x04 */ J2DScreen* ScrDt;
    /* 0x08 */ J2DPane* mpPane;
    /* 0x0C */ J2DPane* mpPane2;
};

class dDlst_FileSelCp_c : public dDlst_base_c {
public:
    void draw();
    virtual ~dDlst_FileSelCp_c() { delete Scr; }

    /* 0x04 */ J2DScreen* Scr;
    /* 0x08 */ bool isShow;
    /* 0x0C */ J2DPane* mpPane1;
    /* 0x10 */ J2DPane* mpPane2;
};

class dDlst_FileSel3m_c : public dDlst_base_c {
public:
    void draw();
    virtual ~dDlst_FileSel3m_c() { delete Scr3m; }

    /* 0x04 */ J2DScreen* Scr3m;
    /* 0x08 */ u8 field_0x08[4];
};

// HD: new, the button guide
class dDlst_FileSelGuide_c : public dDlst_base_c {
public:
    void draw();
    virtual ~dDlst_FileSelGuide_c() { delete ScrGuide; }

    /* 0x04 */ J2DScreen* ScrGuide;
    /* 0x08 */ u8 field_0x08[4];
};

// HD: new, the message window
class dDlst_FileSelMsg_c : public dDlst_base_c {
public:
    dDlst_FileSelMsg_c();
    void draw();
    virtual ~dDlst_FileSelMsg_c() {
        delete mpBlackPict;
        delete ScrMsg;
    }

    /* 0x04 */ J2DScreen* ScrMsg;
    /* 0x08 */ u8 field_0x08[4];
    /* 0x0C */ J2DPicture* mpBlackPict;
    /* 0x10 */ u8 mBlackAlpha;
};

// HD: new, the buttons to touch
class dDlst_FileSelCont_c : public dDlst_base_c {
public:
    void draw();
    virtual ~dDlst_FileSelCont_c() { delete ScrCont; }

    /* 0x04 */ J2DScreen* ScrCont;
    /* 0x08 */ u8 field_0x08[4];
};

class dFs_HIO_c : public JORReflexible {
public:
    dFs_HIO_c();
    virtual ~dFs_HIO_c() {}

    void genMessage(JORMContext*);

    /* 0x0000 */ // void* vtable;
    /* 0x0004 */ s8 no;
    /* 0x0005 */ u8 select_icon_appear_frames;
    /* 0x0006 */ u8 base_effect_appear_frames;
    /* 0x0007 */ u8 char_switch_frames;
    /* 0x0008 */ u8 select_box_appear_frames;
    /* 0x0009 */ u8 copy_erase_frames;
    /* 0x000A */ u8 field_0x000a;
    /* 0x000B */ u8 appear_display_wait_frames;
    /* 0x000C */ u8 card_wait_frames;
    /* 0x000D */ u8 field_0x000d;
    /* 0x000E */ u8 field_0x000e[2];
    /* 0x0010 */ f32 test_frame_counts[3];
#if VERSION == VERSION_GCN_PAL
    u8 temp_padding[0x1D];
#endif
    /* 0x001C */ u8 title_mesg_check;
    /* 0x001D */ u8 title_msg_check_sel;
    /* 0x001E */ u8 error_mesg_check;
    /* 0x001F */ u8 error_msg_check_sel;
    /* 0x0020 */ u8 mask_mirror_test_display;
    /* 0x0021 */ u8 test_mask_display;
    /* 0x0022 */ u8 test_mirror_display;
    /* 0x0023 */ u8 field_0x0023;
};

// HD: one save slot as it lies in the console's storage
struct dFile_saveData_c {
    /* 0x000 */ dSv_save_c mSave;
    /* 0x958 */ u8 field_0x958[0x4A0];  // the same new block as in dSv_info_c
    /* 0xDF8 */ u32 mCheckSum[2];
};

class dFile_select_c {
public:
    typedef void (dFile_select_c::*DispFunc)();

    enum DataSelProc_e {
        /* 0x00 */ DATASELPROC_MEMCARD_CHECK_MAIN,
        /* 0x01 */ DATASELPROC_DATA_SELECT_IN,
        /* 0x02 */ DATASELPROC_DATA_SELECT_INIT,
        /* 0x03 */ DATASELPROC_DATA_SELECT,
        /* 0x04 */ DATASELPROC_DATA_SELECT_MOVE_ANIME,
        /* 0x05 */ DATASELPROC_SELECT_DATA_OPEN_MOVE,
        /* 0x06 */ DATASELPROC_SELECT_DATA_NAME_MOVE,
        /* 0x07 */ DATASELPROC_SELECT_DATA_OPENERASE_MOVE,
        /* 0x08 */ DATASELPROC_CONT_SELECT_INIT,
        /* 0x09 */ DATASELPROC_CONT_SELECT,
        /* 0x0A */ DATASELPROC_CONT_SELECT_MOVE_ANM,
        /* 0x0B */ DATASELPROC_CONT_TO_DATA_SELECT,
        /* 0x0C */ DATASELPROC_CONT_TO_MANUAL,
        /* 0x0D */ DATASELPROC_CONT_DATA_MOVE,
        /* 0x0E */ DATASELPROC_CONT_DATA_MOVE_WAIT,
        /* 0x0F */ DATASELPROC_MENU_SELECT,
        /* 0x10 */ DATASELPROC_MENU_SELECT_MOVE_ANM,
        /* 0x11 */ DATASELPROC_TO_NAME_MOVE,
        /* 0x12 */ DATASELPROC_TO_COPY_PANE_MOVE,
        /* 0x13 */ DATASELPROC_TO_ERASE_PANE_MOVE,
        /* 0x14 */ DATASELPROC_BACK_SELECT_MOVE,
        /* 0x15 */ DATASELPROC_MENU_TO_CONT_MOVE,
        /* 0x16 */ DATASELPROC_NAME_TO_DATA_SELECT_MOVE,
        /* 0x17 */ DATASELPROC_NAME_INPUT_WAIT,
        /* 0x18 */ DATASELPROC_NAME_INPUT,
        /* 0x19 */ DATASELPROC_NAME_INPUT_FADE,
        /* 0x1A */ DATASELPROC_NAME_INPUT2_MOVE,
        /* 0x1B */ DATASELPROC_NAME_INPUT2,
        /* 0x1C */ DATASELPROC_NAME_INPUT_CANCEL_MOVE,
        /* 0x1D */ DATASELPROC_BACK_NAME_INPUT_MOVE0,
        /* 0x1E */ DATASELPROC_BACK_NAME_INPUT_MOVE,
        /* 0x1F */ DATASELPROC_COPY_DATA_TO_SELECT,
        /* 0x20 */ DATASELPROC_COPY_DATA_TO_SELECT_MOVE_ANM,
        /* 0x21 */ DATASELPROC_COPY_TO_SEL_BACK,
        /* 0x22 */ DATASELPROC_COPY_TO_SEL_PANE_MOVE,
        /* 0x23 */ DATASELPROC_YES_NO_SELECT,
        /* 0x24 */ DATASELPROC_YES_NO_CANCEL_MOVE,
        /* 0x25 */ DATASELPROC_YES_NO_CURSOR_MOVE_ANM,
        /* 0x26 */ DATASELPROC_CMD_EXEC_PANE_MOVE0,
        /* 0x27 */ DATASELPROC_COMMAND_EXEC,
        /* 0x28 */ DATASELPROC_DATA_ERASE_WAIT,
        /* 0x29 */ DATASELPROC_DATA_ERASE_WAIT2,
        /* 0x2A */ DATASELPROC_DATA_COPY_WAIT,
        /* 0x2B */ DATASELPROC_DATA_COPY_WAIT2,
        /* 0x2C */ DATASELPROC_COPY_PANE_MOVE_OK,
        /* 0x2D */ DATASELPROC_COPY_PANE_MOVE_OK2,
        /* 0x2E */ DATASELPROC_ERASE_PANE_MOVE_OK,
        /* 0x2F */ DATASELPROC_ERASE_PANE_MOVE_OK2,
        /* 0x30 */ DATASELPROC_ERROR_MSG_PANE_MOVE,
        /* 0x31 */ DATASELPROC_ERASE_END_BACK_SELECT_WAIT,
        /* 0x32 */ DATASELPROC_ERASE_END_BACK_SELECT,
        /* 0x33 */ DATASELPROC_BACK_DAT_SEL_WAIT,
        /* 0x34 */ DATASELPROC_BACK_DAT_SEL_WAIT2,
        /* 0x35 */ DATASELPROC_BACK_DAT_SEL_PANE_MOVE,
        /* 0x36 */ DATASELPROC_TO_NAME_MOVE2,
        /* 0x37 */ DATASELPROC_AMIIBO_MOVE,
        /* 0x38 */ DATASELPROC_AMIIBO_LOAD_WAIT,
        /* 0x39 */ DATASELPROC_NEXT_MODE_WAIT,
        /* 0x3A */ DATASELPROC_MANUAL_OPEN,  // HD: new
    };

    enum MemCardCheckProc_e {
        /* 0x00 */ MEMCARDCHECKPROC_STAT_CHECK,
        /* 0x01 */ MEMCARDCHECKPROC_LOAD_WAIT,
        /* 0x02 */ MEMCARDCHECKPROC_ERRMSG_WAIT_KEY,
        /* 0x03 */ MEMCARDCHECKPROC_NO_SAVE_SEL_DISP,
        /* 0x04 */ MEMCARDCHECKPROC_ERRMSG_WAIT_NO_SAVE_SEL,
        /* 0x05 */ MEMCARDCHECKPROC_MAKE_GAMEFILE_SEL,
        /* 0x06 */ MEMCARDCHECKPROC_MAKE_GAMEFILE_SEL_DISP,
        /* 0x07 */ MEMCARDCHECKPROC_MAKE_GAMEFILE,
        /* 0x08 */ MEMCARDCHECKPROC_MAKE_GAMEFILE_WAIT,
        /* 0x09 */ MEMCARDCHECKPROC_MAKE_GAMEFILE_CHECK,
        /* 0x0A */ MEMCARDCHECKPROC_NO_FILESPACE_DISP,
        /* 0x0B */ MEMCARDCHECKPROC_GOTO_IPL_SELECT_DISP,
        /* 0x0C */ MEMCARDCHECKPROC_GOTO_IPL_SELECT,
        /* 0x0D */ MEMCARDCHECKPROC_GOTO_IPL,
        /* 0x0E */ MEMCARDCHECKPROC_MSG_WINDOW_INIT_OPEN,
        /* 0x0F */ MEMCARDCHECKPROC_MSG_WINDOW_OPEN,
        /* 0x10 */ MEMCARDCHECKPROC_MSG_WINDOW_CLOSE,
        /* 0x11 */ MEMCARDCHECKPROC_ERR_YESNO_CURSOR_MOVE_ANM,
        /* 0x12 */ MEMCARDCHECKPROC_SAVEDATA_CLEAR,
        /* 0x13 */ MEMCARDCHECKPROC_NAND_STAT_CHECK,
        /* 0x14 */ MEMCARDCHECKPROC_GAMEFILE_INIT_SEL,
        /* 0x15 */ MEMCARDCHECKPROC_GAMEFILE_INIT_SEL_DISP,
        /* 0x16 */ MEMCARDCHECKPROC_GAMEFILE_INIT,
        /* 0x17 */ MEMCARDCHECKPROC_GAMEFILE_INIT_CHECK,
    };

    dFile_select_c(JKRArchive*);
    virtual ~dFile_select_c();
    void _create();
    void _move();
    void selFileWakuAnm();
    void bookIconAnm();
    void selCopyFileWakuAnm();
    void copyBookIconAnm();
    void dataDelEffAnm();
    void dataCopyEffAnm();
    void selectDataBaseMoveAnmInitSet(int, int);
    bool selectDataBaseMoveAnm();
    void dataSelectInAnmSet();
    void dataSelectIn();
    void dataSelectInit();
    void dataSelect();
    void dataSelectStart();
    void selectDataMoveAnmInitSet(int, int);
    bool selectDataMoveAnm();
    void dataSelectAnmSet();
    void dataSelectMoveAnime();
    void makeRecInfo(u8);
    void selectDataOpenMove();
    void selectDataNameMove();
    void selectDataOpenEraseMove();
    void menuSelect();
    void menuSelectStart();
    void menuSelectCansel();
    void menuMoveAnmInitSet(int, int);
    bool menuMoveAnm();
    void menuSelectAnmSet();
    void menuSelectMoveAnm();
    void ToNameMove();
    void ToNameMove2();
    void nameInputWait();
    void nameInput();
    void nameToDataSelectMove();
    void nameInputFade();
    void nameInput2Move();
    void nameInput2();
    void backNameInputMove0();
    void backNameInputMove();
    void ToCopyPaneMove();
    void ToErasePaneMove();
    void backSelectMove();
    void copySelMoveAnmInitSet(int, int);
    void setSaveDataForCopySel();
    void copyDataToSelect();
    void copyDataToSelectStart();
    void copyDataToSelectCansel();
    void copyDataToSelectMoveAnmSet();
    void copyDataToSelectMoveAnm();
    void copySelectWakuAlpahAnmInit(u8, u8, u8, u8);
    bool copySelectWakuAlpahAnm(u8);
    u8 getCptoNum(u8);
    void copyToSelBack();
    void copyToSelPaneMove();
    void yesnoMenuMoveAnmInitSet(int, int);
    bool yesnoMenuMoveAnm();
    bool yesnoSelectMoveAnm();
    void yesnoCursorShow();
    void YesNoSelect();
    void yesNoSelectStart();
    void yesnoSelectAnmSet();
    void yesnoCancelAnmSet();
    void YesNoCancelMove();
    void yesNoCursorMoveAnm();
    void CmdExecPaneMove0();
    void CommandExec();
    void DataEraseWait();
    void DataEraseWait2();
    void ErasePaneMoveOk();
    void ErasePaneMoveOk2();
    void eraseEndBackSelectWait();
    void eraseEndBackSelect();
    void DataCopyWait();
    void DataCopyWait2();
    void copyPaneMoveOk();
    void copyPaneMoveOk2();
    void ErrorMsgPaneMove();
    void backDatSelPaneMove();
    void backDatSelWait();
    void backDatSelWait2();
    void nextModeWait();
    void screenSet();
    void screenSetCopySel();
    void screenSetYesNo();
    void screenSet3Menu();
    void screenSetDetail();
    void setWakuAnm();
    void displayInit();
    void setSaveData(int);  // HD: one slot at a time
    void headerTxtSet(u16, u8, u8);
    bool headerTxtChangeAnm();
    void modoruTxtChange(u8);
    void modoruTxtDispAnmInit(u8);
    bool modoruTxtDispAnm();
    void ketteiTxtDispAnmInit(u8);
    bool ketteiTxtDispAnm();
    void selectWakuAlpahAnmInit(u8, u8, u8, u8);
    bool selectWakuAlpahAnm(u8);
    void selFileCursorShow();
    void menuWakuAlpahAnmInit(u8, u8, u8, u8);
    bool menuWakuAlpahAnm(u8);
    void menuCursorShow();
    void yesnoWakuAlpahAnmInit(u8, u8, u8, u8);
    bool yesnoWakuAlpahAnm(u8);
    void _draw();
    void errorMoveAnmInitSet(int, int);
    bool errorMoveAnm();
    void errDispInitSet(int, int);
    void MemCardCheckMain();
    void MemCardStatCheck();
    void MemCardLoadWait();
    void MemCardErrMsgWaitKey();
    void noFileSpaceDispInit();
    void MemCardNoFileSpaceDisp();
    void iplSelDispInit();
    void MemCardGotoIPLSelectDisp();
    void MemCardGotoIPLSelect();
    void MemCardGotoIPL();
    void noSaveSelDispInit();
    void MemCardNoSaveSelDisp();
    void MemCardErrMsgWaitNoSaveSel();
    void MemCardMakeGameFileSel();
    void MemCardMakeGameFileSelDisp();
    void MemCardMakeGameFile();
    void MemCardMakeGameFileWait();
    void MemCardMakeGameFileCheck();
    void MemCardMsgWindowInitOpen();
    void MemCardMsgWindowOpen();
    void MemCardMsgWindowClose();
    bool errYesNoSelect();
    void errCurMove(u8);
    void MemCardErrYesNoCursorMoveAnm();
    void errorTxtSet(u16);
    bool errorTxtChangeAnm();
    bool fileRecScaleAnm();
    void fileRecScaleAnmInitSet2(f32, f32);
    bool fileRecScaleAnm2();
    bool fileInfoScaleAnm();
    void nameMoveAnmInitSet(int, int);
    bool nameMoveAnm();
    void MemCardSaveDataClear();
    void setInitSaveData();

    // HD: new, the names are ours
    void contSelectInit();
    void contSelect();
    void contSelectMoveAnm();
    void contToDataSelect();
    void contToManual();
    void contDataMove();
    void contDataMoveWait();
    void menuToContMove();
    void nameInputCancelMove();
    void amiiboMove();
    void amiiboLoadWait();
    void screenSetAmiibo();
    void screenSetGuide();
    void screenSetMsg();
    void screenSetCont();
    void setBackTxt(u32);
    void setAcceptTxt(u32);
    void dispSaveData(int);
    void msgTxtSet(u16);
    void msgMoveAnmInitSet(int, int);
    bool msgMoveAnm();
    void contMoveAnmInitSet(int, int);
    bool contMoveAnm();
    void contCursorShow();
    void fileInfoScaleAnmInitSet(int, int);
    void toNameSelect();
    void setSaveDataToGame();
    void gameStart();
    bool getTouchTag(u64*);
    void manualOpen();
    int getTouchFile(u64);
    int getTouchCont(u64);
    int getTouchMenu(u64);
    int getTouchCopy(u64);
    int getTouchYesNo(u64);

    void dataSave();

    void loadFileNAND();
    void errDispInitSet(char*);
    void nandStatCheck();
    void gameFileInitSel();
    void gameFileInitSelDisp();
    void gameFileInit();
    void gameFileInitCheck();

    #if DEBUG
    void titleMsgCheck();
    void errorMsgCheck();
    #endif

    void draw() {
        _draw();
    }

    u8 getFadeFlag() { return mFadeFlag; }
    int isDataNew(u8 i) { return mIsDataNew[i]; }
    int isSelectEnd() { return mIsSelectEnd; }
    int getSelectNum() { return mSelectNum; }
    void setUseType(u8 type) { mUseType = type; }

    /* 0x0000 */ u8 field_0x04[4];
    /* 0x0004 */ JKRArchive* mpArchive;
    /* 0x0008 */ dFile_select3D_c* mpFileSelect3d;
    /* 0x000C */ dDlst_FileSel_c fileSel;
    /* 0x0024 */ dDlst_FileSelDt_c mSelDt;
    /* 0x0034 */ dDlst_FileSelCp_c mCpSel;
    /* 0x0048 */ dDlst_FileSelYn_c mYnSel;
    /* 0x0054 */ dDlst_FileSel3m_c m3mSel;
    /* 0x0060 */ dDlst_FileSelGuide_c mGuideSel;  // HD: the button guide
    /* 0x006C */ dDlst_FileSelMsg_c mMsgSel;  // HD: the message window
    /* 0x0080 */ dDlst_FileSelCont_c mContSel;  // HD: the buttons to touch
    /* 0x008C */ dFile_amiibo_c* mpAmiibo;  // HD: new
    /* 0x0090 */ dSelect_cursor_c* mSelIcon;
    /* 0x0094 */ dSelect_cursor_c* mSelIcon2;
    /* 0x0098 */ dName_c* mpName;
    /* 0x009C */ dFile_warning_c* mpFileWarning;
    /* 0x00A0 */ dFile_info_c* mFileInfo[3];
    /* 0x00AC */ dFile_info_c* mCpFileInfo[2];
    /* 0x00B4 */ J2DAnmTransform* mBaseMoveAnm;
    /* 0x00B8 */ J2DAnmTransform* field_0x0088;
    /* 0x00BC */ J2DAnmTransform* mYnSelBck3;
    /* 0x00C0 */ J2DAnmTransform* mYnSelBck3Hd;  // HD: new
    /* 0x00C4 */ J2DAnmTransform* field_0x0090;
    /* 0x00C8 */ J2DAnmTransform* field_0x0094;
    /* 0x00CC */ J2DAnmTransform* field_0x0098;
    /* 0x00D0 */ J2DAnmTransform* field_0x009c;
    /* 0x00D4 */ s32 field_0x00a0;
    /* 0x00D8 */ CPaneMgr* mBaseMovePane;
    /* 0x00DC */ u8 field_0x00a8[0xb0-0xa8];
    /* 0x00E4 */ s32 mBaseMoveAnmFrame;
    /* 0x00E8 */ s32 mBaseMoveAnmFrameMax;
    /* 0x00EC */ u8 field_0x00b8;
    /* 0x00ED */ u8 field_0x00b9;
    /* 0x00EE */ u8 field_0x00ba;
    /* 0x00EF */ u8 field_0x00bb;
    /* 0x00F0 */ CPaneMgr* mSelFilePanes[4];
    /* 0x0100 */ f32 field_0x00c8[4];
    /* 0x0110 */ f32 field_0x00d4[4];
    /* 0x0120 */ s32 field_0x00e0[4];
    /* 0x0130 */ s32 field_0x00ec;
    /* 0x0134 */ CPaneMgr* mYnSelPane[2];
    /* 0x013C */ s32 field_0x00f8[2];
    /* 0x0144 */ s32 field_0x0100;
    /* 0x0148 */ s32 field_0x0104;
    /* 0x014C */ bool field_0x0108;
    /* 0x014D */ bool field_0x0109;
    /* 0x014E */ u8 field_0x10a[2];
    /* 0x0150 */ J2DPane* mBaseSubPane;
    /* 0x0154 */ int field_0x0110;
    /* 0x0158 */ int field_0x0114;
    /* 0x015C */ J2DPane* m3mMenuPane;
    /* 0x0160 */ J2DPane* mNameBasePane;
    /* 0x0164 */ int field_0x0120;
    /* 0x0168 */ int field_0x0124;
    /* 0x016C */ bool field_0x0128;
    /* 0x016D */ u8 field_0x0129[0x012C - 0x0129];
    /* 0x0170 */ J2DPane* mErrorMsgPane;
    /* 0x0174 */ int field_0x0130;
    /* 0x0178 */ int field_0x0134;
    /* 0x017C */ CPaneMgrAlpha* mErrorMsgTxtPane[2];
    /* 0x0184 */ char* mErrorMsgStringPtr[2];
    /* 0x018C */ u8 mErrorTxtDispIdx;
    /* 0x018D */ u8 field_0x0149;
    /* 0x018E */ bool field_0x014a;
    /* 0x018F */ bool field_0x014b;
    /* 0x0190 */ u8 field_hd_0x190[4];  // HD: new
    /* 0x0194 */ CPaneMgrAlpha* mMsgBasePane;  // HD: new
    /* 0x0198 */ CPaneMgr* mGuideTxtPane;  // HD: new
    /* 0x019C */ CPaneMgrAlpha* mDeleteEfPane[3];
    /* 0x01A8 */ CPaneMgrAlpha* mCopyEfPane[3];
    /* 0x01B4 */ CPaneMgr* mSelFileMoyoPane[4];
    /* 0x01C4 */ CPaneMgr* mSelFileGoldPane[4];
    /* 0x01D4 */ CPaneMgr* mSelFileGold2Pane[4];
    /* 0x01E4 */ CPaneMgr* mSelFilePane_Book_l[4];
    /* 0x01F4 */ u8 field_0x0194[4];
    /* 0x01F8 */ u8 field_0x0197[4];
    /* 0x01FC */ u8 field_0x019a[4];
    /* 0x0200 */ CPaneMgrAlpha* mYnSelPane_m[2];
    /* 0x0208 */ CPaneMgrAlpha* mYnSelPane_g[2];
    /* 0x0210 */ CPaneMgrAlpha* mYnSelPane_gr[2];
    /* 0x0218 */ u8 field_0x01b8[2];
    /* 0x021A */ u8 field_0x01ba[2];
    /* 0x021C */ u8 field_0x01bc[2];
    /* 0x021E */ u8 field_0x01be[2];
    /* 0x0220 */ CPaneMgr* mYnSelTxtPane[2];
    /* 0x0228 */ J2DAnmColor* mFileSelBpk;
    /* 0x022C */ s32 mSelFileBpkFrame;
    /* 0x0230 */ J2DAnmTextureSRTKey* mFileSel05Btk;
    /* 0x0234 */ s32 mSelFileBtk05Frame;
    /* 0x0238 */ J2DAnmColor* mSelFileBookBpk;
    /* 0x023C */ s32 mSelFileBookBpkFrame;
    /* 0x0240 */ J2DAnmTextureSRTKey* mSelFileBookBtk;
    /* 0x0244 */ s32 mSelFileBookBtkFrame;
    /* 0x0248 */ J2DAnmTevRegKey* mSelFileBookBrk;
    /* 0x024C */ s32 mSelFileBookBrkFrame;
    /* 0x0250 */ J2DAnmTextureSRTKey* mDtEffBtk;
    /* 0x0254 */ s32 mDtEffBtkFrame;
    /* 0x0258 */ J2DAnmTextureSRTKey* mCpEffBtk;
    /* 0x025C */ s32 mCpEffBtkFrame;
    /* 0x0260 */ J2DAnmTevRegKey* mCpDtEffBrk;
    /* 0x0264 */ s32 mCpDtEffBrkFrame;
    /* 0x0268 */ u8 field_0x0208;
    /* 0x0269 */ u8 field_0x0209;
    /* 0x026A */ u8 mFadeTimer;
    /* 0x026B */ u8 field_0x020b;
    /* 0x026C */ CPaneMgrAlpha* mHeaderTxtPane[2];
    /* 0x0274 */ char* mHeaderStringPtr[2];
    /* 0x027C */ u8 mHeaderTxtDispIdx;
    /* 0x027D */ u8 field_0x021d;
    /* 0x027E */ u8 field_0x021e;
    /* 0x027F */ u8 field_0x021f;
    /* 0x0280 */ CPaneMgrAlpha* mFileInfoDatBasePane[3];
    /* 0x028C */ CPaneMgrAlpha* mFileInfoNoDatBasePane[3];
    /* 0x0298 */ CPaneMgrAlpha* mBbtnPane;
    /* 0x029C */ CPaneMgrAlpha* mAbtnPane;
    /* 0x02A0 */ CPaneMgrAlpha* mModoruTxtPane;
    /* 0x02A4 */ CPaneMgrAlpha* mKetteiTxtPane;
    /* 0x02A8 */ bool field_0x0248;
    /* 0x02A9 */ bool field_0x0249;
    /* 0x02AA */ u8 field_0x024a;
    /* 0x02AB */ u8 field_0x024b;
    /* 0x02AC */ u8 field_0x024c;
    /* 0x02AD */ u8 field_0x024d[3];
    /* 0x02B0 */ char* mModoruStringPtr;
    /* 0x02B4 */ STControl* stick;
    /* 0x02B8 */ u8 mIsDataNew[3];
    /* 0x02BB */ u8 mIsNoData[3];
    /* 0x02BE */ u8 field_0x025e[6];
    /* 0x02C4 */ u8 mPrevSelectNum;  // HD: new, the one before mLastSelectNum
    /* 0x02C5 */ u8 mLastSelectNum; // previously selected quest log
    /* 0x02C6 */ u8 mSelectNum; // currently selected quest log
    /* 0x02C7 */ u8 mPrevSelectMenuNum;  // HD: new, the one before mLastSelectMenuNum
    /* 0x02C8 */ u8 mLastSelectMenuNum; // previously select menu number (for copy / start / delete)
    /* 0x02C9 */ u8 mSelectMenuNum; // currently selected menu number  (for copy / start / delete)
    /* 0x02CA */ u8 field_0x0268;
    /* 0x02CB */ u8 field_0x0269;
    /* 0x02CC */ u8 mCpDataNum;
    /* 0x02CD */ u8 field_0x026b;
    /* 0x02CE */ u8 field_0x026c;
    /* 0x02CF */ u8 mCpDataToNum;
    /* 0x02D0 */ u8 field_hd_0x2d0;  // HD: new
    /* 0x02D1 */ u8 mCommand;
    /* 0x02D2 */ u8 mDataSelProc;
    /* 0x02D3 */ u8 mIsSelectEnd;
    /* 0x02D4 */ u8 mCardCheckProc;
    /* 0x02D5 */ u8 field_0x0272;
    /* 0x02D6 */ u8 mNextCardCheckProc;
    /* 0x02D7 */ u8 mKeyWaitCardCheckProc;
    /* 0x02D8 */ u8 field_0x0275[8];
    /* 0x02E0 */ bool field_0x0280;
    /* 0x02E1 */ bool field_0x0281;
    /* 0x02E2 */ bool field_0x0282;
    /* 0x02E3 */ bool field_0x0283;
    /* 0x02E4 */ DispFunc mWindowCloseMsgDispCb;
    /* 0x02EC */ DispFunc mKeyWaitMsgDispCb;
    /* 0x02F4 */ J2DAnmTransform* mCpSelBck;
    /* 0x02F8 */ J2DAnmTransform* mCpSelBck2;
    /* 0x02FC */ CPaneMgr* mCpSelPane[3];
    /* 0x0308 */ u8 field_0x02b0[0x2b4-0x2b0];
    /* 0x030C */ int field_0x02b4[3];
    /* 0x0318 */ CPaneMgr* mCpSelPane_moyo[2];
    /* 0x0320 */ CPaneMgr* mCpSelPane_gold[2];
    /* 0x0328 */ CPaneMgr* mCpSelPane_gold2[2];
    /* 0x0330 */ CPaneMgr* mCpSelPane_book[2];
    /* 0x0338 */ u8 field_0x02e0[2];
    /* 0x033A */ u8 field_0x02e2[2];
    /* 0x033C */ u8 field_0x02e4[2];
    /* 0x033E */ u8 field_0x02e6[0x2e8-0x2e6];
    /* 0x0340 */ J2DAnmColor* mCpSelBpk;
    /* 0x0344 */ s32 mCpSelBpkFrame;
    /* 0x0348 */ J2DAnmTextureSRTKey* mCpSel03Btk;
    /* 0x034C */ s32 mCpSel03BtkFrame;
    /* 0x0350 */ J2DAnmColor* mCpSelBookBpk;
    /* 0x0354 */ s32 mCpSelBookBpkFrame;
    /* 0x0358 */ J2DAnmTextureSRTKey* mCpSelBookBtk;
    /* 0x035C */ s32 mCpSelBookBtkFrame;
    /* 0x0360 */ J2DAnmTevRegKey* mCpSelBookBrk;
    /* 0x0364 */ s32 mCpSelBookBrkFrame;
    /* 0x0368 */ J2DAnmTransform* mYnSelBck;
    /* 0x036C */ J2DAnmTransform* mYnSelBck2;
    /* 0x0370 */ J2DAnmColor* mYnSelBpk;
    /* 0x0374 */ s32 mYnSelBpkFrame;
    /* 0x0378 */ J2DAnmTextureSRTKey* mYnSelBtk;
    /* 0x037C */ s32 mYnSelBtkFrame;
    /* 0x0380 */ J2DAnmTransform* m3mBck;
    /* 0x0384 */ J2DAnmTransform* m3mBck2;
    /* 0x0388 */ J2DAnmTransform* m3mBck3;  // HD: new
    /* 0x038C */ J2DAnmColor* m3mBpk;
    /* 0x0390 */ s32 m3mBpkFrame;
    /* 0x0394 */ J2DAnmTextureSRTKey* m3mBtk;
    /* 0x0398 */ s32 m3mBtkFrame;
    /* 0x039C */ CPaneMgr* m3mSelPane[3];
    /* 0x03A8 */ s32 field_0x034c[3];
    /* 0x03B4 */ int field_0x0358;
    /* 0x03B8 */ int field_0x035c;
    /* 0x03BC */ bool field_0x0360;
    /* 0x03BD */ u8 field_0x0361[3];
    /* 0x03C0 */ CPaneMgr* m3mSelPane_mo[3];
    /* 0x03CC */ CPaneMgr* m3mSelPane_g[3];
    /* 0x03D8 */ CPaneMgr* m3mSelPane_gr[3];
    /* 0x03E4 */ u8 field_0x0388[3];
    /* 0x03E7 */ u8 field_0x038b[3];
    /* 0x03EA */ u8 field_0x038e[3];
    /* 0x03ED */ u8 field_0x0391[3];
    /* 0x03F0 */ CPaneMgr* m3mSelTextPane[3];
    /* 0x03FC */ J2DAnmTextureSRTKey* mSelDtBtk;
    /* 0x0400 */ s32 mSelDtBtkFrame;
    /* 0x0404 */ CPaneMgr* mSelDtPane_mset;
    // HD: new, the texts and pictures of the buttons
    /* 0x0408 */ J2DTextBox* mAcceptTxt[5];
    /* 0x041C */ J2DTextBox* mBackTxt[5];
    /* 0x0430 */ J2DPane* mAcceptBtn;
    /* 0x0434 */ J2DPane* mBackBtn;
    /* 0x0438 */ CPaneMgr* mGuideAbtnPane;
    /* 0x043C */ CPaneMgr* mGuideBbtnPane;
    /* 0x0440 */ CPaneMgr* mGuideAtxtPane;
    /* 0x0444 */ CPaneMgr* mGuideBtxtPane;
    // HD: new, the message window
    /* 0x0448 */ J2DAnmTransform* mMsgBck;
    /* 0x044C */ int mMsgBckFrame;
    /* 0x0450 */ int mMsgBckFrameMax;
    /* 0x0454 */ J2DTextBox* mMsgTxt;
    // HD: new, the two buttons to touch
    /* 0x0458 */ J2DAnmTransform* mContBck;
    /* 0x045C */ int mContBckFrame;
    /* 0x0460 */ int mContBckFrameMax;
    /* 0x0464 */ J2DPane* mContPane;
    /* 0x0468 */ CPaneMgr* mContSelPane[2];
    /* 0x0470 */ CPaneMgr* mContBgPane[2];
    /* 0x0478 */ u8 mLastContNum;
    /* 0x0479 */ u8 mContNum;
    /* 0x047A */ u8 field_hd_0x47a;
    /* 0x047C */ s16 mWaitTimer;
    /* 0x047E */ u8 field_0x03AE[0x03B0 - 0x03AE];
    /* 0x0480 */ u8 mUseType;
    /* 0x0481 */ u8 field_0x03b1;
    /* 0x0482 */ u16 field_0x03b2;
    /* 0x0484 */ s32 field_0x03b4;
    /* 0x0488 */ dFile_saveData_c mSaveData;  // HD: only one, the slots are read one after the other
    /* 0x1288 */ u8 mFadeFlag;
    /* 0x1289 */ bool mHasDrawn;
    /* 0x128A */ u8 mTouchNum;  // HD: new, the entry under the touch
};

STATIC_ASSERT(sizeof(dFile_select_c) == 0x1290);

#endif /* D_FILE_D_FILE_SELECT_H */
