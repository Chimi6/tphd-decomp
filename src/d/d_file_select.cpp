/**
 * d_file_select.cpp
 * dolzel2 - Quest Log Management (File Select Menu)
 */

#include "d/dolzel.h"  // IWYU pragma: keep

#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/J3DGraphAnimator/J3DMaterialAnm.h"
#include "JSystem/J3DGraphBase/J3DMaterial.h"
#include "JSystem/JKernel/JKRSolidHeap.h"
#include "d/d_cursor_mng.h"
#include "d/d_file_sel_info.h"
#include "d/d_file_select.h"
#include "d/d_hd_pad.h"
#include "d/d_lib.h"
#include "d/d_map_gx.h"
#include "d/d_menu_collect.h"
#include "d/d_menu_save.h"
#include "d/d_menu_window.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "d/d_s_play.h"
#include "f_op/f_op_msg_mng.h"
#include "m_Do/m_Do_MemCardRWmng.h"
#include "m_Do/m_Do_Reset.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include <cstdio>
#include <cstring>

extern "C" int SYSSwitchToEManual();  // HD: the electronic manual of the console

static s32 SelStartFrameTbl[4] = {
    59,
    99,
    139,
    179,
};

static s32 SelEndFrameTbl[4] = {
    69,
    109,
    149,
    189,
};

static s32 SelOpenStartFrameTbl[3] = {
    248,
    448,
    648,
};

static s32 SelOpenEndFrameTbl[3] = {
    259,
    460,
    659,
};

// HD: new, the slot moves aside for the copy
static s32 SelCopyStartFrameTbl[3] = {
    260,
    460,
    660,
};

static s32 SelCopyEndFrameTbl[3] = {
    271,
    471,
    671,
};

// HD: new, and back when the copy starts
static s32 SelCopyBackStartFrameTbl[3] = {
    272,
    472,
    672,
};

static s32 SelCopyBackEndFrameTbl[3] = {
    284,
    484,
    684,
};

static s32 MenuSelStartFrameTbl[3] = {
    1997,
    898,
    912,
};

static s32 MenuSelEndFrameTbl[3] = {
    2011,
    910,
    898,
};

static u64 l_tagName13[3] = {MULTI_CHAR('w_dat_i0'), MULTI_CHAR('w_dat_i1'), MULTI_CHAR('w_dat_i2')};

dFs_HIO_c::dFs_HIO_c() {
    base_effect_appear_frames = 5;
    char_switch_frames = 5;
    field_0x000a = 60;
    select_box_appear_frames = 5;
    copy_erase_frames = 15;
    select_icon_appear_frames = 5;
    appear_display_wait_frames = 15;
    field_0x000d = 15;
    card_wait_frames = 90;
    test_frame_counts[0] = 1.11f;
    test_frame_counts[1] = 1.11f;
    test_frame_counts[2] = 1.11f;
    title_mesg_check = FALSE;
    title_msg_check_sel = 0;
    error_mesg_check = FALSE;
    error_msg_check_sel = 0;
    mask_mirror_test_display = FALSE;
    test_mask_display = 0;
    test_mirror_display = 0;
}


static dFs_HIO_c g_fsHIO;

// HD: new, the cursor of the menu and the screens it can touch
static dComIfG_inf_c::baseCsr_c* l_baseCsr;

static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_selObj;
static dCsr_mng_c::bloObj_c* l_ynObj;
static dCsr_mng_c::bloObj_c* l_3mObj;
static dCsr_mng_c::bloObj_c* l_cpObj;
static dCsr_mng_c::bloObj_c* l_contObj;

dDlst_FileSel_c::dDlst_FileSel_c() {
    font[0] = mDoExt_getMesgFont();
    JUT_ASSERT(104, font[0] != NULL);

    font[1] = mDoExt_getSubFont();
    JUT_ASSERT(107, font[1] != NULL);

    mMessageString = new dMsgString_c();
    JUT_ASSERT(110, mMessageString != NULL);

    mpDialog = new dHdDialog_c(2, 2, -77.5f, 441.0f);
}

// HD: the panes have moved, find their places on the screen again
extern u8 l_fileSelFlag_10163794;
extern u8 l_fileSelFlag_10163795;  // a figure was written: the title may start with it
static bool l_isCommonSave;   // the two are on their way to the storage
static void recalcTouch(dCsr_mng_c::bloObj_c* i_obj) {
    i_obj->m_is_calc = FALSE;
    i_obj->calc();
}

dFile_select_c::dFile_select_c(JKRArchive* i_archiveP) {
    mpArchive = i_archiveP;
    field_0x0134 = 0;
    field_0x0130 = 0;
    mpMount = NULL;
    dMw_openMenuUi();
    mpFileSelect3d = new dFile_select3D_c();
}

dFile_select_c::dFile_select_c() {
    // HD: the archive is loaded here, screenSet waits for it
    mpArchive = NULL;
    mpMount = mDoDvdThd_mountArchive_c::create("/res/Object/fileSel.arc", 0, NULL);
    dMw_openMenuUi();
    mpFileSelect3d = new dFile_select3D_c();
}

// HD: takes the archive over when it is loaded
bool dFile_select_c::loadArchive() {
    if (!mpMount->sync()) {
        return false;
    }

    mpArchive = (JKRArchive*)mpMount->getArchive();
    mpMount->destroy();
    mpMount = NULL;
    return true;
}

dFile_select_c::~dFile_select_c() {
    int i;

    dMw_closeMenuUi();

    for (i = 0; i < 4; i++) {
        delete mSelFileMoyoPane[i];
        delete mSelFileGoldPane[i];
        delete mSelFileGold2Pane[i];
        delete mSelFilePane_Book_l[i];
        delete mSelFilePanes[i];
    }

    for (i = 0; i < 3; i++) {
        delete m3mSelPane_mo[i];
        delete m3mSelPane_g[i];
        delete m3mSelPane_gr[i];
        delete m3mSelTextPane[i];
        delete mDeleteEfPane[i];
        delete mCopyEfPane[i];
        delete m3mSelPane[i];
        delete mFileInfo[i];
    }

    delete mBaseMovePane;

    for (i = 0; i < 2; i++) {
        delete mYnSelPane[i];
        delete mYnSelPane_m[i];
        delete mYnSelPane_g[i];
        delete mYnSelPane_gr[i];
        delete mHeaderTxtPane[i];
        delete mErrorMsgTxtPane[i];
        delete mYnSelTxtPane[i];
        delete mCpFileInfo[i];
        delete mCpSelPane[i];
        delete mCpSelPane_moyo[i];
        delete mCpSelPane_gold[i];
        delete mCpSelPane_gold2[i];
        delete mCpSelPane_book[i];
        delete mContSelPane[i];
        delete mContBgPane[i];
    }

    delete mGuideTxtPane;
    delete mBbtnPane;
    delete mModoruTxtPane;
    delete mAbtnPane;
    delete mKetteiTxtPane;
    delete mBaseMoveAnm;
    delete field_0x0088;
    delete mBaseMoveAnm3;
    delete mYnSelBck3;
    delete mFileSelBpk;
    delete mFileSel05Btk;
    delete mSelFileBookBpk;
    delete mSelFileBookBtk;
    delete mSelFileBookBrk;
    delete mDtEffBtk;
    delete mCpEffBtk;
    delete mCpDtEffBrk;
    delete field_0x0090;
    delete field_0x0094;
    delete field_0x0098;
    delete field_0x009c;

    mDoExt_removeMesgFont();
    mDoExt_removeSubFont();

    delete stick;
    delete mSelIcon;
    delete mSelIcon2;
    delete mpName;
    delete mpFileWarning;
    delete mCpSelBck;
    delete mCpSelBck2;
    delete mCpSelBpk;
    delete mCpSel03Btk;
    delete mCpSelBookBpk;
    delete mCpSelBookBtk;
    delete mCpSelBookBrk;
    delete mYnSelBck;
    delete mYnSelBck2;
    delete mYnSelBpk;
    delete mYnSelBtk;
    delete m3mBck;
    delete m3mBck2;
    delete m3mBck3;
    delete m3mBpk;
    delete m3mBtk;
    delete mSelDtBtk;
    delete mSelDtPane_mset;
    delete mGuideAbtnPane;
    delete mGuideAtxtPane;
    delete mGuideBbtnPane;
    delete mGuideBtxtPane;
    delete mMsgBck;
    delete mMsgBasePane;
    delete mpFileSelect3d;
    delete mpStamp;

    // HD: the cursor
    dCsr_mng_c::releaseObj(l_selObj);
    delete l_selObj;
    l_selObj = NULL;
    dCsr_mng_c::releaseObj(l_ynObj);
    delete l_ynObj;
    l_ynObj = NULL;
    dCsr_mng_c::releaseObj(l_3mObj);
    delete l_3mObj;
    l_3mObj = NULL;
    dCsr_mng_c::releaseObj(l_cpObj);
    delete l_cpObj;
    l_cpObj = NULL;
    dCsr_mng_c::releaseObj(l_contObj);
    delete l_contObj;
    l_contObj = NULL;
    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;
    delete l_baseCsr;
    l_baseCsr = NULL;

    dComIfGp_getCollectResArchive()->removeResourceAll();

    mDoHIO_DELETE_CHILD(g_fsHIO.no);
}

void dFile_select_c::_create() {
    int i;

    mDoGph_gInf_c::setFadeColor(static_cast<JUtility::TColor&>(g_blackColor));
    
    stick = new STControl(2, 2, 1, 1, 0.9f, 0.5f, 0, 0x2000);
    JUT_ASSERT(355, stick != NULL);

    g_fsHIO.no = mDoHIO_CREATE_CHILD("ファイルセレクト画面", &g_fsHIO);

    for (i = 0; i < 3; i++) {
        mIsDataNew[i] = false;
        mIsNoData[i] = false;
    }

    mSelectNum = 0;

    // HD: the save data is cleared by the name scene, not here (the menu window opens this screen in the game)
    mHasDrawn = false;

    screenSet();
    screenSetCopySel();
    screenSet3Menu();
    screenSetYesNo();
    screenSetDetail();
    screenSetStamp();
    screenSetGuide();
    screenSetMsg();
    screenSetCont();
    displayInit();
}

typedef void (dFile_select_c::*DataSelProcFunc)(void);
static DataSelProcFunc DataSelProc[] = {
    &dFile_select_c::MemCardCheckMain,
    &dFile_select_c::dataSelectIn,
    &dFile_select_c::dataSelectInit,
    &dFile_select_c::dataSelect,
    &dFile_select_c::dataSelectMoveAnime,
    &dFile_select_c::selectDataOpenMove,
    &dFile_select_c::selectDataNameMove,
    &dFile_select_c::selectDataOpenEraseMove,
    &dFile_select_c::contSelectInit,
    &dFile_select_c::contSelect,
    &dFile_select_c::contSelectMoveAnm,
    &dFile_select_c::contToDataSelect,
    &dFile_select_c::contToManual,
    &dFile_select_c::contDataMove,
    &dFile_select_c::contDataMoveWait,
    &dFile_select_c::menuSelect,
    &dFile_select_c::menuSelectMoveAnm,
    &dFile_select_c::ToNameMove,
    &dFile_select_c::ToCopyPaneMove,
    &dFile_select_c::ToErasePaneMove,
    &dFile_select_c::backSelectMove,
    &dFile_select_c::menuToContMove,
    &dFile_select_c::nameToDataSelectMove,
    &dFile_select_c::nameInputWait,
    &dFile_select_c::nameInput,
    &dFile_select_c::nameInputFade,
    &dFile_select_c::nameInput2Move,
    &dFile_select_c::nameInput2,
    &dFile_select_c::nameInputCancelMove,
    &dFile_select_c::backNameInputMove0,
    &dFile_select_c::backNameInputMove,
    &dFile_select_c::copyDataToSelect,
    &dFile_select_c::copyDataToSelectMoveAnm,
    &dFile_select_c::copyToSelBack,
    &dFile_select_c::copyToSelPaneMove,
    &dFile_select_c::YesNoSelect,
    &dFile_select_c::YesNoCancelMove,
    &dFile_select_c::yesNoCursorMoveAnm,
    &dFile_select_c::CmdExecPaneMove0,
    &dFile_select_c::CommandExec,
    &dFile_select_c::DataEraseWait,
    &dFile_select_c::DataEraseWait2,
    &dFile_select_c::DataCopyWait,
    &dFile_select_c::DataCopyWait2,
    &dFile_select_c::copyPaneMoveOk,
    &dFile_select_c::copyPaneMoveOk2,
    &dFile_select_c::ErasePaneMoveOk,
    &dFile_select_c::ErasePaneMoveOk2,
    &dFile_select_c::ErrorMsgPaneMove,
    &dFile_select_c::eraseEndBackSelectWait,
    &dFile_select_c::eraseEndBackSelect,
    &dFile_select_c::backDatSelWait,
    &dFile_select_c::backDatSelWait2,
    &dFile_select_c::backDatSelPaneMove,
    &dFile_select_c::ToNameMove2,
    &dFile_select_c::stampMove,
    &dFile_select_c::reloadWait,
    &dFile_select_c::nextModeWait,
    &dFile_select_c::manualOpen,
};

void dFile_select_c::_move() {

    dMeter2Info_decMsgKeyWaitTimer();



    // HD: the hint of the dialog only shows over the menu of a slot
    bool isMenu = false;
    if (l_fileSelFlag_10163794 && (mDataSelProc == DATASELPROC_MENU_SELECT || mDataSelProc == DATASELPROC_MENU_SELECT_MOVE_ANM)) {
        isMenu = true;
    }
    if (fileSel.mpDialog != NULL) {
        fileSel.mpDialog->move(isMenu);
    }

    (this->*DataSelProc[mDataSelProc])();

    selFileWakuAnm();
    bookIconAnm();
    dataDelEffAnm();
    dataCopyEffAnm();

    fileSel.Scr->animation();
    mYnSel.ScrYn->animation();
    m3mSel.Scr3m->animation();
    mGuideSel.ScrGuide->animation();
    mMsgSel.ScrMsg->animation();
    mContSel.ScrCont->animation();
    mSelDt.ScrDt->animation();

    if (mCpSel.isShow) {
        selCopyFileWakuAnm();
        copyBookIconAnm();
        mCpSel.Scr->animation();
        recalcTouch(l_cpObj);
    }

    recalcTouch(l_contObj);
    recalcTouch(l_selObj);
    recalcTouch(l_ynObj);
    recalcTouch(l_3mObj);

    mpFileWarning->_move();
    mpFileSelect3d->_move();

    mDoMemCd_clearProbeStat();
}


void dFile_select_c::selFileWakuAnm() {
    mSelFileBpkFrame += 2;
    if (mSelFileBpkFrame >= mFileSelBpk->getFrameMax())
        mSelFileBpkFrame -= mFileSelBpk->getFrameMax();
    mFileSelBpk->setFrame(mSelFileBpkFrame);

    mSelFileBtk05Frame += 2;
    if (mSelFileBtk05Frame >= mFileSel05Btk->getFrameMax())
        mSelFileBtk05Frame -= mFileSel05Btk->getFrameMax();
    mFileSel05Btk->setFrame(mSelFileBtk05Frame);

    mYnSelBpkFrame += 2;
    if (mYnSelBpkFrame >= mYnSelBpk->getFrameMax())
        mYnSelBpkFrame -= mYnSelBpk->getFrameMax();
    mYnSelBpk->setFrame(mYnSelBpkFrame);

    mYnSelBtkFrame += 2;
    if (mYnSelBtkFrame >= mYnSelBtk->getFrameMax())
        mYnSelBtkFrame -= mYnSelBtk->getFrameMax();
    mYnSelBtk->setFrame(mYnSelBtkFrame);

    m3mBpkFrame += 2;
    if (m3mBpkFrame >= m3mBpk->getFrameMax())
        m3mBpkFrame -= m3mBpk->getFrameMax();
    m3mBpk->setFrame(m3mBpkFrame);

    m3mBtkFrame += 2;
    if (m3mBtkFrame >= m3mBtk->getFrameMax())
        m3mBtkFrame -= m3mBtk->getFrameMax();
    m3mBtk->setFrame(m3mBtkFrame);

    mSelDtBtkFrame += 2;
    if (mSelDtBtkFrame >= mSelDtBtk->getFrameMax())
        mSelDtBtkFrame -= mSelDtBtk->getFrameMax();
    mSelDtBtk->setFrame(mSelDtBtkFrame);
}

void dFile_select_c::bookIconAnm() {
    mSelFileBookBpkFrame += 2;
    if (mSelFileBookBpkFrame >= mSelFileBookBpk->getFrameMax())
        mSelFileBookBpkFrame -= mSelFileBookBpk->getFrameMax();
    mSelFileBookBpk->setFrame(mSelFileBookBpkFrame);

    mSelFileBookBtkFrame += 2;
    if (mSelFileBookBtkFrame >= mSelFileBookBtk->getFrameMax())
        mSelFileBookBtkFrame -= mSelFileBookBtk->getFrameMax();
    mSelFileBookBtk->setFrame(mSelFileBookBtkFrame);

    mSelFileBookBrkFrame += 2;
    if (mSelFileBookBrkFrame >= mSelFileBookBrk->getFrameMax())
        mSelFileBookBrkFrame -= mSelFileBookBrk->getFrameMax();
    mSelFileBookBrk->setFrame(mSelFileBookBrkFrame);
}

void dFile_select_c::selCopyFileWakuAnm() {
    mCpSelBpkFrame += 2;
    if (mCpSelBpkFrame >= mCpSelBpk->getFrameMax())
        mCpSelBpkFrame -= mCpSelBpk->getFrameMax();
    mCpSelBpk->setFrame(mCpSelBpkFrame);

    mCpSel03BtkFrame += 2;
    if (mCpSel03BtkFrame >= mCpSel03Btk->getFrameMax())
        mCpSel03BtkFrame -= mCpSel03Btk->getFrameMax();
    mCpSel03Btk->setFrame(mCpSel03BtkFrame);
}

void dFile_select_c::copyBookIconAnm() {
    mCpSelBookBpkFrame += 2;
    if (mCpSelBookBpkFrame >= mCpSelBookBpk->getFrameMax())
        mCpSelBookBpkFrame -= mCpSelBookBpk->getFrameMax();
    mCpSelBookBpk->setFrame(mCpSelBookBpkFrame);

    mCpSelBookBtkFrame += 2;
    if (mCpSelBookBtkFrame >= mCpSelBookBtk->getFrameMax())
        mCpSelBookBtkFrame -= mCpSelBookBtk->getFrameMax();
    mCpSelBookBtk->setFrame(mCpSelBookBtkFrame);

    mCpSelBookBrkFrame += 2;
    if (mCpSelBookBrkFrame >= mCpSelBookBrk->getFrameMax())
        mCpSelBookBrkFrame -= mCpSelBookBrk->getFrameMax();
    mCpSelBookBrk->setFrame(mCpSelBookBrkFrame);
}

void dFile_select_c::dataDelEffAnm() {
    if (field_0x0208 != 0) {
        mCpDtEffBrkFrame += 2;
        if (mCpDtEffBrkFrame >= mCpDtEffBrk->getFrameMax())
            mCpDtEffBrkFrame -= mCpDtEffBrk->getFrameMax();
        mCpDtEffBrk->setFrame(mCpDtEffBrkFrame);

        mDtEffBtkFrame += 2;
        if (mDtEffBtkFrame >= mDtEffBtk->getFrameMax())
            mDtEffBtkFrame -= mDtEffBtk->getFrameMax();
        mDtEffBtk->setFrame(mDtEffBtkFrame);
    }
}

void dFile_select_c::dataCopyEffAnm() {
    if (field_0x0209 != 0) {
        mCpDtEffBrkFrame += 2;
        if (mCpDtEffBrkFrame >= mCpDtEffBrk->getFrameMax())
            mCpDtEffBrkFrame -= mCpDtEffBrk->getFrameMax();
        mCpDtEffBrk->setFrame(mCpDtEffBrkFrame);

        mCpEffBtkFrame += 2;
        if (mCpEffBtkFrame >= mCpEffBtk->getFrameMax())
            mCpEffBtkFrame -= mCpEffBtk->getFrameMax();
        mCpEffBtk->setFrame(mCpEffBtkFrame);
    }
}

void dFile_select_c::selectDataBaseMoveAnmInitSet(int i_frame, int i_frameMax) {
    mBaseMovePane->getPanePtr()->setAnimation(mBaseMoveAnm);
    mBaseMoveAnmFrame = i_frame;
    mBaseMoveAnmFrameMax = i_frameMax;
    mBaseMoveAnm->setFrame(mBaseMoveAnmFrame);
    mBaseMovePane->getPanePtr()->animationTransform();

}

bool dFile_select_c::selectDataBaseMoveAnm() {
    bool ret;
    if (mBaseMoveAnmFrame != mBaseMoveAnmFrameMax) {
        if (mBaseMoveAnmFrame < mBaseMoveAnmFrameMax) {
            mBaseMoveAnmFrame += 2;
            if (mBaseMoveAnmFrame > mBaseMoveAnmFrameMax)
                mBaseMoveAnmFrame = mBaseMoveAnmFrameMax;
        } else {
            mBaseMoveAnmFrame -= 2;
            if (mBaseMoveAnmFrame < mBaseMoveAnmFrameMax)
                mBaseMoveAnmFrame = mBaseMoveAnmFrameMax;
        }

        mBaseMoveAnm->setFrame(mBaseMoveAnmFrame);
        mBaseMovePane->getPanePtr()->animationTransform();
        ret = false;
    } else {
        if (mBaseMoveAnmFrame == 33) {
            field_0x00b8 = 1;
        } else {
            field_0x00b8 = 0;
        }


        mBaseMovePane->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        ret = true;
    }

    return ret;
}

// HD: new, the part of dataSelectInAnmSet for one slot
void dFile_select_c::dispSaveData(int i_dataNo) {
    setSaveData(i_dataNo);

    if (mIsNoData[i_dataNo] || mIsDataNew[i_dataNo] != 0) {
        mFileInfoDatBasePane[i_dataNo]->setAlpha(0);
        mFileInfoNoDatBasePane[i_dataNo]->setAlpha(0xFF);
    } else {
        mFileInfoDatBasePane[i_dataNo]->setAlpha(0xFF);
        mFileInfoNoDatBasePane[i_dataNo]->setAlpha(0);
    }

    mSelFilePane_Book_l[i_dataNo]->setAlpha(0);
}

void dFile_select_c::dataSelectInAnmSet() {
    OSTime newest = 0;
    mSelectNum = 0;

    for (int i = 0; i < 3; i++) {
        if (!mIsNoData[i]) {
            OSTime time = mFileInfo[i]->getSaveTime();
            if (OSTicksToSeconds(newest) < OSTicksToSeconds(time)) {
                newest = time;
                mSelectNum = i;
            }
        }
    }

    selectDataBaseMoveAnmInitSet(1, 33);
    mDoAud_seStart(Z2SE_SY_FILE_MENU_SLIDE_IN, NULL, 0, 0);
}

void dFile_select_c::dataSelectIn() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isSelDataBaseMove = selectDataBaseMoveAnm();
    bool isErrorMove = true;
    bool isYnMenuMove = true;

    if (field_0x014a)
    {
        isErrorMove = errorMoveAnm();
    }

    isYnMenuMove = true;
    if (field_0x0108 || field_0x0281) {
        isYnMenuMove = yesnoMenuMoveAnm();
    }

    bool isNameMove = true;
    if (field_0x0128)
    {
        isNameMove = nameMoveAnm();
    }


    bool isModoruTxtDisp = modoruTxtDispAnm();

    if (isHeaderTxtChange == true &&
        isSelDataBaseMove == true &&
        isErrorMove == true &&
        isYnMenuMove == true &&
        isNameMove == true &&
        isModoruTxtDisp == true)
    {
        for (int i = 0; i < 4; i++) {
            mSelFilePanes[i]->reinit();
        }

        headerTxtSet(0x43, 1, 0);
        mPrevSelectNum = 0xFF;
        mLastSelectNum = mSelectNum;
        mSelFilePanes[mSelectNum]->getPanePtr()->setAnimation((J2DAnmTransform*)mBaseMoveAnm);
        field_0x00e0[mSelectNum] = SelStartFrameTbl[mSelectNum];
        mSelFilePane_Book_l[mSelectNum]->alphaAnimeStart(0);
        ketteiTxtDispAnmInit(1);
        mDataSelProc = DATASELPROC_DATA_SELECT_INIT;
    }
}

void dFile_select_c::dataSelectInit() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isBookAlphaAnime = true;
    bool isKetteiTxtDisp = true;
    bool check = true;

    if (mSelectNum != 0xFF) {
        isBookAlphaAnime = mSelFilePane_Book_l[mSelectNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0, 0xFF, 1);
        isKetteiTxtDisp = ketteiTxtDispAnm();

        if (field_0x00e0[mSelectNum] != SelEndFrameTbl[mSelectNum]) {
            field_0x00e0[mSelectNum] += 2;

            if (field_0x00e0[mSelectNum] > SelEndFrameTbl[mSelectNum])
                field_0x00e0[mSelectNum] = SelEndFrameTbl[mSelectNum];

            mBaseMoveAnm->setFrame(field_0x00e0[mSelectNum]);
            mSelFilePanes[mSelectNum]->getPanePtr()->animationTransform();
            check = false;
        }
    }

    if (isHeaderTxtChange == true && isBookAlphaAnime == true && isKetteiTxtDisp == true && check == true) {
        if (mSelectNum != 0xFF) {
            mSelFilePanes[mSelectNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            selFileCursorShow();
        }

        mTouchNum = mSelectNum;

        mDataSelProc = DATASELPROC_DATA_SELECT;
    }
}

// handles switching between quest logs
// handles switching between quest logs
void dFile_select_c::dataSelect() {
    setAcceptTxt(1036);
    setBackTxt(1017);
    stick->checkTrigger();

    int touchNum = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touchNum = getTouchFile(tag);
    } else if (l_csr->m_touch_pane == NULL) {
        mTouchNum = 0xFF;
    } else {
        touchNum = mTouchNum;
    }

    if (mSelectNum != 0xFF &&
        (dMw_A_TRIGGER() || (mTouchNum == mSelectNum && l_csr->isTouchEnd())))
    {
        dMeter2Info_set2DVibration();

        // HD: the fourth entry is the electronic manual
        if (mSelectNum == 3) {
            mFadeTimer = 15;
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            mDataSelProc = DATASELPROC_MANUAL_OPEN;
        } else {
            dataSelectStart();  // run the quest log open process
        }
    } else if (dMw_B_TRIGGER()) {
        if (mUseType == 1) {
            mIsSelectEnd = 2;
        } else {
            mDoAud_seStart(Z2SE_SY_FILE_MENU_SLIDE_IN, NULL, 0, 0);
            mSelIcon->setAlphaRate(0.0f);
            headerTxtSet(0x141, 0, 0);
            selectDataBaseMoveAnmInitSet(33, 1);
            mDataSelProc = DATASELPROC_MENU_TO_CONT_MOVE;
        }
    } else if (touchNum != 0xFF) {
        bool isMoved = mSelectNum != touchNum;
        mPrevSelectNum = 0xFF;
        mLastSelectNum = mSelectNum;
        mSelectNum = touchNum;
        if (isMoved) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 1, 0);
            dMeter2Info_set2DVibration();
            dataSelectAnmSet();  // run the quest log selection animation
            mDataSelProc = DATASELPROC_DATA_SELECT_MOVE_ANIME;
        }
    } else if (dHdPad_isMenuUp()) {
        // if we're not on the top quest log
        if (mSelectNum != 0) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
            mPrevSelectNum = 0xFF;
            mLastSelectNum = mSelectNum;
            mSelectNum--;
            dataSelectAnmSet();  // run the quest log selection animation
            mDataSelProc = DATASELPROC_DATA_SELECT_MOVE_ANIME;
        }
    } else if (dHdPad_isMenuDown()) {
        // if we're not on the last entry
        if (mSelectNum < 3) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
            mPrevSelectNum = 0xFF;
            mLastSelectNum = mSelectNum;
            mSelectNum++;
            dataSelectAnmSet();  // run the quest log selection animation
            mDataSelProc = DATASELPROC_DATA_SELECT_MOVE_ANIME;
        }
    }
}

static s32 YnSelStartFrameTbl[2] = {
    1251,
    1236,
};

static s32 YnSelEndFrameTbl[2] = {
    1236,
    1251,
};

static u16 msgTbl[4] = {
    0x0040,
    0x0041,
    0x0042,
    0x0000,
};

void dFile_select_c::dataSelectStart() {
    mSelIcon->setAlphaRate(0.0f);

    if (mIsNoData[mSelectNum]) {
        headerTxtSet(0x52, 0, 0);
        selectDataMoveAnmInitSet(SelOpenStartFrameTbl[mSelectNum], SelOpenEndFrameTbl[mSelectNum]);
        yesnoMenuMoveAnmInitSet(0x473, 0x47d);
        selectWakuAlpahAnmInit(mSelectNum, 0xff, 0, g_fsHIO.select_box_appear_frames);

        mSelDt.ScrDt->search(MULTI_CHAR('ken_00'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('ken_01'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('ken_02'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('tate_00'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('tate_01'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('tate_02'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('fuku_00'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('fuku_01'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('fuku_02'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('stamps_t'))->hide();
        mpFileSelect3d->drawOff();
        modoruTxtDispAnmInit(1);

        mDataSelProc = DATASELPROC_SELECT_DATA_OPENERASE_MOVE;
    } else if (mIsDataNew[mSelectNum] != 0) {

        mDoAud_seStart(Z2SE_SY_NEW_FILE, NULL, 0, 0);
        headerTxtSet(0x385, 1, 0);
        fileRecScaleAnmInitSet2(1.0f, 0.0f);
        nameMoveAnmInitSet(3359, 3369);

        mSelFileMoyoPane[mSelectNum]->setAlpha(0);
        mSelFileGoldPane[mSelectNum]->setAlpha(0);
        mSelFileGold2Pane[mSelectNum]->setAlpha(0);

        // HD: the name of the console's user is the first suggestion
        char namebuf[32];
        dComIfGs_getSaveInfo()->initdata_to_card((char*)mSaveData, 0);
        dName_getUserName(namebuf);
        strcpy(getSave().getPlayer().getPlayerInfo().getPlayerName(), namebuf);
        mpName->setNextNameStr(namebuf);
        mpName->initial();
        mpName->resetMoji();
        modoruTxtChange(1);

        mDataSelProc = DATASELPROC_SELECT_DATA_NAME_MOVE;
    } else {

        mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        mSelectMenuNum = 0xFF;

        mLastSelectMenuNum = mSelectMenuNum;
        mPrevSelectMenuNum = 0xFF;


        headerTxtSet(msgTbl[mSelectNum], 1, 0);
        selectDataMoveAnmInitSet(SelOpenStartFrameTbl[mSelectNum], SelOpenEndFrameTbl[mSelectNum]);
        menuMoveAnmInitSet(799, 809);
        selectWakuAlpahAnmInit(mSelectNum, 0xff, 0, g_fsHIO.select_box_appear_frames);
        makeRecInfo(mSelectNum);
        modoruTxtDispAnmInit(1);
        mStampWait = l_fileSelFlag_10163794 ? 0 : 3;

        mDataSelProc = DATASELPROC_SELECT_DATA_OPEN_MOVE;
    }

    // HD: the number of stamps
    J2DTextBox* stampText = (J2DTextBox*)mSelDt.ScrDt->search(MULTI_CHAR('stamps_t'));
    char stampBuf[64] = "";
    sprintf(stampBuf, "%2d/%d", mFileInfo[mSelectNum]->getStampNum(), 50);
    stampText->setFont(mDoExt_getMesgFont());
    stampText->setString(64, stampBuf);
}

void dFile_select_c::selectDataMoveAnmInitSet(int param_0, int param_1) {
    mSelFilePanes[0]->getPanePtr()->setAnimation(mBaseMoveAnm);
    mSelFilePanes[1]->getPanePtr()->setAnimation(mBaseMoveAnm);
    mSelFilePanes[2]->getPanePtr()->setAnimation(mBaseMoveAnm);
    mSelFilePanes[3]->getPanePtr()->setAnimation(mBaseMoveAnm);
    mBaseSubPane->setAnimation(mBaseMoveAnm);

    field_0x00e0[mSelectNum] = param_0;
    field_0x00ec = param_1;
    mBaseMoveAnm->setFrame(param_0);
    mSelFilePanes[0]->getPanePtr()->animationTransform();
    mSelFilePanes[1]->getPanePtr()->animationTransform();
    mSelFilePanes[2]->getPanePtr()->animationTransform();
    mSelFilePanes[3]->getPanePtr()->animationTransform();

    mBaseSubPane->animationTransform();
}

bool dFile_select_c::selectDataMoveAnm() {
    bool ret;

    if (field_0x00e0[mSelectNum] != field_0x00ec) {
        if (field_0x00e0[mSelectNum] < field_0x00ec) {
            field_0x00e0[mSelectNum] += 2;

            if (field_0x00e0[mSelectNum] > field_0x00ec)
                field_0x00e0[mSelectNum] = field_0x00ec;

        } else {
            field_0x00e0[mSelectNum] -= 2;

            if (field_0x00e0[mSelectNum] < field_0x00ec)
                field_0x00e0[mSelectNum] = field_0x00ec;
        }

        mBaseMoveAnm->setFrame(field_0x00e0[mSelectNum]);

        for (int i = 0; i < 4; i++) {
            mSelFilePanes[i]->getPanePtr()->animationTransform();
        }
        mBaseSubPane->animationTransform();
    }

    if (field_0x00e0[mSelectNum] == field_0x00ec) {
        for (int i = 0; i < 4; i++) {
            mSelFilePanes[i]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        mBaseSubPane->setAnimation((J2DAnmTransform*)NULL);
        ret = true;
    } else {
        ret = false;
    }

    return ret;
}

void dFile_select_c::dataSelectAnmSet() {
    if (mSelectNum != 0xff) {
        mSelFilePanes[mSelectNum]->getPanePtr()->setAnimation(mBaseMoveAnm);
        field_0x00e0[mSelectNum] = SelStartFrameTbl[mSelectNum];
        mBaseMoveAnm->setFrame(field_0x00e0[mSelectNum]);
        mSelFilePanes[mSelectNum]->getPanePtr()->animationTransform();
        mSelFilePane_Book_l[mSelectNum]->alphaAnimeStart(0);
    }

    if (mLastSelectNum != 0xff) {
        selectWakuAlpahAnmInit(mLastSelectNum, 0xff, 0, g_fsHIO.select_box_appear_frames);
        mSelFilePanes[mLastSelectNum]->getPanePtr()->setAnimation((J2DAnmTransform*)field_0x0088);  // wrong?
        field_0x00e0[mLastSelectNum] = SelEndFrameTbl[mLastSelectNum];
        field_0x0088->setFrame(field_0x00e0[mLastSelectNum]);
        mSelFilePanes[mLastSelectNum]->getPanePtr()->animationTransform();
        mSelFilePane_Book_l[mLastSelectNum]->alphaAnimeStart(0);
        mSelIcon->setAlphaRate(0.0f);
    }

    // HD: the entry before that one is still on its way
    if (mPrevSelectNum != 0xff) {
        mSelFilePanes[mPrevSelectNum]->getPanePtr()->setAnimation(mBaseMoveAnm3);
        mBaseMoveAnm3->setFrame(field_0x00e0[mPrevSelectNum]);
    }
}

// HD: new, the slot that is still moving is put in its place, the cursor goes on
void dFile_select_c::moveDataSelect(int i_next) {
    mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
    if (mPrevSelectNum != 0xff) {
        field_0x00e0[mPrevSelectNum] = SelStartFrameTbl[mPrevSelectNum];
        mBaseMoveAnm3->setFrame(field_0x00e0[mPrevSelectNum]);
        mSelFilePanes[mPrevSelectNum]->getPanePtr()->animationTransform();
        mSelFilePanes[mPrevSelectNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
    }
    mPrevSelectNum = mLastSelectNum == i_next ? 0xff : mLastSelectNum;
    mLastSelectNum = mSelectNum;
    mSelectNum = i_next;
    dataSelectAnmSet();
}

void dFile_select_c::dataSelectMoveAnime() {
    // HD: the next step may start before this one is over
    if (dHdPad_isMenuUp()) {
        if (mSelectNum != 0) {
            moveDataSelect(mSelectNum - 1);
            return;
        }
    } else if (dHdPad_isMenuDown()) {
        if (mSelectNum < 3) {
            moveDataSelect(mSelectNum + 1);
            return;
        }
    }

    bool book1 = true;
    bool waku1 = true;
    bool move1 = true;
    if (mLastSelectNum != 0xff) {
        book1 = mSelFilePane_Book_l[mLastSelectNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0xff, 0, 1);
        waku1 = selectWakuAlpahAnm(mLastSelectNum);
        if (field_0x00e0[mLastSelectNum] != SelStartFrameTbl[mLastSelectNum]) {
            field_0x00e0[mLastSelectNum] -= 2;
            if (field_0x00e0[mLastSelectNum] < SelStartFrameTbl[mLastSelectNum]) {
                field_0x00e0[mLastSelectNum] = SelStartFrameTbl[mLastSelectNum];
            }
            field_0x0088->setFrame(field_0x00e0[mLastSelectNum]);
            mSelFilePanes[mLastSelectNum]->getPanePtr()->animationTransform();
            move1 = false;
        }
    }

    bool book2 = true;
    bool waku2 = true;
    bool move2 = true;
    if (mPrevSelectNum != 0xff) {
        book2 = mSelFilePane_Book_l[mPrevSelectNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0xff, 0, 1);
        waku2 = selectWakuAlpahAnm(mPrevSelectNum);
        if (field_0x00e0[mPrevSelectNum] != SelStartFrameTbl[mPrevSelectNum]) {
            field_0x00e0[mPrevSelectNum] -= 2;
            if (field_0x00e0[mPrevSelectNum] < SelStartFrameTbl[mPrevSelectNum]) {
                field_0x00e0[mPrevSelectNum] = SelStartFrameTbl[mPrevSelectNum];
            }
            mBaseMoveAnm3->setFrame(field_0x00e0[mPrevSelectNum]);
            mSelFilePanes[mPrevSelectNum]->getPanePtr()->animationTransform();
            move2 = false;
        }
    }

    bool book3 = true;
    bool move3 = true;
    if (mSelectNum != 0xff) {
        book3 = mSelFilePane_Book_l[mSelectNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0, 0xff, 1);
        if (field_0x00e0[mSelectNum] != SelEndFrameTbl[mSelectNum]) {
            field_0x00e0[mSelectNum] += 2;
            if (field_0x00e0[mSelectNum] > SelEndFrameTbl[mSelectNum]) {
                field_0x00e0[mSelectNum] = SelEndFrameTbl[mSelectNum];
            }
            mBaseMoveAnm->setFrame(field_0x00e0[mSelectNum]);
            mSelFilePanes[mSelectNum]->getPanePtr()->animationTransform();
            move3 = false;
        }
    }

    if (book1 && waku1 && move1 && book2 && waku2 && move2 && book3 && move3) {
        if (mSelectNum != 0xff) {
            mSelFilePanes[mSelectNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            selFileCursorShow();
        }
        if (mLastSelectNum != 0xff) {
            mSelFilePanes[mLastSelectNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        if (mPrevSelectNum != 0xff) {
            mSelFilePanes[mPrevSelectNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        mDataSelProc = DATASELPROC_DATA_SELECT;
    }
}

void dFile_select_c::makeRecInfo(u8 i_dataNo) {
    dFile_info_c* info = mFileInfo[i_dataNo];  // HD: the slot has worked it out

    J2DPane* ken0 = mSelDt.ScrDt->search(MULTI_CHAR('ken_00'));
    J2DPane* ken1 = mSelDt.ScrDt->search(MULTI_CHAR('ken_01'));
    ken0->hide();
    ken1->hide();

    if (info->isItem(dFile_info_c::ITEM_SWORD_e)) {
        ken0->hide();
        ken1->show();
    } else if (info->isItem(dFile_info_c::ITEM_WOOD_STICK_e)) {
        ken0->show();
        ken1->hide();
    }

    J2DPane* ken2 = mSelDt.ScrDt->search(MULTI_CHAR('ken_02'));
    if (info->isItem(dFile_info_c::ITEM_MASTER_SWORD_e)) {
        ken2->show();
    } else {
        ken2->hide();
    }

    J2DPane* tate0 = mSelDt.ScrDt->search(MULTI_CHAR('tate_00'));
    J2DPane* tate1 = mSelDt.ScrDt->search(MULTI_CHAR('tate_01'));
    tate0->hide();
    tate1->hide();

    if (info->isItem(dFile_info_c::ITEM_SHIELD_e)) {
        tate0->show();
        tate1->hide();
    } else if (info->isItem(dFile_info_c::ITEM_WOOD_SHIELD_e)) {
        tate0->hide();
        tate1->show();
    }

    J2DPane* tate2 = mSelDt.ScrDt->search(MULTI_CHAR('tate_02'));
    if (info->isItem(dFile_info_c::ITEM_HYLIA_SHIELD_e)) {
        tate2->show();
    } else {
        tate2->hide();
    }

    J2DPane* fuku0 = mSelDt.ScrDt->search(MULTI_CHAR('fuku_00'));
    if (info->isItem(dFile_info_c::ITEM_KOKIRI_e)) {
        fuku0->show();
    } else {
        fuku0->hide();
    }

    J2DPane* fuku1 = mSelDt.ScrDt->search(MULTI_CHAR('fuku_01'));
    if (info->isItem(dFile_info_c::ITEM_ZORA_e)) {
        fuku1->show();
    } else {
        fuku1->hide();
    }

    J2DPane* fuku2 = mSelDt.ScrDt->search(MULTI_CHAR('fuku_02'));
    if (info->isItem(dFile_info_c::ITEM_ARMOR_e)) {
        fuku2->show();
    } else {
        fuku2->hide();
    }

    if (info->getStampNum() != 0) {
        mSelDt.ScrDt->search(MULTI_CHAR('stamps_t'))->show();
        mSelDt.ScrDt->search(MULTI_CHAR('stamps_p'))->show();
    } else {
        mSelDt.ScrDt->search(MULTI_CHAR('stamps_t'))->hide();
        mSelDt.ScrDt->search(MULTI_CHAR('stamps_p'))->hide();
    }

    if (info->getCrystalNum() == 0 && info->getMirrorNum() == 0) {
        mpFileSelect3d->drawOff();
    } else {
        mpFileSelect3d->freeHeap();
        if (info->getMirrorNum() == 0) {
            mpFileSelect3d->_create(0, info->getCrystalNum());
        } else {
            mpFileSelect3d->_create(info->getMirrorNum(), 0);
        }
    }
}

// the system's account library
extern "C" s32 GetUuid__Q2_2nn3actFP7ACTUuid(u8* o_id);
void dComIfGp_setHeartColorChange(bool i_change);

// HD: new, reads the figures (amiibo) while the menu of a slot is open
int figureDialogMove(dHdDialog_c* i_dialog, void* i_fileSelect);

// HD: new, the data went onto the figure or did not. The console goes back to the title after that.
int figureWriteCallback(dHdDialog_c* i_dialog, void* i_fileSelect) {
    nn::Result result = i_dialog->mResult;
    if (result.isSuccess()) {
        if (i_dialog->getMessage() == 0x606) {
            while (l_isCommonSave && !g_mDoMemCd_control.SaveSyncCommon()) {
                OSYieldThread();
            }
            dHdDialog_c::startSe(6);
            i_dialog->setType(0);
            i_dialog->setCallback(NULL, NULL);
            mDoRst::onReset();
            return 0;
        }

        if (i_dialog->getMessage() == 0x605) {
            i_dialog->setText(0x606);
        } else {
            if (!l_fileSelFlag_10163795) {
                l_fileSelFlag_10163795 = true;
                g_mDoMemCd_control.saveCommon(&l_fileSelFlag_10163794);
                l_isCommonSave = true;
            }
            dHdDialog_c::startSe(9);
            i_dialog->setText(0x605);
        }
        i_dialog->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                             dHdDialogWindow_c::TEXT_NONE_e, -1);
        i_dialog->open(1);
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_GAME_e, 3, 4)) {
        dHdDialog_c::startSe(7);
    } else if (l_defaultCallback(i_dialog, i_fileSelect)) {
        return 1;
    }
    // back to waiting for a figure
    i_dialog->setType(4);
    i_dialog->setCallback(figureDialogMove, i_fileSelect);
    return 0;
}

// HD: new, the figure was read: asks what to do with it and writes the file's number onto it
int figureDialogMove(dHdDialog_c* i_dialog, void* i_fileSelect) {
    dFile_select_c* fileSelect = (dFile_select_c*)i_fileSelect;
    nn::Result result = i_dialog->mResult;
    if (result.isSuccess()) {
        if (i_dialog->getMessage() == 0x602 || i_dialog->getMessage() == 0x603 || i_dialog->getMessage() == 0x5F7) {
            if (i_dialog->getSelect() != 0) {
                dHdDialog_c::startSe(7);
                return 0;
            }

            int slot = fileSelect->getSelectNum();
            int isPro = dHdController_c::getInstance()->getType() == dHdController_c::HYBRID_PRO_e;
            dHdDialog_c::startSe(6);
            GetUuid__Q2_2nn3actFP7ACTUuid(dHdNfp_getQuickStart()->mUserId);
            dHdNfp_getQuickStart()->mPlace = isPro << 4 | (slot & 0xF);
            i_dialog->setText(0x625);
            i_dialog->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                                 dHdDialogWindow_c::TEXT_NONE_e, -1);
            i_dialog->setType(5);
            i_dialog->setWriteData(7, dHdNfp_getTagInfo());
            i_dialog->setCallback(figureWriteCallback, i_fileSelect);
            i_dialog->open(1);
            return 1;
        }

        dHdNfpData_c* data = dHdNfp_getQuickStart();
        s8 place = data->mPlace;
        dHdDialog_c::startSe(5);
        if (place >= 0) {
            u8 id[0x10];
            if (GetUuid__Q2_2nn3actFP7ACTUuid(id) >= 0 && memcmp(id, data->mUserId, sizeof(id)) != 0) {
                // it belongs to another user
                i_dialog->setText(0x5F7);
            } else {
                i_dialog->setText(0x603);
            }
        } else {
            i_dialog->setText(0x602);
        }
        i_dialog->setButtons(0x618, 0x619, dHdDialogWindow_c::TEXT_NONE_e, 1);
        i_dialog->open(1);
        return 1;
    }

    if (result.isIn(nn::Result::MODULE_GAME_e, 3, 4)) {
        dHdDialog_c::startSe(7);
        return 0;
    }
    return l_defaultCallback(i_dialog, i_fileSelect);
}

// HD: new
static int figureDialogStart(dHdDialog_c* i_dialog, void* i_fileSelect) {
    i_dialog->setType(4);
    i_dialog->setCallback(figureDialogMove, i_fileSelect);
    i_dialog->mpWindow->setText(0x601);
    i_dialog->mpWindow->setButtons(dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                                   dHdDialogWindow_c::TEXT_NONE_e, -1);
    i_dialog->open(0);
    i_dialog->mIsIcon = 0;
    return 1;
}

void dFile_select_c::selectDataOpenMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isSelDataMove = selectDataMoveAnm();
    bool isMenuMove = menuMoveAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();
    bool isSelWakuAlpha = selectWakuAlpahAnm(mSelectNum);

    if (isHeaderTxtChange == true && isSelDataMove == true && isMenuMove == true &&
        isModoruTxtDisp == true && isSelWakuAlpha == true)
    {
        mSelectMenuNum = 1;
        m3mSelPane[mSelectMenuNum]->getPanePtr()->setAnimation(m3mBck);
        m3mBck->setFrame(MenuSelStartFrameTbl[mSelectMenuNum]);
        m3mSelPane[mSelectMenuNum]->getPanePtr()->animationTransform();
        m3mSelPane[mSelectMenuNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);

        // HD: a new game started from the figure asks first which slot it is for
        if (mStampWait == 3) {
            dHdDialog_c::startSe(5);
            fileSel.mpDialog->setCallback(figureDialogStart, this);
            fileSel.mpDialog->setMessage(0x600, dHdDialogWindow_c::TEXT_NONE_e, dHdDialogWindow_c::TEXT_NONE_e,
                                         dHdDialogWindow_c::TEXT_NONE_e);
            fileSel.mpDialog->open(0);
            fileSel.mpDialog->mIsIcon = 1;
            mStampWait = 4;
            return;
        }

        if (mStampWait == 4) {
            if (fileSel.mpDialog->mpWindow->mMessage == 0x600) {
                return;
            }
            if (fileSel.mpDialog->mpWindow->mMessage == 0x601) {
                mStampWait = 1;
                return;
            }
        } else if (mStampWait == 1) {
            l_fileSelFlag_10163794 = true;
            g_mDoMemCd_control.saveCommon(&l_fileSelFlag_10163794);
            mStampWait = 2;
            return;
        } else if (mStampWait == 2) {
            if (!g_mDoMemCd_control.SaveSyncCommon()) {
                return;
            }
            mStampWait = 0;
        } else {
            fileSel.mpDialog->setType(4);
            fileSel.mpDialog->setCallback(figureDialogMove, this);
            fileSel.mpDialog->mIsIcon = 0;
        }

        menuCursorShow();

        mTouchNum = mSelectMenuNum;

        mDataSelProc = DATASELPROC_MENU_SELECT;
    }
}

void dFile_select_c::selectDataNameMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isFileRecScale = fileRecScaleAnm2();
    bool isNameMove = nameMoveAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();

    if (isHeaderTxtChange == true && isFileRecScale == true && isNameMove == true &&
        isModoruTxtDisp == true)
    {
        mDataSelProc = DATASELPROC_NAME_INPUT_WAIT;
    }
}

void dFile_select_c::selectDataOpenEraseMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isSelDataMove = selectDataMoveAnm();
    bool isYnMenuMove = yesnoMenuMoveAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();
    bool isSelWakuAlpha = selectWakuAlpahAnm(mSelectNum);

    if (isHeaderTxtChange == true && isSelDataMove == true && isModoruTxtDisp == true &&
        isSelWakuAlpha == true)
    {
        mCommand = 2;
        yesnoCursorShow();

        mTouchNum = field_0x0268;

        mDataSelProc = DATASELPROC_YES_NO_SELECT;
    }
}

// Handles selecting between copy / start / delete menus in quest log
void dFile_select_c::menuSelect() {
    setAcceptTxt(0x40C);

    if ((fileSel.mpDialog != NULL && fileSel.mpDialog->isActive()) || mDoRst::isReset()) {
        mSelIcon->setAlphaRate(0.0f);
        return;
    }
    mSelIcon->setAlphaRate(1.0f);
    stick->checkTrigger();

    int touchNum = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touchNum = getTouchMenu(tag);
    } else if (l_csr->m_touch_pane == NULL) {
        mTouchNum = 0xFF;
    } else {
        touchNum = mTouchNum;
    }

    if (mSelectMenuNum != 0xFF &&
        (dMw_A_TRIGGER() || (mTouchNum == mSelectMenuNum && l_csr->isTouchEnd())))
    {
        dMeter2Info_set2DVibrationM();
        menuSelectStart();
    } else if (dMw_B_TRIGGER()) {
        menuSelectCansel();
    } else if (touchNum != 0xFF) {
        bool isMoved = mSelectMenuNum != touchNum;
        mPrevSelectMenuNum = 0xFF;
        mLastSelectMenuNum = mSelectMenuNum;
        mSelectMenuNum = touchNum;
        if (isMoved) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 1, 0);
            dMeter2Info_set2DVibration();
            menuSelectAnmSet();  // run the menu selection animation
            mDataSelProc = DATASELPROC_MENU_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuRight()) {
        if (mSelectMenuNum != 0) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mPrevSelectMenuNum = 0xFF;
            mLastSelectMenuNum = mSelectMenuNum;
            mSelectMenuNum--;
            menuSelectAnmSet();  // run the menu selection animation
            mDataSelProc = DATASELPROC_MENU_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mSelectMenuNum != 2) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mPrevSelectMenuNum = 0xFF;
            mLastSelectMenuNum = mSelectMenuNum;
            mSelectMenuNum++;
            menuSelectAnmSet();  // run the menu selection animation
            mDataSelProc = DATASELPROC_MENU_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isExitMenu()) {
        // HD: the stamps of the slot
        if (mFileInfo[mSelectNum]->getStampNum() != 0 &&
            (mpStamp->mStatus == 0 || mpStamp->mStatus == 2))
        {
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            mDataSelProc = DATASELPROC_STAMP_MOVE;
        }
    }
}

// Handles copy / start / delete actions depending on which menu is selected from menuSelect
void dFile_select_c::menuSelectStart() {
    if (mSelectMenuNum == 1) {
        // HD: the slot is read again before the game starts
        mDoAud_seStart(Z2SE_ENTER_GAME, NULL, 0, 0);
        mDoMemCd_Load(mSelectNum, FALSE);
        mDataSelProc = DATASELPROC_RELOAD_WAIT;
    } else if (mSelectMenuNum == 0) {
        mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        mSelIcon->setAlphaRate(0.0f);
        menuMoveAnmInitSet(0x329, 799);
        yesnoMenuMoveAnmInitSet(0x473, 0x47d);
        headerTxtSet(0x49, 0, 0);
        mCommand = 1;
        mDataSelProc = DATASELPROC_TO_ERASE_PANE_MOVE;
    } else if (mSelectMenuNum == 2) {
        mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        mCpDataNum = mSelectNum;
        menuMoveAnmInitSet(0x329, 799);
        headerTxtSet(0x44, 0, 0);
        mSelIcon->setAlphaRate(0.0f);
        selectDataMoveAnmInitSet(SelCopyStartFrameTbl[mSelectNum], SelCopyEndFrameTbl[mSelectNum]);
        selectWakuAlpahAnmInit(mSelectNum, 0, 255, g_fsHIO.select_box_appear_frames);
        copySelMoveAnmInitSet(0xd1f, 0xd29);
        mCommand = 0;
        mDataSelProc = DATASELPROC_TO_COPY_PANE_MOVE;
    }
}

void dFile_select_c::menuSelectCansel() {
    mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
    selectDataMoveAnmInitSet(SelOpenEndFrameTbl[mSelectNum], SelOpenStartFrameTbl[mSelectNum]);
    menuMoveAnmInitSet(0x329, 799);
    modoruTxtDispAnmInit(0);
    headerTxtSet(0x43, 1, 0);
    mSelIcon->setAlphaRate(0.0f);
    mDataSelProc = DATASELPROC_BACK_SELECT_MOVE;
}

void dFile_select_c::menuMoveAnmInitSet(int param_0, int param_1) {
    if (param_0 == 799) {
        field_0x0283 = true;

        for (int i = 0; i < 3; i++) {
            if (i == mSelectMenuNum) {
                static_cast<J2DTextBox*>(m3mSelTextPane[i]->getPanePtr())->setWhite(JUtility::TColor(255, 255, 255, 255));
            } else {
                static_cast<J2DTextBox*>(m3mSelTextPane[i]->getPanePtr())->setWhite(JUtility::TColor(150, 150, 150, 255));
            }
        }
    }

    m3mMenuPane->setAnimation(m3mBck);
    field_0x0358 = param_0;
    field_0x035c = param_1;
    m3mBck->setFrame(field_0x0358);
    m3mMenuPane->animationTransform();
}

bool dFile_select_c::menuMoveAnm() {
    bool ret;

    if (field_0x0358 != field_0x035c) {
        if (field_0x0358 < field_0x035c) {
            field_0x0358 += 2;

            if (field_0x0358 > field_0x035c)
                field_0x0358 = field_0x035c;
        } else {
            field_0x0358 -= 2;

            if (field_0x0358 < field_0x035c)
                field_0x0358 = field_0x035c;
        }

        m3mBck->setFrame(field_0x0358);
        m3mMenuPane->animationTransform();
        ret = false;
    } else {
        m3mMenuPane->setAnimation((J2DAnmTransform*)NULL);
        if (field_0x035c == 0x0329) {
            field_0x0360 = true;
            field_0x0283 = false;
        } else {
            field_0x0360 = false;

            if (mSelectMenuNum != 0xFF) {
                m3mSelPane_mo[mSelectMenuNum]->setAlpha(0);
                m3mSelPane_g[mSelectMenuNum]->setAlpha(0);
                m3mSelPane_gr[mSelectMenuNum]->setAlpha(0);
            }
        }

        ret = true;
    }

    return ret;
}

void dFile_select_c::menuSelectAnmSet() {
    if (mSelectMenuNum != 0xFF) {
        m3mSelPane[mSelectMenuNum]->getPanePtr()->setAnimation(m3mBck);
        field_0x034c[mSelectMenuNum] = MenuSelEndFrameTbl[mSelectMenuNum];
        m3mBck->setFrame(field_0x034c[mSelectMenuNum]);
        m3mSelPane[mSelectMenuNum]->getPanePtr()->animationTransform();
    }

    if (mLastSelectMenuNum != 0xFF) {
        m3mSelPane[mLastSelectMenuNum]->getPanePtr()->setAnimation(m3mBck2);
        field_0x034c[mLastSelectMenuNum] = MenuSelStartFrameTbl[mLastSelectMenuNum];
        m3mBck2->setFrame(field_0x034c[mLastSelectMenuNum]);
        m3mSelPane[mLastSelectMenuNum]->getPanePtr()->animationTransform();
        menuWakuAlpahAnmInit(mLastSelectMenuNum, 0xFF, 0, g_fsHIO.select_box_appear_frames);
        mSelIcon->setAlphaRate(0.0f);
    }

    // HD: the entry before that one is still on its way
    if (mPrevSelectMenuNum != 0xFF) {
        m3mSelPane[mPrevSelectMenuNum]->getPanePtr()->setAnimation(m3mBck3);
        m3mBck3->setFrame(field_0x034c[mPrevSelectMenuNum]);
    }
}

void dFile_select_c::menuSelectMoveAnm() {
    // HD: the choice can go on while the entries move
    if (dHdPad_isMenuRight()) {
        if (mSelectMenuNum != 0) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mPrevSelectMenuNum = mLastSelectMenuNum == mSelectMenuNum - 1 ? 0xFF : mLastSelectMenuNum;
            mLastSelectMenuNum = mSelectMenuNum;
            mSelectMenuNum--;
            menuSelectAnmSet();
            return;
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mSelectMenuNum != 2) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mPrevSelectMenuNum = mLastSelectMenuNum == mSelectMenuNum + 1 ? 0xFF : mLastSelectMenuNum;
            mLastSelectMenuNum = mSelectMenuNum;
            mSelectMenuNum++;
            menuSelectAnmSet();
            return;
        }
    }

    bool tmp1 = true;

    if (mSelectMenuNum != 0xFF &&
        field_0x034c[mSelectMenuNum] != MenuSelStartFrameTbl[mSelectMenuNum])
    {
        if (field_0x034c[mSelectMenuNum] > MenuSelStartFrameTbl[mSelectMenuNum]) {
            field_0x034c[mSelectMenuNum] -= 2;

            if (field_0x034c[mSelectMenuNum] < MenuSelStartFrameTbl[mSelectMenuNum])
                field_0x034c[mSelectMenuNum] = MenuSelStartFrameTbl[mSelectMenuNum];
        } else {
            field_0x034c[mSelectMenuNum] += 2;

            if (field_0x034c[mSelectMenuNum] > MenuSelStartFrameTbl[mSelectMenuNum])
                field_0x034c[mSelectMenuNum] = MenuSelStartFrameTbl[mSelectMenuNum];
        }

        m3mBck->setFrame(field_0x034c[mSelectMenuNum]);
        m3mSelPane[mSelectMenuNum]->getPanePtr()->animationTransform();
        tmp1 = false;
    }

    bool tmp2 = true;
    bool tmp3 = true;

    if (mLastSelectMenuNum != 0xFF) {
        if (field_0x034c[mLastSelectMenuNum] != MenuSelEndFrameTbl[mLastSelectMenuNum]) {
            if (field_0x034c[mLastSelectMenuNum] < MenuSelEndFrameTbl[mLastSelectMenuNum]) {
                field_0x034c[mLastSelectMenuNum] += 2;

                if (field_0x034c[mLastSelectMenuNum] > MenuSelEndFrameTbl[mLastSelectMenuNum])
                    field_0x034c[mLastSelectMenuNum] = MenuSelEndFrameTbl[mLastSelectMenuNum];

            } else {
                field_0x034c[mLastSelectMenuNum] -= 2;

                if (field_0x034c[mLastSelectMenuNum] < MenuSelEndFrameTbl[mLastSelectMenuNum])
                    field_0x034c[mLastSelectMenuNum] = MenuSelEndFrameTbl[mLastSelectMenuNum];
            }
            m3mBck2->setFrame(field_0x034c[mLastSelectMenuNum]);
            m3mSelPane[mLastSelectMenuNum]->getPanePtr()->animationTransform();
            tmp2 = false;
        }

        tmp3 = menuWakuAlpahAnm(mLastSelectMenuNum);
    }

    // HD: the one before, too
    bool tmp4 = true;
    bool tmp5 = true;

    if (mPrevSelectMenuNum != 0xFF) {
        if (field_0x034c[mPrevSelectMenuNum] != MenuSelEndFrameTbl[mPrevSelectMenuNum]) {
            if (field_0x034c[mPrevSelectMenuNum] < MenuSelEndFrameTbl[mPrevSelectMenuNum]) {
                field_0x034c[mPrevSelectMenuNum] += 2;

                if (field_0x034c[mPrevSelectMenuNum] > MenuSelEndFrameTbl[mPrevSelectMenuNum])
                    field_0x034c[mPrevSelectMenuNum] = MenuSelEndFrameTbl[mPrevSelectMenuNum];

            } else {
                field_0x034c[mPrevSelectMenuNum] -= 2;

                if (field_0x034c[mPrevSelectMenuNum] < MenuSelEndFrameTbl[mPrevSelectMenuNum])
                    field_0x034c[mPrevSelectMenuNum] = MenuSelEndFrameTbl[mPrevSelectMenuNum];
            }
            m3mBck3->setFrame(field_0x034c[mPrevSelectMenuNum]);
            m3mSelPane[mPrevSelectMenuNum]->getPanePtr()->animationTransform();
            tmp4 = false;
        }

        tmp5 = menuWakuAlpahAnm(mPrevSelectMenuNum);
    }

    if (tmp1 == true && tmp2 == true && tmp3 == true && tmp4 == true && tmp5 == true) {
        if (mSelectMenuNum != 0xFF) {
            m3mSelPane[mSelectMenuNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            menuCursorShow();
        }

        if (mLastSelectMenuNum != 0xFF) {
            m3mSelPane[mLastSelectMenuNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }

        if (mPrevSelectMenuNum != 0xFF) {
            m3mSelPane[mPrevSelectMenuNum]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }

        mDataSelProc = DATASELPROC_MENU_SELECT;
    }
}

void dFile_select_c::ToNameMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isNameMove = nameMoveAnm();
    bool isMenuMove = menuMoveAnm();
    bool isFileRecScale = fileRecScaleAnm();
    bool isFileInfoScale = fileInfoScaleAnm();

    if (isHeaderTxtChange == true && isNameMove == true && isMenuMove == true &&
        (isFileRecScale == true && isFileInfoScale == true))
    {
        mDataSelProc = DATASELPROC_NAME_INPUT_WAIT;
    }
}

void dFile_select_c::ToNameMove2() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isNameMove = nameMoveAnm();
    bool isErrorMove = errorMoveAnm();
    bool isYnMenuMove = yesnoMenuMoveAnm();
    bool isKetteiTxtDisp = ketteiTxtDispAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();
    bool isMsgMove = msgMoveAnm();

    if (isHeaderTxtChange == true && isNameMove == true && isErrorMove == true &&
        (isYnMenuMove == true && isKetteiTxtDisp == true && isModoruTxtDisp == true && isMsgMove == true))
    {
        mDataSelProc = DATASELPROC_NAME_INPUT_WAIT;
    }
}

void dFile_select_c::nameInputWait() {
    // HD: after the console's keyboard the name is already there
    if (mpName->isInputEnd()) {
        mpName->setNextNameStr(mpName->getInputStrPtr());
        mpName->initial();
        mpName->showIcon();
        mDataSelProc = DATASELPROC_NAME_INPUT2;
    } else {
        mpName->showIcon();
        mDataSelProc = DATASELPROC_NAME_INPUT;
    }
}

void dFile_select_c::nameInput() {
    mpName->_move();

    if (mpName->getCurPos() == 0) {
        if (field_0x024c != 0) {
            modoruTxtChange(0);
        }
    } else if (field_0x024c == 0) {
        modoruTxtChange(1);
    }

    switch (mpName->isInputEnd()) {
    case 1:
        if (dComIfGs_getNoFile() == 1) {
            field_0x021e = 0;
            mDataSelProc = DATASELPROC_MEMCARD_CHECK_MAIN;
            mCardCheckProc = MEMCARDCHECKPROC_STAT_CHECK;
        } else {
            headerTxtSet(0x43, 1, 0);
            fileRecScaleAnmInitSet2(0.0f, 1.0f);
            nameMoveAnmInitSet(0xd29, 0xd1f);
            modoruTxtDispAnmInit(0);
            mDataSelProc = DATASELPROC_NAME_TO_DATA_SELECT_MOVE;
        }
        break;
    case 2:
        strcpy(getSave().getPlayer().getPlayerInfo().getPlayerName(), mpName->getInputStrPtr());
        mpName->hideIcon();
        mFadeTimer = 15;

        mDoGph_gInf_c::startFadeOut(15);
        mFadeFlag = true;

        mDataSelProc = DATASELPROC_NAME_INPUT_FADE;
    }
}

void dFile_select_c::nameToDataSelectMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isFileRecScale = fileRecScaleAnm2();
    bool isNameMove = nameMoveAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();

    if (isHeaderTxtChange == true && isFileRecScale == true && isNameMove == true && isModoruTxtDisp == true)
    {
        selFileCursorShow();

        mTouchNum = mSelectNum;

        mDataSelProc = DATASELPROC_DATA_SELECT;
    }
}

void dFile_select_c::nameInputFade() {
    mFadeTimer--;


    if (mFadeTimer == 0) {
        char name[32];
        headerTxtSet(900, 1, 1);
        dName_getHorseName(name);
        strcpy(getSave().getPlayer().getPlayerInfo().getHorseName(), name);
        mpName->setNextNameStr(name);
        mpName->initial();

        mFadeTimer = 15;

        mDoGph_gInf_c::startFadeIn(15);
        mFadeFlag = false;

        mDataSelProc = DATASELPROC_NAME_INPUT2_MOVE;
    }
}

void dFile_select_c::nameInput2Move() {
    if (!mDoRst::isReset()) {
        mFadeTimer--;


        if (mFadeTimer == 0) {
            mpName->showIcon();
            mDataSelProc = DATASELPROC_NAME_INPUT2;
        }
    }
}

void dFile_select_c::nameInput2() {
    mpName->_move();
    if (mpName->getCurPos() == 0) {
        if (field_0x024c != 0) {
            modoruTxtChange(0);
        }
    } else if (field_0x024c == 0) {
        modoruTxtChange(1);
    }

    switch (mpName->isInputEnd()) {
    case 1:
        mpName->hideIcon();
        mFadeTimer = 15;

        mDoGph_gInf_c::startFadeOut(15);
        mFadeFlag = true;

        mDataSelProc = DATASELPROC_BACK_NAME_INPUT_MOVE0;
        break;
    case 2:
        strcpy(getSave().getPlayer().getPlayerInfo().getHorseName(), mpName->getInputStrPtr());
        // HD: asks once more before the game starts
        modoruTxtChange(0);
        headerTxtSet(0x495, 0, 0);
        msgTxtSet(0x149);
        mCommand = 4;
        nameMoveAnmInitSet(0xd29, 0xd1f);
        yesnoMenuMoveAnmInitSet(0x491, 0x49b);
        msgMoveAnmInitSet(0xb21, 0xb2b);
        mDataSelProc = DATASELPROC_NAME_INPUT_CANCEL_MOVE;
    }
}

void dFile_select_c::backNameInputMove0() {
    mFadeTimer--;


    if (mFadeTimer == 0) {
        headerTxtSet(901, 1, 1);
        mpName->setNextNameStr(getSave().getPlayer().getPlayerInfo().getPlayerName());
        mpName->initial();
        modoruTxtChange(1);

        mFadeTimer = 15;

        mDoGph_gInf_c::startFadeIn(15);
        mFadeFlag = false;

        mDataSelProc = DATASELPROC_BACK_NAME_INPUT_MOVE;
    }
}

void dFile_select_c::backNameInputMove() {
    if (!mDoRst::isReset()) {
        mFadeTimer--;


        if (mFadeTimer == 0) {
            modoruTxtChange(1);
            mDataSelProc = DATASELPROC_NAME_INPUT_WAIT;
        }
    }
}

void dFile_select_c::ToCopyPaneMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isMenuMove = menuMoveAnm();
    bool isSelDataMove = selectDataMoveAnm();
    bool isSelWakuAlpha = selectWakuAlpahAnm(mSelectNum);
    bool isNameMove = nameMoveAnm();

    if (isHeaderTxtChange == true && isMenuMove == true && isSelDataMove == true &&
        isSelWakuAlpha == true && isNameMove == true)
    {
        field_0x026b = 0;
        Vec pos = mCpSelPane[field_0x026b]->getGlobalVtxCenter(true, 0);
        mSelIcon2->setPos(pos.x, pos.y, mCpSelPane[field_0x026b]->getPanePtr(), true);
        mSelIcon2->setAlphaRate(1.0f);

        mTouchNum = field_0x026b;

        mDataSelProc = DATASELPROC_COPY_DATA_TO_SELECT;
    }
}

void dFile_select_c::ToErasePaneMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isMenuMove = menuMoveAnm();
    bool isYnMenuMove = false;
    if (isMenuMove) {
        isYnMenuMove = yesnoMenuMoveAnm();
    }

    if (isHeaderTxtChange == true && isYnMenuMove == true) {
        yesnoCursorShow();

        mTouchNum = field_0x0268;

        mDataSelProc = DATASELPROC_YES_NO_SELECT;
    }
}

void dFile_select_c::backSelectMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isSelDataMove = selectDataMoveAnm();
    bool isMenuMove = menuMoveAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();

    if (isHeaderTxtChange == true && isSelDataMove == true && isMenuMove == true &&
        isModoruTxtDisp == true)
    {
        selFileCursorShow();
        mpFileSelect3d->drawOff();

        mTouchNum = mSelectNum;

        mDataSelProc = DATASELPROC_DATA_SELECT;
    }
}

void dFile_select_c::copySelMoveAnmInitSet(int param_0, int param_1) {
    if (param_0 == 3359) {
        mCpSelPane_moyo[0]->setAlpha(0xff);
        mCpSelPane_gold[0]->setAlpha(0xff);
        mCpSelPane_gold2[0]->setAlpha(0xff);
        mCpSelPane_moyo[1]->setAlpha(0);
        mCpSelPane_gold[1]->setAlpha(0);
        mCpSelPane_gold2[1]->setAlpha(0);

        mCpSelPane[0]->getPanePtr()->setAnimation(mCpSelBck);
        mCpSelBck->setFrame(99.0f);
        mCpSelPane[0]->getPanePtr()->animationTransform();
        mCpSelPane[0]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);

        mCpSelPane[1]->getPanePtr()->setAnimation(mCpSelBck2);
        mCpSelBck2->setFrame(109.0f);
        mCpSelPane[1]->getPanePtr()->animationTransform();
        mCpSelPane[1]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);

        setSaveDataForCopySel();
        mCpSel.isShow = true;
        dCsr_mng_c::entryObj(l_cpObj);
    }

    mNameBasePane->setAnimation(field_0x0094);
    field_0x0120 = param_0;
    field_0x0124 = param_1;
    field_0x0094->setFrame(field_0x0120);
    mNameBasePane->animationTransform();
}

void dFile_select_c::setSaveDataForCopySel() {
    static u64 l_tagName101[2] = {MULTI_CHAR('w_nun01'), MULTI_CHAR('w_nun02')};
    static char* l_numTex[3] = {"tt_1_metal_40x40.bti", "tt_2_metal_40x40.bti",
                                "tt_3_metal_40x40.bti"};
    int notSelectedIndex = 0;
    for (int i = 0; i < 3; i++) {
        if (i == mSelectNum) {
            continue;
        }

        J2DPicture* numPict = (J2DPicture*)mCpSel.Scr->search(l_tagName101[notSelectedIndex]);
        numPict->changeTexture(l_numTex[i], 0);
        CPaneMgrAlpha* datBase = mCpFileInfo[notSelectedIndex]->getDatBase();
        CPaneMgrAlpha* noDatBase = mCpFileInfo[notSelectedIndex]->getNoDatBase();

        int saveResult = mCpFileInfo[notSelectedIndex]->setSaveData(mFileInfo[i]->getSaveData(), mIsNoData[i] == false, i);
        if (saveResult == -1 || saveResult == 1) {
            datBase->hide();
            noDatBase->show();
        } else {
            datBase->show();
            noDatBase->hide();
        }

        notSelectedIndex++;
    }
}

void dFile_select_c::copyDataToSelect() {
    setAcceptTxt(0x40C);
    stick->checkTrigger();

    int touchNum = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touchNum = getTouchCopy(tag);
    } else if (l_csr->m_touch_pane == NULL) {
        mTouchNum = 0xFF;
    } else {
        touchNum = mTouchNum;
    }

    if (field_0x026b != 0xFF &&
        (dMw_A_TRIGGER() || (mTouchNum == field_0x026b && l_csr->isTouchEnd())))
    {
        dMeter2Info_set2DVibrationM();
        copyDataToSelectStart();
    } else if (dMw_B_TRIGGER()) {
        copyDataToSelectCansel();
    } else if (touchNum != 0xFF) {
        bool isMoved = field_0x026b != touchNum;
        field_0x026c = field_0x026b;
        field_0x026b = touchNum;
        if (isMoved) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 1, 0);
            dMeter2Info_set2DVibration();
            copyDataToSelectMoveAnmSet();
            mDataSelProc = DATASELPROC_COPY_DATA_TO_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuUp()) {
        if (field_0x026b != 0) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
            field_0x026c = field_0x026b;
            field_0x026b = 0;
            copyDataToSelectMoveAnmSet();
            mDataSelProc = DATASELPROC_COPY_DATA_TO_SELECT_MOVE_ANM;
        }
    } else if (dHdPad_isMenuDown()) {
        if (field_0x026b != 1) {
            mDoAud_seStart(Z2SE_FILE_SELECT_CURSOR, NULL, 0, 0);
            field_0x026c = field_0x026b;
            field_0x026b = 1;
            copyDataToSelectMoveAnmSet();
            mDataSelProc = DATASELPROC_COPY_DATA_TO_SELECT_MOVE_ANM;
        }
    }
}

void dFile_select_c::copyDataToSelectStart() {
    mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);

    mCpDataToNum = getCptoNum(field_0x026b);
    mSelIcon2->setAlphaRate(0.0f);

    if (mIsDataNew[mCpDataToNum] != 0) {
        headerTxtSet(70, 0, 0);
        mpFileWarning->openInit();
        mCopyEfPane[mSelectNum]->getPanePtr()->scale(1.0f, 1.0f);
        mCopyEfPane[mSelectNum]->alphaAnimeStart(0);
        mCopyEfPane[mSelectNum]->setAlpha(0);
        mCopyEfPane[mCpDataToNum]->getPanePtr()->scale(1.0f, 1.0f);
        mCopyEfPane[mCpDataToNum]->alphaAnimeStart(0);
        mCopyEfPane[mCpDataToNum]->setAlpha(0);

        selectDataMoveAnmInitSet(SelCopyBackStartFrameTbl[mSelectNum], SelCopyBackEndFrameTbl[mSelectNum]);
        mSelIcon->setAlphaRate(0.0f);
        mSelIcon2->setAlphaRate(0.0f);
        selectWakuAlpahAnmInit(mCpDataToNum, 0, 0xff, g_fsHIO.select_box_appear_frames);
        copySelMoveAnmInitSet(3369, 3359);

        mCpEffBtkFrame = 0;
        mCpDtEffBrkFrame = 0;
        field_0x0209 = 1;
        field_0x03b1 = 1;
        modoruTxtDispAnmInit(0);
        ketteiTxtDispAnmInit(0);

        mDataSelProc = DATASELPROC_CMD_EXEC_PANE_MOVE0;
    } else {
        yesnoMenuMoveAnmInitSet(1139, 1149);
        headerTxtSet(69, 0, 0);
        mDataSelProc = DATASELPROC_COPY_TO_SEL_PANE_MOVE;
    }
}

void dFile_select_c::copyDataToSelectCansel() {
    mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, 0, 0, 0);
    selectDataMoveAnmInitSet(SelCopyEndFrameTbl[mSelectNum], SelCopyStartFrameTbl[mSelectNum]);
    menuMoveAnmInitSet(799, 809);
    copySelMoveAnmInitSet(3369, 3359);
    headerTxtSet(msgTbl[mSelectNum], 1, 0);
    mSelIcon2->setAlphaRate(0.0f);
    selectWakuAlpahAnmInit(mSelectNum, 0xff, 0, g_fsHIO.select_box_appear_frames);
    mDataSelProc = DATASELPROC_COPY_TO_SEL_BACK;
}

void dFile_select_c::copyDataToSelectMoveAnmSet() {
    if (field_0x026b != 0xff) {
        mCpSelPane_book[field_0x026b]->alphaAnimeStart(0);
        mCpSelPane[field_0x026b]->getPanePtr()->setAnimation(mCpSelBck);
        field_0x02b4[field_0x026b] = 109;
        mCpSelBck->setFrame(field_0x02b4[field_0x026b]);
        mCpSelPane[field_0x026b]->getPanePtr()->animationTransform();
    }

    if (field_0x026c != 0xff) {
        copySelectWakuAlpahAnmInit(field_0x026c, 0xff, 0, g_fsHIO.select_box_appear_frames);
        mCpSelPane_book[field_0x026c]->alphaAnimeStart(0);
        mCpSelPane[field_0x026c]->getPanePtr()->setAnimation(mCpSelBck2);
        field_0x02b4[field_0x026c] = 99;
        mCpSelBck2->setFrame(field_0x02b4[field_0x026c]);
        mCpSelPane[field_0x026c]->getPanePtr()->animationTransform();
        mSelIcon2->setAlphaRate(0.0f);
    }
}

void dFile_select_c::copyDataToSelectMoveAnm() {
    bool iVar7 = true;
    bool iVar6 = true;
    bool bVar1 = true;

    if (field_0x026c != 0xff) {
        iVar7 = mCpSelPane_book[field_0x026c]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0xff, 0, 1);
        iVar6 = copySelectWakuAlpahAnm(field_0x026c);
        if (field_0x02b4[field_0x026c] != 109) {
            field_0x02b4[field_0x026c] += 2;
            if (field_0x02b4[field_0x026c] > 109) {
                field_0x02b4[field_0x026c] = 109;
            }
            mCpSelBck2->setFrame(field_0x02b4[field_0x026c]);
            mCpSelPane[field_0x026c]->getPanePtr()->animationTransform();
            bVar1 = false;
        }
    }

    bool iVar5 = true;
    bool bVar2 = true;
    if (field_0x026b != 0xff) {
        iVar5 = mCpSelPane_book[field_0x026b]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0, 0xff, 1);
        if (field_0x02b4[field_0x026b] != 99) {
            field_0x02b4[field_0x026b] -= 2;
            if (field_0x02b4[field_0x026b] < 99) {
                field_0x02b4[field_0x026b] = 99;
            }
            mCpSelBck->setFrame(field_0x02b4[field_0x026b]);
            mCpSelPane[field_0x026b]->getPanePtr()->animationTransform();
            bVar2 = false;
        }
    }

    if (iVar7 == true && iVar6 == true && bVar1 == true && iVar5 == true && bVar2 == true) {
        if (field_0x026c != 0xff) {
            mCpSelPane[field_0x026c]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }

        if (field_0x026b != 0xff) {
            mCpSelPane[field_0x026b]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            mCpSelPane_moyo[field_0x026b]->setAlpha(0xff);
            mCpSelPane_gold[field_0x026b]->setAlpha(0xff);
            mCpSelPane_gold2[field_0x026b]->setAlpha(0xff);

            Vec pos = mCpSelPane[field_0x026b]->getGlobalVtxCenter(true, 0);
            mSelIcon2->setPos(pos.x, pos.y, mCpSelPane[field_0x026b]->getPanePtr(), true);
            mSelIcon2->setAlphaRate(1.0f);
        }

        mDataSelProc = DATASELPROC_COPY_DATA_TO_SELECT;
    }
}

void dFile_select_c::copySelectWakuAlpahAnmInit(u8 i_idx, u8 param_2, u8 param_3, u8 param_4) {
    if (i_idx != 0xff) {
        mCpSelPane_moyo[i_idx]->alphaAnimeStart(0);
        mCpSelPane_gold[i_idx]->alphaAnimeStart(0);
        mCpSelPane_gold2[i_idx]->alphaAnimeStart(0);
        field_0x02e0[i_idx] = param_2;
        field_0x02e2[i_idx] = param_3;
        field_0x02e4[i_idx] = param_4;
    }
}

bool dFile_select_c::copySelectWakuAlpahAnm(u8 i_idx) {
    if (i_idx == 0xff) {
        return true;
    }

    bool rv = false;
    bool iVar2 = mCpSelPane_moyo[i_idx]->alphaAnime(field_0x02e4[i_idx], field_0x02e0[i_idx],
                                                   field_0x02e2[i_idx], 0);
    bool iVar3 = mCpSelPane_gold[i_idx]->alphaAnime(field_0x02e4[i_idx], field_0x02e0[i_idx],
                                                   field_0x02e2[i_idx], 0);
    bool iVar4 = mCpSelPane_gold2[i_idx]->alphaAnime(field_0x02e4[i_idx], field_0x02e0[i_idx],
                                                   field_0x02e2[i_idx], 0);
    if (iVar2 == true && iVar3 == true && iVar4 == true) {
        rv = true;
    }

    return rv;
}

u8 dFile_select_c::getCptoNum(u8 param_0) {
    u8 cptoNum;
    switch (mCpDataNum) {
    case 0:
        cptoNum = param_0 + 1;
        break;
    case 1:
        cptoNum = param_0 * 2;
        break;
    case 2:
        cptoNum = param_0;
        break;
    }

    return cptoNum;
}

void dFile_select_c::copyToSelBack() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isSelDataMove = selectDataMoveAnm();
    bool isMenuMove = menuMoveAnm();
    bool isSelWakuAlpha = selectWakuAlpahAnm(mSelectNum);
    bool isNameMove = nameMoveAnm();

    if (isHeaderTxtChange == true && isSelDataMove == true && isMenuMove == true &&
        isSelWakuAlpha == true && isNameMove == true)
    {
        for (int i = 0; i < 3; i++) {
            m3mSelPane[i]->getPanePtr()->setAnimation(m3mBck);
            if (i == mSelectMenuNum) {
                m3mBck->setFrame(MenuSelStartFrameTbl[i]);
            } else {
                m3mBck->setFrame(MenuSelEndFrameTbl[i]);
            }
            m3mSelPane[i]->getPanePtr()->animationTransform();
            m3mSelPane[i]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            ((J2DTextBox*)m3mSelTextPane[i]->getPanePtr())->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xff));
        }

        menuCursorShow();
        mCpSel.isShow = false;
        dCsr_mng_c::releaseObj(l_cpObj);

        mTouchNum = mSelectMenuNum;

        mDataSelProc = DATASELPROC_MENU_SELECT;
    }
}

void dFile_select_c::copyToSelPaneMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isYnMenuMove = yesnoMenuMoveAnm();
    if (isHeaderTxtChange == true && isYnMenuMove == true) {
        yesnoCursorShow();

        mTouchNum = field_0x0268;

        mDataSelProc = DATASELPROC_YES_NO_SELECT;
    }
}

void dFile_select_c::yesnoMenuMoveAnmInitSet(int param_1, int param_2) {
    if (!field_0x0108) {
        field_0x0268 = false;
        field_0x0269 = true;
    }

    // HD: new, the question that starts on "yes"
    if (param_1 == 1169) {
        field_0x0268 = 1;
        field_0x0269 = 0;
    }

    mTouchNum = field_0x0268;

    if (param_1 == 1139 || param_1 == 1169) {
        field_0x0281 = true;
        ((J2DTextBox*)mYnSelTxtPane[field_0x0268]->getPanePtr())->setWhite(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
        ((J2DTextBox*)mYnSelTxtPane[field_0x0269]->getPanePtr())->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xff));
    }

    if (param_1 == 1139 || param_1 == 1169) {
        // HD: the texts are set each time
        static u32 l_yesNoMsg[2] = {0x08, 0x07};
        static u32 l_yesNoMsg2[2] = {0x14C, 0x14B};
        u32* msg = l_yesNoMsg;
        if (param_1 == 1169) {
            msg = l_yesNoMsg2;
        }
        char textBuf[32];
        fopMsgM_messageGet(textBuf, msg[0]);
        ((J2DTextBox*)mYnSelTxtPane[0]->getPanePtr())->setString(textBuf);
        fopMsgM_messageGet(textBuf, msg[1]);
        ((J2DTextBox*)mYnSelTxtPane[1]->getPanePtr())->setString(textBuf);

        if (field_0x0268 != 0xff) {
            mYnSelPane_m[field_0x0268]->setAlpha(0);
            mYnSelPane_g[field_0x0268]->setAlpha(0);
            mYnSelPane_gr[field_0x0268]->setAlpha(0);
        }
        if (field_0x0269 != 0xff) {
            mYnSelPane_m[field_0x0269]->setAlpha(0);
            mYnSelPane_g[field_0x0269]->setAlpha(0);
            mYnSelPane_gr[field_0x0269]->setAlpha(0);
        }
    }

    mSelIcon->setAlphaRate(0.0f);
    mYnSelPane[0]->getPanePtr()->setAnimation(mYnSelBck3);
    mYnSelPane[1]->getPanePtr()->setAnimation(mYnSelBck3);
    field_0x0100 = param_1;
    field_0x0104 = param_2;
    mYnSelBck3->setFrame(field_0x0100);
    mYnSelPane[0]->getPanePtr()->animationTransform();
    mYnSelPane[1]->getPanePtr()->animationTransform();
}

bool dFile_select_c::yesnoMenuMoveAnm() {
    bool rv;
    if (field_0x0100 != field_0x0104) {
        if (field_0x0100 < field_0x0104) {
            field_0x0100 += 2;
            if (field_0x0100 > field_0x0104) {
                field_0x0100 = field_0x0104;
            }
        } else {
            field_0x0100 -= 2;
            if (field_0x0100 < field_0x0104) {
                field_0x0100 = field_0x0104;
            }
        }

        mYnSelBck3->setFrame(field_0x0100);
        mYnSelPane[0]->getPanePtr()->animationTransform();
        mYnSelPane[1]->getPanePtr()->animationTransform();
        rv = false;
    } else {
        mYnSelPane[0]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        mYnSelPane[1]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);

        if (field_0x0100 == 1149 || field_0x0100 == 1179) {
            field_0x0108 = true;
            if (field_0x0268 != 0xff) {
                mYnSelPane_m[field_0x0268]->setAlpha(0xff);
                mYnSelPane_g[field_0x0268]->setAlpha(0xff);
                mYnSelPane_gr[field_0x0268]->setAlpha(0xff);
            }
            field_0x0281 = false;
        } else {
            field_0x0108 = false;
            if (field_0x0268 != 0xff) {
                mYnSelPane_m[field_0x0268]->setAlpha(0);
                mYnSelPane_g[field_0x0268]->setAlpha(0);
                mYnSelPane_gr[field_0x0268]->setAlpha(0);
            }
        }
        rv = true;
    }

    return rv;
}

bool dFile_select_c::yesnoSelectMoveAnm() {
    bool rv = false;
    bool bVar1 = true;

    if (field_0x0269 != 0xff && field_0x00f8[field_0x0269] != YnSelStartFrameTbl[field_0x0269]) {
        if (field_0x00f8[field_0x0269] < YnSelStartFrameTbl[field_0x0269]) {
            field_0x00f8[field_0x0269] += 2;
            if (field_0x00f8[field_0x0269] > YnSelStartFrameTbl[field_0x0269]) {
                field_0x00f8[field_0x0269] = YnSelStartFrameTbl[field_0x0269];
            }
        } else {
            field_0x00f8[field_0x0269] -= 2;
            if (field_0x00f8[field_0x0269] < YnSelStartFrameTbl[field_0x0269]) {
                field_0x00f8[field_0x0269] = YnSelStartFrameTbl[field_0x0269];
            }
        }

        mYnSelBck->setFrame(field_0x00f8[field_0x0269]);
        mYnSelPane[field_0x0269]->getPanePtr()->animationTransform();
        bVar1 = false;
    }

    bool bVar2 = true;
    if (field_0x0268 != 0xff && field_0x00f8[field_0x0268] != YnSelEndFrameTbl[field_0x0268]) {
        if (field_0x00f8[field_0x0268] < YnSelEndFrameTbl[field_0x0268]) {
            field_0x00f8[field_0x0268] += 2;
            if (field_0x00f8[field_0x0268] > YnSelEndFrameTbl[field_0x0268]) {
                field_0x00f8[field_0x0268] = YnSelEndFrameTbl[field_0x0268];
            }
        } else {
            field_0x00f8[field_0x0268] -= 2;
            if (field_0x00f8[field_0x0268] < YnSelEndFrameTbl[field_0x0268]) {
                field_0x00f8[field_0x0268] = YnSelEndFrameTbl[field_0x0268];
            }
        }

        mYnSelBck2->setFrame(field_0x00f8[field_0x0268]);
        mYnSelPane[field_0x0268]->getPanePtr()->animationTransform();
        bVar2 = false;
    }

    if (bVar1 == true && bVar2 == true) {
        if (field_0x0269 != 0xff) {
            mYnSelPane[field_0x0269]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        if (field_0x0268 != 0xff) {
            mYnSelPane[field_0x0268]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
        }
        rv = true;
    }

    return rv;
}

void dFile_select_c::yesnoCursorShow() {
    if (field_0x0268 != 0xff) {
        ((J2DTextBox*)mYnSelTxtPane[field_0x0268]->getPanePtr())->setWhite(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
        mYnSelPane_m[field_0x0268]->setAlpha(0xff);
        mYnSelPane_g[field_0x0268]->setAlpha(0xff);
        mYnSelPane_gr[field_0x0268]->setAlpha(0xff);

        Vec pos = mYnSelPane[field_0x0268]->getGlobalVtxCenter(true, 0);
        mSelIcon->setPos(pos.x, pos.y, mYnSelPane[field_0x0268]->getPanePtr(), true);
        mSelIcon->setAlphaRate(1.0f);
        mSelIcon->setParam(0.96f, 0.84f, 0.06f, 0.5f, 0.5f);
    }
}

void dFile_select_c::YesNoSelect() {
    setAcceptTxt(0x40C);
    setBackTxt(0x3F9);
    stick->checkTrigger();

    int touchNum = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touchNum = getTouchYesNo(tag);
    } else if (l_csr->m_touch_pane == NULL) {
        mTouchNum = 0xFF;
    } else {
        touchNum = mTouchNum;
    }

    if (field_0x0268 != 0xFF &&
        (dMw_A_TRIGGER() || (mTouchNum == field_0x0268 && l_csr->isTouchEnd())))
    {
        dMeter2Info_set2DVibrationM();
        if (mCommand == 4) {
            gameStart();
        } else {
            yesNoSelectStart();
        }
    } else if (dMw_B_TRIGGER()) {
        if (mCommand == 4) {
            toNameSelect();
        } else {
            yesnoCancelAnmSet();
        }
    } else if (touchNum != 0xFF) {
        bool isMoved = field_0x0268 != touchNum;
        field_0x0269 = field_0x0268;
        field_0x0268 = touchNum;
        if (isMoved) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 1, 0);
            dMeter2Info_set2DVibration();
            yesnoSelectAnmSet();
            mDataSelProc = DATASELPROC_YES_NO_CURSOR_MOVE_ANM;
        }
    } else if (dHdPad_isMenuRight()) {
        if (field_0x0268 != 0) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            field_0x0269 = field_0x0268;
            field_0x0268 = 0;
            yesnoSelectAnmSet();
            mDataSelProc = DATASELPROC_YES_NO_CURSOR_MOVE_ANM;
        }
    } else if (dHdPad_isMenuLeft()) {
        if (field_0x0268 != 1) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            field_0x0269 = field_0x0268;
            field_0x0268 = 1;
            yesnoSelectAnmSet();
            mDataSelProc = DATASELPROC_YES_NO_CURSOR_MOVE_ANM;
        }
    }
}

void dFile_select_c::yesNoSelectStart() {
    if (field_0x0268 != 0) {
        mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        field_0x03b1 = 1;

        switch (mCommand) {
        case 1:
            yesnoMenuMoveAnmInitSet(1149, 1139);
            mMsgBasePane->alphaAnimeStart(0);
            break;
        case 3:
            // HD: the second question before a slot is erased
            mMsgBasePane->alphaAnimeStart(0);
            msgMoveAnmInitSet(2859, 2849);
            headerTxtSet(74, 0, 0);
            mpFileWarning->openInit();
            mDeleteEfPane[mSelectNum]->getPanePtr()->scale(1.0f, 1.0f);
            mDeleteEfPane[mSelectNum]->alphaAnimeStart(0);
            mDeleteEfPane[mSelectNum]->setAlpha(0);
            menuMoveAnmInitSet(809, 799);
            yesnoMenuMoveAnmInitSet(1149, 1139);
            mSelIcon->setAlphaRate(0.0f);
            mDtEffBtkFrame = 0;
            mCpDtEffBrkFrame = 0;
            field_0x0208 = 1;
            break;
        case 2:
            headerTxtSet(0x4a, 0, 0);
            mpFileWarning->openInit();
            mDeleteEfPane[mSelectNum]->getPanePtr()->scale(1.0f, 1.0f);
            mDeleteEfPane[mSelectNum]->alphaAnimeStart(0);
            mDeleteEfPane[mSelectNum]->setAlpha(0);
            yesnoMenuMoveAnmInitSet(1149, 1139);
            mSelIcon->setAlphaRate(0.0f);
            mDtEffBtkFrame = 0;
            mCpDtEffBrkFrame = 0;
            field_0x0208 = 1;
            break;
        case 0:
            headerTxtSet(0x46, 0, 0);
            mpFileWarning->openInit();
            mCopyEfPane[mSelectNum]->getPanePtr()->scale(1.0f, 1.0f);
            mCopyEfPane[mSelectNum]->alphaAnimeStart(0);
            mCopyEfPane[mSelectNum]->setAlpha(0);
            mCopyEfPane[mCpDataToNum]->getPanePtr()->scale(1.0f, 1.0f);
            mCopyEfPane[mCpDataToNum]->alphaAnimeStart(0);
            mCopyEfPane[mCpDataToNum]->setAlpha(0);
            yesnoMenuMoveAnmInitSet(1149, 1139);
            selectDataMoveAnmInitSet(SelCopyBackStartFrameTbl[mSelectNum], SelCopyBackEndFrameTbl[mSelectNum]);
            mSelIcon->setAlphaRate(0.0f);
            mSelIcon2->setAlphaRate(0.0f);
            selectWakuAlpahAnmInit(mCpDataToNum, 0, 0xff, g_fsHIO.select_box_appear_frames);
            copySelMoveAnmInitSet(0xd29, 0xd1f);
            mCpEffBtkFrame = 0;
            mCpDtEffBrkFrame = 0;
            field_0x0209 = 1;
            break;
        }
    
        modoruTxtDispAnmInit(0);
        ketteiTxtDispAnmInit(0);
        mDataSelProc = DATASELPROC_CMD_EXEC_PANE_MOVE0;
    } else {
        yesnoCancelAnmSet();
    }
}

void dFile_select_c::yesnoSelectAnmSet() {
    if (field_0x0269 != 0xff) {
        yesnoWakuAlpahAnmInit(field_0x0269, 0xff, 0, g_fsHIO.select_box_appear_frames);
        mYnSelPane[field_0x0269]->getPanePtr()->setAnimation(mYnSelBck);
        field_0x00f8[field_0x0269] = YnSelEndFrameTbl[field_0x0269];
        mYnSelBck->setFrame(YnSelEndFrameTbl[field_0x0269]);
        mYnSelPane[field_0x0269]->getPanePtr()->animationTransform();
        mSelIcon->setAlphaRate(0.0f);
    }

    if (field_0x0268 != 0xff) {
        mYnSelPane[field_0x0268]->getPanePtr()->setAnimation(mYnSelBck2);
        field_0x00f8[field_0x0268] = YnSelStartFrameTbl[field_0x0268];
        mYnSelBck2->setFrame(YnSelStartFrameTbl[field_0x0268]);
        mYnSelPane[field_0x0268]->getPanePtr()->animationTransform();
    }
}

void dFile_select_c::yesnoCancelAnmSet() {
    mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
    mSelIcon->setAlphaRate(0.0f);

    switch (mCommand) {
    case 0:
        headerTxtSet(68, 0, 0);
        yesnoMenuMoveAnmInitSet(1149, 1139);
        break;
    case 1:
        headerTxtSet(msgTbl[mSelectNum], 1, 0);
        menuMoveAnmInitSet(799, 809);
        yesnoMenuMoveAnmInitSet(1149, 1139);
        break;
    case 2:
        headerTxtSet(67, 1, 0);
        selectDataMoveAnmInitSet(SelOpenEndFrameTbl[mSelectNum], SelOpenStartFrameTbl[mSelectNum]);
        yesnoMenuMoveAnmInitSet(1149, 1139);
        break;
    case 3:
        mMsgBasePane->alphaAnimeStart(0);
        msgMoveAnmInitSet(2859, 2849);
        break;
    case 4:
        toNameSelect();
        break;
    }

    mDataSelProc = DATASELPROC_YES_NO_CANCEL_MOVE;
}

void dFile_select_c::YesNoCancelMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isYnMenuMove = yesnoMenuMoveAnm();
    bool isMove = true;
    bool isAlpha = true;

    switch (mCommand) {
    case 1:
        isMove = false;
        if (isYnMenuMove) {
            isMove = menuMoveAnm();
        }
        break;
    case 2:
        isMove = selectDataMoveAnm();
        break;
    case 3:
        isMove = msgMoveAnm();
        isAlpha = mMsgBasePane->alphaAnime(10, 0xff, 0, 1);
        break;
    }

    if (isHeaderTxtChange == true && isYnMenuMove == true && isMove == true && isAlpha == true) {
        switch (mCommand) {
        case 3:
            // HD: back to the first question
            yesnoCursorShow();
            mCommand = 1;
            mDataSelProc = DATASELPROC_YES_NO_SELECT;
            break;
        case 1:
            // HD: put the entries where they belong
            for (int i = 0; i < 3; i++) {
                J2DPane* pane = m3mSelPane[i]->getPanePtr();
                J2DTextBox* text = (J2DTextBox*)m3mSelTextPane[i]->getPanePtr();
                pane->setAnimation(m3mBck);
                if (mSelectMenuNum == i) {
                    m3mBck->setFrame(MenuSelStartFrameTbl[i]);
                    text->setWhite(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
                } else {
                    m3mBck->setFrame(MenuSelEndFrameTbl[i]);
                    text->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xff));
                }
                pane->animationTransform();
                pane->setAnimation((J2DAnmTransform*)NULL);
            }

            if (mSelectMenuNum != 0xff) {
                Vec vtxCenter;
                vtxCenter = m3mSelPane[mSelectMenuNum]->getGlobalVtxCenter(true, 0);
                mSelIcon->setPos(vtxCenter.x, vtxCenter.y,
                                 m3mSelPane[mSelectMenuNum]->getPanePtr(), true);
                mSelIcon->setAlphaRate(1.0f);
                mSelIcon->setParam(0.96f, 0.84f, 0.06f, 0.5f, 0.5f);
            }

            mTouchNum = mSelectMenuNum;
            mDataSelProc = DATASELPROC_MENU_SELECT;
            break;
        case 2:
            selFileCursorShow();

            mTouchNum = mSelectNum;

            mDataSelProc = DATASELPROC_DATA_SELECT;
            break;
        case 0:
            mSelIcon2->setAlphaRate(1.0f);

            mTouchNum = field_0x026b;

            mDataSelProc = DATASELPROC_COPY_DATA_TO_SELECT;
            break;
        }
    }
}

void dFile_select_c::yesNoCursorMoveAnm() {
    bool isYnSelMove = yesnoSelectMoveAnm();
    bool isYnWakuAlpha = yesnoWakuAlpahAnm(field_0x0269);
    if (isYnSelMove == true && isYnWakuAlpha == true) {
        yesnoCursorShow();
        mDataSelProc = DATASELPROC_YES_NO_SELECT;
    }
}

void dFile_select_c::CmdExecPaneMove0() {
    int isHeaderTxtChange = headerTxtChangeAnm();
    int isEffAlphaAnm = true;
    int isYnMoveAnm = true;
    int isMenuMove = true;
    int isSelDataMove = true;
    int isSelWakuAlpha = true;
    int isNameMove = true;

    switch (mCommand) {
    case 1: {
        // HD: the question moves out, the second one comes in
        int isMsgAlpha = mMsgBasePane->alphaAnime(10, 0, 0xff, 1);
        isYnMoveAnm = yesnoMenuMoveAnm();
        if (isMsgAlpha == false) {
            isMenuMove = false;
            if (isYnMoveAnm == true) {
                yesnoMenuMoveAnmInitSet(1139, 1149);
                msgMoveAnmInitSet(2849, 2859);
                msgTxtSet(0x147);
            }
        } else {
            isMenuMove = msgMoveAnm();
        }
        break;
    }
    case 3:
        isEffAlphaAnm = mDeleteEfPane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0, 0xff, 0);
        isYnMoveAnm = yesnoMenuMoveAnm();
        isMenuMove = menuMoveAnm();
        isSelWakuAlpha = mMsgBasePane->alphaAnime(10, 0xff, 0, 1);
        isNameMove = msgMoveAnm();
        break;
    case 2:
        isEffAlphaAnm = mDeleteEfPane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0, 0xff, 0);
        isMenuMove = yesnoMenuMoveAnm();
        break;
    case 0:
        isEffAlphaAnm = mCopyEfPane[mCpDataToNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0, 0xff, 0);
        isYnMoveAnm = mCopyEfPane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0, 0xff, 0);
        if (field_0x0108) {
            isMenuMove = yesnoMenuMoveAnm();
        }
        isSelWakuAlpha = selectWakuAlpahAnm(mCpDataToNum);
        isNameMove = nameMoveAnm();
        isSelDataMove = selectDataMoveAnm();
        break;
    }

    BOOL isModoruTxtDisp = modoruTxtDispAnm();
    BOOL isKetteiTxtDisp = ketteiTxtDispAnm();
    BOOL warningStatus = mpFileWarning->getStatus();
    if (isHeaderTxtChange == true && isEffAlphaAnm == true && isYnMoveAnm == true && isMenuMove == true &&
        isSelDataMove == true && isSelWakuAlpha == true && isNameMove == true && isModoruTxtDisp == true &&
        isKetteiTxtDisp == true && warningStatus == true)
    {
        if (mCommand == 1) {
            // HD: "really?"
            mCommand = 3;
            yesnoCursorShow();
            mDataSelProc = DATASELPROC_YES_NO_SELECT;
            mTouchNum = field_0x0268;
        } else if (mCommand == 0) {
            mCpSel.isShow = false;
            dCsr_mng_c::releaseObj(l_cpObj);
            mDataSelProc = DATASELPROC_COMMAND_EXEC;
        } else {
            mDataSelProc = DATASELPROC_COMMAND_EXEC;
        }
    }
}

void dFile_select_c::CommandExec() {
    switch (mCommand) {
    case 2:
    case 3:
        mDoAud_seStartLevel(Z2SE_SY_FILE_DELETE_LEVEL, NULL, 0, 0);
        mDoMemCd_erase(mSelectNum);
        setInitSaveData();
        mDataSelProc = DATASELPROC_DATA_ERASE_WAIT;
        mWaitTimer = g_fsHIO.card_wait_frames;
        break;
    case 0:
        mDoAud_seStartLevel(Z2SE_SY_FILE_COPY_LEVEL, NULL, 0, 0);
        mDoMemCd_copy(mCpDataNum, mCpDataToNum);
        mDataSelProc = DATASELPROC_DATA_COPY_WAIT;
        mWaitTimer = g_fsHIO.card_wait_frames;
        break;
    }
}

void dFile_select_c::DataEraseWait() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    }
    mDoAud_seStartLevel(Z2SE_SY_FILE_DELETE_LEVEL, NULL, 0, 0);

    field_0x03b4 = mDoMemCd_SaveSyncNAND();

    if (field_0x03b4 != 0) {
        mDataSelProc = DATASELPROC_DATA_ERASE_WAIT2;
    }
}

void dFile_select_c::DataEraseWait2() {
    if (mWaitTimer != 0) {
        mDoAud_seStartLevel(Z2SE_SY_FILE_DELETE_LEVEL, NULL, 0, 0);
        mWaitTimer--;
    } else if (field_0x03b4 == 2) {
        mDoAud_seStart(Z2SE_SY_FILE_ERROR, NULL, 0, 0);
        headerTxtSet(76, 0, 0);
        mpFileWarning->closeInit();
        modoruTxtDispAnmInit(1);
        ketteiTxtDispAnmInit(1);
        mDeleteEfPane[mSelectNum]->alphaAnimeStart(0);
        mDataSelProc = DATASELPROC_ERROR_MSG_PANE_MOVE;
    } else if (field_0x03b4 == 1) {
        mDoAud_seStart(Z2SE_SY_FILE_DELETE_OK, NULL, 0, 0);
        field_0x03b1 = 0;
        mDeleteEfPane[mSelectNum]->alphaAnimeStart(0);
        mFileInfoNoDatBasePane[mSelectNum]->alphaAnimeStart(0);
        mFileInfoDatBasePane[mSelectNum]->alphaAnimeStart(0);
        mDataSelProc = DATASELPROC_ERASE_PANE_MOVE_OK;
    }
}

void dFile_select_c::ErasePaneMoveOk() {
    int iVar1 = mDeleteEfPane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);

    int iVar2;
    if (mIsNoData[mSelectNum]) {
        iVar2 = mFileInfoNoDatBasePane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
    } else {
        iVar2 = mFileInfoDatBasePane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
    }

    if (iVar1 == 1 && iVar2 == 1) {
        field_0x0208 = 0;
        setSaveData(mSelectNum);
        makeRecInfo(mSelectNum);
        headerTxtSet(0x4b, 0, 0);
        mpFileWarning->closeInit();
        mFileInfoNoDatBasePane[mSelectNum]->alphaAnimeStart(0);
        selectWakuAlpahAnmInit(mSelectNum, 0, 0xff, g_fsHIO.char_switch_frames);
        mDataSelProc = DATASELPROC_ERASE_PANE_MOVE_OK2;
    }
}

void dFile_select_c::ErasePaneMoveOk2() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool iVar2 = mFileInfoNoDatBasePane[mSelectNum]->alphaAnime(g_fsHIO.char_switch_frames, 0, 0xff, 0);
    bool wakuAnm = selectWakuAlpahAnm(mSelectNum);
    u32 warningStatus = mpFileWarning->getStatus();

    if (isHeaderTxtChange == true && iVar2 == true && wakuAnm == true && warningStatus == true) {
        mWaitTimer = g_fsHIO.field_0x000a;
        mSelectMenuNum = 0;
        mDataSelProc = DATASELPROC_ERASE_END_BACK_SELECT_WAIT;
    }
}

void dFile_select_c::eraseEndBackSelectWait() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    } else if (mWaitTimer == 0) {
        selectDataMoveAnmInitSet(SelOpenEndFrameTbl[mSelectNum], SelOpenStartFrameTbl[mSelectNum]);
        headerTxtSet(67, 1, 0);
        ketteiTxtDispAnmInit(1);
        mDataSelProc = DATASELPROC_ERASE_END_BACK_SELECT;
    }
}

void dFile_select_c::eraseEndBackSelect() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isSelDataMove = selectDataMoveAnm();
    bool isKetteiTxtDisp = ketteiTxtDispAnm();

    if (isHeaderTxtChange == true && isSelDataMove == true && isKetteiTxtDisp == true) {
        selFileCursorShow();
        mpFileSelect3d->drawOff();

        mTouchNum = mSelectNum;

        mDataSelProc = DATASELPROC_DATA_SELECT;
    }
}

void dFile_select_c::DataCopyWait() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    }

    mDoAud_seStartLevel(Z2SE_SY_FILE_COPY_LEVEL, NULL, 0, 0);

    field_0x03b4 = mDoMemCd_SaveSyncNAND();

    if (field_0x03b4 != 0) {
        mDataSelProc = DATASELPROC_DATA_COPY_WAIT2;
    }
}

void dFile_select_c::DataCopyWait2() {
    if (mWaitTimer != 0) {
        mDoAud_seStartLevel(Z2SE_SY_FILE_COPY_LEVEL, NULL, 0, 0);
        mWaitTimer--;
    } else {
        if (field_0x03b4 == 2) {
            mDoAud_seStart(Z2SE_SY_FILE_ERROR, NULL, 0, 0);
            headerTxtSet(0x48, 0, 0);
            mpFileWarning->closeInit();
            modoruTxtDispAnmInit(1);
            ketteiTxtDispAnmInit(1);
            mDataSelProc = DATASELPROC_ERROR_MSG_PANE_MOVE;
        } else if (field_0x03b4 == 1) {
            mDoAud_seStart(Z2SE_SY_FILE_COPY_OK, NULL, 0, 0);
            field_0x03b1 = 0;
            mCopyEfPane[mSelectNum]->alphaAnimeStart(0);
            mCopyEfPane[mCpDataToNum]->alphaAnimeStart(0);
            mFileInfoNoDatBasePane[mCpDataToNum]->alphaAnimeStart(0);
            mFileInfoDatBasePane[mCpDataToNum]->alphaAnimeStart(0);
            mDataSelProc = DATASELPROC_COPY_PANE_MOVE_OK;
        }
    }
}

void dFile_select_c::copyPaneMoveOk() {
    bool iVar1 = mCopyEfPane[mCpDataToNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
    bool iVar2 = mCopyEfPane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);

    bool iVar3;
    if (mIsNoData[mCpDataToNum] || mIsDataNew[mCpDataToNum] != 0) {
        iVar3 = mFileInfoNoDatBasePane[mCpDataToNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
    } else {
        iVar3 = mFileInfoDatBasePane[mCpDataToNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
    }

    if (iVar1 == true && iVar2 == true && iVar3 == true) {
        field_0x0209 = 0;
        headerTxtSet(71, 0, 0);
        mpFileWarning->closeInit();
        mFileInfo[mCpDataToNum]->setSaveData(mFileInfo[mCpDataNum]->getSaveData(), true, mCpDataToNum);
        mIsNoData[mCpDataToNum] = false;
        mIsDataNew[mCpDataToNum] = false;
        mFileInfoNoDatBasePane[mCpDataToNum]->alphaAnimeStart(0);
        mFileInfoDatBasePane[mCpDataToNum]->alphaAnimeStart(0);
        mDataSelProc = DATASELPROC_COPY_PANE_MOVE_OK2;
    }
}

void dFile_select_c::copyPaneMoveOk2() {
    bool isHeaderTxtChange = headerTxtChangeAnm();

    bool iVar2;
    if (mIsNoData[mCpDataToNum] || mIsDataNew[mCpDataToNum] != 0) {
        iVar2 = mFileInfoNoDatBasePane[mCpDataToNum]->alphaAnime(g_fsHIO.char_switch_frames, 0, 0xff, 0);
    } else {
        iVar2 = mFileInfoDatBasePane[mCpDataToNum]->alphaAnime(g_fsHIO.char_switch_frames, 0, 0xff, 0);
    }

    u32 iVar3 = mpFileWarning->getStatus();
    if (isHeaderTxtChange == true && iVar2 == true && iVar3 == true) {
        mWaitTimer = g_fsHIO.field_0x000a;
        mDataSelProc = DATASELPROC_BACK_DAT_SEL_WAIT;
    }
}

void dFile_select_c::ErrorMsgPaneMove() {
    int isHeaderTxtChange = headerTxtChangeAnm();
    int unaff_r30;
    int unaff_r29;

    switch (mCommand) {
    case 1:
    case 2:
        unaff_r30 = mDeleteEfPane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
        unaff_r29 = 1;
        break;

    case 0:
        unaff_r30 = mCopyEfPane[mCpDataToNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
        unaff_r29 = mCopyEfPane[mSelectNum]->alphaAnime(g_fsHIO.copy_erase_frames, 0xff, 0, 0);
        break;
    }

    int isModoruTxtDisp = modoruTxtDispAnm();
    int isKetteiTxtDisp = ketteiTxtDispAnm();
    BOOL warningStatus = mpFileWarning->getStatus();

    if (isHeaderTxtChange == true && unaff_r30 == true && unaff_r29 == true && isModoruTxtDisp == true &&
        isKetteiTxtDisp == true && warningStatus == true)
    {
        field_0x0208 = 0;
        field_0x0209 = 0;
        field_0x03b1 = 0;
        mWaitTimer = g_fsHIO.field_0x000a;
        mDataSelProc = DATASELPROC_BACK_DAT_SEL_WAIT2;
    }
}

void dFile_select_c::backDatSelPaneMove() {
    int isHeaderTxtChange = headerTxtChangeAnm();
    int isMenuMove = menuMoveAnm();
    int isSelDataMove = selectDataMoveAnm();
    int isWaku1Alpha = selectWakuAlpahAnm(mSelectNum);
    int isWaku2Alpha = selectWakuAlpahAnm(mCpDataToNum);
    int isModoruTxtAnm = modoruTxtDispAnm();
    int isKetteiTxtDisp = ketteiTxtDispAnm();

    if (isHeaderTxtChange == true && isMenuMove == true && isSelDataMove == true && isWaku1Alpha == true &&
        isWaku2Alpha == true && isModoruTxtAnm == true && isKetteiTxtDisp == true)
    {
        // HD: all entries
        for (int i = 0; i < 3; i++) {
            m3mSelPane[i]->getPanePtr()->setAnimation(m3mBck);
            if (i == mSelectMenuNum) {
                m3mBck->setFrame(MenuSelStartFrameTbl[i]);
            } else {
                m3mBck->setFrame(MenuSelEndFrameTbl[i]);
            }
            m3mSelPane[i]->getPanePtr()->animationTransform();
            m3mSelPane[i]->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
            ((J2DTextBox*)m3mSelTextPane[i]->getPanePtr())->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xff));
        }

        menuCursorShow();

        mTouchNum = mSelectMenuNum;

        mDataSelProc = DATASELPROC_MENU_SELECT;
    }
}

void dFile_select_c::backDatSelWait() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    } else if (mWaitTimer == 0) {
        headerTxtSet(msgTbl[mSelectNum], 1, 0);
        selectWakuAlpahAnmInit(mCpDataToNum, 0xff, 0, g_fsHIO.select_box_appear_frames);
        selectWakuAlpahAnmInit(mSelectNum, 0xff, 0, g_fsHIO.select_box_appear_frames);
        menuMoveAnmInitSet(799, 809);
        selectDataMoveAnmInitSet(SelOpenStartFrameTbl[mSelectNum], SelOpenEndFrameTbl[mSelectNum]);
        modoruTxtDispAnmInit(1);
        ketteiTxtDispAnmInit(1);
        mDataSelProc = DATASELPROC_BACK_DAT_SEL_PANE_MOVE;
    }
}

void dFile_select_c::backDatSelWait2() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    }

    if (cAPICPad_ANY_BUTTON(0) != 0 || mWaitTimer == 0) {
        mDataSelProc = DATASELPROC_MEMCARD_CHECK_MAIN;
        mCardCheckProc = MEMCARDCHECKPROC_STAT_CHECK;
    }
}

void dFile_select_c::nextModeWait() {
    bool isYnMenuMove = yesnoMenuMoveAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();
    bool isKetteiTxtDisp = ketteiTxtDispAnm();
    bool isMsgMove = msgMoveAnm();

    if (isYnMenuMove == true && isModoruTxtDisp == true && isKetteiTxtDisp == true && isMsgMove == true) {
        mIsSelectEnd = true;
    }
}

void dFile_select_c::screenSet() {
    static u64 l_tagName0[4] = {MULTI_CHAR('w_sel_00'), MULTI_CHAR('w_sel_01'), MULTI_CHAR('w_sel_02'), MULTI_CHAR('w_sel_03')};
    static u64 l_tagName3[4] = {MULTI_CHAR('w_moyo00'), MULTI_CHAR('w_moyo01'), MULTI_CHAR('w_moyo02'), MULTI_CHAR('w_moyo02')};
    static u64 l_tagName4[4] = {MULTI_CHAR('w_gold00'), MULTI_CHAR('w_gold01'), MULTI_CHAR('w_gold02'), MULTI_CHAR('w_gold02')};
    static u64 l_tagName5[4] = {MULTI_CHAR('w_go2_00'), MULTI_CHAR('w_go2_01'), MULTI_CHAR('w_go2_02'), MULTI_CHAR('w_go2_02')};
    static u64 l_tagName12[4] = {MULTI_CHAR('w_bk_l00'), MULTI_CHAR('w_bk_l01'), MULTI_CHAR('w_bk_l02'), MULTI_CHAR('w_bk_l02')};
    static u64 l_nouseTag[15] = {MULTI_CHAR('w_mcheck'), MULTI_CHAR('w_tabi1'),  MULTI_CHAR('w_tabi2'),  MULTI_CHAR('w_tabi3'), MULTI_CHAR('w_doko_c'),
                                 MULTI_CHAR('w_uwa_c'),  MULTI_CHAR('w_cp_chu'), MULTI_CHAR('w_cpsita'), MULTI_CHAR('w_cp_x'),  'w_de',
                                 MULTI_CHAR('w_de_chu'), MULTI_CHAR('w_desita'), MULTI_CHAR('w_de_x'),   MULTI_CHAR('w_name'),  MULTI_CHAR('w_h_name')};

    static u64 l_tagName21[2] = {MULTI_CHAR('w_tabi_s'), MULTI_CHAR('w_tabi_x')};
    static u64 l_tagName21U[2] = {MULTI_CHAR('t_for'), MULTI_CHAR('t_for1')};

    static u64 l_tagName18[3] = {MULTI_CHAR('w_de_ef0'), MULTI_CHAR('w_de_ef1'), MULTI_CHAR('w_de_ef2')};
    static u64 l_tagName19[3] = {MULTI_CHAR('w_cp_ef0'), MULTI_CHAR('w_cp_ef1'), MULTI_CHAR('w_cp_ef2')};

    static u64 l_tagName20[2] = {MULTI_CHAR('w_er_msg'), MULTI_CHAR('w_er_msR')};
    static u64 l_tagName20U[2] = {MULTI_CHAR('er_for0'), MULTI_CHAR('er_for1')};

    static u64 l_tagName131[3] = {MULTI_CHAR('N_sel_00'), MULTI_CHAR('N_sel_01'), MULTI_CHAR('N_sel_02')};

    fileSel.Scr = new J2DScreen();
    JUT_ASSERT(4917, fileSel.Scr != NULL);
    fileSel.Scr->setPriority("zelda_file_select.blo", 0x1100000, mpArchive);
    dPaneClass_showNullPane(fileSel.Scr);

    l_baseCsr = new dComIfG_inf_c::baseCsr_c(1, "LEGACY_cursor");
    l_baseCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_baseCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_csr);
    l_selObj = new dCsr_mng_c::bloObj_c();
    l_selObj->create(fileSel.Scr, 2, 0, 0);
    dCsr_mng_c::entryObj(l_selObj);

    void* bck = JKRGetNameResource("zelda_file_select.bck", mpArchive);
    mBaseMoveAnm = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x0088 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mBaseMoveAnm3 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x0090 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x0094 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x0098 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    field_0x009c = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mBaseMoveAnm->searchUpdateMaterialID(fileSel.Scr);
    field_0x0088->searchUpdateMaterialID(fileSel.Scr);
    mBaseMoveAnm3->searchUpdateMaterialID(fileSel.Scr);
    field_0x0090->searchUpdateMaterialID(fileSel.Scr);
    field_0x009c->searchUpdateMaterialID(fileSel.Scr);

    mBaseMovePane = new CPaneMgr(fileSel.Scr, MULTI_CHAR('w_move_n'), 0, NULL);
    mBaseSubPane = fileSel.Scr->search(MULTI_CHAR('w_sub_n'));

    for (int i = 0; i < 4; i++) {
        mSelFilePanes[i] = new CPaneMgr(fileSel.Scr, l_tagName0[i], 1, NULL);
    }

    fileSel.Scr->search(MULTI_CHAR('GC_btn_n'))->hide();
    mBbtnPane = new CPaneMgrAlpha(fileSel.Scr, MULTI_CHAR('w_n_b'), 2, NULL);
    mAbtnPane = new CPaneMgrAlpha(fileSel.Scr, MULTI_CHAR('w_n_ab_n'), 2, NULL);

    // HD: the texts for Japanese have panes of their own
    if (dComIfGp_getLanguage() != 0) {
        mModoruTxtPane = new CPaneMgrAlpha(fileSel.Scr, MULTI_CHAR('f_modo'), 2, NULL);
        mKetteiTxtPane = new CPaneMgrAlpha(fileSel.Scr, MULTI_CHAR('f_kete'), 2, NULL);
        fileSel.Scr->search(MULTI_CHAR('w_modo'))->hide();
        fileSel.Scr->search(MULTI_CHAR('w_kete'))->hide();
    } else {
        mModoruTxtPane = new CPaneMgrAlpha(fileSel.Scr, MULTI_CHAR('w_modo'), 2, NULL);
        mKetteiTxtPane = new CPaneMgrAlpha(fileSel.Scr, MULTI_CHAR('w_kete'), 2, NULL);
        fileSel.Scr->search(MULTI_CHAR('f_modo'))->hide();
        fileSel.Scr->search(MULTI_CHAR('f_kete'))->hide();
    }

    ((J2DTextBox*)mModoruTxtPane->getPanePtr())->setFont(fileSel.font[0]);
    ((J2DTextBox*)mKetteiTxtPane->getPanePtr())->setFont(fileSel.font[0]);
    ((J2DTextBox*)mModoruTxtPane->getPanePtr())->setString(32, "");

    mModoruStringPtr = ((J2DTextBox*)mModoruTxtPane->getPanePtr())->getStringPtr();
    fopMsgM_messageGet(mModoruStringPtr, 0x54);
    field_0x024c = 0;

    char ketteiTxtBuf[32];
    fopMsgM_messageGet(ketteiTxtBuf, 0x55);
    ((J2DTextBox*)mKetteiTxtPane->getPanePtr())->setString(ketteiTxtBuf);

    void* bpk = JKRGetNameResource("zelda_file_select.bpk", mpArchive);
    JUT_ASSERT(4994, bpk != NULL);
    mFileSelBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(bpk);
    mFileSelBpk->searchUpdateMaterialID(fileSel.Scr);
    mSelFileBpkFrame = 0;

    void* btk = JKRGetNameResource("zelda_file_select_05.btk", mpArchive);
    JUT_ASSERT(5004, btk != NULL);
    mFileSel05Btk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mFileSel05Btk->searchUpdateMaterialID(fileSel.Scr);
    mSelFileBtk05Frame = 0;

    for (int i = 0; i < 4; i++) {
        mSelFileMoyoPane[i] = new CPaneMgr(fileSel.Scr, l_tagName3[i], 0, NULL);
        mSelFileGoldPane[i] = new CPaneMgr(fileSel.Scr, l_tagName4[i], 0, NULL);
        mSelFileGold2Pane[i] = new CPaneMgr(fileSel.Scr, l_tagName5[i], 0, NULL);
        mSelFileMoyoPane[i]->getPanePtr()->setAnimation(mFileSelBpk);
        mSelFileGoldPane[i]->getPanePtr()->setAnimation(mFileSelBpk);
        mSelFileGold2Pane[i]->getPanePtr()->setAnimation(mFileSelBpk);
        mSelFileGoldPane[i]->getPanePtr()->setAnimation(mFileSel05Btk);
        mSelFileGold2Pane[i]->getPanePtr()->setAnimation(mFileSel05Btk);
    }

    mSelFileBookBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(bpk);
    mSelFileBookBpk->searchUpdateMaterialID(fileSel.Scr);

    btk = JKRGetNameResource("zelda_file_select.btk", mpArchive);
    JUT_ASSERT(5039, btk != NULL);
    mSelFileBookBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mSelFileBookBtk->searchUpdateMaterialID(fileSel.Scr);

    void* brk = JKRGetNameResource("zelda_file_select.brk", mpArchive);
    JUT_ASSERT(5048, brk != NULL);
    mSelFileBookBrk = (J2DAnmTevRegKey*)J2DAnmLoaderDataBase::load(brk);
    mCpDtEffBrk = (J2DAnmTevRegKey*)J2DAnmLoaderDataBase::load(brk);
    mSelFileBookBrk->searchUpdateMaterialID(fileSel.Scr);
    mCpDtEffBrk->searchUpdateMaterialID(fileSel.Scr);

    mSelFileBookBpkFrame = 0;
    mSelFileBookBtkFrame = 0;
    mSelFileBookBrkFrame = 0;
    for (int i = 0; i < 4; i++) {
        mSelFilePane_Book_l[i] = new CPaneMgr(fileSel.Scr, l_tagName12[i], 0, NULL);
        mSelFilePane_Book_l[i]->getPanePtr()->setAnimation(mSelFileBookBpk);
        mSelFilePane_Book_l[i]->getPanePtr()->setAnimation(mSelFileBookBtk);
        mSelFilePane_Book_l[i]->getPanePtr()->setAnimation(mSelFileBookBrk);
    }

    for (int i = 0; i < 15; i++) {
        fileSel.Scr->search(l_nouseTag[i])->hide();
    }

    u64* headerTag;
    if (dComIfGp_getLanguage() != 0) {
        headerTag = l_tagName21U;
        fileSel.Scr->search(MULTI_CHAR('w_tabi_s'))->hide();
        fileSel.Scr->search(MULTI_CHAR('w_tabi_x'))->hide();
        fileSel.Scr->search(MULTI_CHAR('w_mgn1'))->hide();
        fileSel.Scr->search(MULTI_CHAR('w_mgn2'))->hide();
    } else {
        headerTag = l_tagName21;
        fileSel.Scr->search(MULTI_CHAR('t_for'))->hide();
        fileSel.Scr->search(MULTI_CHAR('t_for1'))->hide();
    }

    for (int i = 0; i < 2; i++) {
        mHeaderTxtPane[i] = new CPaneMgrAlpha(fileSel.Scr, headerTag[i], 0, NULL);
        J2DTextBox* textBox = (J2DTextBox*)mHeaderTxtPane[i]->getPanePtr();
        textBox->setFont(fileSel.font[0]);
        textBox->setString(512, "");
        if (dComIfGp_getLanguage() != 0) {
            textBox->setFontSize(24.0f, 24.0f);
            textBox->setLineSpace(20.0f);
            textBox->setCharSpace(0.0f);
        } else {
            textBox->setFontSize(21.0f, 21.0f);
            textBox->setLineSpace(22.0f);
            textBox->setCharSpace(2.0f);
        }
        mHeaderStringPtr[i] = textBox->getStringPtr();
    }

    mHeaderTxtPane[0]->setAlpha(0xff);
    mHeaderTxtPane[1]->setAlpha(0);
    mHeaderTxtDispIdx = 0;

    bpk = JKRGetNameResource("zelda_file_select_02.btk", mpArchive);
    JUT_ASSERT(5124, bpk != NULL);
    mCpEffBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(bpk);
    mCpEffBtk->searchUpdateMaterialID(fileSel.Scr);

    bpk = JKRGetNameResource("zelda_file_select_03.btk", mpArchive);
    JUT_ASSERT(5133, bpk != NULL);
    mDtEffBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(bpk);
    mDtEffBtk->searchUpdateMaterialID(fileSel.Scr);

    mDtEffBtkFrame = 0;
    mCpEffBtkFrame = 0;
    mCpDtEffBrkFrame = 0;
    for (int i = 0; i < 3; i++) {
        mDeleteEfPane[i] = new CPaneMgrAlpha(fileSel.Scr, l_tagName18[i], 0, NULL);
        mCopyEfPane[i] = new CPaneMgrAlpha(fileSel.Scr, l_tagName19[i], 0, NULL);
        mDeleteEfPane[i]->getPanePtr()->setAnimation(mDtEffBtk);
        mDeleteEfPane[i]->getPanePtr()->setAnimation(mCpDtEffBrk);
        mCopyEfPane[i]->getPanePtr()->setAnimation(mCpEffBtk);
        mCopyEfPane[i]->getPanePtr()->setAnimation(mCpDtEffBrk);
    }

    field_0x0208 = 0;
    field_0x0209 = 0;
    mErrorMsgPane = fileSel.Scr->search(MULTI_CHAR('w_er_n'));

    u64* errorTag;
    if (dComIfGp_getLanguage() != 0) {
        errorTag = l_tagName20U;
        fileSel.Scr->search(MULTI_CHAR('w_er_msg'))->hide();
        fileSel.Scr->search(MULTI_CHAR('w_er_msR'))->hide();
        fileSel.Scr->search(MULTI_CHAR('w_er_msE'))->hide();
    } else {
        errorTag = l_tagName20;
        fileSel.Scr->search(MULTI_CHAR('er_for0'))->hide();
        fileSel.Scr->search(MULTI_CHAR('er_for1'))->hide();
        fileSel.Scr->search(MULTI_CHAR('w_er_msE'))->hide();
    }

    for (int i = 0; i < 2; i++) {
        mErrorMsgTxtPane[i] = new CPaneMgrAlpha(fileSel.Scr, errorTag[i], 0, NULL);
        ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setFont(fileSel.font[0]);
        ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setString(512, "");
        if (dComIfGp_getLanguage() != 0) {
            mErrorMsgTxtPane[i]->getPanePtr()->resize(440.0f, 198.0f);
            ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setFontSize(21.0f, 21.0f);
            ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setLineSpace(21.0f);
            ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setCharSpace(1.0f);
        } else {
            ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setFontSize(21.0f, 21.0f);
            ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setLineSpace(22.0f);
            ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->setCharSpace(2.0f);
        }
        mErrorMsgStringPtr[i] = ((J2DTextBox*)mErrorMsgTxtPane[i]->getPanePtr())->getStringPtr();
        mErrorMsgTxtPane[i]->show();
    }

    mErrorTxtDispIdx = 0;
    mErrorMsgTxtPane[mErrorTxtDispIdx]->setAlpha(0xff);
    mErrorMsgTxtPane[mErrorTxtDispIdx ^ 1]->setAlpha(0);

    // HD: new, a text next to the button
    if (dComIfGp_getLanguage() != 0) {
        fileSel.Scr->search(MULTI_CHAR('w_kete1'))->hide();
        mGuideTxtPane = new CPaneMgr(fileSel.Scr->search(MULTI_CHAR('f_kete1')), 0, NULL);
    } else {
        fileSel.Scr->search(MULTI_CHAR('f_kete1'))->hide();
        mGuideTxtPane = new CPaneMgr(fileSel.Scr->search(MULTI_CHAR('w_kete1')), 0, NULL);
    }
    char guideTxtBuf[512];
    fopMsgM_messageGet(guideTxtBuf, 0x148);
    ((J2DTextBox*)mGuideTxtPane->getPanePtr())->setFont(mDoExt_getMesgFont());
    ((J2DTextBox*)mGuideTxtPane->getPanePtr())->setString(guideTxtBuf);

    mSelIcon = new dSelect_cursor_c(0, 1.0f, NULL);
    JUT_ASSERT(5209, mSelIcon != NULL);
    mSelIcon->setParam(0.96f, 0.94f, 0.03f, 0.7f, 0.7f);
    Vec vtxCenter;
    vtxCenter = mSelFilePanes[mSelectNum]->getGlobalVtxCenter(true, 0);
    mSelIcon->setPos(vtxCenter.x, vtxCenter.y, mSelFilePanes[mSelectNum]->getPanePtr(), true);
    mSelIcon->setAlphaRate(0.0f);

    J2DPane* basePane = fileSel.Scr->search(MULTI_CHAR('Nm_02'));
    basePane->setAnimation(mBaseMoveAnm);

    setWakuAnm();

    field_0x00a0 = 1;
    mBaseMoveAnm->setFrame(field_0x00a0);

    basePane->animationTransform();
    basePane->setAnimation((J2DAnmTransform*)NULL);

    mHeaderTxtPane[0]->getPanePtr()->scale(1.0f, 1.0f);
    mHeaderTxtPane[1]->getPanePtr()->scale(1.0f, 1.0f);

    J2DPane* selChildPanes[3];
    for (int i = 0; i < 3; i++) {
        selChildPanes[i] = new J2DPane(l_tagName13[i], JGeometry::TBox2<f32>(238.0f, 43.0f, 712.0f, 130.0f));
        selChildPanes[i]->setUserInfo('n_43');
        mSelFilePanes[i]->getPanePtr()->insertChild(fileSel.Scr->search(l_tagName131[i]),
                                                   selChildPanes[i]);
    }

    for (int i = 0; i < 3; i++) {
        mFileInfo[i] = new dFile_info_c(mpArchive, 0);
        mFileInfo[i]->setBasePane(selChildPanes[i]);
        mFileInfoDatBasePane[i] = mFileInfo[i]->getDatBase();
        mFileInfoNoDatBasePane[i] = mFileInfo[i]->getNoDatBase();
    }

    mNameBasePane = fileSel.Scr->search(MULTI_CHAR('name_n'));
    mpName = new dName_c(mNameBasePane);
    field_0x0128 = false;
    mpFileWarning = new dFile_warning_c(mpArchive, 0);
    mSelDt.mpPane = fileSel.Scr->search(MULTI_CHAR('w_moyo03'));

}

void dFile_select_c::screenSetCopySel() {
    static u64 l_tagName000[2] = {MULTI_CHAR('w_sel_01'), MULTI_CHAR('w_sel_02')};
    static u64 l_tagName001[2] = {MULTI_CHAR('w_moyo01'), MULTI_CHAR('w_moyo02')};
    static u64 l_tagName002[2] = {MULTI_CHAR('w_gold01'), MULTI_CHAR('w_gold02')};
    static u64 l_tagName003[2] = {MULTI_CHAR('w_go2_01'), MULTI_CHAR('w_go2_02')};
    static u64 l_tagName004[2] = {MULTI_CHAR('w_bk_l01'), MULTI_CHAR('w_bk_l02')};
    static u64 l_tagName005[2] = {MULTI_CHAR('w_cp_ef1'), MULTI_CHAR('w_cp_ef2')};

    mCpSel.Scr = new J2DScreen();

    JUT_ASSERT(5286, mCpSel.Scr != NULL);
    mCpSel.Scr->setPriority("zelda_file_select_copy_select.blo", 0x1100000, mpArchive);
    dPaneClass_showNullPane(mCpSel.Scr);

    l_cpObj = new dCsr_mng_c::bloObj_c();
    l_cpObj->create(mCpSel.Scr, 2, 6, 0);
    mCpSel.mpPane2 = mCpSel.Scr->search(MULTI_CHAR('name_n'));
    mCpSel.mpPane1 = fileSel.Scr->search(MULTI_CHAR('name_n'));

    void* bck = JKRGetNameResource("zelda_file_select_copy_select.bck", mpArchive);
    mCpSelBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mCpSelBck2 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mCpSelBck->searchUpdateMaterialID(mCpSel.Scr);
    mCpSelBck2->searchUpdateMaterialID(mCpSel.Scr);

    void* bpk = JKRGetNameResource("zelda_file_select_copy_select.bpk", mpArchive);
    JUT_ASSERT(5315, bpk != NULL);
    mCpSelBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(bpk);
    mCpSelBpk->searchUpdateMaterialID(mCpSel.Scr);
    mCpSelBpkFrame = 0;

    void* btk = JKRGetNameResource("zelda_file_select_copy_select_03.btk", mpArchive);
    JUT_ASSERT(5325, btk != NULL);
    mCpSel03Btk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mCpSel03Btk->searchUpdateMaterialID(mCpSel.Scr);
    mCpSel03BtkFrame = 0;
    mCpSelBookBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(bpk);
    mCpSelBookBpk->searchUpdateMaterialID(mCpSel.Scr);

    btk = JKRGetNameResource("zelda_file_select_copy_select.btk", mpArchive);
    JUT_ASSERT(5343, btk != NULL);
    mCpSelBookBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mCpSelBookBtk->searchUpdateMaterialID(mCpSel.Scr);

    void* brk = JKRGetNameResource("zelda_file_select_copy_select.brk", mpArchive);
    JUT_ASSERT(5352, brk != NULL);
    mCpSelBookBrk = (J2DAnmTevRegKey*)J2DAnmLoaderDataBase::load(brk);
    mCpSelBookBrk->searchUpdateMaterialID(mCpSel.Scr);
    mCpSelBookBpkFrame = 0;
    mCpSelBookBtkFrame = 0;
    mCpSelBookBrkFrame = 0;

    for (int i = 0; i < 2; i++) {
        mCpSelPane[i] = new CPaneMgr(mCpSel.Scr, l_tagName000[i], 0, NULL);
        mCpSelPane_moyo[i] = new CPaneMgr(mCpSel.Scr, l_tagName001[i], 0, NULL);
        mCpSelPane_gold[i] = new CPaneMgr(mCpSel.Scr, l_tagName002[i], 0, NULL);
        mCpSelPane_gold2[i] = new CPaneMgr(mCpSel.Scr, l_tagName003[i], 0, NULL);
        mCpSelPane_book[i] = new CPaneMgr(mCpSel.Scr, l_tagName004[i], 0, NULL);

        mCpSelPane_moyo[i]->getPanePtr()->setAnimation(mCpSelBpk);
        mCpSelPane_gold[i]->getPanePtr()->setAnimation(mCpSelBpk);
        mCpSelPane_gold2[i]->getPanePtr()->setAnimation(mCpSelBpk);
        mCpSelPane_gold[i]->getPanePtr()->setAnimation(mCpSel03Btk);
        mCpSelPane_gold2[i]->getPanePtr()->setAnimation(mCpSel03Btk);
        mCpSelPane_book[i]->getPanePtr()->setAnimation(mCpSelBookBpk);
        mCpSelPane_book[i]->getPanePtr()->setAnimation(mCpSelBookBtk);
        mCpSelPane_book[i]->getPanePtr()->setAnimation(mCpSelBookBrk);

        mCpSel.Scr->search(l_tagName005[i])->hide();
    }

    J2DPane* namePane = mCpSel.Scr->search(MULTI_CHAR('name_n'));
    namePane->setAnimation(mCpSelBck);
    mCpSelBck->setFrame(0.0f);
    namePane->animationTransform();
    namePane->setAnimation((J2DAnmTransform*)NULL);

    mSelIcon2 = new dSelect_cursor_c(0, 1.0f, NULL);
    JUT_ASSERT(5406, mSelIcon2 != NULL);
    mSelIcon2->setParam(0.96f, 0.94f, 0.03f, 0.7f, 0.7f);
    Vec center = mCpSelPane[0]->getGlobalVtxCenter(true, 0);
    mSelIcon2->setPos(center.x, center.y, mCpSelPane[0]->getPanePtr(), true);
    mSelIcon2->setAlphaRate(0.0f);

    for (int i = 0; i < 2; i++) {
        mCpFileInfo[i] = new dFile_info_c(mpArchive, 0);
        mCpFileInfo[i]->setBasePane(mCpSel.Scr->search(l_tagName13[i + 1]));
    }

    mCpSel.isShow = false;
}

void dFile_select_c::screenSetYesNo() {
    static u64 l_tagName012[2] = {MULTI_CHAR('w_no_n'), MULTI_CHAR('w_yes_n')};
    static u64 l_tagName013[2] = {MULTI_CHAR('w_no_t'), MULTI_CHAR('w_yes_t')};
    static u64 l_tagName013U[2] = {MULTI_CHAR('f_no_t'), MULTI_CHAR('f_yes_t')};
    static u64 l_tagName9[2] = {MULTI_CHAR('w_no_m'), MULTI_CHAR('w_yes_m')};
    static u64 l_tagName10[2] = {
        MULTI_CHAR('w_no_g'),
        MULTI_CHAR('w_yes_g'),
    };
    static u64 l_tagName11[2] = {MULTI_CHAR('w_no_gr'), MULTI_CHAR('w_yes_gr')};
    static u8 l_msgNum2[2] = {0x08, 0x07};

    mYnSel.ScrYn = new J2DScreen();
    JUT_ASSERT(5435, mYnSel.ScrYn != NULL);
    mYnSel.ScrYn->setPriority("zelda_file_select_yes_no_window.blo", 0x1100000, mpArchive);
    dPaneClass_showNullPane(mYnSel.ScrYn);

    l_ynObj = new dCsr_mng_c::bloObj_c();
    l_ynObj->create(mYnSel.ScrYn, 2, 20, 0);
    dCsr_mng_c::entryObj(l_ynObj);

    void* bck = JKRGetNameResource("zelda_file_select_yes_no_window.bck", mpArchive);
    mYnSelBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mYnSelBck2 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mYnSelBck3 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mYnSelBck->searchUpdateMaterialID(mYnSel.ScrYn);
    mYnSelBck2->searchUpdateMaterialID(mYnSel.ScrYn);
    mYnSelBck3->searchUpdateMaterialID(mYnSel.ScrYn);

    for (int i = 0; i < 2; i++) {
        mYnSelPane[i] = new CPaneMgr(mYnSel.ScrYn, l_tagName012[i], 0, NULL);
        if (dComIfGp_getLanguage() == 0) {
            mYnSelTxtPane[i] = new CPaneMgr(mYnSel.ScrYn, l_tagName013[i], 0, NULL);
            mYnSel.ScrYn->search(l_tagName013U[i])->hide();
        } else {
            mYnSelTxtPane[i] = new CPaneMgr(mYnSel.ScrYn, l_tagName013U[i], 0, NULL);
            mYnSel.ScrYn->search(l_tagName013[i])->hide();
        }
        ((J2DTextBox*)mYnSelTxtPane[i]->getPanePtr())->setFont(mDoExt_getMesgFont());

        char textBuf[16];
        fopMsgM_messageGet(textBuf, l_msgNum2[i]);
        ((J2DTextBox*)mYnSelTxtPane[i]->getPanePtr())->setString(textBuf);
    }

    void* bpk = JKRGetNameResource("zelda_file_select_yes_no_window.bpk", mpArchive);
    JUT_ASSERT(5483, bpk != NULL);
    mYnSelBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(bpk);
    mYnSelBpk->searchUpdateMaterialID(mYnSel.ScrYn);
    mYnSelBpkFrame = 0;

    void* btk = JKRGetNameResource("zelda_file_select_yes_no_window.btk", mpArchive);
    JUT_ASSERT(5493, btk != NULL);
    mYnSelBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mYnSelBtk->searchUpdateMaterialID(mYnSel.ScrYn);
    mYnSelBtkFrame = 0;

    for (int i = 0; i < 2; i++) {
        mYnSelPane_m[i] = new CPaneMgr(mYnSel.ScrYn, l_tagName9[i], 0, NULL);
        mYnSelPane_g[i] = new CPaneMgr(mYnSel.ScrYn, l_tagName10[i], 0, NULL);
        mYnSelPane_gr[i] = new CPaneMgr(mYnSel.ScrYn, l_tagName11[i], 0, NULL);

        mYnSelPane_g[i]->getPanePtr()->setAnimation(mYnSelBpk);
        mYnSelPane_gr[i]->getPanePtr()->setAnimation(mYnSelBpk);
        mYnSelPane_g[i]->getPanePtr()->setAnimation(mYnSelBtk);
        mYnSelPane_gr[i]->getPanePtr()->setAnimation(mYnSelBtk);
        // HD: hidden until the menu opens
        mYnSelPane_m[i]->setAlpha(0);
        mYnSelPane_g[i]->setAlpha(0);
        mYnSelPane_gr[i]->setAlpha(0);
    }
}

void dFile_select_c::screenSet3Menu() {
    static u64 l_tagName6[3] = {MULTI_CHAR('w_sat_mo'), MULTI_CHAR('w_del_mo'), MULTI_CHAR('w_cop_mo')};
    static u64 l_tagName7[3] = {MULTI_CHAR('w_sat_g'), MULTI_CHAR('w_del_g'), MULTI_CHAR('w_cop_g')};
    static u64 l_tagName8[3] = {MULTI_CHAR('w_sat_gr'), MULTI_CHAR('w_del_gr'), MULTI_CHAR('w_cop_gr')};
    static u64 l_tagName1[3] = {MULTI_CHAR('w_sta_n'), MULTI_CHAR('w_del_n'), MULTI_CHAR('w_cop_n')};
    static u64 l_tagName011[3] = {MULTI_CHAR('w_sta'), MULTI_CHAR('w_del'), MULTI_CHAR('w_cop_t')};
    static u64 l_tagName011U[3] = {MULTI_CHAR('f_sta'), MULTI_CHAR('f_del'), MULTI_CHAR('f_cop_t')};
    static u8 l_msgNum[3] = {0x57, 0x58, 0x56};

    m3mSel.Scr3m = new J2DScreen();
    JUT_ASSERT(5530, m3mSel.Scr3m != NULL);
    m3mSel.Scr3m->setPriority("zelda_file_select_3menu_window.blo", 0x1100000, mpArchive);
    dPaneClass_showNullPane(m3mSel.Scr3m);

    l_3mObj = new dCsr_mng_c::bloObj_c();
    l_3mObj->create(m3mSel.Scr3m, 2, 10, 0);
    dCsr_mng_c::entryObj(l_3mObj);

    void* bck = JKRGetNameResource("zelda_file_select_3menu_window.bck", mpArchive);
    m3mBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    m3mBck2 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    m3mBck3 = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    m3mBck->searchUpdateMaterialID(m3mSel.Scr3m);
    m3mBck2->searchUpdateMaterialID(m3mSel.Scr3m);
    m3mBck3->searchUpdateMaterialID(m3mSel.Scr3m);

    void* bpk = JKRGetNameResource("zelda_file_select_3menu_window.bpk", mpArchive);
    JUT_ASSERT(5552, bpk != NULL);
    m3mBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(bpk);
    m3mBpk->searchUpdateMaterialID(m3mSel.Scr3m);
    m3mBpkFrame = 0;

    void* btk = JKRGetNameResource("zelda_file_select_3menu_window.btk", mpArchive);
    JUT_ASSERT(5562, btk != NULL);
    m3mBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    m3mBtk->searchUpdateMaterialID(m3mSel.Scr3m);
    m3mBtkFrame = 0;

    m3mMenuPane = m3mSel.Scr3m->search(MULTI_CHAR('wmenu_n'));
    m3mMenuPane->setAnimation(m3mBck);
    m3mBck->setFrame(799.0f);
    m3mMenuPane->animationTransform();

    for (int i = 0; i < 3; i++) {
        m3mSelPane[i] = new CPaneMgr(m3mSel.Scr3m, l_tagName1[i], 0, NULL);
        if (dComIfGp_getLanguage() != 0) {
            m3mSelTextPane[i] = new CPaneMgr(m3mSel.Scr3m, l_tagName011U[i], 0, NULL);
            m3mSel.Scr3m->search(l_tagName011[i])->hide();
        } else {
            m3mSelTextPane[i] = new CPaneMgr(m3mSel.Scr3m, l_tagName011[i], 0, NULL);
            m3mSel.Scr3m->search(l_tagName011U[i])->hide();
        }

        ((J2DTextBox*)m3mSelTextPane[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
        char textbuf[32];
        fopMsgM_messageGet(textbuf, l_msgNum[i]);
        ((J2DTextBox*)m3mSelTextPane[i]->getPanePtr())->setString(textbuf);

        m3mSelPane_mo[i] = new CPaneMgr(m3mSel.Scr3m, l_tagName6[i], 0, NULL);
        m3mSelPane_g[i] = new CPaneMgr(m3mSel.Scr3m, l_tagName7[i], 0, NULL);
        m3mSelPane_gr[i] = new CPaneMgr(m3mSel.Scr3m, l_tagName8[i], 0, NULL);

        m3mSelPane_mo[i]->getPanePtr()->setAnimation(m3mBpk);
        m3mSelPane_g[i]->getPanePtr()->setAnimation(m3mBpk);
        m3mSelPane_gr[i]->getPanePtr()->setAnimation(m3mBpk);

        m3mSelPane_g[i]->getPanePtr()->setAnimation(m3mBtk);
        m3mSelPane_gr[i]->getPanePtr()->setAnimation(m3mBtk);
    }
}

void dFile_select_c::screenSetDetail() {
    mSelDt.ScrDt = new J2DScreen();
    JUT_ASSERT(5622, mSelDt.ScrDt != NULL);
    mSelDt.ScrDt->setPriority("zelda_file_select_details.blo", 0x1100000, mpArchive);

    void* btk = JKRGetNameResource("zelda_file_select_details.btk", mpArchive);
    JUT_ASSERT(5628, btk != NULL);
    mSelDtBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mSelDt.ScrDt->setAnimation(mSelDtBtk);
    mSelDtBtkFrame = 0;

    mSelDt.mpPane2 = mSelDt.ScrDt->search(MULTI_CHAR('n_all'));
    mSelDtPane_mset = new CPaneMgr(mSelDt.ScrDt, MULTI_CHAR('mset_p_n'), 0, NULL);

    mpFileSelect3d->setBasePane(mSelDtPane_mset);
    mpFileSelect3d->setBase2Pane(fileSel.Scr->search(MULTI_CHAR('w_sub_n')));

    mSelDt.ScrDt->search(MULTI_CHAR('d_win_n'))->setUserInfo('n_43');
}

void dFile_select_c::setWakuAnm() {
    field_0x0098->setFrame(3000.0f);

    for (int i = 0; i < 3; i++) {
        mSelFileMoyoPane[i]->getPanePtr()->setAnimation(field_0x0098);
        mSelFileGoldPane[i]->getPanePtr()->setAnimation(field_0x0098);
        mSelFileGold2Pane[i]->getPanePtr()->setAnimation(field_0x0098);
        mSelFileMoyoPane[i]->getPanePtr()->animationTransform();
        mSelFileGoldPane[i]->getPanePtr()->animationTransform();
        mSelFileGold2Pane[i]->getPanePtr()->animationTransform();
        mSelFileMoyoPane[i]->setAlpha(0);
        mSelFileGoldPane[i]->setAlpha(0);
        mSelFileGold2Pane[i]->setAlpha(0);
    }
}

void dFile_select_c::displayInit() {
    field_0x03b1 = 0;
    mIsSelectEnd = false;
    mWaitTimer = g_fsHIO.appear_display_wait_frames;
    field_0x00b8 = 0;
    field_0x014a = false;
    field_0x0360 = false;
    field_0x0108 = false;
    field_0x021e = 0;


    field_0x0281 = false;
    field_0x0283 = false;
    mDoMemCd_clearProbeStat();

    field_0x0248 = false;
    field_0x024a = false;
    field_0x0249 = false;
    field_0x024b = false;

    mModoruTxtPane->setAlpha(0);
    mKetteiTxtPane->setAlpha(0);
    mBbtnPane->setAlpha(0x80);
    mAbtnPane->setAlpha(0x80);

    // HD: begins with the two buttons "Quest Log" and manual
    headerTxtSet(0x141, 0, 0);
    setBackTxt(0);

    if (dHdController_c::getInstance()->field_0x18 == dHdController_c::HYBRID_PRO_e) {
        mLastContNum = 0;
        mContNum = 1;
        contMoveAnmInitSet(50, 59);
    } else {
        mContNum = 0;
        mLastContNum = 1;
        contMoveAnmInitSet(10, 19);
    }

    mContBgPane[0]->alphaAnimeStart(0);
    mContBgPane[1]->alphaAnimeStart(0);
    mDataSelProc = DATASELPROC_CONT_SELECT_INIT;
}

// HD: one slot at a time, out of the buffer it was loaded to
void dFile_select_c::setSaveData(int i_dataNo) {
    int result = mFileInfo[i_dataNo]->setSaveData(&getSave(), getSave().getPlayer().getPlayerStatusA().isDataValid(), i_dataNo);

    if (result == -1) {
        mIsDataNew[i_dataNo] = 0;
        mIsNoData[i_dataNo] = 1;
    } else {
        mIsDataNew[i_dataNo] = result;
        mIsNoData[i_dataNo] = 0;
    }
}

void dFile_select_c::headerTxtSet(u16 i_msgId, u8 i_type, u8 param_3) {
    u8 dispIdx = mHeaderTxtDispIdx ^ 1;
    if (param_3 != 0) {
        dispIdx = mHeaderTxtDispIdx;
    }

    if (i_msgId == 0xFFFF) {
        strcpy(mHeaderStringPtr[dispIdx], "");
    } else {
        // HD: always the small font; Japanese has its own values
        static f32 fontsize[2] = {21.0f, 27.0f};
        static f32 linespace[2] = {22.0f, 20.0f};
        static f32 charspace[2] = {2.0f, 3.0f};
        static f32 fontsizeU[2] = {21.0f, 27.0f};
        static f32 linespaceU[2] = {21.0f, 20.0f};
        static f32 charspaceU[2] = {0.0f, 0.0f};
        const int type = 1;
        J2DTextBox* textBox = (J2DTextBox*)mHeaderTxtPane[dispIdx]->getPanePtr();

        textBox->setFont(fileSel.font[type]);
        if (dComIfGp_getLanguage() == 0) {
            textBox->setFontSize(fontsize[type], fontsize[type]);
            textBox->setLineSpace(linespace[type]);
            textBox->setCharSpace(charspace[type]);
        } else {
            textBox->setFontSize(fontsizeU[type], fontsizeU[type]);
            textBox->setLineSpace(linespaceU[type]);
            textBox->setCharSpace(charspaceU[type]);
        }
        fileSel.mMessageString->getString(i_msgId, textBox, NULL, fileSel.font[type], NULL, 0);
    }

    if (param_3 == 0) {
        mHeaderTxtPane[mHeaderTxtDispIdx]->alphaAnimeStart(0);
        mHeaderTxtPane[mHeaderTxtDispIdx ^ 1]->alphaAnimeStart(0);
        field_0x021d = 0;
    }
}

bool dFile_select_c::headerTxtChangeAnm() {
    if (field_0x021d != 0) {
        return true;
    }

    bool ret = false;

    bool alphaAnime1 = mHeaderTxtPane[mHeaderTxtDispIdx]->alphaAnime(g_fsHIO.char_switch_frames, 0xFF, 0, 0);
    bool alphaAnime2 = mHeaderTxtPane[mHeaderTxtDispIdx ^ 1]->alphaAnime(g_fsHIO.char_switch_frames, 0, 0xFF, 0);
    int msgKeyWaitTimer = dMeter2Info_getMsgKeyWaitTimer();

    if (alphaAnime1 == true && alphaAnime2 == true && msgKeyWaitTimer == 0) {
        mHeaderTxtDispIdx ^= 1;
        field_0x021d = 1;
        ret = true;
    }

    return ret;
}

void dFile_select_c::modoruTxtChange(u8 param_1) {
    if (param_1 != 0) {
        setBackTxt(981);
        fopMsgM_messageGet(mModoruStringPtr, 981);
        field_0x024c = 1;
    } else {
        setBackTxt(1017);
        fopMsgM_messageGet(mModoruStringPtr, 84);
        field_0x024c = 0;
    }
}

void dFile_select_c::modoruTxtDispAnmInit(u8 param_1) {
    field_0x024a = param_1;
    if (param_1 != 0) {
        setBackTxt(0x3f9);
    } else {
        setBackTxt(0);
    }

    if ((param_1 != 0 || mModoruTxtPane->getAlpha() != 0) &&
        (param_1 != 1 || mModoruTxtPane->getAlpha() != 0xff))
    {
        mModoruTxtPane->alphaAnimeStart(0);
        mBbtnPane->alphaAnimeStart(0);
    } else {
        mModoruTxtPane->alphaAnimeStart(g_fsHIO.char_switch_frames);
        mBbtnPane->alphaAnimeStart(g_fsHIO.char_switch_frames);
    }
}

bool dFile_select_c::modoruTxtDispAnm() {
    bool iVar1;
    bool iVar2;
    if (field_0x024a != 0) {
        iVar1 = mModoruTxtPane->alphaAnime(g_fsHIO.char_switch_frames, 0, 0xff, 0);
        iVar2 = mBbtnPane->alphaAnime(g_fsHIO.char_switch_frames, 0x80, 0xff, 0);
    } else {
        iVar1 = mModoruTxtPane->alphaAnime(g_fsHIO.char_switch_frames, 0xff, 0, 0);
        iVar2 = mBbtnPane->alphaAnime(g_fsHIO.char_switch_frames, 0xff, 0x80, 0);
    }

    if (iVar1 == true && iVar2 == true) {
        return true;
    }

    return false;
}

void dFile_select_c::ketteiTxtDispAnmInit(u8 param_1) {
    field_0x024b = param_1;
    if (param_1 != 0) {
        setAcceptTxt(0x40c);
    } else {
        setAcceptTxt(0);
    }

    if ((param_1 != 0 || mKetteiTxtPane->getAlpha() != 0) &&
        (param_1 != 1 || mKetteiTxtPane->getAlpha() != 0xff))
    {
        mKetteiTxtPane->alphaAnimeStart(0);
        mAbtnPane->alphaAnimeStart(0);
    } else {
        mKetteiTxtPane->alphaAnimeStart(g_fsHIO.char_switch_frames);
        mAbtnPane->alphaAnimeStart(g_fsHIO.char_switch_frames);
    }
}

bool dFile_select_c::ketteiTxtDispAnm() {
    bool iVar1;
    bool iVar2;
    if (field_0x024b != 0) {
        iVar1 = mKetteiTxtPane->alphaAnime(g_fsHIO.char_switch_frames, 0, 0xff, 0);
        iVar2 = mAbtnPane->alphaAnime(g_fsHIO.char_switch_frames, 0x80, 0xff, 0);
    } else {
        iVar1 = mKetteiTxtPane->alphaAnime(g_fsHIO.char_switch_frames, 0xff, 0, 0);
        iVar2 = mAbtnPane->alphaAnime(g_fsHIO.char_switch_frames, 0xff, 0x80, 0);
    }

    if (iVar1 == true && iVar2 == true) {
        return true;
    }

    return false;
}

void dFile_select_c::selectWakuAlpahAnmInit(u8 param_1, u8 param_2, u8 param_3, u8 param_4) {
    mSelFileMoyoPane[param_1]->alphaAnimeStart(0);
    mSelFileGoldPane[param_1]->alphaAnimeStart(0);
    mSelFileGold2Pane[param_1]->alphaAnimeStart(0);
    field_0x0194[param_1] = param_2;
    field_0x0197[param_1] = param_3;
    field_0x019a[param_1] = param_4;
}

bool dFile_select_c::selectWakuAlpahAnm(u8 param_1) {
    if (param_1 == 0xff) {
        return true;
    }

    bool rv = false;
    bool iVar2 = mSelFileMoyoPane[param_1]->alphaAnime(field_0x019a[param_1], field_0x0194[param_1],
                                                   field_0x0197[param_1], 0);
    bool iVar3 = mSelFileGoldPane[param_1]->alphaAnime(field_0x019a[param_1], field_0x0194[param_1],
                                                   field_0x0197[param_1], 0);
    bool iVar4 = mSelFileGold2Pane[param_1]->alphaAnime(field_0x019a[param_1], field_0x0194[param_1],
                                                   field_0x0197[param_1], 0);
    if (iVar2 == true && iVar3 == true && iVar4 == true) {
        rv = true;
    }

    return rv;
}

void dFile_select_c::selFileCursorShow() {
    mSelFileMoyoPane[mSelectNum]->setAlpha(0xff);
    mSelFileGoldPane[mSelectNum]->setAlpha(0xff);
    mSelFileGold2Pane[mSelectNum]->setAlpha(0xff);

    Vec local_1c = mSelFilePanes[mSelectNum]->getGlobalVtxCenter(true, 0);
    mSelIcon->setAlphaRate(1.0f);
    if (mSelectNum < 3) {
        mSelIcon->setPos(local_1c.x + 1.0f, local_1c.y, mSelFilePanes[mSelectNum]->getPanePtr(), true);
        mSelIcon->setParam(0.97f, 0.94f, 0.03f, 0.7f, 0.7f);
    } else {
        // HD: the fourth entry is smaller
        mSelIcon->setPos(local_1c.x, local_1c.y + 1.0f, mSelFilePanes[mSelectNum]->getPanePtr(), true);
        mSelIcon->setParam(1.02f, 0.94f, 0.06f, 0.5f, 0.5f);
    }
}

void dFile_select_c::menuWakuAlpahAnmInit(u8 i_idx, u8 param_1, u8 param_2, u8 param_3) {
    m3mSelPane_mo[i_idx]->alphaAnimeStart(0);
    m3mSelPane_g[i_idx]->alphaAnimeStart(0);
    m3mSelPane_gr[i_idx]->alphaAnimeStart(0);
    field_0x0388[i_idx] = param_1;
    field_0x038b[i_idx] = param_2;
    field_0x038e[i_idx] = param_3;
    m3mSelTextPane[i_idx]->colorAnimeStart(0);
}

bool dFile_select_c::menuWakuAlpahAnm(u8 param_1) {
    bool rv = false;
    bool iVar1 = m3mSelPane_mo[param_1]->alphaAnime(field_0x038e[param_1], field_0x0388[param_1],
                                                   field_0x038b[param_1], 0);
    bool iVar2 = m3mSelPane_g[param_1]->alphaAnime(field_0x038e[param_1], field_0x0388[param_1],
                                                   field_0x038b[param_1], 0);
    bool iVar3 = m3mSelPane_gr[param_1]->alphaAnime(field_0x038e[param_1], field_0x0388[param_1],
                                                   field_0x038b[param_1], 0);
    bool var_r25 = m3mSelTextPane[param_1]->colorAnime(field_0x038e[param_1], m3mSelTextPane[param_1]->getInitBlack(),
                                    m3mSelTextPane[param_1]->getInitBlack(),
                                    JUtility::TColor(0xff, 0xff, 0xff, 0xff),
                                    JUtility::TColor(0x96, 0x96, 0x96, 0xff), 0);
    if (iVar1 == 1 && iVar2 == 1 && iVar3 == 1) {
        rv = true;
    }

    return rv;
}

void dFile_select_c::menuCursorShow() {
    if (mSelectMenuNum != 0xff) {
        ((J2DTextBox*)m3mSelTextPane[mSelectMenuNum]->getPanePtr())->setWhite(JUtility::TColor(0xff, 0xff, 0xff, 0xff));
        m3mSelPane_mo[mSelectMenuNum]->setAlpha(0xff);
        m3mSelPane_g[mSelectMenuNum]->setAlpha(0xff);
        m3mSelPane_gr[mSelectMenuNum]->setAlpha(0xff);

        Vec local_24 = m3mSelPane[mSelectMenuNum]->getGlobalVtxCenter(true, 0);
        mSelIcon->setPos(local_24.x, local_24.y, m3mSelPane[mSelectMenuNum]->getPanePtr(), true);
        mSelIcon->setAlphaRate(1.0f);
        mSelIcon->setParam(0.96f, 0.84f, 0.06f, 0.5f, 0.5f);
    }
}

void dFile_select_c::yesnoWakuAlpahAnmInit(u8 param_1, u8 param_2, u8 param_3, u8 param_4) {
    if (param_1 != 0xff) {
        mYnSelPane_m[param_1]->alphaAnimeStart(0);
        mYnSelPane_g[param_1]->alphaAnimeStart(0);
        mYnSelPane_gr[param_1]->alphaAnimeStart(0);
        field_0x01b8[param_1] = param_2;
        field_0x01ba[param_1] = param_3;
        field_0x01bc[param_1] = param_4;
        mYnSelTxtPane[param_1]->colorAnimeStart(0);
    }
}

bool dFile_select_c::yesnoWakuAlpahAnm(u8 param_1) {
    bool rv = false;
    bool iVar5 = true;
    bool iVar4 = true;
    bool iVar3 = true;
    bool iVar2 = true;
    if (param_1 != 0xff) {
        iVar5 = mYnSelPane_m[param_1]->alphaAnime(field_0x01bc[param_1], field_0x01b8[param_1],
                                                  field_0x01ba[param_1], 0);
        iVar4 = mYnSelPane_g[param_1]->alphaAnime(field_0x01bc[param_1], field_0x01b8[param_1],
                                                  field_0x01ba[param_1], 0);
        iVar3 = mYnSelPane_gr[param_1]->alphaAnime(field_0x01bc[param_1], field_0x01b8[param_1],
                                                  field_0x01ba[param_1], 0);
        iVar2 = mYnSelTxtPane[param_1]->colorAnime(
            field_0x01bc[param_1], mYnSelTxtPane[param_1]->getInitBlack(),
            mYnSelTxtPane[param_1]->getInitBlack(), JUtility::TColor(0xff, 0xff, 0xff, 0xff),
            JUtility::TColor(0x96, 0x96, 0x96, 0xff), 0);
    }

    if (iVar5 == true && iVar4 == true && iVar3 == true && iVar2 == true) {
        rv = true;
    }

    return rv;
}

void dFile_select_c::_draw() {
    if (!mHasDrawn) {
        mMsgSel.mBlackAlpha = mMsgBasePane->getAlphaRate() * 150.0f;
        dHdScreen_setMenuOnly(1);

        // HD: the open stamp book hides the rest
        if (mpStamp == NULL || mpStamp->mStatus == 0 || mpStamp->mStatus == 2) {
            dComIfGd_set2DOpa(&fileSel);

            for (int i = 0; i < 3; i++) {
                mFileInfo[i]->draw();
            }

            dComIfGd_set2DOpa(&mSelDt);
            if (mMsgSel.mBlackAlpha == 0) {
                mpFileSelect3d->draw();
            }

            if (mCpSel.isShow != false) {
                dComIfGd_set2DOpa(&mCpSel);

                for (int i = 0; i < 2; i++) {
                    mCpFileInfo[i]->draw();
                }
            }

            if (field_0x0128 != false) {
                mpName->draw();
            }

            dComIfGd_set2DOpa(&mContSel);
            dComIfGd_set2DOpa(&mMsgSel);
            dComIfGd_set2DOpa(&m3mSel);
            dComIfGd_set2DOpa(&mYnSel);
            mpFileWarning->draw();
            dComIfGd_set2DOpa(&mGuideSel);
            dComIfGd_set2DOpa(mSelIcon);
            dComIfGd_set2DOpa(mSelIcon2);
        } else {
            dComIfGd_set2DOpa(mpStamp);
        }
    }
}

void dDlst_FileSel_c::draw() {
    J2DGrafContext* graf = dComIfGp_getCurrentGrafPort();
    Scr->draw(0.0f, 0.0f, graf);
}

void dDlst_FileSelDt_c::draw() {
    J2DGrafContext* grafContext = dComIfGp_getCurrentGrafPort();
    MtxP local_98 = (MtxP)&mpPane->getGlbMtx()[0][0];
    Mtx auStack_60;
    Mtx auStack_90;
    MTXTrans(auStack_60, mpPane->getWidth() / 2, mpPane->getHeight() / 2, 0.0f);
    MTXConcat(local_98, auStack_60, local_98);
    MTXScale(auStack_90, mpPane->getWidth() / mpPane2->getWidth(),
             mpPane->getHeight() / mpPane2->getHeight(), 1.0f);
    MTXConcat(local_98, auStack_90, local_98);
    mpPane2->setMtx(local_98);
    ScrDt->draw(0.0f, 0.0f, grafContext);
}

void dDlst_FileSelCp_c::draw() {
    J2DGrafContext* grafContext = dComIfGp_getCurrentGrafPort();
    MtxP local_98 = (MtxP)&mpPane1->getGlbMtx()[0][0];
    Mtx auStack_90;
    MTXScale(auStack_90, mpPane1->getWidth() / mpPane2->getWidth(),
             mpPane1->getHeight() / mpPane2->getHeight(), 1.0f);
    MTXConcat(local_98, auStack_90, local_98);
    mpPane2->setMtx(local_98);
    Scr->draw(0.0f, 0.0f, grafContext);
}

void dDlst_FileSelYn_c::draw() {
    J2DGrafContext* graf = dComIfGp_getCurrentGrafPort();
    ScrYn->draw(0.0f, 0.0f, graf);
}

void dDlst_FileSel3m_c::draw() {
    J2DGrafContext* graf = dComIfGp_getCurrentGrafPort();
    Scr3m->draw(0.0f, 0.0f, graf);
}

void dFile_select_c::errorMoveAnmInitSet(int param_1, int param_2) {
    mErrorMsgPane->setAnimation(field_0x0090);
    field_0x0130 = param_1;
    field_0x0134 = param_2;
    field_0x0090->setFrame(field_0x0130);
    mErrorMsgPane->animationTransform();

}

bool dFile_select_c::errorMoveAnm() {
    bool ret;
    if (field_0x0130 != field_0x0134) {
        if (field_0x0130 < field_0x0134) {
            field_0x0130 += 2;

            if (field_0x0130 > field_0x0134)
                field_0x0130 = field_0x0134;
        } else {
            field_0x0130 -= 2;

            if (field_0x0130 < field_0x0134)
                field_0x0130 = field_0x0134;
        }

        field_0x0090->setFrame(field_0x0130);
        mErrorMsgPane->animationTransform();
        ret = false;
    } else {
        mErrorMsgPane->setAnimation((J2DAnmTransform*)NULL);

        if (field_0x0134 == 0xb2b) {
            field_0x014a = true;
        } else {
            field_0x014a = false;
        }


        ret = true;
    }

    return ret;
}

void dFile_select_c::errDispInitSet(int param_1, int param_2) {
    if (param_2 != 0) {
        headerTxtSet(0xffff, 0, 0);
    } else {
        headerTxtSet(0xED7, 1, 0);
    }


    mErrorMsgTxtPane[mErrorTxtDispIdx]->setAlpha(0xff);
    mErrorMsgTxtPane[mErrorTxtDispIdx ^ 1]->setAlpha(0);
    fileSel.mMessageString->getString(param_1,
                                       (J2DTextBox*)mErrorMsgTxtPane[mErrorTxtDispIdx]->getPanePtr(), NULL,
                                       fileSel.font[0], NULL, 0);
    if (field_0x014a)
    {
        errorMoveAnmInitSet(2859, 2849);
    }

    if (field_0x00b8 != 0)
    {
        mpFileSelect3d->drawOff();
        selectDataBaseMoveAnmInitSet(33, 1);
    }

    if (field_0x0108 || field_0x0281) {
        yesnoMenuMoveAnmInitSet(1149, 1139);
    }

    if (field_0x0360 || field_0x0283) {
        menuMoveAnmInitSet(809, 799);
    }

    if (field_0x0128 != 0) {
        nameMoveAnmInitSet(3369, 3359);
    }

    if (mCpSel.isShow) {
        copySelMoveAnmInitSet(3369, 3359);
    }

    modoruTxtDispAnmInit(0);
    ketteiTxtDispAnmInit(0);


    mSelIcon->setAlphaRate(0.0f);
    mSelIcon2->setAlphaRate(0.0f);
    mCardCheckProc = MEMCARDCHECKPROC_MSG_WINDOW_INIT_OPEN;
}

void dFile_select_c::errDispInitSet(char* i_errMesg) {
    headerTxtSet(1, 1, 0);

    mErrorMsgTxtPane[mErrorTxtDispIdx]->setAlpha(0xFF);
    mErrorMsgTxtPane[mErrorTxtDispIdx ^ 1]->setAlpha(0);

    strcpy(mErrorMsgStringPtr[mErrorTxtDispIdx], i_errMesg);

    if (field_0x014a) {
        errorMoveAnmInitSet(2859, 2849);
    }

    if (field_0x00b8 != 0) {
        selectDataBaseMoveAnmInitSet(33, 1);
    }

    if (field_0x0108 || field_0x0281) {
        yesnoMenuMoveAnmInitSet(1149, 1139);
    }

    if (field_0x0360 || field_0x0283) {
        menuMoveAnmInitSet(809, 799);
    }

    if (field_0x0128 != 0) {
        nameMoveAnmInitSet(3369, 3359);
    }

    if (mCpSel.isShow) {
        copySelMoveAnmInitSet(3369, 3359);
    }

    modoruTxtDispAnmInit(0);
    ketteiTxtDispAnmInit(0);

    mSelIcon->setAlphaRate(0.0f);
    mSelIcon2->setAlphaRate(0.0f);
    mCardCheckProc = MEMCARDCHECKPROC_MSG_WINDOW_INIT_OPEN;
}

typedef void (dFile_select_c::*MemCardCheckFuncT)();
static MemCardCheckFuncT MemCardCheckProc[] = {
    &dFile_select_c::MemCardStatCheck,
    &dFile_select_c::MemCardLoadWait,
    &dFile_select_c::MemCardErrMsgWaitKey,
    &dFile_select_c::MemCardNoSaveSelDisp,
    &dFile_select_c::MemCardErrMsgWaitNoSaveSel,
    &dFile_select_c::MemCardMakeGameFileSel,
    &dFile_select_c::MemCardMakeGameFileSelDisp,
    &dFile_select_c::MemCardMakeGameFile,
    &dFile_select_c::MemCardMakeGameFileWait,
    &dFile_select_c::MemCardMakeGameFileCheck,
    &dFile_select_c::MemCardNoFileSpaceDisp,
    &dFile_select_c::MemCardGotoIPLSelectDisp,
    &dFile_select_c::MemCardGotoIPLSelect,
    &dFile_select_c::MemCardGotoIPL,
    &dFile_select_c::MemCardMsgWindowInitOpen,
    &dFile_select_c::MemCardMsgWindowOpen,
    &dFile_select_c::MemCardMsgWindowClose,
    &dFile_select_c::MemCardErrYesNoCursorMoveAnm,
    &dFile_select_c::MemCardSaveDataClear,
    &dFile_select_c::nandStatCheck,
    &dFile_select_c::gameFileInitSel,
    &dFile_select_c::gameFileInitSelDisp,
    &dFile_select_c::gameFileInit,
    &dFile_select_c::gameFileInitCheck,
};

void dFile_select_c::MemCardCheckMain() {
    (this->*MemCardCheckProc[mCardCheckProc])();
}

void dFile_select_c::MemCardStatCheck() {
    loadFileNAND();
}

void dFile_select_c::MemCardLoadWait() {
    int slot;
    s32 loadRes = mDoMemCd_LoadSync(&slot, mSaveData, sizeof(mSaveData));

    if (loadRes != 0) {
        if (loadRes == 1) {
            getSave().initHd();
            dispSaveData(slot);
        } else {
            mIsDataNew[slot] = 0;
            mIsNoData[slot] = 1;
        }

        if (slot < 2) {
            mDoMemCd_Load(slot + 1, FALSE);
            mCardCheckProc = MEMCARDCHECKPROC_LOAD_WAIT;
        } else {
            dataSelectInAnmSet();

            if (field_0x014a)
            {
                errorMoveAnmInitSet(2859, 2849);
            }

            if (field_0x0108 || field_0x0281) {
                yesnoMenuMoveAnmInitSet(1149, 1139);
            }

            if (field_0x0128) {
                nameMoveAnmInitSet(3369, 3359);
            }

            if (mCpSel.isShow) {

                copySelMoveAnmInitSet(3369, 3359);
            }


            modoruTxtDispAnmInit(0);
            headerTxtSet(0xffff, 0, 0);
            field_0x021e = 0;
            mDataSelProc = DATASELPROC_DATA_SELECT_IN;
        }
    }
}

void dFile_select_c::nandStatCheck() {
    u32 status = mDoMemCd_getStatusNAND();

    switch (status) {
    case 1:
        mDoMemCd_Load(0, FALSE);
        mCardCheckProc = MEMCARDCHECKPROC_LOAD_WAIT;
        break;
    case 0:
        errDispInitSet(0xEE8, 0);
        field_0x0280 = true;
        mNextCardCheckProc = MEMCARDCHECKPROC_MAKE_GAMEFILE_SEL;
        break;
    case 4:
    case 6:
        errDispInitSet(0xEDD, 0);
        field_0x0280 = true;
        mNextCardCheckProc = MEMCARDCHECKPROC_GAMEFILE_INIT_SEL;
        break;
    case 5:
        errDispInitSet(0xEDC, 0);
        field_0x0280 = false;
        mWindowCloseMsgDispCb = NULL;
        mNextCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_KEY;
        mKeyWaitMsgDispCb = &dFile_select_c::noSaveSelDispInit;
        mKeyWaitCardCheckProc = MEMCARDCHECKPROC_NO_SAVE_SEL_DISP;
        break;
    case 7:
        errDispInitSet(0xEE3, 0);
        field_0x0280 = false;
        mWindowCloseMsgDispCb = NULL;
        mNextCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_KEY;
        mKeyWaitMsgDispCb = &dFile_select_c::iplSelDispInit;
        mKeyWaitCardCheckProc = MEMCARDCHECKPROC_GOTO_IPL_SELECT_DISP;
        break;
    case 8:
        errDispInitSet(0xEE4, 0);
        field_0x0280 = false;
        mWindowCloseMsgDispCb = NULL;
        mNextCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_KEY;
        mKeyWaitMsgDispCb = &dFile_select_c::iplSelDispInit;
        mKeyWaitCardCheckProc = MEMCARDCHECKPROC_GOTO_IPL_SELECT_DISP;
        break;
    }
}

void dFile_select_c::loadFileNAND() {
    field_0x03b1 = 1;
    s32 ret = mDoMemCd_checkNANDFile();
    mCardCheckProc = MEMCARDCHECKPROC_NAND_STAT_CHECK;
}

void dFile_select_c::MemCardErrMsgWaitKey() {
    if (cAPICPad_ANY_BUTTON(PAD_1) != 0 && dMeter2Info_getMsgKeyWaitTimer() == 0) {
        if (mKeyWaitMsgDispCb != NULL) {
            (this->*mKeyWaitMsgDispCb)();
        }
        mCardCheckProc = mKeyWaitCardCheckProc;
    }
}

void dFile_select_c::noFileSpaceDispInit() {
    errorTxtSet(10);
}

void dFile_select_c::MemCardNoFileSpaceDisp() {
    bool isErrorTxtChange = errorTxtChangeAnm();
    if (isErrorTxtChange == true) {
        mKeyWaitMsgDispCb = &dFile_select_c::iplSelDispInit;
        mKeyWaitCardCheckProc = MEMCARDCHECKPROC_GOTO_IPL_SELECT_DISP;
        mCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_KEY;
    }
}

void dFile_select_c::iplSelDispInit() {
    errorTxtSet(0xEE5);

    ketteiTxtDispAnmInit(1);
    field_0x0280 = true;
    yesnoMenuMoveAnmInitSet(0x473, 0x47d);
}

void dFile_select_c::MemCardGotoIPLSelectDisp() {
    bool isErrorTxtChange = errorTxtChangeAnm();
    bool isYnMenuMove = yesnoMenuMoveAnm();
    bool isKetteiTxtDisp = ketteiTxtDispAnm();
    if (isErrorTxtChange == true && isYnMenuMove == true && isKetteiTxtDisp == true) {
        yesnoCursorShow();
        mCardCheckProc = MEMCARDCHECKPROC_GOTO_IPL_SELECT;
    }
}

void dFile_select_c::MemCardGotoIPLSelect() {
    if (errYesNoSelect()) {
        if (field_0x0268) {

            mWaitTimer = g_fsHIO.field_0x000d;
            mDoGph_gInf_c::startFadeOut(mWaitTimer);
            mFadeFlag = true;
            mCardCheckProc = MEMCARDCHECKPROC_GOTO_IPL;
        } else {
            yesnoWakuAlpahAnmInit(field_0x0268, 0xff, 0, g_fsHIO.select_box_appear_frames);
            noSaveSelDispInit();
            mCardCheckProc = MEMCARDCHECKPROC_NO_SAVE_SEL_DISP;
        }
    }
}

void dFile_select_c::MemCardGotoIPL() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    } else {
        mHasDrawn = true;
        mDoGph_gInf_c::startFadeIn(0);
        mFadeFlag = false;

        mDoRst::onReturnToMenu();
    }
}

void dFile_select_c::noSaveSelDispInit() {
    errorTxtSet(0xED9);

    field_0x0282 = false;
    if (!field_0x0108) {
        ketteiTxtDispAnmInit(1);
        field_0x0280 = true;
        yesnoMenuMoveAnmInitSet(0x473, 0x47d);
        field_0x0282 = true;
    }
}

void dFile_select_c::MemCardNoSaveSelDisp() {
    bool iVar1 = errorTxtChangeAnm();
    bool iVar3 = true;
    bool iVar2 = true;
    if (field_0x0282) {
        if (field_0x0280) {
            iVar3 = yesnoMenuMoveAnm();
            iVar2 = ketteiTxtDispAnm();
        }
    } else {
        iVar3 = yesnoWakuAlpahAnm(field_0x0268);
    }

    if (iVar1 == true && iVar3 == true && iVar2 == true) {
        if (field_0x0280) {
            yesnoCursorShow();
        }
        mCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_NO_SAVE_SEL;
    }
}

void dFile_select_c::MemCardErrMsgWaitNoSaveSel() {
    if (!errYesNoSelect()) {
        return;
    }

    if (field_0x0268 != 0) {
        dComIfGs_setInitDataToCard(mSaveData, 0);
        dComIfGs_setNoFile(1);

        for (int i = 0; i < 3; i++) {
            mIsDataNew[i] = true;
        }
        mSelectNum = 0;

        headerTxtSet(901, 1, 0);
        mSelIcon->setAlphaRate(1.0f);
    
        char namebuf[32];
        dName_getUserName(namebuf);
        dComIfGs_setPlayerName(namebuf);
        dName_getHorseName(namebuf);
        dComIfGs_setHorseName(namebuf);
        mpName->setNextNameStr(dComIfGs_getPlayerName());
        mpName->initial();
    
        modoruTxtChange(1);
        nameMoveAnmInitSet(3359, 3369);
        yesnoMenuMoveAnmInitSet(1149, 1139);
        errorMoveAnmInitSet(2859, 2849);
        modoruTxtDispAnmInit(1);
        ketteiTxtDispAnmInit(1);
        mDataSelProc = DATASELPROC_TO_NAME_MOVE2;
    } else {
        mWindowCloseMsgDispCb = NULL;
        mNextCardCheckProc = MEMCARDCHECKPROC_NAND_STAT_CHECK;
        ketteiTxtDispAnmInit(0);
        errorMoveAnmInitSet(2859, 2849);
        yesnoMenuMoveAnmInitSet(1149, 1139);
        mCardCheckProc = MEMCARDCHECKPROC_MSG_WINDOW_CLOSE;
    }
}

void dFile_select_c::MemCardMakeGameFileSel() {
    if (errYesNoSelect()) {
        if (field_0x0268 != 0) {
            errorTxtSet(0xEEC);
        } else {
            errorTxtSet(0xEEB);
        }
        ketteiTxtDispAnmInit(0);
        yesnoMenuMoveAnmInitSet(0x47d, 0x473);
        mCardCheckProc = MEMCARDCHECKPROC_MAKE_GAMEFILE_SEL_DISP;
    }
}

void dFile_select_c::MemCardMakeGameFileSelDisp() {
    bool isErrorTxtChange = errorTxtChangeAnm();
    bool isYnMenuMove = yesnoMenuMoveAnm();
    bool isKetteiTxtDisp = ketteiTxtDispAnm();

    if (isErrorTxtChange == true && isYnMenuMove == true && isKetteiTxtDisp == true) {
        if (field_0x0268 != 0) {
            mWaitTimer = g_fsHIO.card_wait_frames;
            setInitSaveData();
            dataSave();
            mCardCheckProc = MEMCARDCHECKPROC_MAKE_GAMEFILE;
        } else {
            mWindowCloseMsgDispCb = NULL;
            mKeyWaitMsgDispCb = &dFile_select_c::noSaveSelDispInit;
            mKeyWaitCardCheckProc = MEMCARDCHECKPROC_NO_SAVE_SEL_DISP;
            mCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_KEY;
        }
    }
}

void dFile_select_c::MemCardMakeGameFile() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    }

    field_0x03b4 = mDoMemCd_SaveSyncNAND();

    if (field_0x03b4 != 0) {
        mCardCheckProc = MEMCARDCHECKPROC_MAKE_GAMEFILE_WAIT;
    }
}

void dFile_select_c::MemCardMakeGameFileWait() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    } else {
        if (field_0x03b4 == 1) {
            errorTxtSet(0xEEE);
        } else if (field_0x03b4 == 2) {
            errorTxtSet(0xEED);
        }
        mCardCheckProc = MEMCARDCHECKPROC_MAKE_GAMEFILE_CHECK;
    }
}

void dFile_select_c::MemCardMakeGameFileCheck() {
    bool isErrorTxtChange = errorTxtChangeAnm();
    if (isErrorTxtChange == true) {
        mWindowCloseMsgDispCb = NULL;
        mKeyWaitMsgDispCb = NULL;

        mNextCardCheckProc = MEMCARDCHECKPROC_NAND_STAT_CHECK;

        mKeyWaitCardCheckProc = MEMCARDCHECKPROC_MSG_WINDOW_CLOSE;
        mCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_KEY;
        field_0x03b1 = 0;
    }
}

void dFile_select_c::gameFileInitSel() {
    if (errYesNoSelect() != 0) {
        if (field_0x0268 != 0) {
            errorTxtSet(0xEE0);
            yesnoMenuMoveAnmInitSet(0x47D, 0x473);
            mCardCheckProc = MEMCARDCHECKPROC_GAMEFILE_INIT_SEL_DISP;
        } else {
            yesnoWakuAlpahAnmInit(field_0x0268, 0xFF, 0, g_fsHIO.select_box_appear_frames);
            noSaveSelDispInit();
            mCardCheckProc = MEMCARDCHECKPROC_NO_SAVE_SEL_DISP;
        }
    }
}

void dFile_select_c::gameFileInitSelDisp() {
    bool isErrorTxtChange = errorTxtChangeAnm();
    bool isYnMenuMove = yesnoMenuMoveAnm();
    
    if (isErrorTxtChange == true && isYnMenuMove == true) {
        mWaitTimer = g_fsHIO.card_wait_frames;
        setInitSaveData();
        dataSave();
        mCardCheckProc = MEMCARDCHECKPROC_GAMEFILE_INIT;
    }
}

void dFile_select_c::gameFileInit() {
    if (mWaitTimer != 0) {
        mWaitTimer--;
    }

    field_0x03b4 = mDoMemCd_SaveSyncNAND();
    if (field_0x03b4 != 0 && mWaitTimer == 0) {
        if (field_0x03b4 == 1) {
            errorTxtSet(0xEE1);
        } else if (field_0x03b4 == 2) {
            errorTxtSet(0xEE2);
        }
        mCardCheckProc = MEMCARDCHECKPROC_GAMEFILE_INIT_CHECK;
    }
}

void dFile_select_c::gameFileInitCheck() {
    bool isErrorTxtChange = errorTxtChangeAnm();
    if (isErrorTxtChange == true) {
        mWindowCloseMsgDispCb = NULL;
        mKeyWaitMsgDispCb = NULL;
        mNextCardCheckProc = MEMCARDCHECKPROC_NAND_STAT_CHECK;
        mKeyWaitCardCheckProc = MEMCARDCHECKPROC_MSG_WINDOW_CLOSE;
        mCardCheckProc = MEMCARDCHECKPROC_ERRMSG_WAIT_KEY;
    }
}

void dFile_select_c::MemCardMsgWindowInitOpen() {
    bool iVar1;
    if (field_0x021e == 0) {
        iVar1 = headerTxtChangeAnm();
    } else {
        iVar1 = true;
    }

    bool iVar8 = true;
    bool iVar7 = true;
    bool iVar6 = true;
    bool iVar5 = true;

    if (field_0x00b8)
    {
        iVar8 = selectDataBaseMoveAnm();
    }

    if (field_0x0108 || field_0x0281) {
        iVar7 = yesnoMenuMoveAnm();
    }

    if (field_0x0360 || field_0x0283) {
        iVar6 = menuMoveAnm();
    }

    if (field_0x014a)
    {
        iVar5 = errorMoveAnm();
    }

    bool iVar2 = modoruTxtDispAnm();
    bool iVar3 = ketteiTxtDispAnm();
    bool iVar4 = true;
    if (field_0x0128 || mCpSel.isShow) {
        iVar4 = nameMoveAnm();
    }

    if (iVar1 == true && iVar8 == true && iVar7 == true && iVar6 == true && iVar5 == true &&
        iVar2 == true && iVar3 == true && iVar4 == true)
    {
        fileSel.Scr->clearAnmTransform();
        setWakuAnm();
        errorMoveAnmInitSet(0xb21, 0xb2b);
        if (field_0x0280) {
            yesnoMenuMoveAnmInitSet(0x473, 0x47d);
            ketteiTxtDispAnmInit(1);
        } else {
            ketteiTxtDispAnmInit(0);
        }
        field_0x021e = 1;
        mCardCheckProc = MEMCARDCHECKPROC_MSG_WINDOW_OPEN;
    }
}

void dFile_select_c::MemCardMsgWindowOpen() {
    bool iVar1 = errorMoveAnm();
    bool iVar3 = true;
    if (field_0x0280) {
        iVar3 = yesnoMenuMoveAnm();
    }
    bool iVar2 = ketteiTxtDispAnm();
    if (iVar1 == true && iVar3 == true && iVar2 == true) {
        if (field_0x0280) {
            yesnoCursorShow();
        }
        mCardCheckProc = mNextCardCheckProc;
    }
}

void dFile_select_c::MemCardMsgWindowClose() {
    bool errorRes = errorMoveAnm();
    bool menuMoveRes = true;
    bool textAnmRes = true;
    if (field_0x0108) {
        menuMoveRes = yesnoMenuMoveAnm();
        textAnmRes = ketteiTxtDispAnm();
    }
    if (errorRes == true && menuMoveRes == true && textAnmRes == true) {
        field_0x0280 = false;
        if (mWindowCloseMsgDispCb != NULL) {
            (this->*mWindowCloseMsgDispCb)();
        } else {
            mCardCheckProc = mNextCardCheckProc;
        }
    }
}

bool dFile_select_c::errYesNoSelect() {
    stick->checkTrigger();

    int touchNum = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touchNum = getTouchYesNo(tag);
    } else if (l_csr->m_touch_pane == NULL) {
        mTouchNum = 0xFF;
    } else {
        touchNum = mTouchNum;
    }

    if (dMw_A_TRIGGER() && field_0x0268 != 0xFF) {
        dMeter2Info_set2DVibrationM();
        if (field_0x0268 != 0) {
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, 0, 0, 0);
        } else {
            mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, 0, 0, 0);
        }
        mSelIcon->setAlphaRate(0.0f);
        return true;
    }

    if (touchNum != 0xFF) {
        bool isMoved = field_0x0268 != touchNum;
        field_0x0269 = field_0x0268;
        field_0x0268 = touchNum;
        if (isMoved) {
            dMeter2Info_set2DVibration();
            errCurMove(1);
        }
    } else if (dHdPad_isMenuRight()) {
        if (field_0x0268 != 0) {
            field_0x0269 = field_0x0268;
            field_0x0268 = field_0x0268 ^ 1;
            errCurMove(0);
        }
    } else if (dHdPad_isMenuLeft()) {
        if (field_0x0268 != 1) {
            field_0x0269 = field_0x0268;
            field_0x0268 = field_0x0268 ^ 1;
            errCurMove(0);
        }
    }
    return false;
}

void dFile_select_c::errCurMove(u8 param_1) {
    mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, 0, param_1, 0);
    yesnoSelectAnmSet();
    field_0x0272 = mCardCheckProc;
    mCardCheckProc = MEMCARDCHECKPROC_ERR_YESNO_CURSOR_MOVE_ANM;
}

void dFile_select_c::MemCardErrYesNoCursorMoveAnm() {
    bool moveRes = yesnoSelectMoveAnm();
    bool anmRes = yesnoWakuAlpahAnm(field_0x0269);
    if (moveRes == true && anmRes == true) {
        yesnoCursorShow();
        mCardCheckProc = field_0x0272;
    }
}

void dFile_select_c::errorTxtSet(u16 i_msgId) {
    if (i_msgId == 0xffff) {
        strcpy(mErrorMsgStringPtr[mErrorTxtDispIdx ^ 1], "");
    } else {
        fileSel.mMessageString->getString(
            i_msgId, (J2DTextBox*)mErrorMsgTxtPane[mErrorTxtDispIdx ^ 1]->getPanePtr(), NULL,
            fileSel.font[0], NULL, 0);
    }

    mErrorMsgTxtPane[mErrorTxtDispIdx]->alphaAnimeStart(0);
    mErrorMsgTxtPane[mErrorTxtDispIdx ^ 1]->alphaAnimeStart(0);
    field_0x0149 = 0;
}

bool dFile_select_c::errorTxtChangeAnm() {
    if (field_0x0149) {
        return true;
    }

    bool rv = false;
    bool animeRes1 = mErrorMsgTxtPane[mErrorTxtDispIdx]->alphaAnime(g_fsHIO.char_switch_frames, 0xff, 0, 0);
    bool animeRes2 = mErrorMsgTxtPane[mErrorTxtDispIdx ^ 1]->alphaAnime(g_fsHIO.char_switch_frames, 0, 0xff, 0);
    s32 timer = dMeter2Info_getMsgKeyWaitTimer();
    if (animeRes1 == true && animeRes2 == true && timer == 0) {
        mErrorTxtDispIdx ^= 1;
        field_0x0149 = 1;
        rv = true;
    }

    return rv;
}

bool dFile_select_c::fileRecScaleAnm() {
    bool var_r30 = mSelFilePanes[mSelectNum]->scaleAnime(g_fsHIO.select_icon_appear_frames, field_0x00c8[0], field_0x00d4[0], 0);
    return var_r30;
}

void dFile_select_c::fileRecScaleAnmInitSet2(f32 param_1, f32 param_2) {
    for (int i = 0; i < 4; i++) {
        field_0x00c8[i] = param_1;
        field_0x00d4[i] = param_2;
        if (i == mSelectNum) {
            if (param_1 > 0.0f) {
                field_0x00c8[i] = g_fsHIO.test_frame_counts[mSelectNum];
            }
            if (param_2 > 0.0f) {
                field_0x00d4[i] = g_fsHIO.test_frame_counts[mSelectNum];
            }
        }
        mSelFilePanes[i]->scaleAnimeStart(0);
    }
}

bool dFile_select_c::fileRecScaleAnm2() {
    bool scaleRes[4];
    for (int i = 0; i < 4; i++) {
        scaleRes[i] =
            mSelFilePanes[i]->scaleAnime(g_fsHIO.select_icon_appear_frames, field_0x00c8[i], field_0x00d4[i], 0);
    }

    if (scaleRes[0] == true && scaleRes[1] == true && scaleRes[2] == true) {
        return true;
    }

    return false;
}

bool dFile_select_c::fileInfoScaleAnm() {
    bool ret;

    if (field_0x0110 != field_0x0114) {
        if (field_0x0110 < field_0x0114) {
            field_0x0110 += 2;

            if (field_0x0110 > field_0x0114)
                field_0x0110 = field_0x0114;
        } else {
            field_0x0110 -= 2;

            if (field_0x0110 < field_0x0114)
                field_0x0110 = field_0x0114;
        }

        field_0x009c->setFrame(field_0x0110);
        mBaseSubPane->animationTransform();
        ret = false;
    }

    if (field_0x0110 == field_0x0114) {
        mBaseSubPane->setAnimation((J2DAnmTransform*)0);
        ret = true;
    }

    return ret;
}

void dFile_select_c::nameMoveAnmInitSet(int param_1, int param_2) {
    if (param_1 == 3359) {
        field_0x0128 = true;
        mpName->entryCursor();
    } else if (param_1 == 3369) {
        mpName->hideIcon();
    }
    mNameBasePane->setAnimation(field_0x0094);
    field_0x0120 = param_1;
    field_0x0124 = param_2;
    field_0x0094->setFrame(field_0x0120);
    mNameBasePane->animationTransform();
}

bool dFile_select_c::nameMoveAnm() {
    bool ret;
    if (field_0x0120 != field_0x0124) {
        if (field_0x0120 < field_0x0124) {
            field_0x0120 += 2;

            if (field_0x0120 > field_0x0124) {
                field_0x0120 = field_0x0124;
            }
        } else {
            field_0x0120 -= 2;

            if (field_0x0120 < field_0x0124) {
                field_0x0120 = field_0x0124;
            }
        }
        field_0x0094->setFrame(field_0x0120);
        mNameBasePane->animationTransform();
        ret = false;
    } else {
        mNameBasePane->setAnimation((J2DAnmTransform*)0);

        if (field_0x0124 == 0xd1f) {
            field_0x0128 = false;
            mpName->releaseCursor();
        }
        ret = true;
    }

    return ret;
}

void dFile_select_c::MemCardSaveDataClear() {
    field_0x03b4 = mDoMemCd_SaveSyncNAND();

    if (field_0x03b4 != 0) {
        mDoMemCd_Load(0, FALSE);
        mCardCheckProc = MEMCARDCHECKPROC_LOAD_WAIT;
    }
}

void dFile_select_c::setInitSaveData() {
    dComIfGs_setInitDataToCard(mSaveData, 0);
    mDoMemCdRWm_SetCheckSumGameData(mSaveData);
}

void dFile_select_c::dataSave() {
    mDoMemCd_save(mSelectNum, mSaveData, sizeof(mSaveData));
}

dFile_select3D_c::dFile_select3D_c() {
    mpSolidHeap = NULL;
    mpModel = NULL;
    field_0x03b8.y = 0.0f;
    field_0x03b8.x = 0.0f;
    field_0x03b8.z = 1.0f;
}

dFile_select3D_c::~dFile_select3D_c() {
    freeHeap();
}

void dFile_select3D_c::_create(u8 i_mirrorIdx, u8 i_maskIdx) {
    JKRHeap* ppHeap;

    mpSolidHeap = mDoExt_createSolidHeapFromGameToCurrent(&ppHeap, 0x25800, 32);
    JUT_ASSERT(8680, mpSolidHeap != NULL);

    field_0x03c4 = 0.0f;
    field_0x03c8 = 0.0f;
    mMirrorIdx = i_mirrorIdx;
    mMaskIdx = i_maskIdx;


    if (mMirrorIdx != 0) {
        createMirrorModel();
    }

    if (mMaskIdx != 0) {
        createMaskModel();
    }

    mpSolidHeap->adjustSize();
    mDoExt_setCurrentHeap(ppHeap);

    if (mpModel) {
        dKy_tevstr_init(&mTevstr, 0xFF, 0xFF);
        set_mtx();
    }
}

void dFile_select3D_c::_delete() {}

void dFile_select3D_c::freeHeap() {
    if (mpSolidHeap) {
        mDoExt_destroySolidHeap(mpSolidHeap);
        mpSolidHeap = NULL;
        mpModel = NULL;
    }
}

void dFile_select3D_c::_move() {
    if (!mpModel) {
        return;
    }

    cXyz stack_20;
    Vec stack_8 = mPaneMgr->getGlobalVtxCenter(true, 0);
    toItem3Dpos(oREG_F(0) + (stack_8.x + field_0x03b8.x), oREG_F(1) + (stack_8.y + field_0x03b8.y), oREG_F(2) + 720.0f, &stack_20);
    field_0x03a4.set(stack_20);
    field_0x03b0.set(0, 0, 0);
    animePlay();
    set_mtx();
}

void dFile_select3D_c::draw() {
    if (mpModel) {
        dComIfGd_setListItem3D();
        g_env_light.settingTevStruct(TEVSTR_TYPE_COLLECTION_MODEL, &field_0x03a4, &mTevstr);
        g_env_light.setLightTevColorType_MAJI(mpModel, &mTevstr);
        animeEntry();
        mDoExt_modelUpdateDL(mpModel);
        dComIfGd_setList();
    }
}

void dFile_select3D_c::setJ3D(char const* param_0, char const* param_1, char const* param_2) {
    JKRArchive* archive;
    J3DAnmBase* anmBase;
    void* bmdRes;
    J3DMaterialAnm* material;
    void* bckRes;
    void* brkRes;
    J3DModelData* modelData;

    archive = dComIfGp_getCollectResArchive();

    bmdRes = archive->getResource('BMD ', param_0);
    modelData = J3DModelLoaderDataBase::load(bmdRes, 0x51020010);
    JUT_ASSERT(8823, modelData != NULL);
    g_menu3DModel = true;

    for (u16 i = 0; i < modelData->getMaterialNum(); i++) {
        material = new J3DMaterialAnm();
        modelData->getMaterialNodePointer(i)->change();
        modelData->getMaterialNodePointer(i)->setMaterialAnm(material);
    }

    mpModel = new J3DModel(modelData, 0, 1);
    JUT_ASSERT(8836, mpModel != NULL);
    if (!g_mapNotMirrored) {
        dMenu_Collect3D_c::flipCullMode(mpModel);
    }

    if (param_1) {
        bckRes = archive->getResource('BCK ', param_1);
        anmBase = (J3DAnmTransform*)J3DAnmLoaderDataBase::load(bckRes);
        JUT_ASSERT(8846, anmBase != NULL);

        mBckAnm = new mDoExt_bckAnm();
        if (mBckAnm == NULL || !mBckAnm->init((J3DAnmTransform*)anmBase, 1, 2, 1.0f, 0, -1, false))
        {
            return;
        }
    }

    if (param_2) {
        brkRes = archive->getResource('BRK ', param_2);
        anmBase = (J3DAnmTevRegKey*)J3DAnmLoaderDataBase::load(brkRes);
        JUT_ASSERT(8859, anmBase != NULL);
        ((J3DAnmTevRegKey*)anmBase)->searchUpdateMaterialID(modelData);

        mBrkAnm = new mDoExt_brkAnm();
        if (mBrkAnm == NULL ||
            !mBrkAnm->init(modelData, (J3DAnmTevRegKey*)anmBase, -1, 2, 1.0f, 0, -1))
        {
            return;
        }
    }
}

void dFile_select3D_c::set_mtx() {
    cXyz stack_8;
    f32 tmp = mPane->getScaleX();
    if (tmp <= 0.1f) {
        tmp = 0.0f;
    }

    stack_8.x = stack_8.y = stack_8.z = tmp * (field_0x03b8.z + oREG_F(3));
    mDoMtx_stack_c::transS(field_0x03a4.x, field_0x03a4.y, field_0x03a4.z);
    mDoMtx_stack_c::XYZrotM(field_0x03b0.x, field_0x03b0.y, field_0x03b0.z);
    mpModel->setBaseScale(stack_8);
    mpModel->setBaseTRMtx(mDoMtx_stack_c::get());
}

void dFile_select3D_c::animePlay() {
    if (mBrkAnm) {
        field_0x03c4 += oREG_S(0) + 1;
        if (field_0x03c4 >= mBrkAnm->getEndFrame()) {
            field_0x03c4 -= mBrkAnm->getEndFrame();
        }
        mBrkAnm->setFrame(field_0x03c4);
        mBrkAnm->play();
    }
    if (mBckAnm) {
        field_0x03c8 += oREG_S(1) + 1;
        if (field_0x03c8 >= mBckAnm->getEndFrame()) {
            field_0x03c8 -= mBckAnm->getEndFrame();
        }
        mBckAnm->setFrame(field_0x03c8);
        mBckAnm->play();
    }
}

void dFile_select3D_c::animeEntry() {
    if (mBrkAnm) {
        mBrkAnm->entry(mpModel->getModelData());
    }

    if (mBckAnm) {
        mBckAnm->entry(mpModel->getModelData());
    }
}

void dFile_select3D_c::createMaskModel() {
    const static f32 m_kamen_offset_x[5] = {0.0f, -25.0f, -25.0f, -25.0f, -25.0f};
    const static f32 m_kamen_offset_y[5] = {0.0f, 0.0f, 0.0f, 5.0f, 5.0f};
    const static f32 m_kamen_scale[5] = {2.0f, 2.0f, 2.0f, 1.6f, 1.6f};
    static const char* bck_name[4] = {
        "md_mask_parts_spin_1.bck",
        "md_mask_parts_spin_2.bck",
        "md_mask_parts_spin_3.bck",
        "md_mask_parts_spin_4.bck",
    };
    static const char* brk_name[4] = {
        "md_mask_parts_spin_1.brk",
        "md_mask_parts_spin_2_3.brk",
        "md_mask_parts_spin_2_3.brk",
        "md_mask_parts_spin_4.brk",
    };

    field_0x03b8.x = m_kamen_offset_x[mMaskIdx];
    field_0x03b8.y = m_kamen_offset_y[mMaskIdx];
    field_0x03b8.z = m_kamen_scale[mMaskIdx];
    field_0x03a4.set(0.0f, 0.0f, 0.0f);
    field_0x03b0.set(0, 0, 0);
    mpModel = NULL;
    mBckAnm = NULL;
    mBrkAnm = NULL;
    if (mMaskIdx == 0) {
        return;
    }
    setJ3D("md_mask_UI.bmd", bck_name[mMaskIdx - 1], brk_name[mMaskIdx - 1]);
    switch (mMaskIdx) {
    case 1:
        mpModel->getModelData()->getMaterialNodePointer(0)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(1)->getShape()->hide();
    case 2:
        mpModel->getModelData()->getMaterialNodePointer(2)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(3)->getShape()->hide();
    case 3:
        mpModel->getModelData()->getMaterialNodePointer(6)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(7)->getShape()->hide();
    }
}

void dFile_select3D_c::createMirrorModel() {
    const static f32 m_mirror_offset_x[5] = {0.0f, -25.0f, -25.0f, -25.0f, -25.0f};
    const static f32 m_mirror_offset_y[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    const static f32 m_mirror_scale[5] = {0.6f, 0.6f, 0.6f, 0.6f, 0.6f};
    static const char* bck_name[4] = {
        "kageri_mirrer_spin_1.bck",
        "kageri_mirrer_spin_2.bck",
        "kageri_mirrer_spin_3.bck",
        "kageri_mirrer_spin_4.bck",
    };
    static const char* brk_name[4] = {
        "kageri_mirrer_spin_1.brk",
        "kageri_mirrer_spin_2_3_4.brk",
        "kageri_mirrer_spin_2_3_4.brk",
        "kageri_mirrer_spin_2_3_4.brk",
    };

    field_0x03b8.x = m_mirror_offset_x[mMirrorIdx];
    field_0x03b8.y = m_mirror_offset_y[mMirrorIdx];
    field_0x03b8.z = m_mirror_scale[mMirrorIdx];
    field_0x03a4.set(0.0f, 0.0f, 0.0f);
    field_0x03b0.set(0, 0, 0);
    mpModel = NULL;
    mBckAnm = NULL;
    mBrkAnm = NULL;
    if (mMirrorIdx == 0) {
        return;
    }
    setJ3D("kageri_mirrer_UI.bmd", bck_name[mMirrorIdx - 1], brk_name[mMirrorIdx - 1]);
    switch (mMirrorIdx) {
    case 1:
        mpModel->getModelData()->getMaterialNodePointer(4)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(5)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(6)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(7)->getShape()->hide();
    case 2:
        mpModel->getModelData()->getMaterialNodePointer(8)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(9)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(10)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(11)->getShape()->hide();
    case 3:
        mpModel->getModelData()->getMaterialNodePointer(12)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(13)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(14)->getShape()->hide();
        mpModel->getModelData()->getMaterialNodePointer(15)->getShape()->hide();
    }
}

#pragma push
#pragma optimization_level 2
void dFile_select3D_c::toItem3Dpos(f32 param_0, f32 param_1, f32 param_2, cXyz* param_3) {
    Mtx adStack_98;
    Mtx auStack_c8;
    param_0 = (2.0f * ((param_0 - mDoGph_gInf_c::getMinXF()) / mDoGph_gInf_c::getWidthF()) - 1.0f);
    param_1 = (2.0f * ((param_1 - -100.0f) / FB_HEIGHT_BASE) - 1.0f);
    calcViewMtx(adStack_98);
    cMtx_inverse(adStack_98, auStack_c8);
    f32 tangent = std::tan(M_PI / 8.0f);
    f32 dVar12 = -param_2;
    cXyz cStack_d4((param_0 * param_2) * (mDoGph_gInf_c::getAspect() * tangent),
                   (tangent * (param_1 * dVar12)), dVar12);
    cMtx_multVec(auStack_c8, &cStack_d4, param_3);
}
#pragma pop

void dFile_select3D_c::calcViewMtx(Mtx param_0) {
    cXyz pos1(0.0f, 0.0f, -1000.0f);
    cXyz pos2(0.0f, 1.0f, 0.0f);
    cMtx_lookAt(param_0, &pos1, &cXyz::Zero, &pos2, 0);
    // HD: the picture is mirrored in the console's own mode
    if (!g_mapNotMirrored) {
        mDoMtx_stack_c::scaleS(-1.0f, 1.0f, 1.0f);
        mDoMtx_concat(mDoMtx_stack_c::get(), param_0, param_0);
    }
}

// HD: from here on new, the names are ours

static void contAnmStep(int* io_frame, int i_frameMax) {
    if (*io_frame < i_frameMax) {
        *io_frame += 2;
        if (*io_frame > i_frameMax) {
            *io_frame = i_frameMax;
        }
    } else {
        *io_frame -= 2;
        if (*io_frame < i_frameMax) {
            *io_frame = i_frameMax;
        }
    }
}

void dFile_select_c::msgTxtSet(u16 i_msgId) {
    if (i_msgId == 0xffff) {
        mMsgTxt->hide();
    } else {
        mMsgTxt->show();
        fileSel.mMessageString->getString(i_msgId, mMsgTxt, NULL, mMsgTxt->getFont(), NULL, 0);
    }
}

void dFile_select_c::msgMoveAnmInitSet(int i_frame, int i_frameMax) {
    mMsgBckFrame = i_frame;
    mMsgBckFrameMax = i_frameMax;
    mMsgBck->setFrame(mMsgBckFrame);
    mMsgSel.ScrMsg->animationTransform();
}

bool dFile_select_c::msgMoveAnm() {
    if (mMsgBckFrame == mMsgBckFrameMax) {
        return true;
    }

    contAnmStep(&mMsgBckFrame, mMsgBckFrameMax);
    mMsgBck->setFrame(mMsgBckFrame);
    mMsgSel.ScrMsg->animationTransform();
    return false;
}

void dFile_select_c::contMoveAnmInitSet(int i_frame, int i_frameMax) {
    mContBckFrame = i_frame;
    mContBckFrameMax = i_frameMax;
    mContBck->setFrame(mContBckFrame);
    mContSel.ScrCont->animationTransform();
}

bool dFile_select_c::contMoveAnm() {
    if (mContBckFrame == mContBckFrameMax) {
        return true;
    }

    contAnmStep(&mContBckFrame, mContBckFrameMax);
    mContBck->setFrame(mContBckFrame);
    mContSel.ScrCont->animationTransform();
    return false;
}

void dFile_select_c::contCursorShow() {
    Vec pos = mContSelPane[mContNum]->getGlobalVtxCenter(mContSelPane[mContNum]->getPanePtr(), true, 0);
    mSelIcon->setPos(pos.x - 6.5f, pos.y, mContSelPane[mContNum]->getPanePtr(), true);
    mSelIcon->setAlphaRate(1.0f);
    mSelIcon->setParam(0.96f, 0.94f, 0.03f, 0.7f, 0.7f);
}

void dFile_select_c::fileInfoScaleAnmInitSet(int i_frame, int i_frameMax) {
    mBaseSubPane->setAnimation(field_0x009c);
    field_0x0110 = i_frame;
    field_0x0114 = i_frameMax;
    field_0x009c->setFrame(field_0x0110);
    mBaseSubPane->animationTransform();
}

// the pane under the touch or the pointer
bool dFile_select_c::getTouchTag(u64* o_tag) {
    if (l_csr->m_pointed_obj == NULL) {
        return false;
    }

    J2DPane* pane = ((dCsr_mng_c::bloObj_c*)l_csr->m_pointed_obj)->m_pane_handle;
    if (pane == NULL) {
        return false;
    }

    *o_tag = pane->mInfoTag;
    return true;
}

int dFile_select_c::getTouchFile(u64 i_tag) {
    static u64 const l_fileTag[4] = {MULTI_CHAR('N_sel_00'), MULTI_CHAR('N_sel_01'), MULTI_CHAR('N_sel_02'), MULTI_CHAR('N_sel_03')};

    for (int i = 0; i < 4; i++) {
        if (i_tag == l_fileTag[i]) {
            mTouchNum = i;
            return i;
        }
    }

    mTouchNum = 0xFF;
    return 0xFF;
}

int dFile_select_c::getTouchCont(u64 i_tag) {
    static u64 const l_contTag[2] = {MULTI_CHAR('N_cont_1'), MULTI_CHAR('N_cont_2')};

    for (int i = 0; i < 2; i++) {
        if (i_tag == l_contTag[i]) {
            mTouchNum = i;
            return i;
        }
    }

    mTouchNum = 0xFF;
    return 0xFF;
}

int dFile_select_c::getTouchMenu(u64 i_tag) {
    static u64 const l_menuTag[3] = {MULTI_CHAR('N_w_sta'), MULTI_CHAR('N_w_del'), MULTI_CHAR('N_w_cop')};

    for (int i = 0; i < 3; i++) {
        if (i_tag == l_menuTag[i]) {
            mTouchNum = i;
            return i;
        }
    }

    mTouchNum = 0xFF;
    return 0xFF;
}

int dFile_select_c::getTouchCopy(u64 i_tag) {
    static u64 const l_copyTag[2] = {MULTI_CHAR('N_sel_1'), MULTI_CHAR('N_sel_2')};

    for (int i = 0; i < 2; i++) {
        if (i_tag == l_copyTag[i]) {
            mTouchNum = i;
            return i;
        }
    }

    mTouchNum = 0xFF;
    return 0xFF;
}

int dFile_select_c::getTouchYesNo(u64 i_tag) {
    static u64 const l_yesNoTag[2] = {MULTI_CHAR('N_no'), MULTI_CHAR('N_w_yes')};

    for (int i = 0; i < 2; i++) {
        if (i_tag == l_yesNoTag[i]) {
            mTouchNum = i;
            return i;
        }
    }

    mTouchNum = 0xFF;
    return 0xFF;
}

// waits for the sound, then opens the electronic manual
void dFile_select_c::manualOpen() {
    if (--mFadeTimer == 0) {
        SYSSwitchToEManual();
        mDataSelProc = DATASELPROC_DATA_SELECT;
    }
}

void dFile_select_c::screenSetStamp() {
    mpStamp = new dMenu_Stamp_c(1, 1);
}

void dFile_select_c::reloadWait() {
    int slot;
    s32 result = mDoMemCd_LoadSync(&slot, mSaveData, sizeof(mSaveData));

    if (result != 0) {
        if (result == 1 && mDoMemCdRWm_TestCheckSumGameData(mSaveData)) {
            getSave().initHd();
            setSaveDataToGame();
            g_mapNotMirrored = !dComIfGs_getHeroMode();
            mIsSelectEnd = 1;
        } else {
            mIsNoData[slot] = 1;
            mIsDataNew[slot] = 0;
            mIsSelectEnd = 2;
        }
    }
}

// HD: back from the question whether the name is right
void dFile_select_c::nameInputCancelMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isYesnoMenuMove = yesnoMenuMoveAnm();
    bool isNameMove = nameMoveAnm();
    bool isModoruTxtDisp = modoruTxtDispAnm();
    bool isMsgMove = msgMoveAnm();
    if (isHeaderTxtChange && isYesnoMenuMove && isNameMove && isModoruTxtDisp && isMsgMove) {
        yesnoCursorShow();
        mDataSelProc = DATASELPROC_YES_NO_SELECT;
    }
}

dDlst_FileSelPo_c::dDlst_FileSelPo_c() {
    JUtility::TColor black(0, 0, 0, 0);
    JUtility::TColor white(0, 0, 0, 0xFF);
    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackPict = new J2DPicture(timg);
    mpBlackPict->setBlackWhite(black, white);
    mBlackAlpha = 0;
}

void dFile_select_c::stampMove() {
    switch (mpStamp->mStatus) {
    case 0:
        mpStamp->setStampFlags(mFileInfo[mSelectNum]->mStampFlags);
        mpStamp->_open();
        break;
    case 1:
        mSelIcon->setAlphaRate(0.0f);
        mpFileSelect3d->drawOff();
        mpStamp->_move();
        break;
    case 2:
        mpStamp->_close();
        menuCursorShow();
        mDataSelProc = DATASELPROC_MENU_SELECT;
        break;
    }
}

// HD: new, what is in the buffer becomes the running game
void dFile_select_c::setSaveDataToGame() {
    if (mUseType == 1) {
        strcpy(dComIfGs_getPlayerName(), getSave().getPlayer().getPlayerInfo().getPlayerName());
        strcpy(dComIfGs_getHorseName(), getSave().getPlayer().getPlayerInfo().getHorseName());
    } else {
        dComIfGs_init();
        mDoMemCdRWm_SetCheckSumGameData(mSaveData);
        dComIfGs_setCardToMemory(mSaveData, 0);
    }

    dComIfGs_setDataNum(mSelectNum);
}

void dFile_select_c::toNameSelect() {
    mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
    mSelIcon->setAlphaRate(0.0f);
    yesnoMenuMoveAnmInitSet(1149, 1139);
    msgMoveAnmInitSet(2859, 2849);
    headerTxtSet(901, 1, 0);
    nameMoveAnmInitSet(3359, 3369);
    mDataSelProc = DATASELPROC_TO_NAME_MOVE2;
}

void dFile_select_c::setAcceptTxt(u32 i_msgId) {
    if (i_msgId == 0) {
        strcpy(mAcceptTxt[0]->getStringPtr(), "");
        strcpy(mAcceptTxt[1]->getStringPtr(), "");
        mAcceptBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0x80, 0x80, 0x80, 0xff));
    } else {
        dMeter2Info_getStringKanji(i_msgId, mAcceptTxt[0]->getStringPtr(), NULL);
        dMeter2Info_getStringKanji(i_msgId, mAcceptTxt[1]->getStringPtr(), NULL);
        mAcceptBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0xff, 0xff, 0xff, 0xff));
    }
}

void dFile_select_c::setBackTxt(u32 i_msgId) {
    if (i_msgId == 0) {
        strcpy(mBackTxt[0]->getStringPtr(), "");
        strcpy(mBackTxt[1]->getStringPtr(), "");
        mBackBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0x80, 0x80, 0x80, 0xff));
    } else {
        dMeter2Info_getStringKanji(i_msgId, mBackTxt[0]->getStringPtr(), NULL);
        dMeter2Info_getStringKanji(i_msgId, mBackTxt[1]->getStringPtr(), NULL);
        mBackBtn->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0xff, 0xff, 0xff, 0xff));
    }
}

void dDlst_FileSelIc_c::draw() {
    ScrGuide->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
}

void dDlst_FileSelCs_c::draw() {
    ScrCont->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
}

// HD: new, the guide with the A and B buttons
void dFile_select_c::screenSetGuide() {
    mGuideSel.ScrGuide = new J2DScreen();
    mGuideSel.ScrGuide->setPriority("zelda_file_select_icon_parts_revo.blo", 0x20000, mpArchive);

    mGuideAbtnPane = new CPaneMgr(mGuideSel.ScrGuide, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mGuideAbtnPane->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX, g_drawHIO.mCollectScreen.mButtonAPosY);
    mGuideAbtnPane->scale(g_drawHIO.mCollectScreen.mButtonAScale, g_drawHIO.mCollectScreen.mButtonAScale);

    mGuideAtxtPane = new CPaneMgr(mGuideSel.ScrGuide, MULTI_CHAR('a_text_n'), 0, NULL);
    mGuideAtxtPane->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX, g_drawHIO.mCollectScreen.mButtonATextPosY);
    mGuideAtxtPane->scale(g_drawHIO.mCollectScreen.mButtonATextScale, g_drawHIO.mCollectScreen.mButtonATextScale);

    // B is moved like A
    mGuideBbtnPane = new CPaneMgr(mGuideSel.ScrGuide, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mGuideBbtnPane->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX, g_drawHIO.mCollectScreen.mButtonAPosY);
    mGuideBbtnPane->scale(g_drawHIO.mCollectScreen.mButtonAScale, g_drawHIO.mCollectScreen.mButtonAScale);

    mGuideBtxtPane = new CPaneMgr(mGuideSel.ScrGuide, MULTI_CHAR('b_text_n'), 0, NULL);
    mGuideBtxtPane->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX, g_drawHIO.mCollectScreen.mButtonATextPosY);
    mGuideBtxtPane->scale(g_drawHIO.mCollectScreen.mButtonATextScale, g_drawHIO.mCollectScreen.mButtonATextScale);

    dPaneClass_showNullPane(mGuideSel.ScrGuide);

    mAcceptTxt[0] = (J2DTextBox*)mGuideSel.ScrGuide->search(MULTI_CHAR('cont_at1'));
    mBackTxt[0] = (J2DTextBox*)mGuideSel.ScrGuide->search(MULTI_CHAR('cont_bt1'));
    mAcceptBtn = (J2DPicture*)mGuideSel.ScrGuide->search(MULTI_CHAR('a_btn_cp'));
    mBackBtn = (J2DPicture*)mGuideSel.ScrGuide->search(MULTI_CHAR('b_btn_cp'));
    mAcceptTxt[0]->setFont(mDoExt_getMesgFont());
    mBackTxt[0]->setFont(mDoExt_getMesgFont());
    mAcceptTxt[0]->setString(0x20, "");
    mBackTxt[0]->setString(0x20, "");

    mAcceptTxt[1] = (J2DTextBox*)mGuideSel.ScrGuide->search(MULTI_CHAR('cont_at'));
    mBackTxt[1] = (J2DTextBox*)mGuideSel.ScrGuide->search(MULTI_CHAR('cont_bt'));
    mAcceptBtn = (J2DPicture*)mGuideSel.ScrGuide->search(MULTI_CHAR('a_btn_cp'));
    mBackBtn = (J2DPicture*)mGuideSel.ScrGuide->search(MULTI_CHAR('b_btn_cp'));
    mAcceptTxt[1]->setFont(mDoExt_getMesgFont());
    mBackTxt[1]->setFont(mDoExt_getMesgFont());
    mAcceptTxt[1]->setString(0x20, "");
    mBackTxt[1]->setString(0x20, "");
}

// HD: new, the message window
void dFile_select_c::screenSetMsg() {
    mMsgSel.ScrMsg = new J2DScreen();
    mMsgSel.ScrMsg->setPriority("zelda_file_select_popup.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mMsgSel.ScrMsg);

    void* bck = JKRGetNameResource("zelda_file_select_popup.bck", mpArchive);
    mMsgBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mMsgBck->searchUpdateMaterialID(mMsgSel.ScrMsg);

    mMsgBasePane = new CPaneMgr(mMsgSel.ScrMsg, MULTI_CHAR('Nm_02'), 0, NULL);
    mMsgBasePane->setAlphaRate(0.0f);
    mMsgSel.ScrMsg->setAnimation(mMsgBck);
    mMsgBck->setFrame(2849.0f);
    mMsgSel.ScrMsg->animationTransform();

    if (dComIfGp_getLanguage() != 0) {
        mMsgSel.ScrMsg->search(MULTI_CHAR('w_msg_jp'))->hide();
        mMsgTxt = (J2DTextBox*)mMsgSel.ScrMsg->search(MULTI_CHAR('ms_for_2'));
        mMsgTxt->setString(0x200, "");
        mMsgTxt->setFont(mDoExt_getMesgFont());
    } else {
        mMsgTxt = (J2DTextBox*)mMsgSel.ScrMsg->search(MULTI_CHAR('w_msg_jp'));
        mMsgSel.ScrMsg->search(MULTI_CHAR('ms_for_2'))->hide();
        mMsgTxt->setString(0x200, "");
        mMsgTxt->setFont(mDoExt_getMesgFont());
    }
}

// HD: new, which controller plays: the GamePad or the Pro Controller
void dFile_select_c::screenSetCont() {
    static u32 l_msgNum[2] = {0x142, 0x143};
    static u64 l_tagNameJ[2] = {MULTI_CHAR('conj1'), MULTI_CHAR('conj2')};
    static u64 l_tagNameU[2] = {MULTI_CHAR('conf1'), MULTI_CHAR('conf2')};

    mContSel.ScrCont = new J2DScreen();
    mContSel.ScrCont->setPriority("zelda_file_select_controller.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mContSel.ScrCont);

    l_contObj = new dCsr_mng_c::bloObj_c();
    l_contObj->create(mContSel.ScrCont, 2, 6, 0);
    dCsr_mng_c::entryObj(l_contObj);

    void* bck = JKRGetNameResource("zelda_file_select_controller.bck", mpArchive);
    mContBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(bck);
    mContBck->searchUpdateMaterialID(mContSel.ScrCont);
    mContPane = mContSel.ScrCont->search(MULTI_CHAR('Nm_02'));
    mContSel.ScrCont->setAnimation(mContBck);
    mContBck->setFrame(10.0f);
    mContSel.ScrCont->animationTransform();

    mContSelPane[0] = new CPaneMgr(mContSel.ScrCont, MULTI_CHAR('cont_1'), 0, NULL);
    mContSelPane[1] = new CPaneMgr(mContSel.ScrCont, MULTI_CHAR('cont_2'), 0, NULL);
    mContBgPane[0] = new CPaneMgr(mContSel.ScrCont, MULTI_CHAR('bgon1'), 0, NULL);
    mContBgPane[1] = new CPaneMgr(mContSel.ScrCont, MULTI_CHAR('bgon2'), 0, NULL);
    mContBgPane[0]->setAlpha(0);
    mContBgPane[1]->setAlpha(0);

    char textBuf[0x40];
    if (dComIfGp_getLanguage() != 0) {
        for (int i = 0; i < 2; i++) {
            mContSel.ScrCont->search(l_tagNameJ[i])->hide();
            fopMsgM_messageGet(textBuf, l_msgNum[i]);
            ((J2DTextBox*)mContSel.ScrCont->search(l_tagNameU[i]))->setString(textBuf);
            ((J2DTextBox*)mContSel.ScrCont->search(l_tagNameU[i]))->setFont(mDoExt_getMesgFont());
        }
    } else {
        for (int i = 0; i < 2; i++) {
            mContSel.ScrCont->search(l_tagNameU[i])->hide();
            fopMsgM_messageGet(textBuf, l_msgNum[i]);
            ((J2DTextBox*)mContSel.ScrCont->search(l_tagNameJ[i]))->setString(textBuf);
            ((J2DTextBox*)mContSel.ScrCont->search(l_tagNameJ[i]))->setFont(mDoExt_getMesgFont());
        }
    }
}

// HD: new, the choice of the controller comes in
void dFile_select_c::contSelectInit() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isContMove = contMoveAnm();
    bool isSelAlpha = mContBgPane[mContNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0, 0xff, 1);
    bool isLastAlpha = mContBgPane[mLastContNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0xff, 0, 1);

    if (isHeaderTxtChange && isContMove && isSelAlpha && isLastAlpha) {
        setAcceptTxt(0x40C);
        contCursorShow();
        mDataSelProc = DATASELPROC_CONT_SELECT;
    }
}

inline void dFile_select_c::contSelectAnmSet() {
    if (mContNum == 1) {
        contMoveAnmInitSet(39, 30);
    } else {
        contMoveAnmInitSet(30, 39);
    }
    mContBgPane[mContNum]->alphaAnimeStart(0);
    mContBgPane[mLastContNum]->alphaAnimeStart((255 - mContBgPane[mLastContNum]->getAlpha()) *
                                               g_msHIO.mEffectDispFrames / 255);
    mDataSelProc = DATASELPROC_CONT_SELECT_MOVE_ANM;
}

// HD: new
void dFile_select_c::contSelect() {
    mContBgPane[mContNum]->alphaAnimeLoop(0x3c, 0xff, 0x80, 0);
    stick->checkTrigger();

    int touchNum = 0xFF;
    u64 tag;
    if (getTouchTag(&tag)) {
        touchNum = getTouchCont(tag);
    } else if (l_csr->m_touch_pane == NULL) {
        mTouchNum = 0xFF;
    } else {
        touchNum = mTouchNum;
    }

    if (mContNum != 0xFF && (dMw_A_TRIGGER() || (mTouchNum == mContNum && l_csr->isTouchEnd()))) {
        dMeter2Info_set2DVibrationM();
        if (mContNum == 0) {
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            dHdController_c::getInstance()->select(dHdController_c::DRC_e);
            contMoveAnmInitSet(19, 10);
            mDataSelProc = DATASELPROC_CONT_TO_DATA_SELECT;
            mSelIcon->setAlphaRate(0.0f);
        } else if (!dHdController_c::getInstance()->isConnected(dHdController_c::PRO_e)) {
            // asks for the Pro Controller
            mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
            msgTxtSet(0x156);
            mMsgBasePane->alphaAnimeStart(0);
            msgMoveAnmInitSet(2849, 2859);
            mDataSelProc = DATASELPROC_CONT_TO_MANUAL;
            mSelIcon->setAlphaRate(0.0f);
        } else {
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            dHdController_c::getInstance()->select(dHdController_c::HYBRID_PRO_e);
            contMoveAnmInitSet(59, 50);
            mDataSelProc = DATASELPROC_CONT_TO_DATA_SELECT;
            mSelIcon->setAlphaRate(0.0f);
        }
    } else if (touchNum != 0xFF) {
        bool isMoved = mContNum != touchNum;
        mLastContNum = mContNum;
        mContNum = touchNum;
        if (isMoved) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 1, 0);
            dMeter2Info_set2DVibration();
            contSelectAnmSet();
        }
    } else if (dHdPad_isMenuRight()) {
        if (mContNum == 0) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mLastContNum = mContNum;
            mContNum = 1;
            contSelectAnmSet();
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mContNum == 1) {
            mDoAud_seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0);
            mLastContNum = mContNum;
            mContNum = 0;
            contSelectAnmSet();
        }
    }
}

// HD: new
void dFile_select_c::contSelectMoveAnm() {
    bool isContMove = contMoveAnm();
    bool isSelAlpha = mContBgPane[mContNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0, 0xff, 1);
    bool isLastAlpha = mContBgPane[mLastContNum]->alphaAnime(g_fsHIO.base_effect_appear_frames, 0xff, 0, 1);

    if (isContMove && isSelAlpha && isLastAlpha) {
        contCursorShow();
        mDataSelProc = DATASELPROC_CONT_SELECT;
    }
}

// HD: new
void dFile_select_c::contToDataSelect() {
    if (contMoveAnm()) {
        mCardCheckProc = MEMCARDCHECKPROC_STAT_CHECK;
        mDataSelProc = DATASELPROC_MEMCARD_CHECK_MAIN;
    }
}

// HD: new, the window that asks for the Pro Controller opens
void dFile_select_c::contToManual() {
    bool isMsgMove = msgMoveAnm();
    bool isMsgAlpha = mMsgBasePane->alphaAnime(10, 0, 0xff, 1);

    if (isMsgMove && isMsgAlpha) {
        setAcceptTxt(0);
        setBackTxt(0x3F9);
        mDataSelProc = DATASELPROC_CONT_DATA_MOVE;
    }
}

// HD: new, waits until the Pro Controller is there or the player goes back
void dFile_select_c::contDataMove() {
    stick->checkTrigger();

    if (dMw_B_TRIGGER()) {
        mDoAud_seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0);
        mMsgBasePane->alphaAnimeStart(0);
        msgMoveAnmInitSet(2859, 2849);
        mIsContFound = false;
        mDataSelProc = DATASELPROC_CONT_DATA_MOVE_WAIT;
    } else if (dHdController_c::getInstance()->isConnected(dHdController_c::PRO_e)) {
        mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        dHdController_c::getInstance()->select(dHdController_c::HYBRID_PRO_e);
        mMsgBasePane->alphaAnimeStart(0);
        msgMoveAnmInitSet(2859, 2849);
        mIsContFound = true;
        mDataSelProc = DATASELPROC_CONT_DATA_MOVE_WAIT;
    }
}

// HD: new
void dFile_select_c::contDataMoveWait() {
    bool isMsgMove = msgMoveAnm();
    bool isMsgAlpha = mMsgBasePane->alphaAnime(10, 0xff, 0, 1);

    if (isMsgMove && isMsgAlpha) {
        if (mIsContFound) {
            contMoveAnmInitSet(59, 50);
            mDataSelProc = DATASELPROC_CONT_TO_DATA_SELECT;
        } else {
            setAcceptTxt(0x40C);
            setBackTxt(0);
            contCursorShow();
            mDataSelProc = DATASELPROC_CONT_SELECT;
        }
    }
}

// HD: new, from the slots back to the choice of the controller
void dFile_select_c::menuToContMove() {
    bool isHeaderTxtChange = headerTxtChangeAnm();
    bool isBaseMove = selectDataBaseMoveAnm();

    if (isHeaderTxtChange && isBaseMove) {
        setBackTxt(0);
        if (dHdController_c::getInstance()->getType() != dHdController_c::HYBRID_PRO_e) {
            mContNum = 0;
            mLastContNum = 1;
            contMoveAnmInitSet(10, 19);
        } else {
            mLastContNum = 0;
            mContNum = 1;
            contMoveAnmInitSet(50, 59);
        }
        mContBgPane[0]->alphaAnimeStart(0);
        mContBgPane[1]->alphaAnimeStart(0);
        // until the choice is made both of them work
        dHdController_c::getInstance()->select(dHdController_c::HYBRID_ALL_e);
        mDataSelProc = DATASELPROC_CONT_SELECT_INIT;
    }
}

// HD: new, after the question about the Hero mode
void dFile_select_c::gameStart() {
    mDoAud_seStart(Z2SE_ENTER_GAME, NULL, 0, 0);
    setSaveDataToGame();
    dComIfGp_setHeartColorChange(false);

    if (field_0x0268 == 0) {
        dComIfGs_getSaveData()->getPlayer().getPlayerInfo().setHeroMode(true);
        g_mapNotMirrored = false;
    } else {
        dComIfGs_getSaveData()->getPlayer().getPlayerInfo().setHeroMode(false);
    }
    mSelIcon->setAlphaRate(0.0f);
    modoruTxtDispAnmInit(0);
    ketteiTxtDispAnmInit(0);
    yesnoMenuMoveAnmInitSet(1149, 1139);
    msgMoveAnmInitSet(2859, 2849);
    mDataSelProc = DATASELPROC_NEXT_MODE_WAIT;
}
