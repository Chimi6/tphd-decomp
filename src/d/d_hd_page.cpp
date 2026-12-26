#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_page.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_select_cursor.h"
#include "m_Do/m_Do_ext.h"
#include <cstring>

// HD: this file is new. It holds the parts the letter page is built from.

dMenuElement_Background::dMenuElement_Background() {
    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG', "tt_block8x8.bti");
    mpPicture = new J2DPicture(timg);
    mpPicture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(0, 0, 0, 255));
    mpPicture->setAlpha(0);
}

dMenuElement_Background::~dMenuElement_Background() {
    delete mpPicture;
    mpPicture = NULL;
}

void dMenuElement_Background::draw() {
    u8 alpha = mpPicture->getAlpha();
    mpPicture->setAlpha(255);
    mpPicture->draw(mDoGph_gInf_c::getMinXF(), mDoGph_gInf_c::getMinYF(),
                    mDoGph_gInf_c::getWidthF(), mDoGph_gInf_c::getHeightF(), false, false, false);
    mpPicture->setAlpha(alpha);
}

dMenuElement_Screen::dMenuElement_Screen(JKRArchive* i_archive, const char* i_name,
                                         u64 i_parentTag, dMsgString_c* i_string) {
    mpScreen = new J2DScreen();
    mpScreen->setPriority(i_name, 0x20000, i_archive);
    dPaneClass_showNullPane(mpScreen);

    mpParent = new CPaneMgr(mpScreen, i_parentTag, 2, NULL);
    mpParent->scale(1.0f, 1.0f);
    mpParent->setAlphaRate(1.0f);
    mpString = i_string;
}

dMenuElement_Screen::~dMenuElement_Screen() {
    delete mpParent;
    mpParent = NULL;
    delete mpScreen;
    mpScreen = NULL;
}

void dMenuElement_Screen::draw() {
    if (mpScreen != NULL) {
        mpScreen->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
    }
}

void dMenuElement_Screen::setText(u32 i_stringID, u64 i_tag, bool i_rubyFont) {
    J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(i_tag);
    textBox->setFont(i_rubyFont ? mDoExt_getRubyFont() : mDoExt_getMesgFont());
    mpString->getString(i_stringID, textBox, NULL, NULL, NULL, 0);
}

u8 dMenuElement_Screen::setTextPage(u32 i_stringID, u64 i_tag, u8 i_page, bool i_rubyFont) {
    J2DTextBox* textBox = (J2DTextBox*)mpScreen->search(i_tag);
    textBox->setFont(i_rubyFont ? mDoExt_getRubyFont() : mDoExt_getMesgFont());
    mpString->getStringPage(i_stringID, i_page, 12, textBox, NULL, NULL, NULL, 0);
    return mpString->getPageMax(12);
}

void dMenuElement_Screen::setVisible(u64 i_tag, bool i_visible) {
    J2DPane* pane = mpScreen->search(i_tag);
    if (i_visible) {
        pane->show();
    } else {
        pane->hide();
    }
}

void dMenuElement_Screen::setAlpha(u64 i_tag, u8 i_alpha) {
    mpScreen->search(i_tag)->setAlpha(i_alpha);
}

dMenuElement_Cursur::dMenuElement_Cursur(JKRArchive* i_archive, const char* i_name,
                                         u64 i_parentTag, dMsgString_c* i_string)
    : dMenuElement_Screen(i_archive, i_name, i_parentTag, i_string) {
    mpDrawCursor = new dSelect_cursor_c(2, 1.0f, NULL);
    mpDrawCursor->setAlphaRate(1.0f);

    mpBaseCsr = new dComIfG_inf_c::baseCsr_c(0, "LEGACY_cursor");
    mpBaseCsr->create();

    mpCsr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    mpCsr->set(mpBaseCsr, 2, 0, 0);
    dCsr_mng_c::entryCsr(mpCsr);

    mpBloObj = new dCsr_mng_c::bloObj_c();
    mpBloObj->create(mpScreen, 2, 0, 0);
    dCsr_mng_c::entryObj(mpBloObj);
}

dMenuElement_Cursur::~dMenuElement_Cursur() {
    if (mpBaseCsr != NULL) {
        delete mpBaseCsr;
        mpBaseCsr = NULL;
    }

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

    if (mpDrawCursor != NULL) {
        delete mpDrawCursor;
        mpDrawCursor = NULL;
    }
}

void dMenuElement_Cursur::draw() {
    dMenuElement_Screen::draw();
    mpDrawCursor->draw();
}

void dMenuElement_Cursur::setCursorPos(const Vec& i_pos, J2DPane* i_pane) {
    if (mpDrawCursor != NULL) {
        mpDrawCursor->setPos(i_pos.x, i_pos.y, i_pane, false);
        mpDrawCursor->setParam(0.95f, 1.0f, 0.03f, 0.7f, 0.7f);
    }
}

dMenuElement_ButtonHelp::dMenuElement_ButtonHelp(JKRArchive* i_archive, const char* i_name,
                                                 u64 i_parentTag, dMsgString_c* i_string)
    : dMenuElement_Screen(i_archive, i_name, i_parentTag, i_string) {
    static const u64 text_a_tag[2] = {MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at')};
    static const u64 text_b_tag[2] = {MULTI_CHAR('cont_bt1'), MULTI_CHAR('cont_bt')};

    mpButtonAB[0] = new CPaneMgr(mpScreen, MULTI_CHAR('g_abtn_n'), 0, NULL);
    mpButtonAB[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
                             g_drawHIO.mCollectScreen.mButtonAPosY);
    mpButtonAB[0]->scale(g_drawHIO.mCollectScreen.mButtonAScale,
                         g_drawHIO.mCollectScreen.mButtonAScale);

    mpButtonAB[1] = new CPaneMgr(mpScreen, MULTI_CHAR('g_bbtn_n'), 0, NULL);
    mpButtonAB[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonAPosX,
                             g_drawHIO.mCollectScreen.mButtonAPosY);
    mpButtonAB[1]->scale(g_drawHIO.mCollectScreen.mButtonAScale,
                         g_drawHIO.mCollectScreen.mButtonAScale);

    mpButtonText[0] = new CPaneMgr(mpScreen, MULTI_CHAR('a_text_n'), 0, NULL);
    mpButtonText[0]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
                               g_drawHIO.mCollectScreen.mButtonATextPosY);
    mpButtonText[0]->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
                           g_drawHIO.mCollectScreen.mButtonATextScale);

    mpButtonText[1] = new CPaneMgr(mpScreen, MULTI_CHAR('b_text_n'), 0, NULL);
    mpButtonText[1]->paneTrans(g_drawHIO.mCollectScreen.mButtonATextPosX,
                               g_drawHIO.mCollectScreen.mButtonATextPosY);
    mpButtonText[1]->scale(g_drawHIO.mCollectScreen.mButtonATextScale,
                           g_drawHIO.mCollectScreen.mButtonATextScale);

    for (int i = 0; i < 2; i++) {
        mpAButtonString[i] = (J2DTextBox*)mpScreen->search(text_a_tag[i]);
        mpAButtonPicture = (J2DPicture*)mpScreen->search(MULTI_CHAR('a_btn_cp'));
        mpAButtonString[i]->setFont(mDoExt_getMesgFont());
        mpAButtonString[i]->setString(0x20, "");
    }

    for (int i = 0; i < 2; i++) {
        mpBButtonString[i] = (J2DTextBox*)mpScreen->search(text_b_tag[i]);
        mpBButtonPicture = (J2DPicture*)mpScreen->search(MULTI_CHAR('b_btn_cp'));
        mpBButtonString[i]->setFont(mDoExt_getMesgFont());
        mpBButtonString[i]->setString(0x20, "");
    }
}

dMenuElement_ButtonHelp::~dMenuElement_ButtonHelp() {
    for (int i = 0; i < 2; i++) {
        if (mpButtonAB[i] != NULL) {
            delete mpButtonAB[i];
            mpButtonAB[i] = NULL;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (mpButtonText[i] != NULL) {
            delete mpButtonText[i];
            mpButtonText[i] = NULL;
        }
    }
}

// a button without a text is shown darker
static void setButtonPicture(J2DPicture* i_picture, bool i_active) {
    if (i_active) {
        i_picture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(255, 255, 255, 255));
    } else {
        i_picture->setBlackWhite(JUtility::TColor(0, 0, 0, 0), JUtility::TColor(128, 128, 128, 255));
    }
}

void dMenuElement_ButtonHelp::setAButtonString(u32 i_stringID) {
    for (int i = 0; i < 2; i++) {
        if (i_stringID == 0) {
            strcpy(mpAButtonString[i]->getStringPtr(), "");
        } else {
            dMeter2Info_getStringKanji(i_stringID, mpAButtonString[i]->getStringPtr(), NULL);
        }
    }
    setButtonPicture(mpAButtonPicture, i_stringID != 0);
}

void dMenuElement_ButtonHelp::setBButtonString(u32 i_stringID) {
    for (int i = 0; i < 2; i++) {
        if (i_stringID == 0) {
            strcpy(mpBButtonString[i]->getStringPtr(), "");
        } else {
            dMeter2Info_getStringKanji(i_stringID, mpBButtonString[i]->getStringPtr(), NULL);
        }
    }
    setButtonPicture(mpBButtonPicture, i_stringID != 0);
}

void dMenuElement_VerticalMenuItem::setRead(int i_read) {
    if (mpNewIcon != NULL) {
        if (i_read == 0) {
            mpNewIcon->show();
        } else {
            mpNewIcon->hide();
        }
    }
    if ((u32)mTitleColor[0] != 0 && i_read == 0) {
        mpTitle->setFontColor(mTitleColor[0], mTitleColor[0]);
    }

    if (mpReadIcon != NULL) {
        if (i_read == 1) {
            mpReadIcon->show();
        } else {
            mpReadIcon->hide();
        }
    }
    if ((u32)mTitleColor[1] != 0 && i_read == 1) {
        mpTitle->setFontColor(mTitleColor[1], mTitleColor[1]);
    }
}

dMenuElement_VerticalMenuItem::dMenuElement_VerticalMenuItem(int i_index, J2DScreen* i_screen,
                                                             dMsgString_c* i_string) {
    mpScreen = i_screen;
    mpPane = mpScreen->search(MULTI_CHAR('menun_0A') + i_index);
    mpTouchPane = mpScreen->search(MULTI_CHAR('N_menu0A') + i_index);
    mpPane->setAlpha(0);
    mpPaneMgr = new CPaneMgr(mpPane, 0, NULL);
    mpString = i_string;
    mValue = 0;

    // HD asks for the type at run time here (dynamic_cast)
    mpTitle = (J2DTextBox*)mpScreen->search(MULTI_CHAR('menutp0A') + i_index);
    mpTitle->setFont(mDoExt_getMesgFont());
    mpName = (J2DTextBox*)mpScreen->search(MULTI_CHAR('menuts0A') + i_index);
    mpName->setFont(mDoExt_getMesgFont());
    mpFrame = (J2DPicture*)mpScreen->search(MULTI_CHAR('menurg0A') + i_index);
    mpSelectFrame = (J2DPicture*)mpScreen->search(MULTI_CHAR('menusl0A') + i_index);
    mpNewIcon = (J2DPicture*)mpScreen->search(MULTI_CHAR('menuic0A') + i_index);
    mpReadIcon = (J2DPicture*)mpScreen->search(MULTI_CHAR('menuic1A') + i_index);

    setRead(0);
    mTitleColor[0] = JUtility::TColor(255, 255, 15, 255);
    mTitleColor[1] = JUtility::TColor(255, 255, 255, 255);
    mpPaneMgr->hide();
}

dMenuElement_VerticalMenuItem::~dMenuElement_VerticalMenuItem() {
    delete mpPaneMgr;
    mpPaneMgr = NULL;
    mpScreen = NULL;
    mpString = NULL;
    mpPane = NULL;
    mpTouchPane = NULL;
    mpTitle = NULL;
    mpName = NULL;
    mValue = 0;
}

void dMenuElement_VerticalMenuItem::set(u32 i_title, u32 i_name, int i_value) {
    if (i_title == 0) {
        strcpy(mpTitle->getStringPtr(), "");
    } else {
        mpString->getString(i_title, mpTitle, NULL, NULL, NULL, 0);
    }

    if (i_name == 0) {
        strcpy(mpName->getStringPtr(), "");
    } else {
        mpString->getString(i_name, mpName, NULL, NULL, NULL, 0);
    }

    mValue = i_value;
    mpPaneMgr->show();
}

dMenuElement_VerticalMenu::dMenuElement_VerticalMenu(JKRArchive* i_archive, const char* i_name,
                                                     u64 i_parentTag, dMsgString_c* i_string)
    : dMenuElement_Cursur(i_archive, i_name, i_parentTag, i_string) {
    mpItemRoot = mpScreen->search(MULTI_CHAR('menu_itm'));
    mItemRootPosX = mpItemRoot->getTranslateX();
    mItemRootPosY = mpItemRoot->getTranslateY();
    mTop = 0;

    mpSlider = mpScreen->search(MULTI_CHAR('menu_sld'));
    mpSliderBase = mpScreen->search(MULTI_CHAR('slide_bg'));
    mpSliderKnob = mpScreen->search(MULTI_CHAR('slide_fg'));
    mSliderKnobPosX = mpSliderKnob->getTranslateX();
    mSliderKnobPosY = mpSliderKnob->getTranslateY();

    mNum = 0;
    mItemMax = 0;
    for (int i = 0; i < ITEM_MAX_e; i++) {
        mpItem[i] = NULL;
    }

    // the layout says how many lines there are
    for (int i = 0; i < ITEM_MAX_e; i++) {
        if (mpScreen->search(MULTI_CHAR('menun_0A') + mItemMax) == NULL) {
            break;
        }
        mpItem[mItemMax] = new dMenuElement_VerticalMenuItem(mItemMax, mpScreen, i_string);
        mItemMax++;
    }
}

dMenuElement_VerticalMenu::~dMenuElement_VerticalMenu() {
    mpItemRoot = NULL;
    mpSlider = NULL;
    mpSliderBase = NULL;
    mpSliderKnob = NULL;

    for (int i = 0; i < ITEM_MAX_e; i++) {
        if (mpItem[i] != NULL) {
            delete mpItem[i];
            mpItem[i] = NULL;
        }
    }
    mItemMax = 0;
}

void dMenuElement_VerticalMenu::draw() {
    dMenuElement_Cursur::draw();
}

void dMenuElement_VerticalMenu::add(u32 i_title, u32 i_name, int i_value) {
    mpItem[mNum]->set(i_title, i_name, i_value);
    mNum++;
}

int dMenuElement_VerticalMenu::select(int i_index) {
    if (i_index > mTop + (LINE_NUM_e - 1)) {
        mTop = i_index - (LINE_NUM_e - 1);
        mpItemRoot->translate(mItemRootPosX, mItemRootPosY - (f32)(mTop * 49));
    } else if (i_index < mTop) {
        mTop = i_index;
        mpItemRoot->translate(mItemRootPosX, mItemRootPosY - (f32)(mTop * 49));
    }

    f32 rest = mNum - LINE_NUM_e;
    if (rest > 0.0f) {
        mpSlider->show();
        mpSliderKnob->translate(mSliderKnobPosX, mSliderKnobPosY + (f32)(mTop * 134) / rest);
    } else {
        mpSlider->hide();
    }

    for (int i = 0; i < mNum; i++) {
        if (i == i_index) {
            mpItem[i]->mpFrame->hide();
            mpItem[i]->mpSelectFrame->show();
            mpItem[i]->mpSelectFrame->scale(1.15f, 1.2f);
        } else {
            mpItem[i]->mpFrame->show();
            mpItem[i]->mpSelectFrame->hide();
            mpItem[i]->mpSelectFrame->scale(1.0f, 1.0f);
        }

        if (i < mTop || i >= mTop + LINE_NUM_e) {
            mpItem[i]->mpPane->hide();
        } else {
            mpItem[i]->mpPane->show();
        }
    }

    CPaneMgr* paneMgr = mpItem[i_index]->getPaneMgr();
    Vec pos = paneMgr->getGlobalVtxCenter(paneMgr->mPane, true, 0);
    setCursorPos(pos, mpItem[i_index]->getPane());
    return mpItem[i_index]->getValue();
}

int dMenuElement_VerticalMenu::getTouchIndex() {
    if (mpBloObj != NULL) {
        mpBloObj->calc();
    }

    J2DPane* pane;
    if (mpCsr->m_pointed_obj == mpBloObj && mpBloObj->m_pane_handle != NULL) {
        pane = mpBloObj->m_pane_handle;
    } else {
        pane = mpCsr->m_touch_pane;
    }

    if (pane != NULL) {
        for (int i = 0; i < mNum && i < LINE_NUM_e; i++) {
            if (mpItem[i]->getTouchPane() == pane) {
                int index = i + mTop;
                select(index);
                return index;
            }
        }
    }
    return -1;
}
