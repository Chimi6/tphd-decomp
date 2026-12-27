/**
 * d_bright_check.cpp
 *
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_bright_check.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_msg_string.h"
#include "d/d_com_inf_game.h"
#include "d/d_meter2_info.h"
#include "m_Re/m_Re_controller_pad.h"
#include "m_Do/m_Do_controller_pad.h"

dBrightCheck_c::dBrightCheck_c(JKRArchive* i_archive) {
    mArchive = i_archive;
    mBrightCheck.mMsgString = new dMsgString_c();
    JUT_ASSERT(0, mBrightCheck.mMsgString != NULL);

    screenSet();
    mCompleteCheck = false;
    mMode = MODE_MOVE_e;
}

dBrightCheck_c::~dBrightCheck_c() {
    delete mBrightCheck.Scr;
    delete mBrightCheck.mMsgString;
}

void dBrightCheck_c::screenSet() {
    static u64 const tv_btnA[] = {
        MULTI_CHAR('cont_at1'), MULTI_CHAR('cont_at2'), MULTI_CHAR('cont_at3'), MULTI_CHAR('cont_at4'), MULTI_CHAR('cont_at'),
    };

    // HD: the language is chosen at run time
    static u64 const txTVhide_jp[] = {
        MULTI_CHAR('fmenu_6n'), MULTI_CHAR('fmenu_9n'), MULTI_CHAR('fmenu_10'), MULTI_CHAR('fmenu_7n'), MULTI_CHAR('fmenu_8n'),
    };

    static u64 const txTVhide[] = {
        MULTI_CHAR('menu_6n'), MULTI_CHAR('menu_9n'), MULTI_CHAR('menu_10n'), MULTI_CHAR('menu_7n'), MULTI_CHAR('menu_8n'),
    };

    static u64 const txTV_jp[] = {
        MULTI_CHAR('menu_t6s'), MULTI_CHAR('menu_t6'),  MULTI_CHAR('menu_t9s'), MULTI_CHAR('menu_t9'),  MULTI_CHAR('menut10s'),
        MULTI_CHAR('menu_t10'), MULTI_CHAR('menu_t7s'), MULTI_CHAR('menu_t7'),  MULTI_CHAR('menu_t8s'), MULTI_CHAR('menu_t8'),
    };

    static u64 const txTV[] = {
        MULTI_CHAR('menu_t61'), MULTI_CHAR('menu_t2'),  MULTI_CHAR('menu_t91'), MULTI_CHAR('menu_t1'),  MULTI_CHAR('menut101'),
        MULTI_CHAR('menu_t01'), MULTI_CHAR('menu_t71'), MULTI_CHAR('menu_t3'),  MULTI_CHAR('menu_t81'), MULTI_CHAR('menu_t4'),
    };

    mBrightCheck.Scr = new J2DScreen();
    JUT_ASSERT(0, mBrightCheck.Scr != NULL);
    mBrightCheck.Scr->setPriority("zelda_option_check.blo", 0x1100000, mArchive);

    mBrightCheck.Scr->search(MULTI_CHAR('gcabtn_n'))->hide();

    J2DTextBox* settings_text;
    if (dComIfGp_getLanguage() == 0) {
        settings_text = (J2DTextBox*)mBrightCheck.Scr->search(MULTI_CHAR('t_t00'));
        mBrightCheck.Scr->search(MULTI_CHAR('t_t00'))->show();
        mBrightCheck.Scr->search(MULTI_CHAR('f_t00'))->hide();
    } else {
        settings_text = (J2DTextBox*)mBrightCheck.Scr->search(MULTI_CHAR('f_t00'));
        mBrightCheck.Scr->search(MULTI_CHAR('f_t00'))->show();
        mBrightCheck.Scr->search(MULTI_CHAR('t_t00'))->hide();
    }

    settings_text->setFont(mDoExt_getRubyFont());
    settings_text->setString(0x40, "");
    mBrightCheck.mMsgString->getString(0x55C, settings_text, NULL, NULL, NULL, 0);  // "TV Settings"

    J2DTextBox* btna_text[5];
    for (int i = 0; i < 5; i++) {
        btna_text[i] = (J2DTextBox*)mBrightCheck.Scr->search(tv_btnA[i]);
        btna_text[i]->setFont(mDoExt_getMesgFont());
        btna_text[i]->setString(0x40, "");
        mBrightCheck.mMsgString->getString(0x564, btna_text[i], NULL, NULL, NULL, 0);  // "Complete"
    }

    u64 const* textTags;
    if (dComIfGp_getLanguage() == 0) {
        for (int i = 0; i < 5; i++) {
            mBrightCheck.Scr->search(txTVhide_jp[i])->hide();
        }
        textTags = txTV_jp;
    } else {
        for (int i = 0; i < 5; i++) {
            mBrightCheck.Scr->search(txTVhide[i])->hide();
        }
        textTags = txTV;
    }

    for (int i = 0; i < 10; i++) {
        J2DTextBox* check_text = (J2DTextBox*)mBrightCheck.Scr->search(textTags[i]);
        check_text->setFont(mDoExt_getMesgFont());

        if (dComIfGp_getLanguage() != 0) {
            check_text->setCharSpace(0.0f);
        }

        if (i < 2) {
            check_text->setString(0x100, "");
            mBrightCheck.mMsgString->getString(0x558, check_text, NULL, NULL, NULL, 0);
        } else if (i < 4) {
            check_text->setString(0x100, "");
            mBrightCheck.mMsgString->getString(0x557, check_text, NULL, NULL, NULL, 0);
        } else if (i < 6) {
            check_text->setString(0x100, "");
            mBrightCheck.mMsgString->getString(0x559, check_text, NULL, NULL, NULL, 0);
        } else if (i < 8) {
            check_text->setString(0x100, "");
            mBrightCheck.mMsgString->getString(0x55A, check_text, NULL, NULL, NULL, 0);
        } else {
            check_text->setString(0x100, "");
            mBrightCheck.mMsgString->getString(0x55B, check_text, NULL, NULL, NULL, 0);
        }
    }
}

typedef void (dBrightCheck_c::*procFunc)();
static procFunc brightChackProc[] = {
    &dBrightCheck_c::modeWait,
    &dBrightCheck_c::modeMove,
};

void dBrightCheck_c::_move() {
    (this->*brightChackProc[mMode])();
}

void dBrightCheck_c::modeWait() {}

void dBrightCheck_c::modeMove() {
    if (mReCPd::getTrigA(PAD_1)) {
        dMeter2Info_set2DVibrationM();
        mDoAud_seStart(Z2SE_ENTER_GAME, NULL, 0, 0);
        mCompleteCheck = true;
        mMode = MODE_WAIT_e;
    }
}

void dBrightCheck_c::_draw() {
    dComIfGd_set2DOpa(&mBrightCheck);
}

void dDlst_BrightCheck_c::draw() {
    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();
    Scr->draw(0.0f, 0.0f, graf_ctx);
}
