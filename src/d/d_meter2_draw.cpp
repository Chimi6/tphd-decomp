/**
 * d_meter2_draw.cpp
 * Main HUD drawing
 */

#include "d/d_hd_screen.h"
#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_meter2_draw.h"
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "d/actor/d_a_player.h"
#include "d/d_camera.h"
#include "d/d_item.h"
#include "d/d_item_data.h"
#include "d/d_kantera_icon_meter.h"
#include "d/d_meter_HIO.h"
#include "d/d_map_gx.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_class.h"
#include "d/d_msg_object.h"
#include "d/d_pane_class.h"
#include <cstring>

dMeter2Draw_c::dMeter2Draw_c(JKRExpHeap* mp_heap) {
    OS_REPORT("enter dMeter2Draw_c::dMeter2Draw_c(JKRExpHeap *mp_heap)\n");

    // HD: a text and its shadow, the GameCube version had five panes for each text
    mATextNum = 2;
    mBTextNum = 2;
    mA2TextNum = 2;
    mZTextNum = 2;
    for (int i = 0; i < 3; i++) {
        mXYTextNum[i] = 2;
    }

    heap = mp_heap;
    JKRHeap* heap = mDoExt_setCurrentHeap(dComIfGp_getMsgExpHeap());

    void* msg_res = JKRGetTypeResource('ROOT', "zel_00.bmg", dComIfGp_getMsgDtArchive(0));
    dMeter2Info_setMsgResource(msg_res);

    static const char* bmg_filename[] = {
        "zel_00.bmg", "zel_01.bmg", "zel_02.bmg", "zel_03.bmg", "zel_04.bmg",
        "zel_05.bmg", "zel_06.bmg", "zel_07.bmg", "zel_08.bmg", "zel_99.bmg",
    };

    void* stg_msg_res = JKRGetTypeResource('ROOT', bmg_filename[dMsgObject_getGroupID()],
                                           dComIfGp_getMsgDtArchive(1));
    dMeter2Info_setStageMsgResource(stg_msg_res);

    void* msg_unit_res = JKRGetTypeResource('ROOT', "zel_unit.bmg", dComIfGp_getMsgDtArchive(0));
    dMeter2Info_setMsgUnitResource(msg_unit_res);
    mDoExt_setCurrentHeap(heap);

    mpScreen = new J2DScreen();
    JUT_ASSERT(0, mpScreen != NULL);
    bool fg = mpScreen->setPriority("zelda_game_image_revo.blo", 0x20000, dComIfGp_getMain2DArchive());
    JUT_ASSERT(0, fg != false);
    mpScreen->search(MULTI_CHAR('item_n'))->hide();

    mpTextScreen = new J2DScreen();
    JUT_ASSERT(0, mpTextScreen != NULL);
    fg = mpTextScreen->setPriority("zelda_game_image_text.blo", 0x20000, dComIfGp_getMain2DArchive());
    JUT_ASSERT(0, fg != false);

    // HD: how far the edge of the map button is from the middle of the map
    CPaneMgr pane;
    Mtx mtx;
    Vec edge = pane.getGlobalVtx(mpScreen->search(MULTI_CHAR('map_bp2')), &mtx, 0, true, 0);
    Vec center = pane.getGlobalVtxCenter(mpScreen->search(MULTI_CHAR('map_n')), true, 0);
    field_0x858 = (center.x - edge.x) * g_drawHIO.mTouchAreaUnselectScale[0];

    for (int i = 0; i < SELECT_MAX_e; i++) {
        mpKanteraMeter[i] = new dKantera_icon_c();
    }

    mpKanteraScreen = new J2DScreen();
    JUT_ASSERT(0, mpKanteraScreen != NULL);
    fg = mpKanteraScreen->setPriority("zelda_game_image_kantera.blo", 0x20000,
                                      dComIfGp_getMain2DArchive());
    JUT_ASSERT(0, fg != false);
    dPaneClass_showNullPane(mpKanteraScreen);

    mpPikariScreen = new J2DScreen();
    JUT_ASSERT(0, mpPikariScreen != NULL);
    fg = mpPikariScreen->setPriority("zelda_icon_pikari.blo", 0x20000, dComIfGp_getMain2DArchive());
    JUT_ASSERT(0, fg != false);
    dPaneClass_showNullPane(mpPikariScreen);

    mpPikariParent = new CPaneMgr(mpPikariScreen, MULTI_CHAR('pika_n'), 0, NULL);
    JUT_ASSERT(0, mpPikariParent != NULL);
    mPikariBlack = static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('pika00')))->getBlack();
    mPikariWhite = static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('pika00')))->getWhite();

    OSInitFastCast();
    void* pikari_bck = JKRGetNameResource("zelda_icon_pikari.bck", dComIfGp_getMain2DArchive());
    mPikariBck = (J2DAnmTransformKey*)J2DAnmLoaderDataBase::load(pikari_bck);
    playPikariBckAnimation(1.0f);

    void* pikari_bpk = JKRGetNameResource("zelda_icon_pikari.bpk", dComIfGp_getMain2DArchive());
    mPikariBpk = (J2DAnmColor*)J2DAnmLoaderDataBase::load(pikari_bpk);
    mPikariBpk->searchUpdateMaterialID(mpPikariScreen);
    playPikariBpkAnimation(1.0f);

    mpParent = new CPaneMgr(mpScreen, MULTI_CHAR('n_all'), 2, NULL);
    JUT_ASSERT(0, mpParent != NULL);

    static u64 const a_tag[] = {MULTI_CHAR('cont_a11'), MULTI_CHAR('cont_a16')};
    static u64 const a2_tag[] = {MULTI_CHAR('cont_a10'), MULTI_CHAR('cont_a12')};
    static u64 const b_tag[] = {MULTI_CHAR('cont_bt5'), MULTI_CHAR('cont_bt6')};
    static u64 const z_tag[] = {MULTI_CHAR('cont_zt9'), MULTI_CHAR('cont_z14')};
    static u64 const r_tag[] = {MULTI_CHAR('cont_jt1'), MULTI_CHAR('cont_z10')};
    static u64 const x_tag[] = {MULTI_CHAR('cont_xt6'), MULTI_CHAR('cont_xt7')};
    static u64 const y_tag[] = {MULTI_CHAR('cont_yt6'), MULTI_CHAR('cont_yt7')};

    for (int i = 0; i < mATextNum; i++) {
        mpAText[i] = new CPaneMgr(mpTextScreen, a_tag[i], 0, NULL);
        static_cast<J2DTextBox*>(mpAText[i]->getPanePtr())->setString(64, "");
        static_cast<J2DTextBox*>(mpAText[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpAText[i]->getPanePtr())
            ->setCharSpace(g_drawHIO.mButtonATextSpacing);
    }
    for (int i = 0; i < mA2TextNum; i++) {
        mpA2Text[i] = new CPaneMgr(mpTextScreen, a2_tag[i], 0, NULL);
        static_cast<J2DTextBox*>(mpA2Text[i]->getPanePtr())->setString(64, "");
        static_cast<J2DTextBox*>(mpA2Text[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpA2Text[i]->getPanePtr())
            ->setCharSpace(g_drawHIO.mButtonATextSpacing);
    }
    for (int i = 0; i < mBTextNum; i++) {
        mpBText[i] = new CPaneMgr(mpTextScreen, b_tag[i], 0, NULL);
        static_cast<J2DTextBox*>(mpBText[i]->getPanePtr())->setString(64, "");
        static_cast<J2DTextBox*>(mpBText[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
    }
    for (int i = 0; i < mZTextNum; i++) {
        mpZText[i] = new CPaneMgr(mpTextScreen, z_tag[i], 0, NULL);
        static_cast<J2DTextBox*>(mpZText[i]->getPanePtr())->setString(64, "");
        static_cast<J2DTextBox*>(mpZText[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
    }
    for (int i = 0; i < mXYTextNum[SELECT_R_e]; i++) {
        mpXYText[i][SELECT_R_e] = new CPaneMgr(mpTextScreen, r_tag[i], 0, NULL);
        static_cast<J2DTextBox*>(mpXYText[i][SELECT_R_e]->getPanePtr())->setString(64, "");
        static_cast<J2DTextBox*>(mpXYText[i][SELECT_R_e]->getPanePtr())->setFont(mDoExt_getMesgFont());
    }
    for (int i = 0; i < mXYTextNum[SELECT_X_e]; i++) {
        mpXYText[i][SELECT_X_e] = new CPaneMgr(mpTextScreen, x_tag[i], 0, NULL);
        static_cast<J2DTextBox*>(mpXYText[i][SELECT_X_e]->getPanePtr())->setString(64, "");
        static_cast<J2DTextBox*>(mpXYText[i][SELECT_X_e]->getPanePtr())->setFont(mDoExt_getMesgFont());
    }
    for (int i = 0; i < mXYTextNum[SELECT_Y_e]; i++) {
        mpXYText[i][SELECT_Y_e] = new CPaneMgr(mpTextScreen, y_tag[i], 0, NULL);
        static_cast<J2DTextBox*>(mpXYText[i][SELECT_Y_e]->getPanePtr())->setString(64, "");
        static_cast<J2DTextBox*>(mpXYText[i][SELECT_Y_e]->getPanePtr())->setFont(mDoExt_getMesgFont());
    }

    // HD: the message about pointing
    static u64 const info_tag[] = {
        MULTI_CHAR('info_ar0'), MULTI_CHAR('info_ar1'), MULTI_CHAR('info_ar2'), MULTI_CHAR('info_ar3'),
        MULTI_CHAR('info_ar4'), MULTI_CHAR('info_ar5'), MULTI_CHAR('info_ar6'), MULTI_CHAR('info_ar7'),
        MULTI_CHAR('info_ar8'), MULTI_CHAR('info_ar9'),
    };
    mpPointingScreen = new J2DScreen();
    JUT_ASSERT(0, mpPointingScreen != NULL);
    fg = mpPointingScreen->setPriority("zelda_pointing_message.blo", 0x20000, dComIfGp_getMain2DArchive());
    JUT_ASSERT(0, fg != false);
    mpPointingText = new CPaneMgr(mpPointingScreen, MULTI_CHAR('text_n'), 2, NULL);
    for (int i = 0; i < 10; i++) {
        J2DTextBox* text = static_cast<J2DTextBox*>(mpPointingScreen->search(info_tag[i]));
        text->setString(64, "");
        text->setFont(mDoExt_getMesgFont());
    }

    init();
    field_0xc4 = 0;
    field_0x26c = 0;
    field_0x35c = 0;
    field_0x424 = 0;

    OS_REPORT("exit dMeter2Draw_c::dMeter2Draw_c(JKRExpHeap *mp_heap)\n");
}

dMeter2Draw_c::~dMeter2Draw_c() {
    dComIfGp_getMsgDtArchive(0)->removeResource(dMeter2Info_getMsgResource());
    dComIfGp_getMsgDtArchive(0)->removeResource(dMeter2Info_getMsgUnitResource());
    dComIfGp_getItemIconArchive()->removeResourceAll();

    delete mpScreen;
    mpScreen = NULL;
    delete mpTextScreen;
    mpTextScreen = NULL;
    delete mpKanteraScreen;
    mpKanteraScreen = NULL;
    for (int i = 0; i < SELECT_MAX_e; i++) {
        delete mpKanteraMeter[i];
        mpKanteraMeter[i] = NULL;
    }
    delete mpParent;
    mpParent = NULL;
    delete mpPikariScreen;
    mpPikariScreen = NULL;
    delete mpPikariParent;
    mpPikariParent = NULL;
    delete mPikariBck;
    mPikariBck = NULL;
    delete mPikariBpk;
    mPikariBpk = NULL;
    for (int i = 0; i < mATextNum; i++) {
        delete mpAText[i];
        mpAText[i] = NULL;
    }
    for (int i = 0; i < mA2TextNum; i++) {
        delete mpA2Text[i];
        mpA2Text[i] = NULL;
    }
    for (int i = 0; i < mBTextNum; i++) {
        delete mpBText[i];
        mpBText[i] = NULL;
    }
    delete mpPointingScreen;
    mpPointingScreen = NULL;
    delete mpPointingText;
    mpPointingText = NULL;
    for (int i = 0; i < mZTextNum; i++) {
        delete mpZText[i];
        mpZText[i] = NULL;
    }
    for (int i = 0; i < mXYTextNum[SELECT_X_e]; i++) {
        delete mpXYText[i][SELECT_X_e];
        mpXYText[i][SELECT_X_e] = NULL;
    }
    for (int i = 0; i < mXYTextNum[SELECT_R_e]; i++) {
        delete mpXYText[i][SELECT_R_e];
        mpXYText[i][SELECT_R_e] = NULL;
    }
    for (int i = 0; i < mXYTextNum[SELECT_Y_e]; i++) {
        delete mpXYText[i][SELECT_Y_e];
        mpXYText[i][SELECT_Y_e] = NULL;
    }
    delete mpLifeParent;
    mpLifeParent = NULL;
    for (int i = 0; i < 20; i++) {
        delete mpLifeParts[i];
        mpLifeParts[i] = NULL;
        delete mpHeartMark[i];
        mpHeartMark[i] = NULL;
        delete mpHeartBase[i];
        mpHeartBase[i] = NULL;
        delete mpLifeTexture[i][0];
        mpLifeTexture[i][0] = NULL;
        delete mpLifeTexture[i][1];
        mpLifeTexture[i][1] = NULL;
    }
    delete mpGanonHeart;
    mpGanonHeart = NULL;
    delete mpBigHeart;
    mpBigHeart = NULL;
    delete mpMagicParent;
    mpMagicParent = NULL;
    delete mpMagicBase;
    mpMagicBase = NULL;
    delete mpMagicFrameL;
    mpMagicFrameL = NULL;
    delete mpMagicFrameR;
    mpMagicFrameR = NULL;
    for (int i = 0; i < 3; i++) {
        delete mpOxygenBpk[i];
        mpOxygenBpk[i] = NULL;
    }
    delete mpMagicMeter;
    mpMagicMeter = NULL;
    for (int i = 0; i < 2; i++) {
        delete mpSIParent[i];
        mpSIParent[i] = NULL;
    }
    delete mpLightDropParent;
    mpLightDropParent = NULL;
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 3; j++) {
            delete mpSIParts[i][j];
            mpSIParts[i][j] = NULL;
        }
    }
    delete mpRupeeKeyParent;
    mpRupeeKeyParent = NULL;
    for (int i = 0; i < 4; i++) {
        delete mpRupeeTexture[i][0];
        mpRupeeTexture[i][0] = NULL;
        delete mpRupeeTexture[i][1];
        mpRupeeTexture[i][1] = NULL;
    }
    for (int i = 0; i < 2; i++) {
        delete mpRupeeIcon[i];
        mpRupeeIcon[i] = NULL;
    }
    for (int i = 0; i < 3; i++) {
        delete mpRupeeParent[i];
        mpRupeeParent[i] = NULL;
    }
    for (int i = 0; i < 5; i++) {
        delete mpKeyTexture[i];
        mpKeyTexture[i] = NULL;
    }
    delete mpKeyParent;
    mpKeyParent = NULL;
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            delete mpItemBTex[i][j];
            mpItemBTex[i][j] = NULL;
        }
    }
    for (int i = 0; i < SELECT_MAX_e; i++) {
        for (int j = 0; j < 2; j++) {
            for (int k = 0; k < 3; k++) {
                delete mpItemXYTex[i][j][k];
                mpItemXYTex[i][j][k] = NULL;
            }
        }
    }
    delete mpItemB;
    mpItemB = NULL;
    delete mpItemBPane;
    mpItemBPane = NULL;
    for (int i = 0; i < 4; i++) {
        delete mpItemButton[i];
        mpItemButton[i] = NULL;
        if (i < SELECT_B_e) {
            delete mpItemXY[i];
            mpItemXY[i] = NULL;
        } else {
            delete mpItemR;
            mpItemR = NULL;
        }
    }
    delete mpItemXYPane[1][1];
    mpItemXYPane[1][1] = NULL;
    delete mpItemXYPane[2][0];
    mpItemXYPane[2][0] = NULL;
    delete mpItemXYPane[2][1];
    mpItemXYPane[2][1] = NULL;
    delete mpItemXYPane[1][0];
    mpItemXYPane[1][0] = NULL;
    delete mpItemXYPane[0][1];
    mpItemXYPane[0][1] = NULL;
    delete mpItemXYPane[0][0];
    mpItemXYPane[0][0] = NULL;
    delete mpLightB;
    mpLightB = NULL;
    for (int i = 0; i < SELECT_MAX_e; i++) {
        delete mpLightXY[i];
        mpLightXY[i] = NULL;
    }
    delete mpBTextA;
    mpBTextA = NULL;
    delete mpBTextB;
    mpBTextB = NULL;
    for (int i = 0; i < 3; i++) {
        delete mpBTextXY[i];
        mpBTextXY[i] = NULL;
    }
    delete mpTextA;
    mpTextA = NULL;
    delete mpTextA2;
    mpTextA2 = NULL;
    delete mpTextB;
    mpTextB = NULL;
    for (int i = 0; i < 3; i++) {
        delete mpTextXY[i];
        mpTextXY[i] = NULL;
    }
    delete mpTextItem;
    mpTextItem = NULL;
    delete mpTextL;
    mpTextL = NULL;
    delete mpButtonL;
    mpButtonL = NULL;
    delete mpTextI;
    mpTextI = NULL;
    delete mpTextM;
    mpTextM = NULL;
    delete mpTextC;
    mpTextC = NULL;
    delete mpMap;
    mpMap = NULL;
    delete mpCrossButton;
    mpCrossButton = NULL;
    delete mpCrossButton1;
    mpCrossButton1 = NULL;
    for (int i = 0; i < 3; i++) {
        delete mpJujiI[i];
        mpJujiI[i] = NULL;
        delete mpJujiM[i];
        mpJujiM[i] = NULL;
    }
    delete mpButtonParent;
    mpButtonParent = NULL;
    delete mpButtonParent2;
    mpButtonParent2 = NULL;
    delete mpButtonA;
    mpButtonA = NULL;
    delete mpButtonB;
    mpButtonB = NULL;
    delete mpItemButtons;
    mpItemButtons = NULL;
    delete mpItemBoxes;
    mpItemBoxes = NULL;
    delete mpButtonAPane;
    mpButtonAPane = NULL;
    delete mpButtonBPane;
    mpButtonBPane = NULL;
    delete mpButtonMidona;
    mpButtonMidona = NULL;
    for (int i = 0; i < 3; i++) {
        delete mpButtonXY[i];
        mpButtonXY[i] = NULL;
    }
    delete mpUzu;
    mpUzu = NULL;
    delete mpButtonCrossParent;
    mpButtonCrossParent = NULL;
    for (int i = 0; i < 4; i++) {
        delete mpTouchArrow[i];
        mpTouchArrow[i] = NULL;
    }
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            delete mpItemBMovePane[i][j];
            mpItemBMovePane[i][j] = NULL;
        }
    }
    for (int i = 0; i < 5; i++) {
        delete mpTouchArea[i];
        mpTouchArea[i] = NULL;
        delete mpTouchText[i];
        mpTouchText[i] = NULL;
    }
    delete mpTouchItemText;
    mpTouchItemText = NULL;
    for (int i = 0; i < 5; i++) {
        delete mpTouchButton[i];
        mpTouchButton[i] = NULL;
        delete mpTouchButtonLight[i];
        mpTouchButtonLight[i] = NULL;
    }
    for (int i = 0; i < SELECT_MAX_e; i++) {
        for (int j = 0; j < 3; j++) {
            delete mpItemNumTex[i][j];
            mpItemNumTex[i][j] = NULL;
        }
    }
    for (int i = 0; i < 2; i++) {
        delete field_0xb8[i];
        field_0xb8[i] = NULL;
    }
    delete field_0xc0;
    field_0xc0 = NULL;
}

void dMeter2Draw_c::init() {
    mButtonAPikari = 0.0f;
    mButtonBPikari = 0.0f;

    for (int i = 0; i < 3; i++) {
        mButtonXYPikari[i] = 0.0f;
        mItemPikari[i] = 0.0f;
    }
    field_0x72c = 0.0f;
    mPointingTextTimer = 0.0f;
    field_0x879 = 0;

    mItemPikari[SELECT_B_e] = 0.0f;
    for (int i = 0; i < 12; i++) {
        mLightDropPikari[i] = 0.0f;
        mLightDropPikariLoop[i] = 0.0f;
    }

    field_0x877 = 0;
    field_0x878 = 0;
    for (int i = 0; i < 3; i++) {
        field_0x87a[i] = 0;
    }

    field_0x87d = 0;
    mLightDropPikariTimer = -1;
    field_0x87e = 0;

    for (int j = 0; j < 3; j++) {
        field_0x7b0[j] = 0.0f;
        field_0x7bc[j] = 0.0f;
        field_0x7c8[j] = 0.0f;
        field_0x7d4[j] = 0.0f;
    }

    field_0x7e0 = 0.0f;
    field_0x7e4 = 0.0f;
    field_0x7e8 = 0.0f;
    field_0x7ec = 0.0f;
    field_0x7f0 = 0.0f;
    field_0x7f4 = 0.0f;
    field_0x7f8[0] = 0.0f;
    field_0x7f8[1] = 0.0f;
    mParentScale = g_drawHIO.mParentScale;
    mParentAlpha = g_drawHIO.mParentAlpha;
    mButtonsPosX = 0.0f;
    mButtonsPosY = 0.0f;
    mButtonsScale = 1.0f;
    field_0x8b0 = g_drawHIO.mButtonDisplayBackScale;
    mLifeParentAlpha = 0.0f;
    mLifeParentHeartAlpha = g_drawHIO.mLifeParentHeartAlpha;
    mHeartBaseAlpha = g_drawHIO.mHeartBaseAlpha;
    mHeartAlpha = g_drawHIO.mHeartAlpha;
    mBigHeartAlpha = g_drawHIO.mBigHeartAlpha;
    field_0x8c8 = 0.0f;
    mMagicMeterAlpha = g_drawHIO.mMagicMeterAlpha;
    mMagicMeterFrameAlpha = g_drawHIO.mMagicMeterFrameAlpha;
    field_0x8d4 = 0.0f;
    mLanternMeterAlpha = g_drawHIO.mLanternMeterAlpha;
    mLanternMeterFrameAlpha = g_drawHIO.mLanternMeterFrameAlpha;
    field_0x8e0 = 0.0f;
    mOxygenMeterAlpha = g_drawHIO.mOxygenMeterAlpha;
    mOxygenMeterFrameAlpha = g_drawHIO.mOxygenMeterFrameAlpha;
    field_0x8ec = 0.0f;
    field_0x984[1] = 0;
    field_0x984[0] = 0;
    field_0x8f0 = g_drawHIO.mParentAlpha;
    field_0x8f4 = g_drawHIO.mRupeeKeyAlpha;
    mRupeeAlpha = g_drawHIO.mRupeeAlpha;
    mRupeeFrameAlpha = g_drawHIO.mRupeeFrameAlpha;
    mRupeeCountAlpha = g_drawHIO.mRupeeCountAlpha;
    field_0x904 = g_drawHIO.mParentAlpha;
    field_0x908 = g_drawHIO.mRupeeKeyAlpha;
    mKeyAlpha = g_drawHIO.mKeyAlpha;
    mKeyNumAlpha = g_drawHIO.mKeyNumAlpha;
    field_0x914 = g_drawHIO.mParentAlpha;
    mMainHUDButtonsAlpha = g_drawHIO.mMainHUDButtonsAlpha;
    mButtonDisplayBackAlpha = g_drawHIO.mButtonDisplayBackAlpha;
    mButtonAAlpha = g_drawHIO.mButtonAAlpha;
    mButtonBAlpha = g_drawHIO.mButtonBAlpha;
    mButtonXAlpha = g_drawHIO.mButtonXAlpha;
    mButtonYAlpha = g_drawHIO.mButtonYAlpha;
    field_0x930 = g_drawHIO.field_0x168;
    field_0x934 = g_drawHIO.mButtonZAlpha;

    for (int i = 0; i < 2; i++) {
        mItemBBaseAlpha[i] = g_drawHIO.mItemBBaseAlpha[i];
        mButtonXItemBaseAlpha[i] = g_drawHIO.mButtonXItemBaseAlpha[i];
        mButtonYItemBaseAlpha[i] = g_drawHIO.mButtonYItemBaseAlpha[i];
        field_0x950[i] = g_drawHIO.mButtonZWiiItemBaseAlpha[i];
    }

    mButtonZItemBaseAlpha = g_drawHIO.mButtonZGCNItemBaseAlpha;
    mButtonBaseAlpha = g_drawHIO.mButtonBaseAlpha;
    mButtonATextSpacing = g_drawHIO.mButtonATextSpacing;
    mButtonCrossAlpha = g_drawHIO.mButtonCrossAlpha;
    mButtonCrossITEMAlpha = g_drawHIO.mButtonCrossITEMAlpha;
    mButtonCrossMAPAlpha = g_drawHIO.mButtonCrossMAPAlpha;

    mButtonATextColor.r = g_drawHIO.mButtonATextColor.r;
    mButtonATextColor.g = g_drawHIO.mButtonATextColor.g;
    mButtonATextColor.b = g_drawHIO.mButtonATextColor.b;
    mButtonATextColor.a = g_drawHIO.mButtonATextColor.a;

    mButtonBTextColor.r = g_drawHIO.mButtonBFontColor.r;
    mButtonBTextColor.g = g_drawHIO.mButtonBFontColor.g;
    mButtonBTextColor.b = g_drawHIO.mButtonBFontColor.b;
    mButtonBTextColor.a = g_drawHIO.mButtonBFontColor.a;

    field_0x978.r = g_drawHIO.field_0x2f0.r;
    field_0x978.g = g_drawHIO.field_0x2f0.g;
    field_0x978.b = g_drawHIO.field_0x2f0.b;
    field_0x978.a = g_drawHIO.field_0x2f0.a;

    mButtonZTextColor.r = g_drawHIO.mButtonZFontColor.r;
    mButtonZTextColor.g = g_drawHIO.mButtonZFontColor.g;
    mButtonZTextColor.b = g_drawHIO.mButtonZFontColor.b;
    mButtonZTextColor.a = g_drawHIO.mButtonZFontColor.a;

    mButtonXYTextColor.r = g_drawHIO.mButtonXYTextColor.r;
    mButtonXYTextColor.g = g_drawHIO.mButtonXYTextColor.g;
    mButtonXYTextColor.b = g_drawHIO.mButtonXYTextColor.b;
    mButtonXYTextColor.a = g_drawHIO.mButtonXYTextColor.a;

    setItemParamX(0);
    setItemParamR(0);
    setItemParamY(0);
    setItemParamB(0);
    initLife();
    initMagic();
    initLightDrop();
    initRupeeKey();
    initWolfButton();
    initButton();
    initButtonCross();
    initTouchButton();
}

void dMeter2Draw_c::exec(u32 i_status) {
    if (mParentScale != g_drawHIO.mParentScale) {
        mParentScale = g_drawHIO.mParentScale;
        mpParent->scale(g_drawHIO.mParentScale, g_drawHIO.mParentScale);
    }

    if (mParentAlpha != g_drawHIO.mParentAlpha) {
        mParentAlpha = g_drawHIO.mParentAlpha;
        mpParent->setAlphaRate(g_drawHIO.mParentAlpha);
    }

    if (i_status & 0x1000000) {
        if (mButtonsPosX != g_drawHIO.mRingHUDButtonsPosX ||
            mButtonsPosY != g_drawHIO.mRingHUDButtonsPosY)
        {
            mButtonsPosX = g_drawHIO.mRingHUDButtonsPosX;
            mButtonsPosY = g_drawHIO.mRingHUDButtonsPosY;
            mpButtonParent->paneTrans(g_drawHIO.mRingHUDButtonsPosX, g_drawHIO.mRingHUDButtonsPosY);
            mpButtonParent2->paneTrans(g_drawHIO.mRingHUDButtonsPosX, g_drawHIO.mRingHUDButtonsPosY);
        }

        if (mButtonsScale != g_drawHIO.mRingHUDButtonsScale) {
            mButtonsScale = g_drawHIO.mRingHUDButtonsScale;
            mpButtonParent->scale(g_drawHIO.mRingHUDButtonsScale, g_drawHIO.mRingHUDButtonsScale);
            mpButtonParent2->scale(g_drawHIO.mRingHUDButtonsScale, g_drawHIO.mRingHUDButtonsScale);
        }
    } else {
        if (mButtonsPosX != g_drawHIO.mMainHUDButtonsPosX ||
            mButtonsPosY != g_drawHIO.mMainHUDButtonsPosY)
        {
            mButtonsPosX = g_drawHIO.mMainHUDButtonsPosX;
            mButtonsPosY = g_drawHIO.mMainHUDButtonsPosY;
            mpButtonParent->paneTrans(g_drawHIO.mMainHUDButtonsPosX, g_drawHIO.mMainHUDButtonsPosY);
            mpButtonParent2->paneTrans(g_drawHIO.mMainHUDButtonsPosX, g_drawHIO.mMainHUDButtonsPosY);
        }

        if (mButtonsScale != g_drawHIO.mMainHUDButtonsScale) {
            mButtonsScale = g_drawHIO.mMainHUDButtonsScale;
            mpButtonParent->scale(g_drawHIO.mMainHUDButtonsScale, g_drawHIO.mMainHUDButtonsScale);
            mpButtonParent2->scale(g_drawHIO.mMainHUDButtonsScale, g_drawHIO.mMainHUDButtonsScale);
        }
    }
}

void dMeter2Draw_c::draw() {
    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();
    graf_ctx->setup2D();

    mpScreen->draw(0.0f, 0.0f, graf_ctx);
    drawItemBMove();
    mTouchStatus = 0;

    // HD: the frame around rupees and keys goes with them
    if (mpRupeeParent[0]->getAlphaRate() == 0.0f && mpKeyParent->getAlphaRate() == 0.0f) {
        mpScreen->search(MULTI_CHAR('N_r_k'))->hide();
    } else {
        mpScreen->search(MULTI_CHAR('N_r_k'))->show();
    }
    drawKanteraScreen(1);
    drawKanteraScreen(2);

    for (int i = 0; i < SELECT_MAX_e; i++) {
        CPaneMgr* item = i == SELECT_B_e ? mpItemB : mpItemXY[i];
        // HD: only the item buttons are checked, the B button is always there
        if (i == SELECT_B_e || item != NULL) {
            for (int j = 0; j < 3; j++) {
                mpItemNumTex[i][j]->draw(item->getInitGlobalPosX() + mItemParams[i].num_scale * j +
                                             mItemParams[i].num_pos_x,
                                         item->getInitGlobalPosY() + mItemParams[i].num_pos_y,
                                         mItemParams[i].num_scale, mItemParams[i].num_scale, false,
                                         false, false);
            }
        }
    }

    for (int i = 0; i < SELECT_MAX_e; i++) {
        mpKanteraMeter[i]->drawSelf();
    }

    mpTextScreen->draw(0.0f, 0.0f, graf_ctx);

    // HD: the pointing message fades in and out, 30 frames for each turn
    mPointingTextTimer += 1.0f;
    if (mPointingTextTimer >= 30.0f) {
        mPointingTextTimer = 0.0f;
    }
    if (mPointingTextTimer != 0.0f) {
        f32 step = mPointingTextTimer < 15.0f ? mPointingTextTimer : 30.0f - mPointingTextTimer;
        mpPointingText->setAlphaRate(step / 15.0f);
        mpPointingScreen->draw(0.0f, 0.0f, graf_ctx);
    }

    if (!dComIfGp_isPauseFlag() && mpButtonParent->getAlphaRate() != 0.0f) {
        if (mButtonAPikari > 0.0f) {
            drawPikari(mpBTextA, &mButtonAPikari, g_drawHIO.mButtonAPikariScale,
                       g_drawHIO.mButtonAPikariFrontOuter, g_drawHIO.mButtonAPikariFrontInner,
                       g_drawHIO.mButtonAPikariBackOuter, g_drawHIO.mButtonAPikariBackInner,
                       g_drawHIO.mButtonAPikariAnimSpeed, field_0x877);
        }

        if (mButtonBPikari > 0.0f) {
            drawPikari(mpBTextB, &mButtonBPikari, g_drawHIO.mButtonBPikariScale,
                       g_drawHIO.mButtonBPikariFrontOuter, g_drawHIO.mButtonBPikariFrontInner,
                       g_drawHIO.mButtonBPikariBackOuter, g_drawHIO.mButtonBPikariBackInner,
                       g_drawHIO.mButtonBPikariAnimSpeed, field_0x878);
        }

        // HD: the item buttons light up as well
        if (mItemPikari[SELECT_B_e] > 0.0f) {
            drawPikari(mpItemB, &mItemPikari[SELECT_B_e], g_drawHIO.mItemBPikariScale,
                       g_drawHIO.mItemBPikariFrontOuter, g_drawHIO.mItemBPikariFrontInner,
                       g_drawHIO.mItemBPikariBackOuter, g_drawHIO.mItemBPikariBackInner,
                       g_drawHIO.mItemBPikariAnimSpeed, 0);
        }

        for (int i = 0; i < SELECT_MAX_e; i++) {
            if (mpItemButton[i] != NULL && mItemPikari[i] > 0.0f) {
                drawPikari(mpItemButton[i], &mItemPikari[i], g_drawHIO.mItemPikariScale,
                           g_drawHIO.mItemPikariFrontOuter, g_drawHIO.mItemPikariFrontInner,
                           g_drawHIO.mItemPikariBackOuter, g_drawHIO.mItemPikariBackInner,
                           g_drawHIO.mItemPikariAnimSpeed, 0);
            }
        }

        for (int i = 0; i < 3; i++) {
            if (mButtonXYPikari[i] > 0.0f) {
                drawPikari(mpItemButton[i], &mButtonXYPikari[i], g_drawHIO.mButtonXYPikariScale,
                           g_drawHIO.mButtonXYPikariFrontOuter, g_drawHIO.mButtonXYPikariFrontInner,
                           g_drawHIO.mButtonXYPikariBackOuter, g_drawHIO.mButtonXYPikariBackInner,
                           g_drawHIO.mButtonXYPikariAnimSpeed, field_0x87a[i]);
            }
        }
    }

    if (mpLightDropParent->getAlphaRate() != 0.0f) {
        f32 var_f28 = g_drawHIO.mLightDrop.mPikariScaleNormal;
        f32 var_f29 = g_drawHIO.mLightDrop.mDropPikariAnimSpeed;

        if (mLightDropPikariTimer >= 0) {
            var_f29 = g_drawHIO.mLightDrop.mDropPikariAnimSpeed_Completed;
            int temp_r5_2 = g_drawHIO.mLightDrop.mPikariInterval * 11;

            if (mLightDropPikariTimer <= temp_r5_2) {
                int temp_r4 = (mLightDropPikariTimer % g_drawHIO.mLightDrop.mPikariInterval);
                int temp_r3_5 = mLightDropPikariTimer / g_drawHIO.mLightDrop.mPikariInterval;

                if (temp_r4 == 0 && mLightDropPikari[temp_r3_5] == 0.0f) {
                    mLightDropPikari[temp_r3_5] = 18.0f;
                }

                var_f28 = g_drawHIO.mLightDrop.mPikariScaleComplete;
                mLightDropPikariTimer++;
            } else {
                int temp_r5_3 = temp_r5_2 + 1;

                if (mLightDropPikariTimer == temp_r5_3) {
                    if (mLightDropPikari[11] == 0.0f) {
                        mLightDropPikariTimer++;
                    }

                    var_f28 = g_drawHIO.mLightDrop.mPikariScaleComplete;
                } else if (mLightDropPikariTimer >= g_drawHIO.mLightDrop.field_0x54 + temp_r5_3) {
                    for (int i = 0; i < 12; i++) {
                        mLightDropPikari[i] = 18.0f - var_f29;
                        mLightDropPikariLoop[i] = 18.0f - g_drawHIO.mLightDrop.mPikariLoopAnimSpeed;
                    }

                    mLightDropPikariTimer = -1;
                } else {
                    mLightDropPikariTimer++;
                }
            }
        }

        for (int i = 0; i < 12; i++) {
            if (mLightDropPikariLoop[i] > 0.0f) {
                drawPikari(mpSIParts[i][1], &g_drawHIO.mLightDrop.mPikariLoopBackStopFrame,
                           g_drawHIO.mLightDrop.mPikariLoopBackScale,
                           g_drawHIO.mLightDrop.mPikariLoopFrontOuter[1],
                           g_drawHIO.mLightDrop.mPikariLoopFrontInner[1],
                           g_drawHIO.mLightDrop.mPikariLoopBackOuter[1],
                           g_drawHIO.mLightDrop.mPikariLoopBackInner[1], 0.0f, 3);
                drawPikari(mpSIParts[i][1], &mLightDropPikariLoop[i], g_drawHIO.mLightDrop.mPikariLoopScale,
                           g_drawHIO.mLightDrop.mPikariLoopFrontOuter[0],
                           g_drawHIO.mLightDrop.mPikariLoopFrontInner[0],
                           g_drawHIO.mLightDrop.mPikariLoopBackOuter[0],
                           g_drawHIO.mLightDrop.mPikariLoopBackInner[0],
                           g_drawHIO.mLightDrop.mPikariLoopAnimSpeed, 3);
            }

            if (g_drawHIO.mLightDrop.mAnimDebug) {
                if (dComIfGp_getNeedLightDropNum() !=
                    dComIfGs_getLightDropNum(dComIfGp_getStartStageDarkArea()))
                {
                    mLightDropPikariLoop[i] = 0.0f;
                }
            }
        }

        for (int i = 0; i < 12; i++) {
            if (mLightDropPikari[i] > 0.0f) {
                drawPikari(mpSIParts[i][1], &mLightDropPikari[i], var_f28,
                           g_drawHIO.mLightDrop.mDropPikariFrontOuter,
                           g_drawHIO.mLightDrop.mDropPikariFrontInner,
                           g_drawHIO.mLightDrop.mDropPikariBackOuter,
                           g_drawHIO.mLightDrop.mDropPikariBackInner, var_f29, field_0x87d);
            }
        }
    }

    if (field_0x854 > 0.0f) {
        drawPikari(mpMidona, &field_0x854, g_drawHIO.mMidnaIconPikariScale,
                   g_drawHIO.mMidnaIconPikariFrontOuter, g_drawHIO.mMidnaIconPikariFrontInner,
                   g_drawHIO.mMidnaIconPikariBackOuter, g_drawHIO.mMidnaIconPikariBackInner,
                   g_drawHIO.mMidnaIconPikariAnimSpeed, 3);
    }
}

// HD: an item is about to fly from its button to the B button, and the two change places. The name follows
// the function's own message.
void dMeter2Draw_c::moveItemInit() {
    int no = mSelectItemB;
    OSReport("moveITemInit ===========================", no);
    if (no == 0xFF) {
        return;
    }

    mItemBMoveTimer = 1;
    mDirectUseItem[SELECT_B_e] = mDirectUseItem[SELECT_B_e] == 0;

    J2DPicture* pane = mpItemBMovePane[0][mDirectUseItem[SELECT_B_e]];
    J2DPicture* from = (J2DPicture*)mpItemXY[no]->getPanePtr();
    pane->changeTexture(mpItemXYTex[no][field_0x890[no]][0], 0);
    pane->setBlackWhite(from->getBlack(), from->getWhite());
    pane->setCornerColor(from->getCornerColor(0), from->getCornerColor(1), from->getCornerColor(2),
                         from->getCornerColor(3));

    from = mpItemXYPane[no][0];
    pane = mpItemBMovePane[1][mDirectUseItem[SELECT_B_e]];
    if (from->isVisible()) {
        pane->changeTexture(mpItemXYTex[no][field_0x890[no]][1], 0);
        pane->setBlackWhite(from->getBlack(), from->getWhite());
        pane->setCornerColor(from->getCornerColor(0), from->getCornerColor(1), from->getCornerColor(2),
                             from->getCornerColor(3));
        pane->show();
    } else {
        pane->hide();
    }

    Vec center = mpItemXY[no]->getGlobalVtxCenter(true, 0);
    mItemBMoveFrom.pos_x = center.x;
    mItemBMoveFrom.pos_y = center.y;
    J2DPane* button = mpItemXY[no]->getPanePtr();
    mItemBMoveFrom.width = button->getWidth() * button->getScaleX();
    mItemBMoveFrom.height = button->getHeight() * button->getScaleY();
    mItemBMoveFrom.rotation = button->getRotateZ();

    center = mpItemB->getGlobalVtxCenter(true, 0);
    mItemBMoveTo.pos_x = center.x;
    mItemBMoveTo.pos_y = center.y;
    button = mpItemB->getPanePtr();
    mItemBMoveTo.width = button->getWidth() * button->getScaleX();
    mItemBMoveTo.height = button->getHeight() * button->getScaleY();
    mItemBMoveTo.rotation = button->getRotateZ();

    u8 item = dComIfGs_getSelectItemIndex(SELECT_B_e);
    u8 mix = dComIfGs_getMixItemIndex(SELECT_B_e);
    dComIfGs_setMixItemIndex(SELECT_B_e, dComIfGs_getMixItemIndex(mSelectItemB));
    dComIfGs_setSelectItemIndex(SELECT_B_e, dComIfGs_getSelectItemIndex(mSelectItemB));
    dComIfGs_setMixItemIndex(mSelectItemB, mix);
    dComIfGs_setSelectItemIndex(mSelectItemB, item);

    if (field_0xb8[0] != NULL) {
        field_0xb8[0]->setAlpha(0);
    }
    if (field_0xb8[1] != NULL) {
        field_0xb8[1]->setAlpha(0);
    }
    if (field_0xc0 != NULL) {
        field_0xc0->setAlpha(0);
    }
}

// HD: a new item flies from its button to the B button.
void dMeter2Draw_c::drawItemBMove() {
    if (mItemBMoveTimer <= 0) {
        return;
    }

    f32 pos_x = mItemBMoveFrom.pos_x + (mItemBMoveTo.pos_x - mItemBMoveFrom.pos_x) * (mItemBMoveTimer / 5.0f) * 1.5f;
    f32 pos_y = mItemBMoveFrom.pos_y + (mItemBMoveTo.pos_y - mItemBMoveFrom.pos_y) * (mItemBMoveTimer / 5.0f) * 1.5f;
    f32 width = mItemBMoveFrom.width + (mItemBMoveTo.width - mItemBMoveFrom.width) * (mItemBMoveTimer / 5.0f);
    f32 height = mItemBMoveFrom.height + (mItemBMoveTo.height - mItemBMoveFrom.height) * (mItemBMoveTimer / 5.0f);
    f32 rotation =
        mItemBMoveFrom.rotation + (mItemBMoveTo.rotation - mItemBMoveFrom.rotation) * (mItemBMoveTimer / 5.0f);

    for (int i = 0; i < 2; i++) {
        J2DPicture* pane = mpItemBMovePane[i][mDirectUseItem[SELECT_B_e]];
        pane->resize(width, height);
        pane->rotate(width * 0.5f, height * 0.5f, ROTATE_Z, rotation);
        pane->setAlpha(mpButtonB->getAlphaRate() * 255.0f);
        pane->draw(pos_x - width * 0.5f, pos_y - height * 0.5f, width, height, false, false, false);
    }
}

void dMeter2Draw_c::initLife() {
    if (dComIfGs_getLife() > dComIfGs_getMaxLifeGauge()) {
        // "●●●●●●Heart Count adjust======>%d, %d\n"
        OS_REPORT("●●●●●●ハートの数調整======>%d, %d\n", dComIfGs_getLife(),
                  dComIfGs_getMaxLifeGauge());
        dComIfGs_setLife(dComIfGs_getMaxLifeGauge());
    }

    static u64 const life_tag[] = {
        MULTI_CHAR('hpb_00'), MULTI_CHAR('hpb_01'), MULTI_CHAR('hpb_02'), MULTI_CHAR('hpb_03'), MULTI_CHAR('hpb_04'), MULTI_CHAR('hpb_05'), MULTI_CHAR('hpb_06'),
        MULTI_CHAR('hpb_07'), MULTI_CHAR('hpb_08'), MULTI_CHAR('hpb_09'), MULTI_CHAR('hpb_10'), MULTI_CHAR('hpb_11'), MULTI_CHAR('hpb_12'), MULTI_CHAR('hpb_13'),
        MULTI_CHAR('hpb_14'), MULTI_CHAR('hpb_15'), MULTI_CHAR('hpb_16'), MULTI_CHAR('hpb_17'), MULTI_CHAR('hpb_18'), MULTI_CHAR('hpb_19'),
    };

    static u64 const mark_tag[] = {
        MULTI_CHAR('heartn00'), MULTI_CHAR('heartn01'), MULTI_CHAR('heartn02'), MULTI_CHAR('heartn03'), MULTI_CHAR('heartn04'), MULTI_CHAR('heartn05'), MULTI_CHAR('heartn06'),
        MULTI_CHAR('heartn07'), MULTI_CHAR('heartn08'), MULTI_CHAR('heartn09'), MULTI_CHAR('heartn10'), MULTI_CHAR('heartn11'), MULTI_CHAR('heartn12'), MULTI_CHAR('heartn13'),
        MULTI_CHAR('heartn14'), MULTI_CHAR('heartn15'), MULTI_CHAR('heartn16'), MULTI_CHAR('heartn17'), MULTI_CHAR('heartn18'), MULTI_CHAR('heartn19'),
    };

    static u64 const base_tag[] = {
        MULTI_CHAR('h_ba_n00'), MULTI_CHAR('h_ba_n01'), MULTI_CHAR('h_ba_n02'), MULTI_CHAR('h_ba_n03'), MULTI_CHAR('h_ba_n04'), MULTI_CHAR('h_ba_n05'), MULTI_CHAR('h_ba_n06'),
        MULTI_CHAR('h_ba_n07'), MULTI_CHAR('h_ba_n08'), MULTI_CHAR('h_ba_n09'), MULTI_CHAR('h_ba_n10'), MULTI_CHAR('h_ba_n11'), MULTI_CHAR('h_ba_n12'), MULTI_CHAR('h_ba_n13'),
        MULTI_CHAR('h_ba_n14'), MULTI_CHAR('h_ba_n15'), MULTI_CHAR('h_ba_n16'), MULTI_CHAR('h_ba_n17'), MULTI_CHAR('h_ba_n18'), MULTI_CHAR('h_ba_n19'),
    };

    static u64 const lifet1_tag[] = {
        MULTI_CHAR('hear_00s'), MULTI_CHAR('hear_01s'), MULTI_CHAR('hear_02s'), MULTI_CHAR('hear_03s'), MULTI_CHAR('hear_04s'), MULTI_CHAR('hear_05s'), MULTI_CHAR('hear_06s'),
        MULTI_CHAR('hear_07s'), MULTI_CHAR('hear_08s'), MULTI_CHAR('hear_09s'), MULTI_CHAR('hear_10s'), MULTI_CHAR('hear_11s'), MULTI_CHAR('hear_12s'), MULTI_CHAR('hear_13s'),
        MULTI_CHAR('hear_14s'), MULTI_CHAR('hear_15s'), MULTI_CHAR('hear_16s'), MULTI_CHAR('hear_17s'), MULTI_CHAR('hear_18s'), MULTI_CHAR('hear_19s'),
    };

    static u64 const lifet2_tag[] = {
        MULTI_CHAR('hear_00'), MULTI_CHAR('hear_01'), MULTI_CHAR('hear_02'), MULTI_CHAR('hear_03'), MULTI_CHAR('hear_04'), MULTI_CHAR('hear_05'), MULTI_CHAR('hear_06'),
        MULTI_CHAR('hear_07'), MULTI_CHAR('hear_08'), MULTI_CHAR('hear_09'), MULTI_CHAR('hear_10'), MULTI_CHAR('hear_11'), MULTI_CHAR('hear_12'), MULTI_CHAR('hear_13'),
        MULTI_CHAR('hear_14'), MULTI_CHAR('hear_15'), MULTI_CHAR('hear_16'), MULTI_CHAR('hear_17'), MULTI_CHAR('hear_18'), MULTI_CHAR('hear_19'),
    };

    mpLifeParent = new CPaneMgr(mpScreen, MULTI_CHAR('heart_n'), 2, NULL);
    JUT_ASSERT(0, mpLifeParent != NULL);

    for (int i = 0; i < 20; i++) {
        mpLifeParts[i] = new CPaneMgr(mpScreen, life_tag[i], 0, NULL);
        JUT_ASSERT(0, mpLifeParts[i] != NULL);

        mpHeartMark[i] = new CPaneMgr(mpScreen, mark_tag[i], 2, NULL);
        JUT_ASSERT(0, mpHeartMark[i] != NULL);

        mpHeartBase[i] = new CPaneMgrAlpha(mpScreen, base_tag[i], 2, NULL);
        JUT_ASSERT(0, mpHeartBase[i] != NULL);

        mpLifeTexture[i][0] = new CPaneMgrAlpha(mpScreen, lifet1_tag[i], 0, NULL);
        JUT_ASSERT(0, mpLifeTexture[i][0] != NULL);

        mpLifeTexture[i][1] = new CPaneMgrAlpha(mpScreen, lifet2_tag[i], 0, NULL);
        JUT_ASSERT(0, mpLifeTexture[i][1] != NULL);
    }

    mpGanonHeart = new CPaneMgr(mpScreen, MULTI_CHAR('n_ganon0'), 2, NULL);  // HD: new
    mpGanonHeart->hide();
    mpBigHeart = new CPaneMgr(mpScreen, MULTI_CHAR('bigh_n'), 2, NULL);
    JUT_ASSERT(0, mpBigHeart != NULL);

    mpLifeParent->setAlphaRate(0.0f);

    f32 var_f1 = g_drawHIO.mLifeTopPosX;
    f32 var_f2 = 0.0f;

    if (dComIfGs_getMaxLife() <= 50) {
        var_f2 = g_drawHIO.mLifeTopPosY;
    }

    drawLife(dComIfGs_getMaxLife(), dComIfGs_getLife(), g_drawHIO.mLifeGaugePosX + var_f1,
             g_drawHIO.mLifeGaugePosY + var_f2);
    setAlphaLifeChange(true);
}

void dMeter2Draw_c::initMagic() {
    field_0x66c = 0.0f;
    field_0x670 = 0.0f;

    mpMagicParent = new CPaneMgr(mpKanteraScreen, MULTI_CHAR('magic_n'), 2, NULL);
    JUT_ASSERT(0, mpMagicParent != NULL);

    mpMagicBase = new CPaneMgr(mpKanteraScreen, MULTI_CHAR('mm_base'), 0, NULL);
    JUT_ASSERT(0, mpMagicBase != NULL);

    mpMagicFrameL = new CPaneMgr(mpKanteraScreen, MULTI_CHAR('m_w_l_n'), 2, NULL);
    JUT_ASSERT(0, mpMagicFrameL != NULL);

    mpMagicFrameR =
        new CPaneMgr(mpKanteraScreen, MULTI_CHAR('m_w_r_n'), 2, NULL);
    JUT_ASSERT(0, mpMagicFrameR != NULL);

    mpMagicMeter = new CPaneMgr(mpKanteraScreen, MULTI_CHAR('mm_00'), 0, NULL);
    JUT_ASSERT(0, mpMagicMeter != NULL);

    OSInitFastCast();

    void* res = JKRFileLoader::getGlbResource("zelda_game_image_sanso_10percent.bpk",
                                              dComIfGp_getMain2DArchive());
    mpOxygenBpk[0] = (J2DAnmColor*)J2DAnmLoaderDataBase::load(res);
    mpOxygenBpk[0]->searchUpdateMaterialID(mpKanteraScreen);

    res = JKRFileLoader::getGlbResource("zelda_game_image_sanso_25percent.bpk",
                                        dComIfGp_getMain2DArchive());
    mpOxygenBpk[1] = (J2DAnmColor*)J2DAnmLoaderDataBase::load(res);
    mpOxygenBpk[1]->searchUpdateMaterialID(mpKanteraScreen);

    res = JKRFileLoader::getGlbResource("zelda_game_image_sanso_50percent.bpk",
                                        dComIfGp_getMain2DArchive());
    mpOxygenBpk[2] = (J2DAnmColor*)J2DAnmLoaderDataBase::load(res);
    mpOxygenBpk[2]->searchUpdateMaterialID(mpKanteraScreen);

    field_0x674 = 0.0f;
    mpMagicParent->setAlphaRate(0.0f);

    f32 offsetX = g_drawHIO.mLifeTopPosX;
    f32 offsetY = 0.0f;

    if (dComIfGs_getMaxLife() <= 50) {
        offsetY = g_drawHIO.mLifeTopPosY;
    }

    for (int i = 0; i < 3; i++) {
        mMeterAlphaRate[i] = 0.0f;
        field_0x85e[i] = 0;
    }

    u8 magic = dComIfGs_getMagic();
    u8 max_magic = dComIfGs_getMaxMagic();
    drawMagic(max_magic, magic, g_drawHIO.mMagicMeterPosX + offsetX,
              g_drawHIO.mMagicMeterPosY + offsetY);
    setAlphaMagicChange(true);

    drawKantera(dComIfGs_getMaxOil(), dComIfGs_getOil(), g_drawHIO.mLanternMeterPosX + offsetX,
                g_drawHIO.mNoMagicPosY + (g_drawHIO.mLanternMeterPosY + offsetY));
    setAlphaKanteraChange(true);
}

void dMeter2Draw_c::initLightDrop() {
    mpLightDropParent = new CPaneMgr(mpScreen, MULTI_CHAR('s_tuta_n'), 2, NULL);
    JUT_ASSERT(0, mpLightDropParent != NULL);

    static u64 const tuta_0[] = {
        's_00', 's_01', 's_02', 's_03', 's_04', 's_05', 's_06', 's_07',
        's_08', 's_09', 's_10', 's_11', 's_12', 's_13', 's_14', 's_15',
    };

    static u64 const tuta_1[] = {
        MULTI_CHAR('sl_00'), MULTI_CHAR('sl_01'), MULTI_CHAR('sl_02'), MULTI_CHAR('sl_03'), MULTI_CHAR('sl_04'), MULTI_CHAR('sl_05'), MULTI_CHAR('sl_06'), MULTI_CHAR('sl_07'),
        MULTI_CHAR('sl_08'), MULTI_CHAR('sl_09'), MULTI_CHAR('sl_10'), MULTI_CHAR('sl_11'), MULTI_CHAR('sl_12'), MULTI_CHAR('sl_13'), MULTI_CHAR('sl_14'), MULTI_CHAR('sl_15'),
    };

    static u64 const tuta_2[] = {
        MULTI_CHAR('scp_00'), MULTI_CHAR('scp_01'), MULTI_CHAR('scp_02'), MULTI_CHAR('scp_03'), MULTI_CHAR('scp_04'), MULTI_CHAR('scp_05'), MULTI_CHAR('scp_06'), MULTI_CHAR('scp_07'),
        MULTI_CHAR('scp_08'), MULTI_CHAR('scp_09'), MULTI_CHAR('scp_10'), MULTI_CHAR('scp_11'), MULTI_CHAR('scp_12'), MULTI_CHAR('scp_13'), MULTI_CHAR('scp_14'), MULTI_CHAR('scp_15'),
    };

    for (int i = 0; i < 12; i++) {
        mpSIParts[i][0] = new CPaneMgr(mpScreen, tuta_0[i], 0, NULL);
        JUT_ASSERT(0, mpSIParts[i][0] != NULL);

        mpSIParts[i][1] = new CPaneMgr(mpScreen, tuta_1[i], 0, NULL);
        JUT_ASSERT(0, mpSIParts[i][1] != NULL);

        mpSIParts[i][2] = new CPaneMgr(mpScreen, tuta_2[i], 0, NULL);
        JUT_ASSERT(0, mpSIParts[i][2] != NULL);
    }

    mpSIParent[0] = new CPaneMgr(mpScreen, MULTI_CHAR('tuta_n'), 2, NULL);
    JUT_ASSERT(0, mpSIParent[0] != NULL);

    mpSIParent[1] = new CPaneMgr(mpScreen, MULTI_CHAR('s_null'), 2, NULL);
    JUT_ASSERT(0, mpSIParent[1] != NULL);

    mpLightDropParent->setAlphaRate(0.0f);
    field_0x818 = 0.0f;
    mLightDropVesselScale = g_drawHIO.mLightDrop.mVesselScale;
    field_0x814 = 1.0f;

    for (int i = 0; i < 3; i++) {
        if (dComIfGs_isLightDropGetFlag(i)) {
            dMeter2Info_setLightDropGetFlag(i, 0xFF);
        } else {
            dMeter2Info_setLightDropGetFlag(i, 0);
        }
    }

    // HD: a position for each screen shape
    if (mDoGph_gInf_c::isWide()) {
        drawLightDrop(dComIfGs_getLightDropNum(dComIfGp_getStartStageDarkArea()),
                      dComIfGp_getNeedLightDropNum(), g_drawHIO.mLightDrop.mVesselPosX,
                      g_drawHIO.mLightDrop.mVesselPosY, g_drawHIO.mLightDrop.mVesselScale,
                      g_drawHIO.mLightDrop.mVesselAlpha[0], 0);
    } else {
        drawLightDrop(dComIfGs_getLightDropNum(dComIfGp_getStartStageDarkArea()),
                      dComIfGp_getNeedLightDropNum(), g_drawHIO.mLightDrop.mVesselPosX_4x3,
                      g_drawHIO.mLightDrop.mVesselPosY_4x3, g_drawHIO.mLightDrop.mVesselScale,
                      g_drawHIO.mLightDrop.mVesselAlpha[0], 0);
    }
    setAlphaLightDropChange(true);
}

void dMeter2Draw_c::initRupeeKey() {
    mpRupeeKeyParent = new CPaneMgr(mpScreen, MULTI_CHAR('r_k_n'), 2, NULL);
    JUT_ASSERT(0, mpRupeeKeyParent != NULL);
    field_0x834 = 1.0f;

    static u64 const rupeet1_tag[] = {MULTI_CHAR('r_n_1_s'), MULTI_CHAR('r_n_2_s'), MULTI_CHAR('r_n_3_s'), MULTI_CHAR('r_n_4_s')};
    static u64 const rupeet2_tag[] = {MULTI_CHAR('r_n_1'), MULTI_CHAR('r_n_2'), MULTI_CHAR('r_n_3'), MULTI_CHAR('r_n_4')};

    for (int i = 0; i < 4; i++) {
        mpRupeeTexture[i][0] = new CPaneMgr(mpScreen, rupeet1_tag[i], 0, NULL);
        JUT_ASSERT(0, mpRupeeTexture[i][0] != NULL);
        mpRupeeTexture[i][0]->getPanePtr()->setBasePosition(J2DBasePosition_4);

        mpRupeeTexture[i][1] = new CPaneMgr(mpScreen, rupeet2_tag[i], 0, NULL);
        JUT_ASSERT(0, mpRupeeTexture[i][1] != NULL);
        mpRupeeTexture[i][1]->getPanePtr()->setBasePosition(J2DBasePosition_4);
    }

    mpRupeeIcon[0] = new CPaneMgr(mpScreen, MULTI_CHAR('rupi'), 0, NULL);
    mpRupeeIcon[1] = new CPaneMgr(mpScreen, MULTI_CHAR('rupi_s'), 0, NULL);
    mpRupeeParent[0] = new CPaneMgr(mpScreen, MULTI_CHAR('rupi_n'), 2, NULL);
    JUT_ASSERT(0, mpRupeeParent[0] != NULL);

    mpRupeeParent[1] = new CPaneMgr(mpScreen, MULTI_CHAR('moyou_rn'), 2, NULL);
    JUT_ASSERT(0, mpRupeeParent[1] != NULL);

    mpRupeeParent[2] = new CPaneMgr(mpScreen, MULTI_CHAR('moyou_ln'), 2, NULL);
    JUT_ASSERT(0, mpRupeeParent[2] != NULL);

    mpRupeeParent[0]->setAlphaRate(0.0f);
    mpRupeeParent[1]->setAlphaRate(0.0f);
    mpRupeeParent[2]->setAlphaRate(0.0f);

    static u64 const key_tag[] = {MULTI_CHAR('key_nul'), MULTI_CHAR('k_n_1_n'), MULTI_CHAR('k_n_2_n'), MULTI_CHAR('k_n_3_n'), MULTI_CHAR('k_n_4_n')};

    for (int i = 0; i < 5; i++) {
        mpKeyTexture[i] = new CPaneMgr(mpScreen, key_tag[i], 0, NULL);
        JUT_ASSERT(0, mpKeyTexture[i] != NULL);
        mpKeyTexture[i]->getPanePtr()->setBasePosition(J2DBasePosition_4);
        mpKeyTexture[i]->hide();
    }

    mpKeyParent = new CPaneMgr(mpScreen, MULTI_CHAR('key_n'), 2, NULL);
    JUT_ASSERT(0, mpKeyParent != NULL);
    mpKeyParent->setAlphaRate(0.0f);

    drawRupee(dComIfGs_getRupee());
    drawKey(dComIfGs_getKeyNum());
    setAlphaRupeeChange(true);
    setAlphaKeyChange(true);
}

// HD: new. The three buttons which the item buttons turn into for the wolf.
void dMeter2Draw_c::initWolfButton() {
    static u64 const text_tag[][2] = {
        {MULTI_CHAR('cont_j10'), MULTI_CHAR('cont_j01')},
        {MULTI_CHAR('cont_j11'), MULTI_CHAR('cont_j06')},
        {MULTI_CHAR('cont_j12'), MULTI_CHAR('cont_j13')},
    };
    static u32 const text_id[] = {0x99, 0x961, 0x964};

    for (int i = 0; i < 3; i++) {
        J2DTextBox* text[2];
        for (int j = 0; j < 2; j++) {
            text[j] = (J2DTextBox*)mpScreen->search(text_tag[i][j]);
        }
        for (int j = 0; j < 2; j++) {
            text[j]->setFont(mDoExt_getMesgFont());
            text[j]->setString(0x40, "");
            dMeter2Info_getString(text_id[i], text[j]->getStringPtr(), NULL);
        }
    }

    mpWolfAttackPane[0] = new CPaneMgr(mpScreen, MULTI_CHAR('WolfAtk'), 0, NULL);
    mpWolfAttackPane[1] = new CPaneMgr(mpScreen, MULTI_CHAR('WolfAtk2'), 0, NULL);
    mpWolfDigPane[0] = new CPaneMgr(mpScreen, MULTI_CHAR('WolfDig'), 0, NULL);
    mpWolfDigPane[1] = new CPaneMgr(mpScreen, MULTI_CHAR('WolfDig2'), 0, NULL);
    mpSmellPane = new CPaneMgr(mpScreen, MULTI_CHAR('smell'), 0, NULL);
    field_0x638 = mpSmellPane->getPanePtr();
    mpWolfButton[0] = mpSmellPane;
    mpWolfButton[1] = NULL;
    mpWolfButton[2] = mpWolfDigPane[0];
    mpWolfButton[3] = NULL;
}

void dMeter2Draw_c::initButton() {
    mEmphasisA = 1;
    mEmphasisB = 1;
    mEmphasisBin = 1;
    mEmphasisZ = 1;
    mEmphasis3D = 1;
    mEmphasisC = 1;
    mEmphasisNun = 1;
    mEmphasisRemo = 1;
    mEmphasisNunZ = 1;
    mEmphasisNunC = 1;
    mEmphasisHd = 1;
    field_0x889 = 1;
    mEmphasisS = 1;

    for (int i = 0; i < 3; i++) {
        mEmphasisXY[i] = 1;
    }

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            mpItemBTex[i][j] = (ResTIMG*)heap->alloc(0x10000, 0x20);
            JUT_ASSERT(0, mpItemBTex[i][j] != NULL);
        }
    }

    for (int i = 0; i < MAX_SELECT_ITEM; i++) {
        mDirectUseItem[i] = dMeter2Info_isDirectUseItem(i);
        field_0x890[i] = 0;

        for (int j = 0; j < 2; j++) {
            for (int k = 0; k < 3; k++) {
                mpItemXYTex[i][j][k] = (ResTIMG*)heap->alloc(0x10000, 0x20);
                JUT_ASSERT(0, mpItemXYTex[i][j][k] != NULL);
            }
        }
    }

    mpItemB = new CPaneMgr(mpScreen, MULTI_CHAR('itm_3_p'), 0, NULL);
    JUT_ASSERT(0, mpItemB != NULL);
    mpItemB->getPanePtr()->setBasePosition(J2DBasePosition_4);
    mpItemB->show();

    field_0x844 = 1.0f;
    field_0x850 = 1.0f;
    field_0x88f = 0;
    mButtonBItem = 0;

    dComIfGs_setBButtonItemKey(0xFF);
    field_0x895 = 0xFF;
    mSelectItemB = 0xFF;

    mpItemBPane = new J2DPicture(
        MULTI_CHAR('b_itm_pp'),
        JGeometry::TBox2<f32>(0.0f, 0.0f, mpItemB->getInitSizeX(), mpItemB->getInitSizeY()),
        static_cast<J2DPicture*>(mpItemB->getPanePtr())->getTexture(0)->getTexInfo(), NULL);
    JUT_ASSERT(0, mpItemBPane != NULL);
    mpItemBPane->setBasePosition(J2DBasePosition_4);
    mpItemB->getPanePtr()->appendChild(mpItemBPane);

    // HD: the order is X, R, Y
    static u64 const item_tag[] = {MULTI_CHAR('itm_1_p'), MULTI_CHAR('itm_4_p'), MULTI_CHAR('itm_2_p')};
    static u64 const item_pane_tag[][2] = {
        {MULTI_CHAR('x_itm_pp'), MULTI_CHAR('x_itm_p1')},
        {MULTI_CHAR('y_itm_pp'), MULTI_CHAR('y_itm_p1')},
        {MULTI_CHAR('j_itm_pp'), MULTI_CHAR('j_itm_p1')},
    };
    for (int i = 0; i < 3; i++) {
        mpItemXY[i] = new CPaneMgr(mpScreen, item_tag[i], 0, NULL);
        mpItemXY[i]->getPanePtr()->setBasePosition(J2DBasePosition_4);
        dMeter2Info_setMeterItemPanePtr(i, mpItemXY[i]);
    }
    mpItemR = NULL;

    static u64 const item_button_tag[] = {MULTI_CHAR('itmBtn_1'), MULTI_CHAR('itmBtn_4'), MULTI_CHAR('itmBtn_2')};
    for (int i = 0; i < 3; i++) {
        mpItemButton[i] = new CPaneMgr(mpScreen, item_button_tag[i], 0, NULL);
        mpItemButton[i]->getPanePtr()->setBasePosition(J2DBasePosition_4);
    }
    mpItemButton[3] = NULL;

    // HD: two pictures for each item
    for (int j = 0; j < 2; j++) {
        for (int i = 0; i < 3; i++) {
            mpItemXYPane[i][j] = new J2DPicture(
                item_pane_tag[i][j],
                JGeometry::TBox2<f32>(0.0f, 0.0f, mpItemXY[i]->getInitSizeX(),
                                      mpItemXY[i]->getInitSizeY()),
                static_cast<J2DPicture*>(mpItemXY[i]->getPanePtr())->getTexture(0)->getTexInfo(),
                NULL);
            mpItemXYPane[i][j]->setBasePosition(J2DBasePosition_4);
            mpItemXY[i]->getPanePtr()->appendChild(mpItemXYPane[i][j]);
        }
    }

    mpLightB = new CPaneMgr(mpScreen, MULTI_CHAR('itemBox4'), 0, NULL);
    mpLightB->getPanePtr()->setBasePosition(J2DBasePosition_4);
    field_0x848 = 1.0f;
    mpLightB->show();

    static u64 const light_tag[] = {MULTI_CHAR('x_light'), MULTI_CHAR('y_light'),
                                    MULTI_CHAR('j_light')};
    for (int i = 0; i < 3; i++) {
        mpLightXY[i] = new CPaneMgr(mpScreen, light_tag[i], 0, NULL);
        mpLightXY[i]->getPanePtr()->setBasePosition(J2DBasePosition_4);
        mpLightXY[i]->hide();
    }
    mpLightXY[3] = NULL;
    mpScreen->search(MULTI_CHAR('r_light'))->hide();

    mpBTextA = new CPaneMgr(mpScreen, MULTI_CHAR('b_text_a'), 0, NULL);
    mpBTextB = new CPaneMgr(mpScreen, MULTI_CHAR('b_text_b'), 0, NULL);

    // HD: the texts beside the buttons come from the second screen; it has two sets of them
    mpBTextXY[SELECT_X_e] = new CPaneMgr(mpTextScreen, MULTI_CHAR('x_text_n'), 0, NULL);
    mpBTextXY[SELECT_Y_e] = new CPaneMgr(mpTextScreen, MULTI_CHAR('y_text_n'), 0, NULL);
    mpBTextXY[SELECT_R_e] = new CPaneMgr(mpTextScreen, MULTI_CHAR('r_text_n'), 0, NULL);
    mpTextA = new CPaneMgr(mpTextScreen, MULTI_CHAR('fa_tex_n'), 0, NULL);
    mpTextScreen->search(MULTI_CHAR('a_text_n'))->hide();
    mpTextA2 = new CPaneMgr(mpTextScreen, MULTI_CHAR('fa2textn'), 0, NULL);
    mpTextScreen->search(MULTI_CHAR('a2_tex_n'))->hide();
    mpTextB = new CPaneMgr(mpTextScreen, MULTI_CHAR('fb_textn'), 0, NULL);
    mpTextScreen->search(MULTI_CHAR('b_text_n'))->hide();
    mpTextXY[SELECT_R_e] = new CPaneMgr(mpTextScreen, MULTI_CHAR('fr_textn'), 0, NULL);
    mpTextScreen->search(MULTI_CHAR('r_text_n'))->hide();
    mpTextXY[SELECT_X_e] = new CPaneMgr(mpTextScreen, MULTI_CHAR('fx_textn'), 0, NULL);
    mpTextScreen->search(MULTI_CHAR('x_text_n'))->hide();
    mpTextXY[SELECT_Y_e] = new CPaneMgr(mpTextScreen, MULTI_CHAR('fy_textn'), 0, NULL);
    mpTextScreen->search(MULTI_CHAR('y_text_n'))->hide();

    mpTextItem = new CPaneMgr(mpScreen, MULTI_CHAR('item_t1n'), 2, NULL);
    mpTextItem->hide();
    mpTextL = new CPaneMgr(mpTextScreen, MULTI_CHAR('fl_textn'), 2, NULL);
    mpTextScreen->search(MULTI_CHAR('l_text_n'))->hide();
    mpButtonL = new CPaneMgr(mpScreen, MULTI_CHAR('L_btn'), 2, NULL);
    mpTextI = new CPaneMgr(mpScreen, MULTI_CHAR('i_text_n'), 2, NULL);
    mpTextM = new CPaneMgr(mpScreen, MULTI_CHAR('m_text_n'), 2, NULL);
    mpTextC = new CPaneMgr(mpScreen, MULTI_CHAR('c_text_n'), 2, NULL);
    mpTextC->setAlpha(0);
    mpMap = new CPaneMgr(mpScreen, MULTI_CHAR('Mapp'), 2, NULL);
    mpMap->setAlpha(0);
    mpCrossButton = new CPaneMgr(mpScreen, MULTI_CHAR('juji_btn'), 2, NULL);
    mpCrossButton->setAlpha(255);
    mpCrossButton1 = new CPaneMgr(mpScreen, MULTI_CHAR('juji_bt1'), 2, NULL);
    mpCrossButton1->setAlpha(255);

    static u64 const juji_i_tag[] = {MULTI_CHAR('ju_ring4'), MULTI_CHAR('yaji_00'), MULTI_CHAR('yaji_01')};
    static u64 const juji_m_tag[] = {MULTI_CHAR('ju_ring3'), MULTI_CHAR('yaji_02'), MULTI_CHAR('yaji_03')};
    for (int i = 0; i < 3; i++) {
        mpJujiI[i] = new CPaneMgr(mpScreen, juji_i_tag[i], 0, NULL);
        mpJujiM[i] = new CPaneMgr(mpScreen, juji_m_tag[i], 0, NULL);
    }

    for (int i = 0; i < 3; i++) {
        mpTextXY[i]->hide();
    }

    mpButtonParent = new CPaneMgr(mpScreen, MULTI_CHAR('cont_n'), 2, NULL);
    mpButtonParent2 = new CPaneMgr(mpTextScreen, MULTI_CHAR('cont_n'), 2, NULL);
    mpButtonA = new CPaneMgr(mpScreen, MULTI_CHAR('do_btn_n'), 2, NULL);
    mpButtonB = new CPaneMgr(mpScreen, MULTI_CHAR('atkBtn_n'), 2, NULL);
    field_0x84c = 1.0f;
    mpItemButtons = new CPaneMgr(mpScreen, MULTI_CHAR('itmBtn_n'), 2, NULL);
    mpItemBoxes = new CPaneMgr(mpScreen, MULTI_CHAR('itmBoxes'), 2, NULL);
    mpButtonAPane = new CPaneMgr(mpTextScreen, MULTI_CHAR('abtn_n'), 2, NULL);
    mpButtonBPane = new CPaneMgr(mpTextScreen, MULTI_CHAR('bbtn_n'), 2, NULL);
    mpButtonMidona = new CPaneMgr(mpScreen, MULTI_CHAR('midona_n'), 2, NULL);
    mpMidona = new CPaneMgr(mpScreen, MULTI_CHAR('midona'), 2, NULL);
    mButtonZAlpha = 0.0f;
    field_0x840 = 0.0f;
    field_0x85c = 0;
    field_0x854 = 0.0f;

    // HD: in the mirrored world Midna is mirrored as well
    if (!g_mapNotMirrored) {
        static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('midona')))->setMirror(J2DMirror_X);
    }

    mpButtonXY[SELECT_X_e] = new CPaneMgr(mpScreen, MULTI_CHAR('itmBtn_1'), 2, NULL);
    mpButtonXY[SELECT_R_e] = new CPaneMgr(mpScreen, MULTI_CHAR('itmBtn_4'), 2, NULL);
    mpButtonXY[SELECT_Y_e] = new CPaneMgr(mpScreen, MULTI_CHAR('itmBtn_2'), 2, NULL);
    mpUzu = NULL;
    field_0x458 = NULL;

    ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
        'TIMG', dMeter2Info_getNumberTextureName(0));
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            mpItemNumTex[i][j] = new J2DPicture(timg);
            JUT_ASSERT(0, mpItemNumTex[i][j] != NULL);
        }
    }

    static u64 const arrow_tag[] = {MULTI_CHAR('t_r_n'), MULTI_CHAR('t_l_n'), MULTI_CHAR('t_un_n'),
                                    MULTI_CHAR('t_up_n')};
    for (int i = 0; i < 4; i++) {
        mpTouchArrow[i] = new CPaneMgr(mpScreen, arrow_tag[i], 2, NULL);
        mTouchArrowAlpha[i] = 0.0f;
    }
    field_0x870 = 0;

    mButtonBItem = dItemNo_SWORD_e;
    changeTextureItemB(mButtonBItem);


    mItemBMoveFrom.pos_y = 0.0f;
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            mpItemBMovePane[i][j] = NULL;
        }
    }
    field_0xb8[0] = NULL;
    field_0xb8[1] = NULL;
    field_0xc0 = NULL;
    mItemBMoveTimer = 0;
    mItemBMoveFrom.pos_x = 0.0f;
    mItemBMoveFrom.height = 0.0f;
    mItemBMoveFrom.width = 0.0f;
    mItemBMoveFrom.rotation = 0.0f;
    mItemBMoveTo.pos_y = 0.0f;
    mItemBMoveTo.pos_x = 0.0f;
    mItemBMoveTo.height = 0.0f;
    mItemBMoveTo.width = 0.0f;
    mItemBMoveTo.rotation = 0.0f;
    field_0x870 = 0;

    drawButtonXY(SELECT_X_e, dComIfGp_getSelectItem(0), dComIfGp_getXStatus(), true, false);
    drawButtonXY(SELECT_Y_e, dComIfGp_getSelectItem(1), dComIfGp_getRStatus(), true, false);
    drawButtonXY(SELECT_R_e, dComIfGp_getSelectItem(2), dComIfGp_getYStatus(), true, false);
    drawButtonA(dComIfGp_getDoStatus(), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, false, false);
    drawButtonB(dComIfGp_getAStatus(), true, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, false);
    drawButtonZ(dComIfGp_getZStatus());
    drawButton3D(dComIfGp_get3DStatus());
    drawButtonC(dComIfGp_getCStickStatus(), true);
    drawButtonS(dComIfGp_getSButtonStatus());
    setAlphaButtonChange(true);
    mpButtonParent->setAlphaRate(0.0f);
    mpButtonParent2->setAlphaRate(0.0f);
    g_padScreen->updateItems();
}

void dMeter2Draw_c::initButtonCross() {
    mpButtonCrossParent = new CPaneMgr(mpScreen, MULTI_CHAR('juji_n'), 2, NULL);
    JUT_ASSERT(0, mpButtonCrossParent != NULL);

    // HD: two text panes a line, not five
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju3')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju4')))->setFont(mDoExt_getMesgFont());

    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju3')))->setString(0x40, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju4')))->setString(0x40, "");

    dMeter2Info_getString(
        0x61, static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju3')))->getStringPtr(), NULL);
    dMeter2Info_getString(
        0x61, static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju4')))->getStringPtr(), NULL);

    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju5')))->setFont(mDoExt_getMesgFont());
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju6')))->setFont(mDoExt_getMesgFont());

    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju5')))->setString(0x40, "");
    static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju6')))->setString(0x40, "");

    dMeter2Info_getString(
        0x62, static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju5')))->getStringPtr(), NULL);
    dMeter2Info_getString(
        0x62, static_cast<J2DTextBox*>(mpScreen->search(MULTI_CHAR('cont_ju6')))->getStringPtr(), NULL);

    mpButtonCrossParent->setAlphaRate(0.0f);
    drawButtonCross(g_drawHIO.mButtonCrossOFFPosX, g_drawHIO.mButtonCrossOFFPosY);
}

// HD: new. What the GamePad's touch screen shows: the map, Midna and the item buttons.
void dMeter2Draw_c::initTouchButton() {
    static u64 const text_tag[] = {
        MULTI_CHAR('item_ts1'), MULTI_CHAR('item_t1'), MULTI_CHAR('item_ts'),
        MULTI_CHAR('item_t'),   MULTI_CHAR('map_ts'),  MULTI_CHAR('map_t'),
    };
    static u64 const map_text_tag[] = {MULTI_CHAR('map_ts1'), MULTI_CHAR('map_ts2')};

    field_0x81c = 0.0f;
    field_0x838 = 0.0f;
    mTouchStatus = 0;
    for (int i = 0; i < 5; i++) {
        mTouchBlinkTimer[i] = -1;
        mTouchButtonScale[i] = g_drawHIO.mTouchAreaUnselectScale[i];
    }

    mpTouchArea[0] = new CPaneMgr(mpScreen, MULTI_CHAR('map_n'), 2, NULL);
    mpTouchArea[1] = new CPaneMgr(mpScreen, MULTI_CHAR('are_m_n'), 2, NULL);
    mpTouchArea[2] = new CPaneMgr(mpScreen, MULTI_CHAR('j_scal_n'), 2, NULL);
    mpTouchItemText = new CPaneMgr(mpTextScreen, MULTI_CHAR('j_scal_n'), 2, NULL);
    mpTouchArea[3] = NULL;
    mpTouchArea[4] = NULL;
    mpTouchText[0] = new CPaneMgr(mpScreen, MULTI_CHAR('map_t_n'), 0, NULL);
    mpTouchText[2] = new CPaneMgr(mpScreen, MULTI_CHAR('item_t_n'), 0, NULL);
    mpTouchText[1] = NULL;
    mpTouchText[3] = NULL;
    mpTouchText[4] = NULL;

    mpTouchButton[0] = new CPaneMgrAlpha(mpScreen, MULTI_CHAR('map_bp2'), 0, NULL);
    mpTouchButton[1] = new CPaneMgrAlpha(mpScreen, MULTI_CHAR('a_btn1'), 0, NULL);
    mpTouchButton[2] = new CPaneMgrAlpha(mpScreen, MULTI_CHAR('juji'), 0, NULL);
    mpTouchButton[3] = NULL;
    mpTouchButton[4] = NULL;
    mpTouchButtonLight[0] = NULL;
    mpTouchButtonLight[1] = new CPaneMgrAlpha(mpScreen, MULTI_CHAR('arr'), 0, NULL);
    mpTouchButtonLight[2] = new CPaneMgrAlpha(mpScreen, MULTI_CHAR('atk_btn'), 0, NULL);
    mpTouchButtonLight[3] = NULL;
    mpTouchButtonLight[4] = NULL;

    ((J2DPicture*)mpTouchButtonLight[2]->getPanePtr())
        ->setBlackWhite(g_drawHIO.mTouchAreaSelectBlack[0], g_drawHIO.mTouchAreaSelectBlack[1]);
    for (int i = 0; i < 5; i++) {
        if (mpTouchButton[i] != NULL) {
            JUtility::TColor black = g_drawHIO.mTouchAreaSelectBlack[0];
            JUtility::TColor white = g_drawHIO.mTouchAreaSelectWhite[0];
            if (i == 0) {
                black.a = 0;
            }
            ((J2DPicture*)mpTouchButton[i]->getPanePtr())->setBlackWhite(black, white);
            if (mpTouchButtonLight[i] != NULL) {
                ((J2DPicture*)mpTouchButtonLight[i]->getPanePtr())->setBlackWhite(black, white);
            }
        }
    }
    field_0x81c = (mDoGph_gInf_c::getMinYF() + mDoGph_gInf_c::getHeightF() + 15.0f) -
                  g_drawHIO.mTouchAreaPosY[0];

    for (int i = 0; i < 6; i++) {
        ((J2DTextBox*)mpScreen->search(text_tag[i]))->setFont(mDoExt_getMesgFont());
    }
    for (int i = 0; i < 6; i++) {
        ((J2DTextBox*)mpScreen->search(text_tag[i]))->setString(0x40, "");
    }
    for (int i = 0; i < 2; i++) {
        J2DTextBox* text = (J2DTextBox*)mpScreen->search(map_text_tag[i]);
        text->setFont(mDoExt_getMesgFont());
        text->setString(0x40, "");
        dMeter2Info_getStringKanji(0x4E3, text->getStringPtr(), NULL);
    }

    for (int i = 0; i < 5; i++) {
        if (mpTouchArea[i] != NULL) {
            mpTouchArea[i]->setAlphaRate(0.0f);
        }
    }
    mpTouchItemText->setAlphaRate(0.0f);

    drawTouchButton(0, 0x76E, 0.0f, 0.0f);
    drawTouchButton(1, 0x76F, 0.0f, 0.0f);
    drawTouchButton(2, 0x76D, 0.0f, 0.0f);
    drawTouchButton(3, 0x76F, 0.0f, 0.0f);
    for (int i = 0; i < 5; i++) {
        setTouchButtonAlpha(i, 1.0f);
    }
}

void dMeter2Draw_c::playPikariBckAnimation(f32 i_frame) {
    mpPikariParent->getPanePtr()->setAnimation(mPikariBck);
    mPikariBck->setFrame(i_frame);
    mpPikariParent->getPanePtr()->animationTransform();
    mpPikariParent->getPanePtr()->setAnimation((J2DAnmTransformKey*)NULL);
}

void dMeter2Draw_c::setPikariBpkAnimation(J2DAnmColor* i_bpk) {
    mpPikariScreen->search(MULTI_CHAR('pika00'))->setAnimation(i_bpk);
    mpPikariScreen->search(MULTI_CHAR('moya00'))->setAnimation(i_bpk);
    mpPikariScreen->search(MULTI_CHAR('moyabs'))->setAnimation(i_bpk);
}

void dMeter2Draw_c::playPikariBpkAnimation(f32 i_frame) {
    setPikariBpkAnimation(mPikariBpk);
    mPikariBpk->setFrame(i_frame);
    mpPikariScreen->animation();
    setPikariBpkAnimation(NULL);
}

void dMeter2Draw_c::playOxygenBpkAnimation(J2DAnmColor* i_bpk) {
    if (i_bpk == NULL || mpMagicMeter->getAlpha() == 0) {
        mpKanteraScreen->search(MULTI_CHAR('mm_00'))->setAnimation((J2DAnmColor*)NULL);
    } else {
        field_0x674++;
        if (field_0x674 >= i_bpk->getFrameMax()) {
            field_0x674 -= i_bpk->getFrameMax();
        }

        mpKanteraScreen->search(MULTI_CHAR('mm_00'))->setAnimation(i_bpk);
        i_bpk->setFrame(field_0x674);
        mpKanteraScreen->animation();

        mpKanteraScreen->search(MULTI_CHAR('mm_00'))->setAnimation((J2DAnmColor*)NULL);
    }
}

void dMeter2Draw_c::drawPikari(CPaneMgr* i_pane, f32* i_framep, f32 i_scale,
                               JUtility::TColor i_moyaBlack, JUtility::TColor i_moyaWhite,
                               JUtility::TColor i_moyabsBlack, JUtility::TColor i_moyabsWhite,
                               f32 param_7, u8 param_8) {
    Vec pos = i_pane->getGlobalVtxCenter(true, 0);
    drawPikari(pos.x, pos.y, i_framep, i_scale, i_moyaBlack, i_moyaWhite, i_moyabsBlack,
               i_moyabsWhite, param_7, param_8);
}

void dMeter2Draw_c::drawPikari(f32 i_posX, f32 i_posY, f32* i_framep, f32 i_scale,
                               JUtility::TColor i_moyaBlack, JUtility::TColor i_moyaWhite,
                               JUtility::TColor i_moyabsBlack, JUtility::TColor i_moyabsWhite,
                               f32 param_8, u8 param_9, bool i_playSound) {
    dMeter2Info_getWide2DPosX(&i_posX);

    f32 var_f31 = 28.0f;

    if (param_9 == 4) {
        var_f31 = 24.0f;
        if (mpPikariScreen->search(MULTI_CHAR('moya00'))->isVisible()) {
            mpPikariScreen->search(MULTI_CHAR('moya00'))->hide();
        }

        if (mpPikariScreen->search(MULTI_CHAR('moyabs'))->isVisible()) {
            mpPikariScreen->search(MULTI_CHAR('moyabs'))->hide();
        }
    } else {
        if (!mpPikariScreen->search(MULTI_CHAR('moya00'))->isVisible()) {
            mpPikariScreen->search(MULTI_CHAR('moya00'))->show();
        }

        if (!mpPikariScreen->search(MULTI_CHAR('moyabs'))->isVisible()) {
            mpPikariScreen->search(MULTI_CHAR('moyabs'))->show();
        }
    }

    if (param_9 != 3 && param_9 != 4 && param_9 != 5 && dMsgObject_isTalkNowCheck()) {
        *i_framep = 0.0f;
    } else {
        *i_framep += param_8;
        if (*i_framep > var_f31) {
            if (param_9 == 1 || param_9 == 2 || param_9 == 3) {
                *i_framep = 18.0f;
            } else {
                *i_framep = 0.0f;
            }
        }

        if (i_playSound && *i_framep == 18.0f) {
            if (param_9 == 1) {
                mDoAud_seStart(Z2SE_NAVI_BLINK, NULL, 0, 0);
            } else if (param_9 == 2) {
                mDoAud_seStart(Z2SE_SY_ITEM_COMBINE_ICON, NULL, 0, 0);
            }
        }

        playPikariBckAnimation(*i_framep);
        playPikariBpkAnimation(*i_framep);

        mpPikariParent->getPanePtr()->translate(i_posX, i_posY);
        mpPikariParent->scale(i_scale * mpPikariParent->getScaleX(),
                              i_scale * mpPikariParent->getScaleY());

        if (mpPikariScreen->search(MULTI_CHAR('moya00'))->isVisible()) {
            static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('moya00')))
                ->setBlackWhite(i_moyaBlack, i_moyaWhite);
        }

        if (mpPikariScreen->search(MULTI_CHAR('moyabs'))->isVisible()) {
            static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('moyabs')))
                ->setBlackWhite(i_moyabsBlack, i_moyabsWhite);
        }

        if (param_9 != 4) {
            static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('pika00')))
                ->setBlackWhite(mPikariBlack, mPikariBlack);
        } else {
            static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('pika00')))
                ->setBlackWhite(g_MsgObject_HIO_c.mPikariPikaR1, g_MsgObject_HIO_c.mPikariPikaR0);
        }

        mpPikariScreen->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
    }
}

void dMeter2Draw_c::drawPikariHakusha(f32 i_posX, f32 i_posY, f32 i_frame, f32 i_scale,
                                      JUtility::TColor i_moyaBlack, JUtility::TColor i_moyaWhite,
                                      JUtility::TColor i_moyabsBlack,
                                      JUtility::TColor i_moyabsWhite) {
    dMeter2Info_getWide2DPosX(&i_posX);

    playPikariBckAnimation(i_frame);
    playPikariBpkAnimation(i_frame);

    mpPikariParent->getPanePtr()->translate(i_posX, i_posY);
    mpPikariParent->scale(i_scale * mpPikariParent->getScaleX(),
                          i_scale * mpPikariParent->getScaleY());

    static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('moya00')))
        ->setBlackWhite(i_moyaBlack, i_moyaWhite);
    static_cast<J2DPicture*>(mpPikariScreen->search(MULTI_CHAR('moyabs')))
        ->setBlackWhite(i_moyabsBlack, i_moyabsWhite);

    mpPikariScreen->draw(0.0f, 0.0f, dComIfGp_getCurrentGrafPort());
}

void dMeter2Draw_c::changeTextureLife(int i_no, bool param_1, u8 i_quarterNum) {
    if (param_1) {
        if (i_quarterNum == 0xFF) {
            mpLifeTexture[i_no][0]->show();
            mpLifeTexture[i_no][1]->show();
        } else {
            mpLifeTexture[i_no][0]->hide();
            mpLifeTexture[i_no][1]->hide();

            static u64 const tag_bigh[] = {MULTI_CHAR('bigh_00'), MULTI_CHAR('bigh_01'), MULTI_CHAR('bigh_02'), MULTI_CHAR('bigh_03')};

            for (int i = 0; i < 4; i++) {
                if (i == i_quarterNum) {
                    mpScreen->search(tag_bigh[i])->show();
                } else {
                    mpScreen->search(tag_bigh[i])->hide();
                }
            }

            static u64 const tag_du[] = {MULTI_CHAR('heart_ln'), MULTI_CHAR('heart_un')};

            mpBigHeart->translate(mpLifeParts[i_no]->getTranslateX() +
                                      (mpScreen->search(tag_du[i_no / 10])->getTranslateX() -
                                       mpScreen->search(tag_du[0])->getTranslateX()),
                                  mpScreen->search(tag_du[i_no / 10])->getTranslateY() +
                                      mpLifeParts[i_no]->getTranslateY());
        }
    } else {
        mpLifeTexture[i_no][0]->hide();
        mpLifeTexture[i_no][1]->hide();
    }
}

void dMeter2Draw_c::drawLife(s16 i_maxLife, s16 i_life, f32 i_posX, f32 i_posY) {
    s16 max_heart_cnt = i_maxLife / 5;
    s16 heart_cnt = i_life / 4;
    s16 heart_quarters = i_life % 4;
    if (i_life == max_heart_cnt * 4) {
        heart_quarters = 0;
    }

    if (heart_quarters == 0) {
        heart_cnt--;
    }

    if (i_life == 0) {
        mpBigHeart->hide();
    } else {
        mpBigHeart->show();
    }

    for (int i = 0; i < 20; i++) {
        if (i < max_heart_cnt) {
            mpLifeParts[i]->show();

            if (i == heart_cnt) {
                changeTextureLife(i, true, heart_quarters);
            } else if (i < heart_cnt) {
                changeTextureLife(i, true, 0xFF);
            } else {
                changeTextureLife(i, false, 0xFF);
            }
        } else {
            mpLifeParts[i]->hide();
            changeTextureLife(i, false, 0xFF);
        }
    }

    mpLifeParent->scale(g_drawHIO.mLifeParentScale, g_drawHIO.mLifeParentScale);

    for (int i = 0; i < 20; i++) {
        mpHeartMark[i]->scale(g_drawHIO.mHeartMarkScale, g_drawHIO.mHeartMarkScale);
    }

    for (int i = 0; i < 20; i++) {
        mpBigHeart->scale(g_drawHIO.mBigHeartScale, g_drawHIO.mBigHeartScale);
    }

    mpLifeParent->paneTrans(i_posX, i_posY);

    // HD: the hearts can have another color
    JUtility::TColor color;
    if (dComIfGp_isHeartColorChange()) {
        color.set(0, 25, 231, 0);
    } else {
        color.set(231, 25, 0, 0);
    }

    for (int i = 0; i < 20; i++) {
        static_cast<J2DPicture*>(mpLifeTexture[i][1]->getPanePtr())->setBlack(color);
    }

    static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('bigh_00')))->setBlack(color);
    static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('bigh_01')))->setBlack(color);
    static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('bigh_02')))->setBlack(color);
    static_cast<J2DPicture*>(mpScreen->search(MULTI_CHAR('bigh_03')))->setBlack(color);
}

void dMeter2Draw_c::setAlphaLifeChange(bool param_0) {
    bool var_r31 = false;
    bool var_r30 = false;
    bool var_r29 = false;
    bool var_r28 = false;

    if (mLifeParentAlpha != mpLifeParent->getAlphaRate() || param_0) {
        mLifeParentAlpha = mpLifeParent->getAlphaRate();
        var_r31 = true;
    }

    if (mLifeParentHeartAlpha != g_drawHIO.mLifeParentHeartAlpha || param_0) {
        mLifeParentHeartAlpha = g_drawHIO.mLifeParentHeartAlpha;
        var_r30 = true;
    }

    if (mHeartAlpha != g_drawHIO.mHeartAlpha || param_0) {
        mHeartAlpha = g_drawHIO.mHeartAlpha;
        var_r30 = true;
    }

    if (mHeartBaseAlpha != g_drawHIO.mHeartBaseAlpha || param_0) {
        mHeartBaseAlpha = g_drawHIO.mHeartBaseAlpha;
        var_r29 = true;
    }

    if (mBigHeartAlpha != g_drawHIO.mBigHeartAlpha || param_0) {
        mBigHeartAlpha = g_drawHIO.mBigHeartAlpha;
        var_r28 = true;
    }

    if (var_r31 || var_r30 || param_0) {
        for (int i = 0; i < 20; i++) {
            mpHeartMark[i]->setAlphaRate((mHeartAlpha * mLifeParentHeartAlpha) * mLifeParentAlpha);
        }
    }

    if (var_r31 || var_r29 || param_0) {
        for (int i = 0; i < 20; i++) {
            mpHeartBase[i]->setAlphaRate(mHeartBaseAlpha * mLifeParentAlpha);
        }
    }

    if (var_r31 || var_r28 || param_0) {
        mpBigHeart->setAlphaRate(mBigHeartAlpha * mLifeParentAlpha);
    }
}

void dMeter2Draw_c::setAlphaLifeAnimeMin() {
    if (mpLifeParent->getAlphaRate() != 0.0f) {
        mpLifeParent->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMin(mpLifeParent, 5);
    }
}

void dMeter2Draw_c::setAlphaLifeAnimeMax() {
    if (mpLifeParent->getAlphaRate() != g_drawHIO.mParentAlpha) {
        mpLifeParent->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMax(mpLifeParent, 5);
    }
}

void dMeter2Draw_c::drawKanteraScreen(u8 i_meterType) {
    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();

    mpMagicParent->setAlphaRate(mMeterAlphaRate[i_meterType]);

    if (i_meterType == 0) {
        JUtility::TColor black = mpMagicMeter->getInitBlack();
        black.a = 255;

        mpMagicMeter->setBlackWhite(black, mpMagicMeter->getInitWhite());
        setAlphaMagicChange(true);
    } else if (i_meterType == 1) {
        mpMagicMeter->setBlackWhite(JUtility::TColor(255, 255, 140, 255),
                                    JUtility::TColor(230, 170, 0, 255));
        setAlphaKanteraChange(true);
    } else if (i_meterType == 2) {
        f32 oxygen_percent = (f32)dComIfGp_getOxygen() / (f32)dComIfGp_getMaxOxygen();

        if (oxygen_percent <= 0.25f) {
            mpMagicMeter->setBlackWhite(JUtility::TColor(255, 100, 100, 255),
                                        JUtility::TColor(255, 10, 10, 255));
            playOxygenBpkAnimation(mpOxygenBpk[0]);

            if (mMeterAlphaRate[i_meterType] > 0.0f) {
                Z2GetAudioMgr()->seStartLevel(Z2SE_SWIM_TIMER_BLINK_2, NULL, 0, 0, 1.0f, 1.0f,
                                              -1.0f, -1.0f, 0);
            }
        } else if (oxygen_percent <= 0.5f) {
            mpMagicMeter->setBlackWhite(JUtility::TColor(200, 200, 255, 255),
                                        JUtility::TColor(80, 180, 255, 255));
            playOxygenBpkAnimation(mpOxygenBpk[1]);

            if (mMeterAlphaRate[i_meterType] > 0.0f) {
                Z2GetAudioMgr()->seStartLevel(Z2SE_SWIM_TIMER_BLINK_1, NULL, 0, 0, 1.0f, 1.0f,
                                              -1.0f, -1.0f, 0);
            }
        } else {
            mpMagicMeter->setBlackWhite(JUtility::TColor(200, 200, 255, 255),
                                        JUtility::TColor(80, 180, 255, 255));
        }

        setAlphaOxygenChange(true);
    }

    mpMagicMeter->resize(mMeterSizeX[i_meterType], mMeterSizeY[i_meterType]);
    mpMagicFrameR->move(mMeterFramePosX[i_meterType], mMeterFramePosY[i_meterType]);
    mpMagicBase->resize(mMeterBaseSizeX[i_meterType], mMeterBaseSizeY[i_meterType]);
    mpMagicParent->scale(mMeterScaleX[i_meterType], mMeterScaleY[i_meterType]);
    mpMagicParent->paneTrans(mMeterPosX[i_meterType], mMeterPosY[i_meterType]);
    mpKanteraScreen->draw(0.0f, 0.0f, graf_ctx);
}

void dMeter2Draw_c::drawMagic(s16 i_max, s16 i_magic, f32 i_posX, f32 i_posY) {
    f32 temp_f30 = mpMagicFrameL->getInitPosX();
    f32 temp_f31 = mpMagicFrameR->getInitPosX() - temp_f30;

    mMeterSizeX[0] = i_magic * mpMagicMeter->getInitSizeX() / 32;
    mMeterSizeY[0] = mpMagicMeter->getInitSizeY();

    mMeterFramePosX[0] = (temp_f31 * (f32)i_max / 32) + mpMagicFrameL->getInitPosX();
    mMeterFramePosY[0] = mpMagicFrameL->getInitPosY();

    mMeterBaseSizeX[0] = (f32)i_max * mpMagicBase->getInitSizeX() / 32;
    mMeterBaseSizeY[0] = mpMagicBase->getInitSizeY();

    mMeterScaleX[0] = g_drawHIO.mMagicMeterScale;
    mMeterScaleY[0] = g_drawHIO.mMagicMeterScale;

    mMeterPosX[0] = i_posX;
    mMeterPosY[0] = i_posY;
}

void dMeter2Draw_c::setAlphaMagicChange(bool i_forceSet) {
    bool meter_parent_alpha_set = false;
    bool meter_alpha_set = false;
    bool meter_frame_alpha_set = false;

    if (field_0x8c8 != mpMagicParent->getAlphaRate() || i_forceSet) {
        field_0x8c8 = mpMagicParent->getAlphaRate();
        meter_parent_alpha_set = true;
    }

    if (mMagicMeterAlpha != g_drawHIO.mMagicMeterAlpha || i_forceSet) {
        mMagicMeterAlpha = g_drawHIO.mMagicMeterAlpha;
        meter_alpha_set = true;
    }

    if (mMagicMeterFrameAlpha != g_drawHIO.mMagicMeterFrameAlpha || i_forceSet) {
        mMagicMeterFrameAlpha = g_drawHIO.mMagicMeterFrameAlpha;
        meter_frame_alpha_set = true;
    }

    if (meter_parent_alpha_set || meter_alpha_set || i_forceSet) {
        mpMagicMeter->setAlphaRate(mMagicMeterAlpha * field_0x8c8);
    }

    if (meter_parent_alpha_set || meter_frame_alpha_set || i_forceSet) {
        mpMagicFrameL->setAlphaRate(mMagicMeterFrameAlpha * field_0x8c8);
        mpMagicFrameR->setAlphaRate(mMagicMeterFrameAlpha * field_0x8c8);
    }
}

// Fake function to fix float literal order
static f32 dummyLiteralOrder() {
    return 5.0f;
}

void dMeter2Draw_c::drawKantera(s32 i_max, s32 i_oil, f32 i_posX, f32 i_posY) {
    f32 var_f6 = mpMagicFrameR->getInitPosX() - mpMagicFrameL->getInitPosX();
    f32 var_f7 = 0.0f;
    f32 var_f4 = 0.0f;

    if (dComIfGs_getMaxOil() != 0) {
        var_f7 = (f32)i_oil / (f32)dComIfGs_getMaxOil();
        var_f4 = (f32)i_max / (f32)dComIfGs_getMaxOil();
    }

    mMeterSizeX[1] = var_f7 * mpMagicMeter->getInitSizeX();
    mMeterSizeY[1] = mpMagicMeter->getInitSizeY();
    mMeterFramePosX[1] = (var_f6 * var_f4) + mpMagicFrameL->getInitPosX();
    mMeterFramePosY[1] = mpMagicFrameL->getInitPosY();
    mMeterBaseSizeX[1] = var_f4 * mpMagicBase->getInitSizeX();
    mMeterBaseSizeY[1] = mpMagicBase->getInitSizeY();
    mMeterScaleX[1] = g_drawHIO.mLanternMeterScale;
    mMeterScaleY[1] = g_drawHIO.mLanternMeterScale;
    mMeterPosX[1] = i_posX;
    mMeterPosY[1] = i_posY;
}

void dMeter2Draw_c::setAlphaKanteraChange(bool i_forceSet) {
    bool meter_parent_alpha_set = false;
    bool meter_alpha_set = false;
    bool meter_frame_alpha_set = false;

    if (field_0x8d4 != mpMagicParent->getAlphaRate() || i_forceSet) {
        field_0x8d4 = mpMagicParent->getAlphaRate();
        meter_parent_alpha_set = true;
    }

    if (mLanternMeterAlpha != g_drawHIO.mLanternMeterAlpha || i_forceSet) {
        mLanternMeterAlpha = g_drawHIO.mLanternMeterAlpha;
        meter_alpha_set = true;
    }

    if (mLanternMeterFrameAlpha != g_drawHIO.mLanternMeterFrameAlpha || i_forceSet) {
        mLanternMeterFrameAlpha = g_drawHIO.mLanternMeterFrameAlpha;
        meter_frame_alpha_set = true;
    }

    if (meter_parent_alpha_set || meter_alpha_set || i_forceSet) {
        mpMagicMeter->setAlphaRate(mLanternMeterAlpha * field_0x8d4);
    }

    if (meter_parent_alpha_set || meter_frame_alpha_set || i_forceSet) {
        mpMagicFrameL->setAlphaRate(mLanternMeterFrameAlpha * field_0x8d4);
        mpMagicFrameR->setAlphaRate(mLanternMeterFrameAlpha * field_0x8d4);
    }
}

void dMeter2Draw_c::setAlphaKanteraAnimeMin() {
    if (field_0x85e[1] <= 0) {
        mMeterAlphaRate[1] = 0.0f;
    } else {
        field_0x85e[1]--;
        if (field_0x85e[1] < 0) {
            field_0x85e[1] = 0;
        }

        mMeterAlphaRate[1] = (field_0x85e[1] / 5.0f) * g_drawHIO.mParentAlpha;
    }
}

void dMeter2Draw_c::setAlphaKanteraAnimeMax() {
    if (field_0x85e[1] >= 5) {
        mMeterAlphaRate[1] = g_drawHIO.mParentAlpha;
    } else {
        field_0x85e[1]++;
        if (field_0x85e[1] > 5) {
            field_0x85e[1] = 5;
        }

        mMeterAlphaRate[1] = (field_0x85e[1] / 5.0f) * g_drawHIO.mParentAlpha;
    }
}

void dMeter2Draw_c::drawOxygen(s32 i_max, s32 i_oxygen, f32 i_posX, f32 i_posY) {
    f32 var_f6 = mpMagicFrameR->getInitPosX() - mpMagicFrameL->getInitPosX();
    f32 var_f7 = 0.0f;
    f32 var_f4 = 0.0f;

    if (dComIfGp_getMaxOxygen() > 0) {
        var_f7 = (f32)i_oxygen / (f32)dComIfGp_getMaxOxygen();
        var_f4 = (f32)i_max / (f32)dComIfGp_getMaxOxygen();
    }

    mMeterSizeX[2] = var_f7 * mpMagicMeter->getInitSizeX();
    mMeterSizeY[2] = mpMagicMeter->getInitSizeY();
    mMeterFramePosX[2] = (var_f6 * var_f4) + mpMagicFrameL->getInitPosX();
    mMeterFramePosY[2] = mpMagicFrameL->getInitPosY();
    mMeterBaseSizeX[2] = var_f4 * mpMagicBase->getInitSizeX();
    mMeterBaseSizeY[2] = mpMagicBase->getInitSizeY();
    mMeterScaleX[2] = g_drawHIO.mOxygenMeterScale;
    mMeterScaleY[2] = g_drawHIO.mOxygenMeterScale;
    mMeterPosX[2] = i_posX;
    mMeterPosY[2] = i_posY;
}

void dMeter2Draw_c::setAlphaOxygenChange(bool i_forceSet) {
    bool meter_parent_alpha_set = false;
    bool meter_alpha_set = false;
    bool meter_frame_alpha_set = false;

    if (field_0x8e0 != mpMagicParent->getAlphaRate() || i_forceSet) {
        field_0x8e0 = mpMagicParent->getAlphaRate();
        meter_parent_alpha_set = true;
    }

    if (mOxygenMeterAlpha != g_drawHIO.mOxygenMeterAlpha || i_forceSet) {
        mOxygenMeterAlpha = g_drawHIO.mOxygenMeterAlpha;
        meter_alpha_set = true;
    }

    if (mOxygenMeterFrameAlpha != g_drawHIO.mOxygenMeterFrameAlpha || i_forceSet) {
        mOxygenMeterFrameAlpha = g_drawHIO.mOxygenMeterFrameAlpha;
        meter_frame_alpha_set = true;
    }

    if (meter_parent_alpha_set || meter_alpha_set || i_forceSet) {
        mpMagicMeter->setAlphaRate(mOxygenMeterAlpha * field_0x8e0);
    }

    if (meter_parent_alpha_set || meter_frame_alpha_set || i_forceSet) {
        mpMagicFrameL->setAlphaRate(mOxygenMeterFrameAlpha * field_0x8e0);
        mpMagicFrameR->setAlphaRate(mOxygenMeterFrameAlpha * field_0x8e0);
    }
}

void dMeter2Draw_c::setAlphaOxygenAnimeMin() {
    if (field_0x85e[2] <= 0) {
        mMeterAlphaRate[2] = 0.0f;
    } else {
        field_0x85e[2]--;
        if (field_0x85e[2] < 0) {
            field_0x85e[2] = 0;
        }

        mMeterAlphaRate[2] = (field_0x85e[2] / 5.0f) * g_drawHIO.mParentAlpha;
    }
}

void dMeter2Draw_c::setAlphaOxygenAnimeMax() {
    if (field_0x85e[2] >= 5) {
        mMeterAlphaRate[2] = g_drawHIO.mParentAlpha;
    } else {
        field_0x85e[2]++;
        if (field_0x85e[2] > 5) {
            field_0x85e[2] = 5;
        }

        mMeterAlphaRate[2] = (field_0x85e[2] / 5.0f) * g_drawHIO.mParentAlpha;
    }
}

void dMeter2Draw_c::drawLightDrop(u8 i_num, u8 i_needNum, f32 i_posX, f32 i_posY, f32 i_vesselScale,
                                  f32 param_5, u8 param_6) {
    for (int i = 0; i < 12; i++) {
        if (mpSIParts[i][0] != NULL) {
            mpSIParts[i][0]->scale(g_drawHIO.mLightDrop.mDropScale,
                                   g_drawHIO.mLightDrop.mDropScale);
        } else {
            mpSIParts[i][1]->scale(g_drawHIO.mLightDrop.mDropScale,
                                   g_drawHIO.mLightDrop.mDropScale);
            mpSIParts[i][2]->scale(g_drawHIO.mLightDrop.mDropScale,
                                   g_drawHIO.mLightDrop.mDropScale);
        }

        if (i < i_num) {
            static_cast<J2DPicture*>(mpSIParts[i][1]->getPanePtr())
                ->setBlackWhite(g_drawHIO.mLightDrop.mDropOnColorBlack,
                                g_drawHIO.mLightDrop.mDropOnColorWhite);
            mpSIParts[i][1]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 1.0f);
            mpSIParts[i][2]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 1.0f);
        } else {
            static_cast<J2DPicture*>(mpSIParts[i][1]->getPanePtr())
                ->setBlackWhite(g_drawHIO.mLightDrop.mDropOffColorBlack,
                                g_drawHIO.mLightDrop.mDropOffColorWhite);
            mpSIParts[i][1]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 0.3f);
            mpSIParts[i][2]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 0.3f);
        }
    }

    if (param_6 == 1) {
        field_0x87e = param_6;
        mLightDropPikariTimer = -1;

        if (mLightDropPikari[i_num - 1] == 0.0f) {
            mLightDropPikari[i_num - 1] = 18.0f;
        }
    }

    if (param_6 == 2) {
        field_0x87e = param_6;
        mLightDropPikariTimer = 0;

        if (mLightDropPikari[0] == 0.0f) {
            mLightDropPikari[0] = 18.0f;
        }
    }

    field_0x818 = param_5;
    mLightDropVesselScale = i_vesselScale;
    mpLightDropParent->scale(mLightDropVesselScale * field_0x814,
                             mLightDropVesselScale * field_0x814);
    mpLightDropParent->paneTrans(i_posX, i_posY);
}

void dMeter2Draw_c::setAlphaLightDropChange(bool unused) {}

f32 dMeter2Draw_c::getNowLightDropRateCalc() {
    f32 drop_num = dComIfGs_getLightDropNum(dComIfGp_getStartStageDarkArea());
    f32 need_drop_num = dComIfGp_getNeedLightDropNum();
    f32 rate;

    if (need_drop_num <= 0) {
        rate = 0.0f;
    } else if (drop_num >= need_drop_num) {
        rate = 1.0f;
    } else {
        rate = drop_num / need_drop_num;
    }

    return rate;
}

void dMeter2Draw_c::setAlphaLightDropAnimeMin() {
    if (mpLightDropParent->getAlphaRate() != 0.0f) {
        mpLightDropParent->setAlphaRate(g_drawHIO.mParentAlpha * field_0x818);
        setAlphaAnimeMin(mpLightDropParent, 5);

        for (int i = 0; i < 2; i++) {
            mpSIParent[i]->setAlphaRate(g_drawHIO.mLightDrop.mVesselAlpha[i + 2] *
                                        mpLightDropParent->getAlphaRate());
        }

        for (int i = 0; i < 12; i++) {
            if (i < dComIfGs_getLightDropNum(dComIfGp_getStartStageDarkArea())) {
                mpSIParts[i][1]->setAlphaRate(mpSIParent[1]->getAlphaRate());
                mpSIParts[i][2]->setAlphaRate(mpSIParent[1]->getAlphaRate());
            } else {
                mpSIParts[i][1]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 0.3f);
                mpSIParts[i][2]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 0.3f);
            }
        }
    }
}

void dMeter2Draw_c::setAlphaLightDropAnimeMax() {
    f32 temp_f31 = g_drawHIO.mParentAlpha * field_0x818;

    if (dMeter2Info_getLightDropGetFlag(dComIfGp_getStartStageDarkArea()) > 1 &&
        dMeter2Info_getLightDropGetFlag(dComIfGp_getStartStageDarkArea()) != 0xFF)
    {
        if (mpLightDropParent->getAlphaTimer() == 0) {
            Z2GetAudioMgr()->seStart(Z2SE_SY_LIGHT_POT_EQUIP, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f,
                                     0);
        }

        if (temp_f31 != mpLightDropParent->getAlphaRate()) {
            mpLightDropParent->setAlphaRate(temp_f31);
            setAlphaAnimeMax(mpLightDropParent, g_drawHIO.mLightDrop.mDropGetScaleAnimFrameNum);

            for (int i = 0; i < 2; i++) {
                mpSIParent[i]->setAlphaRate(g_drawHIO.mLightDrop.mVesselAlpha[i + 2] *
                                            mpLightDropParent->getAlphaRate());
            }
        }

        if (g_drawHIO.mLightDrop.mDropGetScaleAnimFrameNum > 1) {
            field_0x814 = 1.0f + (((g_drawHIO.mLightDrop.mDropGetScale - 1.0f) *
                                   ((f32)g_drawHIO.mLightDrop.mDropGetScaleAnimFrameNum -
                                    (f32)mpLightDropParent->getAlphaTimer())) /
                                  ((f32)g_drawHIO.mLightDrop.mDropGetScaleAnimFrameNum - 1.0f));
        } else {
            field_0x814 = 1.0f;
        }

        mpLightDropParent->scale(mLightDropVesselScale * field_0x814,
                                 mLightDropVesselScale * field_0x814);

        if (g_drawHIO.mLightDrop.mDropGetScaleAnimFrameNum == mpLightDropParent->getAlphaTimer()) {
            dMeter2Info_setLightDropGetFlag(dComIfGp_getStartStageDarkArea(), 0xFF);
        }
    } else if (temp_f31 != mpLightDropParent->getAlphaRate()) {
        mpLightDropParent->setAlphaRate(temp_f31);
        setAlphaAnimeMax(mpLightDropParent, 5);

        for (int i = 0; i < 2; i++) {
            mpSIParent[i]->setAlphaRate(g_drawHIO.mLightDrop.mVesselAlpha[i + 2] *
                                        mpLightDropParent->getAlphaRate());
        }
    } else {
        for (int i = 0; i < 2; i++) {
            if (field_0x984[i] != g_drawHIO.mLightDrop.mVesselAlpha[i + 2]) {
                field_0x984[i] = g_drawHIO.mLightDrop.mVesselAlpha[i + 2];
                mpSIParent[i]->setAlphaRate(g_drawHIO.mLightDrop.mVesselAlpha[i + 2] *
                                            mpLightDropParent->getAlphaRate());
            }
        }
    }

    for (int i = 0; i < 12; i++) {
        if (i < dComIfGs_getLightDropNum(dComIfGp_getStartStageDarkArea())) {
            mpSIParts[i][1]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 1.0f);
            mpSIParts[i][2]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 1.0f);
        } else {
            mpSIParts[i][1]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 0.3f);
            mpSIParts[i][2]->setAlphaRate(mpSIParent[1]->getAlphaRate() * 0.3f);
        }
    }
}

void dMeter2Draw_c::drawRupee(s16 i_rupeeNum) {
    // digits are descending order (3, 2, 1, 0)
    int digit_3 = i_rupeeNum / 1000;
    int num = i_rupeeNum % 1000;
    f32 icon_offset = 0.0f;

    // HD: the fourth digit depends on the wallet; without it the icon moves closer
    if (dComIfGs_getWalletSize() == 0) {
        mpRupeeTexture[3][0]->hide();
        mpRupeeTexture[3][1]->hide();
        icon_offset = 10.0f;
    } else {
        mpRupeeTexture[3][0]->show();
        mpRupeeTexture[3][1]->show();

        ResTIMG* timg = getNumberTexture(digit_3);
        static_cast<J2DPicture*>(mpRupeeTexture[3][0]->getPanePtr())->changeTexture(timg, 0);
        static_cast<J2DPicture*>(mpRupeeTexture[3][1]->getPanePtr())->changeTexture(timg, 0);
    }
    for (int i = 0; i < 2; i++) {
        mpRupeeIcon[i]->getPanePtr()->translate(mpRupeeIcon[i]->getInitTransX() + icon_offset,
                                                mpRupeeIcon[i]->getInitTransY());
    }

    int digit_2 = num / 100;
    num %= 100;

    ResTIMG* timg = getNumberTexture(digit_2);
    static_cast<J2DPicture*>(mpRupeeTexture[2][0]->getPanePtr())->changeTexture(timg, 0);
    static_cast<J2DPicture*>(mpRupeeTexture[2][1]->getPanePtr())->changeTexture(timg, 0);

    int digit_1 = num / 10;
    num %= 10;

    timg = getNumberTexture(digit_1);
    static_cast<J2DPicture*>(mpRupeeTexture[1][0]->getPanePtr())->changeTexture(timg, 0);
    static_cast<J2DPicture*>(mpRupeeTexture[1][1]->getPanePtr())->changeTexture(timg, 0);

    timg = getNumberTexture(num);
    static_cast<J2DPicture*>(mpRupeeTexture[0][0]->getPanePtr())->changeTexture(timg, 0);
    static_cast<J2DPicture*>(mpRupeeTexture[0][1]->getPanePtr())->changeTexture(timg, 0);

    mpRupeeKeyParent->scale(g_drawHIO.mRupeeKeyScale * field_0x834,
                            g_drawHIO.mRupeeKeyScale * field_0x834);
    mpRupeeKeyParent->paneTrans(g_drawHIO.mRupeeKeyPosX, g_drawHIO.mRupeeKeyPosY);

    mpRupeeParent[0]->scale(g_drawHIO.mRupeeScale, g_drawHIO.mRupeeScale);
    mpRupeeParent[0]->paneTrans(g_drawHIO.mRupeePosX, g_drawHIO.mRupeePosY);

    mpRupeeParent[1]->scale(g_drawHIO.mRupeeFramePosY, g_drawHIO.mRupeeFramePosY);
    mpRupeeParent[1]->paneTrans(g_drawHIO.mRupeeFrameScale, g_drawHIO.mRupeeFramePosX);

    mpRupeeParent[2]->scale(g_drawHIO.mRupeeFramePosY, g_drawHIO.mRupeeFramePosY);
    mpRupeeParent[2]->paneTrans(g_drawHIO.mRupeeFrameScale, g_drawHIO.mRupeeFramePosX);

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 2; j++) {
            mpRupeeTexture[i][j]->scale(g_drawHIO.mRupeeCountScale, g_drawHIO.mRupeeCountScale);
            mpRupeeTexture[i][j]->paneTrans(g_drawHIO.mRupeeCountPosX, g_drawHIO.mRupeeCountPosY);
        }
    }
}

void dMeter2Draw_c::setAlphaRupeeChange(bool param_0) {
    bool set_parent = false;
    bool set_rupeekey = false;
    bool set_rupee = false;
    bool set_rupeeframe = false;
    bool set_rupeecount = false;

    if (field_0x8f0 != g_drawHIO.mParentAlpha || param_0) {
        field_0x8f0 = g_drawHIO.mParentAlpha;
        set_parent = true;
    }

    if (field_0x8f4 != g_drawHIO.mRupeeKeyAlpha || param_0) {
        field_0x8f4 = g_drawHIO.mRupeeKeyAlpha;
        set_rupeekey = true;
    }

    if (mRupeeAlpha != g_drawHIO.mRupeeAlpha || param_0) {
        mRupeeAlpha = g_drawHIO.mRupeeAlpha;
        set_rupee = true;
    }

    if (mRupeeFrameAlpha != g_drawHIO.mRupeeFrameAlpha || param_0) {
        mRupeeFrameAlpha = g_drawHIO.mRupeeFrameAlpha;
        set_rupeeframe = true;
    }

    if (mRupeeCountAlpha != g_drawHIO.mRupeeCountAlpha || param_0) {
        mRupeeCountAlpha = g_drawHIO.mRupeeCountAlpha;
        set_rupeecount = true;
    }

    if (set_parent || set_rupeekey || param_0) {
        mpRupeeKeyParent->setAlphaRate(field_0x8f0 * field_0x8f4);
    }

    if (set_parent || set_rupeekey || set_rupee || param_0) {
        mpRupeeParent[0]->setAlphaRate(field_0x8f4 * (mRupeeAlpha * field_0x8f0));
    }

    if (set_parent || set_rupeekey || set_rupeeframe || param_0) {
        mpRupeeParent[1]->setAlphaRate(field_0x8f4 * (mRupeeFrameAlpha * field_0x8f0));
        mpRupeeParent[2]->setAlphaRate(field_0x8f4 * (mRupeeFrameAlpha * field_0x8f0));
    }

    if (set_parent || set_rupeekey || set_rupeecount || param_0) {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 2; j++) {
                mpRupeeTexture[i][j]->setAlphaRate(
                    field_0x8f4 * (field_0x8f0 * (mRupeeCountAlpha * mRupeeAlpha)));
            }
        }
    }
}

void dMeter2Draw_c::setAlphaRupeeAnimeMin() {
    f32 alphas[3];
    alphas[0] = g_drawHIO.mRupeeAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mRupeeKeyAlpha);
    alphas[1] = g_drawHIO.mRupeeFrameAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mRupeeKeyAlpha);
    alphas[2] = alphas[1];

    for (int i = 0; i < 3; i++) {
        if (mpRupeeParent[i]->getAlphaRate() != 0.0f) {
            mpRupeeParent[i]->setAlphaRate(alphas[i]);
            setAlphaAnimeMin(mpRupeeParent[i], 5);
        }
    }
}

void dMeter2Draw_c::setAlphaRupeeAnimeMax() {
    f32 alphas[3];
    alphas[0] = g_drawHIO.mRupeeAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mRupeeKeyAlpha);
    alphas[1] = g_drawHIO.mRupeeFrameAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mRupeeKeyAlpha);
    alphas[2] = alphas[1];

    for (int i = 0; i < 3; i++) {
        if (mpRupeeParent[i]->getAlphaRate() != alphas[i]) {
            mpRupeeParent[i]->setAlphaRate(alphas[i]);
            setAlphaAnimeMax(mpRupeeParent[i], 5);
        }
    }
}

void dMeter2Draw_c::drawKey(s16 i_keyNum) {
    if (i_keyNum > 5) {
        i_keyNum = 5;
    }

    for (int i = 0; i < 5; i++) {
        if (i < i_keyNum) {
            if (mpKeyTexture[i]->isVisible() == false) {
                mpKeyTexture[i]->show();
            }
        } else {
            if (mpKeyTexture[i]->isVisible() == true) {
                mpKeyTexture[i]->hide();
            }
        }
    }

    mpKeyParent->scale(g_drawHIO.mKeyScale, g_drawHIO.mKeyScale);
    mpKeyParent->paneTrans(g_drawHIO.mKeyPosX, g_drawHIO.mKeyPosY);
}

void dMeter2Draw_c::setAlphaKeyChange(bool param_0) {
    bool set_parent = false;
    bool set_rupeekey = false;
    bool set_key = false;
    bool set_keynum = false;

    if (field_0x904 != g_drawHIO.mParentAlpha || param_0) {
        field_0x904 = g_drawHIO.mParentAlpha;
        set_parent = true;
    }

    if (field_0x908 != g_drawHIO.mRupeeKeyAlpha || param_0) {
        field_0x908 = g_drawHIO.mRupeeKeyAlpha;
        set_rupeekey = true;
    }

    if (mKeyAlpha != g_drawHIO.mKeyAlpha || param_0) {
        mKeyAlpha = g_drawHIO.mKeyAlpha;
        set_key = true;
    }

    if (mKeyNumAlpha != g_drawHIO.mKeyNumAlpha || param_0) {
        mKeyNumAlpha = g_drawHIO.mKeyNumAlpha;
        set_keynum = true;
    }

    if (set_parent || set_rupeekey || set_key || param_0) {
        mpKeyParent->setAlphaRate(field_0x904 * (mKeyAlpha * field_0x908));
    }

    if (set_parent || set_rupeekey || set_keynum || param_0) {
        for (int i = 0; i < 5; i++) {
            mpKeyTexture[i]->setAlphaRate(field_0x904 * (field_0x908 * (mKeyNumAlpha * mKeyAlpha)));
        }
    }
}

void dMeter2Draw_c::setAlphaKeyAnimeMin() {
    f32 alpha = g_drawHIO.mKeyAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mRupeeKeyAlpha);

    if (mpKeyParent->getAlphaRate() != 0.0f) {
        mpKeyParent->setAlphaRate(alpha);
        setAlphaAnimeMin(mpKeyParent, 5);
    }
}

void dMeter2Draw_c::setAlphaKeyAnimeMax() {
    f32 alpha = g_drawHIO.mKeyAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mRupeeKeyAlpha);

    if (mpKeyParent->getAlphaRate() != alpha) {
        mpKeyParent->setAlphaRate(alpha);
        setAlphaAnimeMax(mpKeyParent, 5);
    }
}

void dMeter2Draw_c::drawButtonA(u8 i_action, f32 i_posX, f32 i_posY, f32 i_textPosX, f32 i_textPosY,
                                f32 i_scale, bool param_6, bool param_7) {
    char* mp_string = getActionString(i_action, 1, &mEmphasisA);
    f32 var_f31 = g_drawHIO.mButtonAScale;
    f32 var_f30 = g_drawHIO.mButtonATextScale;

    if (isBButtonShow(false)) {
        var_f31 = g_drawHIO.mButtonATalkScale[0];
        var_f30 = g_drawHIO.mButtonATalkScale[1];
    } else if (param_7) {
        var_f31 = g_drawHIO.mButtonATalkAScale;
        var_f30 = g_drawHIO.mButtonATextTalkAScale;
    }

    if (dComIfGp_isDoSetFlag(2) || dComIfGp_isDoSetFlag(4)) {
        mEmphasisA = 7;
    }

    if (param_6) {
        if (i_action == 0x25) {
            if (mButtonAPikari == 0.0f) {
                mButtonAPikari = 18.0f - g_drawHIO.mButtonAPikariAnimSpeed;
            }
            field_0x877 = 1;
        } else {
            if (i_action != 0) {
                mButtonAPikari = 18.0f - g_drawHIO.mButtonAPikariAnimSpeed;
            }
            field_0x877 = 0;
        }
    }

    // HD: the text has a second pane for the time that somebody talks
    if (*mp_string != 0 && ((dComIfGp_getDoStatus() != dComIfGp_getAStatus() &&
                             dComIfGp_getDoStatus() != dComIfGp_getAStatusForce()) ||
                            !isEmphasisA()))
    {
        mpTextA->show();
        if (param_7 && isBButtonShow(false)) {
            mpTextA->hide();
            mpTextA2->show();
        } else {
            mpTextA->show();
            mpTextA2->hide();
        }
    } else {
        mpTextA->hide();
        mpTextA2->hide();
    }

    JUT_ASSERT(0, strlen(mp_string) < (64));

    for (int i = 0; i < mATextNum; i++) {
        J2DTextBox* text = static_cast<J2DTextBox*>(mpAText[i]->getPanePtr());
        strcpy(text->getStringPtr(), mp_string);

        // HD: a text wider than the button starts further to the left
        f32 offset = 53.0f - g_meter2_info.getStringLength(text, text->getStringPtr());
        text->field_0x110 = 0.0f;
        text->field_0x10c = offset >= 0.0f ? 0.0f : offset;
    }
    for (int i = 0; i < mA2TextNum; i++) {
        strcpy(static_cast<J2DTextBox*>(mpA2Text[i]->getPanePtr())->getStringPtr(), mp_string);
    }

    mpButtonA->scale(var_f31 * i_scale, var_f31 * i_scale);
    mpButtonA->paneTrans(i_posX, i_posY);
    mpTextA->scale(var_f30 * i_scale, var_f30 * i_scale);
    mpTextA->paneTrans(i_textPosX, i_textPosY);
    mpButtonAPane->scale(var_f31 * i_scale, var_f31 * i_scale);
    mpButtonAPane->paneTrans(i_posX, i_posY);
    mpTextA2->scale(var_f30 * i_scale, var_f30 * i_scale);
    mpTextA2->paneTrans(g_drawHIO.mButtonATextPosX + i_textPosX,
                        g_drawHIO.mButtonATextPosY + i_textPosY);
}

void dMeter2Draw_c::drawButtonB(u8 i_action, bool param_1, f32 i_posX, f32 i_posY, f32 i_textPosX,
                                f32 i_textPosY, f32 i_scale, bool param_7) {
    int var_r31 = 0;
    f32 var_f31 = g_drawHIO.mButtonBScale;
    f32 var_f30 = g_drawHIO.mButtonBFontScale;

    if (isBButtonShow(true)) {
        var_f31 = g_drawHIO.mButtonBTalkScale[0];
        var_f30 = g_drawHIO.mButtonBTalkScale[1];
    }

    field_0x7f0 = i_posX;
    field_0x7f4 = i_posY;

    char* mp_string = getActionString(i_action, 1, &mEmphasisB);

    if (dComIfGp_isASetFlag(2) || dComIfGp_isASetFlag(4)) {
        mEmphasisB = 7;
    }

    if (*mp_string != 0 && i_action != 0 && i_action != 0x2E &&
        ((dComIfGp_getDoStatus() == 0 ||
          (dComIfGp_getDoStatus() != dComIfGp_getAStatus() &&
           dComIfGp_getDoStatus() != dComIfGp_getAStatusForce())) ||
         !isEmphasisB()))
    {
        mpTextB->show();
    } else {
        mpTextB->hide();
    }

    if (param_7) {
        if (i_action == 0x10) {
            if (mButtonBPikari == 0.0f) {
                mButtonBPikari = 18.0f - g_drawHIO.mButtonBPikariAnimSpeed;
            }
            field_0x878 = 1;
        } else {
            if (i_action != 0 && mButtonBPikari == 0.0f) {
                mButtonBPikari = 18.0f - g_drawHIO.mButtonBPikariAnimSpeed;
            }
            field_0x878 = 0;
        }
    }

    JUT_ASSERT(0, strlen(mp_string) < (64));

    // HD: the attack icon of the wolf
    if (param_1 || i_action == 0x2A || i_action == 0x27) {
        mpWolfAttackPane[0]->hide();
        mpWolfAttackPane[1]->hide();
    } else {
        mpWolfAttackPane[0]->show();
        mpWolfAttackPane[1]->show();
    }

    for (int i = 0; i < mBTextNum; i++) {
        strcpy(static_cast<J2DTextBox*>(mpBText[i]->getPanePtr())->getStringPtr(), mp_string);
    }

    if (i_action == 0x26 || i_action == 0x2E) {
        mpScreen->search(MULTI_CHAR('item_3_n'))->show();
        var_r31 = 1;

        if (mButtonBItem != dComIfGs_getSelectEquipSword()) {
            mButtonBItem = dComIfGs_getSelectEquipSword();

            switch (dComIfGs_getSelectEquipSword()) {
            case dItemNo_WOOD_STICK_e:
            case dItemNo_SWORD_e:
            case dItemNo_MASTER_SWORD_e:
            case dItemNo_LIGHT_SWORD_e:
                changeTextureItemB(mButtonBItem);
                break;
            default:
                mpScreen->search(MULTI_CHAR('item_3_n'))->hide();
                var_r31 = 0;
            }
        }
    } else if (i_action == 0x4F || mAStatusForce == 0x4F) {
        mpScreen->search(MULTI_CHAR('item_3_n'))->show();
        mButtonBItem = dItemNo_LURE_ROD_e;
        changeTextureItemB(dItemNo_LURE_ROD_e);
        var_r31 = 2;
    } else {
        mpScreen->search(MULTI_CHAR('item_3_n'))->hide();
    }

    mpItemB->getPanePtr()->rotate(mpItemB->getSizeX() * 0.5f, mpItemB->getSizeY() * 0.5f, ROTATE_Z,
                                  g_drawHIO.mButtonBItemRotation[var_r31]);

    field_0x84c = var_f31 * i_scale;
    mpButtonB->scale(field_0x84c * field_0x850, field_0x84c * field_0x850);
    mpButtonB->paneTrans(g_drawHIO.mButtonBPosX + i_posX, g_drawHIO.mButtonBPosY + i_posY);

    field_0x844 = g_drawHIO.mButtonBItemScale[var_r31] * i_scale;
    mpItemB->scale(field_0x844 * field_0x850, field_0x844 * field_0x850);
    mpItemB->paneTrans(field_0x7e0 + (g_drawHIO.mButtonBItemPosX[var_r31] + i_posX),
                       field_0x7e4 + (g_drawHIO.mButtonBItemPosY[var_r31] + i_posY));

    field_0x848 = g_drawHIO.mItemBBaseScale[0] * i_scale;
    mpLightB->scale(field_0x848 * field_0x850, field_0x848 * field_0x850);
    mpLightB->paneTrans(g_drawHIO.mItemBBasePosX[0] + i_posX, g_drawHIO.mItemBBasePosY[0] + i_posY);

    mpTextB->scale(var_f30 * i_scale, var_f30 * i_scale);
    mpTextB->paneTrans(g_drawHIO.mButtonBFontPosX + i_textPosX,
                       g_drawHIO.mButtonBFontPosY + i_textPosY);
}

void dMeter2Draw_c::drawButtonR(u8 unused0, u8 i_action, bool unused1, bool unused2) {
    // HD: nothing, R is one of the item buttons
}

void dMeter2Draw_c::drawButtonZ(u8 i_action) {
    char* mp_string = getActionString(i_action, 1, &mEmphasisZ);

    if (dComIfGp_isZSetFlag(2) || dComIfGp_isZSetFlag(4)) {
        mEmphasisZ = 7;
    }

    // HD: Midna is on L
    if (i_action == 0x27) {
        mpButtonL->hide();
        mpTextL->hide();
        mpButtonMidona->hide();
    } else if (*mp_string != 0 && i_action != 0x2F && i_action != 8) {
        mpButtonL->show();
        mpTextL->show();
        mpButtonMidona->hide();
    } else {
        mpButtonL->show();
        mpTextL->hide();
        mpButtonMidona->show();
    }

    JUT_ASSERT(0, strlen(mp_string) < (64));

    for (int i = 0; i < mZTextNum; i++) {
        strcpy(static_cast<J2DTextBox*>(mpZText[i]->getPanePtr())->getStringPtr(), mp_string);
    }

    mpTextL->scale(g_drawHIO.mButtonZFontScale, g_drawHIO.mButtonZFontScale);
    mpTextL->paneTrans(g_drawHIO.mButtonZFontPosX, g_drawHIO.mButtonZFontPosY);
}

void dMeter2Draw_c::drawButton3D(u8 i_action) {
    getActionString(i_action, 1, &mEmphasis3D);
    if (i_action != 0) {
        mEmphasis3D = 7;
    }
}

void dMeter2Draw_c::drawButtonC(u8 i_action, bool unused) {
    getActionString(i_action, 1, &mEmphasisC);
    if (i_action != 0 && (dComIfGp_isCStickSetFlag(2) & 1 || dComIfGp_isCStickSetFlag(4))) {
        mEmphasisC = 7;
    }
}

void dMeter2Draw_c::drawButtonS(u8 i_action) {
    getActionString(i_action, 1, &mEmphasisS);
    if (i_action != 0) {
        mEmphasisS = 7;
    }
}

void dMeter2Draw_c::drawButtonNun(u8 i_action) {
    getActionString(i_action, 1, &mEmphasisNun);
    if (i_action != 0) {
        mEmphasisNun = 7;
    }
}

void dMeter2Draw_c::drawButtonRemo(u8 i_action) {
    getActionString(i_action, 1, &mEmphasisRemo);
    if (i_action != 0) {
        mEmphasisRemo = 7;
    }
}

void dMeter2Draw_c::drawButtonNunZ(u8 i_action) {
    getActionString(i_action, 1, &mEmphasisNunZ);
    if (i_action != 0) {
        mEmphasisNunZ = 7;
    }
}

void dMeter2Draw_c::drawButtonNunC(u8 i_action) {
    getActionString(i_action, 1, &mEmphasisNunC);
    if (i_action != 0) {
        mEmphasisNunC = 7;
    }
}

void dMeter2Draw_c::drawButtonBin(u8 i_action) {
    int bottle_num = 0;
    for (int i = 0; i < 4; i++) {
        if (dComIfGs_getItem((u8)(SLOT_11 + i), true) != dItemNo_NONE_e) {
            bottle_num++;
        }
    }

    if (bottle_num != 0) {
        getActionString(i_action, 1, &mEmphasisBin);
        if (i_action != 0) {
            mEmphasisBin = 7;
        }
    }
}

/* HD: new */
void dMeter2Draw_c::drawButtonHd(u8 i_action) {
    getActionString(i_action, 1, &mEmphasisHd);
    if (dComIfGp_isHdSetFlag(2) || dComIfGp_isHdSetFlag(4)) {
        mEmphasisHd = 7;
    }
}

void dMeter2Draw_c::drawButtonXY(int i_no, u8 i_itemNo, u8 i_action, bool param_3, bool param_4) {
    JUT_ASSERT(0, i_no < SELECT_MAX_e);

    static u64 const tag[] = {MULTI_CHAR('itm_1_p'), MULTI_CHAR('itm_4_p'),
                               MULTI_CHAR('itm_2_p')};

    if (!param_3) {
        mpScreen->search(tag[i_no])->hide();

        int var_r26 = 0;
        if (i_no == SELECT_X_e) {
            var_r26 = dComIfGp_isXSetFlag(2) | dComIfGp_isXSetFlag(4);
        } else if (i_no == SELECT_Y_e) {
            var_r26 = dComIfGp_isYSetFlag(2) | dComIfGp_isYSetFlag(4);
        }

        char* mp_string = getActionString(i_action, 1, &mEmphasisXY[i_no]);
        if (var_r26) {
            mEmphasisXY[i_no] = 7;
        }

        if (param_4) {
            if (i_action == 0x10) {
                if (mButtonXYPikari[i_no] == 0.0f) {
                    mButtonXYPikari[i_no] = 18.0f - g_drawHIO.mButtonXYPikariAnimSpeed;
                }

                field_0x87a[i_no] = 1;
            } else {
                if (i_action != 0) {
                    mButtonXYPikari[i_no] = 18.0f - g_drawHIO.mButtonXYPikariAnimSpeed;
                }

                field_0x87a[i_no] = 0;
            }
        }

        if (*mp_string != 0) {
            mpTextXY[i_no]->show();
        } else {
            mpTextXY[i_no]->hide();
        }

        JUT_ASSERT(0, strlen(mp_string) < (64));

        for (int i = 0; i < mXYTextNum[i_no]; i++) {
            strcpy(static_cast<J2DTextBox*>(mpXYText[i][i_no]->getPanePtr())->getStringPtr(),
                   mp_string);
        }

        mpTextXY[i_no]->scale(g_drawHIO.mButtonXYTextScale, g_drawHIO.mButtonXYTextScale);
        mpTextXY[i_no]->paneTrans(g_drawHIO.mButtonXYTextPosX, g_drawHIO.mButtonXYTextPosY);
    } else {
        mpScreen->search(tag[i_no])->show();
        // HD: the button of the spinner keeps its text
        bool is_text = false;
        if (mpTextXY[i_no] != NULL) {
            if (i_itemNo == dItemNo_SPINNER_e) {
                char* mp_string = getActionString(i_action, 1, &mEmphasisXY[i_no]);
                if (*mp_string != 0) {
                    is_text = true;
                    mpTextXY[i_no]->show();
                    for (int i = 0; i < mXYTextNum[i_no]; i++) {
                        strcpy(static_cast<J2DTextBox*>(mpXYText[i][i_no]->getPanePtr())->getStringPtr(),
                               mp_string);
                    }
                    mpTextXY[i_no]->scale(g_drawHIO.mButtonXYTextScale, g_drawHIO.mButtonXYTextScale);
                    mpTextXY[i_no]->paneTrans(g_drawHIO.mButtonXYTextPosX, g_drawHIO.mButtonXYTextPosY);
                }
            }
            if (!is_text) {
                mpTextXY[i_no]->hide();
            }
        }

        int var_r29;
        if (!is_text && (i_itemNo == dItemNo_NONE_e || i_itemNo == 0)) {
            mpScreen->search(tag[i_no])->hide();
            var_r29 = 1;
        } else {
            mpScreen->search(tag[i_no])->show();
            changeTextureItemXY(i_no, i_itemNo);
            var_r29 = 0;
        }

        switch (i_no) {
        case SELECT_X_e:
            setItemParamX(i_itemNo);
            break;
        case SELECT_R_e:
            setItemParamR(i_itemNo);
            break;
        case SELECT_Y_e:
            setItemParamY(i_itemNo);
            break;
        }

        mpItemXY[i_no]->getPanePtr()->rotate(mpItemXY[i_no]->getSizeX() * 0.5f,
                                             mpItemXY[i_no]->getSizeY() * 0.5f, ROTATE_Z,
                                             mItemParams[i_no].rotation);

        if (i_no == SELECT_X_e) {
            mpButtonXY[0]->scale(g_drawHIO.mButtonXScale, g_drawHIO.mButtonXScale);
            mpButtonXY[0]->paneTrans(g_drawHIO.mButtonXPosX, g_drawHIO.mButtonXPosY);
            f32 temp_f31 = mItemParams[SELECT_X_e].scale;

            if (mDirectUseItem[0] != dMeter2Info_isDirectUseItem(0)) {
                mDirectUseItem[0] = dMeter2Info_isDirectUseItem(0);

                if (dMeter2Info_isDirectUseItem(0) && mItemPikari[0] == 0.0f) {
                    mItemPikari[0] = 18.0f - g_drawHIO.mItemPikariAnimSpeed;
                }
            }

            dMeter2Info_isDirectUseItem(0);

            temp_f31 *= g_drawHIO.field_0x54c;
            mpItemXY[0]->scale(temp_f31, temp_f31);
            mpItemXY[0]->paneTrans(mItemParams[SELECT_X_e].pos_x + field_0x7b0[0],
                                   mItemParams[SELECT_X_e].pos_y + field_0x7bc[0]);

            mpLightXY[0]->scale(g_drawHIO.mButtonXItemBaseScale[var_r29],
                                g_drawHIO.mButtonXItemBaseScale[var_r29]);
            mpLightXY[0]->paneTrans(g_drawHIO.mButtonXItemBasePosX[var_r29],
                                    g_drawHIO.mButtonXItemBasePosY[var_r29]);
            mpLightXY[0]->setAlphaRate(mButtonXItemBaseAlpha[var_r29] * field_0x914);

            mpTextXY[i_no]->scale(g_drawHIO.mButtonXYTextScale, g_drawHIO.mButtonXYTextScale);
            mpTextXY[i_no]->paneTrans(g_drawHIO.mButtonXYTextPosX, g_drawHIO.mButtonXYTextPosY);
        } else if (i_no == SELECT_Y_e) {
            // HD: Y works on the panes of the second slot and R on those of the third
            mpButtonXY[1]->scale(g_drawHIO.mButtonYScale, g_drawHIO.mButtonYScale);
            mpButtonXY[1]->paneTrans(g_drawHIO.mButtonYPosX, g_drawHIO.mButtonYPosY);
            f32 temp_f31 = mItemParams[SELECT_R_e].scale;

            if (mDirectUseItem[1] != dMeter2Info_isDirectUseItem(1)) {
                mDirectUseItem[1] = dMeter2Info_isDirectUseItem(1);

                if (dMeter2Info_isDirectUseItem(1) && mItemPikari[1] == 0.0f) {
                    mItemPikari[1] = 18.0f - g_drawHIO.mItemPikariAnimSpeed;
                }
            }

            dMeter2Info_isDirectUseItem(1);

            temp_f31 *= g_drawHIO.field_0x54c;
            mpItemXY[1]->scale(temp_f31, temp_f31);
            mpItemXY[1]->paneTrans(mItemParams[SELECT_R_e].pos_x + field_0x7b0[1],
                                   mItemParams[SELECT_R_e].pos_y + field_0x7bc[1]);

            mpLightXY[1]->scale(g_drawHIO.mButtonYItemBaseScale[var_r29],
                                g_drawHIO.mButtonYItemBaseScale[var_r29]);
            mpLightXY[1]->paneTrans(g_drawHIO.mButtonYItemBasePosX[var_r29],
                                    g_drawHIO.mButtonYItemBasePosY[var_r29]);
            mpLightXY[1]->setAlphaRate(mButtonYItemBaseAlpha[var_r29] * field_0x914);

            mpTextXY[i_no]->scale(g_drawHIO.mButtonXYTextScale, g_drawHIO.mButtonXYTextScale);
            mpTextXY[i_no]->paneTrans(g_drawHIO.mButtonXYTextPosX, g_drawHIO.mButtonXYTextPosY);
        } else if (i_no == SELECT_R_e) {
            mpButtonXY[2]->scale(g_drawHIO.field_0x164, g_drawHIO.field_0x164);
            mpButtonXY[2]->paneTrans(g_drawHIO.field_0x16c, g_drawHIO.field_0x170);
            f32 temp_f31 = mItemParams[SELECT_Y_e].scale;

            if (mDirectUseItem[2] != dMeter2Info_isDirectUseItem(2)) {
                mDirectUseItem[2] = dMeter2Info_isDirectUseItem(2);

                if (dMeter2Info_isDirectUseItem(2) && mItemPikari[2] == 0.0f) {
                    mItemPikari[2] = 18.0f - g_drawHIO.mItemPikariAnimSpeed;
                }
            }

            dMeter2Info_isDirectUseItem(2);

            temp_f31 *= g_drawHIO.field_0x54c;
            mpItemXY[2]->scale(temp_f31, temp_f31);
            mpItemXY[2]->paneTrans(mItemParams[SELECT_Y_e].pos_x + field_0x7b0[2],
                                   mItemParams[SELECT_Y_e].pos_y + field_0x7bc[2]);

            mpLightXY[2]->scale(g_drawHIO.mButtonZWiiItemBaseScale[var_r29],
                                g_drawHIO.mButtonZWiiItemBaseScale[var_r29]);
            mpLightXY[2]->paneTrans(g_drawHIO.mButtonZWiiItemBasePosX[var_r29],
                                    g_drawHIO.mButtonZWiiItemBasePosY[var_r29]);
            mpLightXY[2]->setAlphaRate(field_0x950[var_r29] * field_0x914);

            mpTextItem->scale(g_drawHIO.field_0x304, g_drawHIO.field_0x304);
            mpTextItem->paneTrans(g_drawHIO.field_0x308, g_drawHIO.field_0x30c);

            mpTextXY[i_no]->scale(g_drawHIO.mButtonZTextScale, g_drawHIO.mButtonZTextScale);
            mpTextXY[i_no]->paneTrans(g_drawHIO.mButtonZTextPosX, g_drawHIO.mButtonZTextPosY);
        }
    }
}

f32 dMeter2Draw_c::getButtonCrossParentInitTransY() {
    return mpButtonCrossParent->getInitCenterPosY();
}

void dMeter2Draw_c::drawButtonCross(f32 i_posX, f32 i_posY) {
    mpButtonCrossParent->scale(g_drawHIO.mButtonCrossScale, g_drawHIO.mButtonCrossScale);
    mpTextI->scale(g_drawHIO.mButtonCrossTextScale, g_drawHIO.mButtonCrossTextScale);
    mpTextM->scale(g_drawHIO.mButtonCrossTextScale, g_drawHIO.mButtonCrossTextScale);
    mpTextC->scale(g_drawHIO.mButtonCrossTextScale, g_drawHIO.mButtonCrossTextScale);  // HD: new
    mpButtonCrossParent->paneTrans(i_posX, i_posY);
}

void dMeter2Draw_c::setAlphaButtonCrossAnimeMin() {
    if (mpButtonCrossParent->getAlphaRate() != 0.0f) {
        mpButtonCrossParent->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMin(mpButtonCrossParent, 5);
    }

    setAlphaButtonCrossItemAnimeMin();
    setAlphaButtonCrossMapAnimeMin();
}

void dMeter2Draw_c::setAlphaButtonCrossAnimeMax() {
    if (g_drawHIO.mParentAlpha != mpButtonCrossParent->getAlphaRate()) {
        mpButtonCrossParent->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMax(mpButtonCrossParent, 5);
    }

    setAlphaButtonCrossItemAnimeMax();

    if (dMeter2Info_getMeterMapClass() != NULL && dMeter2Info_isMapOpenCheck()) {
        setAlphaButtonCrossMapAnimeMax();
    } else {
        setAlphaButtonCrossMapAnimeMin();
    }
}

void dMeter2Draw_c::setAlphaButtonCrossItemAnimeMin() {
    if (mpTextI->getAlphaRate() != 0.0f) {
        mpTextI->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha);
        setAlphaAnimeMin(mpTextI, 5);
    }

    for (int i = 0; i < 3; i++) {
        if (mpJujiI[i]->getAlphaRate() != 0.0f) {
            mpJujiI[i]->setAlphaRate(g_drawHIO.mParentAlpha);
            setAlphaAnimeMin(mpJujiI[i], 5);
        }
    }
}

void dMeter2Draw_c::setAlphaButtonCrossItemAnimeMax() {
    if (g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha != mpTextI->getAlphaRate()) {
        mpTextI->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha);
        setAlphaAnimeMax(mpTextI, 5);
    }

    for (int i = 0; i < 3; i++) {
        if (mpJujiI[i]->getAlphaRate() != g_drawHIO.mParentAlpha) {
            mpJujiI[i]->setAlphaRate(g_drawHIO.mParentAlpha);
            setAlphaAnimeMax(mpJujiI[i], 5);
        }
    }
}

void dMeter2Draw_c::setAlphaButtonCrossMapAnimeMin() {
    if (mpTextM->getAlphaRate() != 0.0f) {
        mpTextM->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossMAPAlpha);
        setAlphaAnimeMin(mpTextM, 5);
    }

    for (int i = 0; i < 3; i++) {
        if (mpJujiM[i]->getAlphaRate() != 0.0f) {
            mpJujiM[i]->setAlphaRate(g_drawHIO.mParentAlpha);
            setAlphaAnimeMin(mpJujiM[i], 5);
        }
    }
}

void dMeter2Draw_c::setAlphaButtonCrossMapAnimeMax() {
    if (g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossMAPAlpha != mpTextM->getAlphaRate()) {
        mpTextM->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossMAPAlpha);
        setAlphaAnimeMax(mpTextM, 5);
    }

    for (int i = 0; i < 3; i++) {
        if (mpJujiM[i]->getAlphaRate() != g_drawHIO.mParentAlpha) {
            mpJujiM[i]->setAlphaRate(g_drawHIO.mParentAlpha);
            setAlphaAnimeMax(mpJujiM[i], 5);
        }
    }
}

// HD: the map icon
void dMeter2Draw_c::setAlphaMapAnimeMax() {
    if (mpMap->getAlphaRate() != g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha) {
        mpMap->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha);
        setAlphaAnimeMax(mpMap, 5);
    }
}

void dMeter2Draw_c::setAlphaMapAnimeMin() {
    if (mpMap->getAlphaRate() != 0.0f) {
        mpMap->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha);
        setAlphaAnimeMin(mpMap, 5);
    }
}

// HD: the text beside the cross
void dMeter2Draw_c::setAlphaTextCAnimeMax() {
    if (mpTextC->getAlphaRate() != g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha) {
        mpTextC->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha);
        setAlphaAnimeMax(mpTextC, 5);
    }
}

void dMeter2Draw_c::setAlphaTextCAnimeMin() {
    if (mpTextC->getAlphaRate() != 0.0f) {
        mpTextC->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mButtonCrossITEMAlpha);
        setAlphaAnimeMin(mpTextC, 5);
    }
}

void dMeter2Draw_c::setAlphaButtonChange(bool param_0) {
    bool set_parent = false;
    bool set_buttonA = false;
    bool set_buttonB = false;
    bool set_buttonX = false;
    bool set_buttonY = false;
    bool set_buttonZ = false;
    bool set_buttonXItem = false;
    bool set_itemB = false;
    bool set_buttonYItem = false;
    bool set_buttonBase = false;
    bool set_buttonZItem = false;

    if (field_0x914 != g_drawHIO.mParentAlpha || param_0) {
        field_0x914 = g_drawHIO.mParentAlpha;
        set_parent = true;
    }

    if (mMainHUDButtonsAlpha != g_drawHIO.mMainHUDButtonsAlpha || param_0) {
        field_0x914 = g_drawHIO.mMainHUDButtonsAlpha;
        set_parent = true;
    }

    if (mButtonAAlpha != g_drawHIO.mButtonAAlpha || param_0) {
        mButtonAAlpha = g_drawHIO.mButtonAAlpha;
        set_buttonA = true;
    }

    if (mButtonBAlpha != g_drawHIO.mButtonBAlpha || param_0) {
        mButtonBAlpha = g_drawHIO.mButtonBAlpha;
        set_buttonB = true;
    }

    if (mButtonXAlpha != g_drawHIO.mButtonXAlpha || param_0) {
        mButtonXAlpha = g_drawHIO.mButtonXAlpha;
        set_buttonX = true;
    }

    if (mButtonYAlpha != g_drawHIO.mButtonYAlpha || param_0) {
        mButtonYAlpha = g_drawHIO.mButtonYAlpha;
        set_buttonY = true;
    }

    if (field_0x930 != g_drawHIO.field_0x168 || param_0) {
        field_0x930 = g_drawHIO.field_0x168;
        set_buttonZ = true;
    }

    if (field_0x934 != g_drawHIO.mButtonZAlpha || param_0) {
        field_0x934 = g_drawHIO.mButtonZAlpha;
    }

    // HD: 0 for a button that has an item, 1 for an empty one
    int is_empty[SELECT_MAX_e];
    for (int i = 0; i < 3; i++) {
        is_empty[i] = !mpItemXY[i]->isVisible();
    }
    is_empty[SELECT_B_e] = !mpItemB->isVisible();

    if (mItemBBaseAlpha[is_empty[SELECT_B_e]] != g_drawHIO.mItemBBaseAlpha[is_empty[SELECT_B_e]] || param_0) {
        mItemBBaseAlpha[is_empty[SELECT_B_e]] = g_drawHIO.mItemBBaseAlpha[is_empty[SELECT_B_e]];
        set_itemB = true;
    }

    if (mButtonXItemBaseAlpha[is_empty[SELECT_X_e]] != g_drawHIO.mButtonXItemBaseAlpha[is_empty[SELECT_X_e]] || param_0) {
        mButtonXItemBaseAlpha[is_empty[SELECT_X_e]] = g_drawHIO.mButtonXItemBaseAlpha[is_empty[SELECT_X_e]];
        set_buttonXItem = true;
    }

    if (mButtonYItemBaseAlpha[is_empty[SELECT_R_e]] != g_drawHIO.mButtonYItemBaseAlpha[is_empty[SELECT_R_e]] || param_0) {
        mButtonYItemBaseAlpha[is_empty[SELECT_R_e]] = g_drawHIO.mButtonYItemBaseAlpha[is_empty[SELECT_R_e]];
        set_buttonYItem = true;
    }

    if (field_0x950[is_empty[SELECT_Y_e]] != g_drawHIO.mButtonZWiiItemBaseAlpha[is_empty[SELECT_Y_e]] || param_0) {
        field_0x950[is_empty[SELECT_Y_e]] = g_drawHIO.mButtonZWiiItemBaseAlpha[is_empty[SELECT_Y_e]];
        set_buttonZItem = true;
    }

    if (mButtonBaseAlpha != g_drawHIO.mButtonBaseAlpha || param_0) {
        mButtonBaseAlpha = g_drawHIO.mButtonBaseAlpha;
        set_buttonBase = true;
    }

    if (mButtonDisplayBackAlpha != g_drawHIO.mButtonDisplayBackAlpha || param_0) {
        mButtonDisplayBackAlpha = g_drawHIO.mButtonDisplayBackAlpha;
    }

    if (set_parent || set_buttonA || param_0) {
        mpButtonA->setAlphaRate(mButtonAAlpha * field_0x914);
        mpButtonAPane->setAlphaRate(mButtonAAlpha * field_0x914);
    }

    if (set_parent || set_buttonB || param_0) {
        mpButtonB->setAlphaRate(mButtonBAlpha * field_0x914);
        mpButtonBPane->setAlphaRate(mButtonBAlpha * field_0x914);
    }

    if (set_parent || set_itemB || param_0) {
        mpLightB->setAlphaRate(mItemBBaseAlpha[is_empty[SELECT_B_e]] * field_0x914);
    }

    if (set_parent || set_buttonX || param_0) {
        mpButtonXY[0]->setAlphaRate(mButtonXAlpha * field_0x914);
    }

    if (set_parent || set_buttonY || param_0) {
        mpButtonXY[1]->setAlphaRate(mButtonYAlpha * field_0x914);
    }

    if (set_parent || set_buttonZ || param_0) {
        mpButtonXY[2]->setAlphaRate(field_0x930 * field_0x914);
    }

    if (set_parent || set_buttonXItem || param_0) {
        mpLightXY[0]->setAlphaRate(mButtonXItemBaseAlpha[is_empty[SELECT_X_e]] * field_0x914);
    }

    if (set_parent || set_buttonYItem || param_0) {
        mpLightXY[1]->setAlphaRate(mButtonYItemBaseAlpha[is_empty[SELECT_R_e]] * field_0x914);
    }

    if (set_parent || set_buttonZItem || param_0) {
        mpLightXY[2]->setAlphaRate(field_0x950[is_empty[SELECT_Y_e]] * field_0x914);
    }

    if (set_parent || param_0) {
        mpLightXY[2]->setAlphaRate(mButtonZItemBaseAlpha * field_0x914);
    }

    if (mpUzu != NULL && (set_parent || set_buttonBase || param_0)) {
        mpUzu->setAlphaRate(mButtonBaseAlpha * field_0x914);
    }

    if (mButtonATextSpacing != g_drawHIO.mButtonATextSpacing || param_0) {
        mButtonATextSpacing = g_drawHIO.mButtonATextSpacing;

        for (int i = 0; i < mATextNum; i++) {
            static_cast<J2DTextBox*>(mpAText[i]->getPanePtr())->setCharSpace(mButtonATextSpacing);
        }
        for (int i = 0; i < mA2TextNum; i++) {
            static_cast<J2DTextBox*>(mpA2Text[i]->getPanePtr())->setCharSpace(mButtonATextSpacing);
        }
    }

    if (mButtonATextColor.r != g_drawHIO.mButtonATextColor.r ||
        mButtonATextColor.g != g_drawHIO.mButtonATextColor.g ||
        mButtonATextColor.b != g_drawHIO.mButtonATextColor.b ||
        mButtonATextColor.a != g_drawHIO.mButtonATextColor.a || param_0)
    {
        mButtonATextColor.r = g_drawHIO.mButtonATextColor.r;
        mButtonATextColor.g = g_drawHIO.mButtonATextColor.g;
        mButtonATextColor.b = g_drawHIO.mButtonATextColor.b;
        mButtonATextColor.a = g_drawHIO.mButtonATextColor.a;

        static_cast<J2DTextBox*>(mpAText[0]->getPanePtr())
            ->setFontColor(g_drawHIO.mButtonATextColor, g_drawHIO.mButtonATextColor);
        static_cast<J2DTextBox*>(mpA2Text[0]->getPanePtr())
            ->setFontColor(g_drawHIO.mButtonATextColor, g_drawHIO.mButtonATextColor);
    }

    if (mButtonBTextColor.r != g_drawHIO.mButtonBFontColor.r ||
        mButtonBTextColor.g != g_drawHIO.mButtonBFontColor.g ||
        mButtonBTextColor.b != g_drawHIO.mButtonBFontColor.b ||
        mButtonBTextColor.a != g_drawHIO.mButtonBFontColor.a || param_0)
    {
        mButtonBTextColor.r = g_drawHIO.mButtonBFontColor.r;
        mButtonBTextColor.g = g_drawHIO.mButtonBFontColor.g;
        mButtonBTextColor.b = g_drawHIO.mButtonBFontColor.b;
        mButtonBTextColor.a = g_drawHIO.mButtonBFontColor.a;

        static_cast<J2DTextBox*>(mpBText[0]->getPanePtr())
            ->setFontColor(g_drawHIO.mButtonBFontColor, g_drawHIO.mButtonBFontColor);
    }

    if (mButtonXYTextColor.r != g_drawHIO.mButtonXYTextColor.r ||
        mButtonXYTextColor.g != g_drawHIO.mButtonXYTextColor.g ||
        mButtonXYTextColor.b != g_drawHIO.mButtonXYTextColor.b ||
        mButtonXYTextColor.a != g_drawHIO.mButtonXYTextColor.a || param_0)
    {
        mButtonXYTextColor.r = g_drawHIO.mButtonXYTextColor.r;
        mButtonXYTextColor.g = g_drawHIO.mButtonXYTextColor.g;
        mButtonXYTextColor.b = g_drawHIO.mButtonXYTextColor.b;
        mButtonXYTextColor.a = g_drawHIO.mButtonXYTextColor.a;

        static_cast<J2DTextBox*>(mpXYText[0][0]->getPanePtr())
            ->setFontColor(g_drawHIO.mButtonXYTextColor, g_drawHIO.mButtonXYTextColor);

        static_cast<J2DTextBox*>(mpXYText[0][1]->getPanePtr())
            ->setFontColor(g_drawHIO.mButtonXYTextColor, g_drawHIO.mButtonXYTextColor);

        static_cast<J2DTextBox*>(mpXYText[0][2]->getPanePtr())
            ->setFontColor(g_drawHIO.mButtonXYTextColor, g_drawHIO.mButtonXYTextColor);
    }
}

void dMeter2Draw_c::setAlphaButtonAnimeMin() {
    if (mpButtonParent->getAlphaRate() != 0.0f) {
        mpButtonParent->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeMin(mpButtonParent, 5);

        if (mpUzu != NULL) {
            mpUzu->setAlphaRate(mButtonBaseAlpha * mpButtonParent->getAlphaRate());
        }
    }

    // HD: the texts of the second screen, and the touch area of the items
    if (mpButtonParent2->getAlphaRate() != 0.0f) {
        mpButtonParent2->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeMin(mpButtonParent2, 5);
    }
    mpTouchButton[2]->setAlpha(mpButtonParent->getAlphaRate() * field_0x838);
}

void dMeter2Draw_c::setAlphaButtonAnimeMax() {
    if (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha != mpButtonParent->getAlphaRate()) {
        mpButtonParent->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeMax(mpButtonParent, 5);

        if (mpUzu != NULL) {
            mpUzu->setAlphaRate(mButtonBaseAlpha * mpButtonParent->getAlphaRate());
        }
    }

    if (mpButtonParent->getAlphaTimer() == 5) {
        if (dMeter2Info_getLightDropGetFlag(dComIfGp_getStartStageDarkArea()) == 1) {
            dMeter2Info_setLightDropGetFlag(dComIfGp_getStartStageDarkArea(), 2);
        }
    }

    // HD: the texts of the second screen, and the touch area of the items
    if (mpButtonParent2->getAlphaRate() != g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha) {
        mpButtonParent2->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeMax(mpButtonParent2, 5);
    }
    mpTouchButton[2]->setAlpha(mpButtonParent->getAlphaRate() * field_0x838);
}

// HD: the buttons are half to be seen; the name is ours
void dMeter2Draw_c::setAlphaButtonAnimeHalf() {
    if (mpButtonParent->getAlphaRate() != g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha * 0.5f) {
        mpButtonParent->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeHalf(mpButtonParent, 5);

        if (mpUzu != NULL) {
            mpUzu->setAlphaRate(mButtonBaseAlpha * mpButtonParent->getAlphaRate());
        }
    }

    if (mpButtonParent2->getAlphaRate() != g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha * 0.5f) {
        mpButtonParent2->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeHalf(mpButtonParent2, 5);
    }
    mpTouchButton[2]->setAlpha(mpButtonParent->getAlphaRate() * field_0x838);
}

void dMeter2Draw_c::setAlphaButtonAAnimeMin() {
    if (mpButtonA->getAlphaRate() != 0.0f) {
        mpButtonA->setAlphaRate(g_drawHIO.mButtonAAlpha *
                                (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMin(mpButtonA, 5);
    }

    if (mpButtonAPane->getAlphaRate() != 0.0f) {
        mpButtonAPane->setAlphaRate(g_drawHIO.mButtonAAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMin(mpButtonAPane, 5);
    }

    for (int i = 0; i < mATextNum; i++) {
        if (mpAText[i]->getAlphaRate() != 0.0f) {
            mpAText[i]->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            setAlphaAnimeMin(mpAText[i], 5);
        }
    }

    for (int i = 0; i < mA2TextNum; i++) {
        if (mpA2Text[i]->getAlphaRate() != 0.0f) {
            mpA2Text[i]->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            setAlphaAnimeMin(mpA2Text[i], 5);
        }
    }
}

void dMeter2Draw_c::setAlphaButtonAAnimeMax() {
    if (g_drawHIO.mButtonAAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha) !=
        mpButtonA->getAlphaRate())
    {
        mpButtonA->setAlphaRate(g_drawHIO.mButtonAAlpha *
                                (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMax(mpButtonA, 5);
    }

    if (mpButtonAPane->getAlphaRate() != g_drawHIO.mButtonAAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha)) {
        mpButtonAPane->setAlphaRate(g_drawHIO.mButtonAAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMax(mpButtonAPane, 5);
    }

    for (int i = 0; i < mATextNum; i++) {
        if (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha != mpAText[i]->getAlphaRate()) {
            mpAText[i]->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            setAlphaAnimeMax(mpAText[i], 5);
        }
    }

    for (int i = 0; i < mA2TextNum; i++) {
        if (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha != mpA2Text[i]->getAlphaRate()) {
            mpA2Text[i]->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            setAlphaAnimeMax(mpA2Text[i], 5);
        }
    }
}

void dMeter2Draw_c::setAlphaButtonBAnimeMin() {
    if (mpButtonB->getAlphaRate() != 0.0f) {
        mpButtonB->setAlphaRate(g_drawHIO.mButtonBAlpha *
                                (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMin(mpButtonB, 5);
    }

    if (mpButtonBPane->getAlphaRate() != 0.0f) {
        mpButtonBPane->setAlphaRate(g_drawHIO.mButtonBAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMin(mpButtonBPane, 5);
    }

    if (mpItemB->getAlphaRate() != 0.0f) {
        mpItemB->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeMin(mpItemB, 5);
    }

    for (int i = 0; i < mBTextNum; i++) {
        if (mpBText[i]->getAlphaRate() != 0.0f) {
            mpBText[i]->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            setAlphaAnimeMin(mpBText[i], 5);
        }
    }
}

void dMeter2Draw_c::setAlphaButtonBAnimeMax() {
    if (mpButtonB->getAlphaRate() !=
        g_drawHIO.mButtonBAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha))
    {
        mpButtonB->setAlphaRate(g_drawHIO.mButtonBAlpha *
                                (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMax(mpButtonB, 5);
    }

    if (mpButtonBPane->getAlphaRate() != g_drawHIO.mButtonBAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha)) {
        mpButtonBPane->setAlphaRate(g_drawHIO.mButtonBAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha));
        setAlphaAnimeMax(mpButtonBPane, 5);
    }

    if (mpItemB->getAlphaRate() != g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha) {
        mpItemB->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        setAlphaAnimeMax(mpItemB, 5);
    }

    for (int i = 0; i < mBTextNum; i++) {
        if (mpBText[i]->getAlphaRate() != g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha) {
            mpBText[i]->setAlphaRate(g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            setAlphaAnimeMax(mpBText[i], 5);
        }
    }
}

void dMeter2Draw_c::setButtonIconAAlpha(u8 unused0, u32 unused1, bool unused2) {
    if (mpButtonA->isVisible()) {
        u8 alpha = g_drawHIO.mButtonAAlpha *
                   (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha) *
                   (f32)mpButtonA->getInitAlpha();
        f32 alpha_rate = mpButtonParent->getAlphaRate();

        if (!dMeter2Info_isUseButton(1) && !dComIfGp_isDoSetFlag(4)) {
            alpha = g_drawHIO.mButtonXYBaseDimAlpha;
        }

        mpButtonA->setAlpha(alpha * alpha_rate);

        for (int i = 0; i < mATextNum; i++) {
            u8 alpha = mpAText[i]->getInitAlpha();
            if (!dMeter2Info_isUseButton(1)) {
                alpha = (f32)alpha * ((f32)g_drawHIO.field_0x42c / 255.0f);
            }

            mpAText[i]->setAlpha(alpha * alpha_rate);
        }
    }
}

void dMeter2Draw_c::setButtonIconBAlpha(u8 unused0, u32 unused1, bool unused2) {
    if (mpItemB->isVisible() || mpLightB->isVisible() || mpButtonB->isVisible()) {
        f32 temp_f30 =
            g_drawHIO.mButtonBAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);

        f32 var_f2;
        if (mpItemB->isVisible()) {
            var_f2 = mItemBBaseAlpha[0];
        } else {
            var_f2 = mItemBBaseAlpha[1];
        }

        u8 var_r25 = mpItemB->getInitAlpha();
        u8 var_r26 = var_f2 * (temp_f30 * (f32)mpLightB->getInitAlpha());
        u8 var_r27 = temp_f30 * (f32)mpButtonB->getInitAlpha();
        f32 temp_f31 = mpButtonParent->getAlphaRate();

        if (!dMeter2Info_isUseButton(2)) {
            var_r25 = g_drawHIO.mButtonXYItemDimAlpha;
            var_r26 = g_drawHIO.mButtonXYItemDimAlpha;
            var_r27 = g_drawHIO.mButtonXYBaseDimAlpha;
        }

        mpItemB->setAlpha((f32)var_r25 * temp_f31);
        mpLightB->setAlpha((f32)var_r26 * temp_f31);

        u8 button_alpha = (f32)var_r27 * temp_f31;
        mpButtonB->setAlpha(button_alpha);
        mpButtonBPane->setAlpha(button_alpha);  // HD: the button's letter
    }
}

void dMeter2Draw_c::setButtonIconMidonaAlpha(u32 param_0) {
    mpButtonMidona->scale(g_drawHIO.mMidnaIconScale, g_drawHIO.mMidnaIconScale);
    mpButtonMidona->paneTrans(g_drawHIO.mMidnaIconPosX, g_drawHIO.mMidnaIconPosY);

    if (mpButtonMidona->isVisible()) {
        f32 temp_f30 =
            g_drawHIO.mMidnaIconAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
        f32 var_f29 = (f32)mpButtonMidona->getInitAlpha() / 255.0f;
        f32 temp_f31 = mpButtonCrossParent->getAlphaRate();
        bool var_r31 = 1;

        if (getCanoeFishing() ||
              /*dSv_event_flag_c::M_009 - Cutscene - [cutscene: 6B] Prison escape - Midna rides on back */
            (!dComIfGs_isEventBit(0x0540) && !dMeter2Info_isUseButton(0x800)) ||
             /* dSv_event_flag_c::M_067 - Main Event - Midna riding / not riding (ON == riding) */
            !dComIfGs_isEventBit(0x0C10) ||
            /* dSv_event_flag_c::F_0800 - Cutscene - After returning to Ordon Woods, until Midna comes out of the shadows 
                                                     (If 800 is ON, Midna can't be called) */
            dComIfGs_isEventBit(0x6140))
        {
            var_f29 = 0.0f;
        } else if (dComIfGp_isPauseFlag()) {
            var_f29 = 0.0f;
        } else if (!dMeter2Info_isUseButton(0x800)) {
            var_f29 = g_drawHIO.mButtonXYItemDimAlpha / 255.0f;
        } else if (isEmphasisZ() && !(param_0 & 0x40000000)) {
            if (field_0x854 == 0.0f) {
                field_0x854 = 18.0f;
            }

            if (field_0x854 == 18.0f) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON_BLINK, NULL, 0, 0);
                dMeter2Info_set2DVibration();
            }

            mButtonZAlpha = var_f29;
            var_r31 = 0;
        }

        if (var_r31) {
            if (field_0x854 != 0.0f) {
                field_0x854 = 0.0f;
            }

            if (mButtonZAlpha != var_f29) {
                cLib_addCalc2(&mButtonZAlpha, var_f29, 0.4f, 0.5f);

                if (fabsf(mButtonZAlpha - var_f29) < 0.1f) {
                    mButtonZAlpha = var_f29;
                }
            }
        }

        mpButtonMidona->setAlpha(temp_f30 * (255.0f * mButtonZAlpha * temp_f31));
    } else {
        mButtonZAlpha = 0.0f;
    }
}

void dMeter2Draw_c::setButtonIconAlpha(int i_no, u8 unused0, u32 unused1, bool i_swapYR) {
    static const int swapped[4] = {0, 2, 1, 3};
    JUT_ASSERT(0, i_no < SELECT_MAX_e);

    // HD: the panes of Y and R can change places
    int pane_no = i_swapYR ? swapped[i_no] : i_no;

    if (mpItemXY[i_no]->isVisible() || mpLightXY[i_no]->isVisible() ||
        mpButtonXY[i_no]->isVisible())
    {
        f32 var_f30 = 1.0f;

        int var_r26 = 1;
        if (mpItemXY[i_no]->isVisible()) {
            var_r26 = 0;
        }

        f32 var_f2;
        if (i_no == 0) {
            var_f2 =
                g_drawHIO.mButtonXAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            var_f30 = g_drawHIO.mButtonXItemBaseAlpha[var_r26];
        } else if (i_no == 1) {
            var_f2 =
                g_drawHIO.mButtonYAlpha * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            var_f30 = g_drawHIO.mButtonYItemBaseAlpha[var_r26];
        } else {
            var_f2 =
                g_drawHIO.field_0x168 * (g_drawHIO.mParentAlpha * g_drawHIO.mMainHUDButtonsAlpha);
            var_f30 = g_drawHIO.mButtonZWiiItemBaseAlpha[var_r26];
        }

        u8 var_r28 = mpItemXY[i_no]->getInitAlpha();
        u8 var_r27 = var_f30 * (var_f2 * (f32)mpLightXY[i_no]->getInitAlpha());
        u8 var_r26_2 = var_f2 * (f32)mpButtonXY[i_no]->getInitAlpha();
        f32 temp_f31 = mpButtonParent->getAlphaRate();

        bool is_usable = true;
        if (i_no == 0) {
            is_usable = dMeter2Info_isUseButton(4);
        } else if (i_no == 2) {
            is_usable = dMeter2Info_isUseButton(8);
        } else if (i_no == 1) {
            is_usable = dMeter2Info_isUseButton(0x10);
        }

        if (!is_usable) {
            if (getFishingType()) {
                var_r28 = 0;
            } else {
                var_r28 = g_drawHIO.mButtonXYItemDimAlpha;
            }

            var_r27 = g_drawHIO.mButtonXYItemDimAlpha;
            var_r26_2 = g_drawHIO.mButtonXYBaseDimAlpha;
        }

        mpItemXY[pane_no]->setAlpha((f32)var_r28 * temp_f31);
        mpLightXY[pane_no]->setAlpha((f32)var_r27 * temp_f31);
        mpButtonXY[pane_no]->setAlpha((f32)var_r26_2 * temp_f31);

        for (int i = 0; i < mXYTextNum[pane_no]; i++) {
            u8 var_r0 = mpXYText[i][pane_no]->getInitAlpha();
            if (!is_usable) {
                var_r0 = (f32)var_r0 * (g_drawHIO.field_0x42c / 255.0f);
            }

            mpXYText[i][pane_no]->setAlpha((f32)var_r0 * temp_f31);
        }
    }
}

ResTIMG* dMeter2Draw_c::getNumberTexture(int i) {
    return (ResTIMG*)dComIfGp_getMain2DArchive()->getResource('TIMG',
                                                              dMeter2Info_getNumberTextureName(i));
}

char* dMeter2Draw_c::getActionString(u8 i_action, u8 i_type, u8* param_2) {
    static u32 i_action_num[] = {
        0,    1001, 1002, 1003, 1004, 1005, 1006, 1007, 1387, 1009, 1010, 1011, 1012, 1013, 1014,
        1015, 1033, 1016, 1017, 1018, 1019, 1020, 1045, 1022, 1026, 1027, 1028, 1029, 1030, 1024,
        1031, 1025, 1023, 1045, 1036, 1032, 93,   0,    0,    0,    1035, 1034, 1037, 1038, 1039,
        1040, 1041, 998,  1042, 1043, 1044, 1046, 1047, 1048, 1049, 1050, 1051, 1052, 1053, 1054,
        1055, 1056, 1057, 1058, 1059, 1021, 1060, 1061, 1062, 1063, 1064, 1067, 1065, 1066, 1211,
        1069, 1021, 1072, 1073, 0,    1074, 1075, 1076, 1077, 1078, 1079, 1080, 1081, 1082, 1083,
        1084, 1085, 1086, 1087, 1088, 1089, 1090, 1092, 1093, 1094, 1095, 1096, 1904, 1097, 1098,
        1099, 1100, 1150, 1149, 1029, 1377, 1147, 1145, 1146, 1161, 1162, 1163, 1164, 1165, 1166,
        1144, 982,  983,  1143, 1160, 1319, 1314, 1399, 1008, 146,
    };

    static char i_text_buf[32];
    strcpy(i_text_buf, "");

    if (param_2 != NULL) {
        *param_2 = 1;
    }

    if (i_action == 0x82) {
        if (g_drawHIO.mButtonATextActionID != 0) {
            JMSMesgEntry_c mesg_entry;

            if (i_type == 1) {
                dMeter2Info_getStringKana(g_drawHIO.mButtonATextActionID, i_text_buf, &mesg_entry);
            } else {
                dMeter2Info_getStringKanji(g_drawHIO.mButtonATextActionID, i_text_buf, &mesg_entry);
            }

            if (param_2 != NULL) {
                *param_2 = mesg_entry.output_type;

                if (g_drawHIO.mButtonATextActionID == 0x3E6) {
                    *param_2 = 7;
                }
            }
        }
    } else if (i_action < 0x83 && i_action_num[i_action] != 0) {
        JMSMesgEntry_c mesg_entry;

        if (i_type == 1) {
            dMeter2Info_getStringKana(i_action_num[i_action], i_text_buf, &mesg_entry);
        } else {
            dMeter2Info_getStringKanji(i_action_num[i_action], i_text_buf, &mesg_entry);
        }

        if (param_2 != NULL) {
            // HD: the text of action 0x41 never marks the button
            *param_2 = i_action == 0x41 ? 1 : mesg_entry.output_type;

            if (i_action_num[i_action] == 0x3E6) {
                *param_2 = 7;
            }
        }
    }

    return i_text_buf;
}

void dMeter2Draw_c::changeTextureItemB(u8 i_itemNo) {
    int var_r31 = 0;
    if (i_itemNo == dItemNo_LURE_ROD_e) {
        var_r31 = 2;
    } else if (i_itemNo == dItemNo_SWORD_e || i_itemNo == dItemNo_MASTER_SWORD_e || i_itemNo == dItemNo_WOOD_STICK_e ||
               i_itemNo == dItemNo_LIGHT_SWORD_e)
    {
        var_r31 = 1;
    }

    if (field_0x88f == 0) {
        field_0x88f = 1;
    } else {
        field_0x88f = 0;
    }

    setItemParamB(i_itemNo);
    if (dMeter2Info_readItemTexture(i_itemNo, mpItemBTex[field_0x88f][0],
                                    (J2DPicture*)mpItemB->getPanePtr(), mpItemBTex[field_0x88f][1],
                                    mpItemBPane, NULL, NULL, NULL, NULL, -1) <= 1)
    {
        mpItemBPane->hide();
    } else {
        mpItemBPane->show();
    }

    f32 var_f4;
    if (g_drawHIO.mItemScaleAdjustON == true) {
        var_f4 = g_drawHIO.mItemScalePercent / 100.0f;
    } else {
        var_f4 = dItem_data::getTexScale(i_itemNo) / 100.0f;
    }

    field_0x7e8 = var_f4 * ((mpItemBTex[field_0x88f][0]->width * mpItemB->getInitSizeX()) / 48.0f);
    field_0x7ec = var_f4 * ((mpItemBTex[field_0x88f][0]->height * mpItemB->getInitSizeY()) / 48.0f);
    field_0x7e0 = (mpItemB->getInitSizeX() - field_0x7e8) * 0.5f;
    field_0x7e4 = (mpItemB->getInitSizeY() - field_0x7ec) * 0.5f;
    mpItemB->resize(field_0x7e8, field_0x7ec);
    mpItemB->paneTrans(field_0x7e0 + (g_drawHIO.mButtonBItemPosX[var_r31] + field_0x7f0),
                       field_0x7e4 + (g_drawHIO.mButtonBItemPosY[var_r31] + field_0x7f4));

    mpItemBPane->resize(field_0x7e8, field_0x7ec);
}

void dMeter2Draw_c::changeTextureItemXY(int i_no, u8 i_itemNo) {
    JUT_ASSERT(0, i_no < SELECT_MAX_e);

    if (i_itemNo == dItemNo_LIGHT_ARROW_e) {
        i_itemNo = dItemNo_BOW_e;
    }

    if (field_0x890[i_no] == 0) {
        field_0x890[i_no] = 1;
    } else {
        field_0x890[i_no] = 0;
    }

    // HD: an item can have three layers
    int layer_num = dMeter2Info_readItemTexture(
        i_itemNo, mpItemXYTex[i_no][field_0x890[i_no]][0], (J2DPicture*)mpItemXY[i_no]->getPanePtr(),
        mpItemXYTex[i_no][field_0x890[i_no]][1], mpItemXYPane[i_no][0],
        mpItemXYTex[i_no][field_0x890[i_no]][2], mpItemXYPane[i_no][1], NULL, NULL, -1);
    if (layer_num <= 1) {
        mpItemXYPane[i_no][0]->hide();
        mpItemXYPane[i_no][1]->hide();
    } else {
        mpItemXYPane[i_no][0]->show();
        if (layer_num <= 2) {
            mpItemXYPane[i_no][1]->hide();
        } else {
            mpItemXYPane[i_no][1]->show();
        }
    }

    f32 var_f4;
    if (g_drawHIO.mItemScaleAdjustON == true) {
        var_f4 = g_drawHIO.mItemScalePercent / 100.0f;
    } else {
        var_f4 = dItem_data::getTexScale(i_itemNo) / 100.0f;
    }

    field_0x7c8[i_no] =
        var_f4 *
        ((mpItemXYTex[i_no][field_0x890[i_no]][0]->width * mpItemXY[i_no]->getInitSizeX()) / 48.0f);
    field_0x7d4[i_no] =
        var_f4 *
        ((mpItemXYTex[i_no][field_0x890[i_no]][0]->height * mpItemXY[i_no]->getInitSizeY()) /
         48.0f);
    field_0x7b0[i_no] = (mpItemXY[i_no]->getInitSizeX() - field_0x7c8[i_no]) * 0.5f;
    field_0x7bc[i_no] = (mpItemXY[i_no]->getInitSizeY() - field_0x7d4[i_no]) * 0.5f;
    mpItemXY[i_no]->resize(field_0x7c8[i_no], field_0x7d4[i_no]);

    if (i_no == SELECT_X_e) {
        mpItemXY[i_no]->paneTrans(mItemParams[SELECT_X_e].pos_x + field_0x7b0[i_no],
                                  mItemParams[SELECT_X_e].pos_y + field_0x7bc[i_no]);
    } else {
        mpItemXY[i_no]->paneTrans(mItemParams[SELECT_R_e].pos_x + field_0x7b0[i_no],
                                  mItemParams[SELECT_R_e].pos_y + field_0x7bc[i_no]);
    }

    mpItemXYPane[i_no][0]->resize(field_0x7c8[i_no], field_0x7d4[i_no]);
    mpItemXYPane[i_no][1]->resize(field_0x7c8[i_no], field_0x7d4[i_no]);
}

// HD: from both sides to one half; the name is ours
void dMeter2Draw_c::setAlphaAnimeHalf(CPaneMgrAlpha* i_pane, s16 i_max) {
    f32 alpha_rate = i_pane->getAlphaRate();
    s16 alpha_timer = i_pane->getAlphaTimer();
    if (alpha_timer > i_max) {
        alpha_timer = i_max;
    }

    int max = i_max + i_max % 2;
    if (alpha_timer > max / 2) {
        alpha_timer--;
        f32 rate = (f32)alpha_timer / (f32)max;
        i_pane->alphaAnimeStart(alpha_timer);
        i_pane->setAlphaRate(alpha_rate * rate);
    } else if (alpha_timer < max / 2) {
        alpha_timer++;
        f32 rate = (f32)alpha_timer / (f32)max;
        i_pane->alphaAnimeStart(alpha_timer);
        i_pane->setAlphaRate(alpha_rate * rate);
    } else if (i_pane->getAlphaRate() != alpha_rate * 0.5f) {
        i_pane->setAlphaRate(alpha_rate * 0.5f);
    }
}

void dMeter2Draw_c::setAlphaAnimeMin(CPaneMgrAlpha* i_pane, s16 i_min) {
    f32 alpha_rate = i_pane->getAlphaRate();
    s16 alpha_timer = i_pane->getAlphaTimer();
    if (alpha_timer > i_min) {
        alpha_timer = i_min;
    }

    if (alpha_timer <= 0) {
        if (i_pane->getAlphaRate() != 0.0f) {
            i_pane->setAlphaRate(0.0f);
        }
    } else {
        alpha_timer--;
        if (alpha_timer < 0) {
            alpha_timer = 0;
        }

        i_pane->alphaAnimeStart(alpha_timer);
        i_pane->setAlphaRate(alpha_rate * ((f32)alpha_timer / (f32)i_min));
    }
}

void dMeter2Draw_c::setAlphaAnimeMax(CPaneMgrAlpha* i_pane, s16 i_max) {
    f32 alpha_rate = i_pane->getAlphaRate();
    s16 alpha_timer = i_pane->getAlphaTimer();

    if (alpha_timer >= i_max) {
        if (i_pane->getAlphaRate() != alpha_rate) {
            i_pane->setAlphaRate(alpha_rate);
        }
    } else {
        alpha_timer++;
        if (alpha_timer > i_max) {
            alpha_timer = i_max;
        }

        i_pane->alphaAnimeStart(alpha_timer);
        i_pane->setAlphaRate(alpha_rate * ((f32)alpha_timer / (f32)i_max));
    }
}

void dMeter2Draw_c::setItemNum(u8 i_button, u8 i_num, u8 i_max) {
    JUT_ASSERT(0, i_button < SELECT_MAX_e);

    if (i_num > i_max) {
        i_num = i_max;
    }

    JUtility::TColor black;
    JUtility::TColor white;

    if (i_num == i_max) {
        black.set(30, 30, 30, 0);
        white.set(255, 200, 50, 255);
    } else if (i_num == 0) {
        black.set(30, 30, 30, 0);
        white.set(180, 180, 180, 255);
    } else {
        black.set(0, 0, 0, 0);
        white.set(255, 255, 255, 255);
    }

    for (int i = 0; i < 3; i++) {
        mpItemNumTex[i_button][i]->setBlackWhite(black, white);
    }

    if (i_num < 100) {
        ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_num / 10));
        mpItemNumTex[i_button][0]->changeTexture(timg, 0);

        timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_num % 10));
        mpItemNumTex[i_button][1]->changeTexture(timg, 0);

        mpItemNumTex[i_button][2]->hide();
    } else {
        ResTIMG* timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_num / 100));
        mpItemNumTex[i_button][0]->changeTexture(timg, 0);

        i_num = i_num % 100;
        timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_num / 10));

        mpItemNumTex[i_button][1]->changeTexture(timg, 0);

        timg = (ResTIMG*)dComIfGp_getMain2DArchive()->getResource(
            'TIMG', dMeter2Info_getNumberTextureName(i_num % 10));
        mpItemNumTex[i_button][2]->changeTexture(timg, 0);

        mpItemNumTex[i_button][2]->show();
    }
}

void dMeter2Draw_c::drawItemNum(u8 i_button, f32 i_alpha) {
    JUT_ASSERT(0, i_button < SELECT_MAX_e);

    // HD: the B button has an item too; nothing is shown for a hidden item
    CPaneMgr* pane = i_button == SELECT_B_e ? mpItemB : mpItemXY[i_button];
    if (i_alpha == 1.0f) {
        if (pane->isVisible() && (i_button != SELECT_B_e || !getCanoeFishing())) {
            i_alpha = pane->getAlphaRate();
        } else {
            i_alpha = 0.0f;
        }
    }

    for (int i = 0; i < 3; i++) {
        mpItemNumTex[i_button][i]->setAlpha(i_alpha * 255.0f);
    }
}

void dMeter2Draw_c::drawKanteraMeter(u8 i_button, f32 i_alphaRate) {
    JUT_ASSERT(0, i_button < SELECT_MAX_e);

    f32 offset_x[4] = {-87.5f, -97.0f, -81.0f, -81.0f};
    f32 offset_y[4] = {1.0f, 1.5f, 1.0f, 1.0f};

    // HD: the B button has an item too; nothing is shown for a hidden item
    CPaneMgr* pane = i_button == SELECT_B_e ? mpItemB : mpItemXY[i_button];
    if (i_alphaRate == 1.0f) {
        if (pane->isVisible() && (i_button != SELECT_B_e || !getCanoeFishing())) {
            i_alphaRate = pane->getAlphaRate();
        } else {
            i_alphaRate = 0.0f;
        }
    }

    Vec vtx0 = pane->getPanePtr()->getGlbVtx(0);
    Vec vtx3 = pane->getPanePtr()->getGlbVtx(3);

    mpKanteraMeter[i_button]->setPos(((vtx0.x + vtx3.x) * 0.5f) + 9.0f + offset_x[i_button],
                                     vtx3.y + offset_y[i_button]);

    f32 scale = 0.5f * mpTouchArea[2]->getPanePtr()->getScaleX() / mTouchButtonScale[2];
    mpKanteraMeter[i_button]->setScale(scale, scale);
    mpKanteraMeter[i_button]->setNowGauge(dComIfGs_getMaxOil(), dComIfGs_getOil());
    mpKanteraMeter[i_button]->setAlphaRate(i_alphaRate);
}

u8 dMeter2Draw_c::isButtonVisible() {
    return (mpButtonParent->getAlphaRate() == 0.0f) ^ 1;
}

// HD: all item buttons share one position, the GameCube version had its own values for some items.
void dMeter2Draw_c::setItemParam(int i_no, u8 i_itemNo) {
    mItemParams[i_no].pos_x = g_drawHIO.mButtonXItemPosX;
    mItemParams[i_no].pos_y = g_drawHIO.mButtonXItemPosY;
    mItemParams[i_no].scale = g_drawHIO.mButtonXItemScale;
    mItemParams[i_no].rotation = g_drawHIO.mButtonItemRotation[i_no];
    mItemParams[i_no].num_pos_x = g_drawHIO.mItemNumPosX[i_no];
    mItemParams[i_no].num_pos_y = g_drawHIO.mItemNumPosY[i_no];
    mItemParams[i_no].num_scale = g_drawHIO.mItemNumScale[i_no];

    if (isBottleItem(i_itemNo)) {
        mItemParams[i_no].pos_x -= 3.0f;
        mItemParams[i_no].pos_y -= 1.0f;
    }
}

void dMeter2Draw_c::setItemParamX(u8 i_itemNo) {
    setItemParam(SELECT_X_e, i_itemNo);
}

void dMeter2Draw_c::setItemParamR(u8 i_itemNo) {
    setItemParam(SELECT_R_e, i_itemNo);
}

void dMeter2Draw_c::setItemParamY(u8 i_itemNo) {
    setItemParam(SELECT_Y_e, i_itemNo);
}

void dMeter2Draw_c::setItemParamB(u8 i_itemNo) {
    setItemParam(SELECT_B_e, i_itemNo);
}

bool dMeter2Draw_c::getFishingType() {
    if (dMeter2Info_isGameStatus(1) && getCanoeFishing()) {
        return true;
    } else {
        return false;
    }
}

// unused
static const char* tex_name[] = {"tt_heart_00.bti", "tt_heart_01.bti", "tt_heart_02.bti",
                                 "tt_heart_03.bti"};

u8 dMeter2Draw_c::getCanoeFishing() {
    if (!strcmp(dComIfGp_getStartStageName(), "F_SP127") &&
        ((daPy_py_c*)dComIfGp_getPlayer(0))->checkCanoeRide())
    {
        return TRUE;
    } else {
        return FALSE;
    }
}

bool dMeter2Draw_c::getCameraSubject() {
    return dCam_getBody()->Mode() == 4 ? TRUE : FALSE;
}

bool dMeter2Draw_c::getItemSubject() {
    if (dCam_getBody()->Mode() != 4 && (dCam_getBody()->Mode() == 7 || dCam_getBody()->Mode() == 8))
    {
        return true;
    }

    return false;
}

bool dMeter2Draw_c::getPlayerSubject() {
    return dComIfGp_checkPlayerStatus0(0, 0x8000000);
}

bool dMeter2Draw_c::isBButtonShow(bool param_0) {
    if (dMsgObject_getMsgObjectClass() == NULL) {
        return false;
    }

    if (dMeter2Info_isShopTalkFlag() || dMsgObject_getMsgObjectClass()->isHowlMessage() ||
        daPy_getPlayerActorClass()->checkHawkWait() || dMeter2Info_getItemExplainWindowStatus() ||
        (daPy_getPlayerActorClass()->checkGrassWhistle() && param_0) ||
        (!dComIfGp_event_checkHind(4) && dComIfGp_event_runCheck()))
    {
        return true;
    }

    return false;
}

s16 dMeter2Draw_c::getButtonTimer() {
    return mpButtonParent->getAlphaTimer();
}

// unused
static u64 const tag_7759[] = {
    MULTI_CHAR('item_x_n'),
    MULTI_CHAR('item_y_n'),
    MULTI_CHAR('item_j_n'),
};

// HD: writes the name of a touch area and puts the area where the meter wants it.
void dMeter2Draw_c::drawTouchButton(int i_no, u16 i_stringID, f32 i_posX, f32 i_posY) {
    static u64 const map_text_tag[] = {MULTI_CHAR('map_ts'), MULTI_CHAR('map_t')};
    static u64 const item_text_tag[] = {MULTI_CHAR('item_ts1'), MULTI_CHAR('item_t1'),
                                        MULTI_CHAR('item_ts'), MULTI_CHAR('item_t')};

    if (i_no == 3 || i_no == 4) {
        return;
    }

    if (i_no == 0) {
        for (int i = 0; i < 2; i++) {
            J2DTextBox* text = (J2DTextBox*)mpScreen->search(map_text_tag[i]);
            dMeter2Info_getString(i_stringID, text->getStringPtr(), NULL);
        }
    } else if (i_no == 2) {
        for (int i = 0; i < 4; i++) {
            J2DTextBox* text = (J2DTextBox*)mpScreen->search(item_text_tag[i]);
            dMeter2Info_getString(i_stringID, text->getStringPtr(), NULL);
        }
    }

    if (mpTouchArea[i_no] != NULL) {
        mpTouchArea[i_no]->paneTrans(i_posX, i_posY);
    }
    if (i_no == 2) {
        mpTouchItemText->paneTrans(i_posX, i_posY);
    }
    if (mpTouchText[i_no] != NULL) {
        mpTouchText[i_no]->paneTrans(g_drawHIO.mDpadMAPPosX, g_drawHIO.mDpadMAPPosY);
        mpTouchText[i_no]->scale(g_drawHIO.mDpadMAPScale, g_drawHIO.mDpadMAPScale);
    }
}

// HD: scales a touch area; the item area takes the B button and its item with it.
void dMeter2Draw_c::setTouchButtonAlpha(int i_no, f32 i_scale) {
    if (i_no == 3) {
        field_0x834 = i_scale * mTouchButtonScale[i_no];
        mpRupeeKeyParent->scale(g_drawHIO.mRupeeKeyScale * field_0x834,
                                g_drawHIO.mRupeeKeyScale * field_0x834);
        return;
    }

    if (mpTouchArea[i_no] != NULL) {
        mpTouchArea[i_no]->scale(i_scale * mTouchButtonScale[i_no],
                                 i_scale * mTouchButtonScale[i_no]);
        if (i_no == 2) {
            mpTouchItemText->scale(i_scale * mTouchButtonScale[2], i_scale * mTouchButtonScale[2]);
        }
    }
    if (i_no == 2) {
        field_0x850 = i_scale * mTouchButtonScale[2] / g_drawHIO.mTouchAreaUnselectScale[2];
        mpItemB->scale(field_0x844 * field_0x850, field_0x844 * field_0x850);
        mpButtonB->scale(field_0x84c * field_0x850, field_0x84c * field_0x850);
        mpLightB->scale(field_0x848 * field_0x850, field_0x848 * field_0x850);
    }
}

void dMeter2Draw_c::setAlphaTouchButtonMin(int i_no) {
    if (mpTouchArea[i_no] == NULL) {
        return;
    }
    if (mpTouchArea[i_no]->getAlphaRate() != 0.0f) {
        mpTouchArea[i_no]->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMin(mpTouchArea[i_no], 5);
    }
    if (i_no == 2 && mpTouchItemText->getAlphaRate() != 0.0f) {
        mpTouchItemText->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMin(mpTouchItemText, 5);
    }
}

void dMeter2Draw_c::setAlphaTouchButtonMax(int i_no) {
    if (mpTouchArea[i_no] == NULL) {
        return;
    }
    if (mpTouchArea[i_no]->getAlphaRate() != g_drawHIO.mParentAlpha) {
        mpTouchArea[i_no]->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMax(mpTouchArea[i_no], 5);
    }
    if (i_no == 2 && mpTouchItemText->getAlphaRate() != g_drawHIO.mParentAlpha) {
        mpTouchItemText->setAlphaRate(g_drawHIO.mParentAlpha);
        setAlphaAnimeMax(mpTouchItemText, 5);
    }
}

// Between 0 and i_max - 1: half of the way from i_from to i_to and back again.
static u8 blinkColor(u8 i_from, u8 i_to, int i_frame, int i_max) {
    int step = i_frame < i_max / 2 ? i_frame : i_max - i_frame;
    return (i_to - i_from) * ((f32)step / (i_max * 0.5f)) + i_from;
}

static JUtility::TColor blinkColor(JUtility::TColor const& i_from, JUtility::TColor const& i_to,
                                   int i_frame, int i_max) {
    return JUtility::TColor(blinkColor(i_from.r, i_to.r, i_frame, i_max),
                            blinkColor(i_from.g, i_to.g, i_frame, i_max),
                            blinkColor(i_from.b, i_to.b, i_frame, i_max),
                            blinkColor(i_from.a, i_to.a, i_frame, i_max));
}

// HD: the touched area grows and blinks, the others go back to their normal size and colour.
void dMeter2Draw_c::setTouchButtonSelect(bool i_select) {
    for (int i = 0; i < 5; i++) {
        f32 scale;
        f32 text_alpha;
        JUtility::TColor black;
        JUtility::TColor white;

        if (i_select && i == mTouchStatus - 1) {
            if (mTouchBlinkTimer[i] == -1) {
                Z2GetAudioMgr()->seStart(Z2SE_POINT_ON_ICON, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
                dMeter2Info_set2DVibration();
            }
            if (mpTouchButton[i] != NULL) {
                if (mTouchBlinkTimer[i] == -1) {
                    Z2GetAudioMgr()->seStart(Z2SE_POINT_ON_ICON, NULL, 0, 0, 1.0f, 1.0f, -1.0f, -1.0f, 0);
                    dMeter2Info_set2DVibration();
                }
                int frame = mTouchBlinkTimer[i] + 1;
                if (frame >= g_drawHIO.mTouchAreaSelectFrameNum) {
                    frame = 0;
                }
                mTouchBlinkTimer[i] = frame;
                black = blinkColor(g_drawHIO.mTouchAreaSelectBlack[0], g_drawHIO.mTouchAreaSelectBlack[1],
                                   frame, g_drawHIO.mTouchAreaSelectFrameNum);
                white = blinkColor(g_drawHIO.mTouchAreaSelectWhite[0], g_drawHIO.mTouchAreaSelectWhite[1],
                                   frame, g_drawHIO.mTouchAreaSelectFrameNum);
            } else {
                mTouchBlinkTimer[i] = 1;
            }
            scale = g_drawHIO.mTouchAreaSelectScale[i];
            text_alpha = 255.0f;
        } else {
            mTouchBlinkTimer[i] = -1;
            black = g_drawHIO.mTouchAreaSelectBlack[2];
            white = g_drawHIO.mTouchAreaSelectWhite[2];
            scale = g_drawHIO.mTouchAreaUnselectScale[i];
            text_alpha = 0.0f;
        }

        if (mpTouchButton[i] != NULL) {
            if (i == 0) {
                black.a = 0;
            }
            ((J2DPicture*)mpTouchButton[i]->getPanePtr())->setBlackWhite(black, white);
            if (mpTouchButtonLight[i] != NULL) {
                ((J2DPicture*)mpTouchButtonLight[i]->getPanePtr())->setBlackWhite(black, white);
            }
        }

        if (scale != mTouchButtonScale[i]) {
            cLib_addCalc2(&mTouchButtonScale[i], scale, 0.4f, 0.5f);
            if (fabsf(mTouchButtonScale[i] - scale) < 0.1f) {
                mTouchButtonScale[i] = scale;
            }
        }
        if (i == 2 && text_alpha != field_0x838) {
            field_0x838 = text_alpha;
        }
    }
}

// HD: counts the frames of drawItemBMove, then the B button shows the new item.
void dMeter2Draw_c::moveItemB() {
    if (mItemBMoveTimer <= 0 || mItemBMoveTimer > 4) {
        return;
    }
    if (mItemBMoveTimer + 1 < 5) {
        mItemBMoveTimer++;
        return;
    }
    mItemBMoveTimer = 0;
    mpItemB->show();
    OS_REPORT("chageTextureItemB2 =============> %d, %d", mSelectItemB, dComIfGp_getSelectItem(SELECT_B_e));

    if (dComIfGp_getSelectItem(SELECT_B_e) != dItemNo_NONE_e) {
        mpItemB->show();
        changeTextureItemB(dComIfGp_getSelectItem(SELECT_B_e));
    } else {
        mpItemB->hide();
    }
    mpItemB->getPanePtr()->rotate(mpItemB->getSizeX() * 0.5f, mpItemB->getSizeY() * 0.5f, ROTATE_Z,
                                  mItemParams[SELECT_B_e].rotation);
    field_0x844 = mItemParams[SELECT_B_e].scale;
    mpItemB->scale(field_0x844 * field_0x850, field_0x844 * field_0x850);

    int pos_no = dComIfGp_getSelectItem(SELECT_B_e) == 0x58 ? 2 : 0;
    mpItemB->paneTrans(field_0x7e0 + (g_drawHIO.mButtonBItemPosX[pos_no] + field_0x7f0) +
                           mItemParams[SELECT_B_e].pos_x,
                       field_0x7e4 + (g_drawHIO.mButtonBItemPosY[pos_no] + field_0x7f4) +
                           mItemParams[SELECT_B_e].pos_y);
    if (mItemPikari[SELECT_B_e] == 0.0f) {
        mItemPikari[SELECT_B_e] = 18.0f - g_drawHIO.mItemBPikariAnimSpeed;
    }
}

// HD: the wolf has no items: its three buttons take the place of the item buttons.
void dMeter2Draw_c::hideItemButtons() {
    static u64 const item_tag[] = {MULTI_CHAR('itmBtn_3'), MULTI_CHAR('itmBtn_4'),
                                   MULTI_CHAR('itemBox3'), MULTI_CHAR('itemBox4')};
    for (int i = 0; i < 4; i++) {
        mpScreen->search(item_tag[i])->hide();
    }
    mpScreen->search(MULTI_CHAR('L_btn'))->show();
    mpJujiI[0]->hide();
    mpScreen->search(MULTI_CHAR('cont_ju3'))->hide();
    mpScreen->search(MULTI_CHAR('cont_ju4'))->hide();
    mpSmellPane->show();
    mpWolfAttackPane[0]->show();
    mpWolfAttackPane[1]->show();
    mpWolfDigPane[0]->show();
    mpWolfDigPane[1]->show();
    mpScreen->search(MULTI_CHAR('atkBtnCP'))->show();
}

void dMeter2Draw_c::showItemButtons() {
    static u64 const item_tag[] = {MULTI_CHAR('itmBtn_3'), MULTI_CHAR('itmBtn_4'),
                                   MULTI_CHAR('itemBox3'), MULTI_CHAR('itemBox4')};
    for (int i = 0; i < 4; i++) {
        mpScreen->search(item_tag[i])->show();
    }
    mpScreen->search(MULTI_CHAR('L_btn'))->show();
    mpJujiI[0]->show();
    mpScreen->search(MULTI_CHAR('cont_ju3'))->show();
    mpScreen->search(MULTI_CHAR('cont_ju4'))->show();
    mpSmellPane->hide();
    mpWolfAttackPane[0]->hide();
    mpWolfAttackPane[1]->hide();
    mpWolfDigPane[0]->hide();
    mpWolfDigPane[1]->hide();
}

// HD: the text of the button that is touched on the GamePad
void dMeter2Draw_c::drawButtonTouch(u8 i_action, f32 i_posX, f32 i_posY, f32) {
    field_0x7f8[0] = i_posX;
    field_0x7f8[1] = i_posY;

    char* str = getActionString(i_action, 0, NULL);
    if (*str != 0) {
        mpPointingText->show();
    } else {
        mpPointingText->hide();
    }

    static u64 const tag[10] = {
        MULTI_CHAR('info_ar0'), MULTI_CHAR('info_ar1'), MULTI_CHAR('info_ar2'), MULTI_CHAR('info_ar3'),
        MULTI_CHAR('info_ar4'), MULTI_CHAR('info_ar5'), MULTI_CHAR('info_ar6'), MULTI_CHAR('info_ar7'),
        MULTI_CHAR('info_ar8'), MULTI_CHAR('info_ar9'),
    };
    if (mpPointingText != NULL) {
        for (int i = 0; i < 10; i++) {
            strcpy(((J2DTextBox*)mpPointingScreen->search(tag[i]))->getStringPtr(), str);
        }
    }
}

// HD: the four arrows around the items on the GamePad blink as long as one of them can be used
void dMeter2Draw_c::setButtonIconHdAlpha(u32 i_status, u32 i_isOpen) {
    static const u32 l_button[3] = {4, 8, 0x10};
    bool isSmooth[4] = {true, true, true, true};
    f32 alpha[4] = {1.0f, 1.0f, 1.0f, 1.0f};

    int itemNum = 0;
    if (i_status & 0x1000000) {
        for (int i = 0; i < 24; i++) {
            if (dComIfGs_getLineUpItem(i) != 0xFF) {
                itemNum++;
            }
        }
    }

    for (int i = 0; i < 3; i++) {
        if (i_status & 0x1000000) {
            if (i_isOpen == 0 && itemNum >= 2) {
                isSmooth[i] = false;
            } else {
                alpha[i] = 0.0f;
            }
        } else if (!dMeter2Info_isUseButton(l_button[i])) {
            getFishingType();
            alpha[i] = 0.0f;
        }
    }

    /* dSv_event_flag_c::M_067 - Main Event - Midna riding / not riding (ON == riding) */
    if (getCanoeFishing() || !dComIfGs_isEventBit(0x0C10) || !dMeter2Info_isUseButton(0x800)) {
        alpha[3] = 0.0f;
    }

    f32 blink = 0.0f;
    if (alpha[0] != 0.0f || alpha[1] != 0.0f || alpha[2] != 0.0f || alpha[3] != 0.0f) {
        int timer = field_0x870 + 1;
        if (timer >= g_drawHIO.field_0x422 + g_drawHIO.field_0x424) {
            timer = 0;
        }
        field_0x870 = timer;

        if (field_0x870 < g_drawHIO.field_0x422) {
            blink = (f32)field_0x870 / (f32)g_drawHIO.field_0x422;
        } else {
            blink = (f32)(g_drawHIO.field_0x422 + g_drawHIO.field_0x424 - field_0x870) / (f32)g_drawHIO.field_0x424;
        }
    } else if (field_0x870 != 0) {
        field_0x870 = 0;
    }

    f32 rate = mpButtonXY[2]->getAlphaRate() * mpTouchArea[2]->getAlphaRate() * mpButtonParent->getAlphaRate();
    for (int i = 0; i < 4; i++) {
        if (!isSmooth[i]) {
            alpha[i] = blink;
            mTouchArrowAlpha[i] = blink;
        } else if (alpha[i] != mTouchArrowAlpha[i]) {
            cLib_addCalc2(&mTouchArrowAlpha[i], alpha[i], 0.4f, 0.5f);
            if (fabsf(mTouchArrowAlpha[i] - alpha[i]) < 0.1f) {
                mTouchArrowAlpha[i] = alpha[i];
            }
        }
        mpTouchArrow[i]->setAlphaRate(mTouchArrowAlpha[i] * rate);
    }
}
