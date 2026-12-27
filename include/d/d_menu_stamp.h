#ifndef D_MENU_D_MENU_STAMP_H
#define D_MENU_D_MENU_STAMP_H

#include "d/d_cursor_mng.h"
#include "d/d_drawlist.h"
#include "d/d_save.h"

class CPaneMgr;
class J2DPane;
class J2DPicture;
class J2DScreen;
class J2DTextBox;
class JKRArchive;
class JUTFont;
class dMsgString_c;
class dSelect_cursor_c;
class mDoDvdThd_mountArchive_c;

// HD: the stamp book. The names are ours.
class dMenu_Stamp_c : public dDlst_base_c {
public:
    enum {
        STATUS_OPEN_e,
        STATUS_MOVE_e,
        STATUS_CLOSE_e,
    };

    enum {
        MODE_COLLECT_e,      // from the pause menu, with the button for posts
        MODE_FILE_SELECT_e,  // the stamps of another file
        MODE_NOTICE_e,       // after the first stamp: any button leaves
        MODE_COMPLETE_e,     // after the last but one: the last stamp appears
    };

    enum {
        PROC_SELECT_e,
        PROC_LAST_STAMP_e,
        PROC_MESSAGE_e,
        PROC_POST_e,
    };

    enum {
        ROW_NUM = 3,
        COLUMN_NUM = 5,
        SLOT_NUM = ROW_NUM * COLUMN_NUM,
        PAGE_STAMP_NUM = 10,
        STAMP_NUM = 50,
    };

    dMenu_Stamp_c(int i_mode, int i_isMount);
    virtual void draw();
    virtual ~dMenu_Stamp_c();

    int _open();
    int _close();
    void _move();
    bool isSync();
    u32 getStatus() { return mStatus; }
    // the stamps of a file; without any the ones of the running game are shown
    void setStampFlags(u64 i_flags) { mStamp.mFlags = i_flags; }

    void _create();
    void screenSetBack();
    void screenSetMenu();
    void screenSetButton();
    void screenSetMessage();

    void initProcess();
    void select_init();
    void lastStamp_init();
    void message_init();
    void select_move();
    void post_move();
    void lastStamp_move();
    void message_move();
    bool touchMove();

    bool isStamp(int i_no);
    int getStampNo(int i_row, int i_column);
    void selectFirstStamp();
    void updateScreen();
    void setInfoText();
    void setPageText();
    void hideSlotText();
    void setCursorPos();
    void updateStampPane();
    void updateButton();
    void setAButtonString(u16 i_stringID);
    void setBButtonString(u16 i_stringID);

    /* 0x004 */ JKRArchive* mpArchive;
    /* 0x008 */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x00C */ J2DScreen* mpBackScreen;
    /* 0x010 */ CPaneMgr* mpBackParent;
    /* 0x014 */ J2DPicture* mpBlackTex;
    /* 0x018 */ J2DScreen* mpScreen;
    /* 0x01C */ CPaneMgr* mpParent;
    /* 0x020 */ J2DTextBox* mpInfoText;
    /* 0x024 */ J2DTextBox* mpPageText;
    /* 0x028 */ J2DTextBox* mpPostText;
    /* 0x02C */ J2DPane* mpPostPane;
    /* 0x030 */ CPaneMgr* mpItemParent;
    /* 0x034 */ dSelect_cursor_c* mpDrawCursor;
    /* 0x038 */ dCsr_mng_c::bloObj_c* mpBloObj;
    /* 0x03C */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x040 */ dComIfG_inf_c::baseCsr_c* mpAnmCsr;
    /* 0x044 */ CPaneMgr* mpSlotPane[SLOT_NUM];
    /* 0x080 */ CPaneMgr* mpSlotCursorPane[SLOT_NUM];
    /* 0x0BC */ J2DTextBox* mpSlotText[SLOT_NUM];
    /* 0x0F8 */ J2DPicture* mpStampPane[STAMP_NUM];
    /* 0x1C0 */ J2DPane* mpEmptyPane[PAGE_STAMP_NUM];
    /* 0x1E8 */ J2DPane* mpSelectFrame[PAGE_STAMP_NUM];
    /* 0x210 */ J2DPane* mpFrame[PAGE_STAMP_NUM];
    /* 0x238 */ J2DPane* mpPostSelectFrame;
    /* 0x23C */ J2DPane* mpPostFrame;
    /* 0x240 */ void* mpStampData[STAMP_NUM];
    /* 0x308 */ u32 mStampDataSize[STAMP_NUM];
    /* 0x3D0 */ u32 mRow;
    /* 0x3D4 */ u32 mColumn;
    /* 0x3D8 */ int mPage;
    /* 0x3DC */ int mPageNum;
    /* 0x3E0 */ dSv_stamp_c mStamp;
    /* 0x3E8 */ int mTimer;
    /* 0x3EC */ J2DScreen* mpButtonScreen;
    /* 0x3F0 */ CPaneMgr* mpButtonParent;
    /* 0x3F4 */ J2DTextBox* mpAButtonString[5];
    /* 0x408 */ J2DTextBox* mpBButtonString[5];
    /* 0x41C */ J2DPicture* mpAButtonPicture;
    /* 0x420 */ J2DPicture* mpBButtonPicture;
    /* 0x424 */ CPaneMgr* mpButtonAB[2];
    /* 0x42C */ CPaneMgr* mpButtonText[2];
    /* 0x434 */ J2DScreen* mpMessageScreen;
    /* 0x438 */ CPaneMgr* mpMessageParent;
    /* 0x43C */ dMsgString_c* mpString;
    /* 0x440 */ JUTFont* mpFont;
    /* 0x444 */ u32 mStatus;
    /* 0x448 */ int mProcess;
    /* 0x44C */ u32 mMode;
};  // Size: 0x450

// the archive of the stamps, when the notice about a stamp has already asked for it
extern mDoDvdThd_mountArchive_c* g_stampArc;

// sends the pictures of the collected stamps to Miiverse
class mDoHdMiiverse_c;
bool mDoHdMiiverse_postStamps(mDoHdMiiverse_c* i_miiverse, int i_num, void** i_data, u32* i_sizes);

#endif /* D_MENU_D_MENU_STAMP_H */
