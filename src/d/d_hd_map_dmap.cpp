#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_map.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JKernel/JKRMemArchive.h"
#include "d/d_com_inf_game.h"
#include "d/d_input_action.h"
#include "d/d_lib.h"
#include "d/d_menu_dmap_map.h"
#include "d/d_menu_item_explain.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_object.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include "d/d_pane_class_alpha.h"
#include "m_Do/m_Do_dvd_thread.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_graphic.h"
#include <cmath>
#include <cstring>

// HD: this file is new. It is the map of a dungeon on the GamePad while the game is played.
// Not written yet: the constructor of the picture, create(), moveItems(), mapControl() and the
// processes of the map.

// from the coordinates of the screens (808 x 448) to pixels of the GamePad
static const f32 PAD_SCALE_X = 854.0f / 808.0f;
static const f32 PAD_SCALE_Y = 480.0f / 448.0f;

static dCsr_mng_c::bloObj_c* l_touchObj[2];  // the floors, the items and buttons

dGamepad_Dmap_c* dGamepad_Dmap_c::myclass;

void dGamepad_DmapBg_c::deleteExplain() {
    if (mpItemExplain != NULL) {
        JKRHeap* heap = mDoExt_setCurrentHeap(mpTalkHeap);
        delete mpItemExplain;
        mpItemExplain = NULL;
        mDoExt_setCurrentHeap(heap);
    }
}

dGamepad_DmapBg_c::~dGamepad_DmapBg_c() {
    dComIfGp_getPadDmapResArchive()->removeResourceAll();
    delete mpString;

    for (int i = 0; i < 2; i++) {
        dCsr_mng_c::releaseObj(l_touchObj[i]);
        delete l_touchObj[i];
        l_touchObj[i] = NULL;
    }

    delete mpBaseScreen;
    mpBaseScreen = NULL;
    delete mpFloorScreen;
    mpFloorScreen = NULL;
    delete mpMapScreen;
    mpMapScreen = NULL;
    delete mpMapSpace;
    mpMapSpace = NULL;
    deleteExplain();

    if (mpArchive != NULL) {
        JKRUnmountArchive(mpArchive);
        mpArchive = NULL;
    }
    if (mpArchiveMount != NULL) {
        JKRUnmountArchive(mpArchiveMount->getArchive());
        mpArchiveMount->destroy();
        mpArchiveMount = NULL;
    }
    if (mpBackPicture != NULL) {
        delete mpBackPicture;
        mpBackPicture = NULL;
    }
    delete mpMapPicture;
    mpMapPicture = NULL;

    if (mpTalkHeap != NULL) {
        if (dMsgObject_getTalkHeap() == mpTalkHeap) {
            dMsgObject_setTalkHeap(NULL);
        }
        mDoExt_destroyExpHeap(mpTalkHeap);
        mpTalkHeap = NULL;
    }
}

s8 dGamepad_Dmap_c::getCurFloorPos() {
    return mCurFloor - mBottomFloor;
}

void dGamepad_Dmap_c::drawFloorScreenBack(J2DScreen* i_screen, f32 i_transX, f32 i_transY,
                                          J2DOrthoGraph* i_graf) {
    for (int i = 0; i < getFloorAll(); i++) {
        if (i == getCurFloorPos() && mFloorTimer[i] == 0.0f) {
            mpSelFloor[i]->hide();
        } else {
            mpSelFloor[i]->show();
        }
    }

    if (mPlayerFloor - mBottomFloor == getCurFloorPos()) {
        mpStayIcon[0]->hide();
    } else {
        mpStayIcon[0]->show();
    }
    if (mBossFloor != -99) {
        if (mBossFloor - mBottomFloor == getCurFloorPos()) {
            mpStayIcon[1]->hide();
        } else {
            mpStayIcon[1]->show();
        }
    }

    i_screen->draw(i_transX, i_transY, i_graf);
}

void dGamepad_Dmap_c::drawFloorScreenTop(J2DScreen* i_screen, f32 i_transX, f32 i_transY,
                                          J2DOrthoGraph* i_graf) {
    for (int i = 0; i < getFloorAll(); i++) {
        if (i == getCurFloorPos() && mFloorTimer[i] == 0.0f) {
            mpSelFloor[i]->show();
        } else {
            mpSelFloor[i]->hide();
        }
    }

    if (mPlayerFloor - mBottomFloor == getCurFloorPos()) {
        mpStayIcon[0]->show();
    } else {
        mpStayIcon[0]->hide();
    }
    if (mBossFloor != -99) {
        if (mBossFloor - mBottomFloor == getCurFloorPos()) {
            mpStayIcon[1]->show();
        } else {
            mpStayIcon[1]->hide();
        }
    }

    i_screen->draw(i_transX, i_transY, i_graf);
}

void dGamepad_DmapBg_c::draw() {
    u32 left, top, width, height;
    J2DOrthoGraph* graf = (J2DOrthoGraph*)dComIfGp_getCurrentGrafPort();
    graf->setup2D();
    GXGetScissor(&left, &top, &width, &height);
    graf->scissor(mTransX, 0.0f, FB_WIDTH, FB_HEIGHT);
    graf->setScissor();

    mpBaseScreen->draw(mTransX, mTransY, graf);
    dGamepad_Dmap_c::myclass->drawFloorScreenBack(mpFloorScreen, mTransX, mTransY, graf);

    f32 scale_x = mDoGph_gInf_c::getWidthF() / FB_WIDTH;
    f32 scale_y = mDoGph_gInf_c::getHeightF() / FB_HEIGHT;
    if (mpBackPicture != NULL) {
        J2DPane* center = mpMapScreen->search(MULTI_CHAR('center_n'));
        CPaneMgr mgr;
        Mtx mtx;
        Vec min = mgr.getGlobalVtx(center, &mtx, 0, true, 0);
        Vec max = mgr.getGlobalVtx(center, &mtx, 3, true, 0);
        graf->scissor((min.x - mDoGph_gInf_c::getMinXF()) / scale_x, min.y / scale_y / scale_y,
                      (max.x - min.x) / scale_x, 2.0f + (max.y - min.y));
        graf->setScissor();

        JUtility::TColor black;
        JUtility::TColor white;
        black.set(mSpec.mBlack[0], mSpec.mBlack[1], mSpec.mBlack[2], 0xff);
        white.set(mSpec.mWhite[0], mSpec.mWhite[1], mSpec.mWhite[2], 0xff);
        mpBackPicture->setAlpha(mBackAlpha * (mSpec.mAlpha / 255.0f));

        f32 x = mpBackPicture->getBounds().i.x;
        bool is_mirror = false;
        if (!g_mapNotMirrored) {
            is_mirror = true;
            mpMapScreen->search(MULTI_CHAR('center_n'));
            mpMapScreen->search(MULTI_CHAR('center_n'));
            CPaneMgr map_mgr;
            Vec middle = map_mgr.getGlobalVtxCenter(mpMapPane, true, 0);
            x = middle.x * 2.0f - (x + 0.5f * mpBackPicture->getWidth()) -
                0.5f * mpBackPicture->getWidth();
        }
        mpBackPicture->setBlackWhite(black, white);
        mpBackPicture->draw(x, mTransX + mpBackPicture->getBounds().i.y, mpBackPicture->getWidth(),
                            mpBackPicture->getHeight(), is_mirror, false, false);
        graf->scissor(mTransX + mDoGph_gInf_c::getMinXF(), top, mDoGph_gInf_c::getWidthF(), height);
        graf->setScissor();
    }

    if (mpMapPicture != NULL && mpMapPane != NULL) {
        // the map lies on whole pixels of the GamePad
        Vec pos = mpMapPane->getGlbVtx(0);
        f32 x = (f32)floor((pos.x + 100.0f) * PAD_SCALE_X) * (1.0f / PAD_SCALE_X) - 100.0f + mTransX;
        f32 y = (f32)floor(pos.y * PAD_SCALE_Y) * (1.0f / PAD_SCALE_Y) + mTransY;
        f32 map_width = mpMapPicture->getTexture(0)->getWidth() * (1.0f / PAD_SCALE_X);
        f32 map_height = mpMapPicture->getTexture(0)->getHeight() * (1.0f / PAD_SCALE_Y);
        mpMapPicture->draw(x, y, map_width, map_height, false, false, false);
    }
    mpMapScreen->draw(mTransX, mTransY, graf);

    J2DPane* center = mpMapScreen->search(MULTI_CHAR('center_n'));
    CPaneMgr mgr;
    Mtx mtx;
    Vec min = mgr.getGlobalVtx(center, &mtx, 0, true, 0);
    Vec max = mgr.getGlobalVtx(center, &mtx, 3, true, 0);
    graf->scissor((min.x - mDoGph_gInf_c::getMinXF()) / scale_x, min.y / scale_y / scale_y,
                  (max.x - min.x) / scale_x, 2.0f + (max.y - min.y));
    graf->setScissor();
    Vec pos = mgr.getGlobalVtx(mpMapPane, &mtx, 0, true, 0);
    drawIcon(pos.x + mTransX, pos.y, mIconScale, 1.0f);
    graf->scissor(mTransX + mDoGph_gInf_c::getMinXF(), top, mDoGph_gInf_c::getWidthF(), height);
    graf->setScissor();
    graf->scissor(left, top, width, height);
    graf->setScissor();

    dGamepad_Dmap_c::myclass->drawFloorScreenTop(mpFloorScreen, mTransX, mTransY, graf);
    if (mIsExplain && mpItemExplain != NULL) {
        mpItemExplain->draw(graf);
    }
    graf->scissor(left, top, width, height);
    graf->setScissor();
    graf->setup2D();
}

void dGamepad_DmapBg_c::update() {
    if (mpArchiveMount != NULL) {
        if (mpArchiveMount->sync() && mpArchive == NULL) {
            mpArchive = mpArchiveMount->getArchive();
            mpArchiveMount->destroy();
            mpArchiveMount = NULL;
            mpBackPicture = new J2DPicture((ResTIMG*)mpArchive->getResource("tex/bg.bti"));
            memcpy(&mSpec, mpArchive->getResource("spec/spec.dat"), sizeof(mSpec));
        }
    } else if (mpBackPicture == NULL && (dComIfGs_isDungeonItemMap() || dComIfGs_isDungeonItemCompass())) {
        // the map or the compass was found just now
        char path[] = "/res/FieldMap/D_MN10.arc";
        char stage[8];
        strcpy(stage, dComIfGp_getStartStageName());
        path[18] = stage[4];
        path[19] = stage[5];
        mpArchiveMount = mDoDvdThd_mountArchive_c::create(path, 2, mDoExt_getJ2dHeap());
    }

    if (mpBackPicture != NULL && mBackAlpha < 255.0f) {
        mBackAlpha += 25.5f;
        if (mBackAlpha > 255.0f) {
            mBackAlpha = 255.0f;
        }
    }
}

typedef void (dGamepad_Dmap_c::*processFn)();

static processFn init_process[6] = {
    &dGamepad_Dmap_c::process0_init, &dGamepad_Dmap_c::process1_init,
    &dGamepad_Dmap_c::process2_init, &dGamepad_Dmap_c::process3_init,
    &dGamepad_Dmap_c::process4_init, &dGamepad_Dmap_c::process5_init,
};

static processFn move_process[6] = {
    &dGamepad_Dmap_c::process0_move, &dGamepad_Dmap_c::process1_move,
    &dGamepad_Dmap_c::process2_move, &dGamepad_Dmap_c::process3_move,
    &dGamepad_Dmap_c::process4_move, &dGamepad_Dmap_c::process5_move,
};

dGamepad_Dmap_c::dGamepad_Dmap_c(dCsr_mng_c::csr_c* i_csr) {
    myclass = this;
    mpCsr = i_csr;
    dMeter2Info_setMapDrugFlag(0);
    mpHeap = JKRCreateExpHeap(0x200000, mDoExt_getZeldaHeap(), false);
    mpSelStick = new STControl(5, 2, 1, 1, 0.9f, 0.5f, 0, 0x800);
    mpSelStick->setFirstWaitTime(8);
    mpScrollStick = new CSTControl(5, 2, 3, 2, 0.9f, 0.5f, 0, 0x2000);
    mpScrollStick->setWaitParm(5, 2, 3, 2, 0.9f, 0.5f, 0, 0x2000);
    mpMapHeap = NULL;
    mpDrawBg = NULL;
    for (int i = 0; i < 8; i++) {
        mpSelFloor[i] = NULL;
        mpIconLinkPos[i] = NULL;
        mpIconBossPos[i] = NULL;
    }
    for (int i = 0; i < 2; i++) {
        mpStayIcon[i] = NULL;
    }
    mpFloorSelect = NULL;
    for (int i = 0; i < 3; i++) {
        mpItemPane[i] = NULL;
        mpItemIcon[i] = NULL;
    }
    mpItemTexBuf = NULL;
    field_0x13c = 0;
    field_0x138 = 0;
    field_0x13e = 1;
    mDragX = 0.0f;
    mDragY = 0.0f;
    field_0xf4 = cXyz::Zero;
    field_0x100 = 0.0f;
    field_0x104 = false;
    field_0x108 = cXyz::Zero;
    mpMapCtrl = NULL;
    field_0x142 = 0;
    mCenterX = 0.0f;
    mCenterZ = 0.0f;
    mSizeX = 0.0f;
    mSizeZ = 0.0f;
    mTransX = 0.0f;
    mTransY = 0.0f;
    field_0x13d = 0;
    mpResArchiveMount = NULL;
    mpResArchive = NULL;
}

void dGamepad_Dmap_c::close() {
    if (mpDrawBg != NULL) {
        delete mpDrawBg;
        mpDrawBg = NULL;
    }
    if (mpItemTexBuf != NULL) {
        delete mpItemTexBuf;
        mpItemTexBuf = NULL;
    }
    for (int i = 0; i < 8; i++) {
        if (mpSelFloor[i] != NULL) {
            delete mpSelFloor[i];
            mpSelFloor[i] = NULL;
        }
        if (mpIconLinkPos[i] != NULL) {
            delete mpIconLinkPos[i];
            mpIconLinkPos[i] = NULL;
        }
        if (mpIconBossPos[i] != NULL) {
            delete mpIconBossPos[i];
            mpIconBossPos[i] = NULL;
        }
    }
    for (int i = 0; i < 2; i++) {
        if (mpStayIcon[i] != NULL) {
            delete mpStayIcon[i];
            mpStayIcon[i] = NULL;
        }
    }
    if (mpFloorSelect != NULL) {
        delete mpFloorSelect;
        mpFloorSelect = NULL;
    }
    for (int i = 0; i < 3; i++) {
        if (mpItemPane[i] != NULL) {
            delete mpItemPane[i];
            mpItemPane[i] = NULL;
        }
        if (mpItemIcon[i] != NULL) {
            delete mpItemIcon[i];
            mpItemIcon[i] = NULL;
        }
    }
    if (mpMapCtrl != NULL) {
        mpMapCtrl->_delete();
        delete mpMapCtrl;
        mpMapCtrl = NULL;
    }
    if (mpResArchiveMount != NULL) {
        JKRUnmountArchive(mpResArchiveMount->getArchive());
        mpResArchiveMount->destroy();
        mpResArchiveMount = NULL;
    }
    if (mpResArchive != NULL) {
        JKRUnmountArchive(mpResArchive);
        mpResArchive = NULL;
    }
    if (mpMapHeap != NULL) {
        mDoExt_destroyExpHeap(mpMapHeap);
        mpMapHeap = NULL;
    }
}

dGamepad_Dmap_c::~dGamepad_Dmap_c() {
    close();
    delete mpScrollStick;
    mpScrollStick = NULL;
    delete mpSelStick;
    mpSelStick = NULL;
    dMeter2Info_setMapDrugFlag(0);
    mpHeap->destroy();
    mpHeap = NULL;
    myclass = NULL;
}

void dGamepad_Dmap_c::setMapTexture() {
    f32 blend = mpMapCtrl->getMapBlendPer();
    mpDrawBg->mpMapPane->setBlendRatio(blend, 1.0f - blend);
}

void dGamepad_Dmap_c::move(bool i_isShown) {
    if (mpResArchiveMount != NULL) {
        if (!mpResArchiveMount->sync()) {
            return;
        }
        mpResArchive = mpResArchiveMount->getArchive();
        mpResArchiveMount->destroy();
        mpResArchiveMount = NULL;
        mpBinData = mpResArchive->getResource("dat/data.dat");
        create();
    }

    if (mpMapCtrl == NULL || !i_isShown) {
        return;
    }

    JKRHeap* heap = mDoExt_setCurrentHeap(mpMapHeap);
    mpDrawBg->update();
    moveItems();
    mpDrawBg->clearIconInfo();
    mapControl();
    if (mProcess == 0) {
        mpDrawBg->dpdMove(mFloorAll, mBottomFloor, mPlayerFloor, mItem, field_0x13e);
    }

    u8 process = mProcess;
    (this->*move_process[mProcess])();
    if (mProcess != process) {
        (this->*init_process[mProcess])();
    }
    setMapTexture();
    mDoExt_setCurrentHeap(heap);
}

void dGamepad_Dmap_c::draw() {
    if (mpMapCtrl == NULL) {
        return;
    }
    mpMapCtrl->draw(true);
    dComIfGp_getCurrentGrafPort()->setPort();
    if (mpDrawBg == NULL) {
        return;
    }

    mpDrawBg->setAllTrans(mTransX, mTransY);
    if (mpDrawBg->mpBackPicture != NULL) {
        f32 scale = 100.0f * mpDrawBg->mSpec.mScale;
        f32 pos_x = mpDrawBg->mSpec.mPosX / scale;
        f32 pos_z = mpDrawBg->mSpec.mPosZ / scale;
        const ResTIMG* timg = mpDrawBg->mpBackPicture->getTexture(0)->getTexInfo();
        mSizeX = mpMapCtrl->getPixelStageSizeX();
        mSizeZ = mpMapCtrl->getPixelStageSizeZ();
        mCenterX = mpMapCtrl->getPixelCenterX();
        mCenterZ = mpMapCtrl->getPixelCenterZ();

        f32 size;
        if (mSizeX > mSizeZ) {
            size = mSizeX * (timg->width * scale / mpMapCtrl->getStageMapSizeX());
        } else {
            size = mSizeZ * (timg->height * scale / mpMapCtrl->getStageMapSizeZ());
        }
        f32 x = mCenterX + 100.0f * (pos_x / mpMapCtrl->field_0xbc);
        f32 y = mCenterZ + 100.0f * (pos_z / mpMapCtrl->field_0xbc);

        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        mpDrawBg->mpMapScreen->search(MULTI_CHAR('center_n'));
        CPaneMgr mgr;
        Vec middle = mgr.getGlobalVtxCenter(mpDrawBg->mpMapPane, true, 0);
        mpDrawBg->mpBackPicture->move(middle.x - size / 2 - x, middle.y - size / 2 - y);
        mpDrawBg->mpBackPicture->resize(size, size);
    }
    mpDrawBg->draw();
}

void dGamepad_Dmap_c::open() {
    close();
    mpBinData = NULL;
    mpResArchiveMount = mDoDvdThd_mountArchive_c::create("/res/FieldMap/res-d.arc", 2, mDoExt_getJ2dHeap());
}

dCsr_mng_c::obj_c* dGamepad_Dmap_c::getFloorObj() {
    return l_touchObj[0];
}

dCsr_mng_c::obj_c* dGamepad_Dmap_c::getMapObj() {
    return l_touchObj[1];
}
