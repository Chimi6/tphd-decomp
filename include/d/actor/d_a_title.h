#ifndef D_A_TITLE_H
#define D_A_TITLE_H

#include "f_op/f_op_actor_mng.h"
#include "d/d_drawlist.h"

class dDlst_daTitle_c : public dDlst_base_c {
public:
    virtual void draw();
    virtual ~dDlst_daTitle_c() {}

    /* 0x4 */ J2DScreen* Scr;
};

class mDoDvdThd_mountArchive_c;
class CPaneMgrAlpha;
class dHdDialog_c;

/**
 * @ingroup actors-unsorted
 * @class daTitle_c
 * @brief Title Logo
 *
 * @details
 *
 */
class daTitle_c : public fopAc_ac_c {
public:
    int CreateHeap();
    int create();
    static int createHeapCallBack(fopAc_ac_c*);
    int Execute();
    void KeyWaitAnm();
    void loadWait_init();
    void loadWait_proc();
    void logoDispWaitInit();
    void logoDispWait();
    void logoDispAnmInit();
    void logoDispAnm();
    void keyWaitInit();
    void keyWait();
    void nextScene_init();
    void nextScene_proc();
    void fastLogoDispInit();
    void fastLogoDisp();
    int getDemoPrm();
    int Draw();
    int Delete();

    // HD: the start with a figure (amiibo)
    enum QuickStart_e {
        QUICK_START_NONE_e,
        QUICK_START_LOAD_e,
        QUICK_START_OPEN_e,
        QUICK_START_NO_FILE_e,
        QUICK_START_OTHER_USER_e = 5,
        QUICK_START_CONTROLLER_e,
    };

    void quickStartInit();
    void quickStart();
    void quickStartEnd();
    static int dialogCallback(dHdDialog_c*, void*);
    void setQuickStartProc() {
        mQuickStartProc = mProcID;
        mProcID = 6;
    }

private:
    /* 0x056C */ request_of_phase_process_class mPhaseReq;
    /* 0x0574 */ JKRHeap* mpHeap;
    /* 0x0578 */ J3DModel* mpModel;
    /* 0x057C */ mDoExt_bckAnm mBck;
    /* 0x0598 */ mDoExt_bpkAnm mBpk;
    /* 0x05B0 */ mDoExt_brkAnm mBrk;
    /* 0x05C8 */ mDoExt_btkAnm mBtk;
    /* 0x05E0 */ JKRExpHeap* m2DHeap;
    /* 0x05E4 */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x05E8 */ dDlst_daTitle_c mTitle;
    /* 0x05F0 */ JUTFont* mpFont;
    /* 0x05F4 */ u8 field_0x5f4[8];
    /* 0x05FC */ u8 mIsDispLogo;
    /* 0x05FD */ u8 field_0x5f9;
    /* 0x05FE */ u8 field_0x5fa;
    /* 0x05FF */ u8 mProcID;
    /* 0x0600 */ u8 mWaitTimer;
    /* 0x0601 */ u8 field_0x601;
    /* 0x0602 */ u8 mQuickStartState;       // HD: the start with an amiibo
    /* 0x0603 */ u8 mQuickStartProc;        // HD
    /* 0x0604 */ u8 mQuickStartController;  // HD
    /* 0x0605 */ u8 mQuickStartSave[0xE00]; // HD
    /* 0x1408 */ CPaneMgrAlpha* field_0x600;
    /* 0x140C */ u8 field_0x604;
    /* 0x1410 */ dHdDialog_c* mpDialog;     // HD
};  // Size: 0x1414

typedef void (daTitle_c::*procFunc)();

STATIC_ASSERT(sizeof(daTitle_c) == 0x1414);

#endif /* D_A_TITLE_H */
