/**
 * d_menu_insect.cpp
 * Menu - Insect List
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_insect.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_lib.h"
#include "d/d_select_cursor.h"
#include "d/d_com_inf_game.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_scrn_3select.h"
#include "d/d_msg_string.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_graphic.h"
#include <cstdio>
#include <cstring>

static dComIfG_inf_c::baseCsr_c* l_anmCsr;
static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_bloObj;

static f32 l_cursorOffsetX = -2.0f;
static f32 l_cursorOffsetY = -2.5f;

typedef void (dMenu_Insect_c::*initFunc)();
static initFunc map_init_process[] = {
    &dMenu_Insect_c::wait_init,
    &dMenu_Insect_c::select_open_init,
    &dMenu_Insect_c::select_move_init,
    &dMenu_Insect_c::select_close_init,
};

typedef void (dMenu_Insect_c::*moveFunc)();
static moveFunc map_move_process[] = {
    &dMenu_Insect_c::wait_move,
    &dMenu_Insect_c::select_open_move,
    &dMenu_Insect_c::select_move_move,
    &dMenu_Insect_c::select_close_move,
};

dMenu_Insect_c::dMenu_Insect_c(JKRExpHeap* i_heap, STControl* i_stick, CSTControl* i_cstick,
                               u8 i_selectType) {
    dMw_openMenuUi();
    mpHeap = i_heap;
    mpArchive = NULL;
    mpMount = NULL;
    mpStick = i_stick;
    mpCStick = i_cstick;
    mStatus = 1;
    mProcess = 0;
    mFrame = 0;
    mCursorX = 0;
    mCursorY = 0;
    mCursorItem = dItemNo_M_ANT_e;
    mExplainItem = 0xff;
    mExplainStatus = EXPLAIN_CLOSED;
    mSelectType = i_selectType;
    mSelectItem = 0xff;
    mTouchX = 0xff;
    mTouchY = 0xff;
    mSelectNo = 1;
    ResTIMG* image = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(image);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 0xff));
    mBlackAlpha = 0;
    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, NULL);
    mpDrawCursor->setParam(0.85f, 0.975f, 0.1f, 0.7f, 0.7f);
    mpDrawCursor->setAlphaRate(0.0f);
    mpDrawCursor->setScale(0.0f);
    mpDrawCursor->offPlayAnime(0);
    mpSelect_c = new dMsgScrn3Select_c();
    mpExpItemTex = (ResTIMG*)mpHeap->alloc(0x10000, 0x20);
}

dMenu_Insect_c::~dMenu_Insect_c() {
    dMw_closeMenuUi();

    delete mpBlackTex;
    mpBlackTex = NULL;

    delete mpDrawCursor;
    mpDrawCursor = NULL;

    delete mpSelect_c;
    mpSelect_c = NULL;

    mpHeap->free(mpExpItemTex);
    mpExpItemTex = NULL;

    delete mpString;
    mpString = NULL;

    delete mpScreen;
    mpScreen = NULL;

    delete mpParent;
    mpParent = NULL;

    for (int i = 0; i < MAX_INSECT_NUM; i++) {
        for (int j = 0; j < 2; j++) {
            // the game clears the wrong entries here, which does no harm
            delete mpINSParent[i][j];
            mpINSParent[j][0] = NULL;

            delete mpFrameParent[i][j];
            mpFrameParent[j][0] = NULL;
        }
    }

    dCsr_mng_c::releaseObj(l_bloObj);
    delete l_bloObj;
    l_bloObj = NULL;

    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;

    delete l_anmCsr;
    l_anmCsr = NULL;

    delete mpExpScreen;
    mpExpScreen = NULL;

    delete mpExpParent;
    mpExpParent = NULL;

    delete mpExpSubWin;
    mpExpSubWin = NULL;

    delete mpGiveWin;
    mpGiveWin = NULL;

    for (int i = 0; i < 2; i++) {
        delete mpInfoText[i];
        mpInfoText[i] = NULL;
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

    dComIfGp_getMsgArchive(0)->removeResourceAll();
}

void dMenu_Insect_c::_create() {
    mpString = new dMsgString_c();
    screenSetBase();
    screenSetExplain();
    screenSetDoIcon();
    setHIO(true);
    init();
}

void dMenu_Insect_c::explain_open_init() {
    mExplainItem = mCursorItem;
    mExplainStatus = EXPLAIN_OPENING;
    dMeter2Info_readItemTexture(mExplainItem, mpExpItemTex, NULL, NULL, NULL, NULL, NULL, NULL,
                                NULL, -1);
    f32 scaleX = mpExpItemTex->width / 48.0f;
    f32 scaleY = mpExpItemTex->height / 48.0f;
    for (int i = 0; i < 2; i++) {
        mpInsectPicture[i]->changeTexture(mpExpItemTex, 0);
        mpInsectPicture[i]->scale(scaleX, scaleY);
    }

    mpString->getString(mExplainItem + 0x265, (J2DTextBox*)mpInfoText[0]->getPanePtr(), NULL, NULL,
                        NULL, 0);
    mpString->getString(mExplainItem + 0x165, (J2DTextBox*)mpInfoText[1]->getPanePtr(), NULL, NULL,
                        NULL, 0);
    mpExpParent->alphaAnimeStart(0);
}

void dMenu_Insect_c::explain_close_init() {
    mExplainStatus = EXPLAIN_CLOSING;
    Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_CLOSE, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    dMeter2Info_set2DVibration();
    mpExpParent->alphaAnimeStart(0);
}

void dMenu_Insect_c::explain_move_init() {
    mExplainStatus = EXPLAIN_OPEN;
}

void dMenu_Insect_c::explain_open_move() {
    if (mpExpParent->alphaAnime(10, 0, 0xff, 1)) {
        explain_move_init();
    }
}

void dMenu_Insect_c::explain_close_move() {
    if (mpExpParent->alphaAnime(10, 0xff, 0, 1)) {
        mExplainStatus = EXPLAIN_CLOSED;
    }
}

void dMenu_Insect_c::_move() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mpHeap);
    u8 process = mProcess;
    (this->*map_move_process[mProcess])();
    if (process != mProcess) {
        (this->*map_init_process[mProcess])();
    }

    switch (mExplainStatus) {
    case EXPLAIN_CLOSED:
        if (dComIfGs_isItemFirstBit(mCursorItem)) {
            explain_open_init();
        } else {
            mExplainItem = mCursorItem;
        }
        break;
    case EXPLAIN_OPENING:
    case EXPLAIN_OPEN:
        if (mCursorItem != mExplainItem) {
            explain_close_init();
        }
        break;
    }

    switch (mExplainStatus) {
    case EXPLAIN_OPENING:
        explain_open_move();
        break;
    case EXPLAIN_CLOSING:
        explain_close_move();
        break;
    }

    setHIO(false);
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Insect_c::_draw() {
    if (mpArchive != NULL) {
        J2DGrafContext* grafPort = dComIfGp_getCurrentGrafPort();
        mpBlackTex->setAlpha(0xff);
        mpBlackTex->draw(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                         mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(), 0, 0, 0);
        mpScreen->draw(0.0f, 0.0f, grafPort);
        if (mSelectItem == 0xff || isGiveInsect(mSelectItem)) {
            mpDrawCursor->draw();
        }
        mpExpScreen->draw(0.0f, 0.0f, grafPort);

        // the magic numbers here are correlated with the framebuffer size, but
        // were likely either chosen by hand or had multiple arithmetic
        // operations applied which cannot easily be reverse engineered
        if (mDoGph_gInf_c::isWide() == 1) {
            mpSelect_c->setOffsetX(g_drawHIO.mInsectListScreen.mConfirmOptionPosX *
                                   mDoGph_gInf_c::getScale());
            mpSelect_c->translate(g_drawHIO.mInsectListScreen.mConfirmOptionPosX + 486.0f,
                                  g_drawHIO.mInsectListScreen.mConfirmOptionPosY + 209.0f);
        } else {
            mpSelect_c->setOffsetX(g_drawHIO.mInsectListScreen.mConfirmOptionPosX_4x3);
            mpSelect_c->translate(g_drawHIO.mInsectListScreen.mConfirmOptionPosX_4x3 + 486.0f,
                                  g_drawHIO.mInsectListScreen.mConfirmOptionPosY_4x3 + 209.0f);
        }

        mpSelect_c->draw(0.0f, 0.0f);
        mpIconScreen->draw(0.0f, 0.0f, grafPort);
    }
}

bool dMenu_Insect_c::isSync() {
    if (mpMount != NULL && mpMount->sync() == false) {
        return 0;
    }
    return 1;
}

void dMenu_Insect_c::init() {
    (this->*map_init_process[mProcess])();
}

int dMenu_Insect_c::_open() {
    if (mpMount == NULL) {
        mpMount = mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/insectResR.arc", 0, NULL);
    }
    if (mpArchive == NULL) {
        if (mpMount->sync() != 0) {
            if (mpArchive == NULL) {
                mpArchive = (JKRArchive*)mpMount->getArchive();
                delete mpMount;
                mpMount = NULL;
                _create();
            }
        } else {
            return 0;
        }
    }

    s16 openFrame = g_drawHIO.mInsectListScreen.mOpenFrame;
    s16 closeFrame = g_drawHIO.mInsectListScreen.mCloseFrame;
    mFrame = g_drawHIO.mInsectListScreen.mOpenFrame;
    if (mFrame >= openFrame) {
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
        f32 div = (f32)mFrame / (f32)openFrame;
        mpParent->scale(div, div);
        mpParent->setAlphaRate(div);
        setCursorPos();
        mpDrawCursor->setAlphaRate(div);
        mpDrawCursor->setScale(div);
        return 0;
    }
}

int dMenu_Insect_c::_close() {
    s16 closeFrame = g_drawHIO.mInsectListScreen.mCloseFrame;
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

void dMenu_Insect_c::wait_init() {
    setAButtonString(0);
    setBButtonString(0x3f9);
}

void dMenu_Insect_c::wait_move() {
    if (mDoGph_gInf_c::getFader()->getStatus() == 1) {
        if (dMw_B_TRIGGER() || mSelectNo == 0) {
            if (dMw_B_TRIGGER() && mSelectType == 1) {
                dMeter2Info_setInsectSelectType(0);
            }
            mStatus = 3;
            mpDrawCursor->offPlayAnime(0);
        } else if (cursorMove()) {
            mpGiveWin->hide();
        }

        if (mSelectType == 1 && isCatchInsect(getInsectItemID(mCursorX, mCursorY))) {
            setAButtonString(0x40c);
        } else {
            setAButtonString(0);
        }

        if (mSelectType == 1 &&
            (dMw_A_TRIGGER() || (l_csr->m_action.get()->mButton & dCsr_mng_c::csr_c::TOUCH_END_e)))
        {
            if (((l_csr->m_action.get()->mButton & dCsr_mng_c::csr_c::TOUCH_END_e) == 0 ||
                 l_csr->m_pointed_obj != NULL) &&
                isGetInsect(mCursorX, mCursorY))
            {
                if (!isGiveInsect(mCursorX, mCursorY)) {
                    mProcess = 1;
                } else {
                    mpString->getString(0x5BC, mpGiveText, NULL, NULL, NULL, 0);
                    mpGiveWin->show();
                }
            } else {
                mpGiveWin->hide();
            }
        }
    }
}

void dMenu_Insect_c::select_open_init() {
    char local_78[32];
    char local_98[32];
    char local_b8[32];
    char cStack_d8[32];

    mSelectItem = getInsectItemID(mCursorX, mCursorY);
    if (!isGiveInsect(mSelectItem)) {
        mpString->getString(0x5BB, mpGiveText, NULL, NULL, NULL, 0);
        local_78[0] = 0;
        local_98[0] = 0;
        local_b8[0] = 0;
        cStack_d8[1] = 0;
        mSelectNo = 0;
        dMeter2Info_getString(0x4BD, local_78, NULL);
        dMeter2Info_getString(0x4BE, local_98, NULL);
        f32 stringLength1 =
            dMeter2Info_getStringLength(mDoExt_getMesgFont(), mpSelect_c->getFontSize(),
                                        mpSelect_c->getCharSpace(), local_78);
        f32 stringLength2 =
            dMeter2Info_getStringLength(mDoExt_getMesgFont(), mpSelect_c->getFontSize(),
                                        mpSelect_c->getCharSpace(), local_98);
        f32 length;
        if (stringLength1 < stringLength2) {
            length = stringLength2;
        } else {
            length = stringLength1;
        }
        f32 textBoxWidth = mpSelect_c->getTextBoxWidth();
        if (length < textBoxWidth) {
            length = mpSelect_c->getTextBoxWidth();
        }

        snprintf(local_b8, 32,
                 "\x1B"
                 "CR[%d]",
                 (int)(0.5f * (length - stringLength1)));
        strcat(local_b8, local_78);
        snprintf(cStack_d8, 32,
                 "\x1B"
                 "CR[%d]",
                 (int)(0.5f * (length - stringLength2)));
        strcat(cStack_d8, local_98);
        mpSelect_c->setString("", local_b8, cStack_d8);
        mpSelect_c->setRubyString("", "", "");
        mpSelect_c->selAnimeInit(2, mSelectNo + 1, 0, length, 0);
    } else {
        mpString->getString(0x5BC, mpGiveText, NULL, NULL, NULL, 0);
    }
    mpGiveWin->show();
}

void dMenu_Insect_c::select_open_move() {
    mProcess = 2;
}

void dMenu_Insect_c::select_move_init() {
    dMeter2Info_setInsectSelectType(0xff);
    setAButtonString(0x40c);
    setBButtonString(0x3f9);
}

void dMenu_Insect_c::select_move_move() {
    mpStick->checkTrigger();
    if (dMw_B_TRIGGER() || (dMw_A_TRIGGER() && isGiveInsect(mSelectItem))) {
        mSelectNo = 1;
        mProcess = 3;
        Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        dMeter2Info_set2DVibration();
    } else if (!isGiveInsect(mSelectItem)) {
        if (mpSelect_c->isSelect() &&
            (dMw_A_TRIGGER() || mpSelect_c->isTouchSelect(mSelectNo)))
        {
            mProcess = 3;
            if (mSelectNo == 0) {
                Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                         0);
                dMeter2Info_set2DVibration();
            } else {
                Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
        } else if (mpSelect_c->getDPDPoint() != 0xff) {
            if (mSelectNo != mpSelect_c->getDPDPoint()) {
                mSelectNo = mpSelect_c->getDPDPoint();
                Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 1, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
                dMeter2Info_set2DVibrationM();
            }
        } else if (mpSelect_c->isSelect() && dHdPad_isMenuUp()) {
            if (mSelectNo == 1) {
                mSelectNo = 0;
                Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
        } else if (mpSelect_c->isSelect() && dHdPad_isMenuDown()) {
            if (mSelectNo == 0) {
                mSelectNo = 1;
                Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_CURSOR_COMMON, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
        }
        mpSelect_c->selAnimeMove(2, mSelectNo + 1, false);
    } else if (cursorMove()) {
        mProcess = 3;
    }
}

void dMenu_Insect_c::select_close_init() {
    dMeter2Info_setInsectSelectType(mSelectItem);
    mpSelect_c->selAnimeEnd();
    mSelectItem = 0xff;
}

void dMenu_Insect_c::select_close_move() {
    if (mpSelect_c->selAnimeEnd()) {
        mpGiveWin->hide();
        mProcess = 0;
    }
}

void dMenu_Insect_c::screenSetBase() {
    static const u64 insect_tag[MAX_INSECT_NUM] = {
        MULTI_CHAR('ari_os'),  MULTI_CHAR('ari_ms'),   MULTI_CHAR('kag_os'),  MULTI_CHAR('kag_ms'),   MULTI_CHAR('kab_os'), MULTI_CHAR('kab_ms'),  MULTI_CHAR('kam_os'),  MULTI_CHAR('kam_mes'),
        MULTI_CHAR('kuwa_os'), MULTI_CHAR('kuwa_mes'), MULTI_CHAR('dan_os'),  MULTI_CHAR('dan_mes'),  MULTI_CHAR('cho_os'), MULTI_CHAR('cho_ms'),  MULTI_CHAR('tent_os'), MULTI_CHAR('tent_mes'),
        MULTI_CHAR('kata_os'), MULTI_CHAR('kata_mes'), MULTI_CHAR('nana_os'), MULTI_CHAR('nana_mes'), MULTI_CHAR('bat_os'), MULTI_CHAR('bat_mes'), MULTI_CHAR('tonb_os'), MULTI_CHAR('tonb_mes'),
    };
    static const u64 insect_sel_tag[MAX_INSECT_NUM] = {
        MULTI_CHAR('ari_os1'),  MULTI_CHAR('ari_ms1'),  MULTI_CHAR('kag_os1'),  MULTI_CHAR('kag_ms1'),  MULTI_CHAR('kab_os1'), MULTI_CHAR('kab_ms1'),  MULTI_CHAR('kam_os1'),  MULTI_CHAR('kam_mes1'),
        MULTI_CHAR('kuwa_os1'), MULTI_CHAR('kuwa_me1'), MULTI_CHAR('dan_os1'),  MULTI_CHAR('dan_mes1'), MULTI_CHAR('cho_os1'), MULTI_CHAR('cho_ms1'),  MULTI_CHAR('tent_os1'), MULTI_CHAR('tent_me1'),
        MULTI_CHAR('kata_os1'), MULTI_CHAR('kata_me1'), MULTI_CHAR('nana_os1'), MULTI_CHAR('nana_me1'), MULTI_CHAR('bat_os1'), MULTI_CHAR('bat_mes1'), MULTI_CHAR('tonb_os1'), MULTI_CHAR('tonb_me1'),
    };
    static const u64 ageha_tag[MAX_INSECT_NUM] = {
        MULTI_CHAR('ageha00'), MULTI_CHAR('ageha01'), MULTI_CHAR('ageha02'), MULTI_CHAR('ageha03'), MULTI_CHAR('ageha04'), MULTI_CHAR('ageha05'), MULTI_CHAR('ageha06'), MULTI_CHAR('ageha07'),
        MULTI_CHAR('ageha08'), MULTI_CHAR('ageha09'), MULTI_CHAR('ageha10'), MULTI_CHAR('ageha11'), MULTI_CHAR('ageha12'), MULTI_CHAR('ageha13'), MULTI_CHAR('ageha14'), MULTI_CHAR('ageha15'),
        MULTI_CHAR('ageha16'), MULTI_CHAR('ageha17'), MULTI_CHAR('ageha18'), MULTI_CHAR('ageha19'), MULTI_CHAR('ageha20'), MULTI_CHAR('ageha21'), MULTI_CHAR('ageha22'), MULTI_CHAR('ageha23'),
    };

    static const u64 frame_tag[MAX_INSECT_NUM] = {
        MULTI_CHAR('gr_w_00'), MULTI_CHAR('gr_w_01'), MULTI_CHAR('gr_w_02'), MULTI_CHAR('gr_w_03'), MULTI_CHAR('gr_w_04'), MULTI_CHAR('gr_w_05'), MULTI_CHAR('gr_w_06'), MULTI_CHAR('gr_w_07'),
        MULTI_CHAR('gr_w_08'), MULTI_CHAR('gr_w_09'), MULTI_CHAR('gr_w_10'), MULTI_CHAR('gr_w_11'), MULTI_CHAR('gr_w_12'), MULTI_CHAR('gr_w_13'), MULTI_CHAR('gr_w_14'), MULTI_CHAR('gr_w_15'),
        MULTI_CHAR('gr_w_16'), MULTI_CHAR('gr_w_17'), MULTI_CHAR('gr_w_18'), MULTI_CHAR('gr_w_19'), MULTI_CHAR('gr_w_20'), MULTI_CHAR('gr_w_21'), MULTI_CHAR('gr_w_22'), MULTI_CHAR('gr_w_23'),
    };
    static const u64 frame_sel_tag[MAX_INSECT_NUM] = {
        MULTI_CHAR('gr_w_24'), MULTI_CHAR('gr_w_25'), MULTI_CHAR('gr_w_26'), MULTI_CHAR('gr_w_27'), MULTI_CHAR('gr_w_28'), MULTI_CHAR('gr_w_29'), MULTI_CHAR('gr_w_30'), MULTI_CHAR('gr_w_31'),
        MULTI_CHAR('gr_w_32'), MULTI_CHAR('gr_w_33'), MULTI_CHAR('gr_w_34'), MULTI_CHAR('gr_w_35'), MULTI_CHAR('gr_w_36'), MULTI_CHAR('gr_w_37'), MULTI_CHAR('gr_w_38'), MULTI_CHAR('gr_w_39'),
        MULTI_CHAR('gr_w_40'), MULTI_CHAR('gr_w_41'), MULTI_CHAR('gr_w_42'), MULTI_CHAR('gr_w_43'), MULTI_CHAR('gr_w_44'), MULTI_CHAR('gr_w_45'), MULTI_CHAR('gr_w_46'), MULTI_CHAR('gr_w_47'),
    };

    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_gold_insects_revo.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpScreen);
    mpParent = new CPaneMgr(mpScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpParent->setAlphaRate(0.0f);

    mpGiveWin = new CPaneMgr(mpScreen, MULTI_CHAR('waning_n'), 0, NULL);
    mpGiveWin->hide();
    if (dComIfGp_getLanguage() == 0) {
        mpGiveText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('w_msg_jp'));
        mpScreen->search(MULTI_CHAR('ms_for_2'))->hide();
        mpScreen->search(MULTI_CHAR('ms_for_3'))->hide();
    } else {
        mpGiveText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('ms_for_2'));
        mpScreen->search(MULTI_CHAR('w_msg_jp'))->hide();
        mpScreen->search(MULTI_CHAR('ms_for_3'))->hide();
    }
    mpGiveText->setFont(mDoExt_getMesgFont());
    mpGiveText->setString(0x100, "");

    for (int i = 0; i < MAX_INSECT_NUM; i++) {
        mpINSParent[i][0] = new CPaneMgr(mpScreen, insect_tag[i], 0, NULL);
        mpINSParent[i][1] = new CPaneMgr(mpScreen, insect_sel_tag[i], 0, NULL);
        mpFrameParent[i][0] = new CPaneMgr(mpScreen, frame_tag[i], 0, NULL);
        mpFrameParent[i][1] = new CPaneMgr(mpScreen, frame_sel_tag[i], 0, NULL);
    }

    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 4; j++) {
            int index = i + j * 6;
            if (isGetInsect(i, j)) {
                mpINSParent[index][0]->show();
            } else {
                mpINSParent[index][0]->hide();
            }
            mpINSParent[index][1]->hide();
            mpFrameParent[index][0]->show();
            mpFrameParent[index][1]->hide();

            if (isGiveInsect(i, j)) {
                mpScreen->search(ageha_tag[index])->show();
            } else {
                mpScreen->search(ageha_tag[index])->hide();
            }
        }
    }

    J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(MULTI_CHAR('f_t00'));
    mpScreen->search(MULTI_CHAR('t_t00'))->hide();
    textBox->setFont(mDoExt_getSubFont());
    textBox->setString(0x200, "");
    mpString->getString(0x5ba, textBox, NULL, NULL, NULL, 0);

    l_anmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    l_anmCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_anmCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_csr);
    l_bloObj = new dCsr_mng_c::bloObj_c();
    l_bloObj->create(mpScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(l_bloObj);
}

void dMenu_Insect_c::screenSetExplain() {
    mpExpScreen = new J2DScreen();
    mpExpScreen->setPriority("zelda_gold_insects_info.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpExpScreen);
    mpExpParent = new CPaneMgr(mpExpScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpExpParent->setAlphaRate(0.0f);
    mpExpSubWin = new CPaneMgr(mpExpScreen, MULTI_CHAR('in_win_n'), 0, NULL);
    mpExpScreen->search(MULTI_CHAR('waning_n'))->hide();

    mpInfoText[0] = new CPaneMgr(mpExpScreen, MULTI_CHAR('mg_3line'), 0, NULL);
    mpInfoText[1] = new CPaneMgr(mpExpScreen, MULTI_CHAR('mg_3lin1'), 0, NULL);
    mpExpScreen->search(MULTI_CHAR('n_e4line'))->hide();
    mpInsectPicture[0] = (J2DPicture*)mpExpScreen->search(MULTI_CHAR('insects'));
    mpInsectPicture[1] = (J2DPicture*)mpExpScreen->search(MULTI_CHAR('insectss'));

    J2DTextBox* textBox = (J2DTextBox*)mpInfoText[0]->getPanePtr();
    textBox->setFont(mDoExt_getMesgFont());
    textBox->setCharSpace(0.0f);
    textBox->setString(0x200, "");
    J2DTextBox* textBox2 = (J2DTextBox*)mpInfoText[1]->getPanePtr();
    textBox2->setFont(mDoExt_getMesgFont());
    textBox2->setString(0x200, "");
}

void dMenu_Insect_c::screenSetDoIcon() {
    static const u64 text_a_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};
    static const u64 text_b_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

    mpIconScreen = new J2DScreen();
    mpIconScreen->setPriority("zelda_collect_soubi_do_icon_parts_revo.blo", 0x20000, mpArchive);
    mpButtonAB[0] = new CPaneMgr(mpIconScreen, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonText[0] = new CPaneMgr(mpIconScreen, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonAB[1] = new CPaneMgr(mpIconScreen, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonText[1] = new CPaneMgr(mpIconScreen, MULTI_CHAR('b_text_n'), 0, NULL);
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

u8 dMenu_Insect_c::getGetInsectNum() {
    static u8 l_itemno[MAX_INSECT_NUM] = {
        dItemNo_M_BEETLE_e,      dItemNo_F_BEETLE_e,      dItemNo_M_BUTTERFLY_e, dItemNo_F_BUTTERFLY_e, dItemNo_M_STAG_BEETLE_e, dItemNo_F_STAG_BEETLE_e,
        dItemNo_M_GRASSHOPPER_e, dItemNo_F_GRASSHOPPER_e, dItemNo_M_NANAFUSHI_e, dItemNo_F_NANAFUSHI_e, dItemNo_M_DANGOMUSHI_e,  dItemNo_F_DANGOMUSHI_e,
        dItemNo_M_MANTIS_e,      dItemNo_F_MANTIS_e,      dItemNo_M_LADYBUG_e,   dItemNo_F_LADYBUG_e,   dItemNo_M_SNAIL_e,       dItemNo_F_SNAIL_e,
        dItemNo_M_DRAGONFLY_e,   dItemNo_F_DRAGONFLY_e,   dItemNo_M_ANT_e,       dItemNo_F_ANT_e,       dItemNo_M_MAYFLY_e,      dItemNo_F_MAYFLY_e,
    };

    u8 insectNum = 0;
    u8* insectList = l_itemno;
    for (u32 i = 0; i < MAX_INSECT_NUM; i++) {
        u8 insectId = *insectList;
        insectList++;

        if (dComIfGs_isItemFirstBit(insectId) != 0) {
            insectNum++;
        }
    }
    return insectNum;
}

u8 dMenu_Insect_c::getInsectItemID(int param_0, int param_1) {
    static u8 l_itemno[MAX_INSECT_NUM] = {
        dItemNo_M_ANT_e,       dItemNo_F_ANT_e,       dItemNo_M_MAYFLY_e,      dItemNo_F_MAYFLY_e,      dItemNo_M_BEETLE_e,     dItemNo_F_BEETLE_e,
        dItemNo_M_MANTIS_e,    dItemNo_F_MANTIS_e,    dItemNo_M_STAG_BEETLE_e, dItemNo_F_STAG_BEETLE_e, dItemNo_M_DANGOMUSHI_e, dItemNo_F_DANGOMUSHI_e,
        dItemNo_M_BUTTERFLY_e, dItemNo_F_BUTTERFLY_e, dItemNo_M_LADYBUG_e,     dItemNo_F_LADYBUG_e,     dItemNo_M_SNAIL_e,      dItemNo_F_SNAIL_e,
        dItemNo_M_NANAFUSHI_e, dItemNo_F_NANAFUSHI_e, dItemNo_M_GRASSHOPPER_e, dItemNo_F_GRASSHOPPER_e, dItemNo_M_DRAGONFLY_e,  dItemNo_F_DRAGONFLY_e,
    };

    int index = param_0 + param_1 * 6;
    return l_itemno[index];
}

bool dMenu_Insect_c::isGetInsect(int param_0, int param_1) {
    return dComIfGs_isItemFirstBit(getInsectItemID(param_0, param_1)) != 0;
}

bool dMenu_Insect_c::isGiveInsect(int param_0, int param_1) {
    static const u32 i_evtID[MAX_INSECT_NUM] = {
        0x1A5, /* dSv_event_flag_c::F_0421 - Misc. - Ant (M) */
        0x1A6, /* dSv_event_flag_c::F_0422 - Misc. - Ant (F) */
        0x1A7, /* dSv_event_flag_c::F_0423 - Misc. - Dayfly (M) */
        0x1A8, /* dSv_event_flag_c::F_0424 - Misc. - Dayfly (F) */
        0x191, /* dSv_event_flag_c::F_0401 - Misc. - Beetle (M) */
        0x192, /* dSv_event_flag_c::F_0402 - Misc. - Beetle (F) */
        0x19D, /* dSv_event_flag_c::F_0413 - Misc. - Mantis (M) */
        0x19E, /* dSv_event_flag_c::F_0414 - Misc. - Mantis (F) */
        0x195, /* dSv_event_flag_c::F_0405 - Misc. - Stag beetle (M) */
        0x196, /* dSv_event_flag_c::F_0406 - Misc. - Stag beetle (F) */
        0x19B, /* dSv_event_flag_c::F_0411 - Misc. - Pill bug (M) */
        0x19C, /* dSv_event_flag_c::F_0412 - Misc. - Pill bug (F) */
        0x193, /* dSv_event_flag_c::F_0403 - Misc. - Butterfly (M) */
        0x194, /* dSv_event_flag_c::F_0404 - Misc. - Butterfly (F) */
        0x19F, /* dSv_event_flag_c::F_0415 - Misc. - Ladybug (M) */
        0x1A0, /* dSv_event_flag_c::F_0416 - Misc. - Ladybug (F) */
        0x1A1, /* dSv_event_flag_c::F_0417 - Misc. - Snail (M) */
        0x1A2, /* dSv_event_flag_c::F_0418 - Misc. - Snail (F) */
        0x199, /* dSv_event_flag_c::F_0409 - Misc. - Phasmid (M) */
        0x19A, /* dSv_event_flag_c::F_0410 - Misc. - Phasmid (F) */
        0x197, /* dSv_event_flag_c::F_0407 - Misc. - Grasshopper (M) */
        0x198, /* dSv_event_flag_c::F_0408 - Misc. - Grasshopper (F) */
        0x1A3, /* dSv_event_flag_c::F_0419 - Misc. - Dragonfly (M) */
        0x1A4, /*dSv_event_flag_c::F_0420 - Misc. - Dragonfly (F) */
    };

    return dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[i_evtID[param_0 + param_1 * 6]]) != 0;
}

bool dMenu_Insect_c::isCatchInsect(u8 i_insectID) {
    if (i_insectID >= dItemNo_M_BEETLE_e && i_insectID <= dItemNo_F_MAYFLY_e) {
        return dComIfGs_isItemFirstBit(i_insectID);
    }
    return false;
}

bool dMenu_Insect_c::isGiveInsect(u8 i_insectID) {
    if (i_insectID >= dItemNo_M_BEETLE_e && i_insectID <= dItemNo_F_MAYFLY_e) {
        int label = i_insectID + 0xd1;
        return dComIfGs_isEventBit(dSv_event_flag_c::saveBitLabels[label]);
    }
    return false;
}

bool dMenu_Insect_c::isCatchNotGiveInsect(u8 param_0) {
    if (isCatchInsect(param_0) != 0 && isGiveInsect(param_0) == 0) {
        return 1;
    }
    return 0;
}

bool dMenu_Insect_c::cursorMove() {
    u8 oldX = mCursorX;
    u8 oldY = mCursorY;

    // HD: an insect can be touched
    bool isTouch = dpdMove();
    if (!isTouch) {
        mTouchX = 0xff;
        mTouchY = 0xff;
    }

    if (isTouch && mTouchX != 0xff && mTouchY != 0xff) {
        if (mTouchX != mCursorX || mTouchY != mCursorY) {
            mCursorX = mTouchX;
            mCursorY = mTouchY;
        }
    } else {
        mpStick->checkTrigger();
        if (dHdPad_isMenuRight()) {
            if (mCursorX < 5) {
                mCursorX++;
            }
        } else if (dHdPad_isMenuLeft()) {
            if (mCursorX != 0) {
                mCursorX--;
            }
        }

        if (dHdPad_isMenuUp()) {
            if (mCursorY != 0) {
                mCursorY--;
            }
        } else if (dHdPad_isMenuDown()) {
            if (mCursorY < 3) {
                mCursorY++;
            }
        }
    }

    mCursorItem = getInsectItemID(mCursorX, mCursorY);
    if (oldX != mCursorX || oldY != mCursorY) {
        setCursorPos();
        Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        return true;
    }
    return false;
}

void dMenu_Insect_c::setCursorPos() {
    int index = mCursorX + mCursorY * 6;
    Vec pos = mpINSParent[index][0]->getGlobalVtxCenter(true, 0);
    mpDrawCursor->setPos(pos.x + l_cursorOffsetX, pos.y + l_cursorOffsetY,
                         mpINSParent[index][0]->getPanePtr(), false);

    for (int j = 0; j < 4; j++) {
        for (int i = 0; i < 6; i++) {
            int no = i + j * 6;
            if (no == index) {
                mpFrameParent[no][0]->hide();
                mpFrameParent[no][1]->show();
                if (isGetInsect(i, j)) {
                    mpINSParent[no][0]->hide();
                    mpINSParent[no][1]->show();
                }
            } else {
                mpFrameParent[no][0]->show();
                mpFrameParent[no][1]->hide();
                if (isGetInsect(i, j)) {
                    mpINSParent[no][0]->show();
                    mpINSParent[no][1]->hide();
                }
            }
        }
    }
}

bool dMenu_Insect_c::dpdMove() {
    static const u64 touch_tag[MAX_INSECT_NUM] = {
        MULTI_CHAR('N_ari_os'), MULTI_CHAR('N_ari_ms'), MULTI_CHAR('N_kag_os'), MULTI_CHAR('N_kag_ms'), MULTI_CHAR('N_kab_os'), MULTI_CHAR('N_kab_ms'), MULTI_CHAR('N_kam_os'), MULTI_CHAR('N_kam_ms'),
        MULTI_CHAR('N_kuwa_o'), MULTI_CHAR('N_kuwa_m'), MULTI_CHAR('N_dan_os'), MULTI_CHAR('N_dan_ms'), MULTI_CHAR('N_cho_os'), MULTI_CHAR('N_cho_ms'), MULTI_CHAR('N_tent_o'), MULTI_CHAR('N_tent_m'),
        MULTI_CHAR('N_kata_o'), MULTI_CHAR('N_kata_m'), MULTI_CHAR('N_nana_o'), MULTI_CHAR('N_nana_m'), MULTI_CHAR('N_bat_os'), MULTI_CHAR('N_bat_ms'), MULTI_CHAR('N_tonb_o'), MULTI_CHAR('N_tonb_m'),
    };

    bool ret = false;
    if (l_bloObj != NULL) {
        l_bloObj->calc();
    }

    if (l_csr->m_pointed_obj == l_bloObj && l_bloObj->m_pane_handle != NULL) {
        int x = -1;
        int y = -1;
        u64 tag = l_bloObj->m_pane_handle->mInfoTag;
        for (int i = 0; i < MAX_INSECT_NUM; i++) {
            if (tag == touch_tag[i]) {
                x = i % 6;
                y = i / 6;
            }
        }
        if (x >= 0 && y >= 0) {
            mTouchX = x;
            mTouchY = y;
            ret = true;
        }
    } else if (l_csr->m_touch_pane != NULL) {
        ret = true;
    }
    return ret;
}

void dMenu_Insect_c::setAButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mpAButtonString[i]->getStringPtr(), "");
        }
        mpAButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0),
                                         JUtility::TColor(128, 128, 128, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpAButtonString[i]->getStringPtr(), NULL);
        }
        mpAButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0),
                                         JUtility::TColor(255, 255, 255, 255));
    }
}

void dMenu_Insect_c::setBButtonString(u16 i_stringID) {
    if (i_stringID == 0) {
        for (int i = 0; i < 2; i++) {
            strcpy(mpBButtonString[i]->getStringPtr(), "");
        }
        mpBButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0),
                                         JUtility::TColor(128, 128, 128, 255));
    } else {
        for (int i = 0; i < 2; i++) {
            dMeter2Info_getStringKanji(i_stringID, mpBButtonString[i]->getStringPtr(), NULL);
        }
        mpBButtonPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0),
                                         JUtility::TColor(255, 255, 255, 255));
    }
}

void dMenu_Insect_c::setHIO(bool i_useHIO) {
    if (i_useHIO || g_drawHIO.mInsectListScreen.mDebugON) {
        mpExpSubWin->paneTrans(g_drawHIO.mInsectListScreen.mDescWindowPosX,
                               g_drawHIO.mInsectListScreen.mDescWindowPosY);
        if (mDoGph_gInf_c::isWide() == 1) {
            mpGiveWin->paneTrans(g_drawHIO.mInsectListScreen.mGiveOptionPosX,
                                 g_drawHIO.mInsectListScreen.mGiveOptionPosY);
        } else {
            mpGiveWin->paneTrans(g_drawHIO.mInsectListScreen.mGiveOptionPosX_4x3,
                                 g_drawHIO.mInsectListScreen.mGiveOptionPosY_4x3);
        }
    }
    if (g_drawHIO.mCollectScreen.mButtonDebugON != false || i_useHIO) {
        if (mpButtonAB[0]) {
            mpButtonAB[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
                                     g_drawHIO.mCollectScreen.mButtonAPosY);
            mpButtonAB[0]->scale(g_drawHIO.mCollectScreen.mButtonAScale,
                                 g_drawHIO.mCollectScreen.mButtonAScale);
        }
        if (mpButtonAB[1]) {
            mpButtonAB[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonBPosX,
                                     g_drawHIO.mCollectScreen.mButtonBPosY);
            mpButtonAB[1]->scale(g_drawHIO.mCollectScreen.mButtonBScale,
                                 g_drawHIO.mCollectScreen.mButtonBScale);
        }
        if (mpButtonText[0]) {
            mpButtonText[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
                                       g_drawHIO.mCollectScreen.mButtonATextPosY);
            mpButtonText[0]->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
                                   g_drawHIO.mCollectScreen.mButtonATextScale);
        }
        if (mpButtonText[1]) {
            mpButtonText[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonBTextPosX,
                                       g_drawHIO.mCollectScreen.mButtonBTextPosY);
            mpButtonText[1]->scale(g_drawHIO.mCollectScreen.mButtonBTextScale,
                                   g_drawHIO.mCollectScreen.mButtonBTextScale);
        }
    }
}
