/**
 * d_menu_stamp.cpp
 * HD: Menu - Stamp Book
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_stamp.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "d/d_com_inf_game.h"
#include "d/d_hd_pad.h"
#include "d/d_lib.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_select_cursor.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include "m_Do/m_Do_hd_erreula.h"
#include "m_Do/m_Do_hd_system.h"
#include <cmath>
#include <cstdio>
#include <cstring>

mDoDvdThd_mountArchive_c* g_stampArc = NULL;

enum {
    SLOT_NONE_e,
    SLOT_STAMP_e,
    SLOT_POST_e,
};

// two rows of stamps, and the button for posts below them
static int l_slotType[dMenu_Stamp_c::SLOT_NUM] = {
    SLOT_STAMP_e, SLOT_STAMP_e, SLOT_STAMP_e, SLOT_STAMP_e, SLOT_STAMP_e,
    SLOT_STAMP_e, SLOT_STAMP_e, SLOT_STAMP_e, SLOT_STAMP_e, SLOT_STAMP_e,
    SLOT_POST_e,  SLOT_POST_e,  SLOT_POST_e,  SLOT_POST_e,  SLOT_POST_e,
};

static inline int getSlotNo(int i_row, int i_column) {
    return i_row * dMenu_Stamp_c::COLUMN_NUM + i_column;
}

dMenu_Stamp_c::dMenu_Stamp_c(int i_mode, int i_isMount) {
    dMw_openMenuUi();
    mpArchive = NULL;
    if (g_stampArc != NULL) {
        mpMount = g_stampArc;
        g_stampArc = NULL;
    } else {
        mpMount = i_isMount ? mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/stampResR.arc", 0, NULL) : NULL;
    }
    mpBackScreen = NULL;
    mpBackParent = NULL;
    mpBlackTex = NULL;
    mpScreen = NULL;
    mpParent = NULL;
    mpInfoText = NULL;
    mpPageText = NULL;
    mpPostText = NULL;
    mpItemParent = NULL;
    mpDrawCursor = NULL;
    mpBloObj = NULL;
    mpCsr = NULL;
    mpAnmCsr = NULL;
    mRow = 0;
    mColumn = 0;
    mPage = 0;
    mStatus = STATUS_OPEN_e;
    mProcess = PROC_SELECT_e;
    mMode = i_mode;
    for (int i = 0; i < SLOT_NUM; i++) {
        mpSlotPane[i] = NULL;
        mpSlotCursorPane[i] = NULL;
        mpSlotText[i] = NULL;
    }
    for (int i = 0; i < PAGE_STAMP_NUM; i++) {
        mpEmptyPane[i] = NULL;
        mpSelectFrame[i] = NULL;
        mpFrame[i] = NULL;
    }
    for (int i = 0; i < STAMP_NUM; i++) {
        mpStampPane[i] = NULL;
        mpStampData[i] = NULL;
    }
    mpPostSelectFrame = NULL;
    mpPostFrame = NULL;
    mStamp.mFlags = 0;
    mpButtonScreen = NULL;
    mpButtonParent = NULL;
    for (int i = 0; i < 2; i++) {
        mpAButtonString[i] = NULL;
        mpBButtonString[i] = NULL;
        mpButtonAB[i] = NULL;
        mpButtonText[i] = NULL;
    }
    mpMessageScreen = NULL;
    mpMessageParent = NULL;
    mpString = NULL;
    mpFont = NULL;
}

dMenu_Stamp_c::~dMenu_Stamp_c() {
    dMw_closeMenuUi();

    delete mpMessageParent;
    mpMessageParent = NULL;
    delete mpMessageScreen;
    mpMessageScreen = NULL;

    for (int i = 0; i < 2; i++) {
        delete mpButtonAB[i];
        mpButtonAB[i] = NULL;
        delete mpButtonText[i];
        mpButtonText[i] = NULL;
    }
    delete mpButtonParent;
    mpButtonParent = NULL;
    delete mpButtonScreen;
    mpButtonScreen = NULL;

    delete mpAnmCsr;
    mpAnmCsr = NULL;
    if (mpCsr != NULL) {
        dCsr_mng_c::releaseCsr(mpCsr);
        delete mpCsr;
        mpCsr = NULL;
    }
    if (mpBloObj != NULL) {
        dCsr_mng_c::releaseObj(mpBloObj);
        delete mpBloObj;
        mpBloObj = NULL;
    }
    delete mpDrawCursor;
    mpDrawCursor = NULL;

    mpPostSelectFrame = NULL;
    mpPostFrame = NULL;
    for (int i = 0; i < STAMP_NUM; i++) {
        mpStampPane[i] = NULL;
    }
    for (int i = 0; i < PAGE_STAMP_NUM; i++) {
        mpEmptyPane[i] = NULL;
        mpSelectFrame[i] = NULL;
        mpFrame[i] = NULL;
    }
    for (int i = 0; i < SLOT_NUM; i++) {
        mpSlotText[i] = NULL;
        delete mpSlotPane[i];
        mpSlotPane[i] = NULL;
        delete mpSlotCursorPane[i];
        mpSlotCursorPane[i] = NULL;
    }

    delete mpItemParent;
    mpItemParent = NULL;
    delete mpParent;
    mpParent = NULL;
    delete mpScreen;
    mpScreen = NULL;
    delete mpBlackTex;
    mpBlackTex = NULL;
    delete mpBackParent;
    mpBackParent = NULL;
    delete mpBackScreen;
    mpBackScreen = NULL;

    if (mpFont != NULL) {
        mDoExt_removeMesgFont();
    }
    if (mpString != NULL) {
        delete mpString;
        mpString = NULL;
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

bool dMenu_Stamp_c::isStamp(int i_no) {
    if (mStamp.mFlags != 0) {
        return (mStamp.mFlags & (1ULL << i_no)) != 0;
    }
    return g_dComIfG_gameInfo.info.getSavedata().getStamp().isStamp(i_no);
}

int dMenu_Stamp_c::getStampNo(int i_row, int i_column) {
    if (l_slotType[getSlotNo(i_row, i_column)] == SLOT_STAMP_e) {
        return getSlotNo(i_row, i_column) + mPage * PAGE_STAMP_NUM;
    }
    return -1;
}

void dMenu_Stamp_c::setInfoText() {
    if (mpString != NULL && mpInfoText != NULL) {
        int slot = getSlotNo(mRow, mColumn);
        if (l_slotType[slot] == SLOT_STAMP_e && slot >= 0) {
            if (!isStamp(getStampNo(mRow, mColumn))) {
                strcpy(mpInfoText->getStringPtr(), "");
            } else {
                mpString->getString(getStampNo(mRow, mColumn) + 0xb4a, mpInfoText, NULL, NULL, NULL, 0);
            }
        } else {
            strcpy(mpInfoText->getStringPtr(), "");
        }
    }
}

void dMenu_Stamp_c::setPageText() {
    char text[0x80];
    if (mpString != NULL && mpPageText != NULL) {
        mpString->getString(0xaf2, mpPageText, NULL, NULL, NULL, 0);
        sprintf(text, mpPageText->getStringPtr(), mPage + 1, mPageNum);
        strcpy(mpPageText->getStringPtr(), text);
    }
}

void dMenu_Stamp_c::hideSlotText() {
    if (mpString != NULL) {
        for (int i = 0; i < SLOT_NUM; i++) {
            if (mpSlotText[i] != NULL) {
                mpSlotText[i]->hide();
            }
        }
    }
}

void dMenu_Stamp_c::setCursorPos() {
    int slot = getSlotNo(mRow, mColumn);
    if (mpSlotPane[slot] != NULL) {
        Vec pos = mpSlotPane[slot]->getGlobalVtxCenter(true, 0);
        if (mpDrawCursor != NULL) {
            mpDrawCursor->setPos(pos.x - 1.75f, pos.y - 1.5f, mpSlotCursorPane[slot]->getPanePtr(), false);
            mpDrawCursor->setParam(0.88f, 0.93f, 0.1f, 0.7f, 0.875f);
        }
    }
}

void dMenu_Stamp_c::updateStampPane() {
    for (int i = 0; i < STAMP_NUM; i++) {
        int page = i / PAGE_STAMP_NUM;
        int no = i % PAGE_STAMP_NUM;
        if (mpStampPane[i] == NULL) {
            continue;
        }
        if (mPage != page) {
            mpStampPane[i]->hide();
            continue;
        }

        // the last stamp appears by itself
        bool isAppear = i == STAMP_NUM - 1 && mProcess == PROC_LAST_STAMP_e;
        if (isStamp(i) && !isAppear) {
            mpStampPane[i]->show();
            mpEmptyPane[no]->hide();
        } else {
            mpStampPane[i]->hide();
            mpEmptyPane[no]->show();
        }

        int slot = getSlotNo(mRow, mColumn);
        if (no == (l_slotType[slot] == SLOT_STAMP_e ? slot : -1)) {
            mpSelectFrame[no]->show();
            mpFrame[no]->hide();
            mpStampPane[i]->scale(1.1f, 1.1f);
            mpSelectFrame[no]->scale(1.1f, 1.1f);
            mpStampPane[i]->setCornerColor(JUtility::TColor(0, 0, 0, 255));
        } else {
            mpSelectFrame[no]->hide();
            mpFrame[no]->show();
            mpStampPane[i]->scale(1.0f, 1.0f);
            mpSelectFrame[no]->scale(1.0f, 1.0f);
            mpStampPane[i]->setCornerColor(JUtility::TColor(255, 255, 255, 255));
        }
    }

    if (l_slotType[getSlotNo(mRow, mColumn)] == SLOT_POST_e) {
        mpPostSelectFrame->show();
        mpPostFrame->hide();
    } else {
        mpPostSelectFrame->hide();
        mpPostFrame->show();
    }
}

void dMenu_Stamp_c::setBButtonString(u16 i_stringID) {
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

void dMenu_Stamp_c::setAButtonString(u16 i_stringID) {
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

void dMenu_Stamp_c::updateButton() {
    setBButtonString(0x3f9);
    setAButtonString(l_slotType[getSlotNo(mRow, mColumn)] == SLOT_POST_e ? 0xaf3 : 0);
}

void dMenu_Stamp_c::updateScreen() {
    setInfoText();
    setPageText();
    hideSlotText();
    setCursorPos();
    updateStampPane();
    updateButton();
}

// Puts the cursor on the first stamp that was found
void dMenu_Stamp_c::selectFirstStamp() {
    for (int page = 0; page < mPageNum; page++) {
        mPage = page;
        for (int row = 0; row < ROW_NUM; row++) {
            for (int column = 0; column < COLUMN_NUM; column++) {
                if (l_slotType[getSlotNo(row, column)] == SLOT_STAMP_e &&
                    isStamp(getStampNo(row, column)))
                {
                    mRow = row;
                    mColumn = column;
                    updateScreen();
                    return;
                }
            }
        }
    }

    mRow = 0;
    mColumn = 1;
    mPage = 0;
    updateScreen();
}

void dMenu_Stamp_c::screenSetBack() {
    mpBackScreen = new J2DScreen();
    mpBackScreen->setPriority("zelda_stamps_background.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpBackScreen);
    mpBackParent = new CPaneMgr(mpBackScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpBackParent->scale(1.0f, 1.0f);
    mpBackParent->setAlpha(1);
    mpBackParent->setAlphaRate(1.0f);

    J2DTextBox* title = (J2DTextBox*)mpBackScreen->search(MULTI_CHAR('title_tx'));
    title->setFont(mDoExt_getRubyFont());
    title->setString(0x100, "");
    mpString->getString(0xaf0, title, NULL, NULL, NULL, 0);

    ResTIMG* image = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpBlackTex = new J2DPicture(image);
    mpBlackTex->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 255));
    mpBlackTex->setAlpha(0);
}

void dMenu_Stamp_c::screenSetMenu() {
    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_stamps_menu.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpScreen);
    mpParent = new CPaneMgr(mpScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpParent->scale(1.0f, 1.0f);
    mpParent->setAlphaRate(1.0f);

    mpInfoText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('info_txt'));
    mpInfoText->setFont(mpFont);
    mpInfoText->setString(0x100, "");
    setInfoText();

    mpPageText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('page_txt'));
    mpPageText->setFont(mpFont);
    mpPageText->setString(0x100, "");
    mPageNum = ceil((f32)STAMP_NUM / PAGE_STAMP_NUM);
    setPageText();

    mpPostText = (J2DTextBox*)mpScreen->search(MULTI_CHAR('post_txt'));
    mpPostText->setFont(mpFont);
    mpPostText->setString(0x40, "");
    mpString->getString(0xaf3, mpPostText, NULL, NULL, NULL, 0);
    mpPostPane = mpScreen->search(MULTI_CHAR('N_postbt'));
    mpItemParent = new CPaneMgr(mpScreen, MULTI_CHAR('n_item'), 2, NULL);

    const u64 slot_tag[SLOT_NUM] = {
        MULTI_CHAR('N_it0000'), MULTI_CHAR('N_it0001'), MULTI_CHAR('N_it0002'), MULTI_CHAR('N_it0003'), MULTI_CHAR('N_it0004'), MULTI_CHAR('N_it0005'),
        MULTI_CHAR('N_it0006'), MULTI_CHAR('N_it0007'), MULTI_CHAR('N_it0008'), MULTI_CHAR('N_it0009'),
        0, 0, 0, 0, MULTI_CHAR('N_postbt'),
    };
    const u64 text_tag[SLOT_NUM] = {
        MULTI_CHAR('it_t0000'), MULTI_CHAR('it_t0001'), MULTI_CHAR('it_t0002'), MULTI_CHAR('it_t0003'), MULTI_CHAR('it_t0004'), MULTI_CHAR('it_t0005'),
        MULTI_CHAR('it_t0006'), MULTI_CHAR('it_t0007'), MULTI_CHAR('it_t0008'), MULTI_CHAR('it_t0009'),
        0, 0, 0, 0, 0,
    };
    const u64 cursor_tag[SLOT_NUM] = {
        MULTI_CHAR('N_it0000'), MULTI_CHAR('N_it0001'), MULTI_CHAR('N_it0002'), MULTI_CHAR('N_it0003'), MULTI_CHAR('N_it0004'), MULTI_CHAR('N_it0005'),
        MULTI_CHAR('N_it0006'), MULTI_CHAR('N_it0007'), MULTI_CHAR('N_it0008'), MULTI_CHAR('N_it0009'),
        0, 0, 0, 0, MULTI_CHAR('N_postbt'),
    };
    for (int i = 0; i < SLOT_NUM; i++) {
        mpSlotPane[i] = slot_tag[i] != 0 ? new CPaneMgr(mpScreen, slot_tag[i], 2, NULL) : NULL;
        mpSlotCursorPane[i] = cursor_tag[i] != 0 ? new CPaneMgr(mpScreen, cursor_tag[i], 2, NULL) : NULL;
        if (text_tag[i] != 0) {
            mpSlotText[i] = (J2DTextBox*)mpScreen->search(text_tag[i]);
            mpSlotText[i]->setFont(mpFont);
            mpSlotText[i]->setString(0x100, "");
        } else {
            mpSlotText[i] = NULL;
        }
    }
    hideSlotText();

    // only the stamps of the running game can be posted
    if (mMode <= MODE_FILE_SELECT_e) {
        l_slotType[SLOT_NUM - 1] = SLOT_POST_e;
        mpSlotPane[SLOT_NUM - 1]->show();
    }

    static const u64 empty_tag[PAGE_STAMP_NUM] = {
        MULTI_CHAR('it_e01'), MULTI_CHAR('it_e02'), MULTI_CHAR('it_e03'), MULTI_CHAR('it_e04'), MULTI_CHAR('it_e05'), MULTI_CHAR('it_e06'),
        MULTI_CHAR('it_e07'), MULTI_CHAR('it_e08'), MULTI_CHAR('it_e09'), MULTI_CHAR('it_e10'),
    };
    static const u64 frame_tag[PAGE_STAMP_NUM] = {
        MULTI_CHAR('it_i0000'), MULTI_CHAR('it_i0001'), MULTI_CHAR('it_i0002'), MULTI_CHAR('it_i0003'), MULTI_CHAR('it_i0004'), MULTI_CHAR('it_i0005'),
        MULTI_CHAR('it_i0006'), MULTI_CHAR('it_i0007'), MULTI_CHAR('it_i0008'), MULTI_CHAR('it_i0009'),
    };
    static const u64 select_frame_tag[PAGE_STAMP_NUM] = {
        MULTI_CHAR('it_i0010'), MULTI_CHAR('it_i0011'), MULTI_CHAR('it_i0012'), MULTI_CHAR('it_i0013'), MULTI_CHAR('it_i0014'), MULTI_CHAR('it_i0019'),
        MULTI_CHAR('it_i0018'), MULTI_CHAR('it_i0017'), MULTI_CHAR('it_i0016'), MULTI_CHAR('it_i0015'),
    };
    for (int i = 0; i < PAGE_STAMP_NUM; i++) {
        mpEmptyPane[i] = mpScreen->search(empty_tag[i]);
        mpFrame[i] = mpScreen->search(frame_tag[i]);
        mpSelectFrame[i] = mpScreen->search(select_frame_tag[i]);
    }

    static const u64 stamp_tag[STAMP_NUM] = {
        MULTI_CHAR('it_s0000'), MULTI_CHAR('it_s0001'), MULTI_CHAR('it_s0002'), MULTI_CHAR('it_s0003'), MULTI_CHAR('it_s0004'), MULTI_CHAR('it_s0005'),
        MULTI_CHAR('it_s0006'), MULTI_CHAR('it_s0007'), MULTI_CHAR('it_s0008'), MULTI_CHAR('it_s0009'), MULTI_CHAR('it_s0010'), MULTI_CHAR('it_s0011'),
        MULTI_CHAR('it_s0012'), MULTI_CHAR('it_s0013'), MULTI_CHAR('it_s0014'), MULTI_CHAR('it_s0015'), MULTI_CHAR('it_s0016'), MULTI_CHAR('it_s0017'),
        MULTI_CHAR('it_s0018'), MULTI_CHAR('it_s0019'), MULTI_CHAR('it_s0020'), MULTI_CHAR('it_s0021'), MULTI_CHAR('it_s0022'), MULTI_CHAR('it_s0023'),
        MULTI_CHAR('it_s0024'), MULTI_CHAR('it_s0025'), MULTI_CHAR('it_s0026'), MULTI_CHAR('it_s0027'), MULTI_CHAR('it_s0028'), MULTI_CHAR('it_s0029'),
        MULTI_CHAR('it_s0030'), MULTI_CHAR('it_s0031'), MULTI_CHAR('it_s0032'), MULTI_CHAR('it_s0033'), MULTI_CHAR('it_s0034'), MULTI_CHAR('it_s0035'),
        MULTI_CHAR('it_s0036'), MULTI_CHAR('it_s0037'), MULTI_CHAR('it_s0038'), MULTI_CHAR('it_s0039'), MULTI_CHAR('it_s0040'), MULTI_CHAR('it_s0041'),
        MULTI_CHAR('it_s0042'), MULTI_CHAR('it_s0043'), MULTI_CHAR('it_s0044'), MULTI_CHAR('it_s0045'), MULTI_CHAR('it_s0046'), MULTI_CHAR('it_s0047'),
        MULTI_CHAR('it_s0048'), MULTI_CHAR('it_s0049'),
    };
    for (int i = 0; i < STAMP_NUM; i++) {
        mpStampPane[i] = (J2DPicture*)mpScreen->search(stamp_tag[i]);
    }
    mpPostSelectFrame = mpScreen->search(MULTI_CHAR('post_im1'));
    mpPostFrame = mpScreen->search(MULTI_CHAR('post_img'));
    updateStampPane();

    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, NULL);
    mpDrawCursor->setAlphaRate(1.0f);
    setCursorPos();

    mpAnmCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    mpAnmCsr->create();
    mpCsr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    mpCsr->set(mpAnmCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(mpCsr);
    mpBloObj = new dCsr_mng_c::bloObj_c();
    mpBloObj->create(mpScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(mpBloObj);
}

void dMenu_Stamp_c::screenSetButton() {
    static const u64 text_a_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};
    static const u64 text_b_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

    mpButtonScreen = new J2DScreen();
    mpButtonScreen->setPriority("zelda_stamps_buttons.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpButtonScreen);
    mpButtonParent = new CPaneMgr(mpButtonScreen, MULTI_CHAR('n_all2'), 2, NULL);
    mpButtonParent->scale(1.0f, 1.0f);
    mpButtonParent->setAlphaRate(1.0f);

    // both buttons use the values of the A button
    mpButtonAB[0] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonAB[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX, g_drawHIO.mCollectScreen.mButtonAPosY);
    mpButtonAB[0]->scale(g_drawHIO.mCollectScreen.mButtonAScale, g_drawHIO.mCollectScreen.mButtonAScale);
    mpButtonText[0] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonText[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX, g_drawHIO.mCollectScreen.mButtonATextPosY);
    mpButtonText[0]->scale(g_drawHIO.mCollectScreen.mButtonATextScale, g_drawHIO.mCollectScreen.mButtonATextScale);
    mpButtonAB[1] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonAB[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX, g_drawHIO.mCollectScreen.mButtonAPosY);
    mpButtonAB[1]->scale(g_drawHIO.mCollectScreen.mButtonAScale, g_drawHIO.mCollectScreen.mButtonAScale);
    mpButtonText[1] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('b_text_n'), 0, NULL);
    mpButtonText[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX, g_drawHIO.mCollectScreen.mButtonATextPosY);
    mpButtonText[1]->scale(g_drawHIO.mCollectScreen.mButtonATextScale, g_drawHIO.mCollectScreen.mButtonATextScale);

    for (int i = 0; i < 2; i++) {
        mpAButtonString[i] = (J2DTextBox*)mpButtonScreen->search(text_a_tag[i]);
        mpBButtonString[i] = (J2DTextBox*)mpButtonScreen->search(text_b_tag[i]);
        mpAButtonPicture = (J2DPicture*)mpButtonScreen->search(MULTI_CHAR('a_btn_cp'));
        mpBButtonPicture = (J2DPicture*)mpButtonScreen->search(MULTI_CHAR('b_btn_cp'));
        mpAButtonString[i]->setFont(mpFont);
        mpBButtonString[i]->setFont(mpFont);
        mpAButtonString[i]->setString(0x20, "");
        mpBButtonString[i]->setString(0x20, "");
    }
}

void dMenu_Stamp_c::screenSetMessage() {
    mpMessageScreen = new J2DScreen();
    mpMessageScreen->setPriority("zelda_stamps_message.blo", 0x20000, mpArchive);
    dPaneClass_showNullPane(mpMessageScreen);
    mpMessageParent = new CPaneMgr(mpMessageScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpMessageParent->scale(1.0f, 1.0f);
    mpMessageParent->setAlphaRate(1.0f);
    mpMessageParent->hide();

    mpMessageScreen->search(MULTI_CHAR('msg_back'));
    J2DTextBox* text = (J2DTextBox*)mpMessageScreen->search(MULTI_CHAR('msg_text'));
    text->setFont(mpFont);
    text->setString(0x100, "");
    mpString->getString(0xaf6, text, NULL, NULL, NULL, 0);
}

void dMenu_Stamp_c::select_init() {
    updateScreen();
}

void dMenu_Stamp_c::lastStamp_init() {
    mTimer = 0;
    mRow = 1;
    mColumn = COLUMN_NUM - 1;
    mPage = mPageNum - 1;
    updateScreen();
}

void dMenu_Stamp_c::message_init() {
    mpMessageParent->show();
    mpMessageParent->setAlpha(0);
    mTimer = 0;
}

void dMenu_Stamp_c::initProcess() {
    switch (mProcess) {
    case PROC_SELECT_e:
        select_init();
        break;
    case PROC_LAST_STAMP_e:
        lastStamp_init();
        break;
    case PROC_MESSAGE_e:
        message_init();
        break;
    }
}

void dMenu_Stamp_c::_create() {
    mpString = new dMsgString_c();
    mpFont = mDoExt_getMesgFont();
    screenSetBack();
    screenSetMenu();
    screenSetButton();
    screenSetMessage();
    selectFirstStamp();
    mProcess = mMode == MODE_COMPLETE_e ? PROC_LAST_STAMP_e : PROC_SELECT_e;
    initProcess();
}

int dMenu_Stamp_c::_open() {
    if (mpArchive != NULL) {
        selectFirstStamp();
        mStatus = STATUS_MOVE_e;
        return 1;
    }

    if (mpMount == NULL) {
        mpMount = mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/stampResR.arc", 0, NULL);
    }
    if (!mpMount->sync()) {
        return 0;
    }
    mpArchive = mpMount->getArchive();
    delete mpMount;
    mpMount = NULL;
    _create();
    mStatus = STATUS_MOVE_e;
    return 1;
}

int dMenu_Stamp_c::_close() {
    mStatus = STATUS_OPEN_e;
    return 1;
}

// Returns whether a stamp is touched
bool dMenu_Stamp_c::touchMove() {
    if (mpBloObj != NULL) {
        mpBloObj->calc();
    }

    if (mpCsr->m_pointed_obj == mpBloObj && mpBloObj->m_pane_handle != NULL) {
        J2DPane* pane = mpBloObj->m_pane_handle;
        for (int row = 0; row < ROW_NUM; row++) {
            for (int column = 0; column < COLUMN_NUM; column++) {
                CPaneMgr* slotPane = mpSlotPane[getSlotNo(row, column)];
                if (slotPane == NULL || slotPane->getPanePtr() != pane) {
                    continue;
                }
                if (mRow == row && mColumn == column) {
                    return true;
                }
                if (mMode == MODE_NOTICE_e) {
                    mStatus = STATUS_CLOSE_e;
                    Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
                    return true;
                }
                Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
                mRow = row;
                mColumn = column;
                updateScreen();
                return true;
            }
        }
    } else if (mpCsr->m_touch_pane != NULL) {
        return true;
    }
    return false;
}

void dMenu_Stamp_c::select_move() {
    if (mDoGph_gInf_c::getFader()->getStatus() != 1) {
        return;
    }

    bool isTouch = touchMove();
    if (mMode == MODE_NOTICE_e &&
        (dMw_A_TRIGGER() || dMw_B_TRIGGER() || dHdPad_isMenuLeft() || dHdPad_isMenuRight() ||
         dHdPad_isMenuUp() || dHdPad_isMenuDown() || dHdPad_isMenuPageLeft() ||
         dHdPad_isMenuPageRight() || dHdPad_isExitMenu()))
    {
        mStatus = STATUS_CLOSE_e;
        Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        return;
    }

    if (dMw_A_TRIGGER() || mpCsr->isTouchEnd(mpPostPane)) {
        if (l_slotType[getSlotNo(mRow, mColumn)] == SLOT_POST_e) {
            for (int i = 0; i < STAMP_NUM; i++) {
                char name[0x10];
                sprintf(name, "stamp%d.tga", i);
                JKRArchive::SDIFileEntry* entry = NULL;
                if (isStamp(i)) {
                    entry = mpArchive->findTypeResource('TIMG', name);
                }
                if (entry != NULL) {
                    mpStampData[i] = mpArchive->getResource(entry->file_id);
                    mStampDataSize[i] = entry->data_size;
                } else {
                    mpStampData[i] = NULL;
                    mStampDataSize[i] = 0;
                }
            }
            if (mDoHdMiiverse_postStamps(mDoHdMiiverse_c::sInstance, STAMP_NUM, mpStampData, mStampDataSize)) {
                mProcess = PROC_POST_e;
                mpDrawCursor->setAlphaRate(0.0f);
                Z2GetAudioMgr()->seStart(Z2SE_SY_EXP_WIN_OPEN, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
                dMeter2Info_set2DVibration();
            }
        }
        return;
    }

    if (dMw_B_TRIGGER()) {
        mStatus = STATUS_CLOSE_e;
        return;
    }
    if (isTouch) {
        return;
    }

    u32 row = mRow;
    u32 column = mColumn;
    int page = mPage;
    if (dHdPad_isMenuLeft()) {
        if (l_slotType[getSlotNo(mRow, mColumn)] != SLOT_POST_e) {
            column--;
        }
    } else if (dHdPad_isMenuRight()) {
        if (l_slotType[getSlotNo(mRow, mColumn)] != SLOT_POST_e) {
            column++;
        }
    } else if (dHdPad_isMenuUp()) {
        row--;
    } else if (dHdPad_isMenuDown()) {
        row++;
        if (row == ROW_NUM - 1) {
            column = COLUMN_NUM - 1;
        }
    } else if (dHdPad_isMenuPageLeft()) {
        page = (mPageNum + mPage - 1) % mPageNum;
    } else if (dHdPad_isMenuPageRight()) {
        page = (mPageNum + mPage + 1) % mPageNum;
    }

    if ((column != mColumn || row != mRow || page != mPage) && column < COLUMN_NUM &&
        row < ROW_NUM && l_slotType[getSlotNo(row, column)] != SLOT_NONE_e)
    {
        if (page != mPage) {
            Z2GetAudioMgr()->seStart(Z2SE_SY_MENU_SUB_NEXT, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        } else {
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
        mPage = page;
        mColumn = column;
        mRow = row;
        updateScreen();
    }
}

void dMenu_Stamp_c::post_move() {
    if (mDoHdMiiverse_c::sInstance->isBusy() && mDoHdErr_getState() == 0) {
        int code;
        if (mDoHdMiiverse_c::sInstance->getError(&code, true)) {
            mDoHdErrorViewer_c::sInstance->show(code, NULL, NULL, NULL);
        } else {
            mpDrawCursor->setAlphaRate(1.0f);
            mProcess = PROC_SELECT_e;
        }
    }
}

void dMenu_Stamp_c::lastStamp_move() {
    if (mDoGph_gInf_c::getFader()->getStatus() != 1) {
        return;
    }

    touchMove();
    mTimer++;
    if (mTimer < 30) {
        return;
    }
    if (mTimer == 30) {
        mDoAud_subBgmStart(Z2BGM_ITEM_GET_POU);
        dComIfGp_setMesgBgmOn();
    } else if (mTimer <= 60) {
        mpEmptyPane[PAGE_STAMP_NUM - 1]->hide();
        mpStampPane[STAMP_NUM - 1]->show();
        mpStampPane[STAMP_NUM - 1]->setAlpha((mTimer - 30) * 255.0f / 30.0f);
    } else if (mTimer <= 90) {
        mpStampPane[STAMP_NUM - 1]->setAlpha(255);
    } else {
        g_dComIfG_gameInfo.info.getSavedata().getStamp().setStamp(STAMP_NUM - 1, true);
        mProcess = PROC_MESSAGE_e;
    }
}

void dMenu_Stamp_c::message_move() {
    mTimer++;
    if (mTimer <= 30) {
        mpMessageParent->setAlpha(mTimer * 255.0f / 30.0f);
        return;
    }

    mpMessageParent->setAlpha(255);
    if (dMw_A_TRIGGER() || dMw_B_TRIGGER()) {
        mStatus = STATUS_CLOSE_e;
        Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_CANCEL, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
    }
}

void dMenu_Stamp_c::_move() {
    int process = mProcess;
    switch (mProcess) {
    case PROC_SELECT_e:
        select_move();
        break;
    case PROC_POST_e:
        post_move();
        break;
    case PROC_LAST_STAMP_e:
        lastStamp_move();
        break;
    case PROC_MESSAGE_e:
        message_move();
        break;
    }
    if (process != mProcess) {
        initProcess();
    }
}

void dMenu_Stamp_c::draw() {
    if (mpArchive != NULL) {
        J2DGrafContext* grafPort = dComIfGp_getCurrentGrafPort();
        if (mpBlackTex != NULL) {
            mpBlackTex->setAlpha(255);
            mpBlackTex->draw(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                             mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(), false, false, false);
        }
        if (mpBackScreen != NULL) {
            mpBackScreen->draw(0.0f, 0.0f, grafPort);
        }
        if (mpScreen != NULL) {
            mpScreen->draw(0.0f, 0.0f, grafPort);
        }
        if (mpButtonScreen != NULL) {
            mpButtonScreen->draw(0.0f, 0.0f, grafPort);
        }
        if (mpDrawCursor != NULL) {
            mpDrawCursor->draw();
        }
        if (mpMessageScreen != NULL) {
            mpMessageScreen->draw(0.0f, 0.0f, NULL);
        }
    }
}

bool dMenu_Stamp_c::isSync() {
    return mpArchive != NULL;
}
