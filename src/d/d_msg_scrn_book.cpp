/**
 * d_msg_scrn_book.cpp
 * HD: the message window for books
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_msg_scrn_book.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "d/d_msg_object.h"
#include "d/d_msg_out_font.h"
#include "d/d_msg_scrn_arrow.h"
#include "d/d_pane_class.h"

dMsgScrnBook_c::dMsgScrnBook_c(JKRExpHeap* i_heap) : dMsgScrnBase_c("MenuGeneric") {
    if (i_heap != NULL) {
        mpHeap = i_heap;
    } else {
        mpHeap = dComIfGp_getSubHeap2D(7);
    }

    s32 freeSize = mpHeap->getTotalFreeSize();
    init();

    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_book_a_book.blo", 0x1020000, dComIfGp_getMsgArchive(2));
    dPaneClass_showNullPane(mpScreen);

    mpSpotScreen = new J2DScreen();
    mpSpotScreen->setPriority("zelda_book_a_spot_hilight.blo", 0x20000, dComIfGp_getMsgArchive(2));
    dPaneClass_showNullPane(mpSpotScreen);

    mpArrow_c = new dMsgScrnArrow_c();

    OSInitFastCast();

    mpBookBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(
        JKRGetNameResource("zelda_book_a_book.bck", dComIfGp_getMsgArchive(2)));
    mpBookBtk = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(
        JKRGetNameResource("zelda_book_a_book.btk", dComIfGp_getMsgArchive(2)));
    mpBookBtk->searchUpdateMaterialID(mpScreen);
    mBookBtkFrame = 0.0f;
    mpBookBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(
        JKRGetNameResource("zelda_book_a_book.bpk", dComIfGp_getMsgArchive(2)));
    mpBookBpk->searchUpdateMaterialID(mpScreen);
    mBookBpkFrame = 0.0f;
    mIsBpkSet = false;
    mpSpotBck = (J2DAnmTransform*)J2DAnmLoaderDataBase::load(
        JKRGetNameResource("zelda_book_a_spot_hilight.bck", dComIfGp_getMsgArchive(2)));
    mSpotBckFrame = 0.0f;

    mpPmP_c = new CPaneMgr(mpScreen, MULTI_CHAR('n_size'), 2, NULL);
    mpPmP_c->getPanePtr()->setAnimation(mpBookBck);
    mpBookBck->setFrame(1.0f);
    mpPmP_c->getPanePtr()->animationTransform();
    mpPmP_c->getPanePtr()->setAnimation((J2DAnmTransform*)NULL);
    mpPmP_c->scale(g_MsgObject_HIO_c.mBoxBookScaleX, g_MsgObject_HIO_c.mBoxBookScaleY);

    mpBack_c = new CPaneMgr(mpScreen, MULTI_CHAR('back_b'), 0, NULL);
    mpWhite_c = new CPaneMgr(mpScreen, MULTI_CHAR('white_m'), 0, NULL);
    mpWhite_c->getPanePtr()->setAnimation(mpBookBtk);
    mpArrowPos_c = new CPaneMgr(mpScreen, MULTI_CHAR('set_ya_n'), 0, NULL);

    mpSpotParent_c = new CPaneMgr(mpSpotScreen, MULTI_CHAR('n_size'), 2, NULL);
    mpSpotParent_c->getPanePtr()->setAnimation(mpSpotBck);
    mpSpot_c[0] = new CPaneMgr(mpSpotScreen, MULTI_CHAR('spot00'), 0, NULL);
    mpSpot_c[0]->getPanePtr()->setAnimation(mpSpotBck);
    mpSpot_c[1] = new CPaneMgr(mpSpotScreen, MULTI_CHAR('spot01'), 0, NULL);
    mpSpot_c[1]->getPanePtr()->setAnimation(mpSpotBck);

    if (dComIfGp_getLanguage() == 0) {
        static u64 const t_tag[2] = {MULTI_CHAR('t3fline'), MULTI_CHAR('t3f_s')};
        static u64 const tr_tag[2] = {MULTI_CHAR('mg_3f'), MULTI_CHAR('mg_3f_s')};

        for (int i = 0; i < 2; i++) {
            mpTm_c[i] = new CPaneMgr(mpScreen, t_tag[i], 0, NULL);
            ((J2DTextBox*)mpTm_c[i]->getPanePtr())->setFont(mDoExt_getMesgFont());

            if (dComIfGs_getOptRuby() == 0) {
                mpTmr_c[i] = new CPaneMgr(mpScreen, tr_tag[i], 0, NULL);
                ((J2DTextBox*)mpTmr_c[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
            }
        }

        mpScreen->search(MULTI_CHAR('n_3line'))->hide();
        mpScreen->search(MULTI_CHAR('n_3fline'))->show();
        mpScreen->search(MULTI_CHAR('n_e4line'))->hide();
    } else {
        static u64 const t_tag[2] = {MULTI_CHAR('mg_e4lin'), 't4_s'};

        for (int i = 0; i < 2; i++) {
            mpTm_c[i] = new CPaneMgr(mpScreen, t_tag[i], 0, NULL);
            ((J2DTextBox*)mpTm_c[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
        }

        mpScreen->search(MULTI_CHAR('n_3line'))->hide();
        mpScreen->search(MULTI_CHAR('n_3fline'))->hide();
        mpScreen->search(MULTI_CHAR('n_e4line'))->show();
    }

    ((J2DTextBox*)mpTm_c[0]->getPanePtr())->getFontSize(mFontSize);
    mTBoxWidth = mpTm_c[0]->getSizeX();
    mTBoxHeight = mpTm_c[0]->getSizeY();
    mLineSpace = ((J2DTextBox*)mpTm_c[0]->getPanePtr())->getLineSpace();
    mCharSpace = ((J2DTextBox*)mpTm_c[0]->getPanePtr())->getCharSpace();
    for (int i = 0; i < 2; i++) {
        ((J2DTextBox*)mpTm_c[i]->getPanePtr())->setLineSpace(mLineSpace);
        mpTm_c[i]->resize(1.2f * mpTm_c[i]->getSizeX(), mpTm_c[i]->getSizeY());
    }

    mTextBoxPosX = mpTm_c[0]->getGlobalPosX();
    mTextBoxPosY = mpTm_c[0]->getGlobalPosY();
    mTextBoxPosOffsetY = 0.0f;

    for (int i = 0; i < 2; i++) {
        if (mpTmr_c[i] != NULL) {
            ((J2DTextBox*)mpTmr_c[i]->getPanePtr())->setLineSpace(mLineSpace);
            if (i == 0) {
                J2DTextBox::TFontSize fontSize;
                ((J2DTextBox*)mpTmr_c[0]->getPanePtr())->getFontSize(fontSize);
                mRubySize = fontSize.mSizeX;
                mRubyCharSpace = ((J2DTextBox*)mpTmr_c[0]->getPanePtr())->getCharSpace();
            }
            mpTmr_c[i]->resize(1.2f * mpTmr_c[i]->getSizeX(), mpTmr_c[i]->getSizeY());
        }
    }

    Vec pos = mpArrowPos_c->getGlobalVtxCenter(true, 0);
    mpArrow_c->setPos(pos.x, pos.y);

    OS_REPORT("remain ===> %d\n", freeSize - mpHeap->getTotalFreeSize());
}

dMsgScrnBook_c::~dMsgScrnBook_c() {
    delete mpScreen;
    mpScreen = NULL;
    delete mpSpotScreen;
    mpSpotScreen = NULL;
    delete mpArrow_c;
    mpArrow_c = NULL;
    delete mpArrowPos_c;
    mpArrowPos_c = NULL;

    delete mpBookBck;
    mpBookBck = NULL;
    delete mpBookBtk;
    mpBookBtk = NULL;
    delete mpBookBpk;
    mpBookBpk = NULL;
    delete mpSpotBck;
    mpSpotBck = NULL;

    delete mpPmP_c;
    mpPmP_c = NULL;
    delete mpBack_c;
    mpBack_c = NULL;
    delete mpWhite_c;
    mpWhite_c = NULL;
    delete mpSpotParent_c;
    mpSpotParent_c = NULL;
    for (int i = 0; i < 2; i++) {
        delete mpSpot_c[i];
        mpSpot_c[i] = NULL;
    }

    for (int i = 0; i < 2; i++) {
        delete mpTm_c[i];
        mpTm_c[i] = NULL;
        if (mpTmr_c[i] != NULL) {
            delete mpTmr_c[i];
            mpTmr_c[i] = NULL;
        }
    }

    dComIfGp_getMsgArchive(0)->removeResourceAll();
    dComIfGp_getMsgArchive(2)->removeResourceAll();
}

void dMsgScrnBook_c::exec() {
    mBookBtkFrame += 1.0f;
    if (mBookBtkFrame >= mpBookBtk->getFrameMax()) {
        mBookBtkFrame -= mpBookBtk->getFrameMax();
    }
    mpBookBtk->setFrame(mBookBtkFrame);

    // the colour animation only runs once the window is all there
    u8 alpha = mpPmP_c->getInitAlpha() * g_MsgObject_HIO_c.mBoxBookAlphaP;
    if (mpPmP_c->getPanePtr()->getAlpha() == alpha) {
        if (!mIsBpkSet) {
            mpWhite_c->getPanePtr()->setAnimation(mpBookBpk);
            mIsBpkSet = true;
        }
        mBookBpkFrame += 1.0f;
        if (mBookBpkFrame >= mpBookBpk->getFrameMax()) {
            mBookBpkFrame -= mpBookBpk->getFrameMax();
        }
        mpBookBpk->setFrame(mBookBpkFrame);
    } else if (mIsBpkSet == true) {
        mpWhite_c->getPanePtr()->setAnimation((J2DAnmColor*)NULL);
        mIsBpkSet = false;
    }

    mSpotBckFrame += 1.0f;
    if (mSpotBckFrame >= mpSpotBck->getFrameMax()) {
        mSpotBckFrame -= mpSpotBck->getFrameMax();
    }
    mpSpotBck->setFrame(mSpotBckFrame);

    mpScreen->animation();
    mpSpotScreen->animation();

    if (isTalkNow()) {
        fukiAlpha(1.0f);
    }

    mpPmP_c->scale(g_MsgObject_HIO_c.mBoxBookScaleX, g_MsgObject_HIO_c.mBoxBookScaleY);
}

void dMsgScrnBook_c::draw() {
    J2DGrafContext* grafContext = dComIfGp_getCurrentGrafPort();
    grafContext->setup2D();
    mpScreen->draw(0.0f, 0.0f, grafContext);
    mpOutFont->draw(NULL, 0.0f, 0.0f, 1.0f);
    mpArrow_c->draw();
    mpSpotScreen->draw(0.0f, 0.0f, grafContext);
}

void dMsgScrnBook_c::arwAnimeInit() {
    mpArrow_c->arwAnimeInit();
}

void dMsgScrnBook_c::arwAnimeMove() {
    mpArrow_c->arwAnimeMove();
}

void dMsgScrnBook_c::dotAnimeInit() {
    mpArrow_c->dotAnimeInit();
}

void dMsgScrnBook_c::dotAnimeMove() {
    mpArrow_c->dotAnimeMove();
}

void dMsgScrnBook_c::fukiAlpha(f32 i_rate) {
    f32 textRate[2];
    f32 rubyRate[2];
    for (int i = 0; i < 2; i++) {
        textRate[i] = i_rate;
        rubyRate[i] = i_rate;
        // the text may still fade in while the window is all there
        if (i_rate == 1.0f) {
            textRate[i] = mpTm_c[i]->getAlphaRate();
            if (mpTmr_c[i] != NULL) {
                rubyRate[i] = mpTmr_c[i]->getAlphaRate();
            }
        }
    }

    mpBack_c->setAlphaRate(i_rate);
    mpPmP_c->setAlphaRate(i_rate * g_MsgObject_HIO_c.mBoxBookAlphaP);

    for (int i = 0; i < 2; i++) {
        mpTm_c[i]->setAlphaRate(textRate[i] * mCharAlphaRate);
        if (mpTmr_c[i] != NULL) {
            mpTmr_c[i]->setAlphaRate(rubyRate[i] * mCharAlphaRate);
        }
    }
}

// The size of the window never changes, only the light on it
void dMsgScrnBook_c::fukiScale(f32 i_rate) {
    mpSpotParent_c->setAlphaRate(i_rate);
    for (int i = 0; i < 2; i++) {
        mpSpot_c[i]->setAlphaRate(i_rate);
    }
}

void dMsgScrnBook_c::fukiTrans(f32, f32) {}
