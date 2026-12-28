/**
 * d_menu_letter.cpp
 * Menu - Letters
 *
 * HD: written anew. The list is always next to the text of the selected letter.
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_menu_letter.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "d/d_com_inf_game.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_hd_page.h"
#include "d/d_lib.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_string.h"
#include "m_Do/m_Do_graphic.h"
#include <cstdio>
#include <cstring>


#define D_MENU_LETTER_NUM 64

typedef void (dMenu_Letter_c::*initFunc)();
static initFunc map_init_process[] = {
    &dMenu_Letter_c::wait_init,
};

typedef void (dMenu_Letter_c::*moveFunc)();
static moveFunc map_move_process[] = {
    &dMenu_Letter_c::wait_move,
};

static dComIfG_inf_c::baseCsr_c* l_anmCsr;
static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_bloObj;

dMenu_Letter_c::dMenu_Letter_c(JKRExpHeap* i_heap, STControl* i_stick, CSTControl* i_cstick) {
    mpHeap = i_heap;
    mpStick = i_stick;
    mpArchive = NULL;
    mpMount = NULL;
    mStatus = 1;
    mProcess = 0;
    mTouchArrow = ARROW_NONE;
    dMw_openMenuUi();
}

dMenu_Letter_c::~dMenu_Letter_c() {
    dCsr_mng_c::releaseObj(l_bloObj);
    delete l_bloObj;
    l_bloObj = NULL;

    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;

    delete l_anmCsr;
    l_anmCsr = NULL;

    delete mpString;
    mpString = NULL;

    delete mpBg;
    mpBg = NULL;

    delete mpBaseScreen;
    mpBaseScreen = NULL;

    delete mpMenuScreen;
    mpMenuScreen = NULL;

    delete mpTitleScreen;
    mpTitleScreen = NULL;

    delete mpIconScreen;
    mpIconScreen = NULL;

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
    dMw_closeMenuUi();
}

// shows which letters are read; the open one keeps its mark
void dMenu_Letter_c::updateReadMark() {
    for (int i = 0; i < D_MENU_LETTER_NUM; i++) {
        for (int j = 0; j < mpList->getNum(); j++) {
            if (dMenu_Letter::getLetterText(i) == mpMenuScreen->getItem(j)->getValue()) {
                if (dComIfGs_isLetterReadFlag(i)) {
                    if (mpMenuScreen->getItem(j)->getValue() != mTextID) {
                        mpList->getItem(j)->setRead(1);
                    }
                } else {
                    mpList->getItem(j)->setRead(0);
                }
            }
        }
    }
}

void dMenu_Letter_c::setLetter(int i_index, int i_page) {
    mTextID = mpMenuScreen->select(i_index);
    for (int i = 0; i < D_MENU_LETTER_NUM; i++) {
        if (dMenu_Letter::getLetterText(i) == mTextID) {
            dComIfGs_onLetterReadFlag(i);
        }
    }
    updateReadMark();

    mTextPage = i_page;
    mLineMax = dComIfGp_getLanguage() == 0 ? 9 : 12;
    mpString->getStringPage(mTextID, i_page, mLineMax, mpText, mpRubyText, NULL, NULL, 0);
    mPageMax = mpString->getPageMax(mLineMax);

    dMenuElement_Screen* screen = mpBaseScreen;
    screen->setText(0xaf2, MULTI_CHAR('pageText'), false);
    char* stringPtr =
        ((J2DTextBox*)screen->getScreen()->search(MULTI_CHAR('pageText')))->getStringPtr();
    char buffer[128];
    sprintf(buffer, stringPtr, i_page + 1, mPageMax);
    strcpy(stringPtr, buffer);
    screen->setVisible(MULTI_CHAR('pageTurn'), mPageMax > 1);
}

void dMenu_Letter_c::init() {
    (this->*map_init_process[mProcess])();
}

void dMenu_Letter_c::_create() {
    mpString = new dMsgString_c();
    mpBg = new dMenuElement_Background();
    mpBaseScreen =
        new dMenuElement_Screen(mpArchive, "zelda_letter_base.blo", MULTI_CHAR('n_all'), mpString);
    J2DTextBox* pageText =
        (J2DTextBox*)mpBaseScreen->getScreen()->search(MULTI_CHAR('pageText'));
    pageText->setFont(mDoExt_getMesgFont());
    pageText->setString(0x80, "");
    mpMenuScreen = mpList =
        new dMenuElement_VerticalMenu(mpArchive, "zelda_letter_menuItem.blo", MULTI_CHAR('n_all'), mpString);
    mpTitleScreen =
        new dMenuElement_Screen(mpArchive, "zelda_letter_title.blo", MULTI_CHAR('n_all'), mpString);
    mpTitleScreen->setText(0x4c8, MULTI_CHAR('f_t00'), true);

    for (int i = 0; i < D_MENU_LETTER_NUM; i++) {
        if (dComIfGs_isLetterGetFlag(i)) {
            mpList->add(dMenu_Letter::getLetterSubject(i), dMenu_Letter::getLetterName(i),
                        dMenu_Letter::getLetterText(i));
            mpList->getItem(mpList->getNum() - 1)->setRead(dComIfGs_isLetterReadFlag(i) != 0);
        }
    }
    mLetterNum = mpList->getNum();
    mIndex = 0;
    mPage = 0;
    field_0x58 = 0;

    dMenuElement_ButtonHelp* icon =
        new dMenuElement_ButtonHelp(mpArchive, "zelda_collect_soubi_do_icon_parts_revo.blo",
                             MULTI_CHAR('n_all2'), mpString);
    mpIconScreen = icon;
    icon->setAButtonString(0);
    icon->setBButtonString(0x3f9);

    if (dComIfGp_getLanguage() == 0) {
        mpText = (J2DTextBox*)mpBaseScreen->getScreen()->search(MULTI_CHAR('lett_j_t'));
        mpText->setFont(mDoExt_getMesgFont());
        if (dComIfGs_getOptRuby() == 0) {
            mpRubyText = (J2DTextBox*)mpBaseScreen->getScreen()->search(MULTI_CHAR('lett_j_f'));
            mpRubyText->setFont(mDoExt_getMesgFont());
        } else {
            mpRubyText = NULL;
        }
    } else {
        mpText = (J2DTextBox*)mpBaseScreen->getScreen()->search(MULTI_CHAR('lett_w_t'));
        mpText->setFont(mDoExt_getMesgFont());
        mpRubyText = NULL;
    }
    setLetter(mIndex, mPage);

    l_anmCsr = new dComIfG_inf_c::baseCsr_c(1, "LEGACY_cursor");
    l_anmCsr->create();
    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(l_anmCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(l_csr);
    l_bloObj = new dCsr_mng_c::bloObj_c();
    l_bloObj->create(mpBaseScreen->getScreen(), 2, 0, 0);
    dCsr_mng_c::entryObj(l_bloObj);
    init();
}

int dMenu_Letter_c::_open() {
    if (mpMount == NULL) {
        mpMount = mDoDvdThd_mountArchive_c::create("/res/LayoutRevo/letresR.arc", 0, NULL);
    }
    if (mpArchive == NULL) {
        if (!mpMount->sync()) {
            return 0;
        }
        mpArchive = (JKRArchive*)mpMount->getArchive();
        delete mpMount;
        mpMount = NULL;
        _create();
    }
    mStatus = 2;
    return 1;
}

int dMenu_Letter_c::_close() {
    mStatus = 0;
    return 1;
}

void dMenu_Letter_c::_move() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mpHeap);

    if (l_bloObj != NULL) {
        l_bloObj->calc();
    }
    mTouchArrow = ARROW_NONE;
    if (l_csr->m_pointed_obj == l_bloObj && l_bloObj->m_pane_handle != NULL &&
        l_csr->isTouchEnd())
    {
        if (l_bloObj->m_pane_handle->mInfoTag == MULTI_CHAR('N_pageUp')) {
            mTouchArrow = ARROW_UP;
        } else if (l_bloObj->m_pane_handle->mInfoTag == MULTI_CHAR('N_pageDn')) {
            mTouchArrow = ARROW_DOWN;
        }
    }

    u8 process = mProcess;
    (this->*map_move_process[mProcess])();
    if (process != mProcess) {
        (this->*map_init_process[mProcess])();
    }

    mpBg->move();
    mpBaseScreen->move();
    mpMenuScreen->move();
    mpTitleScreen->move();
    mpIconScreen->move();
    dMenuElement_Screen* screen = mpBaseScreen;
    screen->setAlpha(MULTI_CHAR('PICT_LA0'), mPage > 0 ? 255 : 96);
    screen->setAlpha(MULTI_CHAR('PICT_RA0'), mPage + 1 < mPageMax ? 255 : 96);
    mDoExt_setCurrentHeap(heap);
}

void dMenu_Letter_c::_draw() {
    if (mpArchive != NULL) {
        mpBg->draw();
        mpBaseScreen->draw();
        mpMenuScreen->draw();
        mpTitleScreen->draw();
        mpIconScreen->draw();
        mpString->getStringPage(mTextID, mTextPage, mLineMax, mpText, mpRubyText, NULL, NULL, 0);
        mpString->drawOutFont(mpText, -1.0f);
    }
}

void dMenu_Letter_c::wait_init() {}

void dMenu_Letter_c::wait_move() {
    if (mDoGph_gInf_c::getFader()->mStatus != 1) {
        return;
    }
    if (dMw_B_TRIGGER()) {
        mStatus = 3;
        return;
    }

    int oldIndex = mIndex;
    int touchIndex = mpList->getTouchIndex();
    if (touchIndex >= 0) {
        if (touchIndex != mIndex) {
            mIndex = touchIndex;
            mPage = 0;
            setLetter(mIndex, mPage);
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    } else if (dHdPad_isMenuUp()) {
        if (mIndex > 0) {
            mIndex--;
            mPage = 0;
            setLetter(mIndex, mPage);
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    } else if (dHdPad_isMenuDown()) {
        if (mIndex + 1 < mLetterNum) {
            mIndex++;
            mPage = 0;
            setLetter(mIndex, mPage);
            Z2GetAudioMgr()->seStart(Z2SE_SY_CURSOR_ITEM, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
        }
    }

    if (oldIndex == mIndex) {
        if (dHdPad_isMenuPageLeft()) {
            if (mPage > 0) {
                mPage--;
                setLetter(mIndex, mPage);
                Z2GetAudioMgr()->seStart(Z2SE_SY_LETTER_NEXT_PAGE, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
        } else if (dHdPad_isMenuPageRight()) {
            if (mPage + 1 < mPageMax) {
                mPage++;
                setLetter(mIndex, mPage);
                Z2GetAudioMgr()->seStart(Z2SE_SY_LETTER_NEXT_PAGE, NULL, 0, 0, 1.0f, 1.0f, -1.0f,
                                         -1.0f, 0);
            }
        }
    }
}
