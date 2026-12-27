/**
 * d_file_sel_amiibo.cpp
 * HD: new. The window with the hearts and the level that a figure (amiibo) remembers.
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_file_sel_amiibo.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_com_inf_game.h"
#include "d/d_meter2_info.h"
#include "d/d_pane_class_alpha.h"
#include "f_op/f_op_msg_mng.h"
#include "m_Do/m_Do_audio.h"
#include <cmath>
#include <cstdio>
#include <cstring>

static JUtility::TColor l_diffColor(255, 224, 97, 255);

static u64 l_textTag[] = {
    MULTI_CHAR('level_l'), MULTI_CHAR('level_v'), MULTI_CHAR('w_htdiff'),
    MULTI_CHAR('t_newrec'), MULTI_CHAR('w_htdif1'),
};

static u64 l_baseTag[] = {
    MULTI_CHAR('heab_20'), MULTI_CHAR('heab_21'), MULTI_CHAR('heab_22'), MULTI_CHAR('heab_23'),
    MULTI_CHAR('heab_24'), MULTI_CHAR('heab_25'), MULTI_CHAR('heab_26'), MULTI_CHAR('heab_27'),
    MULTI_CHAR('heab_28'), MULTI_CHAR('heab_29'), MULTI_CHAR('heab_30'), MULTI_CHAR('heab_31'),
    MULTI_CHAR('heab_32'), MULTI_CHAR('heab_33'), MULTI_CHAR('heab_34'), MULTI_CHAR('heab_35'),
    MULTI_CHAR('heab_36'), MULTI_CHAR('heab_37'), MULTI_CHAR('heab_38'), MULTI_CHAR('heab_39'),
};

static u64 l_heartTag[] = {
    MULTI_CHAR('hear_20'), MULTI_CHAR('hear_21'), MULTI_CHAR('hear_22'), MULTI_CHAR('hear_23'),
    MULTI_CHAR('hear_24'), MULTI_CHAR('hear_25'), MULTI_CHAR('hear_26'), MULTI_CHAR('hear_27'),
    MULTI_CHAR('hear_28'), MULTI_CHAR('hear_29'), MULTI_CHAR('hear_30'), MULTI_CHAR('hear_31'),
    MULTI_CHAR('hear_32'), MULTI_CHAR('hear_33'), MULTI_CHAR('hear_34'), MULTI_CHAR('hear_35'),
    MULTI_CHAR('hear_36'), MULTI_CHAR('hear_37'), MULTI_CHAR('hear_38'), MULTI_CHAR('hear_39'),
};

// one, two and three quarters, and a full heart
static const char* l_heartTex[] = {
    "tt_heart_01.bti",
    "tt_heart_02.bti",
    "tt_heart_03.bti",
    "tt_heart_00.bti",
};

void dDlst_FileAmiibo_c::draw() {
    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();

    if (mBasePane != NULL) {
        Mtx m;
        MtxP glb_mtx = mBasePane->getGlbMtx();
        MTXScale(m, mBasePane->getWidth() / mDatPane->getWidth(),
                 mBasePane->getHeight() / mDatPane->getHeight(), 1.0f);
        MTXConcat(glb_mtx, m, glb_mtx);
        Scr->search(MULTI_CHAR('Nm_02'))->setMtx(glb_mtx);
    }

    Scr->draw(0.0f, 0.0f, graf_ctx);
}

void dFile_amiibo_c::screenSet() {
    mDraw.Scr = new J2DScreen();
    mDraw.Scr->setPriority("zelda_file_select_info_amiibo.blo", 0x1100000, mpArchive);
    mDraw.mFont = mDoExt_getMesgFont();
    mDraw.mDatPane = mDraw.Scr->search(MULTI_CHAR('w_dat_i1'));
    mDatBase = new CPaneMgrAlpha(mDraw.Scr, MULTI_CHAR('w_dat_i1'), 2, NULL);

    J2DTextBox* text[5];
    for (int i = 0; i < 5; i++) {
        text[i] = (J2DTextBox*)mDraw.Scr->search(l_textTag[i]);
        text[i]->setFont(mDraw.mFont);
        text[i]->setString(0x40, "");
    }

    char message[64];
    fopMsgM_messageGet(message, 0x144);
    J2DTextBox* home = (J2DTextBox*)mDraw.Scr->search(MULTI_CHAR('w_hm'));
    home->setFont(mDraw.mFont);
    home->setString(message);

    dMeter2Info_getString(0x4EC, text[0]->getStringPtr(), NULL);
    mLevelText = text[1]->getStringPtr();
    mLifeText = text[2]->getStringPtr();
    mNewText = text[3]->getStringPtr();
    mSignText = text[4]->getStringPtr();

    mDraw.Scr->search(MULTI_CHAR('t_w_02'))->hide();
    mDraw.Scr->search(MULTI_CHAR('t_w_01'))->hide();
    mDraw.Scr->search(MULTI_CHAR('w_hm'))->hide();
    mDraw.Scr->search(MULTI_CHAR('hear_01'))->hide();
    mDraw.Scr->search(MULTI_CHAR('hear_02'))->hide();
    mDraw.Scr->search(MULTI_CHAR('heab_02'))->hide();
    mDraw.Scr->search(MULTI_CHAR('t_w_04'))->hide();
}

dFile_amiibo_c::dFile_amiibo_c(JKRArchive* i_archive) {
    mpArchive = i_archive;
    mDraw.mBasePane = NULL;
    screenSet();
    field_0x2c = 0;
    field_0x0 = 1;
}

dFile_amiibo_c::~dFile_amiibo_c() {
    delete mDraw.Scr;
    delete mDatBase;
    mDoExt_removeMesgFont();
}

void dFile_amiibo_c::draw() {
    if (field_0x0 != 0) {
        dComIfGd_set2DOpa(&mDraw);
    }
}

void dFile_amiibo_c::setHeart(int i_life, int i_maxLife) {
    int heart_num = i_life / 4;
    int quarter = i_life % 4;
    if (quarter > 0) {
        heart_num++;
    }

    for (int i = 0; i < 20; i++) {
        J2DPicture* heart = (J2DPicture*)mDraw.Scr->search(l_heartTag[i]);
        if (i < heart_num) {
            heart->show();
            if (quarter != 0 && i == heart_num - 1) {
                heart->changeTexture(l_heartTex[quarter - 1], 0);
            } else {
                heart->changeTexture(l_heartTex[3], 0);
            }
        } else {
            heart->hide();
        }

        J2DPane* base = mDraw.Scr->search(l_baseTag[i]);
        if (i < i_maxLife / 5) {
            base->show();
        } else {
            base->hide();
        }
    }
}

void dFile_amiibo_c::setLevel(int i_level) {
    J2DPane* label = mDraw.Scr->search(MULTI_CHAR('level_l'));
    if (i_level <= 0) {
        label->hide();
        sprintf(mLevelText, "");
    } else {
        label->show();
        char format[16];
        dMeter2Info_getString(0x357, format, NULL);
        sprintf(mLevelText, format, i_level);
    }
}

bool dFile_amiibo_c::setNum(dFigureData_c* i_data, bool i_isForce) {
    mIsForce = i_isForce;
    int life = i_data->mLife;
    if (life <= 0 && !i_isForce) {
        i_data = NULL;
        life = 0;
    }

    mLife = life;
    mMaxLife = i_data != NULL ? i_data->mMaxLife : 0;
    mLevel = i_data != NULL ? i_data->mLevel : 0;
    setHeart(mLife, mMaxLife);
    setLevel(mLevel);
    return i_data != NULL;
}

// One step of the hearts on the way to their new number; true at the end.
bool dFile_amiibo_c::moveLife(int i_life, int i_maxLife, bool i_isForce) {
    int heart_num = (int)ceil(mLife * 0.25f);

    if (i_isForce) {
        mLife = i_life;
        mMaxLife = i_maxLife;
        setHeart(i_life, i_maxLife);
    } else if (heart_num != mMaxLife / 5) {
        mMaxLife = heart_num * 5;
        setHeart(mLife, mMaxLife);
        mDoAud_seStart(Z2SE_HEART_PIECE_GET, NULL, 0, 0);
    } else if (i_life != mLife) {
        int life = mLife;
        int quarter = life % 4;
        if (i_life > life) {
            life += 4 - quarter;
            if (life > i_life) {
                life = i_life;
            }
        } else {
            life -= quarter == 0 ? 4 : quarter;
            if (life < i_life) {
                life = i_life;
            }
        }

        mLife = life;
        heart_num = (int)ceil(mLife * 0.25f);
        if (heart_num != mMaxLife / 5) {
            mMaxLife = heart_num * 5;
        }
        setHeart(mLife, mMaxLife);
        mDoAud_seStart(Z2SE_HEART_PIECE_GET, NULL, 0, 0);
    } else if (mMaxLife / 5 != i_maxLife / 5) {
        mMaxLife = i_maxLife;
        setHeart(mLife, mMaxLife);
        mDoAud_seStart(Z2SE_HEART_PIECE_GET, NULL, 0, 0);
    }

    return mLife == i_life && mMaxLife / 5 == i_maxLife / 5;
}

void dFile_amiibo_c::setLifeDiff(int i_diff) {
    strcpy(mSignText, i_diff < 0 ? "-" : "+");
    mDraw.Scr->search(MULTI_CHAR('hear_01'))->show();

    char format[16];
    dMeter2Info_getString(0x356, format, NULL);
    int heart_num = abs(i_diff / 4);
    sprintf(mLifeText, format, heart_num);

    J2DPicture* heart = (J2DPicture*)mDraw.Scr->search(MULTI_CHAR('hear_02'));
    J2DPane* base = mDraw.Scr->search(MULTI_CHAR('heab_02'));
    static f32 l_heartX = heart->getTranslateX();

    int quarter = abs(i_diff % 4);
    if (quarter != 0) {
        strcat(mLifeText, " +");
        heart->changeTexture(l_heartTex[quarter - 1], 0);
        f32 offset = heart_num < 10 ? -12 : 0;
        heart->translate(l_heartX + offset, heart->getTranslateY());
        base->translate(l_heartX + offset, base->getTranslateY());
        heart->show();
        base->show();
    } else {
        heart->hide();
        base->hide();
    }

    if (i_diff > 0) {
        ((J2DTextBox*)mDraw.Scr->search(MULTI_CHAR('w_htdiff')))->setWhite(l_diffColor);
        ((J2DTextBox*)mDraw.Scr->search(MULTI_CHAR('w_htdif1')))->setWhite(l_diffColor);
    }
}

void dFile_amiibo_c::setNewRecord(bool i_isNew) {
    if (i_isNew) {
        fopMsgM_messageGet(mNewText, 0x4EB);
        mDraw.Scr->search(MULTI_CHAR('t_w_04'))->show();
    }
}

void dFile_amiibo_c::showHomeMark(bool i_isShow) {
    J2DPane* window = mDraw.Scr->search(MULTI_CHAR('t_w_01'));
    J2DPane* text = mDraw.Scr->search(MULTI_CHAR('w_hm'));
    if (i_isShow) {
        window->show();
        text->show();
    } else {
        window->hide();
        text->hide();
    }
}
