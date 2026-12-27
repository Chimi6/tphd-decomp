#ifndef D_MENU_D_MENU_WINDOW_H
#define D_MENU_D_MENU_WINDOW_H

#include "d/d_drawlist.h"
#include "f_op/f_op_msg.h"
#include "m_Do/m_Do_graphic.h"
#include "d/d_com_inf_game.h"
#include "JSystem/JUtility/JUTTexture.h"

struct CSTControl;
class STControl;
class dMenu_Collect_c;
class dMenu_Dmap_c;
class dMenu_Fishing_c;
class dMenu_Fmap_c;
class dMenu_Insect_c;
class dMenu_Letter_c;
class dMenu_Option_c;
class dMenu_Ring_c;
class dMenu_Skill_c;
class dMenu_Stamp_c;
class dDlst_MenuPause_c;
class dFile_select_c;
class dHdDialog_c;
class ZeldaProItems;
class dMenu_save_c;

BOOL dMw_UP_TRIGGER();
BOOL dMw_DOWN_TRIGGER();
BOOL dMw_LEFT_TRIGGER();
BOOL dMw_RIGHT_TRIGGER();
BOOL dMw_A_TRIGGER();
BOOL dMw_B_TRIGGER();
BOOL dMw_Z_TRIGGER();
BOOL dMw_START_TRIGGER();
BOOL dMw_LEFT_TRIGGER();
BOOL dMw_RIGHT_TRIGGER();
void dMw_onPauseWindow();
void dMw_offPauseWindow();
void dMw_onMenuRing();
void dMw_offMenuRing();
void dMw_openMenuUi();
void dMw_closeMenuUi();

class dDlst_MENU_CAPTURE_c;

class dMw_c : public msg_class {
public:
    enum dMw_Status {
        /* 0x00 */ NO_MENU,
        /* 0x01 */ RING_OPEN,
        /* 0x02 */ RING_MOVE,
        /* 0x03 */ RING_CLOSE,
        /* 0x04 */ COLLECT_OPEN,
        /* 0x05 */ COLLECT_MOVE,
        /* 0x06 */ COLLECT_CLOSE,
        /* 0x07 */ RING_TO_COLLECT,  // HD: new
        /* 0x08 */ COLLECT_TO_RING,  // HD: new
        /* 0x09 */ FMAP_OPEN,
        /* 0x0A */ FMAP_MOVE,
        /* 0x0B */ FMAP_CLOSE,
        /* 0x0C */ DMAP_OPEN,
        /* 0x0D */ DMAP_MOVE,
        /* 0x0E */ DMAP_CLOSE,
        /* 0x0F */ SAVE_OPEN,
        /* 0x10 */ SAVE_MOVE,
        /* 0x11 */ SAVE_CLOSE,
        /* 0x12 */ OPTIONS_OPEN,
        /* 0x13 */ OPTIONS_MOVE,
        /* 0x14 */ OPTIONS_CLOSE,
        /* 0x15 */ LETTER_OPEN,
        /* 0x16 */ LETTER_MOVE,
        /* 0x17 */ LETTER_CLOSE,
        /* 0x18 */ FISHING_OPEN,
        /* 0x19 */ FISHING_MOVE,
        /* 0x1A */ FISHING_CLOSE,
        /* 0x1B */ SKILL_OPEN,
        /* 0x1C */ SKILL_MOVE,
        /* 0x1D */ SKILL_CLOSE,
        /* 0x1E */ INSECT_OPEN,
        /* 0x1F */ INSECT_MOVE,
        /* 0x20 */ INSECT_CLOSE,
        /* 0x21 */ STAMP_OPEN,  // HD: new, the stamp book
        /* 0x22 */ STAMP_MOVE,
        /* 0x23 */ STAMP_CLOSE,
        /* 0x24 */ INSECT_AGITHA_OPEN1,
        /* 0x25 */ INSECT_AGITHA_OPEN2,
        /* 0x26 */ INSECT_AGITHA_MOVE,
        /* 0x27 */ INSECT_AGITHA_CLOSE,
        /* 0x28 */ FILE_SELECT_OPEN,  // HD: new, load a game from the pause menu
        /* 0x29 */ FILE_SELECT_MOVE,
        /* 0x2A */ FILE_SELECT_CLOSE,
        /* 0x2B */ FILE_SELECT_LOAD,
        /* 0x2C */ SAVE6_OPEN,  // HD: new, the save screen of type 6 (with its own music)
        /* 0x2D */ SAVE6_MOVE,
        /* 0x2E */ SAVE6_CLOSE,
        /* 0x2F */ SAVE7_OPEN,  // HD: new, the save screen of type 7
        /* 0x30 */ SAVE7_MOVE,
        /* 0x31 */ SAVE7_CLOSE,
    };

    void key_wait_init(u8);
    void ring_open_init(u8);
    void ring_move_init(u8);
    void ring_close_init(u8);
    void collect_open_init(u8);
    void collect_move_init(u8);
    void collect_close_init(u8);
    void fmap_open_init(u8);
    void fmap_move_init(u8);
    void fmap_close_init(u8);
    void dmap_open_init(u8);
    void dmap_move_init(u8);
    void dmap_close_init(u8);
    void collect_save_open_init(u8);
    void collect_save_move_init(u8);
    void collect_save_close_init(u8);
    void collect_option_open_init(u8);
    void collect_option_move_init(u8);
    void collect_option_close_init(u8);
    void collect_letter_open_init(u8);
    void collect_letter_move_init(u8);
    void collect_letter_close_init(u8);
    void collect_fishing_open_init(u8);
    void collect_fishing_move_init(u8);
    void collect_fishing_close_init(u8);
    void collect_skill_open_init(u8);
    void collect_skill_move_init(u8);
    void collect_skill_close_init(u8);
    void collect_insect_open_init(u8);
    void collect_insect_move_init(u8);
    void collect_insect_close_init(u8);
    void insect_open_init(u8);
    void insect_open2_init(u8);
    void insect_move_init(u8);
    void insect_close_init(u8);
    // HD: new
    void ring_to_collect_init(u8);
    void collect_to_ring_init(u8);
    void collect_stamp_open_init(u8);
    void collect_stamp_move_init(u8);
    void collect_stamp_close_init(u8);
    void file_select_open_init(u8);
    void file_select_move_init(u8);
    void file_select_close_init(u8);
    void file_select_load_init(u8);
    void save6_open_init(u8);
    void save6_move_init(u8);
    void save6_close_init(u8);
    void save7_open_init(u8);
    void save7_move_init(u8);
    void save7_close_init(u8);
    void key_wait_proc();
    void ring_open_proc();
    void ring_move_proc();
    void ring_close_proc();
    void collect_open_proc();
    void collect_move_proc();
    void collect_close_proc();
    void fmap_open_proc();
    void fmap_move_proc();
    void fmap_close_proc();
    void dmap_open_proc();
    void dmap_move_proc();
    void dmap_close_proc();
    void collect_save_open_proc();
    void collect_save_move_proc();
    void collect_save_close_proc();
    void collect_option_open_proc();
    void collect_option_move_proc();
    void collect_option_close_proc();
    void collect_letter_open_proc();
    void collect_letter_move_proc();
    void collect_letter_close_proc();
    void collect_fishing_open_proc();
    void collect_fishing_move_proc();
    void collect_fishing_close_proc();
    void collect_skill_open_proc();
    void collect_skill_move_proc();
    void collect_skill_close_proc();
    void collect_insect_open_proc();
    void collect_insect_move_proc();
    void collect_insect_close_proc();
    void insect_open_proc();
    void insect_open2_proc();
    void insect_move_proc();
    void insect_close_proc();
    // HD: new
    void ring_to_collect_proc();
    void collect_to_ring_proc();
    void collect_stamp_open_proc();
    void collect_stamp_move_proc();
    void collect_stamp_close_proc();
    void file_select_open_proc();
    void file_select_move_proc();
    void file_select_close_proc();
    void file_select_load_proc();
    void save6_open_proc();
    void save6_move_proc();
    void save6_close_proc();
    void save7_open_proc();
    void save7_move_proc();
    void save7_close_proc();
    void dMw_capture_create();
    void dMw_capture_delete();
    void dMw_ring_create(u8);
    bool dMw_ring_delete();
    void dMw_collect_create();
    bool dMw_collect_delete(bool);
    void dMw_fmap_create();
    bool dMw_fmap_delete(bool);
    void dMw_dmap_create();
    bool dMw_dmap_delete(bool);
    void dMw_save_create(u8);
    bool dMw_save_delete();
    void dMw_option_create();
    bool dMw_option_delete();
    void dMw_letter_create();
    bool dMw_letter_delete();
    void dMw_fishing_create();
    bool dMw_fishing_delete();
    void dMw_skill_create();
    bool dMw_skill_delete();
    void dMw_insect_create(u8);
    bool dMw_insect_delete();
    void dMw_stamp_create();  // HD: new
    bool dMw_stamp_delete();
    void dMw_file_select_create();
    bool dMw_file_select_delete();
    void dMw_onButtonBit(u8);
    void dMw_offButtonBit(u8);
    BOOL dMw_isButtonBit(u8);
    BOOL dMw_isPush_S_Button();
    bool isPauseReady();
    static void dMw_fade_out();
    static void dMw_fade_in();
    int checkCStickTrigger();
    bool isEventCheck();
    void markMemSize();
    void checkMemSize();
    int _create();
    int _execute();
    int _draw();
    int _delete();

    void onPauseWindow() { mPauseWindow = true; }
    bool isStampNotice() { return mStampNotice; }
    u8 isSaveRequest() { return field_hd_0x166; }
    void onSaveRequest() { field_hd_0x166 = 1; }  // HD: new
    void onStampNotice() { mStampNotice = true; }  // HD: new
    void offPauseWindow() { mPauseWindow = false; }
    bool isPauseWindow() { return mPauseWindow != false; }
    void onShowFlag() { mShowFlag |= 1; }
    void offShowFlag() { mShowFlag &= ~1; }
    bool isShowFlag() { return (mShowFlag & 1) != 0; }
    bool isFadeNowCheck() { return mDoGph_gInf_c::getFader()->getStatus() == 1; }

private:
    /* 0x0FC */ JKRExpHeap* mpHeap;
    /* 0x100 */ STControl* mpStick;
    /* 0x104 */ CSTControl* mpCStick;
    /* 0x108 */ dDlst_MENU_CAPTURE_c* mpCapture;
    /* 0x10C */ dMenu_Ring_c* mpMenuRing;
    /* 0x110 */ dMenu_Collect_c* mpMenuCollect;
    /* 0x114 */ dMenu_Dmap_c* mpMenuDmap;
    /* 0x118 */ dMenu_Fmap_c* mpMenuFmap;
    /* 0x11C */ dMenu_save_c* mpMenuSave;
    /* 0x120 */ dFile_select_c* mpFileSelect;  // HD: new
    /* 0x124 */ dMenu_Option_c* mpMenuOption;
    /* 0x128 */ dMenu_Letter_c* mpMenuLetter;
    /* 0x12C */ dMenu_Stamp_c* mpMenuStamp;  // HD: new
    /* 0x130 */ dMenu_Fishing_c* mpMenuFishing;
    /* 0x134 */ dMenu_Skill_c* mpMenuSkill;
    /* 0x138 */ dMenu_Insect_c* mpMenuInsect;
    /* 0x13C */ ZeldaProItems* mpPadRing;  // HD: new, the ring's items on the GamePad
    /* 0x140 */ dDlst_MenuPause_c* mpPause;  // HD: new, "look at the GamePad"
    /* 0x144 */ dHdDialog_c* mpDialog;  // HD: new
    /* 0x148 */ int mMemSize;
    /* 0x14C */ f32 mFmapStageTransX;
    /* 0x150 */ f32 mFmapStageTransZ;
    /* 0x154 */ u8 field_0x144;
    /* 0x155 */ u8 mButtonBits;
    /* 0x156 */ u8 mMenuProc;
    /* 0x157 */ u8 mShowFlag;
    /* 0x158 */ s8 field_0x148;
    /* 0x159 */ u8 field_0x149;
    /* 0x15A */ u8 field_0x14A;
    /* 0x15B */ u8 field_0x14B;
    /* 0x15C */ u8 field_0x14C;
    /* 0x15D */ u8 field_0x14D;
    /* 0x15E */ u8 mFmapProcess;
    /* 0x15F */ u8 mFmapRegionCursor;
    /* 0x160 */ u8 mFmapStageCursor;
    /* 0x161 */ u8 field_0x151;
    /* 0x162 */ u8 field_0x152;
    /* 0x163 */ u8 field_0x153;
    /* 0x164 */ bool mPauseWindow;
    /* 0x165 */ bool mStampNotice;  // HD: new
    /* 0x166 */ u8 field_hd_0x166;  // HD: new, asks for the save screen of type 7
};

#endif /* D_MENU_D_MENU_WINDOW_H */
