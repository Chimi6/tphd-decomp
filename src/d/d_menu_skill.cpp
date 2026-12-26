/**
 * d_menu_skill.cpp
 * Menu - Hidden Skills
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_skill.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "d/d_com_inf_game.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_lib.h"
#include "d/d_select_cursor.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include <cstring>

typedef void (dMenu_Skill_c::*initFunc)();
static initFunc map_init_process[] = {
    &dMenu_Skill_c::wait_init,
};

typedef void (dMenu_Skill_c::*moveFunc)();
static moveFunc map_move_process[] = {
    &dMenu_Skill_c::wait_move,
};

// HD: cursor for the GamePad
static dComIfG_inf_c::baseCsr_c* l_anmCsr;
static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_bloObj;

dMenu_Skill_c::dMenu_Skill_c(JKRExpHeap* i_heap, STControl* i_stcontrol, CSTControl* i_cstcontrol) {
    dMw_openMenuUi();
    mpHeap = i_heap;
    mpArchive = NULL;
    mpMount = NULL;
    mpStick = i_stcontrol;
    mpCStick = i_cstcontrol;
    mStatus = 1;
    mProcess = PROC_WAIT;
    mFrame = 0;
    mStringID = 0;
    mProcFrame = 0;
    mIndex = 0;
    mReadIndex = 255;
    mReadStatus = READ_CLOSED;
    mTouchIndex = 255;
    mLastTouchIndex = 255;
    skill_init_calc();
    mPosX = 0.0f;
    mBarScale[1] = 1.0f;
    mBarScale[0] = 1.0f;
}

dMenu_Skill_c::~dMenu_Skill_c() {
    dMw_closeMenuUi();

    delete mpDrawCursor;
    mpDrawCursor = NULL;

    delete mpString;
    mpString = NULL;

    delete mpMenuScreen;
    mpMenuScreen = NULL;

    delete mpLetterScreen;
    mpLetterScreen = NULL;

    delete mpTextPane;
    mpTextPane = NULL;

    delete mpExpName;
    mpExpName = NULL;

    delete mpTextParent;
    mpTextParent = NULL;

    dCsr_mng_c::releaseObj(l_bloObj);
    delete l_bloObj;
    l_bloObj = NULL;

    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;

    delete l_anmCsr;
    l_anmCsr = NULL;

    delete mpBlackTex;
    mpBlackTex = NULL;

    delete mpParent;
    mpParent = NULL;

    for (int i = 0; i < 7; i++) {
        delete mpLetterParent[i];
        mpLetterParent[i] = NULL;
    }

    delete mpIconScreen;
    mpIconScreen = NULL;

    for (int i = 0; i < 2; i++) {
        if (mpButtonAB[i] != NULL) {
            delete mpButtonAB[i];
            mpButtonAB[i] = NULL;
        }
        if (mpButtonText[i] != NULL) {
            delete mpButtonText[i];
            mpButtonText[i] = NULL;
        }
    }

    if (mpMount != NULL) {
        mpMount->getArchive()->unmount();
        delete mpMount;
        mpMount = NULL;
    }

    if (mpArchive != NULL) {
        mpArchive->unmount();
        mpArchive = NULL;
    }
}

void dMenu_Skill_c::_create() {
    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, NULL);
    mpDrawCursor->setParam(1.01f, 0.85f, 0.02f, 0.5f, 0.5f);
    mpDrawCursor->setAlphaRate(0.0f);
    mpDrawCursor->setScale(0.0f);
    mpDrawCursor->offPlayAnime(0);
    mpString = new dMsgString_c();
    screenSetMenu();
    screenSetLetter();
    screenSetDoIcon();
    setHIO(true);
    init();
}

void dMenu_Skill_c::_move() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mpHeap);
    u8 process = mProcess;
    (this->*map_move_process[mProcess])();
    if (process != mProcess) {
        (this->*map_init_process[mProcess])();
    }

    // HD: the description is always open, it is changed when the cursor moves
    if (mReadStatus == READ_CLOSED) {
        read_open_init();
    } else if ((mReadStatus == READ_OPEN || mReadStatus == READ_OPENING) && mIndex != mReadIndex) {
        read_close_init();
    }
    if (mReadStatus == READ_OPENING) {
        read_open_move();
    } else if (mReadStatus == READ_CLOSING) {
        read_close_move();
    }
    setHIO(false);
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Skill_c::_draw() {
    if (mpArchive != NULL) {
        J2DGrafContext* context = dComIfGp_getCurrentGrafPort();
        u8 alpha = mpBlackTex->mAlpha;
        mpBlackTex->setAlpha(0xff);
        mpBlackTex->draw(0.0f, 0.0f, 608.0f, 448.0f, 0, 0, 0);
        mpBlackTex->setAlpha(alpha);
        mpMenuScreen->draw(mPosX, 0.0f, context);
        mpDrawCursor->draw();
        mpLetterScreen->draw(0.0f, 0.0f, context);
        if (mStringID != 0) {
            mpString->getString(mStringID, (J2DTextBox*)mpTextPane->getPanePtr(), NULL, NULL, NULL,
                                0);
            mpString->drawOutFont((J2DTextBox*)mpTextPane->getPanePtr(), -1.0f);
        }
        mpIconScreen->draw(0.0f, 0.0f, context);
    }
}

bool dMenu_Skill_c::isSync() {
    if (mpMount != NULL && mpMount->sync() == false) {
        return 0;
    }
    return 1;
}

void dMenu_Skill_c::skill_init_calc() {
    mTotalSkillNum = getSkillNum();
    if (mTotalSkillNum < 7) {
        mSkillNum = mTotalSkillNum;
    } else {
        mSkillNum = 7;
    }

    if (mTotalSkillNum % 7 == 0) {
        mRemainder = mTotalSkillNum / 7;
    } else {
        mRemainder = mTotalSkillNum / 7 + 1;
    }
}

void dMenu_Skill_c::init() {
    setPageText();
    changeActiveColor();
    (this->*map_init_process[mProcess])();
}

int dMenu_Skill_c::_open() {
    if (!mpMount) {
        mpMount = mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/skillresR.arc", 0, NULL);
    }
    if (!mpArchive) {
        if (mpMount->sync() != 0) {
            if (!mpArchive) {
                mpArchive = (JKRArchive*)mpMount->getArchive();
                delete mpMount;
                mpMount = NULL;
                _create();
            }
        } else {
            return 0;
        }
    }

    s16 openWindowFrame = g_drawHIO.mSkillListScreen.mOpenFrame[dMeter_drawSkillHIO_c::WINDOW];
    s16 closeFrame = g_drawHIO.mSkillListScreen.mCloseFrame[dMeter_drawSkillHIO_c::WINDOW];
    mFrame = g_drawHIO.mSkillListScreen.mOpenFrame[dMeter_drawSkillHIO_c::WINDOW];
    if (mFrame >= openWindowFrame) {
        mFrame = closeFrame;
        mStatus = 2;
        mpParent->scale(1.0f, 1.0f);
        mpParent->setAlphaRate(1.0f);
        setCursorPos();
        mpDrawCursor->setAlphaRate(1.0f);
        mpDrawCursor->setScale(1.0f);
        mpDrawCursor->onPlayAnime(0);
        return 1;
    } else {
        f32 div = (f32)mFrame / (f32)openWindowFrame;
        mpParent->scale(div, div);
        mpParent->setAlphaRate(div);
        setCursorPos();
        mpDrawCursor->setAlphaRate(div);
        mpDrawCursor->setScale(div);
        return 0;
    }
}

int dMenu_Skill_c::_close() {
    s16 closeFrame = g_drawHIO.mSkillListScreen.mCloseFrame[0];
    mFrame = 0;
    if (mFrame <= 0) {
        mFrame = 0;
        mStatus = 0;
        mpParent->scale(0.0f, 0.0f);
        mpParent->setAlphaRate(0.0f);
        setCursorPos();
        mpDrawCursor->setAlphaRate(0.0f);
        mpDrawCursor->setScale(0.0f);
        return 1;
    } else {
        f32 div = (f32)mFrame / (f32)closeFrame;
        mpParent->scale(div, div);
        mpParent->setAlphaRate(div);
        setCursorPos();
        mpDrawCursor->setAlphaRate(div);
        mpDrawCursor->setScale(div);
        return 0;
    }
    return mFrame <= 0;
}

void dMenu_Skill_c::wait_init() {
    setAButtonString(0);
    setBButtonString(0x3f9);
}

// HD: true if the pointer is on a skill or the touch is still held
bool dMenu_Skill_c::checkTouch() {
    static const u64 tag_touch[7] = {
        MULTI_CHAR('N_let_00'), MULTI_CHAR('N_let_01'), MULTI_CHAR('N_let_02'), MULTI_CHAR('N_let_03'), MULTI_CHAR('N_let_04'), MULTI_CHAR('N_let_05'), MULTI_CHAR('N_let_06'),
    };

    l_bloObj->calc();
    if (l_csr->m_pointed_obj == l_bloObj && l_bloObj->m_pane_handle != NULL) {
        for (int i = 0; i < 7; i++) {
            if (l_bloObj->m_pane_handle->mInfoTag == tag_touch[i]) {
                if (i < mSkillNum) {
                    mTouchIndex = i;
                    return true;
                }
                return false;
            }
        }
        return false;
    }
    return l_csr->m_touch_pane != NULL;
}

void dMenu_Skill_c::wait_move() {
    u8 oldIndex = mIndex;
    if (mDoGph_gInf_c::getFader()->mStatus == 1) {
        if (dMw_B_TRIGGER()) {
            mpDrawCursor->offPlayAnime(0);
            mStatus = 3;
        } else if (checkTouch()) {
            if (mTouchIndex != mLastTouchIndex && mTouchIndex != mIndex) {
                mIndex = mTouchIndex;
                Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 1, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                         0);
                dMeter2Info_set2DVibration();
                mLastTouchIndex = mTouchIndex;
            }
        } else {
            mTouchIndex = 255;
            if (dHdPad_isMenuUp()) {
                if (mIndex) {
                    mIndex--;
                    Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                             -1.0f, 0);
                }
            } else if (dHdPad_isMenuDown() && mIndex < mSkillNum - 1) {
                mIndex++;
                Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                         0);
            }
        }
        if (oldIndex != mIndex) {
            changeActiveColor();
        }
    }
}

void dMenu_Skill_c::read_open_init() {
    static const u32 i_id[7] = {
        1716, 1715, 1717, 1718, 1719, 1720, 1721,
    };
    static const u32 i_id1[7] = {
        1709, 1708, 1710, 1711, 1712, 1713, 1714,
    };

    mProcFrame = 0;
    mReadIndex = mIndex;
    mReadStatus = READ_OPENING;
    int index = mIndex;
    mStringID = i_id[index];
    mpTextParent->setAlphaRate(0.0f);
    setNameString(i_id1[index]);
    mpString->getString(mStringID, (J2DTextBox*)mpTextPane->getPanePtr(), NULL, NULL, NULL, 0);
    for (int i = 0; i < 7; i++) {
        if (i == mIndex) {
            mpEdgePicture[i]->show();
        } else {
            mpEdgePicture[i]->hide();
        }
    }
    mpBlackTex->setAlpha(0);
}

void dMenu_Skill_c::read_open_move() {
    s16 openSkillDescFrame =
        g_drawHIO.mSkillListScreen.mOpenFrame[dMeter_drawSkillHIO_c::SKILL_DESC];
    mProcFrame++;
    if (mProcFrame >= openSkillDescFrame) {
        mReadStatus = READ_OPEN;
        mpTextParent->setAlphaRate(1.0f);
        mpBlackTex->setAlpha(g_drawHIO.mSkillListScreen.mWindowBGalpha);
    } else {
        f32 alphaRate = (f32)mProcFrame / (f32)openSkillDescFrame;
        mpTextParent->setAlphaRate(alphaRate);
        mpBlackTex->setAlpha(g_drawHIO.mSkillListScreen.mWindowBGalpha * alphaRate);
    }
}

void dMenu_Skill_c::read_move_init() {
    setAButtonString(0);
    setBButtonString(0x3f9);
}

void dMenu_Skill_c::read_close_init() {
    mReadStatus = READ_CLOSING;
    mProcFrame = g_drawHIO.mSkillListScreen.mCloseFrame[dMeter_drawSkillHIO_c::SKILL_DESC];
}

void dMenu_Skill_c::read_close_move() {
    s16 closeSkillDescFrame =
        g_drawHIO.mSkillListScreen.mCloseFrame[dMeter_drawSkillHIO_c::SKILL_DESC];
    mProcFrame--;
    if (mProcFrame <= 0) {
        mReadStatus = READ_CLOSED;
        mpTextParent->setAlphaRate(0.0f);
        mpBlackTex->setAlpha(g_drawHIO.mSkillListScreen.mWindowBGalpha);
    } else {
        f32 alphaRate = (f32)mProcFrame / (f32)closeSkillDescFrame;
        mpTextParent->setAlphaRate(alphaRate);
        mpBlackTex->setAlpha(g_drawHIO.mSkillListScreen.mWindowBGalpha * alphaRate);
    }
}

void dMenu_Skill_c::screenSetMenu() {
    static const u64 tag_sub0[7] = {
        MULTI_CHAR('menu_t0s'), MULTI_CHAR('menu_t1s'), MULTI_CHAR('menu_t2s'), MULTI_CHAR('menu_t3s'), MULTI_CHAR('menu_t4s'), MULTI_CHAR('menu_t5s'), MULTI_CHAR('menu_t51'),
    };

    static const u64 tag_sub1[7] = {
        MULTI_CHAR('menu_t0'), MULTI_CHAR('menu_t1'), MULTI_CHAR('menu_t2'), MULTI_CHAR('menu_t3'), MULTI_CHAR('menu_t4'), MULTI_CHAR('menu_t5'), MULTI_CHAR('menu_t6'),
    };

    static const u64 tag_name0[7] = {
        MULTI_CHAR('menu_t6s'), MULTI_CHAR('menu_f7s'), MULTI_CHAR('menu_f8s'), MULTI_CHAR('menu_t9s'), MULTI_CHAR('menu_10s'), MULTI_CHAR('menu_11s'), MULTI_CHAR('menu_112'),
    };

    static const u64 tag_name1[7] = {
        MULTI_CHAR('menu_f6'), MULTI_CHAR('menu_f7'), MULTI_CHAR('menu_t8'), MULTI_CHAR('menu_t9'), MULTI_CHAR('menu_t10'), MULTI_CHAR('menu_t11'), MULTI_CHAR('menu_t01'),
    };

    static const u64 ftag_sub0[7] = {
        MULTI_CHAR('fenu_t0s'), MULTI_CHAR('fenu_t1s'), MULTI_CHAR('fenu_t2s'), MULTI_CHAR('fenu_t3s'), MULTI_CHAR('fenu_t4s'), MULTI_CHAR('fenu_t5s'), MULTI_CHAR('fenu_t6s'),
    };

    static const u64 ftag_sub1[7] = {
        MULTI_CHAR('fenu_t0'), MULTI_CHAR('fenu_t1'), MULTI_CHAR('fenu_t2'), MULTI_CHAR('fenu_t3'), MULTI_CHAR('fenu_t4'), MULTI_CHAR('fenu_t5'), MULTI_CHAR('fenu_t6'),
    };

    static const u64 ftag_name0[7] = {
        MULTI_CHAR('fenu_t7s'), MULTI_CHAR('fenu_t8s'), MULTI_CHAR('fenu_t9s'), MULTI_CHAR('fenu_10s'), MULTI_CHAR('fenu_11s'), MULTI_CHAR('fenu_12s'), MULTI_CHAR('fenu_13s'),
    };

    static const u64 ftag_name1[7] = {
        MULTI_CHAR('fenu_t7'), MULTI_CHAR('fenu_t8'), MULTI_CHAR('fenu_t9'), MULTI_CHAR('fenu_10'), MULTI_CHAR('fenu_11'), MULTI_CHAR('fenu_12'), MULTI_CHAR('fenu_13'),
    };

    static const u64 tag_letter[7] = {
        MULTI_CHAR('let_00_n'), MULTI_CHAR('let_01_n'), MULTI_CHAR('let_02_n'), MULTI_CHAR('let_03_n'), MULTI_CHAR('let_04_n'), MULTI_CHAR('let_05_n'), MULTI_CHAR('let_06_n'),
    };

    static const u64 tag_frame[7] = {
        MULTI_CHAR('flame_00'), MULTI_CHAR('flame_01'), MULTI_CHAR('flame_02'), MULTI_CHAR('flame_03'), MULTI_CHAR('flame_04'), MULTI_CHAR('flame_05'), MULTI_CHAR('flame_06'),
    };

    static const u64 tag_maki[7] = {
        MULTI_CHAR('maki_0n'), MULTI_CHAR('maki_1n'), MULTI_CHAR('maki_2n'), MULTI_CHAR('maki_3n'), MULTI_CHAR('maki_4n'), MULTI_CHAR('maki_5n'), MULTI_CHAR('maki_6n'),
    };

    static const u64 tag_makic[7] = {
        MULTI_CHAR('maki_0'), MULTI_CHAR('maki_1'), MULTI_CHAR('maki_2'), MULTI_CHAR('maki_3'), MULTI_CHAR('maki_4'), MULTI_CHAR('maki_5'), MULTI_CHAR('maki_6'),
    };

    // HD: the picture of each skill, normal and selected
    static const u64 tag_skill0[7] = {
        MULTI_CHAR('skill_01'), MULTI_CHAR('skill_02'), MULTI_CHAR('skill_03'), MULTI_CHAR('skill_04'), MULTI_CHAR('skill_05'), MULTI_CHAR('skill_06'), MULTI_CHAR('skill_07'),
    };

    static const u64 tag_skill1[7] = {
        MULTI_CHAR('skill_08'), MULTI_CHAR('skill_09'), MULTI_CHAR('skill_10'), MULTI_CHAR('skill_11'), MULTI_CHAR('skill_12'), MULTI_CHAR('skill_13'), MULTI_CHAR('skill_14'),
    };

    mpMenuScreen = new J2DScreen();
    mpMenuScreen->setPriority("zelda_ougi_window.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpMenuScreen);
    mpParent = new CPaneMgr(mpMenuScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpParent->setAlphaRate(0.0f);
    for (int i = 0; i < 7; i++) {
        mpFTagPicture[i][0] = (J2DTextBox*)mpMenuScreen->search(ftag_sub0[i]);
        mpFTagPicture[i][1] = (J2DTextBox*)mpMenuScreen->search(ftag_sub1[i]);
        mpFTagPicture[i][2] = (J2DTextBox*)mpMenuScreen->search(ftag_name0[i]);
        mpFTagPicture[i][3] = (J2DTextBox*)mpMenuScreen->search(ftag_name1[i]);
        mpMenuScreen->search(tag_sub0[i])->hide();
        mpMenuScreen->search(tag_sub1[i])->hide();
        mpMenuScreen->search(tag_name0[i])->hide();
        mpMenuScreen->search(tag_name1[i])->hide();
        for (int j = 0; j < 4; j++) {
            mpFTagPicture[i][j]->setFont(mDoExt_getMesgFont());
            mpFTagPicture[i][j]->setString(0x40, "");
        }
    }
    for (int i = 0; i < 7; i++) {
        mpLetterParent[i] = new CPaneMgr(mpMenuScreen, tag_letter[i], 0, NULL);
    }
    for (int i = 0; i < 7; i++) {
        mpTagPicture[i][0] = (J2DPicture*)mpMenuScreen->search(tag_frame[i]);
        mpTagPicture[i][1] = (J2DPicture*)mpMenuScreen->search(tag_maki[i]);
        mpTagPicture[i][2] = (J2DPicture*)mpMenuScreen->search(tag_letter[i]);
        field_0x94[i] = (J2DPicture*)mpMenuScreen->search(tag_makic[i]);
        if (i < mSkillNum) {
            mpTagPicture[i][1]->show();
            mpTagPicture[i][2]->show();
        } else {
            mpTagPicture[i][1]->hide();
            mpTagPicture[i][2]->hide();
        }
    }
    for (int i = 0; i < 7; i++) {
        mpSkillPane[i][0] = new CPaneMgr(mpMenuScreen, tag_skill0[i], 0, NULL);
        mpSkillPane[i][1] = new CPaneMgr(mpMenuScreen, tag_skill1[i], 0, NULL);
        mpSkillPane[i][1]->hide();
    }
    for (int i = 0; i < 4; i++) {
        if (i == 0) {
            mUnselectBlack[i] = mpTagPicture[0][i]->getBlack();
            mUnselectWhite[i] = mpTagPicture[0][i]->getWhite();
            mSelectBlack[i] = mpTagPicture[1][i]->getBlack();
            mSelectWhite[i] = mpTagPicture[1][i]->getWhite();
            mUnselectBlack[i].a = 255;
            mSelectBlack[i].a = 255;
        } else if (i == 3) {
            mUnselectBlack[i] = mpFTagPicture[0][i]->getBlack();
            mUnselectWhite[i] = mpFTagPicture[0][i]->getWhite();
            mSelectBlack[i] = mpFTagPicture[1][i]->getBlack();
            mSelectWhite[i] = mpFTagPicture[1][i]->getWhite();
        }
    }
    J2DTextBox* textBox = (J2DTextBox*)mpMenuScreen->search(MULTI_CHAR('f_t00'));
    mpMenuScreen->search(MULTI_CHAR('t_t00'))->hide();
    textBox->setFont(mDoExt_getSubFont());
    textBox->setString(0x200, "");
    mpString->getString(0x6a4, textBox, NULL, NULL, NULL, 0);

    l_anmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    l_anmCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_anmCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_csr);
    l_bloObj = new dCsr_mng_c::bloObj_c();
    l_bloObj->create(mpMenuScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(l_bloObj);
}

void dMenu_Skill_c::screenSetLetter() {
    static const u64 name_tag[4] = {
        MULTI_CHAR('item_n04'),
        MULTI_CHAR('item_n05'),
        MULTI_CHAR('item_n06'),
        MULTI_CHAR('item_n07'),
    };
    static const u64 fame_tag[4] = {
        MULTI_CHAR('f_item_1'),
        MULTI_CHAR('f_item_2'),
        MULTI_CHAR('f_item_3'),
        MULTI_CHAR('f_item_4'),
    };
    static const u64 edge_tag[7] = {
        MULTI_CHAR('i_haji11'), MULTI_CHAR('i_haji09'), MULTI_CHAR('i_haji08'), MULTI_CHAR('i_haji07'), MULTI_CHAR('i_haji06'), MULTI_CHAR('i_haji05'), MULTI_CHAR('i_haji04'),
    };

    mpLetterScreen = new J2DScreen();
    mpLetterScreen->setPriority("zelda_ougi_info.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpLetterScreen);
    if (dComIfGp_getLanguage() == 0) {
        mpTextPane = new CPaneMgr(mpLetterScreen, MULTI_CHAR('mg_3line'), 0, NULL);
        mpLetterScreen->search(MULTI_CHAR('n_e4line'))->hide();
    } else {
        mpTextPane = new CPaneMgr(mpLetterScreen, MULTI_CHAR('mg_e4lin'), 0, NULL);
        mpLetterScreen->search(MULTI_CHAR('n_3line'))->hide();
    }
    mpExpName = new CPaneMgr(mpLetterScreen, MULTI_CHAR('label_n'), 0, NULL);
    J2DTextBox* paneFont = (J2DTextBox*)mpTextPane->getPanePtr();
    paneFont->setFont(mDoExt_getMesgFont());
    J2DTextBox* paneString = (J2DTextBox*)mpTextPane->getPanePtr();
    paneString->setString(0x200, "");
    for (int i = 0; i < 4; i++) {
        mpNameString[i] = (J2DTextBox*)mpLetterScreen->search(fame_tag[i]);
        mpLetterScreen->search(name_tag[i])->hide();
        mpNameString[i]->setFont(mDoExt_getMesgFont());
        mpNameString[i]->setString(0x40, "");
    }
    for (int i = 0; i < 7; i++) {
        mpEdgePicture[i] = mpLetterScreen->search(edge_tag[i]);
    }
    mpTextParent = new CPaneMgr(mpLetterScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpTextParent->setAlphaRate(0.0f);
    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(timg);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 0xff));
    mpBlackTex->setAlpha(0);
}

void dMenu_Skill_c::screenSetDoIcon() {
    static const u64 text_a_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};
    static const u64 text_b_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

    mpIconScreen = new J2DScreen();
    mpIconScreen->setPriority("zelda_collect_soubi_do_icon_parts_revo.blo", 0x20000, mpArchive);
    mpButtonAB[A_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonText[A_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonAB[B_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonText[B_BUTTON] = new CPaneMgr(mpIconScreen, MULTI_CHAR('b_text_n'), 0, NULL);
    dPaneClass_showNullPane(mpIconScreen);
    for (int i = 0; i < 2; i++) {
        mpAButtonString[i] = (J2DTextBox*)mpIconScreen->search(text_a_tag[i]);
        mpBButtonString[i] = (J2DTextBox*)mpIconScreen->search(text_b_tag[i]);
        mpAButtonPicture = (J2DPicture*)mpIconScreen->search(MULTI_CHAR('a_btn_cp'));
        mpBButtonPicture = (J2DPicture*)mpIconScreen->search(MULTI_CHAR('b_btn_cp'));
        mpAButtonString[i]->setFont(mDoExt_getMesgFont());
        mpBButtonString[i]->setFont(mDoExt_getMesgFont());
        mpAButtonString[i]->setString(0x20, "");
        mpBButtonString[i]->setString(0x20, "");
    }
}

void dMenu_Skill_c::setCursorPos() {
    Vec pos = mpLetterParent[mIndex]->getGlobalVtxCenter(mpLetterParent[mIndex]->mPane, true, 0);
    mpDrawCursor->setPos(pos.x, pos.y, mpLetterParent[mIndex]->getPanePtr(), false);
    for (int i = 0; i < 7; i++) {
        if (i == mIndex) {
            mpSkillPane[i][0]->hide();
            mpSkillPane[i][1]->show();
        } else {
            mpSkillPane[i][0]->show();
            mpSkillPane[i][1]->hide();
        }
    }
}

void dMenu_Skill_c::changeActiveColor() {
    setCursorPos();
    for (int i = 0; i < 7; i++) {
        if (i == mIndex) {
            mpTagPicture[i][0]->setBlackWhite(mSelectBlack[0], mSelectWhite[0]);
            mpFTagPicture[i][1]->setBlackWhite(mSelectBlack[3], mSelectWhite[3]);
            mpFTagPicture[i][3]->setBlackWhite(mSelectBlack[3], mSelectWhite[3]);
            mpLetterParent[i]->scale(mBarScale[0], mBarScale[0]);
            field_0x94[i]->setBlackWhite(mSelectBlack[4], mSelectWhite[4]);
        } else {
            mpTagPicture[i][0]->setBlackWhite(mUnselectBlack[0], mUnselectWhite[0]);
            mpFTagPicture[i][1]->setBlackWhite(mUnselectBlack[3], mUnselectWhite[3]);
            mpFTagPicture[i][3]->setBlackWhite(mUnselectBlack[3], mUnselectWhite[3]);
            mpLetterParent[i]->scale(mBarScale[1], mBarScale[1]);
            field_0x94[i]->setBlackWhite(mUnselectBlack[4], mUnselectWhite[4]);
        }
    }
}

void dMenu_Skill_c::setPageText() {
    static const u32 i_id0[7] = {
        1701, 1702, 1703, 1704, 1705, 1706, 1707,
    };
    static const u32 i_id1[7] = {
        1709, 1708, 1710, 1711, 1712, 1713, 1714,
    };

    for (int i = 0; i < mSkillNum; i++) {
        mpString->getString(i_id0[i], mpFTagPicture[i][0], NULL, NULL, NULL, 0);
        mpString->getString(i_id0[i], mpFTagPicture[i][1], NULL, NULL, NULL, 0);
        mpString->getString(i_id1[i], mpFTagPicture[i][2], NULL, NULL, NULL, 0);
        mpString->getString(i_id1[i], mpFTagPicture[i][3], NULL, NULL, NULL, 0);
    }
}

void dMenu_Skill_c::setAButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mpAButtonString[i]->getStringPtr(), "");
        }
        mpAButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(128, 128, 128, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpAButtonString[i]->getStringPtr(), NULL);
        }
        mpAButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
    }
}

void dMenu_Skill_c::setBButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mpBButtonString[i]->getStringPtr(), "");
        }
        mpBButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(128, 128, 128, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpBButtonString[i]->getStringPtr(), NULL);
        }
        mpBButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
    }
}

void dMenu_Skill_c::setNameString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 4; i++) {
            strcpy(mpNameString[i]->getStringPtr(), "");
        }
    } else {
        for (int i = 0; i < 4; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpNameString[i]->getStringPtr(), NULL);
        }
    }
}

u8 dMenu_Skill_c::getSkillNum() {
    static u32 evt_id[7] = {
        339, /* dSv_event_flag_c::F_0339 - Secret techniques - Obtained 2 secret techinques */
        338, /* dSv_event_flag_c::F_0338 - Secret techniques - Obtained 1 secret techinques - Shield attack */
        340, /* dSv_event_flag_c::F_0340 - Secret techniques - Obtained 3 secret techinques */
        341, /* dSv_event_flag_c::F_0341 - Secret techniques - Obtained 4 secret techinques */
        342, /* dSv_event_flag_c::F_0342 - Secret techniques - Obtained 5 secret techinques */
        343, /* dSv_event_flag_c::F_0343 - Secret techniques - Obtained 6 secret techinques */
        344, /* dSv_event_flag_c::F_0344 - Secret techniques - Obtained 7 secret techinques */
    };

    u8 skillNum = 0;
    for (int i = 0; i < 7; i++) {
        if (dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[evt_id[i]])) {
            skillNum++;
        }
    }
    return skillNum;
}

void dMenu_Skill_c::setHIO(bool i_useHIO) {
    if (i_useHIO || g_drawHIO.mSkillListScreen.mDebug) {
        mSelectBlack[0].set(g_drawHIO.mSkillListScreen.mSelectBarBlack);
        mSelectWhite[0].set(g_drawHIO.mSkillListScreen.mSelectBarWhite);
        mSelectBlack[3].set(g_drawHIO.mSkillListScreen.mSelectTextBlack);
        mSelectWhite[3].set(g_drawHIO.mSkillListScreen.mSelectTextWhite);
        mBarScale[0] = g_drawHIO.mSkillListScreen.mSelectBarScale;
        mBarScale[1] = g_drawHIO.mSkillListScreen.mUnselectBarScale;
        mSelectBlack[4].set(g_drawHIO.mSkillListScreen.mSelectScrollIconBlack);
        mSelectWhite[4].set(g_drawHIO.mSkillListScreen.mSelectScrollIconWhite);
        mUnselectBlack[4].set(g_drawHIO.mSkillListScreen.mUnselectScrollIconBlack);
        mUnselectWhite[4].set(g_drawHIO.mSkillListScreen.mUnselectScrollIconWhite);
        for (int i = 0; i < 7; i++) {
            if (i == mIndex) {
                mpTagPicture[i][0]->setBlackWhite(mSelectBlack[0], mSelectWhite[0]);
                mpFTagPicture[i][1]->setBlackWhite(mSelectBlack[3], mSelectWhite[3]);
                mpFTagPicture[i][3]->setBlackWhite(mSelectBlack[3], mSelectWhite[3]);
                mpLetterParent[i]->scale(mBarScale[0], mBarScale[0]);
                field_0x94[i]->setBlackWhite(mSelectBlack[4], mSelectWhite[4]);
            } else {
                mpLetterParent[i]->scale(mBarScale[1], mBarScale[1]);
                field_0x94[i]->setBlackWhite(mUnselectBlack[4], mUnselectWhite[4]);
            }
        }
        mpTextParent->paneTrans(g_drawHIO.mSkillListScreen.mSkillDescPosX,
                                g_drawHIO.mSkillListScreen.mSkillDescPosY);
        mpTextParent->scale(g_drawHIO.mSkillListScreen.mSkillDescScale,
                            g_drawHIO.mSkillListScreen.mSkillDescScale);
        mpExpName->paneTrans(g_drawHIO.mSkillListScreen.mSkillTitlePosX,
                             g_drawHIO.mSkillListScreen.mSkillTitlePosY);
        mpExpName->scale(g_drawHIO.mSkillListScreen.mSkillTitleScale,
                         g_drawHIO.mSkillListScreen.mSkillTitleScale);
    }
    if (g_drawHIO.mCollectScreen.mButtonDebugON || i_useHIO) {
        if (mpButtonAB[A_BUTTON]) {
            mpButtonAB[A_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
                                     g_drawHIO.mCollectScreen.mButtonAPosY);
            mpButtonAB[A_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonAScale,
                                 g_drawHIO.mCollectScreen.mButtonAScale);
        }
        if (mpButtonAB[B_BUTTON]) {
            mpButtonAB[B_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonBPosX,
                                     g_drawHIO.mCollectScreen.mButtonBPosY);
            mpButtonAB[B_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonBScale,
                                 g_drawHIO.mCollectScreen.mButtonBScale);
        }
        if (mpButtonText[A_BUTTON]) {
            mpButtonText[A_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
                                       g_drawHIO.mCollectScreen.mButtonATextPosY);
            mpButtonText[A_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
                                   g_drawHIO.mCollectScreen.mButtonATextScale);
        }
        if (mpButtonText[B_BUTTON]) {
            mpButtonText[B_BUTTON]->paneTrans(g_drawHIO.mCollectScreen.mButtonBTextPosX,
                                       g_drawHIO.mCollectScreen.mButtonBTextPosY);
            mpButtonText[B_BUTTON]->scale(g_drawHIO.mCollectScreen.mButtonBTextScale,
                                   g_drawHIO.mCollectScreen.mButtonBTextScale);
        }
    }
}
