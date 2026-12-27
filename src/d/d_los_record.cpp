/**
 * d_los_record.cpp
 * HD: new. The window at the end of the Cave of Shadows: the time, the best attack of the wolf, the lost hearts and
 * the figures that helped. It counts from the last record to the new one.
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_los_record.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_com_inf_game.h"
#include "d/d_file_sel_amiibo.h"
#include "d/d_hd_los.h"
#include "d/d_hd_pad.h"
#include "d/d_meter2_info.h"
#include "d/d_pane_class_alpha.h"
#include "m_Do/m_Do_audio.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

// what the figure had when it opened the cave; the names are ours
struct dHdFigureStart_c {
    /* 0x0 */ s8 mLevel;
    /* 0x1 */ s8 mLife;
    /* 0x2 */ s8 mMaxLife;
};
dHdFigureStart_c* dHdFigure_getStart();

extern const char* l_heartTex[];  // one, two and three quarters, and a full heart

static JUtility::TColor l_recordColor(255, 224, 97, 255);

static int l_waitLife = 3;
static int l_wait = 10;
static int l_timeFrame = 45;
static int l_comboStep = 4;
static int l_damageStep = 8;
static u8 l_hideAlpha = 0x40;

// the number of a figure is a level or a count
static BOOL l_isLevel[3] = {TRUE, TRUE, FALSE};

void dDlst_LosRecord_c::draw() {
    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();

    if (mBasePane != NULL) {
        Mtx m;
        MtxP glb_mtx = mBasePane->getGlbMtx();
        MTXScale(m, mBasePane->getWidth() / mMenuPane->getWidth(),
                 mBasePane->getHeight() / mMenuPane->getHeight(), 1.0f);
        MTXConcat(glb_mtx, m, glb_mtx);
        Scr->search(MULTI_CHAR('Nm_02'))->setMtx(glb_mtx);
    }

    Scr->draw(0.0f, 0.0f, graf_ctx);
}

void dLos_record_c::screenSet() {
    mDraw.Scr = new J2DScreen();
    mDraw.Scr->setPriority("zelda_file_select_los_record.blo", 0x1100000, mpArchive);
    mDraw.mFont = mDoExt_getMesgFont();
    mDraw.mMenuPane = mDraw.Scr->search(MULTI_CHAR('submenu'));
    mMenuBase = new CPaneMgrAlpha(mDraw.Scr, MULTI_CHAR('submenu'), 2, NULL);

    const u64 text_tag[] = {
        MULTI_CHAR('amused_t'), MULTI_CHAR('cmtime_t'), MULTI_CHAR('mxcomb_t'), MULTI_CHAR('dmgrec_t'),
        MULTI_CHAR('amwolf_l'), MULTI_CHAR('amganf_l'), MULTI_CHAR('prompt_t'), MULTI_CHAR('cl_bt_tx'),
    };
    const u32 text_msg[] = {0x4E6, 0x4E7, 0x4E8, 0x4E9, 0x4EC, 0x4EC, 0, 0x4EF};
    const int text_len[] = {0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x80, 0x20};
    for (int i = 0; i < 8; i++) {
        J2DTextBox* text = (J2DTextBox*)mDraw.Scr->search(text_tag[i]);
        text->setFont(mDraw.mFont);
        text->setString(text_len[i], "");
        dMeter2Info_getString(text_msg[i], text->getStringPtr(), NULL);
    }

    mMessageText = ((J2DTextBox*)mDraw.Scr->search(MULTI_CHAR('prompt_t')))->getStringPtr();
    mDraw.Scr->search(MULTI_CHAR('promp_i1'))->hide();
    mDraw.Scr->search(MULTI_CHAR('promp_i2'))->hide();

    const u64 value_tag[] = {MULTI_CHAR('cmtime_v'), MULTI_CHAR('mxcomb_v'), MULTI_CHAR('dmgrec_v')};
    char** value_text[] = {&mTimeText, &mComboText, &mDamageText};
    for (int i = 0; i < 3; i++) {
        J2DTextBox* text = (J2DTextBox*)mDraw.Scr->search(value_tag[i]);
        text->setFont(mDraw.mFont);
        text->setString(0x20, "");
        *value_text[i] = text->getStringPtr();
    }

    const u64 pane_tag[] = {MULTI_CHAR('amwolf_n'), MULTI_CHAR('amganf_n'), MULTI_CHAR('amzeld_n')};
    const u64 label_tag[] = {MULTI_CHAR('amwolf_l'), MULTI_CHAR('amganf_l'), 0};
    const u64 icon_tag[] = {MULTI_CHAR('amwolf_i'), MULTI_CHAR('amganf_i'), MULTI_CHAR('amzeld_i')};
    const u64 num_tag[] = {MULTI_CHAR('amwolf_v'), MULTI_CHAR('amganf_v'), MULTI_CHAR('amzeld_v')};
    for (int i = 0; i < 3; i++) {
        mFigurePane[i] = mDraw.Scr->search(pane_tag[i]);
        mFigureLabel[i] = mDraw.Scr->search(label_tag[i]);
        mFigureIcon[i] = mDraw.Scr->search(icon_tag[i]);
        mFigureText[i] = (J2DTextBox*)mDraw.Scr->search(num_tag[i]);
        mFigureText[i]->setFont(mDraw.mFont);
        mFigureText[i]->setString(0x10, "");
        mFigureX[i] = mFigurePane[i]->getTranslateX();
        mFigureIcon[i]->setAlpha(l_hideAlpha);
        if (mFigureLabel[i] != NULL) {
            mFigureLabel[i]->hide();
        }
    }

    mDraw.Scr->search(MULTI_CHAR('cl_bt_tx'))->hide();
    mDraw.Scr->search(MULTI_CHAR('cl_bt_im'))->hide();
    mDraw.Scr->search(MULTI_CHAR('dmghea_1'))->hide();
    mDraw.Scr->search(MULTI_CHAR('dmghea_2'))->hide();
    mDraw.Scr->search(MULTI_CHAR('dmghea_3'))->hide();
}

dLos_record_c::dLos_record_c(JKRArchive* i_archive, u8 param_1) {
    mpArchive = i_archive;
    mDraw.mBasePane = NULL;
    screenSet();
    mMode = MODE_COUNT;
    mStep = 0;
    mWaitTimer = 0;
}

dLos_record_c::~dLos_record_c() {
    delete mDraw.Scr;
    delete mMenuBase;
    mDoExt_removeMesgFont();
}

void dLos_record_c::move() {
    typedef void (dLos_record_c::*modeFunc)();
    static modeFunc l_modeProc[] = {&dLos_record_c::count, &dLos_record_c::end};

    (this->*l_modeProc[mMode])();
}

void dLos_record_c::draw() {
    dComIfGd_set2DOpa(&mDraw);
}

bool dLos_record_c::isNewRecord() {
    return dComIfGs_getLife() > mStartLife;
}

void dLos_record_c::setMessage(int i_message) {
    dMeter2Info_getString(i_message, mMessageText, NULL);
    mDraw.Scr->search(MULTI_CHAR('promp_i1'))->show();
    mDraw.Scr->search(MULTI_CHAR('promp_i2'))->show();
}

void dLos_record_c::clearMessage() {
    dMeter2Info_getString(0, mMessageText, NULL);
    mDraw.Scr->search(MULTI_CHAR('promp_i1'))->hide();
    mDraw.Scr->search(MULTI_CHAR('promp_i2'))->hide();
}

void dLos_record_c::showCloseButton() {
    mDraw.Scr->search(MULTI_CHAR('cl_bt_tx'))->show();
    mDraw.Scr->search(MULTI_CHAR('cl_bt_im'))->show();
}

J2DPane* dLos_record_c::getCloseButton() {
    return mDraw.Scr->search(MULTI_CHAR('cl_bt_im'));
}

void dLos_record_c::setFigure(int i_kind, int i_num) {
    if (i_num <= 0) {
        mFigureIcon[i_kind]->setAlpha(l_hideAlpha);
        if (mFigureLabel[i_kind] != NULL) {
            mFigureLabel[i_kind]->hide();
        }
        sprintf(mFigureText[i_kind]->getStringPtr(), "");
    } else {
        mFigureIcon[i_kind]->setAlpha(255);
        if (mFigureLabel[i_kind] != NULL) {
            mFigureLabel[i_kind]->show();
        }

        char format[64];
        switch (l_isLevel[i_kind]) {
        case FALSE:
            dMeter2Info_getString(0x356, format, NULL);
            break;
        case TRUE:
            dMeter2Info_getString(0x357, format, NULL);
            break;
        }
        sprintf(mFigureText[i_kind]->getStringPtr(), format, i_num);
        mShownFigureNum++;
    }
}

void dLos_record_c::setTime(u32 i_time) {
    if (i_time >= 100 * 60 * 60 * 1000) {
        sprintf(mTimeText, "99:59:59.99");
    } else {
        u32 sec = i_time / 1000;
        f32 rest = (f32)(int)(sec % 60) + (f32)(int)(i_time % 1000) / 1000.0f;
        sprintf(mTimeText, "%d:%02d:%05.2f", sec / 3600, sec % 3600 / 60, rest);
    }
}

void dLos_record_c::setCombo(int i_combo) {
    sprintf(mComboText, "%d", i_combo);
}

void dLos_record_c::setDamage(int i_damage, bool i_isCounting) {
    mDraw.Scr->search(MULTI_CHAR('dmghea_1'))->show();

    char format[16];
    dMeter2Info_getString(0x356, format, NULL);
    int heart_num = abs(i_damage / 4);
    sprintf(mDamageText, format, heart_num);

    J2DPicture* heart = (J2DPicture*)mDraw.Scr->search(MULTI_CHAR('dmghea_2'));
    J2DPane* base = mDraw.Scr->search(MULTI_CHAR('dmghea_3'));
    static f32 l_heartX = heart->getTranslateX();

    int quarter = abs(i_damage % 4);
    if (quarter != 0 && !i_isCounting) {
        strcat(mDamageText, " +");
        heart->changeTexture(l_heartTex[quarter - 1], 0);

        // room for one, two or three figures of the number before it
        int offset = 0;
        if (heart_num < 10) {
            offset = -12;
        } else if (heart_num > 99) {
            offset = 12;
        }
        heart->translate(l_heartX + offset, heart->getTranslateY());
        base->translate(l_heartX + offset, base->getTranslateY());
        heart->show();
        base->show();
    } else {
        heart->hide();
        base->hide();
    }
}

void dLos_record_c::init() {
    mShownFigureNum = 0;

    dSv_losRecord_c& record = g_dComIfG_gameInfo.info.getSavedata().getTagUse().mLosRecord;
    if (record.mLife > 0) {
        setFigure(0, record.mFigureNum[0]);
        setFigure(1, record.mFigureNum[1]);
        setFigure(2, record.mFigureNum[2]);
        mTime = record.mTime;
        mDamage = record.mDamage;
        mCombo = record.mCombo;
        setTime(mTime);
        setCombo(mCombo);
        setDamage(mDamage, false);
        mpAmiibo->showHomeMark(dComIfGs_getHeroMode());
    } else {
        mDamage = 0;
        mCombo = 0;
        mTime = -1;
    }

    dHdFigureStart_c* start = dHdFigure_getStart();
    mStartLife = start->mLife > 0 ? start->mLife : 0;
    mStartMaxLife = start->mMaxLife > 0 ? start->mMaxLife : 0;
    mStartLevel = start->mLevel > 0 ? start->mLevel : 0;
    mpAmiibo->moveLife(mStartLife, mStartMaxLife, true);
    mpAmiibo->setLevel(dHdLos_getFloor(dComIfGs_getRestartRoomNo()));
}

bool dLos_record_c::countUp(u32* o_value, BOOL i_isSkip) {
    mCounter.mFrame++;
    if (mCounter.mFrame >= mCounter.mFrameNum) {
        *o_value = mCounter.mEnd;
        return true;
    }

    f64 rate = (f64)mCounter.mFrame / (f64)mCounter.mFrameNum;
    *o_value = (u32)(rate * mCounter.mEnd + (1.0 - rate) * mCounter.mStart);
    return false;
}

void dLos_record_c::end() {}

void dLos_record_c::count() {
    enum {
        /* 0 */ STEP_START,
        /* 1 */ STEP_LIFE,
        /* 2 */ STEP_FIGURE,
        /* 3 */ STEP_TIME,
        /* 4 */ STEP_COMBO,
        /* 5 */ STEP_DAMAGE,
        /* 6 */ STEP_HOME,
        /* 7 */ STEP_END,
    };

    // the button skips the counting
    BOOL isSkip = dMw_A_TRIGGER();
    if (!isSkip && mWaitTimer != 0) {
        mWaitTimer--;
        return;
    }

    u32 sound = 0;
    bool isRecord = mTime >= 0;

    do {
        switch (mStep) {
        case STEP_START:
            mStep = STEP_LIFE;
            mWaitTimer = l_wait;
            break;
        case STEP_LIFE: {
            bool isEnd = mpAmiibo->moveLife(dComIfGs_getLife(), dComIfGs_getMaxLife(), isSkip);
            mpAmiibo->setLifeDiff(mpAmiibo->mLife - mStartLife);
            if (isEnd) {
                mFigure = 0;
                mStep = STEP_FIGURE;
                mShownFigureNum = 0;
                setFigure(0, 0);
                setFigure(1, 0);
                setFigure(2, 0);
                mWaitTimer = l_wait;
                mpAmiibo->setNewRecord(isNewRecord());
            } else {
                mWaitTimer = l_waitLife;
            }
            break;
        }
        case STEP_FIGURE:
            while (mFigure < 3) {
                int kind = mFigure++;
                int num = getFigureNum(kind);
                if (num > 0) {
                    setFigure(kind, num);
                    sound = Z2SE_ITEM_RING_IN;
                    break;
                }
            }
            if (mFigure < 3) {
                mWaitTimer = l_wait;
                break;
            }
            mCounter.init(isRecord ? mTime : 0, dComIfG_getTimerNowTimeMs(), l_timeFrame);
            mStep = STEP_TIME;
            mWaitTimer = l_wait;
            break;
        case STEP_TIME: {
            u32 value;
            bool isEnd = countUp(&value, isSkip);
            setTime(value);
            if (!isEnd) {
                if (mCounter.mFrame > 0 && mCounter.mFrame % 2 == 0) {
                    mDoAud_seStart(Z2SE_CONSUM_INC_CNT_1, NULL, 0, 0);
                }
                break;
            }

            if (!isRecord || dComIfG_getTimerNowTimeMs() < mTime) {
                ((J2DTextBox*)mDraw.Scr->search(MULTI_CHAR('cmtime_v')))->setWhite(l_recordColor);
            }
            sound = Z2SE_CONSUM_INC_CNT_2;

            int combo = dComIfG_getHdTrial()->mWolfLockHitNum;
            int frame_num = 1;
            if (l_comboStep > 0 && combo != mCombo) {
                frame_num = l_comboStep * abs((int)(combo - mCombo));
            }
            mCounter.init(mCombo, combo, frame_num);
            mStep = STEP_COMBO;
            mWaitTimer = l_wait;
            break;
        }
        case STEP_COMBO: {
            u32 value;
            bool isEnd = countUp(&value, isSkip);
            setCombo(value);
            if (!isEnd) {
                if (l_comboStep > 0 && mCounter.mFrame > 0 && mCounter.mFrame % l_comboStep == 0) {
                    mDoAud_seStart(Z2SE_SY_TALK_CURSOR, NULL, 0, 0);
                }
                break;
            }

            if (!isRecord || dComIfG_getHdTrial()->mWolfLockHitNum > mCombo) {
                ((J2DTextBox*)mDraw.Scr->search(MULTI_CHAR('mxcomb_v')))->setWhite(l_recordColor);
            }
            sound = Z2SE_SY_TALK_CURSOR_OK;

            int damage = dComIfG_getHdTrial()->mDamage;
            int frame_num = 1;
            int sound_step = 8;
            if (damage != mDamage) {
                frame_num = abs((int)(damage - mDamage)) * 2;
            }
            if (frame_num > l_timeFrame) {
                sound_step = l_timeFrame * 8 / frame_num;
                if (sound_step < 2) {
                    sound_step = 2;
                }
                frame_num = l_timeFrame;
            }
            l_damageStep = sound_step;
            mCounter.init(mDamage, damage, frame_num);
            mStep = STEP_DAMAGE;
            mWaitTimer = l_wait;
            break;
        }
        case STEP_DAMAGE: {
            u32 value;
            bool isEnd = countUp(&value, isSkip);
            setDamage(value, !isEnd);
            if (!isEnd) {
                if (l_damageStep > 0 && mCounter.mFrame > 0 && mCounter.mFrame % l_damageStep == 0) {
                    mDoAud_seStart(Z2SE_LUPY_DEC_CNT_1, NULL, 0, 0);
                }
                break;
            }

            if (!isRecord || dComIfG_getHdTrial()->mDamage < mDamage) {
                ((J2DTextBox*)mDraw.Scr->search(MULTI_CHAR('dmgrec_v')))->setWhite(l_recordColor);
            }
            mStep = STEP_HOME;
            sound = Z2SE_LUPY_DEC_CNT_2;
            mWaitTimer = l_wait;
            break;
        }
        case STEP_HOME:
            if (!isRecord && dComIfGs_getHeroMode()) {
                mpAmiibo->showHomeMark(true);
                mStep = STEP_END;
                mWaitTimer = l_wait;
                break;
            }
            mStep = STEP_END;
            // fallthrough
        case STEP_END:
            mMode = MODE_END;
            break;
        }
    } while (isSkip && mStep != STEP_END);

    if (sound != 0) {
        mDoAud_seStart(sound, NULL, 0, 0);
    }
}
