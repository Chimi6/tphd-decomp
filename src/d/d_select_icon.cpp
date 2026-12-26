#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_select_icon.h"
#include "JSystem/J2DGraph/J2DAnimation.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "d/d_com_inf_game.h"

dSi_HIO_c::dSi_HIO_c() {}

void dSelect_icon_c::draw() {
    mpScreen->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
}

void dSelect_icon_c::create() {
    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_select_icon.blo", 0x100000, dComIfGp_getMain2DArchive());
    dPaneClass_showNullPane(mpScreen);

    mpBck = (J2DAnmTransformKey*)J2DAnmLoaderDataBase::load(
        JKRFileLoader::getGlbResource("zelda_select_icon.bck", dComIfGp_getMain2DArchive()));
    mpBck->searchUpdateMaterialID(mpScreen);
    mBckFrame = 0.0f;

    mpBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(
        JKRFileLoader::getGlbResource("zelda_select_icon.bpk", dComIfGp_getMain2DArchive()));
    mpBpk->searchUpdateMaterialID(mpScreen);
    mBpkFrame = 0.0f;

    mpPaneAll = new CPaneMgr(mpScreen, MULTI_CHAR('n_all'), 0, NULL);
    mpPaneSelect = new CPaneMgr(mpScreen, MULTI_CHAR('selicn_n'), 3, NULL);

    mpPaneSelect->getPanePtr()->setAnimation((J2DAnmTransform*)mpBck);
    mpBck->setFrame(mBckFrame);
    mpPaneSelect->getPanePtr()->animationTransform();

    J2DPane* light0 = mpScreen->search(MULTI_CHAR('sel_li_0'));
    J2DPane* light1 = mpScreen->search(MULTI_CHAR('sel_li_1'));
    light0->setAnimation(mpBpk);
    light1->setAnimation(mpBpk);
    mpBpk->setFrame(mBpkFrame);
    mpScreen->animation();
}

dSelect_icon_c::~dSelect_icon_c() {
    delete mpScreen;
    delete mpPaneAll;
    delete mpPaneSelect;
    delete mpBck;
    delete mpBpk;
}

void dSelect_icon_c::animation() {
    if (mpPaneSelect->getAlpha() != 0) {
        mBckFrame += mAnmSpeed;
        if (mBckFrame >= mpBck->getFrameMax()) {
            mBckFrame = 0.0f;
        }
        mpBck->setFrame(mBckFrame);

        mBpkFrame += mAnmSpeed;
        if (mBpkFrame >= mpBpk->getFrameMax()) {
            mBpkFrame = 0.0f;
        }
        mpBpk->setFrame(mBpkFrame);

        mpScreen->animation();
        mpPaneSelect->paneScale(mScaleX, mScaleX);
    }
}

void dSelect_icon_c::setAlpha(u8 i_alpha) {
    mpPaneSelect->setAlpha(i_alpha);
}

void dSelect_icon_c::setPos(J2DPane* i_pane, f32 i_x, f32 i_y) {
    mScaleX = i_pane->getWidth() / 100.0f;
    mScaleY = i_pane->getHeight() / 100.0f;

    mpPaneSelect->paneScale(mScaleX, mScaleX);
    mpPaneAll->getPanePtr()->translate(i_x, i_y);
}

static dSi_HIO_c g_siHIO;
