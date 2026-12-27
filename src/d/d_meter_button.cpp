/**
 * d_meter_button.cpp
 * UI Button handling
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_meter_button.h"
#include "d/d_timer.h"
#include "d/d_map_gx.h"
#include "JSystem/J2DGraph/J2DGrafContext.h"
#include "d/actor/d_a_player.h"
#include "d/d_meter2.h"
#include "d/d_meter2_draw.h"
#include "d/d_meter2_info.h"
#include "d/d_meter_HIO.h"
#include "d/d_msg_object.h"
#include "d/d_msg_out_font.h"
#include "d/d_msg_string.h"
#include "d/d_pane_class.h"
#include <cstring>

#if VERSION == VERSION_GCN_JPN
#define STR_BUF_LEN 528
#else
#define STR_BUF_LEN 512
#endif

// HD: which texts the game shows is known at run time, the pictures have panes for both
static bool isJapaneseText() {
    return g_dComIfG_gameInfo.play.getLanguage() == 0;
}

static u8 getNunDirection() {
    return g_dComIfG_gameInfo.play.mItemInfo.field_0x4ef0;
}

static u8 getRemoConDirection() {
    return g_dComIfG_gameInfo.play.mItemInfo.field_0x4ef2;
}

dMeterButton_c::dMeterButton_c() {
    _create();
}

dMeterButton_c::~dMeterButton_c() {
    _delete();
}

int dMeterButton_c::_create() {
    OS_REPORT("dMeterButton_c::_create\n");
    screenInitButton();
    screenInitText();
    return cPhs_COMPLEATE_e;
}

int dMeterButton_c::_execute(u32 i_flags, bool i_drawA, bool i_drawB, bool i_drawR, bool i_drawZ,
                             bool i_draw3D, bool i_drawC, bool i_drawS, bool i_drawX, bool i_drawY,
                             bool i_drawNun, bool i_drawRemo, bool i_drawRemo2, bool i_drawAR,
                             bool i_draw3DB, bool i_drawNURE, bool i_drawReel, bool i_drawReel2,
                             bool i_drawAB, bool i_drawTate, bool i_drawNunZ, bool i_drawNunC,
                             bool i_drawHd, bool i_drawBin) {
    updateButton();
    updateText(i_flags);
    mButtonShowBit = 0;

    if (dComIfGs_isTmpBit((u16)dSv_event_tmp_flag_c::tempBitLabels[49]) && !dMsgObject_isTalkNowCheck())
    {
        i_flags &= ~0x4000;
    }

    bool draw_a = alphaAnimeButtonA(i_flags, i_drawA);
    bool draw_b = alphaAnimeButtonB(i_flags, i_drawB);
    bool draw_r = alphaAnimeButtonR(i_flags, i_drawR);
    bool draw_z = alphaAnimeButtonZ(i_flags, i_drawZ);
    bool draw_3d = alphaAnimeButton3D(i_flags, i_draw3D);
    bool draw_c = alphaAnimeButtonC(i_flags, i_drawC);
    bool draw_s = alphaAnimeButtonS(i_flags, i_drawS);
    bool draw_x = alphaAnimeButtonX(i_flags, i_drawX);
    bool draw_y = alphaAnimeButtonY(i_flags, i_drawY);
    bool draw_nun = alphaAnimeButtonNun(i_flags, i_drawNun);
    bool draw_remo = alphaAnimeButtonRemo(i_flags, i_drawRemo);
    bool draw_remo2 = alphaAnimeButtonRemo2(i_flags, i_drawRemo2);
    bool draw_ar = alphaAnimeButtonAR(i_flags, i_drawAR);
    bool draw_3db = alphaAnimeButton3DB(i_flags, i_draw3DB);
    bool draw_nure = alphaAnimeButtonNURE(i_flags, i_drawNURE);
    bool draw_reel = alphaAnimeButtonReel(i_flags, i_drawReel);
    bool draw_reel2 = alphaAnimeButtonReel2(i_flags, i_drawReel2);
    bool draw_ab = alphaAnimeButtonAB(i_flags, i_drawAB);
    bool draw_tate = alphaAnimeButtonTate(i_flags, i_drawTate);
    bool draw_nunZ = alphaAnimeButtonNunZ(i_flags, i_drawNunZ);
    bool draw_nunC = alphaAnimeButtonNunC(i_flags, i_drawNunC);
    bool draw_bin = alphaAnimeButtonBin(i_flags, i_drawBin);
    bool draw_hd = alphaAnimeButtonHd(i_flags, i_drawHd);
    pikariCheck();

    for (int i = 0; i < BUTTON_NUM; i++) {
        if (mButtonTimers[i] > 0) {
            mButtonTimers[i]--;
        }
    }

    for (int i = 0; i < 2; i++) {
        if ((draw_a && mShowButton[i] == BUTTON_A_e) || (draw_b && mShowButton[i] == BUTTON_B_e) ||
            (draw_r && mShowButton[i] == BUTTON_R_e) || (draw_z && mShowButton[i] == BUTTON_Z_e) ||
            // HD: the text stays away while the hint for changing the view is there
            (draw_3d && mShowButton[i] == BUTTON_3D_e && !dComIfGp_is3DSetFlag(8)) ||
            (draw_c && mShowButton[i] == BUTTON_C_e) || (draw_s && mShowButton[i] == BUTTON_S_e) ||
            (draw_x && mShowButton[i] == BUTTON_X_e) || (draw_y && mShowButton[i] == BUTTON_Y_e) ||
            (draw_nun && mShowButton[i] == BUTTON_NUN_e) ||
            (draw_remo && mShowButton[i] == BUTTON_REMO_e) ||
            (draw_remo2 && mShowButton[i] == BUTTON_REMO2_e) ||
            (draw_ar && mShowButton[i] == BUTTON_AR_e) ||
            (draw_3db && mShowButton[i] == BUTTON_3DB_e) ||
            (draw_nure && mShowButton[i] == BUTTON_NURE_e) ||
            (draw_reel && mShowButton[i] == BUTTON_REEL_e) ||
            (draw_reel2 && mShowButton[i] == BUTTON_REEL2_e) ||
            (draw_ab && mShowButton[i] == BUTTON_AB_e) ||
            (draw_tate && mShowButton[i] == BUTTON_TATE_e) ||
            (draw_nunZ && mShowButton[i] == BUTTON_NUNZ_e) ||
            (draw_nunC && mShowButton[i] == BUTTON_NUNC_e) ||
            (draw_hd && mShowButton[i] == BUTTON_HD_e) ||
            (draw_bin && mShowButton[i] == BUTTON_BIN_e))
        {
            setAlphaButtonOAnimeMax(i);
        } else {
            setAlphaButtonOAnimeMin(i);
        }
    }

    if (field_0x518 != 0xFF && ((draw_a && mShowButton[field_0x518] == BUTTON_A_e) ||
                                (draw_b && mShowButton[field_0x518] == BUTTON_B_e) ||
                                (draw_r && mShowButton[field_0x518] == BUTTON_R_e) ||
                                (draw_z && mShowButton[field_0x518] == BUTTON_Z_e) ||
                                (draw_3d && mShowButton[field_0x518] == BUTTON_3D_e) ||
                                (draw_c && mShowButton[field_0x518] == BUTTON_C_e) ||
                                (draw_s && mShowButton[field_0x518] == BUTTON_S_e) ||
                                (draw_x && mShowButton[field_0x518] == BUTTON_X_e) ||
                                (draw_y && mShowButton[field_0x518] == BUTTON_Y_e) ||
                                (draw_nun && mShowButton[field_0x518] == BUTTON_NUN_e) ||
                                (draw_remo && mShowButton[field_0x518] == BUTTON_REMO_e) ||
                                (draw_remo2 && mShowButton[field_0x518] == BUTTON_REMO2_e) ||
                                (draw_ar && mShowButton[field_0x518] == BUTTON_AR_e) ||
                                (draw_3db && mShowButton[field_0x518] == BUTTON_3DB_e) ||
                                (draw_nure && mShowButton[field_0x518] == BUTTON_NURE_e) ||
                                (draw_reel && mShowButton[field_0x518] == BUTTON_REEL_e) ||
                                (draw_reel2 && mShowButton[field_0x518] == BUTTON_REEL2_e) ||
                                (draw_ab && mShowButton[field_0x518] == BUTTON_AB_e) ||
                                (draw_tate && mShowButton[field_0x518] == BUTTON_TATE_e) ||
                                (draw_nunZ && mShowButton[field_0x518] == BUTTON_NUNZ_e) ||
                                (draw_nunC && mShowButton[field_0x518] == BUTTON_NUNC_e) ||
                                (draw_hd && mShowButton[field_0x518] == BUTTON_HD_e) ||
                                (draw_bin && mShowButton[field_0x518] == BUTTON_BIN_e)))
    {
        setAlphaIconAnimeMax();
    } else {
        setAlphaIconAnimeMin();
    }

    if (i_draw3D) {
        u8 dir_3D = dComIfGp_get3DDirection();

        if (dir_3D & DIR_LEFT_e) {
            if (!mpButtonScreen->search(MULTI_CHAR('yaji_l_n'))->isVisible()) {
                mpButtonScreen->search(MULTI_CHAR('yaji_l_n'))->show();
            }
        } else if (mpButtonScreen->search(MULTI_CHAR('yaji_l_n'))->isVisible() == true) {
            mpButtonScreen->search(MULTI_CHAR('yaji_l_n'))->hide();
        }

        if (dir_3D & DIR_UP_e) {
            if (!mpButtonScreen->search(MULTI_CHAR('yaji_u_n'))->isVisible()) {
                mpButtonScreen->search(MULTI_CHAR('yaji_u_n'))->show();
            }
        } else if (mpButtonScreen->search(MULTI_CHAR('yaji_u_n'))->isVisible() == true) {
            mpButtonScreen->search(MULTI_CHAR('yaji_u_n'))->hide();
        }

        if (dir_3D & DIR_DOWN_e) {
            if (!mpButtonScreen->search(MULTI_CHAR('yaji_d_n'))->isVisible()) {
                mpButtonScreen->search(MULTI_CHAR('yaji_d_n'))->show();
            }
        } else if (mpButtonScreen->search(MULTI_CHAR('yaji_d_n'))->isVisible() == true) {
            mpButtonScreen->search(MULTI_CHAR('yaji_d_n'))->hide();
        }

        if (dir_3D & DIR_RIGHT_e) {
            if (!mpButtonScreen->search(MULTI_CHAR('yaji_r_n'))->isVisible()) {
                mpButtonScreen->search(MULTI_CHAR('yaji_r_n'))->show();
            }
        } else if (mpButtonScreen->search(MULTI_CHAR('yaji_r_n'))->isVisible() == true) {
            mpButtonScreen->search(MULTI_CHAR('yaji_r_n'))->hide();
        }

        // HD: the same arrows of the hint for changing the view
        if (dComIfGp_is3DSetFlag(8)) {
            if (dir_3D & DIR_LEFT_e) {
                if (!mpViewChangeScreen->search(MULTI_CHAR('yaji_l_n'))->isVisible()) {
                    mpViewChangeScreen->search(MULTI_CHAR('yaji_l_n'))->show();
                }
            } else if (mpViewChangeScreen->search(MULTI_CHAR('yaji_l_n'))->isVisible() == true) {
                mpViewChangeScreen->search(MULTI_CHAR('yaji_l_n'))->hide();
            }

            if (dir_3D & DIR_UP_e) {
                if (!mpViewChangeScreen->search(MULTI_CHAR('yaji_u_n'))->isVisible()) {
                    mpViewChangeScreen->search(MULTI_CHAR('yaji_u_n'))->show();
                }
            } else if (mpViewChangeScreen->search(MULTI_CHAR('yaji_u_n'))->isVisible() == true) {
                mpViewChangeScreen->search(MULTI_CHAR('yaji_u_n'))->hide();
            }

            if (dir_3D & DIR_DOWN_e) {
                if (!mpViewChangeScreen->search(MULTI_CHAR('yaji_d_n'))->isVisible()) {
                    mpViewChangeScreen->search(MULTI_CHAR('yaji_d_n'))->show();
                }
            } else if (mpViewChangeScreen->search(MULTI_CHAR('yaji_d_n'))->isVisible() == true) {
                mpViewChangeScreen->search(MULTI_CHAR('yaji_d_n'))->hide();
            }

            if (dir_3D & DIR_RIGHT_e) {
                if (!mpViewChangeScreen->search(MULTI_CHAR('yaji_r_n'))->isVisible()) {
                    mpViewChangeScreen->search(MULTI_CHAR('yaji_r_n'))->show();
                }
            } else if (mpViewChangeScreen->search(MULTI_CHAR('yaji_r_n'))->isVisible() == true) {
                mpViewChangeScreen->search(MULTI_CHAR('yaji_r_n'))->hide();
            }
        }
    }

    // HD: the directions of the C stick are red marks on the cross
    if (i_drawC) {
        u8 dir_c = dComIfGp_getCStickDirection();
        field_0x519[1] = (dir_c & DIR_LEFT_e) ? 1 : 0;
        field_0x519[0] = (dir_c & DIR_UP_e) ? 1 : 0;
        field_0x519[2] = (dir_c & DIR_DOWN_e) ? 1 : 0;
        field_0x519[3] = (dir_c & DIR_RIGHT_e) ? 1 : 0;
    }

    if (i_drawNun) {
        if (getNunDirection() == 0) {
            mpButtonScreen->search(MULTI_CHAR('ny_mae_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_kai_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_lr_n'))->show();
            mpButtonScreen->search(MULTI_CHAR('ny_ud_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_taten'))->hide();
        } else if (getNunDirection() == 1) {
            mpButtonScreen->search(MULTI_CHAR('ny_mae_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_kai_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_lr_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_ud_n'))->show();
            mpButtonScreen->search(MULTI_CHAR('ny_taten'))->hide();
        } else if (getNunDirection() == 2) {
            mpButtonScreen->search(MULTI_CHAR('ny_mae_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_kai_n'))->show();
            mpButtonScreen->search(MULTI_CHAR('ny_lr_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_ud_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_taten'))->hide();
        } else if (getNunDirection() == 3) {
            mpButtonScreen->search(MULTI_CHAR('ny_mae_n'))->show();
            mpButtonScreen->search(MULTI_CHAR('ny_kai_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_lr_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_ud_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_taten'))->hide();
        } else if (getNunDirection() == 5) {
            mpButtonScreen->search(MULTI_CHAR('ny_mae_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_kai_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_lr_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_ud_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_taten'))->show();
        } else {
            mpButtonScreen->search(MULTI_CHAR('ny_mae_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_kai_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_lr_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_ud_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ny_taten'))->hide();
        }
    }

    if (i_drawRemo) {
        if (getRemoConDirection() == 3) {
            mpButtonScreen->search(MULTI_CHAR('ry_awase'))->show();
            mpButtonScreen->search(MULTI_CHAR('ry_kaite'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_taosu'))->hide();
            mpButtonScreen->search(MULTI_CHAR('tski_n'))->hide();
        } else if (getRemoConDirection() == 2) {
            mpButtonScreen->search(MULTI_CHAR('ry_awase'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_kaite'))->show();
            mpButtonScreen->search(MULTI_CHAR('ry_taosu'))->hide();
            mpButtonScreen->search(MULTI_CHAR('tski_n'))->hide();
        } else if (getRemoConDirection() == 4) {
            mpButtonScreen->search(MULTI_CHAR('ry_awase'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_kaite'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_taosu'))->show();
            mpButtonScreen->search(MULTI_CHAR('tski_n'))->hide();
        } else if (getRemoConDirection() == 1) {
            mpButtonScreen->search(MULTI_CHAR('ry_awase'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_kaite'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_taosu'))->hide();
            mpButtonScreen->search(MULTI_CHAR('tski_n'))->show();
        } else {
            mpButtonScreen->search(MULTI_CHAR('ry_awase'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_kaite'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_taosu'))->hide();
            mpButtonScreen->search(MULTI_CHAR('tski_n'))->hide();
        }
    }

    if (i_drawAR) {
        if (getRemoConDirection() == 3) {
            mpButtonScreen->search(MULTI_CHAR('rytasy_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_tate1'))->show();
        } else if (getRemoConDirection() == 1) {
            mpButtonScreen->search(MULTI_CHAR('rytasy_n'))->show();
            mpButtonScreen->search(MULTI_CHAR('ry_tate1'))->hide();
        } else {
            mpButtonScreen->search(MULTI_CHAR('rytasy_n'))->hide();
            mpButtonScreen->search(MULTI_CHAR('ry_tate1'))->hide();
        }
    }

    for (int i = 0; i < 2; i++) {
        if (field_0x320[i] != 0.0f) {
            field_0x328[i] = field_0x320[i];
        } else {
            cLib_addCalc2(&field_0x328[i], field_0x320[i], 1.0f, 10.0f);

            if (std::fabs(field_0x328[i] - field_0x320[i]) < 0.1f) {
                field_0x328[i] = field_0x320[i];
            }
        }

        trans_button(i, field_0x328[i]);
    }
    return 1;
}

void dMeterButton_c::draw() {
    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();
    graf_ctx->setup2D();

    mpButtonScreen->draw(0.0f, 0.0f, graf_ctx);
    if (mpViewChangeScreen != NULL) {
        mpViewChangeScreen->draw(0.0f, 0.0f, graf_ctx);
    }

    if (dMeter2Info_isFloatingMessageWakuVisible()) {
        mpScreen->draw(0.0f, 0.0f, graf_ctx);
    }

    if (mMsgID != 0xFFFF) {
        char tmp_buf[0x400];
        strcpy(tmp_buf, static_cast<J2DTextBox*>(mpTm_c[0]->getPanePtr())->getStringPtr());
        mpTextScreen->draw(0.0f, 0.0f, graf_ctx);

        mpString_c->getString(mMsgID, static_cast<J2DTextBox*>(mpTm_c[0]->getPanePtr()), NULL, NULL,
                              NULL, isJapaneseText() ? 12 : 8);
        mpString_c->drawOutFont(static_cast<J2DTextBox*>(mpTm_c[0]->getPanePtr()), -1.0f);
        strcpy(static_cast<J2DTextBox*>(mpTm_c[0]->getPanePtr())->getStringPtr(), tmp_buf);
    }

    for (int i = 0; i < 2; i++) {
        bool var_r22 = 0;
        bool var_r23 = 0;

        if (mShowButton[i] == BUTTON_A_e && dComIfGp_isDoSetFlag(4)) {
            var_r23 = 1;

            if (field_0x4f6[i] == 0 && field_0x4fa[i] == 0) {
                field_0x314[i] = 18.0f - g_drawHIO.mEmpButton.mPikariRepeatHitAnimSpeed;
            }

            s16 temp_r6 = g_drawHIO.mEmpButton.mRepeatHitFrameNum;
            s16 temp_r6_2 = g_drawHIO.mEmpButton.mRepeatHitFrameNum / 2;
            field_0x4f6[i]++;

            if (field_0x4f6[i] >= temp_r6) {
                field_0x4f6[i] = 0;

                if (field_0x4fa[i] == 0) {
                    field_0x4fa[i] = 1;
                } else {
                    field_0x4fa[i] = 0;
                }
            }

            f32 var_f2;
            if (temp_r6_2 < field_0x4f6[i]) {
                var_f2 = (f32)field_0x4f6[i] / (f32)temp_r6_2;
            } else {
                var_f2 = (f32)(temp_r6 - field_0x4f6[i]) / (f32)temp_r6_2;
            }

            f32 temp_f0 = (g_drawHIO.mEmpButton.mRepeatHitScale - 1.0f) * var_f2 + 1.0f;
            mpButtonA->scale(mButtonAScale * temp_f0, mButtonAScale * temp_f0);
        } else if ((mShowButton[i] == BUTTON_A_e &&
                    (dComIfGp_getDoStatus() == 0x3B || dComIfGp_getDoStatus() == 0x3F ||
                     dComIfGp_getDoStatus() == 0x40) &&
                    dMeter2Info_isBlinkButton(1)) ||
                   (mShowButton[i] == BUTTON_HD_e && g_dComIfG_gameInfo.play.mItemInfo.mHdStatus == 0x3A &&
                    dMeter2Info_isBlinkButton(2)))
        {
            var_r22 = 1;
            if (field_0x314[i] <= 0.0f) {
                field_0x314[i] = 18.0f - g_drawHIO.mEmpButton.mPikariListenAnimSpeed;
            }
        }

        if (field_0x314[i] > 0.0f) {
            bool var_r3 = true;
            CPaneMgr* pane = NULL;
            bool hasPane = true;

            switch (mShowButton[i]) {
            case BUTTON_A_e:
                pane = mpButtonA;
                break;
            case BUTTON_B_e:
                pane = mpButtonB;
                break;
            case BUTTON_R_e:
                pane = mpButtonR;
                break;
            case BUTTON_Z_e:
                pane = mpButtonZ;
                break;
            case BUTTON_3D_e:
                pane = mpButton3D;
                var_r3 = !dComIfGp_is3DSetFlag(8);
                break;
            case BUTTON_C_e:
                pane = mpButtonC;
                break;
            case BUTTON_S_e:
                pane = mpButtonS;
                break;
            case BUTTON_X_e:
                pane = mpButtonX;
                break;
            case BUTTON_Y_e:
                pane = mpButtonY;
                break;
            case BUTTON_NUN_e:
                pane = mpButtonNun;
                break;
            case BUTTON_REMO_e:
                pane = mpButtonRemo;
                break;
            case BUTTON_REMO2_e:
                pane = mpButtonRemo2;
                break;
            case BUTTON_AR_e:
                pane = mpButtonAR;
                break;
            case BUTTON_3DB_e:
                pane = mpButton3DB;
                break;
            case BUTTON_NURE_e:
                pane = mpButtonNURE;
                break;
            case BUTTON_REEL_e:
                pane = mpButtonReel;
                break;
            case BUTTON_REEL2_e:
                pane = mpButtonReel2;
                break;
            case BUTTON_AB_e:
                pane = mpButtonAB;
                break;
            case BUTTON_TATE_e:
                pane = mpButtonTate;
                break;
            case BUTTON_NUNZ_e:
                pane = mpButtonNunZ;
                break;
            case BUTTON_NUNC_e:
                pane = mpButtonNunC;
                break;
            case BUTTON_HD_e:
                pane = mpButtonHd;
                break;
            case BUTTON_BIN_e:
                pane = mpButtonBin;
                break;
            default:
                hasPane = false;
                var_r3 = false;
                break;
            }

            Vec vtx;
            if (hasPane) {
                vtx = pane->getGlobalVtxCenter(true, 0);
            }

            // HD: the wide picture moves the buttons towards the sides, the flash follows
            f32 middle = (mDoGph_gInf_c::getMinXF() + (f32)mDoGph_gInf_c::getMaxX()) * 0.5f;
            vtx.x = (vtx.x - middle) * mDoGph_gInf_c::getInvScale() + middle;

            if (var_r3) {
                if (var_r22) {
                    if (field_0x314[i] == 18.0f) {
                        mDoAud_seStart(Z2SE_SY_HINT_BUTTON_BLINK, NULL, 0, 0);
                    }

                    if (daPy_getPlayerActorClass()->getSumouMode()) {
                        dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
                            vtx.x, vtx.y, &field_0x314[i], 1.8f,
                            g_drawHIO.mEmpButton.mPikariListenFrontOuter,
                            g_drawHIO.mEmpButton.mPikariListenFrontInner,
                            g_drawHIO.mEmpButton.mPikariListenBackOuter,
                            g_drawHIO.mEmpButton.mPikariListenBackInner,
                            g_drawHIO.mEmpButton.mPikariListenAnimSpeed, 3);
                    } else {
                        dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
                            vtx.x, vtx.y, &field_0x314[i],
                            g_drawHIO.mEmpButton.mPikariListenScale,
                            g_drawHIO.mEmpButton.mPikariListenFrontOuter,
                            g_drawHIO.mEmpButton.mPikariListenFrontInner,
                            g_drawHIO.mEmpButton.mPikariListenBackOuter,
                            g_drawHIO.mEmpButton.mPikariListenBackInner,
                            g_drawHIO.mEmpButton.mPikariListenAnimSpeed, 3);
                    }
                } else if (var_r23) {
                    dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
                        vtx.x, vtx.y, &field_0x314[i],
                        g_drawHIO.mEmpButton.mPikariRepeatHitScale,
                        g_drawHIO.mEmpButton.mPikariRepeatHitFrontOuter,
                        g_drawHIO.mEmpButton.mPikariRepeatHitFrontInner,
                        g_drawHIO.mEmpButton.mPikariRepeatHitBackOuter,
                        g_drawHIO.mEmpButton.mPikariRepeatHitBackInner,
                        g_drawHIO.mEmpButton.mPikariRepeatHitAnimSpeed, 0);
                } else if (isFastSet(i)) {
                    dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
                        vtx.x, vtx.y, &field_0x314[i], g_drawHIO.mEmpButton.mPikariFastScale,
                        g_drawHIO.mEmpButton.mPikariFastFrontOuter,
                        g_drawHIO.mEmpButton.mPikariFastFrontInner,
                        g_drawHIO.mEmpButton.mPikariFastBackOuter,
                        g_drawHIO.mEmpButton.mPikariFastBackInner,
                        g_drawHIO.mEmpButton.mPikariFastAnimSpeed, 0);
                } else {
                    dMeter2Info_getMeterClass()->getMeterDrawPtr()->drawPikari(
                        vtx.x, vtx.y, &field_0x314[i], g_drawHIO.mEmpButton.mPikariScale,
                        g_drawHIO.mEmpButton.mPikariFrontOuter,
                        g_drawHIO.mEmpButton.mPikariFrontInner,
                        g_drawHIO.mEmpButton.mPikariBackOuter,
                        g_drawHIO.mEmpButton.mPikariBackInner,
                        g_drawHIO.mEmpButton.mPikariAnimSpeed, 0);
                }
            }
        }
    }

    dMeter2Info_resetBlinkButton();
}

int dMeterButton_c::_delete() {
    dMeter2Info_resetFloatingMessage();

    if ((!dMsgObject_isFukidashiCheck() && !dMsgObject_getMsgObjectClass()->isMidonaTalkWait()) ||
        dMsgObject_getMsgObjectClass()->isPlaceMessage() ||
        dMsgObject_getMsgObjectClass()->isHowlMessage() ||
        dMsgObject_getMsgObjectClass()->isBossMessage() ||
        dMsgObject_getMsgObjectClass()->isBookMessage() ||
        dMsgObject_getMsgObjectClass()->isStaffMessage() ||
        dMsgObject_getMsgObjectClass()->isKanbanMessage() ||
        dMsgObject_getMsgObjectClass()->getFukiKind() == 0x11)
    {
        dComIfGp_getMsgArchive(1)->removeResourceAll();
        dComIfGp_getMsgCommonArchive()->removeResourceAll();
    } else if (dMsgObject_getMsgObjectClass()->isGetItemMessage()) {
        dComIfGp_getMsgArchive(1)->removeResourceAll();
    }

    mpHeap->free(mpFishingTex);
    mpFishingTex = NULL;

    delete mpButtonScreen;
    mpButtonScreen = NULL;

    if (mpViewChangeScreen != NULL) {
        delete mpViewChangeScreen;
        mpViewChangeScreen = NULL;
    }

    delete mpParent;
    mpParent = NULL;

    delete mpButtonA;
    mpButtonA = NULL;

    delete mpButtonB;
    mpButtonB = NULL;

    if (mpButtonR != NULL) {
        delete mpButtonR;
        mpButtonR = NULL;
    }

    if (mpButtonZ != NULL) {
        delete mpButtonZ;
        mpButtonZ = NULL;
    }

    if (mpMidona != NULL) {
        delete mpMidona;
        mpMidona = NULL;
    }

    for (int i = 0; i < 4; i++) {
        if (mpRed_c[i] != NULL) {
            delete mpRed_c[i];
            mpRed_c[i] = NULL;
        }
    }

    delete mpButton3D;
    mpButton3D = NULL;

    delete mpButtonC;
    mpButtonC = NULL;

    delete mpButtonS;
    mpButtonS = NULL;

    if (mpButtonX != NULL) {
        delete mpButtonX;
        mpButtonX = NULL;
    }

    if (mpButtonY != NULL) {
        delete mpButtonY;
        mpButtonY = NULL;
    }

    if (mpButtonNun != NULL) {
        delete mpButtonNun;
        mpButtonNun = NULL;
    }

    if (mpButtonRemo != NULL) {
        delete mpButtonRemo;
        mpButtonRemo = NULL;
    }

    if (mpButtonRemo2 != NULL) {
        delete mpButtonRemo2;
        mpButtonRemo2 = NULL;
    }

    if (mpButtonAR != NULL) {
        delete mpButtonAR;
        mpButtonAR = NULL;
    }

    if (mpButton3DB != NULL) {
        delete mpButton3DB;
        mpButton3DB = NULL;
    }

    if (mpButtonNURE != NULL) {
        delete mpButtonNURE;
        mpButtonNURE = NULL;
    }

    if (mpButtonReel != NULL) {
        delete mpButtonReel;
        mpButtonReel = NULL;
    }

    if (mpButtonReel2 != NULL) {
        delete mpButtonReel2;
        mpButtonReel2 = NULL;
    }

    if (mpButtonAB != NULL) {
        delete mpButtonAB;
        mpButtonAB = NULL;
    }

    if (mpButtonTate != NULL) {
        delete mpButtonTate;
        mpButtonTate = NULL;
    }

    if (mpButtonNunZ != NULL) {
        delete mpButtonNunZ;
        mpButtonNunZ = NULL;
    }

    if (mpButtonNunC != NULL) {
        delete mpButtonNunC;
        mpButtonNunC = NULL;
    }

    if (mpButtonBin != NULL) {
        delete mpButtonBin;
        mpButtonBin = NULL;
    }

    if (mpButtonZL != NULL) {
        delete mpButtonZL;
        mpButtonZL = NULL;
    }

    if (mpButtonHd != NULL) {
        delete mpButtonHd;
        mpButtonHd = NULL;
    }

    if (mpStickL != NULL) {
        delete mpStickL;
        mpStickL = NULL;
    }

    if (mpStickR != NULL) {
        delete mpStickR;
        mpStickR = NULL;
    }

    if (mpMidnaAll != NULL) {
        delete mpMidnaAll;
        mpMidnaAll = NULL;
    }

    for (int i = 0; i < 2; i++) {
        delete mpText[i];
        mpText[i] = NULL;
    }

    delete mpItem_c;
    mpItem_c = NULL;

    if (mpViewChange != NULL) {
        delete mpViewChange;
        mpViewChange = NULL;
    }

    delete mpScreen;
    mpScreen = NULL;

    delete mpFkAll_c;
    mpFkAll_c = NULL;

    delete mpFkRoot_c;
    mpFkRoot_c = NULL;

    delete mpTextScreen;
    mpTextScreen = NULL;

    delete mpTmRoot_c;
    mpTmRoot_c = NULL;

    for (int i = 0; i < 2; i++) {
        delete mpTm_c[i];
        mpTm_c[i] = NULL;

        if (mpTmRuby_c[i] != NULL) {
            delete mpTmRuby_c[i];
            mpTmRuby_c[i] = NULL;
        }
    }

    delete mpString_c;
    mpString_c = NULL;

    delete mpOutFont;
    mpOutFont = NULL;

    dComIfGp_getMeterButtonArchive()->removeResourceAll();
    return 1;
}

bool dMeterButton_c::alphaAnimeButtonA(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_A_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonAAnimeMin();
        offButtonShowBit(BUTTON_A_e);
    } else {
        setAlphaButtonAAnimeMax();
        onButtonShowBit(BUTTON_A_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonB(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_B_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || ((i_flags & 0x40) && dComIfGp_event_checkHind(4)) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonBAnimeMin();
        offButtonShowBit(BUTTON_B_e);
    } else {
        setAlphaButtonBAnimeMax();
        onButtonShowBit(BUTTON_B_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonR(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_R_e] > 0 ||
        #if DEBUG
        (i_flags & 0x80) ||
        #endif
        (i_flags & 0x40000000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(8)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonRAnimeMin();
        offButtonShowBit(BUTTON_R_e);
    } else {
        setAlphaButtonRAnimeMax();
        onButtonShowBit(BUTTON_R_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonZ(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_Z_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || ((i_flags & 0x40) && dComIfGp_event_checkHind(8)) ||
        (i_flags & 0x100) || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonZAnimeMin();
        offButtonShowBit(BUTTON_Z_e);
    } else {
        setAlphaButtonZAnimeMax();
        onButtonShowBit(BUTTON_Z_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButton3D(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_3D_e] > 0 || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButton3DAnimeMin();
        setAlphaButton3DVAnimeMin();
        offButtonShowBit(BUTTON_3D_e);
    } else {
        if (dComIfGp_is3DSetFlag(8)) {
            setAlphaButton3DAnimeMin();
            setAlphaButton3DVAnimeMax();
        } else {
            setAlphaButton3DAnimeMax();
            setAlphaButton3DVAnimeMin();
        }

        onButtonShowBit(BUTTON_3D_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonC(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_C_e] > 0 || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonCAnimeMin();
        offButtonShowBit(BUTTON_C_e);
    } else {
        setAlphaButtonCAnimeMax();
        onButtonShowBit(BUTTON_C_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonS(u32 i_flags, bool i_drawButton) {
    if (!i_drawButton || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20)) {
        setAlphaButtonSAnimeMin();
        offButtonShowBit(BUTTON_S_e);
    } else {
        setAlphaButtonSAnimeMax();
        onButtonShowBit(BUTTON_S_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonX(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_X_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) ||
        (i_flags & 0x100) || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonXAnimeMin();
        offButtonShowBit(BUTTON_X_e);
    } else {
        setAlphaButtonXAnimeMax();
        onButtonShowBit(BUTTON_X_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonY(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_Y_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) ||
        (i_flags & 0x100) || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonYAnimeMin();
        offButtonShowBit(BUTTON_Y_e);
    } else {
        setAlphaButtonYAnimeMax();
        onButtonShowBit(BUTTON_Y_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonNun(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_NUN_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) ||
        (i_flags & 0x100) || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonNunAnimeMin();
        offButtonShowBit(BUTTON_NUN_e);
    } else {
        setAlphaButtonNunAnimeMax();
        onButtonShowBit(BUTTON_NUN_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonRemo(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_REMO_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) ||
        (i_flags & 0x100) || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonRemoAnimeMin();
        offButtonShowBit(BUTTON_REMO_e);
    } else {
        setAlphaButtonRemoAnimeMax();
        onButtonShowBit(BUTTON_REMO_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonRemo2(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        mButtonTimers[BUTTON_REMO2_e] > 0 || (i_flags & 0x80) || (i_flags & 0x40000000) ||
        (i_flags & 0x1000) || ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) ||
        (i_flags & 0x100) || (i_flags & 8) || (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonRemo2AnimeMin();
        offButtonShowBit(BUTTON_REMO2_e);
    } else {
        setAlphaButtonRemo2AnimeMax();
        onButtonShowBit(BUTTON_REMO2_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonAR(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonARAnimeMin();
        offButtonShowBit(BUTTON_AR_e);
    } else {
        setAlphaButtonARAnimeMax();
        onButtonShowBit(BUTTON_AR_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButton3DB(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButton3DBAnimeMin();
        offButtonShowBit(BUTTON_3DB_e);
    } else {
        setAlphaButton3DBAnimeMax();
        onButtonShowBit(BUTTON_3DB_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonNURE(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonNUREAnimeMin();
        offButtonShowBit(BUTTON_NURE_e);
    } else {
        setAlphaButtonNUREAnimeMax();
        onButtonShowBit(BUTTON_NURE_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonReel(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonReelAnimeMin();
        offButtonShowBit(BUTTON_REEL_e);
    } else {
        setAlphaButtonReelAnimeMax();
        onButtonShowBit(BUTTON_REEL_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonReel2(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonReel2AnimeMin();
        offButtonShowBit(BUTTON_REEL2_e);
    } else {
        setAlphaButtonReel2AnimeMax();
        onButtonShowBit(BUTTON_REEL2_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonAB(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonABAnimeMin();
        offButtonShowBit(BUTTON_AB_e);
    } else {
        setAlphaButtonABAnimeMax();
        onButtonShowBit(BUTTON_AB_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonTate(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonTateAnimeMin();
        offButtonShowBit(BUTTON_TATE_e);
    } else {
        setAlphaButtonTateAnimeMax();
        onButtonShowBit(BUTTON_TATE_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonNunZ(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonNunZAnimeMin();
        offButtonShowBit(BUTTON_NUNZ_e);
    } else {
        setAlphaButtonNunZAnimeMax();
        onButtonShowBit(BUTTON_NUNZ_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonNunC(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonNunCAnimeMin();
        offButtonShowBit(BUTTON_NUNC_e);
    } else {
        setAlphaButtonNunCAnimeMax();
        onButtonShowBit(BUTTON_NUNC_e);
        return true;
    }

    return false;
}

// HD: new
bool dMeterButton_c::alphaAnimeButtonHd(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonHdAnimeMin();
        offButtonShowBit(BUTTON_HD_e);
    } else {
        setAlphaButtonHdAnimeMax();
        onButtonShowBit(BUTTON_HD_e);
        return true;
    }

    return false;
}

bool dMeterButton_c::alphaAnimeButtonBin(u32 i_flags, bool i_drawButton) {
    if ((i_flags & 0x4000) || dMsgObject_isTalkNowCheck() || !i_drawButton || (i_flags & 0x80) ||
        (i_flags & 0x40000000) || (i_flags & 0x1000) ||
        ((i_flags & 0x40) && dComIfGp_event_checkHind(1)) || (i_flags & 0x100) || (i_flags & 8) ||
        (i_flags & 0x10) || (i_flags & 0x20))
    {
        setAlphaButtonBinAnimeMin();
        offButtonShowBit(BUTTON_BIN_e);
    } else {
        setAlphaButtonBinAnimeMax();
        onButtonShowBit(BUTTON_BIN_e);
        return true;
    }

    return false;
}

void dMeterButton_c::screenInitButton() {
    static u64 const text_tag[] = {
        MULTI_CHAR('info_ar3'), MULTI_CHAR('info_ar4'), MULTI_CHAR('info_ar5'), MULTI_CHAR('info_ar6'),
    };

    static u64 const ftext_tag[] = {
        MULTI_CHAR('fnfo_a3'), MULTI_CHAR('fnfo_a4'), MULTI_CHAR('fnfo_a8'), MULTI_CHAR('fnfo_a9'),
    };

    static u64 const view_ftext_tag[] = {
        MULTI_CHAR('fnfo_ar3'), MULTI_CHAR('fnfo_ar4'), MULTI_CHAR('fnfo_ar5'), MULTI_CHAR('fnfo_ar6'),
    };

    mpButtonScreen = new J2DScreen();
    mpButtonScreen->setPriority("zelda_game_image_button_info_revo.blo", 0x20000,
                                dComIfGp_getMeterButtonArchive());
    dPaneClass_showNullPane(mpButtonScreen);

    // HD: the hint for changing the view is a screen of its own
    mpViewChangeScreen = new J2DScreen();
    mpViewChangeScreen->setPriority("zelda_view_change_guide.blo", 0x20000,
                                    dComIfGp_getMeterButtonArchive());

    mpParent = new CPaneMgr(mpButtonScreen, MULTI_CHAR('info_n'), 0, NULL);

    for (int i = 0; i < BUTTON_NUM; i++) {
        mButtonTransX[i] = 0.0f;
        mButtonTimers[i] = 0;
        field_0x330[i] = 0.0f;
        mButtonWidth[i] = 0.0f;
        mButtonCenterX[i] = 0.0f;
    }

    field_0x2d0 = 0.0f;
    field_0x2d4 = 0.0f;

    for (int i = 0; i < 2; i++) {
        field_0x208[i] = 0.0f;
        field_0x2c8[i] = 0.0f;
    }

    mButtonShowBit = 0;
    mParentCenterX = (FB_WIDTH_BASE / 2.0f) - mpParent->getInitCenterPosX();
    paneTrans(mpParent, mParentCenterX, 0.0f, 0xFF);

    mpButtonA = new CPaneMgr(mpButtonScreen, MULTI_CHAR('abtn_r_n'), 2, NULL);
    mpButtonA->setAlphaRate(0.0f);
    mpButtonA->show();

    mpButtonB = new CPaneMgr(mpButtonScreen, MULTI_CHAR('bbtn_r_n'), 2, NULL);
    mpButtonB->setAlphaRate(0.0f);
    mpButtonB->show();

    mpButtonR = new CPaneMgr(mpButtonScreen, MULTI_CHAR('r_btn_n'), 2, NULL);
    mpButtonR->setAlphaRate(0.0f);

    mpButton3D = new CPaneMgr(mpButtonScreen, MULTI_CHAR('asbtn_n'), 2, NULL);
    mpCrossPane = mpButtonScreen->search(MULTI_CHAR('as_btn'));
    mpCrossPane2 = mpButtonScreen->search(MULTI_CHAR('as_btn2'));
    mpButton3D->setAlphaRate(0.0f);
    mpButton3D->show();

    mpButtonScreen->search(MULTI_CHAR('yaji_l_n'))->hide();
    mpButtonScreen->search(MULTI_CHAR('yaji_u_n'))->hide();
    mpButtonScreen->search(MULTI_CHAR('yaji_d_n'))->hide();
    mpButtonScreen->search(MULTI_CHAR('yaji_r_n'))->hide();

    mpMidona = new CPaneMgr(mpButtonScreen, MULTI_CHAR('midona'), 0, NULL);
    if (!g_mapNotMirrored) {
        static_cast<J2DPicture*>(mpMidona->getPanePtr())->setMirror(J2DMirror_X);
    }
    mpMidona->getPanePtr()->show();

    mpRed_c[0] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('red_00'), 0, NULL);
    field_0x519[0] = 0;
    mpRed_c[1] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('red_01'), 0, NULL);
    field_0x519[1] = 0;
    mpRed_c[2] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('red_02'), 0, NULL);
    field_0x519[2] = 0;
    mpRed_c[3] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('red_03'), 0, NULL);
    field_0x519[3] = 0;

    mpButtonC = new CPaneMgr(mpButtonScreen, MULTI_CHAR('jujbtn_n'), 2, NULL);
    mpButtonC->setAlphaRate(0.0f);
    mpButtonC->show();

    mpButtonS = new CPaneMgr(mpButtonScreen, MULTI_CHAR('sbtn_n'), 2, NULL);
    mpButtonS->setAlphaRate(0.0f);

    mpButtonX = new CPaneMgr(mpButtonScreen, MULTI_CHAR('x_btn_n'), 2, NULL);
    mpButtonX->setAlphaRate(0.0f);

    mpButtonY = new CPaneMgr(mpButtonScreen, MULTI_CHAR('y_btn_n'), 2, NULL);
    mpButtonY->setAlphaRate(0.0f);

    mpButtonNun = new CPaneMgr(mpButtonScreen, MULTI_CHAR('nstick_n'), 2, NULL);
    mpButtonNun->setAlphaRate(0.0f);

    mpButtonRemo = new CPaneMgr(mpButtonScreen, MULTI_CHAR('rimoco_n'), 2, NULL);
    mpButtonRemo->setAlphaRate(0.0f);

    mpButtonRemo2 = new CPaneMgr(mpButtonScreen, MULTI_CHAR('action_n'), 2, NULL);
    mpButtonRemo2->setAlphaRate(0.0f);

    mpButtonAR = new CPaneMgr(mpButtonScreen, MULTI_CHAR('a_to_r_n'), 2, NULL);
    mpButtonAR->setAlphaRate(0.0f);

    mpButton3DB = NULL;

    mpButtonNURE = new CPaneMgr(mpButtonScreen, MULTI_CHAR('nu_re_n'), 2, NULL);
    mpButtonNURE->setAlphaRate(0.0f);

    mpButtonReel = new CPaneMgr(mpButtonScreen, MULTI_CHAR('n_kuru_n'), 2, NULL);
    mpButtonReel->setAlphaRate(0.0f);

    mpButtonReel2 = new CPaneMgr(mpButtonScreen, MULTI_CHAR('n_only_n'), 2, NULL);
    mpButtonReel2->setAlphaRate(0.0f);

    mpButtonAB = new CPaneMgr(mpButtonScreen, MULTI_CHAR('AB_null'), 2, NULL);
    mpButtonAB->setAlphaRate(0.0f);

    mpButtonTate = new CPaneMgr(mpButtonScreen, MULTI_CHAR('tate_n'), 2, NULL);
    mpButtonTate->setAlphaRate(0.0f);

    mpButtonNunZ = new CPaneMgr(mpButtonScreen, MULTI_CHAR('z_btn_n'), 2, NULL);
    mpButtonNunZ->setAlphaRate(0.0f);

    mpButtonNunC = new CPaneMgr(mpButtonScreen, MULTI_CHAR('c_btn_n'), 2, NULL);
    mpButtonNunC->setAlphaRate(0.0f);

    mpButtonZL = new CPaneMgr(mpButtonScreen, MULTI_CHAR('zl_btn_n'), 2, NULL);
    mpButtonZL->setAlphaRate(0.0f);

    mpButtonHd = new CPaneMgr(mpButtonScreen, MULTI_CHAR('zr_btn_n'), 2, NULL);
    mpButtonHd->setAlphaRate(0.0f);

    mpStickL = new CPaneMgr(mpButtonScreen, MULTI_CHAR('ls_btn_n'), 2, NULL);
    mpStickL->setAlphaRate(0.0f);

    mpStickR = new CPaneMgr(mpButtonScreen, MULTI_CHAR('rs_btn_n'), 2, NULL);
    mpStickR->setAlphaRate(0.0f);

    mpButtonZ = new CPaneMgr(mpButtonScreen, MULTI_CHAR('l_btn_n'), 2, NULL);
    mpButtonZ->setAlphaRate(0.0f);
    mpButtonZ->show();

    mpMidnaAll = new CPaneMgr(mpButtonScreen, MULTI_CHAR('midna_n'), 2, NULL);
    mpMidnaAll->setAlphaRate(0.0f);

    mpButtonScreen->search(MULTI_CHAR('m_btn_n'))->hide();
    mpButtonScreen->search(MULTI_CHAR('p_btn_n'))->hide();
    mpButtonScreen->search(MULTI_CHAR('a_btn_n'))->hide();
    mpButtonScreen->search(MULTI_CHAR('b_btn_n'))->hide();

    mpButtonBin = new CPaneMgr(mpButtonScreen, MULTI_CHAR('bottl_n'), 2, NULL);
    mpButtonBin->setAlphaRate(0.0f);

    mpText[0] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('text_n'), 2, NULL);
    mpText[0]->setAlphaRate(0.0f);

    mpText[1] = new CPaneMgr(mpButtonScreen, MULTI_CHAR('text2_n'), 2, NULL);
    mpText[1]->setAlphaRate(0.0f);

    mpItem_c = new CPaneMgr(mpButtonScreen, MULTI_CHAR('fishing'), 0, NULL);
    mpItem_c->setAlphaRate(0.0f);

    mpHeap = mDoExt_getCurrentHeap();
    mpFishingTex = mpHeap->alloc(0x10000, 0x20);

    u8 fishing_item = dComIfGs_getItem(SLOT_20, false);
    if (dMeter2Info_getMeterClass()->getMeterDrawPtr()->getCanoeFishing()) {
        fishing_item = dItemNo_LURE_ROD_e;
    } else if (fishing_item == dItemNo_NONE_e) {
        fishing_item = dItemNo_FISHING_ROD_1_e;
    }

    dMeter2Info_readItemTexture(fishing_item, false, mpFishingTex,
                                static_cast<J2DPicture*>(mpItem_c->getPanePtr()), NULL, NULL, NULL,
                                NULL, NULL, NULL, -1);
    field_0x518 = 0xFF;

    for (int i = 0; i < 4; i++) {
        if (isJapaneseText()) {
            mpTextBox[i] = (J2DTextBox*)mpButtonScreen->search(text_tag[i]);
            mpButtonScreen->search(ftext_tag[i])->hide();
        } else {
            mpTextBox[i] = (J2DTextBox*)mpButtonScreen->search(ftext_tag[i]);
            mpButtonScreen->search(text_tag[i])->hide();
        }

        mpTextBox[i]->setFont(mDoExt_getMesgFont());
        mpTextBox[i]->setString(32, "");
    }

    field_0x38c = mpTextBox[0]->getWidth();
    field_0x390 = mpTextBox[0]->getBounds().i.x;

    for (int i = 0; i < 2; i++) {
        strcpy(mButtonText[i], "");
        field_0x314[i] = 0.0f;
        mShowButton[i] = BUTTON_NONE_e;
        field_0x320[i] = 0.0f;
        field_0x328[i] = 0.0f;
        field_0x516[i] = 0;
        field_0x4f6[i] = 0;
        field_0x4fa[i] = 0;
    }

    mpViewChange = new CPaneMgr(mpViewChangeScreen, MULTI_CHAR('info_n'), 2, NULL);
    mpViewChange->setAlphaRate(0.0f);

    for (int i = 0; i < 4; i++) {
        if (isJapaneseText()) {
            mpViewChangeTextBox[i] = (J2DTextBox*)mpViewChangeScreen->search(text_tag[i]);
            mpViewChangeScreen->search(view_ftext_tag[i])->hide();
        } else {
            mpViewChangeTextBox[i] = (J2DTextBox*)mpViewChangeScreen->search(view_ftext_tag[i]);
            mpViewChangeScreen->search(text_tag[i])->hide();
        }

        mpViewChangeTextBox[i]->setFont(mDoExt_getMesgFont());
        mpViewChangeTextBox[i]->setString(32, "");
    }

    mVtxCenterA = mpButtonA->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_A_e] = mVtxCenterA.x;

    mVtxCenterB = mpButtonB->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_B_e] = mVtxCenterB.x;

    mVtxCenterR = mpButtonR->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_R_e] = mVtxCenterR.x;

    mVtxCenter3D = mpButton3D->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_3D_e] = mVtxCenter3D.x;

    mVtxCenterZ = mpButtonZ->getGlobalVtxCenter(true, 0);
    {
        CPaneMgr pane;
        Mtx z_mtx, midona_mtx;
        Vec z_left = pane.getGlobalVtx(mpButtonZ->getPanePtr(), &z_mtx, 0, true, 0);
        Vec z_right = pane.getGlobalVtx(mpButtonZ->getPanePtr(), &z_mtx, 3, true, 0);
        Vec midona_left = pane.getGlobalVtx(mpMidona->getPanePtr(), &midona_mtx, 0, true, 0);
        Vec midona_right = pane.getGlobalVtx(mpMidona->getPanePtr(), &midona_mtx, 3, true, 0);

        f32 left = z_left.x > midona_left.x ? midona_left.x : z_left.x;
        f32 right = z_right.x > midona_right.x ? z_right.x : midona_right.x;
        field_0x2d0 = (left + right) / 2;
        field_0x2d4 = mVtxCenterZ.x;
        mButtonCenterX[BUTTON_Z_e] = mVtxCenterZ.x;
    }

    mVtxCenterC = mpButtonC->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_C_e] = mVtxCenterC.x;

    mVtxCenterS = mpButtonS->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_S_e] = mVtxCenterS.x;

    mVtxCenterNun = mpButtonNun->getGlobalVtxCenter(true, 0);
    mVtxCenterRemo = mpButtonRemo->getGlobalVtxCenter(true, 0);
    mVtxCenterRemo2 = mpButtonRemo2->getGlobalVtxCenter(true, 0);
    mVtxCenterAR = mpButtonAR->getGlobalVtxCenter(true, 0);
    mVtxCenterNURE = mpButtonNURE->getGlobalVtxCenter(true, 0);
    mVtxCenterReel = mpButtonReel->getGlobalVtxCenter(true, 0);
    mVtxCenterReel2 = mpButtonReel2->getGlobalVtxCenter(true, 0);
    mVtxCenterAB = mpButtonAB->getGlobalVtxCenter(true, 0);
    mVtxCenterTate = mpButtonTate->getGlobalVtxCenter(true, 0);
    mVtxCenterNunZ = mpButtonNunZ->getGlobalVtxCenter(true, 0);
    mVtxCenterNunC = mpButtonNunC->getGlobalVtxCenter(true, 0);

    mVtxCenterX = mpButtonX->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_X_e] = mVtxCenterX.x;
    mVtxCenterY = mpButtonY->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_X_e] = 0.0f;
    mButtonCenterX[BUTTON_Y_e] = 0.0f;

    mButtonCenterX[BUTTON_NUN_e] = mVtxCenterNun.x;
    mButtonCenterX[BUTTON_3DB_e] = 0.0f;
    mButtonCenterX[BUTTON_REEL_e] = mVtxCenterReel.x;
    mButtonCenterX[BUTTON_TATE_e] = mVtxCenterTate.x;
    mButtonCenterX[BUTTON_NUNZ_e] = mVtxCenterNunZ.x;
    if (mDoGph_gInf_c::isWide()) {
        mButtonCenterX[BUTTON_REMO_e] = mVtxCenterRemo.x + 15.0f;
        mButtonCenterX[BUTTON_REMO2_e] = mVtxCenterRemo2.x + 24.0f;
        mButtonCenterX[BUTTON_AR_e] = mVtxCenterAR.x + 22.0f;
        mButtonCenterX[BUTTON_NURE_e] = mVtxCenterNURE.x + 6.0f;
        mButtonCenterX[BUTTON_REEL2_e] = mVtxCenterReel2.x - 4.0f;
        mButtonCenterX[BUTTON_AB_e] = mVtxCenterAB.x + 8.0f;
        mButtonCenterX[BUTTON_NUNC_e] = mVtxCenterNunC.x - 6.0f;
    } else {
        mButtonCenterX[BUTTON_REMO_e] = mVtxCenterRemo.x;
        mButtonCenterX[BUTTON_REMO2_e] = mVtxCenterRemo2.x;
        mButtonCenterX[BUTTON_AR_e] = mVtxCenterAR.x;
        mButtonCenterX[BUTTON_NURE_e] = mVtxCenterNURE.x;
        mButtonCenterX[BUTTON_REEL2_e] = mVtxCenterReel2.x;
        mButtonCenterX[BUTTON_AB_e] = mVtxCenterAB.x;
        mButtonCenterX[BUTTON_NUNC_e] = mVtxCenterNunC.x;
    }

    mVtxCenterHd = mpButtonHd->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_HD_e] = mVtxCenterHd.x;

    mVtxCenterBin = mpButtonBin->getGlobalVtxCenter(true, 0);
    mButtonCenterX[BUTTON_BIN_e] = mVtxCenterBin.x;

    mVtxCenterText0 = mpText[0]->getGlobalVtxCenter(true, 0);
    mTextCenterX[0] = mVtxCenterText0.x;
    mVtxCenterText1 = mpText[1]->getGlobalVtxCenter(true, 0);
    mTextCenterX[1] = mVtxCenterText1.x;

    mParentPosX = 0.0f;
    mParentPosY = 0.0f;
    mParentScale = 1.0f;
    mButtonAPosX = 0.0f;
    mButtonAPosY = 0.0f;
    mButtonAScale = 1.0f;
    mButtonBPosX = 0.0f;
    mButtonBPosY = 0.0f;
    mButtonBScale = 1.0f;
    mButtonRPosX = 0.0f;
    mButtonRPosY = 0.0f;
    mButtonRScale = 1.0f;
    mButtonZPosX = 0.0f;
    mButtonZPosY = 0.0f;
    mButtonZScale = 1.0f;
    mButton3DPosX = 0.0f;
    mButton3DPosY = 0.0f;
    mButton3DScale = 1.0f;
    mButtonCPosX = 0.0f;
    mButtonCPosY = 0.0f;
    mButtonCScale = 1.0f;
    mButtonSPosX = 0.0f;
    mButtonSPosY = 0.0f;
    mButtonSScale = 1.0f;
    mButtonXPosX = 0.0f;
    mButtonXPosY = 0.0f;
    mButtonXScale = 1.0f;
    mButtonYPosX = 0.0f;
    mButtonYPosY = 0.0f;
    mButtonYScale = 1.0f;
    mButtonNunPosX = 0.0f;
    mButtonNunPosY = 0.0f;
    mButtonNunScale = 1.0f;
    mButtonRemoPosX = 0.0f;
    mButtonRemoPosY = 0.0f;
    mButtonRemoScale = 1.0f;
    mButtonRemo2PosX = 0.0f;
    mButtonRemo2PosY = 0.0f;
    mButtonRemo2Scale = 1.0f;
    mButtonARPosX = 0.0f;
    mButtonARPosY = 0.0f;
    mButtonARScale = 1.0f;
    mButton3DBPosX = 0.0f;
    mButton3DBPosY = 0.0f;
    mButton3DBScale = 1.0f;
    mButtonNUREPosX = 0.0f;
    mButtonNUREPosY = 0.0f;
    mButtonNUREScale = 1.0f;
    mButtonReelPosX = 0.0f;
    mButtonReelPosY = 0.0f;
    mButtonReelScale = 1.0f;
    mButtonReel2PosX = 0.0f;
    mButtonReel2PosY = 0.0f;
    mButtonReel2Scale = 1.0f;
    mButtonABPosX = 0.0f;
    mButtonABPosY = 0.0f;
    mButtonABScale = 1.0f;
    mButtonTatePosX = 0.0f;
    mButtonTatePosY = 0.0f;
    mButtonTateScale = 1.0f;
    mButtonNunZPosX = 0.0f;
    mButtonNunZPosY = 0.0f;
    mButtonNunZScale = 1.0f;
    mButtonNunCPosX = 0.0f;
    mButtonNunCPosY = 0.0f;
    mButtonNunCScale = 1.0f;
    mButtonBinPosX = 0.0f;
    mButtonBinPosY = 0.0f;
    mButtonBinScale = 1.0f;
    mViewChangePosX = 0.0f;
    mViewChangePosY = 0.0f;
    mViewChangeScale = 1.0f;
    mTextPosX[0] = mTextPosX[1] = 0.0f;
    mTextPosY[0] = mTextPosY[1] = 0.0f;
    mTextScale[0] = mTextScale[1] = 1.0f;
    mItemPosX = 0.0f;
    mItemPosY = 0.0f;
    mItemScale = 1.0f;
    mMidonaPosX = 0.0f;
    mMidonaPosY = 0.0f;
    mMidonaScale = 1.0f;
    for (int i = 0; i < BUTTON_NUM; i++) {
        field_0x150[i] = 0.0f;
        mButtonCenterX[i] = 0.0f;
    }

    for (int i = 0; i < BUTTON_NUM; i++) {
        mPlayedButtonSound[i] = false;
    }

    mMeterSubContent = 0;
    updateButton();
}

void dMeterButton_c::screenInitText() {
    mpScreen = new J2DScreen();
    mpScreen->setPriority("zelda_message_window_new_revo.blo", 0x20000, dComIfGp_getMsgArchive(1));
    dPaneClass_showNullPane(mpScreen);

    mpFkAll_c = new CPaneMgr(mpScreen, MULTI_CHAR('n_all'), 2, NULL);
    mpFkAll_c->setAlphaRate(0.0f);

    mpScreen->search(MULTI_CHAR('mg_null'))->move(
        g_MsgObject_HIO_c.mTextPosX + mpScreen->search(MULTI_CHAR('mg_null'))->getBounds().i.x,
        g_MsgObject_HIO_c.mTextPosY + mpScreen->search(MULTI_CHAR('mg_null'))->getBounds().i.y);

    mpFkRoot_c = new CPaneMgr(mpScreen, MULTI_CHAR('mg_null'), 0, NULL);
    JUT_ASSERT(2472, mpFkRoot_c != NULL);

    mpTextScreen = new J2DScreen();
    JUT_ASSERT(2478, mpTextScreen != NULL);

    mpTextScreen->setPriority("zelda_message_window_text.blo", 0x20000,
                              dComIfGp_getMsgCommonArchive());

    JUT_ASSERT(2493, fg != false);

    dPaneClass_showNullPane(mpTextScreen);

    mpTmRoot_c = new CPaneMgr(mpTextScreen, MULTI_CHAR('mg_null'), 0, NULL);
    JUT_ASSERT(2499, mpTmRoot_c != NULL);

    if (isJapaneseText()) {
        mpTm_c[0] = new CPaneMgr(mpTextScreen, MULTI_CHAR('mg_3flin'), 0, NULL);
        mpTm_c[1] = new CPaneMgr(mpTextScreen, MULTI_CHAR('t3f_s'), 0, NULL);

        if (dComIfGs_getOptRuby() == 0) {
            mpTmRuby_c[0] = new CPaneMgr(mpTextScreen, MULTI_CHAR('mg_3f'), 0, NULL);
            mpTmRuby_c[1] = new CPaneMgr(mpTextScreen, MULTI_CHAR('mg_3f_s'), 0, NULL);
        } else {
            mpTmRuby_c[0] = NULL;
            mpTmRuby_c[1] = NULL;
        }

        mpTextScreen->search(MULTI_CHAR('n_3line'))->hide();
        mpTextScreen->search(MULTI_CHAR('n_3fline'))->show();
        mpTextScreen->search(MULTI_CHAR('n_e4line'))->hide();
    } else {
        mpTm_c[0] = new CPaneMgr(mpTextScreen, MULTI_CHAR('mg_e4lin'), 0, NULL);
        mpTm_c[1] = new CPaneMgr(mpTextScreen, 't4_s', 0, NULL);
        mpTmRuby_c[0] = NULL;
        mpTmRuby_c[1] = NULL;

        mpTextScreen->search(MULTI_CHAR('n_3line'))->hide();
        mpTextScreen->search(MULTI_CHAR('n_3fline'))->hide();
        mpTextScreen->search(MULTI_CHAR('n_e4line'))->show();
    }

    f32 line_space = static_cast<J2DTextBox*>(mpTm_c[0]->getPanePtr())->getLineSpace();
    for (int i = 0; i < 2; i++) {
        static_cast<J2DTextBox*>(mpTm_c[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
        static_cast<J2DTextBox*>(mpTm_c[i]->getPanePtr())->setString(0x400, "");

        if (mpTmRuby_c[i] != NULL) {
            static_cast<J2DTextBox*>(mpTmRuby_c[i]->getPanePtr())->setFont(mDoExt_getMesgFont());
            static_cast<J2DTextBox*>(mpTmRuby_c[i]->getPanePtr())->setString(0x400, "");
            static_cast<J2DTextBox*>(mpTmRuby_c[i]->getPanePtr())->setLineSpace(line_space);
        }
    }

    mMsgID = 0xFFFF;
    field_0x4f4 = 0;
    field_0x4f2 = 0;

    mpString_c = new dMsgString_c();
    JUT_ASSERT(2572, mpString_c != NULL);

    mpOutFont = new COutFont_c(0);
    JUT_ASSERT(2577, mpOutFont != NULL);
    mpOutFont->createPane();

}

void dMeterButton_c::updateButton() {
    f32 parent_x_offset = 0.0f;
    f32 parent_y_offset = 0.0f;
    f32 parent_scale_factor = 1.0f;
    bool set_parent_offset = false;
    bool set_parent_pos = false;

    if (mParentPosX != g_drawHIO.mEmpButton.mEmpButtonPosX ||
        mParentPosY != g_drawHIO.mEmpButton.mEmpButtonPosY)
    {
        mParentPosX = g_drawHIO.mEmpButton.mEmpButtonPosX;
        mParentPosY = g_drawHIO.mEmpButton.mEmpButtonPosY;
        parent_y_offset = 0.0f;
        set_parent_pos = true;
    }

    // HD: a floating message counts as a content of its own
    u8 sub_content = 3;
    if (!dMeter2Info_isFloatingMessageVisible()) {
        sub_content = dMeter2Info_getMeterClass()->getSubContents();
    }

    if (mMeterSubContent != sub_content) {
        mMeterSubContent = sub_content;
        if (mMeterSubContent == 1) {
            parent_y_offset = -25.0f;
        } else {
            parent_y_offset = 0.0f;
        }

        set_parent_offset = true;
    }

    // HD: every timer moves the buttons, not only those of certain stages
    if (dTimer_isVisible()) {
        parent_y_offset = -25.0f;
        set_parent_offset = true;
    }

    if (dMeter2Info_getMeterClass()->getSubContents() == 4) {
        parent_scale_factor = 0.9f;
    }

    if (dComIfGp_getSButtonStatus() == 0x43 || dComIfGp_getSButtonStatus() == 0x4D) {
        parent_x_offset = -10.0f;
        parent_y_offset = 25.0f;
        parent_scale_factor = 0.9f;
        set_parent_offset = true;
    }

    if (set_parent_pos || set_parent_offset) {
        paneTrans(mpParent, parent_x_offset + (mParentPosX + mParentCenterX),
                  mParentPosY + parent_y_offset, 0xFF);
    }

    if (mParentScale != g_drawHIO.mEmpButton.mEmpButtonScale * parent_scale_factor) {
        mParentScale = g_drawHIO.mEmpButton.mEmpButtonScale * parent_scale_factor;
        mpParent->scale(mParentScale, mParentScale);
    }

    if (mButtonAPosX != g_drawHIO.mEmpButton.mButtonAPosX ||
        mButtonAPosY != g_drawHIO.mEmpButton.mButtonAPosY)
    {
        mButtonAPosX = g_drawHIO.mEmpButton.mButtonAPosX;
        mButtonAPosY = g_drawHIO.mEmpButton.mButtonAPosY;
        paneTrans(mpButtonA, field_0x330[0] + (mButtonAPosX + mButtonTransX[0]), mButtonAPosY, 0xFF);
    }

    if (mButtonAScale != g_drawHIO.mEmpButton.mButtonAScale) {
        mButtonAScale = g_drawHIO.mEmpButton.mButtonAScale;

        if (!dComIfGp_isDoSetFlag(4)) {
            mpButtonA->scale(mButtonAScale, mButtonAScale);
        }
    }

    if (mButtonBPosX != g_drawHIO.mEmpButton.mButtonBPosX ||
        mButtonBPosY != g_drawHIO.mEmpButton.mButtonBPosY)
    {
        mButtonBPosX = g_drawHIO.mEmpButton.mButtonBPosX;
        mButtonBPosY = g_drawHIO.mEmpButton.mButtonBPosY;
        paneTrans(mpButtonB, field_0x330[1] + (mButtonBPosX + mButtonTransX[1]), mButtonBPosY, 0xFF);
    }

    if (mButtonBScale != g_drawHIO.mEmpButton.mButtonBScale) {
        mButtonBScale = g_drawHIO.mEmpButton.mButtonBScale;

        mpButtonB->scale(mButtonBScale, mButtonBScale);
    }

    if (mButtonRPosX != g_drawHIO.mEmpButton.mRButtonPosX ||
        mButtonRPosY != g_drawHIO.mEmpButton.mRButtonPosY)
    {
        mButtonRPosX = g_drawHIO.mEmpButton.mRButtonPosX;
        mButtonRPosY = g_drawHIO.mEmpButton.mRButtonPosY;
        paneTrans(mpButtonR, field_0x330[2] + (mButtonRPosX + mButtonTransX[2]), mButtonRPosY, 0xFF);
    }

    if (mButtonRScale != g_drawHIO.mEmpButton.mRButtonScale) {
        mButtonRScale = g_drawHIO.mEmpButton.mRButtonScale;

        mpButtonR->scale(mButtonRScale, mButtonRScale);
    }

    if (mButton3DPosX != g_drawHIO.mEmpButton.m3DButtonPosX ||
        mButton3DPosY != g_drawHIO.mEmpButton.m3DButtonPosY)
    {
        mButton3DPosX = g_drawHIO.mEmpButton.m3DButtonPosX;
        mButton3DPosY = g_drawHIO.mEmpButton.m3DButtonPosY;
        paneTrans(mpButton3D, field_0x330[BUTTON_3D_e] + (mButton3DPosX + mButtonTransX[BUTTON_3D_e]), mButton3DPosY, 0xFF);
    }

    if (mButton3DScale != g_drawHIO.mEmpButton.m3DButtonScale) {
        mButton3DScale = g_drawHIO.mEmpButton.m3DButtonScale;
        mpButton3D->scale(mButton3DScale, mButton3DScale);
    }

    if (mButtonCPosX != g_drawHIO.mEmpButton.mCButtonPosX ||
        mButtonCPosY != g_drawHIO.mEmpButton.mCButtonPosY)
    {
        mButtonCPosX = g_drawHIO.mEmpButton.mCButtonPosX;
        mButtonCPosY = g_drawHIO.mEmpButton.mCButtonPosY;
        paneTrans(mpButtonC, field_0x330[BUTTON_C_e] + (mButtonCPosX + mButtonTransX[BUTTON_C_e]), mButtonCPosY, 0xFF);
    }

    if (mButtonCScale != g_drawHIO.mEmpButton.mCButtonScale) {
        mButtonCScale = g_drawHIO.mEmpButton.mCButtonScale;
        mpButtonC->scale(mButtonCScale, mButtonCScale);
    }

    if (mButtonSPosX != g_drawHIO.mEmpButton.mSButtonPosX ||
        mButtonSPosY != g_drawHIO.mEmpButton.mSButtonPosY)
    {
        mButtonSPosX = g_drawHIO.mEmpButton.mSButtonPosX;
        mButtonSPosY = g_drawHIO.mEmpButton.mSButtonPosY;
        paneTrans(mpButtonS, field_0x330[BUTTON_S_e] + (mButtonSPosX + mButtonTransX[BUTTON_S_e]), mButtonSPosY, 0xFF);
    }

    if (mButtonSScale != g_drawHIO.mEmpButton.mSButtonScale) {
        mButtonSScale = g_drawHIO.mEmpButton.mSButtonScale;
        mpButtonS->scale(mButtonSScale, mButtonSScale);
    }

    if (mButtonNunPosX != g_drawHIO.mEmpButton.mNunchukPosX ||
        mButtonNunPosY != g_drawHIO.mEmpButton.mNunchukPosY)
    {
        mButtonNunPosX = g_drawHIO.mEmpButton.mNunchukPosX;
        mButtonNunPosY = g_drawHIO.mEmpButton.mNunchukPosY;
        paneTrans(mpButtonNun, field_0x330[BUTTON_NUN_e] + (mButtonNunPosX + mButtonTransX[BUTTON_NUN_e]), mButtonNunPosY, 0xFF);
    }

    if (mButtonNunScale != g_drawHIO.mEmpButton.mNunchukScale) {
        mButtonNunScale = g_drawHIO.mEmpButton.mNunchukScale;
        mpButtonNun->scale(mButtonNunScale, mButtonNunScale);
    }

    if (mButtonRemoPosX != g_drawHIO.mEmpButton.mWiimotePosX ||
        mButtonRemoPosY != g_drawHIO.mEmpButton.mWiimotePosY)
    {
        mButtonRemoPosX = g_drawHIO.mEmpButton.mWiimotePosX;
        mButtonRemoPosY = g_drawHIO.mEmpButton.mWiimotePosY;
        paneTrans(mpButtonRemo, field_0x330[BUTTON_REMO_e] + (mButtonRemoPosX + mButtonTransX[BUTTON_REMO_e]), mButtonRemoPosY, 0xFF);
    }

    if (mButtonRemoScale != g_drawHIO.mEmpButton.mWiimoteScale) {
        mButtonRemoScale = g_drawHIO.mEmpButton.mWiimoteScale;
        mpButtonRemo->scale(mButtonRemoScale, mButtonRemoScale);
    }

    if (mButtonRemo2PosX != g_drawHIO.mEmpButton.mWiimoteLRPosX ||
        mButtonRemo2PosY != g_drawHIO.mEmpButton.mWiimoteLRPosY)
    {
        mButtonRemo2PosX = g_drawHIO.mEmpButton.mWiimoteLRPosX;
        mButtonRemo2PosY = g_drawHIO.mEmpButton.mWiimoteLRPosY;
        paneTrans(mpButtonRemo2, field_0x330[BUTTON_REMO2_e] + (mButtonRemo2PosX + mButtonTransX[BUTTON_REMO2_e]), mButtonRemo2PosY, 0xFF);
    }

    if (mButtonRemo2Scale != g_drawHIO.mEmpButton.mWiimoteLRScale) {
        mButtonRemo2Scale = g_drawHIO.mEmpButton.mWiimoteLRScale;
        mpButtonRemo2->scale(mButtonRemo2Scale, mButtonRemo2Scale);
    }

    if (mButtonARPosX != g_drawHIO.mEmpButton.mWiimoteAPosX ||
        mButtonARPosY != g_drawHIO.mEmpButton.mWiimoteAPosY)
    {
        mButtonARPosX = g_drawHIO.mEmpButton.mWiimoteAPosX;
        mButtonARPosY = g_drawHIO.mEmpButton.mWiimoteAPosY;
        paneTrans(mpButtonAR, field_0x330[BUTTON_AR_e] + (mButtonARPosX + mButtonTransX[BUTTON_AR_e]), mButtonARPosY, 0xFF);
    }

    if (mButtonARScale != g_drawHIO.mEmpButton.mWiimoteAScale) {
        mButtonARScale = g_drawHIO.mEmpButton.mWiimoteAScale;
        mpButtonAR->scale(mButtonARScale, mButtonARScale);
    }

    if (mButtonNUREPosX != g_drawHIO.mEmpButton.mNunchukWiimotePosX ||
        mButtonNUREPosY != g_drawHIO.mEmpButton.mNunchukWiimotePosY)
    {
        mButtonNUREPosX = g_drawHIO.mEmpButton.mNunchukWiimotePosX;
        mButtonNUREPosY = g_drawHIO.mEmpButton.mNunchukWiimotePosY;
        paneTrans(mpButtonNURE, mButtonNUREPosX + field_0x330[BUTTON_NURE_e], mButtonNUREPosY, 0xFF);
    }

    if (mButtonNUREScale != g_drawHIO.mEmpButton.mNunchukWiimoteScale) {
        mButtonNUREScale = g_drawHIO.mEmpButton.mNunchukWiimoteScale;
        mpButtonNURE->scale(mButtonNUREScale, mButtonNUREScale);
    }

    if (mButtonReelPosX != g_drawHIO.mEmpButton.mNunchukWiimoteRealPosX ||
        mButtonReelPosY != g_drawHIO.mEmpButton.mNunchukWiimoteRealPosY)
    {
        mButtonReelPosX = g_drawHIO.mEmpButton.mNunchukWiimoteRealPosX;
        mButtonReelPosY = g_drawHIO.mEmpButton.mNunchukWiimoteRealPosY;
        paneTrans(mpButtonReel, mButtonReelPosX + field_0x330[BUTTON_REEL_e], mButtonReelPosY, 0xFF);
    }

    if (mButtonReelScale != g_drawHIO.mEmpButton.mNunchukWiimoteRealScale) {
        mButtonReelScale = g_drawHIO.mEmpButton.mNunchukWiimoteRealScale;
        mpButtonReel->scale(mButtonReelScale, mButtonReelScale);
    }

    if (mButtonReel2PosX != g_drawHIO.mEmpButton.mNunchukRealPosX ||
        mButtonReel2PosY != g_drawHIO.mEmpButton.mNunchukRealPosY)
    {
        mButtonReel2PosX = g_drawHIO.mEmpButton.mNunchukRealPosX;
        mButtonReel2PosY = g_drawHIO.mEmpButton.mNunchukRealPosY;
        paneTrans(mpButtonReel2, mButtonReel2PosX + field_0x330[BUTTON_REEL2_e], mButtonReel2PosY, 0xFF);
    }

    if (mButtonReel2Scale != g_drawHIO.mEmpButton.mNunchukRealScale) {
        mButtonReel2Scale = g_drawHIO.mEmpButton.mNunchukRealScale;
        mpButtonReel2->scale(mButtonReel2Scale, mButtonReel2Scale);
    }

    if (mButtonABPosX != g_drawHIO.mEmpButton.mAButtonBPosX ||
        mButtonABPosY != g_drawHIO.mEmpButton.mAButtonBPosY)
    {
        mButtonABPosX = g_drawHIO.mEmpButton.mAButtonBPosX;
        mButtonABPosY = g_drawHIO.mEmpButton.mAButtonBPosY;
        paneTrans(mpButtonAB, mButtonABPosX + field_0x330[BUTTON_AB_e], mButtonABPosY, 0xFF);
    }

    if (mButtonABScale != g_drawHIO.mEmpButton.mAButtonBScale) {
        mButtonABScale = g_drawHIO.mEmpButton.mAButtonBScale;
        mpButtonAB->scale(mButtonABScale, mButtonABScale);
    }

    if (mButtonTatePosX != g_drawHIO.mEmpButton.mNunchukAttackPosX ||
        mButtonTatePosY != g_drawHIO.mEmpButton.mNunchukAttackPosY)
    {
        mButtonTatePosX = g_drawHIO.mEmpButton.mNunchukAttackPosX;
        mButtonTatePosY = g_drawHIO.mEmpButton.mNunchukAttackPosY;
        paneTrans(mpButtonTate, mButtonTatePosX + field_0x330[BUTTON_TATE_e], mButtonTatePosY, 0xFF);
    }

    if (mButtonTateScale != g_drawHIO.mEmpButton.mNunchukAttackScale) {
        mButtonTateScale = g_drawHIO.mEmpButton.mNunchukAttackScale;
        mpButtonTate->scale(mButtonTateScale, mButtonTateScale);
    }

    if (mButtonNunZPosX != g_drawHIO.mEmpButton.mNunchukButtonZPosX ||
        mButtonNunZPosY != g_drawHIO.mEmpButton.mNunchukButtonZPosY)
    {
        mButtonNunZPosX = g_drawHIO.mEmpButton.mNunchukButtonZPosX;
        mButtonNunZPosY = g_drawHIO.mEmpButton.mNunchukButtonZPosY;
        paneTrans(mpButtonNunZ, field_0x330[BUTTON_NUNZ_e] + (mButtonXPosX + mButtonTransX[BUTTON_NUNZ_e]), mButtonNunZPosY, 0xFF);
    }

    if (mButtonNunZScale != g_drawHIO.mEmpButton.mNunchukButtonZScale) {
        mButtonNunZScale = g_drawHIO.mEmpButton.mNunchukButtonZScale;
        mpButtonNunZ->scale(mButtonNunZScale, mButtonNunZScale);
    }

    if (mButtonNunCPosX != g_drawHIO.mEmpButton.mNunchukCButtonPosX ||
        mButtonNunCPosY != g_drawHIO.mEmpButton.mNunchukCButtonPosY)
    {
        mButtonNunCPosX = g_drawHIO.mEmpButton.mNunchukCButtonPosX;
        mButtonNunCPosY = g_drawHIO.mEmpButton.mNunchukCButtonPosY;
        paneTrans(mpButtonNunC, field_0x330[BUTTON_NUNC_e] + (mButtonXPosX + mButtonTransX[BUTTON_NUNC_e]), mButtonNunCPosY, 0xFF);
    }

    if (mButtonNunCScale != g_drawHIO.mEmpButton.mNunchukCButtonScale) {
        mButtonNunCScale = g_drawHIO.mEmpButton.mNunchukCButtonScale;
        mpButtonNunC->scale(mButtonNunCScale, mButtonNunCScale);
    }

    if (mButtonXPosX != g_drawHIO.mEmpButton.mButtonXPosX ||
        mButtonXPosY != g_drawHIO.mEmpButton.mButtonXPosY)
    {
        mButtonXPosX = g_drawHIO.mEmpButton.mButtonXPosX;
        mButtonXPosY = g_drawHIO.mEmpButton.mButtonXPosY;
        paneTrans(mpButtonX, field_0x330[BUTTON_X_e] + (mButtonXPosX + mButtonTransX[BUTTON_X_e]), mButtonXPosY, 0xFF);
    }

    if (mButtonXScale != g_drawHIO.mEmpButton.mButtonXScale) {
        mButtonXScale = g_drawHIO.mEmpButton.mButtonXScale;
        mpButtonX->scale(mButtonXScale, mButtonXScale);
    }

    if (mButtonYPosX != g_drawHIO.mEmpButton.mButtonYPosX ||
        mButtonYPosY != g_drawHIO.mEmpButton.mButtonYPosY)
    {
        mButtonYPosX = g_drawHIO.mEmpButton.mButtonYPosX;
        mButtonYPosY = g_drawHIO.mEmpButton.mButtonYPosY;
        paneTrans(mpButtonY, field_0x330[BUTTON_Y_e] + (mButtonXPosX + mButtonTransX[BUTTON_Y_e]), mButtonYPosY, 0xFF);
    }

    if (mButtonYScale != g_drawHIO.mEmpButton.mButtonYScale) {
        mButtonYScale = g_drawHIO.mEmpButton.mButtonYScale;
        mpButtonY->scale(mButtonYScale, mButtonYScale);
    }

    if (mButtonBinPosX != g_drawHIO.mEmpButton.mBottleIconPosX ||
        mButtonBinPosY != g_drawHIO.mEmpButton.mBottleIconPosY)
    {
        mButtonBinPosX = g_drawHIO.mEmpButton.mBottleIconPosX;
        mButtonBinPosY = g_drawHIO.mEmpButton.mBottleIconPosY;
        paneTrans(mpButtonBin, field_0x330[BUTTON_BIN_e] + (mButtonXPosX + mButtonTransX[BUTTON_BIN_e]), mButtonBinPosY, 0xFF);
    }

    if (mpViewChange != NULL) {
        if (mViewChangePosX != g_drawHIO.mEmpButton.mViewChangePosX ||
            mViewChangePosY != g_drawHIO.mEmpButton.mViewChangePosY)
        {
            mViewChangePosX = g_drawHIO.mEmpButton.mViewChangePosX;
            mViewChangePosY = g_drawHIO.mEmpButton.mViewChangePosY;
            paneTrans(mpViewChange, mViewChangePosX, mViewChangePosY, 0xFF);
        }

        if (mViewChangeScale != g_drawHIO.mEmpButton.mViewChangeScale) {
            mViewChangeScale = g_drawHIO.mEmpButton.mViewChangeScale;

            mpViewChange->scale(mViewChangeScale, mViewChangeScale);
        }
    }

    if (mMidonaPosX != g_drawHIO.mEmpButton.mMidnaIconPosX ||
        mMidonaPosY != g_drawHIO.mEmpButton.mMidnaIconPosY)
    {
        mMidonaPosX = g_drawHIO.mEmpButton.mMidnaIconPosX;
        mMidonaPosY = g_drawHIO.mEmpButton.mMidnaIconPosY;
        paneTrans(mpMidona, mMidonaPosX, mMidonaPosY, 0xFF);
    }

    if (mMidonaScale != g_drawHIO.mEmpButton.mMidnaIconScale) {
        mMidonaScale = g_drawHIO.mEmpButton.mMidnaIconScale;

        mpMidona->scale(mMidonaScale, mMidonaScale);
    }

    if (mTextPosX[0] != g_drawHIO.mEmpButton.mText1PosX ||
        mTextPosY[0] != g_drawHIO.mEmpButton.mText1PosY)
    {
        mTextPosX[0] = g_drawHIO.mEmpButton.mText1PosX;
        mTextPosY[0] = g_drawHIO.mEmpButton.mText1PosY;

        f32 x_offset = 0.0f;
        f32 y_offset = 0.0f;

        if (mShowButton[0] != BUTTON_NONE_e) {
            x_offset = mButtonTransX[mShowButton[0]];
        }

        if (mShowButton[0] == BUTTON_S_e) {
            y_offset = mButtonSPosY;
        }

        if (mDoGph_gInf_c::isWide()) {
            x_offset -= 10.0f;
        }

        paneTrans(mpText[0], mTextPosX[0] + x_offset, mTextPosY[0] + y_offset, 0);
    }

    if (mTextScale[0] != g_drawHIO.mEmpButton.mText1Scale) {
        mTextScale[0] = g_drawHIO.mEmpButton.mText1Scale;

        mpText[0]->scale(mTextScale[0], mTextScale[0]);
    }

    if (mTextPosX[1] != g_drawHIO.mEmpButton.mText2PosX ||
        mTextPosY[1] != g_drawHIO.mEmpButton.mText2PosY)
    {
        mTextPosX[1] = g_drawHIO.mEmpButton.mText2PosX;
        mTextPosY[1] = g_drawHIO.mEmpButton.mText2PosY;

        f32 x_offset = 0.0f;
        f32 y_offset = 0.0f;

        if (mShowButton[1] != BUTTON_NONE_e) {
            x_offset = mButtonTransX[mShowButton[1]];
        }

        if (mShowButton[1] == BUTTON_S_e) {
            y_offset = mButtonSPosY;
        }

        if (mDoGph_gInf_c::isWide()) {
            x_offset -= 10.0f;
        }

        paneTrans(mpText[1], mTextPosX[1] + x_offset, mTextPosY[1] + y_offset, 1);
    }

    if (mTextScale[1] != g_drawHIO.mEmpButton.mText2Scale) {
        mTextScale[1] = g_drawHIO.mEmpButton.mText2Scale;

        mpText[1]->scale(mTextScale[1], mTextScale[1]);
    }

    int var_r4 = -1;
    for (int i = 0; i < 2; i++) {
        if (i == field_0x518) {
            var_r4 = i;
        }
    }

    if (var_r4 >= 0) {
        if (mItemPosX != g_drawHIO.mEmpButton.mItemPosX ||
            mItemPosY != g_drawHIO.mEmpButton.mItemPosY)
        {
            mItemPosX = g_drawHIO.mEmpButton.mItemPosX;
            mItemPosY = g_drawHIO.mEmpButton.mItemPosY;

            f32 x_offset = 0.0f;
            f32 y_offset = 0.0f;

            if (mShowButton[var_r4] != BUTTON_NONE_e) {
                x_offset = mButtonTransX[mShowButton[var_r4]];
            }
            x_offset += 2.0f;

            paneTrans(mpItem_c, mItemPosX + x_offset, mItemPosY + y_offset, 0xFF);
        }

        if (mItemScale != g_drawHIO.mEmpButton.mItemScale) {
            mItemScale = g_drawHIO.mEmpButton.mItemScale;

            mpItem_c->scale(mItemScale, mItemScale);
        }
    }
}

void dMeterButton_c::updateText(u32 i_flags) {
    if (dMeter2Info_isFloatingMessageWakuVisible()) {
        mpFkAll_c->paneTrans(g_drawHIO.mFloatingMessagePosX, 0.0f);
    } else {
        mpFkAll_c->paneTrans(g_drawHIO.mFloatingMessagePosX, g_drawHIO.mFloatingMessagePosY);
    }

    Vec root_center = mpFkRoot_c->getGlobalVtxCenter(true, 0);
    mpTmRoot_c->translate(root_center.x, root_center.y);

    if (dMeter2Info_getFloatingMessageTimer() > 0) {
        if (mMsgID != dMeter2Info_getFloatingMessageID()) {
            J2DTextBox* tbox = NULL;
            if (mpTmRuby_c[0] != NULL) {
                tbox = static_cast<J2DTextBox*>(mpTmRuby_c[0]->getPanePtr());
            }

            char buf1[0x400];
            char buf2[0x400];
            char buf3[0x400];

            bool getString = dMsgObject_getString(dMeter2Info_getFloatingMessageID(),
                                     static_cast<J2DTextBox*>(mpTm_c[0]->getPanePtr()), tbox,
                                     mDoExt_getMesgFont(), mpOutFont, buf1, buf2, buf3, NULL);
            if (getString)
            {
                mMsgID = dMeter2Info_getFloatingMessageID();
                strcpy(static_cast<J2DTextBox*>(mpTm_c[0]->getPanePtr())->getStringPtr(), buf1);
                strcpy(static_cast<J2DTextBox*>(mpTm_c[1]->getPanePtr())->getStringPtr(), buf3);

                for (int i = 0; i < 2; i++) {
                    if (mpTmRuby_c[i] != NULL) {
                        strcpy(
                            static_cast<J2DTextBox*>(mpTmRuby_c[i]->getPanePtr())->getStringPtr(),
                            buf2);
                    }
                }
            }
        }

        s16 timer = dMeter2Info_decFloatingMessageTimer();
        f32 var_f31 = 1.0f;

        if (i_flags & 0x4000 || i_flags & 0x40 || i_flags & 0x100 || i_flags & 8 ||
            i_flags & 0x10 || i_flags & 0x20 || timer < 10)
        {
            if (field_0x4f4 > 0) {
                field_0x4f4--;
                var_f31 = field_0x4f4 / 10.0f;
            }

            if (field_0x4f4 == 0) {
                dMeter2Info_resetFloatingMessage();
            }
        } else if (field_0x4f4 < 10) {
            field_0x4f4++;
            var_f31 = field_0x4f4 / 10.0f;
        }

        mpFkAll_c->setAlphaRate(var_f31);

        for (int i = 0; i < 2; i++) {
            mpTm_c[i]->setAlphaRate(var_f31);

            if (mpTmRuby_c[i] != NULL) {
                mpTmRuby_c[i]->setAlphaRate(var_f31);
            }
        }
    } else {
        mMsgID = 0xFFFF;
        mpFkAll_c->setAlphaRate(0.0f);

        for (int i = 0; i < 2; i++) {
            if (mpTm_c[i]->getAlphaRate() != 0.0f) {
                mpTm_c[i]->setAlphaRate(0.0f);
            }

            if (mpTmRuby_c[i] != NULL && mpTmRuby_c[i]->getAlphaRate() != 0.0f) {
                mpTmRuby_c[i]->setAlphaRate(0.0f);
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonAAnimeMin() {
    if (mpButtonA->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_A_e] == 0) {
            mButtonTimers[BUTTON_A_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButtonA->setAlphaRate(0.0f);
        mpButtonA->alphaAnimeStart(0);

        if (mpButtonA->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_A_e);
            mPlayedButtonSound[BUTTON_A_e] = false;
        }
    }
}

bool dMeterButton_c::isFastSet(int param_0) {
    if ((dComIfGp_isDoSetFlag(1) && mShowButton[param_0] == BUTTON_A_e) ||
        (dComIfGp_isASetFlag(1) && mShowButton[param_0] == BUTTON_B_e) ||
        (dComIfGp_isRSetFlag(1) && mShowButton[param_0] == BUTTON_R_e) ||
        (dComIfGp_isZSetFlag(1) && mShowButton[param_0] == BUTTON_Z_e) ||
        (dComIfGp_is3DSetFlag(1) && mShowButton[param_0] == BUTTON_3D_e) ||
        (dComIfGp_isCStickSetFlag(1) && mShowButton[param_0] == BUTTON_C_e) ||
        (dComIfGp_isSButtonSetFlag(1) && mShowButton[param_0] == BUTTON_S_e) ||
        (dComIfGp_isXSetFlag(1) && mShowButton[param_0] == BUTTON_X_e) ||
        (dComIfGp_isYSetFlag(1) && mShowButton[param_0] == BUTTON_Y_e) ||
        (dComIfGp_isNunSetFlag(1) && mShowButton[param_0] == BUTTON_NUN_e) ||
        (dComIfGp_isRemoConSetFlag(1) && mShowButton[param_0] == BUTTON_REMO_e) ||
        (dComIfGp_isRemoConSetFlag(1) && mShowButton[param_0] == BUTTON_REMO2_e) ||
        ((dComIfGp_isASetFlag(1) || dComIfGp_isRemoConSetFlag(1)) &&
         mShowButton[param_0] == BUTTON_AR_e) ||
        ((dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) &&
         mShowButton[param_0] == BUTTON_3DB_e) ||
        ((dComIfGp_isRemoConSetFlag(1) || dComIfGp_isNunSetFlag(1)) &&
         mShowButton[param_0] == BUTTON_NURE_e) ||
        ((dComIfGp_isRemoConSetFlag(1) || dComIfGp_isNunSetFlag(1)) &&
         mShowButton[param_0] == BUTTON_REEL_e) ||
        (dComIfGp_isNunSetFlag(1) && mShowButton[param_0] == BUTTON_REEL2_e) ||
        ((dComIfGp_isDoSetFlag(1) || dComIfGp_isASetFlag(1)) &&
         mShowButton[param_0] == BUTTON_AB_e) ||
        (dComIfGp_isNunSetFlag(1) && mShowButton[param_0] == BUTTON_TATE_e) ||
        (dComIfGp_isNunZSetFlag(1) && mShowButton[param_0] == BUTTON_NUNZ_e) ||
        (dComIfGp_isNunCSetFlag(1) && mShowButton[param_0] == BUTTON_NUNC_e) ||
        ((g_dComIfG_gameInfo.play.mItemInfo.mHdSetFlag & 1) && mShowButton[param_0] == BUTTON_HD_e) ||
        (dComIfGp_isBottleSetFlag(1) && mShowButton[param_0] == BUTTON_BIN_e))
    {
        return true;
    }

    return false;
}

void dMeterButton_c::setAlphaButtonAAnimeMax() {
    if (mpButtonA->getAlphaRate() != 1.0f) {
        if (dComIfGp_isDoSetFlag(1)) {
            mpButtonA->setAlphaRate(1.0f);
            mpButtonA->alphaAnimeStart(5);
        } else {
            mpButtonA->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonA, 5);
        }

        if (mpButtonA->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_A_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_A_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButtonBAnimeMin() {
    if (mpButtonB->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_B_e] == 0) {
            mButtonTimers[BUTTON_B_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButtonB->setAlphaRate(0.0f);
        mpButtonB->alphaAnimeStart(0);

        if (mpButtonB->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_B_e);
            mPlayedButtonSound[BUTTON_B_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButtonBAnimeMax() {
    if (mpButtonB->getAlphaRate() != 1.0f) {
        if (dComIfGp_isASetFlag(1)) {
            mpButtonB->setAlphaRate(1.0f);
            mpButtonB->alphaAnimeStart(5);
        } else {
            mpButtonB->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonB, 5);
        }

        if (mpButtonB->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_B_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_B_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButtonRAnimeMin() {
    if (mpButtonR->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_R_e] == 0) {
            mButtonTimers[BUTTON_R_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButtonR->setAlphaRate(0.0f);
        mpButtonR->alphaAnimeStart(0);

        if (mpButtonR->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_R_e);
            mPlayedButtonSound[BUTTON_R_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButtonRAnimeMax() {
    if (mpButtonR->getAlphaRate() != 1.0f) {
        if (dComIfGp_isRSetFlag(1)) {
            mpButtonR->setAlphaRate(1.0f);
            mpButtonR->alphaAnimeStart(5);
        } else {
            mpButtonR->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonR, 5);
        }

        if (mpButtonR->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_R_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_R_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButtonZAnimeMin() {
    if (mpButtonZ->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_Z_e] == 0) {
            mButtonTimers[BUTTON_Z_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButtonZ->setAlphaRate(0.0f);
        mpButtonZ->alphaAnimeStart(0);

        if (mpButtonZ->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_Z_e);
            mPlayedButtonSound[BUTTON_Z_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButtonZAnimeMax() {
    if (mpButtonZ->getAlphaRate() != 1.0f) {
        if (dComIfGp_isZSetFlag(1)) {
            mpButtonZ->setAlphaRate(1.0f);
            mpButtonZ->alphaAnimeStart(5);
        } else {
            mpButtonZ->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonZ, 5);
        }

        if (mpButtonZ->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_Z_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_Z_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButton3DAnimeMin() {
    if (mpButton3D->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_3D_e] == 0) {
            mButtonTimers[BUTTON_3D_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButton3D->setAlphaRate(0.0f);
        mpButton3D->alphaAnimeStart(0);
        mButtonTimers[BUTTON_3D_e] = 0;

        if (mpButton3D->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_3D_e);
            mPlayedButtonSound[BUTTON_3D_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButton3DAnimeMax() {
    // HD: the cross has a second picture for this action
    if (dComIfGp_get3DStatus() == 0x3D) {
        mpCrossPane->hide();
        mpCrossPane2->show();
    } else {
        mpCrossPane->show();
        mpCrossPane2->hide();
    }

    if (mpButton3D->getAlphaRate() != 1.0f) {
        if (dComIfGp_is3DSetFlag(1)) {
            mpButton3D->setAlphaRate(1.0f);
            mpButton3D->alphaAnimeStart(5);
        } else {
            mpButton3D->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButton3D, 5);
        }

        if (mpButton3D->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_3D_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_3D_e] = true;
        }
    }
}

// HD: the hint for changing the view, a pane of its own
void dMeterButton_c::setAlphaButton3DVAnimeMin() {
    if (mpViewChange->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_3D_e] == 0) {
            mButtonTimers[BUTTON_3D_e] = 30;
        }

        mpViewChange->setAlphaRate(0.0f);
        mpViewChange->alphaAnimeStart(0);
        mButtonTimers[BUTTON_3D_e] = 0;

        if (mpViewChange->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_3D_e);
            mPlayedButtonSound[BUTTON_3D_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButton3DVAnimeMax() {
    if (mpViewChange->getAlphaRate() != 1.0f) {
        if (dComIfGp_is3DSetFlag(1)) {
            mpViewChange->setAlphaRate(1.0f);
            mpViewChange->alphaAnimeStart(5);
        } else {
            mpViewChange->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpViewChange, 5);
        }

        if (mpViewChange->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_3D_e]) {
            mPlayedButtonSound[BUTTON_3D_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButtonCAnimeMin() {
    if (mpButtonC->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_C_e] == 0) {
            mButtonTimers[BUTTON_C_e] = 30;
        }

        // HD: fades out, unless it has to be fast
        if (dComIfGp_isCStickSetFlag(1)) {
            mpButtonC->setAlphaRate(0.0f);
            mpButtonC->alphaAnimeStart(0);
        } else {
            mpButtonC->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMin(mpButtonC, 5);
        }

        if (mpButtonC->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_C_e);
            mPlayedButtonSound[BUTTON_C_e] = false;
        }
    }

    if (field_0x4f2 != 0) {
        field_0x4f2 = 0;
    }
}

void dMeterButton_c::setAlphaButtonCAnimeMax() {
    if (mpButtonC->getAlphaRate() != 1.0f) {
        if (dComIfGp_isCStickSetFlag(1)) {
            mpButtonC->setAlphaRate(1.0f);
            mpButtonC->alphaAnimeStart(5);
        } else {
            mpButtonC->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonC, 5);
        }

        if (mpButtonC->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_C_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_C_e] = true;
        }
    }

    s16 temp_r4 = g_drawHIO.field_0x422;
    s16 temp_r5 = g_drawHIO.field_0x424;

    f32 var_f31;
    if (field_0x519[0] != 0 || field_0x519[1] != 0 || field_0x519[2] != 0 || field_0x519[3] != 0) {
        field_0x4f2++;
        if (field_0x4f2 >= temp_r4 + temp_r5) {
            field_0x4f2 = 0;
        }

        if (field_0x4f2 < temp_r4) {
            var_f31 = (f32)field_0x4f2 / (f32)temp_r4;
        } else {
            var_f31 = (f32)((temp_r4 + temp_r5) - field_0x4f2) / (f32)temp_r5;
        }
    } else {
        field_0x4f2 = 0;
    }

    for (int i = 0; i < 4; i++) {
        if (mpRed_c[i] != NULL) {
            if (field_0x519[i] != 0) {
                mpRed_c[i]->setAlphaRate(var_f31);
            } else {
                mpRed_c[i]->setAlphaRate(0.0f);
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonSAnimeMin() {
    if (mpButtonS->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_S_e] == 0) {
            mButtonTimers[BUTTON_S_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButtonS->setAlphaRate(0.0f);
        mpButtonS->alphaAnimeStart(0);

        if (mpButtonS->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_S_e);
            mPlayedButtonSound[BUTTON_S_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButtonSAnimeMax() {
    if (mpButtonS->getAlphaRate() != 1.0f) {
        if (dComIfGp_isSButtonSetFlag(1)) {
            mpButtonS->setAlphaRate(1.0f);
            mpButtonS->alphaAnimeStart(5);
        } else {
            mpButtonS->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonS, 5);
        }

        if (mpButtonS->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_S_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_S_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButtonXAnimeMin() {
    if (mpButtonX->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_X_e] == 0) {
            mButtonTimers[BUTTON_X_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButtonX->setAlphaRate(0.0f);
        mpButtonX->alphaAnimeStart(0);

        if (mpButtonX->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_X_e);
            mPlayedButtonSound[BUTTON_X_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButtonXAnimeMax() {
    if (mpButtonX->getAlphaRate() != 1.0f) {
        if (dComIfGp_isXSetFlag(1)) {
            mpButtonX->setAlphaRate(1.0f);
            mpButtonX->alphaAnimeStart(5);
        } else {
            mpButtonX->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonX, 5);
        }

        if (mpButtonX->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_X_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_X_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButtonYAnimeMin() {
    if (mpButtonY->getAlphaRate() != 0.0f) {
        if (mButtonTimers[BUTTON_Y_e] == 0) {
            mButtonTimers[BUTTON_Y_e] = 30;
        }

        #if DEBUG
        dComIfGp_isDoSetFlag(1);
        #endif
        mpButtonY->setAlphaRate(0.0f);
        mpButtonY->alphaAnimeStart(0);

        if (mpButtonY->getAlphaRate() == 0.0f) {
            hide_button(BUTTON_Y_e);
            mPlayedButtonSound[BUTTON_Y_e] = false;
        }
    }
}

void dMeterButton_c::setAlphaButtonYAnimeMax() {
    if (mpButtonY->getAlphaRate() != 1.0f) {
        if (dComIfGp_isYSetFlag(1)) {
            mpButtonY->setAlphaRate(1.0f);
            mpButtonY->alphaAnimeStart(5);
        } else {
            mpButtonY->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonY, 5);
        }

        if (mpButtonY->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_Y_e]) {
            mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
            mPlayedButtonSound[BUTTON_Y_e] = true;
        }
    }
}

void dMeterButton_c::setAlphaButtonNunAnimeMin() {
    if (mpButtonNun != NULL) {
        if (mpButtonNun->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_NUN_e] == 0) {
                mButtonTimers[BUTTON_NUN_e] = 30;
            }

            #if DEBUG
            dComIfGp_isDoSetFlag(1);
            #endif
            mpButtonNun->setAlphaRate(0.0f);
            mpButtonNun->alphaAnimeStart(0);

            if (mpButtonNun->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_NUN_e);
                mPlayedButtonSound[BUTTON_NUN_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonNunAnimeMax() {
    if (mpButtonNun != NULL) {
        if (mpButtonNun->getAlphaRate() != 1.0f) {
            if (dComIfGp_isNunSetFlag(1)) {
                mpButtonNun->setAlphaRate(1.0f);
                mpButtonNun->alphaAnimeStart(5);
            } else {
                mpButtonNun->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonNun, 5);
            }

            if (mpButtonNun->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_NUN_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_NUN_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonRemoAnimeMin() {
    if (mpButtonRemo != NULL) {
        if (mpButtonRemo->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_REMO_e] == 0) {
                mButtonTimers[BUTTON_REMO_e] = 30;
            }

            #if DEBUG
            dComIfGp_isDoSetFlag(1);
            #endif
            mpButtonRemo->setAlphaRate(0.0f);
            mpButtonRemo->alphaAnimeStart(0);

            if (mpButtonRemo->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_REMO_e);
                mPlayedButtonSound[BUTTON_REMO_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonRemoAnimeMax() {
    if (mpButtonRemo != NULL) {
        if (mpButtonRemo->getAlphaRate() != 1.0f) {
            if (dComIfGp_isRemoConSetFlag(1)) {
                mpButtonRemo->setAlphaRate(1.0f);
                mpButtonRemo->alphaAnimeStart(5);
            } else {
                mpButtonRemo->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonRemo, 5);
            }

            if (mpButtonRemo->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_REMO_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_REMO_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonRemo2AnimeMin() {
    if (mpButtonRemo2 != NULL) {
        if (mpButtonRemo2->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_REMO2_e] == 0) {
                mButtonTimers[BUTTON_REMO2_e] = 30;
            }

            #if DEBUG
            dComIfGp_isDoSetFlag(1);
            #endif
            mpButtonRemo2->setAlphaRate(0.0f);
            mpButtonRemo2->alphaAnimeStart(0);

            if (mpButtonRemo2->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_REMO2_e);
                mPlayedButtonSound[BUTTON_REMO2_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonRemo2AnimeMax() {
    if (mpButtonRemo2 != NULL) {
        if (mpButtonRemo2->getAlphaRate() != 1.0f) {
            if (dComIfGp_isRemoConSetFlag(1)) {
                mpButtonRemo2->setAlphaRate(1.0f);
                mpButtonRemo2->alphaAnimeStart(5);
            } else {
                mpButtonRemo2->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonRemo2, 5);
            }

            if (mpButtonRemo2->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_REMO2_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_REMO2_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonARAnimeMin() {
    if (mpButtonAR != NULL) {
        if (mpButtonAR->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_AR_e] == 0) {
                mButtonTimers[BUTTON_AR_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_isRemoConSetFlag(1);
            }
            #endif
            mpButtonAR->setAlphaRate(0.0f);
            mpButtonAR->alphaAnimeStart(0);

            if (mpButtonAR->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_AR_e);
                mPlayedButtonSound[BUTTON_AR_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonARAnimeMax() {
    if (mpButtonAR != NULL) {
        if (mpButtonAR->getAlphaRate() != 1.0f) {
            if (dComIfGp_isASetFlag(1) || dComIfGp_isRemoConSetFlag(1)) {
                mpButtonAR->setAlphaRate(1.0f);
                mpButtonAR->alphaAnimeStart(5);
            } else {
                mpButtonAR->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonAR, 5);
            }

            if (mpButtonAR->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_AR_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_AR_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButton3DBAnimeMin() {
    if (mpButton3DB != NULL) {
        if (mpButton3DB->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_3DB_e] == 0) {
                mButtonTimers[BUTTON_3DB_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_is3DSetFlag(1);
            }
            #endif
            mpButton3DB->setAlphaRate(0.0f);
            mpButton3DB->alphaAnimeStart(0);

            if (mpButton3DB->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_3DB_e);
                mPlayedButtonSound[BUTTON_3DB_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButton3DBAnimeMax() {
    if (mpButton3DB != NULL) {
        if (mpButton3DB->getAlphaRate() != 1.0f) {
            if (dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) {
                mpButton3DB->setAlphaRate(1.0f);
                mpButton3DB->alphaAnimeStart(5);
            } else {
                mpButton3DB->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButton3DB, 5);
            }

            if (mpButton3DB->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_3DB_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_3DB_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonNUREAnimeMin() {
    if (mpButtonNURE != NULL) {
        if (mpButtonNURE->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_NURE_e] == 0) {
                mButtonTimers[BUTTON_NURE_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_is3DSetFlag(1);
            }
            #endif
            mpButtonNURE->setAlphaRate(0.0f);
            mpButtonNURE->alphaAnimeStart(0);

            if (mpButtonNURE->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_NURE_e);
                mPlayedButtonSound[BUTTON_NURE_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonNUREAnimeMax() {
    if (mpButtonNURE != NULL) {
        if (mpButtonNURE->getAlphaRate() != 1.0f) {
            if (dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) {
                mpButtonNURE->setAlphaRate(1.0f);
                mpButtonNURE->alphaAnimeStart(5);
            } else {
                mpButtonNURE->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonNURE, 5);
            }

            if (mpButtonNURE->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_NURE_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_NURE_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonReelAnimeMin() {
    if (mpButtonReel != NULL) {
        if (mpButtonReel->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_REEL_e] == 0) {
                mButtonTimers[BUTTON_REEL_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_is3DSetFlag(1);
            }
            #endif
            mpButtonReel->setAlphaRate(0.0f);
            mpButtonReel->alphaAnimeStart(0);

            if (mpButtonReel->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_REEL_e);
                mPlayedButtonSound[BUTTON_REEL_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonReelAnimeMax() {
    if (mpButtonReel != NULL) {
        if (mpButtonReel->getAlphaRate() != 1.0f) {
            if (dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) {
                mpButtonReel->setAlphaRate(1.0f);
                mpButtonReel->alphaAnimeStart(5);
            } else {
                mpButtonReel->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonReel, 5);
            }

            if (mpButtonReel->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_REEL_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_REEL_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonReel2AnimeMin() {
    if (mpButtonReel2 != NULL) {
        if (mpButtonReel2->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_REEL2_e] == 0) {
                mButtonTimers[BUTTON_REEL2_e] = 30;
            }

            mpButtonReel2->setAlphaRate(0.0f);
            mpButtonReel2->alphaAnimeStart(0);

            if (mpButtonReel2->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_REEL2_e);
                mPlayedButtonSound[BUTTON_REEL2_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonReel2AnimeMax() {
    if (mpButtonReel2 != NULL) {
        if (mpButtonReel2->getAlphaRate() != 1.0f) {
            mpButtonReel2->setAlphaRate(1.0f);
            mpButtonReel2->alphaAnimeStart(5);

            if (mpButtonReel2->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_REEL2_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_REEL2_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonABAnimeMin() {
    if (mpButtonAB != NULL) {
        if (mpButtonAB->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_AB_e] == 0) {
                mButtonTimers[BUTTON_AB_e] = 30;
            }

            mpButtonAB->setAlphaRate(0.0f);
            mpButtonAB->alphaAnimeStart(0);

            if (mpButtonAB->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_AB_e);
                mPlayedButtonSound[BUTTON_AB_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonABAnimeMax() {
    if (mpButtonAB != NULL) {
        if (mpButtonAB->getAlphaRate() != 1.0f) {
            mpButtonAB->setAlphaRate(1.0f);
            mpButtonAB->alphaAnimeStart(5);

            if (mpButtonAB->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_AB_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_AB_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonTateAnimeMin() {
    if (mpButtonTate != NULL) {
        if (mpButtonTate->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_TATE_e] == 0) {
                mButtonTimers[BUTTON_TATE_e] = 30;
            }

            mpButtonTate->setAlphaRate(0.0f);
            mpButtonTate->alphaAnimeStart(0);

            if (mpButtonTate->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_TATE_e);
                mPlayedButtonSound[BUTTON_TATE_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonTateAnimeMax() {
    if (mpButtonTate != NULL) {
        if (mpButtonTate->getAlphaRate() != 1.0f) {
            mpButtonTate->setAlphaRate(1.0f);
            mpButtonTate->alphaAnimeStart(5);

            if (mpButtonTate->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_TATE_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_TATE_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonNunZAnimeMin() {
    if (mpButtonNunZ != NULL) {
        if (mpButtonNunZ->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_NUNZ_e] == 0) {
                mButtonTimers[BUTTON_NUNZ_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_is3DSetFlag(1);
            }
            #endif
            mpButtonNunZ->setAlphaRate(0.0f);
            mpButtonNunZ->alphaAnimeStart(0);

            if (mpButtonNunZ->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_NUNZ_e);
                mPlayedButtonSound[BUTTON_NUNZ_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonNunZAnimeMax() {
    if (mpButtonNunZ != NULL) {
        if (mpButtonNunZ->getAlphaRate() != 1.0f) {
            if (dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) {
                mpButtonNunZ->setAlphaRate(1.0f);
                mpButtonNunZ->alphaAnimeStart(5);
            } else {
                mpButtonNunZ->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonNunZ, 5);
            }

            if (mpButtonNunZ->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_NUNZ_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_NUNZ_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonNunCAnimeMin() {
    if (mpButtonNunC != NULL) {
        if (mpButtonNunC->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_NUNC_e] == 0) {
                mButtonTimers[BUTTON_NUNC_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_is3DSetFlag(1);
            }
            #endif
            mpButtonNunC->setAlphaRate(0.0f);
            mpButtonNunC->alphaAnimeStart(0);

            if (mpButtonNunC->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_NUNC_e);
                mPlayedButtonSound[BUTTON_NUNC_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonNunCAnimeMax() {
    if (mpButtonNunC != NULL) {
        if (mpButtonNunC->getAlphaRate() != 1.0f) {
            if (dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) {
                mpButtonNunC->setAlphaRate(1.0f);
                mpButtonNunC->alphaAnimeStart(5);
            } else {
                mpButtonNunC->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonNunC, 5);
            }

            if (mpButtonNunC->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_NUNC_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_NUNC_e] = true;
            }
        }
    }
}

// HD: new
void dMeterButton_c::setAlphaButtonHdAnimeMin() {
    if (mpButtonHd != NULL) {
        if (mpButtonHd->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_HD_e] == 0) {
                mButtonTimers[BUTTON_HD_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_is3DSetFlag(1);
            }
            #endif
            mpButtonHd->setAlphaRate(0.0f);
            mpButtonHd->alphaAnimeStart(0);

            if (mpButtonHd->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_HD_e);
                mPlayedButtonSound[BUTTON_HD_e] = false;
            }
        }
    }
}

// HD: new
void dMeterButton_c::setAlphaButtonHdAnimeMax() {
    if (mpButtonHd != NULL) {
        if (mpButtonHd->getAlphaRate() != 1.0f) {
            if (dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) {
                mpButtonHd->setAlphaRate(1.0f);
                mpButtonHd->alphaAnimeStart(5);
            } else {
                mpButtonHd->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonHd, 5);
            }

            if (mpButtonHd->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_HD_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_HD_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonBinAnimeMin() {
    if (mpButtonBin != NULL) {
        if (mpButtonBin->getAlphaRate() != 0.0f) {
            if (mButtonTimers[BUTTON_BIN_e] == 0) {
                mButtonTimers[BUTTON_BIN_e] = 30;
            }

            #if DEBUG
            if (!dComIfGp_isDoSetFlag(1)) {
                dComIfGp_is3DSetFlag(1);
            }
            #endif
            mpButtonBin->setAlphaRate(0.0f);
            mpButtonBin->alphaAnimeStart(0);

            if (mpButtonBin->getAlphaRate() == 0.0f) {
                hide_button(BUTTON_BIN_e);
                mPlayedButtonSound[BUTTON_BIN_e] = false;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonBinAnimeMax() {
    if (mpButtonBin != NULL) {
        if (mpButtonBin->getAlphaRate() != 1.0f) {
            if (dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) {
                mpButtonBin->setAlphaRate(1.0f);
                mpButtonBin->alphaAnimeStart(5);
            } else {
                mpButtonBin->setAlphaRate(1.0f);
                dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpButtonBin, 5);
            }

            if (mpButtonBin->getAlphaRate() == 1.0f && !mPlayedButtonSound[BUTTON_BIN_e]) {
                mDoAud_seStart(Z2SE_SY_HINT_BUTTON, NULL, 0, 0);
                mPlayedButtonSound[BUTTON_BIN_e] = true;
            }
        }
    }
}

void dMeterButton_c::setAlphaButtonOAnimeMin(int param_0) {
    if (mpText[param_0]->getAlphaRate() != 0.0f) {
        isFastSet(param_0);
        mpText[param_0]->setAlphaRate(0.0f);
        mpText[param_0]->alphaAnimeStart(0);
    }
}

void dMeterButton_c::setAlphaButtonOAnimeMax(int param_0) {
    if (mpText[param_0]->getAlphaRate() != 1.0f) {
        if (isFastSet(param_0)) {
            mpText[param_0]->setAlphaRate(1.0f);
            mpText[param_0]->alphaAnimeStart(5);
        } else {
            mpText[param_0]->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpText[param_0], 5);
        }
    }
}

void dMeterButton_c::setAlphaIconAnimeMin() {
    if (mpItem_c->getAlphaRate() != 0.0f) {
        if (field_0x518 != 0xFF) {
            isFastSet(field_0x518);
        }

        mpItem_c->setAlphaRate(0.0f);
        mpItem_c->alphaAnimeStart(0);
        field_0x518 = 0xFF;
    }
}

void dMeterButton_c::setAlphaIconAnimeMax() {
    if (mpItem_c->getAlphaRate() != 1.0f) {
        if (field_0x518 != 0xFF && isFastSet(field_0x518)) {
            mpItem_c->setAlphaRate(1.0f);
            mpItem_c->alphaAnimeStart(5);
        } else {
            mpItem_c->setAlphaRate(1.0f);
            dMeter2Info_getMeterClass()->getMeterDrawPtr()->setAlphaAnimeMax(mpItem_c, 5);
        }
    }
}

bool dMeterButton_c::isClose() {
    if (mpButtonA->getAlphaRate() == 0.0f &&
        mpButtonB->getAlphaRate() == 0.0f &&
        mpButton3D->getAlphaRate() == 0.0f &&
        mpButtonC->getAlphaRate() == 0.0f &&
        mpButtonS->getAlphaRate() == 0.0f &&
        mpButtonNun->getAlphaRate() == 0.0f &&
        mpButtonRemo->getAlphaRate() == 0.0f &&
        mpButtonRemo2->getAlphaRate() == 0.0f &&
        mpButtonAR->getAlphaRate() == 0.0f &&
        mpButtonNURE->getAlphaRate() == 0.0f &&
        mpButtonReel->getAlphaRate() == 0.0f &&
        mpButtonReel2->getAlphaRate() == 0.0f &&
        mpButtonAB->getAlphaRate() == 0.0f &&
        mpButtonTate->getAlphaRate() == 0.0f &&
        mpButtonNunZ->getAlphaRate() == 0.0f &&
        mpButtonNunC->getAlphaRate() == 0.0f &&
        mpButtonZL->getAlphaRate() == 0.0f &&
        mpButtonHd->getAlphaRate() == 0.0f &&
        mpStickL->getAlphaRate() == 0.0f &&
        mpStickR->getAlphaRate() == 0.0f &&
        mpButtonZ->getAlphaRate() == 0.0f &&
        mpButtonR->getAlphaRate() == 0.0f &&
        mpMidnaAll->getAlphaRate() == 0.0f &&
        mpViewChange->getAlphaRate() == 0.0f &&
        mpButtonX->getAlphaRate() == 0.0f &&
        mpButtonY->getAlphaRate() == 0.0f &&
        mpButtonBin->getAlphaRate() == 0.0f &&
        mpText[0]->getAlphaRate() == 0.0f &&
        mpText[1]->getAlphaRate() == 0.0f &&
        mpItem_c->getAlphaRate() == 0.0f)
    {
        return true;
    }

    return false;
}

void dMeterButton_c::setString(char* i_string, u8 i_button, u8 param_2, u8 param_3) {
    if (strcmp(mButtonText[param_2], i_string) != 0 || mShowButton[param_2] != i_button) {
        if (param_2 == 0 && strcmp(mButtonText[1], i_string) == 0 &&
            ((i_button == BUTTON_A_e && mShowButton[1] == BUTTON_A_e) ||
             (i_button == BUTTON_B_e && mShowButton[1] == BUTTON_B_e) ||
             (i_button == BUTTON_R_e && mShowButton[1] == BUTTON_R_e) ||
             (i_button == BUTTON_Z_e && mShowButton[1] == BUTTON_Z_e) ||
             (i_button == BUTTON_3D_e && mShowButton[1] == BUTTON_3D_e) ||
             (i_button == BUTTON_C_e && mShowButton[1] == BUTTON_C_e) ||
             (i_button == BUTTON_S_e && mShowButton[1] == BUTTON_S_e) ||
             (i_button == BUTTON_X_e && mShowButton[1] == BUTTON_X_e) ||
             (i_button == BUTTON_Y_e && mShowButton[1] == BUTTON_Y_e) ||
             (i_button == BUTTON_NUN_e && mShowButton[1] == BUTTON_NUN_e) ||
             (i_button == BUTTON_REMO_e && mShowButton[1] == BUTTON_REMO_e) ||
             (i_button == BUTTON_REMO2_e && mShowButton[1] == BUTTON_REMO2_e) ||
             (i_button == BUTTON_AR_e && mShowButton[1] == BUTTON_AR_e) ||
             (i_button == BUTTON_3DB_e && mShowButton[1] == BUTTON_3DB_e) ||
             (i_button == BUTTON_NURE_e && mShowButton[1] == BUTTON_NURE_e) ||
             (i_button == BUTTON_REEL_e && mShowButton[1] == BUTTON_REEL_e) ||
             (i_button == BUTTON_REEL2_e && mShowButton[1] == BUTTON_REEL2_e) ||
             (i_button == BUTTON_AB_e && mShowButton[1] == BUTTON_AB_e) ||
             (i_button == BUTTON_TATE_e && mShowButton[1] == BUTTON_TATE_e) ||
             (i_button == BUTTON_NUNZ_e && mShowButton[1] == BUTTON_NUNZ_e) ||
             (i_button == BUTTON_NUNC_e && mShowButton[1] == BUTTON_NUNC_e) ||
             (i_button == BUTTON_HD_e && mShowButton[1] == BUTTON_HD_e) ||
             (i_button == BUTTON_BIN_e && mShowButton[1] == BUTTON_BIN_e)))
        {
            if (i_button == BUTTON_B_e && mShowButton[1] == BUTTON_B_e) {
                return;
            }

            field_0x328[param_2] = field_0x328[1];
            mShowButton[param_2] = mShowButton[1];
            field_0x4f6[param_2] = field_0x4f6[1];
            field_0x4fa[param_2] = field_0x4fa[1];
            field_0x314[param_2] = field_0x314[1];
            field_0x2c8[param_2] = field_0x2c8[1];
            mTextCenterX[param_2] = mTextCenterX[1];
            hide_button(mShowButton[1]);
        } else if (param_2 == 1 && (strcmp(mButtonText[0], i_string) == 0) &&
                   ((i_button == BUTTON_A_e && mShowButton[0] == BUTTON_A_e) ||
                    (i_button == BUTTON_B_e && mShowButton[0] == BUTTON_B_e) ||
                    (i_button == BUTTON_R_e && mShowButton[0] == BUTTON_R_e) ||
                    (i_button == BUTTON_Z_e && mShowButton[0] == BUTTON_Z_e) ||
                    (i_button == BUTTON_3D_e && mShowButton[0] == BUTTON_3D_e) ||
                    (i_button == BUTTON_C_e && mShowButton[0] == BUTTON_C_e) ||
                    (i_button == BUTTON_S_e && mShowButton[0] == BUTTON_S_e) ||
                    (i_button == BUTTON_X_e && mShowButton[0] == BUTTON_X_e) ||
                    (i_button == BUTTON_Y_e && mShowButton[0] == BUTTON_Y_e) ||
                    (i_button == BUTTON_NUN_e && mShowButton[0] == BUTTON_NUN_e) ||
                    (i_button == BUTTON_REMO_e && mShowButton[0] == BUTTON_REMO_e) ||
                    (i_button == BUTTON_REMO2_e && mShowButton[0] == BUTTON_REMO2_e) ||
                    (i_button == BUTTON_AR_e && mShowButton[0] == BUTTON_AR_e) ||
                    (i_button == BUTTON_3DB_e && mShowButton[0] == BUTTON_3DB_e) ||
                    (i_button == BUTTON_NURE_e && mShowButton[0] == BUTTON_NURE_e) ||
                    (i_button == BUTTON_REEL_e && mShowButton[0] == BUTTON_REEL_e) ||
                    (i_button == BUTTON_REEL2_e && mShowButton[0] == BUTTON_REEL2_e) ||
                    (i_button == BUTTON_AB_e && mShowButton[0] == BUTTON_AB_e) ||
                    (i_button == BUTTON_TATE_e && mShowButton[0] == BUTTON_TATE_e) ||
                    (i_button == BUTTON_NUNZ_e && mShowButton[0] == BUTTON_NUNZ_e) ||
                    (i_button == BUTTON_NUNC_e && mShowButton[0] == BUTTON_NUNC_e) ||
                    (i_button == BUTTON_HD_e && mShowButton[0] == BUTTON_HD_e) ||
                    (i_button == BUTTON_BIN_e && mShowButton[0] == BUTTON_BIN_e)))
        {
            field_0x328[param_2] = field_0x328[0];
            mShowButton[param_2] = mShowButton[0];
            field_0x314[param_2] = field_0x314[0];
            field_0x2c8[param_2] = field_0x2c8[0];
            mTextCenterX[param_2] = mTextCenterX[0];
        } else {
            mShowButton[param_2] = i_button;
            field_0x4f6[param_2] = 0;
            field_0x4fa[param_2] = 0;
            field_0x314[param_2] = 0.0f;

            if (strcmp(mButtonText[0], i_string) != 0 && strcmp(mButtonText[1], i_string) != 0) {
                field_0x516[param_2] = 1;
            }
        }

        f32 centerPosCalc = getCenterPosCalc(i_button, i_string, param_2);
        f32 temp_f2_2;
        
        if (param_2 == 0 && mShowButton[1] == BUTTON_NONE_e) {
            field_0x320[param_2] = 0.0f;
        } else if (dComIfGp_is3DSetFlag(8)) {
            temp_f2_2 = 0.0f;
            field_0x320[0] = field_0x320[1] = 0.0f;
        } else {
            temp_f2_2 = g_drawHIO.mEmpButton.mDisplaySpace + (field_0x208[0] + field_0x208[1]);

            field_0x320[0] = (field_0x208[0] * 0.5f) - (temp_f2_2 * 0.5f);
            field_0x320[1] = (temp_f2_2 * 0.5f) - (field_0x208[1] * 0.5f);
        }
    }

    strcpy(mButtonText[param_2], i_string);

    if (param_3 != 0) {
        field_0x518 = param_2;
    } else if (field_0x518 == (param_2 == 0 ? 0 : 1)) {
        field_0x518 = 0xFF;
    }

    // HD: two text boxes for each text
    for (int i = 0; i < 2; i++) {
        strcpy(mpTextBox[param_2 == 0 ? i : 2 + i]->getStringPtr(), i_string);
    }

    if (dComIfGp_is3DSetFlag(8) && i_button == BUTTON_3D_e) {
        for (int i = 0; i < 4; i++) {
            strcpy(mpViewChangeTextBox[i]->getStringPtr(), i_string);
        }
    }
}

void dMeterButton_c::hideAll() {
    mpButtonScreen->search('ROOT')->hide();

    if (mpViewChangeScreen != NULL) {
        mpViewChangeScreen->search('ROOT')->hide();
    }

    mpFkAll_c->hide();
    mpTmRoot_c->hide();
}

f32 dMeterButton_c::getCenterPosCalc(u8 i_button, char* i_string, int param_2) {
    f32 var_f0;
    f32 var_f3;
    f32 rv;
    // HD: other languages are wider on a 4:3 screen
    f32 temp_f0 = 1.0f;
    if (!isJapaneseText() && !mDoGph_gInf_c::isWide()) {
        temp_f0 = 1.3289474f;
    }

    field_0x208[param_2] =
        (mTextScale[param_2] * dMeter2Info_getStringLength(mpTextBox[0], i_string)) * temp_f0;

    if (field_0x518 == param_2 && mShowButton[param_2] == 1) {
        field_0x208[param_2] = mButtonBScale * mpButtonScreen->search(MULTI_CHAR('fishing'))->getWidth();
    }

    field_0x2c8[param_2] = field_0x208[param_2];
    f32 fVar1 = (mTextScale[param_2] * mpTextBox[0]->getWidth());
    f32 temp_f31 = mTextCenterX[param_2] - (fVar1 * 0.5f);
    f32 temp_f30 = temp_f31 + field_0x208[param_2];

    // f32* temp_r30 = mButtonWidth;
    mButtonWidth[i_button] = 0.0f;

    switch (i_button) {
    case BUTTON_A_e:
        mButtonWidth[i_button] = mButtonAScale * mpButtonScreen->search(MULTI_CHAR('a_btn_c2'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_B_e:
        mButtonWidth[i_button] = mButtonBScale * mpButtonScreen->search(MULTI_CHAR('b_btn_cp'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_R_e:
        mButtonWidth[i_button] = mButtonRScale * mpButtonScreen->search(MULTI_CHAR('r_txt'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_Z_e:
        // clang-format off
        {
            CPaneMgr pane;
            Mtx m, m2;
            Vec sp124 = pane.getGlobalVtx(mpButtonZ->getPanePtr(), &m, 0, true, 0);
            Vec sp130 = pane.getGlobalVtx(mpButtonZ->getPanePtr(), &m, 3, true, 0);
            Vec sp13C = pane.getGlobalVtx(mpButtonScreen->search(MULTI_CHAR('midona')), &m2, 0, true, 0);
            Vec sp148 = pane.getGlobalVtx(mpButtonScreen->search(MULTI_CHAR('midona')), &m2, 3, true, 0);

            f32 var_f2;
            if (sp124.x > sp13C.x) {
                var_f2 = sp13C.x;
            } else {
                var_f2 = sp124.x;
            }

            f32 var_f1;
            if (sp130.x > sp148.x) {
                var_f1 = sp130.x;
            } else {
                var_f1 = sp148.x;
            }

            mButtonWidth[i_button] = var_f1 - var_f2;
        }
        // clang-format on
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_3D_e:
        mButtonWidth[i_button] = mButton3DScale * mpButtonScreen->search(MULTI_CHAR('as_btn1'))->getWidth();

        if (dComIfGp_get3DDirection() & DIR_LEFT_e) {
            mButtonWidth[i_button] += mButton3DScale * mpButtonScreen->search(MULTI_CHAR('yaji04'))->getWidth();
        }

        if (dComIfGp_get3DDirection() & DIR_RIGHT_e) {
            mButtonWidth[i_button] += mButton3DScale * mpButtonScreen->search(MULTI_CHAR('yaji02'))->getWidth();
        }

        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_C_e:
        mButtonWidth[i_button] = mButtonCScale * mpButtonScreen->search(MULTI_CHAR('juji_btn'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_S_e:
        mButtonWidth[i_button] = mButtonSScale * mpButtonScreen->search(MULTI_CHAR('a_btn2'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_X_e:
        mButtonWidth[i_button] = mButtonXScale * mpButtonScreen->search(MULTI_CHAR('x_txt'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_Y_e:
        mButtonWidth[i_button] = mButtonYScale * mpButtonScreen->search(MULTI_CHAR('y_txt'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_NUN_e:
        mButtonWidth[i_button] = mButtonNunScale * mpButtonScreen->search(MULTI_CHAR('nstick_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_REMO_e:
        mButtonWidth[i_button] = mButtonRemoScale * mpButtonScreen->search(MULTI_CHAR('rimoco_n'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_REMO2_e:
        mButtonWidth[i_button] = mButtonRemo2Scale * mpButtonScreen->search(MULTI_CHAR('action_n'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_AR_e:
        mButtonWidth[i_button] = mButtonARScale * mpButtonScreen->search(MULTI_CHAR('a_to_r_n'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_NURE_e:
        mButtonWidth[i_button] = mButtonNUREScale * mpButtonScreen->search(MULTI_CHAR('nu_re_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_REEL_e:
        mButtonWidth[i_button] = mButtonReelScale * mpButtonScreen->search(MULTI_CHAR('n_kuru_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_REEL2_e:
        mButtonWidth[i_button] = mButtonReel2Scale * mpButtonScreen->search(MULTI_CHAR('n_only_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_AB_e:
        mButtonWidth[i_button] = mButtonReel2Scale * mpButtonScreen->search(MULTI_CHAR('AB_null'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_TATE_e:
        mButtonWidth[i_button] = mButtonTateScale * mpButtonScreen->search(MULTI_CHAR('tate_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_NUNZ_e:
        mButtonWidth[i_button] = mButtonNunZScale * mpButtonScreen->search(MULTI_CHAR('z_btn_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_NUNC_e:
        mButtonWidth[i_button] = mButtonNunCScale * mpButtonScreen->search(MULTI_CHAR('c_btn_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    case BUTTON_HD_e:
        mButtonWidth[i_button] = mButtonAScale * mpButtonScreen->search(MULTI_CHAR('zr_btn_n'))->getWidth();
        field_0x330[i_button] = field_0x208[param_2] + mButtonWidth[i_button];
        break;
    case BUTTON_BIN_e:
        mButtonWidth[i_button] = mButtonBinScale * mpButtonScreen->search(MULTI_CHAR('bottl_n'))->getWidth();
        field_0x330[i_button] = 0.0f;
        break;
    }

    field_0x208[param_2] += mButtonWidth[i_button];

    var_f0 = (mButtonCenterX[i_button] + field_0x330[i_button]) - (mButtonWidth[i_button] * 0.5f);
    var_f3 = (mButtonCenterX[i_button] + field_0x330[i_button]) + (mButtonWidth[i_button] * 0.5f);
    f32 var_f29;
    f32 var_f28;

    if (param_2 == 0 && mShowButton[1] == BUTTON_NONE_e) {
        var_f29 = temp_f31 + mButtonWidth[i_button];
        var_f28 = temp_f30 + mButtonWidth[i_button];
    } else {
        if (var_f0 < temp_f31) {
            var_f29 = var_f0;
        } else {
            var_f29 = temp_f31;
        }

        if (var_f3 > temp_f30) {
            var_f28 = var_f3;
        } else {
            var_f28 = temp_f30;
        }
    }

    rv = (var_f29 + var_f28) * 0.5f;
    return rv;
}

void dMeterButton_c::trans_button(int i_idx, f32 param_1) {
    // where the text goes
    enum {
        TEXT_RIGHT_e,   // right of the button
        TEXT_LEFT_e,    // left of the button
        TEXT_CENTER_e,  // in the middle, over a wide picture
    };

    u8 button = mShowButton[i_idx];

    if (button != BUTTON_NONE_e) {
        f32 screenCenter = (mDoGph_gInf_c::getMinXF() + mDoGph_gInf_c::getMaxX()) * 0.5f;

        // HD: less space between button and text on a wide screen
        f32 space = 20.0f;
        if (mDoGph_gInf_c::isWide()) {
            space = isJapaneseText() ? 0.0f : 10.0f;
        }

        mButtonTransX[button] = screenCenter - mButtonCenterX[button];

        f32 allWidth = mButtonWidth[button] + field_0x2c8[i_idx] + space;
        f32 buttonShift = (allWidth * 0.5f) - (mButtonWidth[button] * 0.5f);
        f32 offsetY = 0.0f;
        int textPlace = TEXT_RIGHT_e;
        CPaneMgr* pane = NULL;
        bool hasButton = true;
        f32 posX = 0.0f;
        f32 posY = 0.0f;

        // HD: the text is on the right side of nearly all buttons. Some of them are not in every screen
        switch (button) {
        case BUTTON_A_e:
            pane = mpButtonA;
            posX = mButtonAPosX;
            posY = mButtonAPosY;
            break;
        case BUTTON_B_e:
            pane = mpButtonB;
            posX = mButtonBPosX;
            posY = mButtonBPosY;
            break;
        case BUTTON_R_e:
            pane = mpButtonR;
            posX = mButtonRPosX;
            posY = mButtonRPosY;
            break;
        case BUTTON_Z_e:
            pane = mpButtonZ;
            posX = mButtonZPosX;
            posY = mButtonZPosY;
            textPlace = TEXT_LEFT_e;
            break;
        case BUTTON_3D_e:
            pane = mpButton3D;
            posX = mButton3DPosX;
            posY = mButton3DPosY;
            break;
        case BUTTON_C_e:
            pane = mpButtonC;
            posX = mButtonCPosX;
            posY = mButtonCPosY;
            break;
        case BUTTON_S_e:
            pane = mpButtonS;
            posX = mButtonSPosX;
            posY = mButtonSPosY;
            offsetY = mButtonSPosY;
            break;
        case BUTTON_X_e:
            pane = mpButtonX;
            posX = mButtonXPosX;
            posY = mButtonXPosY;
            break;
        case BUTTON_Y_e:
            pane = mpButtonY;
            posX = mButtonYPosX;
            posY = mButtonYPosY;
            break;
        case BUTTON_NUN_e:
            pane = mpButtonNun;
            hasButton = pane != NULL;
            posX = mButtonNunPosX;
            posY = mButtonNunPosY;
            break;
        case BUTTON_REMO_e:
            pane = mpButtonRemo;
            hasButton = pane != NULL;
            posX = mButtonRemoPosX;
            posY = mButtonRemoPosY;
            break;
        case BUTTON_REMO2_e:
            pane = mpButtonRemo2;
            hasButton = pane != NULL;
            posX = mButtonRemo2PosX;
            posY = mButtonRemo2PosY;
            break;
        case BUTTON_AR_e:
            pane = mpButtonAR;
            hasButton = pane != NULL;
            posX = mButtonARPosX;
            posY = mButtonARPosY;
            break;
        case BUTTON_NURE_e:
            pane = mpButtonNURE;
            posX = mButtonNUREPosX;
            posY = mButtonNUREPosY;
            textPlace = TEXT_CENTER_e;
            break;
        case BUTTON_REEL_e:
            pane = mpButtonReel;
            hasButton = pane != NULL;
            posX = mButtonReelPosX;
            posY = mButtonReelPosY;
            break;
        case BUTTON_REEL2_e:
            pane = mpButtonReel2;
            hasButton = pane != NULL;
            posX = mButtonReel2PosX;
            posY = mButtonReel2PosY;
            break;
        case BUTTON_AB_e:
            pane = mpButtonAB;
            posX = mButtonABPosX;
            posY = mButtonABPosY;
            textPlace = TEXT_LEFT_e;
            break;
        case BUTTON_TATE_e:
            pane = mpButtonTate;
            hasButton = pane != NULL;
            posX = mButtonTatePosX;
            posY = mButtonTatePosY;
            break;
        case BUTTON_NUNZ_e:
            pane = mpButtonNunZ;
            hasButton = pane != NULL;
            posX = mButtonNunZPosX;
            posY = mButtonNunZPosY;
            break;
        case BUTTON_NUNC_e:
            pane = mpButtonNunC;
            hasButton = pane != NULL;
            posX = mButtonNunCPosX;
            posY = mButtonNunCPosY;
            break;
        case BUTTON_HD_e:
            pane = mpButtonHd;
            posX = mButtonAPosX;
            posY = mButtonAPosY;
            break;
        case BUTTON_BIN_e:
            pane = mpButtonBin;
            hasButton = pane != NULL;
            posX = mButtonBinPosX;
            posY = mButtonBinPosY;
            break;
        default:
            hasButton = false;
            break;
        }

        if (!hasButton) {
            textPlace = TEXT_LEFT_e;
        }

        field_0x330[button] = textPlace == TEXT_RIGHT_e ? -buttonShift : buttonShift;

        if (hasButton) {
            f32 transX = param_1 + (posX + mButtonTransX[button]);
            if (textPlace != TEXT_CENTER_e) {
                transX += field_0x330[button];
            }
            if (pane != NULL || (button != BUTTON_NURE_e && button != BUTTON_AB_e)) {
                paneTrans(pane, transX, posY, 0xFF);
            }
        }

        f32 textX = (field_0x38c * 0.5f) + (field_0x390 + (screenCenter - mTextCenterX[i_idx]));
        switch (textPlace) {
        case TEXT_LEFT_e:
            textX -= allWidth * 0.5f;
            break;
        case TEXT_RIGHT_e:
            textX = mButtonWidth[button] + (textX - (allWidth * 0.5f));
            if (mDoGph_gInf_c::isWide()) {
                textX -= field_0x390;
            }
            break;
        case TEXT_CENTER_e:
            textX -= field_0x2c8[i_idx] * 0.5f;
            break;
        }

        paneTrans(mpText[i_idx], param_1 + (mTextPosX[i_idx] + textX),
                  (mTextPosY[i_idx] + offsetY) - 2.0f, i_idx);

        if (field_0x518 == i_idx) {
            paneTrans(mpItem_c, mItemPosX + param_1, mItemPosY, 0xFF);
        }
    }
}

void dMeterButton_c::hide_button(u8 i_button) {
    if (mShowButton[0] == i_button) {
        if (mShowButton[1] != BUTTON_NONE_e && mShowButton[1] != BUTTON_B_e) {
            mShowButton[0] = mShowButton[1];
            mShowButton[1] = BUTTON_NONE_e;

            field_0x4f6[0] = field_0x4f6[1];
            field_0x4fa[0] = field_0x4fa[1];
            field_0x4f6[1] = 0;
            field_0x4fa[1] = 0;

            strcpy(mButtonText[1], "");
            mpText[0]->alphaAnimeStart(mpText[1]->getAlphaTimer());
            mpText[0]->setAlphaRate(mpText[1]->getAlphaRate());
            mpText[1]->alphaAnimeStart(0);
            mpText[1]->setAlphaRate(0.0f);
            mpItem_c->setAlphaRate(0.0f);
        } else {
            mShowButton[0] = BUTTON_NONE_e;
            field_0x4f6[0] = 0;
            field_0x4fa[0] = 0;
            strcpy(mButtonText[0], "");
        }
    } else if (mShowButton[1] == i_button) {
        mShowButton[1] = BUTTON_NONE_e;
        field_0x4f6[1] = 0;
        field_0x4fa[1] = 0;
        field_0x320[0] = 0.0f;
        strcpy(mButtonText[1], "");
    }
}

void dMeterButton_c::pikariCheck() {
    for (int i = 0; i < 2; i++) {
        if (field_0x516[i] != 0) {
            if ((isButtonShowBit(BUTTON_A_e) && mShowButton[i] == BUTTON_A_e) ||
                (isButtonShowBit(BUTTON_B_e) && mShowButton[i] == BUTTON_B_e) ||
                (isButtonShowBit(BUTTON_R_e) && mShowButton[i] == BUTTON_R_e) ||
                (isButtonShowBit(BUTTON_Z_e) && mShowButton[i] == BUTTON_Z_e) ||
                (isButtonShowBit(BUTTON_3D_e) && mShowButton[i] == BUTTON_3D_e) ||
                (isButtonShowBit(BUTTON_C_e) && mShowButton[i] == BUTTON_C_e) ||
                (isButtonShowBit(BUTTON_S_e) && mShowButton[i] == BUTTON_S_e) ||
                (isButtonShowBit(BUTTON_X_e) && mShowButton[i] == BUTTON_X_e) ||
                (isButtonShowBit(BUTTON_Y_e) && mShowButton[i] == BUTTON_Y_e) ||
                (isButtonShowBit(BUTTON_NUN_e) && mShowButton[i] == BUTTON_NUN_e) ||
                (isButtonShowBit(BUTTON_REMO_e) && mShowButton[i] == BUTTON_REMO_e) ||
                (isButtonShowBit(BUTTON_REMO2_e) && mShowButton[i] == BUTTON_REMO2_e) ||
                (isButtonShowBit(BUTTON_AR_e) & 1 && mShowButton[i] == BUTTON_AR_e) ||
                (isButtonShowBit(BUTTON_3DB_e) && mShowButton[i] == BUTTON_3DB_e) ||
                (isButtonShowBit(BUTTON_NURE_e) && mShowButton[i] == BUTTON_NURE_e) ||
                (isButtonShowBit(BUTTON_REEL_e) && mShowButton[i] == BUTTON_REEL_e) ||
                (isButtonShowBit(BUTTON_REEL2_e) && mShowButton[i] == BUTTON_REEL2_e) ||
                (isButtonShowBit(BUTTON_AR_e) && mShowButton[i] == BUTTON_AR_e) ||
                (isButtonShowBit(BUTTON_NUNZ_e) && mShowButton[i] == BUTTON_NUNZ_e) ||
                (isButtonShowBit(BUTTON_NUNC_e) && mShowButton[i] == BUTTON_NUNC_e) ||
                (isButtonShowBit(BUTTON_BIN_e) && mShowButton[i] == BUTTON_BIN_e))
            {
                if ((dComIfGp_isDoSetFlag(1) && mShowButton[i] == BUTTON_A_e) ||
                    (dComIfGp_isASetFlag(1) && mShowButton[i] == BUTTON_B_e) ||
                    (dComIfGp_isRSetFlag(1) && mShowButton[i] == BUTTON_R_e) ||
                    (dComIfGp_isZSetFlag(1) && mShowButton[i] == BUTTON_Z_e) ||
                    (dComIfGp_is3DSetFlag(1) && mShowButton[i] == BUTTON_3D_e) ||
                    (dComIfGp_isCStickSetFlag(1) && mShowButton[i] == BUTTON_C_e) ||
                    (dComIfGp_isSButtonSetFlag(1) && mShowButton[i] == BUTTON_S_e) ||
                    (dComIfGp_isXSetFlag(1) && mShowButton[i] == BUTTON_X_e) ||
                    (dComIfGp_isYSetFlag(1) && mShowButton[i] == BUTTON_Y_e) ||
                    (dComIfGp_isNunSetFlag(1) && mShowButton[i] == BUTTON_NUN_e) ||
                    (dComIfGp_isRemoConSetFlag(1) && mShowButton[i] == BUTTON_REMO_e) ||
                    (dComIfGp_isRemoConSetFlag(1) && mShowButton[i] == BUTTON_REMO2_e) ||
                    ((dComIfGp_isASetFlag(1) || dComIfGp_isRemoConSetFlag(1)) &&
                     mShowButton[i] == BUTTON_REMO_e) ||
                    ((dComIfGp_isDoSetFlag(1) || dComIfGp_is3DSetFlag(1)) &&
                     mShowButton[i] == BUTTON_3DB_e) ||
                    ((dComIfGp_isRemoConSetFlag(1) || dComIfGp_isNunSetFlag(1)) &&
                     mShowButton[i] == BUTTON_NURE_e) ||
                    ((dComIfGp_isRemoConSetFlag(1) || dComIfGp_isNunSetFlag(1)) &&
                     mShowButton[i] == BUTTON_REEL_e) ||
                    (dComIfGp_isNunSetFlag(1) && mShowButton[i] == BUTTON_REEL2_e) ||
                    ((dComIfGp_isDoSetFlag(1) || dComIfGp_isASetFlag(1)) &&
                     mShowButton[i] == BUTTON_AR_e) ||
                    (dComIfGp_isNunZSetFlag(1) && mShowButton[i] == BUTTON_NUNZ_e) ||
                    (dComIfGp_isNunCSetFlag(1) && mShowButton[i] == BUTTON_NUNC_e) ||
                    (dComIfGp_isBottleSetFlag(1) && mShowButton[i] == BUTTON_BIN_e))
                {
                    field_0x314[i] = 18.0f - g_drawHIO.mEmpButton.mPikariFastAnimSpeed;
                } else {
                    field_0x314[i] = 18.0f - g_drawHIO.mEmpButton.mPikariAnimSpeed;
                }
            }

            field_0x516[i] = 0;
        }
    }
}

void dMeterButton_c::paneTrans(CPaneMgr* i_pane, f32 i_transX, f32 i_transY, u8 unused) {
    i_pane->paneTrans(i_transX, i_transY);
}
