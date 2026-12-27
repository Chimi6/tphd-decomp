/**
 * d_msg_scrn_staff.cpp
 *
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_msg_scrn_staff.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "d/d_msg_object.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"

dMsgScrnStaff_c::dMsgScrnStaff_c(u8 unused) : dMsgScrnBase_c("MenuGeneric") {
    static u64 t_tag[6] = {
        MULTI_CHAR('right_s'), MULTI_CHAR('right'), MULTI_CHAR('center_s'), MULTI_CHAR('center'), MULTI_CHAR('left_s'), 'left',
    };

    init();

    field_0xd0 = 0.0f;
    field_0xcc = 0.0f;

    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_staff_roll.blo", 0x20000, dComIfGp_getMsgArchive(6));
    dPaneClass_showNullPane(mpScreen);

    mpPmP_c = new CPaneMgr(mpScreen, 'ROOT', 2, NULL);
    mpScreen->search(MULTI_CHAR('left_n'))->hide();
    mpScreen->search(MULTI_CHAR('right_n'))->hide();

    for (int i = 0; i < 6; i++) {
        mpTm_c[i] = new CPaneMgr(mpScreen, t_tag[i], 0, NULL);
        ((J2DTextBox*)mpTm_c[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
        ((J2DTextBox*)mpTm_c[i]->getPanePtr())->setString(0x200, "");
    }

    ((J2DTextBox*)mpTm_c[0]->getPanePtr())->getFontSize(mFontSize);
    mTBoxWidth = mpTm_c[0]->getSizeX();
    mTBoxHeight = mpTm_c[0]->getSizeY();
    mLineSpace = ((J2DTextBox*)mpTm_c[0]->getPanePtr())->getLineSpace();
    mCharSpace = ((J2DTextBox*)mpTm_c[0]->getPanePtr())->getCharSpace();

    for (int i = 0; i < 6; i++) {
        ((J2DTextBox*)mpTm_c[i]->getPanePtr())->setLineSpace(mLineSpace);
        ((J2DTextBox*)mpTm_c[i]->getPanePtr())
            ->resize(mpTm_c[i]->getSizeX(), mpTm_c[i]->getSizeY());
    }

    mTextBoxPosX = mpTm_c[0]->getGlobalPosX();
    mTextBoxPosY = mpTm_c[0]->getGlobalPosY();
}

dMsgScrnStaff_c::~dMsgScrnStaff_c() {
    delete mpScreen;
    mpScreen = NULL;

    delete mpPmP_c;
    mpPmP_c = NULL;

    for (int i = 0; i < 6; i++) {
        delete mpTm_c[i];
        mpTm_c[i] = 0;
    }

    dComIfGp_getMsgArchive(6)->removeResourceAll();
}

void dMsgScrnStaff_c::exec() {
    mpPmP_c->scale(g_MsgObject_HIO_c.mStageTitleScaleX, g_MsgObject_HIO_c.mStageTitleScaleY);
    if (isTalkNow()) {
        fukiAlpha(1.0f);
    }
}

void dMsgScrnStaff_c::drawSelf() {
    J2DGrafContext* grafContext = dComIfGp_getCurrentGrafPort();
    grafContext->setup2D();
    drawOutFont(0.0f, 0.0f, 1.0f);
}

void dMsgScrnStaff_c::fukiAlpha(f32 i_rate) {
    mpPmP_c->setAlphaRate(i_rate);
}

void dMsgScrnStaff_c::fukiScale(f32 param_0) {}

void dMsgScrnStaff_c::fukiTrans(f32 param_0, f32 param_1) {}

void dMsgScrnStaff_c::fontAlpha(f32 param_0) {}

dMsgScrnStaffWiiu_c::dMsgScrnStaffWiiu_c() : dMsgScrnBase_c("MenuGeneric") {
    init();

    mpString = new dMsgString_c();

    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_staff_roll_wiiu.blo", 0x20000, dComIfGp_getMsgArchive(6));
    dPaneClass_showNullPane(mpScreen);
    mpPmP_c = new CPaneMgr(mpScreen, 'ROOT', 2, NULL);

    for (int i = 0; i < TEXT_NUM; i++) {
        u64 tag = MULTI_CHAR('text_000') + ((i % 100 / 10) << 8) + i % 10;
        mpText[i] = (J2DTextBox*)mpScreen->search(tag);
        mpText[i]->show();
        mpText[i]->setFont(mDoExt_getMesgFont());
        mpText[i]->setString(0x1000, "");
        mpString->getStringPage(0x1323, i, 12, mpText[i], NULL, NULL, NULL, 0);
    }

    mTimer = 0;
}

dMsgScrnStaffWiiu_c::~dMsgScrnStaffWiiu_c() {
    delete mpScreen;
    mpScreen = NULL;

    delete mpPmP_c;
    mpPmP_c = NULL;

    delete mpString;
    mpString = NULL;

    for (int i = 0; i < TEXT_NUM; i++) {
        mpText[i] = NULL;
    }

    dComIfGp_getMsgArchive(6)->removeResourceAll();
}

void dMsgScrnStaffWiiu_c::exec() {
    const f32 textHeight = 420.0f;
    const f32 scrollHeight = 10990.0f;
    const int scrollStart = 60;
    const int scrollEnd = 3190;

    mpPmP_c->scale(g_MsgObject_HIO_c.mStageTitleScaleX, g_MsgObject_HIO_c.mStageTitleScaleY);
    if (isTalkNow()) {
        fukiAlpha(1.0f);
    }

    mTimer++;
    for (int i = 0; i < TEXT_NUM; i++) {
        f32 scroll;
        if (mTimer <= scrollStart) {
            scroll = 0.0f;
        } else if (mTimer <= scrollEnd) {
            scroll = (mTimer - scrollStart) * (scrollHeight / (scrollEnd - scrollStart));
        } else {
            scroll = scrollHeight;
        }
        mpText[i]->translate(mpText[i]->getTranslateX(), i * textHeight - scroll);
    }
}

void dMsgScrnStaffWiiu_c::fukiScale(f32) {}

void dMsgScrnStaffWiiu_c::fukiTrans(f32, f32) {}

void dMsgScrnStaffWiiu_c::fontAlpha(f32) {}
