#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_name.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_com_inf_game.h"
#include "d/d_cursor_mng.h"
#include "d/d_hd_pad.h"
#include "d/d_input_action.h"
#include "d/d_lib.h"
#include "d/d_menu_window.h"
#include "d/d_meter2_info.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_controller_pad.h"
#include <cstdio>
#include <cstring>
#include "JSystem/J2DGraph/J2DAnmLoader.h"
#include "f_op/f_op_msg_mng.h"

// The Japanese tables are Shift-JIS
static const char* l_mojiHira[65] = {
    "\x82\xA0", "\x82\xA2", "\x82\xA4", "\x82\xA6", "\x82\xA8",  // あ い う え お
    "\x82\xA9", "\x82\xAB", "\x82\xAD", "\x82\xAF", "\x82\xB1",  // か き く け こ
    "\x82\xB3", "\x82\xB5", "\x82\xB7",  // さ し す
    "\x82\xB9", "\x82\xBB", "\x82\xBD", "\x82\xBF", "\x82\xC2",  // せ そ た ち つ
    "\x82\xC4", "\x82\xC6", "\x82\xC8", "\x82\xC9", "\x82\xCA",  // て と な に ぬ
    "\x82\xCB", "\x82\xCC", "\x82\xCD",  // ね の は
    "\x82\xD0", "\x82\xD3", "\x82\xD6", "\x82\xD9", "\x82\xDC",  // ひ ふ へ ほ ま
    "\x82\xDD", "\x82\xDE", "\x82\xDF", "\x82\xE0", "\x82\xE2",  // み む め も や
    "\x81\x40", "\x82\xE4", "\x81\x40",  // 　 ゆ 　
    "\x82\xE6", "\x82\xE7", "\x82\xE8", "\x82\xE9", "\x82\xEA",  // よ ら り る れ
    "\x82\xEB", "\x82\xED", "\x81\x40", "\x82\xF0", "\x81\x40",  // ろ わ 　 を 　
    "\x82\xF1", "\x82\x9F", "\x82\xA1",  // ん ぁ ぃ
    "\x82\xA3", "\x82\xA5", "\x82\xA7", "\x82\xE1", "\x81\x40",  // ぅ ぇ ぉ ゃ 　
    "\x82\xE3", "\x81\x40", "\x82\xE5", "\x82\xC1", "\x81\x40",  // ゅ 　 ょ っ 　
    "\x81\x5B", "\x81\x4A", "\x81\x4B",  // ー ゛ ゜
};

static const char* l_mojiHira2[65] = {
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x82\xAA", "\x82\xAC", "\x82\xAE", "\x82\xB0", "\x82\xB2",  // が ぎ ぐ げ ご
    "\x82\xB4", "\x82\xB6", "\x82\xB8",  // ざ じ ず
    "\x82\xBA", "\x82\xBC", "\x82\xBE", "\x82\xC0", "\x82\xC3",  // ぜ ぞ だ ぢ づ
    "\x82\xC5", "\x82\xC7", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // で ど ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x82\xCE",  // ￥ ￥ ば
    "\x82\xD1", "\x82\xD4", "\x82\xD7", "\x82\xDA", "\x81\x8F",  // び ぶ べ ぼ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
};

static const char* l_mojiHira3[65] = {
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x82\xCF",  // ￥ ￥ ぱ
    "\x82\xD2", "\x82\xD5", "\x82\xD8", "\x82\xDB", "\x81\x8F",  // ぴ ぷ ぺ ぽ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
};

static const char* l_mojikata[65] = {
    "\x83\x41", "\x83\x43", "\x83\x45", "\x83\x47", "\x83\x49",  // ア イ ウ エ オ
    "\x83\x4A", "\x83\x4C", "\x83\x4E", "\x83\x50", "\x83\x52",  // カ キ ク ケ コ
    "\x83\x54", "\x83\x56", "\x83\x58",  // サ シ ス
    "\x83\x5A", "\x83\x5C", "\x83\x5E", "\x83\x60", "\x83\x63",  // セ ソ タ チ ツ
    "\x83\x65", "\x83\x67", "\x83\x69", "\x83\x6A", "\x83\x6B",  // テ ト ナ ニ ヌ
    "\x83\x6C", "\x83\x6D", "\x83\x6E",  // ネ ノ ハ
    "\x83\x71", "\x83\x74", "\x83\x77", "\x83\x7A", "\x83\x7D",  // ヒ フ ヘ ホ マ
    "\x83\x7E", "\x83\x80", "\x83\x81", "\x83\x82", "\x83\x84",  // ミ ム メ モ ヤ
    "\x81\x40", "\x83\x86", "\x81\x40",  // 　 ユ 　
    "\x83\x88", "\x83\x89", "\x83\x8A", "\x83\x8B", "\x83\x8C",  // ヨ ラ リ ル レ
    "\x83\x8D", "\x83\x8F", "\x81\x40", "\x83\x92", "\x81\x40",  // ロ ワ 　 ヲ 　
    "\x83\x93", "\x83\x40", "\x83\x42",  // ン ァ ィ
    "\x83\x44", "\x83\x46", "\x83\x48", "\x83\x83", "\x81\x40",  // ゥ ェ ォ ャ 　
    "\x83\x85", "\x81\x40", "\x83\x87", "\x83\x62", "\x81\x40",  // ュ 　 ョ ッ 　
    "\x81\x5B", "\x81\x4A", "\x81\x4B",  // ー ゛ ゜
};

static const char* l_mojikata2[65] = {
    "\x81\x8F", "\x81\x8F", "\x83\x94", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ヴ ￥ ￥
    "\x83\x4B", "\x83\x4D", "\x83\x4F", "\x83\x51", "\x83\x53",  // ガ ギ グ ゲ ゴ
    "\x83\x55", "\x83\x57", "\x83\x59",  // ザ ジ ズ
    "\x83\x5B", "\x83\x5D", "\x83\x5F", "\x83\x61", "\x83\x64",  // ゼ ゾ ダ ヂ ヅ
    "\x83\x66", "\x83\x68", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // デ ド ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x83\x6F",  // ￥ ￥ バ
    "\x83\x72", "\x83\x75", "\x83\x78", "\x83\x7B", "\x81\x8F",  // ビ ブ ベ ボ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
};

static const char* l_mojikata3[65] = {
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x83\x70",  // ￥ ￥ パ
    "\x83\x73", "\x83\x76", "\x83\x79", "\x83\x7C", "\x81\x8F",  // ピ プ ペ ポ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥ ￥ ￥
    "\x81\x8F", "\x81\x8F", "\x81\x8F",  // ￥ ￥ ￥
};

static const char* l_mojiEisu[65] = {
    "A", "N", "a", "n", "1", "B", "O", "b", "o", "2", "C", "P", "c", "p", "3", "D", "Q",
    "d", "q", "4", "E", "R", "e", "r", "5", "F", "S", "f", "s", "6", "G", "T", "g", "t",
    "7", "H", "U", "h", "u", "8", "I", "V", "i", "v", "9", "J", "W", "j", "w", "0", "K",
    "X", "k", "x", ",", "L", "Y", "l", "y", ".", "M", "Z", "m", "z", " ",
};

static char* l_mojiEisuPal_1[65] = {
    "A", "N", "AA", "BB", "1", "B", "O", "CC", "DD", "2", "C", "P", "EE", "FF", "3", "D", "Q",
    "GG", "HH", "4", "E", "R", "II", "JJ", "5", "F", "S", "KK", "LL", "6", "G", "T", "MM", "NN",
    "7", "H", "U", "OO", "PP", "8", "I", "V", "QQ", "RR", "9", "J", "W", "SS", "TT", "0", "K",
    "X", "UU", "VV", ",", "L", "Y", "WW", "XX", ".", "M", "Z", "YY", "ZZ", " ",
};

static char* l_mojiEisuPal_2[65] = {
    "a", "n", "aa", "bb", "1", "b", "o", "cc", "dd", "2", "c", "p", "ee", "ff", "3", "d", "q",
    "gg", "hh", "4", "e", "r", "ii", "jj", "5", "f", "s", "kk", "ll", "6", "g", "t", "mm",
    "nn", "7", "h", "u", "oo", "pp", "8", "i", "v", "qq", "rr", "9", "j", "w", "ss", "tt", "0",
    "k", "x", "uu", "vv", ",", "l", "y", "ww", "xx", ".", "m", "z", "yy", "zz", " ",
};

// HD: the touch screen
static dCsr_mng_c::csr_c* l_csr;
static dCsr_mng_c::bloObj_c* l_obj;

static dNm_HIO_c g_nmHIO;

typedef void (dName_c::*selProcFunc)(void);
static selProcFunc SelProc[9] = {
    &dName_c::MojiSelect,     &dName_c::MojiSelectAnm,  &dName_c::MojiSelectAnm2,
    &dName_c::MojiSelectAnm3, &dName_c::MenuSelect,     &dName_c::MenuSelectAnm,
    &dName_c::MenuSelectAnm2, &dName_c::MenuSelectAnm3, &dName_c::Wait
};

dNm_HIO_c::dNm_HIO_c() {
    mMenuScale = 1.1f;
    mSelCharScale = 1.4f;
    field_0x10 = 10;
}

// shows which set of characters is on
inline void dName_c::mojiSetDisp() {
    if (mLayout != LAYOUT_US && mSelProc == PROC_MOJI_SELECT) {
        mMenuIcon[mMojiSet]->scale(g_nmHIO.mMenuScale, g_nmHIO.mMenuScale);
        mMenuLight[mMojiSet]->setAlpha(0xFF);
        mMenuText[mMojiSet]->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));
        if (mPrevMojiSet != 255) {
            mMenuIcon[mPrevMojiSet]->scale(1.0f, 1.0f);
            mMenuLight[mPrevMojiSet]->setAlpha(0);
            mMenuText[mPrevMojiSet]->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
        }
    }
}

inline void dName_c::menuLightAnmInit() {
    int menu_i = getMenuPosIdx(mSelMenu);
    int mojiSet_i = getMenuPosIdx(mMojiSet);
    if (menu_i != mojiSet_i) {
        mMenuIcon[menu_i]->scaleAnimeStart(0);
        mMenuLight[menu_i]->alphaAnimeStart(0);
    }
}

inline void dName_c::menuToMoji(u8 i_menu, bool i_isAlways) {
    int menu_i = getMenuPosIdx(i_menu);
    int mojiSet_i = getMenuPosIdx(mMojiSet);

    if (menu_i != mojiSet_i) {
        bool isScaleEnd =
            mMenuIcon[menu_i]->scaleAnime(mCursorDelay, g_nmHIO.mMenuScale, 1.0f, 0);
        bool isLightEnd = mMenuLight[menu_i]->alphaAnime(mCursorDelay, 255, 0, 0);
        if (!isScaleEnd || !isLightEnd) {
            return;
        }

        mMenuText[menu_i]->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
    }

    if ((i_isAlways || menu_i != mojiSet_i) && mLayout != LAYOUT_US) {
        mMenuIcon[mojiSet_i]->scale(g_nmHIO.mMenuScale, g_nmHIO.mMenuScale);
        mMenuLight[mojiSet_i]->setAlpha(0xFF);
        mMenuText[mojiSet_i]->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));
    }

    selectCursorMove();
    mSelProc = PROC_MOJI_SELECT;
    field_0x2ad = mSelProc;
}

void dDlst_NameIN_c::draw() {
    if (field_0xc != NULL) {
        Mtx m;
        MtxP global_mtx = (MtxP)&field_0xc->getGlbMtx()[0][0];  // fake match?

        MTXScale(m, (field_0xc->getWidth() / field_0x10->getWidth()),
                 (field_0xc->getHeight() / field_0x10->getHeight()), 1.0f);
        MTXConcat(global_mtx, m, global_mtx);
        field_0x10->setMtx(global_mtx);
    }

    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();
    NameInScr->draw(0.0f, 0.0f, graf_ctx);
}

void dName_c::screenSet() {
    static u64 l_cur0TagName[8] = {
        's_00', 's_01', 's_02', 's_03', 's_04', 's_05', 's_06', 's_07',
    };
    static u64 l_cur1TagName[8] = {
        's_0r', MULTI_CHAR('s_01r'), MULTI_CHAR('s_02r'), MULTI_CHAR('s_03r'), MULTI_CHAR('s_04r'), MULTI_CHAR('s_05r'), MULTI_CHAR('s_06r'), MULTI_CHAR('s_07r'),
    };
    static u64 l_menu_icon_tag[4] = {
        MULTI_CHAR('p_ABC_n'),
        MULTI_CHAR('p_abc_n'),
        MULTI_CHAR('j_eigo_n'),
        MULTI_CHAR('p_end_n'),
    };
    static u64 l_menu_light_tag[4] = {
        MULTI_CHAR('sselk12'),
        MULTI_CHAR('sselk11'),
        MULTI_CHAR('sselk6'),
        MULTI_CHAR('sselk01'),
    };
    static u64 l_menu_tag[4][3] = {
        MULTI_CHAR('p_ABC_0'),  MULTI_CHAR('p_ABC_1'),  MULTI_CHAR('p_ABC_2'),  MULTI_CHAR('p_abc_0'), MULTI_CHAR('p_abc_1'), MULTI_CHAR('p_abc_2'),
        MULTI_CHAR('m_eigo_0'), MULTI_CHAR('m_eigo_1'), MULTI_CHAR('m_eigo_2'), MULTI_CHAR('p_end_0'), MULTI_CHAR('p_end_1'), MULTI_CHAR('p_end_2'),
    };
    static u32 l_menu_msg[4] = {
        0x38B,
        0x38C,
        0x388,
        0x38E,
    };
    static u64 l_jpn_menu_icon_tag[4] = {
        MULTI_CHAR('j_hira_n'),
        MULTI_CHAR('j_kata_n'),
        MULTI_CHAR('j_eigo_n'),
        MULTI_CHAR('j_end_n'),
    };
    static u64 l_jpn_menu_light_tag[4] = {
        MULTI_CHAR('sselk3'),
        MULTI_CHAR('sselk5'),
        MULTI_CHAR('sselk6'),
        MULTI_CHAR('sselk9'),
    };
    static u64 l_jpn_menu_tag[4][3] = {
        MULTI_CHAR('m_hira_0'),  MULTI_CHAR('m_hira_1'),  MULTI_CHAR('m_hira_s'),  MULTI_CHAR('m_kata_0'), MULTI_CHAR('m_kata_1'), MULTI_CHAR('m_kata_s'),
        MULTI_CHAR('m_eigo_0'), MULTI_CHAR('m_eigo_1'), MULTI_CHAR('m_eigo_s'), MULTI_CHAR('j_end_0'), MULTI_CHAR('j_end_1'), MULTI_CHAR('j_end_s'),
    };
    static u32 l_jpn_menu_msg[4] = {
        0x386,
        0x387,
        0x388,
        0x38A,
    };
    static u64 l_tagName[65] = {
        MULTI_CHAR('m_00_0'), MULTI_CHAR('m_00_1'), MULTI_CHAR('m_00_2'), MULTI_CHAR('m_00_3'), MULTI_CHAR('m_00_4'), MULTI_CHAR('m_01_0'), MULTI_CHAR('m_01_1'), MULTI_CHAR('m_01_2'), MULTI_CHAR('m_01_3'),
        MULTI_CHAR('m_01_4'), MULTI_CHAR('m_02_0'), MULTI_CHAR('m_02_1'), MULTI_CHAR('m_02_2'), MULTI_CHAR('m_02_3'), MULTI_CHAR('m_02_4'), MULTI_CHAR('m03_0'),  MULTI_CHAR('m03_1'),  MULTI_CHAR('m03_2'),
        MULTI_CHAR('m03_3'),  MULTI_CHAR('m03_4'),  MULTI_CHAR('m_04_0'), MULTI_CHAR('m_04_1'), MULTI_CHAR('m_04_2'), MULTI_CHAR('m_04_3'), MULTI_CHAR('m_04_4'), MULTI_CHAR('m_05_0'), MULTI_CHAR('m_05_1'),
        MULTI_CHAR('m_05_2'), MULTI_CHAR('m_05_3'), MULTI_CHAR('m_05_4'), MULTI_CHAR('m_06_0'), MULTI_CHAR('m_06_1'), MULTI_CHAR('m_06_2'), MULTI_CHAR('m_06_3'), MULTI_CHAR('m_06_4'), MULTI_CHAR('m_07_0'),
        MULTI_CHAR('m_07_1'), MULTI_CHAR('m_07_2'), MULTI_CHAR('m_07_3'), MULTI_CHAR('m_07_4'), MULTI_CHAR('m_08_0'), MULTI_CHAR('m_08_1'), MULTI_CHAR('m_08_2'), MULTI_CHAR('m_08_3'), MULTI_CHAR('m_08_4'),
        MULTI_CHAR('m_09_0'), MULTI_CHAR('m_09_1'), MULTI_CHAR('m_09_2'), MULTI_CHAR('m_09_3'), MULTI_CHAR('m_09_4'), MULTI_CHAR('m_10_0'), MULTI_CHAR('m_10_1'), MULTI_CHAR('m_10_2'), MULTI_CHAR('m_10_3'),
        MULTI_CHAR('m_10_4'), MULTI_CHAR('m_11_0'), MULTI_CHAR('m_11_1'), MULTI_CHAR('m_11_2'), MULTI_CHAR('m_11_3'), MULTI_CHAR('m_11_4'), MULTI_CHAR('m12_0'),  MULTI_CHAR('m12_1'),  MULTI_CHAR('m12_2'),
        MULTI_CHAR('m12_3'),  MULTI_CHAR('m12_4'),
    };
    static u64 l_nameTagName[8] = {
        MULTI_CHAR('name_00'), MULTI_CHAR('name_01'), MULTI_CHAR('name_02'), MULTI_CHAR('name_03'), MULTI_CHAR('name_04'), MULTI_CHAR('name_05'), MULTI_CHAR('name_06'), MULTI_CHAR('name_07'),
    };
    static u64 l_nameCurTagName[8] = {
        MULTI_CHAR('s__n_00'), MULTI_CHAR('s__n_01'), MULTI_CHAR('s__n_02'), MULTI_CHAR('s__n_03'), MULTI_CHAR('s__n_04'), MULTI_CHAR('s__n_05'), MULTI_CHAR('s__n_06'), MULTI_CHAR('s__n_07'),
    };

    nameIn.NameInScr = new J2DScreen();

    archive = dComIfGp_getNameResArchive();
    nameIn.NameInScr->setPriority("zelda_player_name.blo", 0x100000, archive);
    dPaneClass_showNullPane(nameIn.NameInScr);

    l_csr = new dCsr_mng_c::csr_c("LEGACY_cursor");
    l_csr->set(NULL, 2, 0, 0);
    l_obj = new dCsr_mng_c::bloObj_c();
    l_obj->create(nameIn.NameInScr, 2, 5, 0);

    nameIn.field_0x10 = nameIn.NameInScr->search(MULTI_CHAR('name_n'));

    void* bpk = JKRGetNameResource("zelda_player_name.bpk", archive);
    mCursorColorKey = (J2DAnmColorKey*)J2DAnmLoaderDataBase::load(bpk);
    mCursorColorKey->searchUpdateMaterialID(nameIn.NameInScr);

    void* btk = JKRGetNameResource("zelda_player_name.btk", archive);
    mCursorTexKey = (J2DAnmTextureSRTKey*)J2DAnmLoaderDataBase::load(btk);
    mCursorTexKey->searchUpdateMaterialID(nameIn.NameInScr);

    // HD: only the colours of the cursors are animated
    J2DPane* panes0[8];
    J2DPane* panes1[8];
    for (int i = 0; i < 8; i++) {
        panes0[i] = nameIn.NameInScr->search(l_cur0TagName[i]);
        panes1[i] = nameIn.NameInScr->search(l_cur1TagName[i]);

        panes0[i]->setAnimation(mCursorColorKey);
        panes1[i]->setAnimation(mCursorColorKey);
    }

    J2DTextBox* menuPane[3];
    if (mLayout != LAYOUT_JPN) {
        nameIn.NameInScr->search(MULTI_CHAR('jpn_n'))->hide();
        mMenuPane = nameIn.NameInScr->search(MULTI_CHAR('pal_n'));
        mMenuPane->show();

        nameIn.NameInScr->search(MULTI_CHAR('j_hira_n'))->scale(0.0f, 0.0f);
        nameIn.NameInScr->search(MULTI_CHAR('j_kata_n'))->scale(0.0f, 0.0f);
        nameIn.NameInScr->search(MULTI_CHAR('j_eigo_n'))->scale(0.0f, 0.0f);
        nameIn.NameInScr->search(MULTI_CHAR('j_end_n'))->scale(0.0f, 0.0f);

        for (int i = 0; i < 4; i++) {
            if (i == 2) {
                mMenuIcon[i] = NULL;
                mMenuLight[i] = NULL;
                mMenuText[i] = NULL;
            } else {
                mMenuIcon[i] = new CPaneMgr(nameIn.NameInScr, l_menu_icon_tag[i], 1, NULL);
                mMenuLight[i] = new CPaneMgr(nameIn.NameInScr, l_menu_light_tag[i], 0, NULL);
                mMenuLight[i]->setAlpha(0);

                char buf[16];
                fopMsgM_messageGet(buf, l_menu_msg[i]);

                for (int j = 0; j < 3; j++) {
                    menuPane[j] = (J2DTextBox*)nameIn.NameInScr->search(l_menu_tag[i][j]);

                    if (j == 0) {
                        mMenuText[i] = menuPane[j];
                    }

                    menuPane[j]->setFont(nameIn.font);
                    menuPane[j]->setString(buf);
                }
            }
        }

        if (mLayout == LAYOUT_US) {
            mMenuIcon[0]->hide();
            mMenuIcon[1]->hide();
        }
    } else {
        nameIn.NameInScr->search(MULTI_CHAR('pal_n'))->hide();
        mMenuPane = nameIn.NameInScr->search(MULTI_CHAR('jpn_n'));
        mMenuPane->show();

        nameIn.NameInScr->search(MULTI_CHAR('p_ABC_n'))->scale(0.0f, 0.0f);
        nameIn.NameInScr->search(MULTI_CHAR('p_abc_n'))->scale(0.0f, 0.0f);
        nameIn.NameInScr->search(MULTI_CHAR('p_end_n'))->scale(0.0f, 0.0f);

        for (int i = 0; i < 4; i++) {
            mMenuIcon[i] = new CPaneMgr(nameIn.NameInScr, l_jpn_menu_icon_tag[i], 1, NULL);
            mMenuLight[i] = new CPaneMgr(nameIn.NameInScr, l_jpn_menu_light_tag[i], 0, NULL);
            mMenuLight[i]->setAlpha(0);

            char buf[16];
            fopMsgM_messageGet(buf, l_jpn_menu_msg[i]);

            for (int j = 0; j < 3; j++) {
                menuPane[j] = (J2DTextBox*)nameIn.NameInScr->search(l_jpn_menu_tag[i][j]);

                if (j == 0) {
                    mMenuText[i] = menuPane[j];
                }

                menuPane[j]->setFont(nameIn.font);
                menuPane[j]->setString(buf);
            }
        }
    }

    mMojiPane = nameIn.NameInScr->search(MULTI_CHAR('moji_n'));

    for (u32 i = 0; i < 65; i++) {
        mMojiIcon[i] = new CPaneMgr(nameIn.NameInScr, l_tagName[i], 2, NULL);
        ((J2DTextBox*)mMojiIcon[i]->getPanePtr())->setFont(nameIn.font);
        ((J2DTextBox*)mMojiIcon[i]->getPanePtr())->setString(72, "");
        mMojiText[i] = ((J2DTextBox*)mMojiIcon[i]->getPanePtr())->getStringPtr();
    }

    J2DPane* nameTagPane[8];
    for (int i = 0; i < 8; i++) {
        mNameCursor[i] = new CPaneMgrAlpha(nameIn.NameInScr, l_nameCurTagName[i], 2, NULL);
        nameTagPane[i] = nameIn.NameInScr->search(l_nameTagName[i]);
        ((J2DTextBox*)nameTagPane[i])->setFont(nameIn.font);
        ((J2DTextBox*)nameTagPane[i])->setString(72, "");
        ((J2DTextBox*)nameTagPane[i])->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));
        if (mLayout == LAYOUT_PAL) {
            ((J2DTextBox*)nameTagPane[i])->resize(24.0f, 23.0f);
        }
        mNameText[i] = ((J2DTextBox*)nameTagPane[i])->getStringPtr();
    }

    if (mLayout == LAYOUT_PAL) {
        int idx = 2;

    static u8 palMoji00[13] = {
        0xC0, 0xC1, 0xC2, 0xC4, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE,
    };
    static u8 palMoji01[13] = {
        0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD6, 0x8C, 0xD9, 0xDA, 0xDB, 0xDC, 0x2D,
    };
    static u8 palMoji10[13] = {
        0xE0, 0xE1, 0xE2, 0xE4, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE,
    };
    static u8 palMoji11[13] = {
        0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF6, 0x9C, 0xF9, 0xFA, 0xFB, 0xFC, 0xDF,
    };

        for (int i = 0; i < 13; i++, idx += 5) {
            l_mojiEisuPal_1[idx][0] = palMoji00[i];
            l_mojiEisuPal_1[idx][1] = 0;

            l_mojiEisuPal_1[idx + 1][0] = palMoji01[i];
            l_mojiEisuPal_1[idx + 1][1] = 0;

            l_mojiEisuPal_2[idx][0] = palMoji10[i];
            l_mojiEisuPal_2[idx][1] = 0;

            l_mojiEisuPal_2[idx + 1][0] = palMoji11[i];
            l_mojiEisuPal_2[idx + 1][1] = 0;
        }
    }

    mCharColumn = 0;
    mCharRow = 0;

    mSelIcon = new dSelect_cursor_c(0, 1.0f, NULL);
    mSelIcon->setParam(0.82f, 0.77f, 0.05f, 0.4f, 0.4f);

    Vec pos = mMojiIcon[mCharRow + mCharColumn * 5]->getGlobalVtxCenter(true, 0);
    mSelIcon->setPos(pos.x, pos.y, mMojiIcon[mCharRow + mCharColumn * 5]->getPanePtr(), true);
    mSelIcon->setAlphaRate(0.0f);
}

void dName_c::displayInit() {
    mSelIcon->setAlphaRate(0.0f);
    mCurColAnmF = 0;
    mCurTexAnmF = 0;
    mSelProc = field_0x2ac;
    field_0x2ad = field_0x2ae;

    for (int i = 0; i < 65; i++) {
        ((J2DTextBox*)mMojiIcon[i]->getPanePtr())
            ->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
    }

    for (int i = 0; i < 4; i++) {
        if (mMenuText[i] != NULL) {
            mMenuText[i]->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
        }
    }

    for (int i = 0; i < 8; i++) {
        mNameCursor[i]->hide();
        clearMoji(i);
    }

    mIsInputEnd = false;
}

void dName_c::_create() {
    dMw_openMenuUi();

    // HD: the characters are chosen by the region of the console
    if (dComIfGp_getRegion() == 1) {
        mLayout = LAYOUT_JPN;
        mEndMenu = 3;
    } else {
        mLayout = LAYOUT_PAL;
        mEndMenu = 2;
    }

    stick = new STControl(5, 2, 2, 1, 0.9f, 0.5f, 0, 0x800);
    stick->setFirstWaitTime(5);
    nameIn.font = mDoExt_getMesgFont();
    g_nmHIO.field_0x4 = -1;
    screenSet();

    mCursorDelay = 5;
    mNextNameStr[0] = 0;
    displayInit();
}

void dName_c::nameCursorMove() {
    if (mCurPos <= 8) {
        u8 position = mCurPos;

        if (position > 7) {
            position = 7;
        }

        if (mLastCurPos != 255 && mLastCurPos < 8) {
            mNameCursor[mLastCurPos]->hide();
        }

        mNameCursor[position]->show();
    }
}

void dName_c::selectCursorMove() {
    int idx = getMenuOfColumn();
    field_0x30c[idx][0] = mCharColumn;
    field_0x30c[idx][1] = mCharRow;
    field_0x30c[idx][2] = 1;

    mMojiIcon[mCharRow + mCharColumn * 5]->getPanePtr()->scale(g_nmHIO.mSelCharScale,
                                                               g_nmHIO.mSelCharScale);
    ((J2DTextBox*)mMojiIcon[mCharRow + mCharColumn * 5]->getPanePtr())
        ->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));

    Vec pos = mMojiIcon[mCharRow + mCharColumn * 5]->getGlobalVtxCenter(true, 0);
    mSelIcon->setPos(pos.x, pos.y, mMojiIcon[mCharRow + mCharColumn * 5]->getPanePtr(), true);
    mSelIcon->setAlphaRate(1.0f);
}

void dName_c::mojiListChange() {
    const char** mojiSet;

    switch (mMojiSet) {
    case MOJI_HIRA:
        mojiSet = mLayout == LAYOUT_PAL ? (const char**)l_mojiEisuPal_1 : l_mojiHira;
        break;
    case MOJI_KATA:
        mojiSet = mLayout == LAYOUT_PAL ? (const char**)l_mojiEisuPal_2 : l_mojikata;
        break;
    case MOJI_EIGO:
        mojiSet = l_mojiEisu;
        break;
    }

    char buf[74];
    for (int i = 0; i < 65; i++) {
        strcpy(buf, "\x1B"
                    "CD"
                    "\x1B"
                    "CR"
                    "\x1B"
                    "CC[000000]"
                    "\x1B"
                    "GM[0]");
        strcat(buf, mojiSet[i]);
        strcat(buf, "\x1B"
                    "HM"
                    "\x1B"
                    "CC[ffffff]"
                    "\x1B"
                    "GM[0]");
        strcat(buf, mojiSet[i]);
        strcpy(mMojiText[i], buf);
    }

    mojiSetDisp();
}

void dName_c::init() {
    mTouchTag = 0;
    mCurPos = 0;
    mLastCurPos = 0;
    nameCursorMove();
    mLastCurPos = mCurPos;

    for (int i = 0; i < 4; i++) {
        field_0x30c[i][2] = 0;
    }

    mCharColumn = 0;
    mCharRow = 0;
    mPrevColumn = 0;
    mPrevRow = 0;
    field_0x30c[0][0] = 0;
    field_0x30c[0][1] = 0;
    field_0x30c[0][2] = 1;

    selectCursorMove();
    mSelProc = PROC_MOJI_SELECT;
    field_0x2ac = mSelProc;
    field_0x2ad = mSelProc;
    field_0x2ae = field_0x2ac;

    if (mLayout == LAYOUT_US) {
        mMojiSet = MOJI_EIGO;
        mPrevMojiSet = 255;
        mSelMenu = mEndMenu;
        mPrevSelMenu = mEndMenu;
    } else {
        mMojiSet = MOJI_HIRA;
        mPrevMojiSet = 255;
        mSelMenu = MENU_HIRA;
        mPrevSelMenu = MENU_HIRA;
    }
    mojiListChange();
}

dName_c::dName_c(J2DPane* pane) {
    nameIn.field_0xc = pane;
    _create();
    init();
}

dName_c::~dName_c() {
    dMw_closeMenuUi();

    delete stick;
    delete nameIn.NameInScr;
    mDoExt_removeMesgFont();

    for (int i = 0; i < 8; i++) {
        delete mNameCursor[i];
    }

    for (int i = 0; i < 65; i++) {
        delete mMojiIcon[i];
    }

    for (int i = 0; i < 4; i++) {
        if (mMenuIcon[i] != NULL) {
            delete mMenuIcon[i];
            delete mMenuLight[i];
        }
    }

    delete mCursorColorKey;
    delete mCursorTexKey;
    delete mSelIcon;

    dCsr_mng_c::releaseObj(l_obj);
    delete l_obj;
    l_obj = NULL;
    dCsr_mng_c::releaseCsr(l_csr);
    delete l_csr;
    l_csr = NULL;

    archive->removeResourceAll();
}

// HD: new, the name of the pane where a touch ended
u64 dName_c::getTouchTag() {
    if (mTouchTag != 0) {
        u64 tag = mTouchTag;
        mTouchTag = 0;
        return tag;
    }

    J2DPane* pane = l_obj->m_pane_handle;
    if (pane != NULL && l_csr->isTouchEnd(pane)) {
        return pane->mInfoTag;
    }
    return 0;
}

void dName_c::setNameText() {
    for (int i = 0; i < 8; i++) {
        if (mChrInfo[i].field_0x3 != 0) {
            if (mLayout != LAYOUT_JPN || mChrInfo[i].mMojiSet == MOJI_EIGO) {
                sprintf(mNameText[i],
                        "\x1b"
                        "CD\x1b"
                        "CR\x1b"
                        "CC[000000]\x1bGM[0]%c\x1bHM\x1b"
                        "CC[ffffff]\x1bGM[0]%c",
                        (u8)mChrInfo[i].mCharacter,
                        (u8)mChrInfo[i].mCharacter
                );
            } else {
                sprintf(mNameText[i],
                        "\x1b"
                        "CD\x1b"
                        "CR\x1b"
                        "CC[000000]\x1bGM[0]%c%c\x1bHM\x1b"
                        "CC[ffffff]\x1bGM[0]%c%c",
                        (mChrInfo[i].mCharacter & 0xff00) >> 8,
                        (mChrInfo[i].mCharacter & 0xff),
                        (mChrInfo[i].mCharacter & 0xff00) >> 8,
                        (mChrInfo[i].mCharacter & 0xff)
                );
            }
        }
    }
}

void dName_c::backSpace() {
    if (mCurPos != 0) {
        mDoAud_seStart(Z2SE_SY_NAME_DELETE, NULL, 0, 0);

        if (mCurPos != 8 || isBlank(7)) {
            for (int i = mCurPos - 1; i < 7; i++) {
                mChrInfo[i] = mChrInfo[i + 1];
            }
        }
        clearMoji(7);

        setNameText();
        mLastCurPos = mCurPos;
        mCurPos--;
        nameCursorMove();
    }
}

void dName_c::MojiSelectAnmInit() {
    mSelIcon->setAlphaRate(0.0f);
    mMojiIcon[mPrevRow + mPrevColumn * 5]->scaleAnimeStart(0);
    ((J2DTextBox*)mMojiIcon[mPrevRow + mPrevColumn * 5]->getPanePtr())
        ->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
}

s32 dName_c::getMenuPosIdx(u8 selPos) {
    if (selPos == mEndMenu) {
        return 3;
    }

    switch (selPos) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    }
    return 3;
}

void dName_c::MenuSelectAnmInit() {
    mSelIcon->setAlphaRate(0.0f);

    int prevMenu_i = getMenuPosIdx(mPrevSelMenu);
    mMenuIcon[prevMenu_i]->scaleAnimeStart(0);
    mMenuLight[prevMenu_i]->alphaAnimeStart(0);

    if (mSelMenu != 255) {
        int menu_i = getMenuPosIdx(mSelMenu);
        mMenuIcon[menu_i]->scaleAnimeStart(0);
        mMenuLight[menu_i]->alphaAnimeStart(0);
    }
}

void dName_c::cursorAnm() {
    mCurColAnmF += 2;
    if (mCurColAnmF >= mCursorColorKey->getFrameMax()) {
        mCurColAnmF -= mCursorColorKey->getFrameMax();
    }
    mCursorColorKey->setFrame(mCurColAnmF);

    mCurTexAnmF += 2;
    if (mCurTexAnmF >= mCursorTexKey->getFrameMax()) {
        mCurTexAnmF -= mCursorTexKey->getFrameMax();
    }
    mCursorTexKey->setFrame(mCurTexAnmF);

    nameIn.NameInScr->animation();
}

void dName_c::_move() {
    stick->checkTrigger();
    (this->*SelProc[mSelProc])();

    // HD: a touch during an animation is kept for afterwards
    switch (mSelProc) {
    case PROC_MOJI_SEL_ANM:
    case PROC_MOJI_SEL_ANM2:
    case PROC_MOJI_SEL_ANM3:
    case PROC_MENU_SEL_ANM:
    case PROC_MENU_SEL_ANM2:
    case PROC_MENU_SEL_ANM3:
        mTouchTag = getTouchTag();
        break;
    }

    if (dMw_B_TRIGGER()) {
        if (mCurPos == 0) {
            mDoAud_seStart(Z2SE_SY_MENU_BACK, 0, 0, 0);
            field_0x2ac = mSelProc;
            field_0x2ae = mSelProc;
            mSelProc = PROC_WAIT;
            mIsInputEnd = true;
        } else {
            backSpace();
        }
        return;
    }

    static dInputAction_c exitMenu("Exit Menu");
    if (exitMenu.get()->checkTrig()) {
        if ((mSelProc != PROC_MENU_SELECT || mSelMenu != mEndMenu) &&
            (mSelProc == PROC_MENU_SELECT || mSelProc == PROC_MOJI_SELECT))
        {
            mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, 0, 0, 0);
            mPrevSelMenu = mSelMenu;
            mSelMenu = mEndMenu;

            switch (mSelProc) {
            case PROC_MOJI_SELECT:
                mPrevColumn = mCharColumn;
                mPrevRow = mCharRow;
                MojiSelectAnmInit();
                mSelProc = PROC_MOJI_SEL_ANM2;
                break;
            case PROC_MENU_SELECT:
                MenuSelectAnmInit();
                mSelProc = PROC_MENU_SEL_ANM;
                break;
            }
        }
        return;
    }

    l_obj->m_is_calc = FALSE;
    l_obj->calc();
    cursorAnm();
}

void dName_c::_draw() {
    dComIfGd_set2DOpa(&nameIn);
    dComIfGd_set2DOpa(mSelIcon);
}

// HD: new
void dName_c::entryCursor() {
    dCsr_mng_c::entryCsr(l_csr);
    dCsr_mng_c::entryObj(l_obj);
}

// HD: new
void dName_c::releaseCursor() {
    dCsr_mng_c::releaseObj(l_obj);
    dCsr_mng_c::releaseCsr(l_csr);
}

int dName_c::nameCheck() {
    for (int i = 8, len = 7; i > 0; i--) {
        if (!isBlank(len)) {
            return len + 1;
        }
        len--;
    }

    return 0;
}

void dName_c::playNameSet(int nameLength) {
    char* str = mInputStr;

    for (int i = 0; i < nameLength; i++) {
        if (mLayout != LAYOUT_JPN || mChrInfo[i].mMojiSet == MOJI_EIGO) {
            *str = mChrInfo[i].mCharacter;
            str += 1;
        } else {
            *(u16*)str = mChrInfo[i].mCharacter;
            str += 2;
        }
    }

    *str = 0;
}

int dName_c::checkDakuon(int param_0, u8 param_1) {
    if (mChrInfo[param_1].mMojiSet == MOJI_EIGO) {
        return 0;
    }

    if (param_1 == 0 && mChrInfo[param_1].field_0x3 == 0) {
        return 0;
    }

    if (param_0 == SJIS_HANDAKUTEN && mChrInfo[param_1].mColumn != 5) {
        return 0;
    }

    if (param_0 == SJIS_DAKUTEN &&
        (mChrInfo[param_1].mCharacter == SJIS_KATA_U || mChrInfo[param_1].mCharacter == SJIS_KATA_VU))
    {
        return 1;
    }

    if (param_0 == SJIS_DAKUTEN && mChrInfo[param_1].mColumn != 1 && mChrInfo[param_1].mColumn != 2 &&
        mChrInfo[param_1].mColumn != 3 && mChrInfo[param_1].mColumn != 5)
    {
        return 0;
    }

    return 1;
}

int dName_c::getMoji() {
    const char* moji;

    switch (mMojiSet) {
    case MOJI_HIRA:
        if (mLayout == LAYOUT_PAL) {
            moji = l_mojiEisuPal_1[mCharRow + mCharColumn * 5];
        } else {
            moji = l_mojiHira[mCharRow + mCharColumn * 5];
        }
        break;
    case MOJI_KATA:
        if (mLayout == LAYOUT_PAL) {
            moji = l_mojiEisuPal_2[mCharRow + mCharColumn * 5];
        } else {
            moji = l_mojikata[mCharRow + mCharColumn * 5];
        }
        break;
    case MOJI_EIGO:
        moji = l_mojiEisu[mCharRow + mCharColumn * 5];
        break;
    }

    int result = *(u8*)moji;
    if (mLayout == LAYOUT_JPN && (result >> 4 == 0x8 || result >> 4 == 0x9)) {
        result = *(u16*)moji;
    }
    return result;
}

void dName_c::setMoji(int moji) {
    if (mCurPos == 8 || nameCheck() == 8) {
        mDoAud_seStart(Z2SE_SYS_ERROR, NULL, 0, 0);
    } else {
        mDoAud_seStart(Z2SE_SY_NAME_INPUT, NULL, 0, 0);

        s32 notEmpty = false;
        for (int i = mCurPos; i < 8; i++) {
            if (!isBlank(i)) {
                notEmpty = true;
                break;
            }
        }

        if (notEmpty) {
            if (!isBlank(7)) {
                return;
            }

            for (int i = 6; i >= mCurPos; i--) {
                mChrInfo[i + 1] = mChrInfo[i];
            }
        }

        mChrInfo[mCurPos].mColumn = mCharColumn;
        mChrInfo[mCurPos].mRow = mCharRow;
        mChrInfo[mCurPos].mMojiSet = mMojiSet;
        mChrInfo[mCurPos].field_0x3 = 1;
        mChrInfo[mCurPos].mCharacter = mLayout == LAYOUT_PAL ? moji & 0xFF : moji;

        if (mCurPos != 8) {
            mLastCurPos = mCurPos;
            mCurPos++;
            nameCursorMove();
        }
    }
}

int dName_c::setDakuon(int param_1, u8 param_2) {
    ChrInfo_c* info = &mChrInfo[param_2];
    int c = 0;

    if (param_1 == SJIS_DAKUTEN) {
        switch (info->mColumn) {
        case 0: {
            c = -1;
            if (info->mCharacter == SJIS_KATA_U || info->mCharacter == SJIS_KATA_VU) {
                c = 4;
                info->mCharacter = SJIS_KATA_VU;
            }
            break;
        }
        case 1:
            c = (info->mCharacter - (info->mMojiSet != MOJI_HIRA ? 0x834A : 0x82A9)) % 2;  // ka
            break;
        case 2:
            c = (info->mCharacter - (info->mMojiSet != MOJI_HIRA ? 0x8354 : 0x82B3)) % 2;  // sa
            break;
        case 3:
            if (info->mCharacter <= (info->mMojiSet != MOJI_HIRA ? 0x8361 : 0x82C0)) {
                c = (info->mCharacter - (info->mMojiSet != MOJI_HIRA ? 0x835E : 0x82BD)) % 2;  // ta
            } else if (info->mCharacter <= (info->mMojiSet != MOJI_HIRA ? 0x8368 : 0x82C7) &&
                       info->mCharacter >= (info->mMojiSet != MOJI_HIRA ? 0x8365 : 0x82C4))
            {
                c = (info->mCharacter - (info->mMojiSet != MOJI_HIRA ? 0x8365 : 0x82C4)) % 2;  // te
            } else {
                c = (info->mCharacter - (info->mMojiSet != MOJI_HIRA ? 0x8362 : 0x82C1)) % 3;  // small tsu
                if (c == 2) {
                    c = 1;
                } else if (c == 1) {
                    c = 0;
                } else if (c == 0) {
                    c = 3;
                }
            }
            break;
        case 5:
            c = (info->mCharacter - (info->mMojiSet != MOJI_HIRA ? 0x836E : 0x82CD)) % 3;  // ha
            break;
        }

        if (c != 1) {
            if (c == 2) {
                info->mCharacter -= 1;
            } else if (c == 0) {
                info->mCharacter += 1;
            } else if (c == 3) {
                info->mCharacter += 2;
            }

            setNameText();
            return 1;
        }
    } else if (param_1 == SJIS_HANDAKUTEN) {
        c = (info->mCharacter - (info->mMojiSet != MOJI_HIRA ? 0x836E : 0x82CD)) % 3;  // ha
        if (c != 2) {
            info->mCharacter = info->mCharacter + (2 - c);
            setNameText();
            return 1;
        }
    }

    return 0;
}

void dName_c::selectMojiSet() {
    int moji = getMoji();

    if (mLayout == LAYOUT_JPN) {
        if (moji != -1) {
            if (moji == SJIS_DAKUTEN || moji == SJIS_HANDAKUTEN) {
                if (mCurPos != 0) {
                    if (checkDakuon(moji, mCurPos - 1) == 1) {
                        mDoAud_seStart(Z2SE_SY_NAME_INPUT, NULL, 0, 0);
                        setDakuon(moji, mCurPos - 1);
                    } else {
                        mDoAud_seStart(Z2SE_SYS_ERROR, NULL, 0, 0);
                    }
                }
            } else {
                setMoji(moji);
            }
        }
    } else {
        setMoji(moji);
    }
    setNameText();
}

void dName_c::NameStrSet() {
    char* moji = mNextNameStr;

    int i = 0;
    if (mLayout == LAYOUT_PAL) {
        while (*moji != 0) {
            mChrInfo[i].mCharacter = static_cast<u8>(*moji);

            for (int j = 0; j < 65; j++) {
                if (mChrInfo[i].mCharacter == *(u8*)l_mojiEisuPal_1[j] ||
                    mChrInfo[i].mCharacter == *(u16*)l_mojiEisuPal_2[j])
                {
                    mChrInfo[i].mColumn = j / 5;
                    mChrInfo[i].mRow = j % 5;
                    mChrInfo[i].mMojiSet = MOJI_HIRA;
                    break;
                }
            }
            moji++;
            i++;
        }
    } else {
        while (*moji != 0) {
            if (*(u8*)moji >> 4 == 8 || *(u8*)moji >> 4 == 9) {
                mChrInfo[i].mCharacter = *(u16*)moji;

                for (int j = 0; j < 65; j++) {
                    if (mChrInfo[i].mCharacter == *(u16*)l_mojiHira[j] ||
                        mChrInfo[i].mCharacter == *(u16*)l_mojiHira2[j] ||
                        mChrInfo[i].mCharacter == *(u16*)l_mojiHira3[j])
                    {
                        mChrInfo[i].mColumn = j / 5;
                        mChrInfo[i].mRow = j % 5;
                        mChrInfo[i].mMojiSet = MOJI_HIRA;
                        break;
                    } else if (mChrInfo[i].mCharacter == *(u16*)l_mojikata[j] ||
                               mChrInfo[i].mCharacter == *(u16*)l_mojikata2[j] ||
                               mChrInfo[i].mCharacter == *(u16*)l_mojikata3[j])
                    {
                        mChrInfo[i].mColumn = j / 5;
                        mChrInfo[i].mRow = j % 5;
                        mChrInfo[i].mMojiSet = MOJI_KATA;
                        break;
                    }
                }
                moji += 2;
                i++;
            } else {
                mChrInfo[i].mCharacter = *(u8*)moji;

                for (int j = 0; j < 65; j++) {
                    if (mChrInfo[i].mCharacter == *(u8*)l_mojiEisu[j]) {
                        mChrInfo[i].mColumn = j / 5;
                        mChrInfo[i].mRow = j % 5;
                        mChrInfo[i].mMojiSet = MOJI_EIGO;
                        break;
                    }
                }
                moji++;
                i++;
            }
        }
    }

    mLastCurPos = mCurPos;
    mCurPos = i;
    setNameText();
    nameCursorMove();
}

void dName_c::menuCursorMove() {
    int menu_i = getMenuPosIdx(mSelMenu);
    mMenuIcon[menu_i]->scale(g_nmHIO.mMenuScale, g_nmHIO.mMenuScale);
    mMenuLight[menu_i]->setAlpha(0xFF);
    mMenuText[menu_i]->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));

    Vec pos = mMenuIcon[menu_i]->getGlobalVtxCenter(true, 0);
    mSelIcon->setPos(pos.x, pos.y, mMenuIcon[menu_i]->getPanePtr(), true);
    mSelIcon->setAlphaRate(1.0f);
}

void dName_c::menuCursorMove2() {
    int menu_i = getMenuPosIdx(mSelMenu);
    int mojiSet_i = getMenuPosIdx(mMojiSet);

    if (menu_i != mojiSet_i) {
        mMenuIcon[menu_i]->scale(g_nmHIO.mMenuScale, g_nmHIO.mMenuScale);
        mMenuLight[menu_i]->setAlpha(0xFF);
        mMenuText[menu_i]->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));
        if (mLayout != LAYOUT_US) {
            mMenuIcon[mojiSet_i]->scale(1.0f, 1.0f);
            mMenuLight[mojiSet_i]->setAlpha(0);
            mMenuText[mojiSet_i]->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
        }
    }

    Vec pos = mMenuIcon[menu_i]->getGlobalVtxCenter(true, 0);
    mSelIcon->setPos(pos.x, pos.y, mMenuIcon[menu_i]->getPanePtr(), true);
    mSelIcon->setAlphaRate(1.0f);
}

void dName_c::menuAbtnSelect() {
    if (mSelMenu == mEndMenu) {
        int nameNum = nameCheck();
        if (nameNum != 0) {
            playNameSet(nameNum);
            field_0x2ac = mSelProc;
            field_0x2ae = mSelProc;
            mSelProc = PROC_WAIT;
            mIsInputEnd = 2;
        } else {
            mDoAud_seStart(Z2SE_SY_DUMMY, NULL, 0, 0);
        }
    } else if (mSelMenu != mMojiSet) {
        mPrevMojiSet = mMojiSet;
        mMojiSet = mSelMenu;
        mojiListChange();
    }
}

void dName_c::selectCursorPosSet(int row) {
    if (field_0x30c[mSelMenu][2] == 1) {
        mCharColumn = field_0x30c[mSelMenu][0];
        mCharRow = row;
    } else {
        if (mSelMenu == mEndMenu) {
            mCharColumn = 8;
        } else {
            switch (mSelMenu) {
            case MENU_HIRA:
                mCharColumn = 0;
                break;
            case MENU_KATA:
                mCharColumn = 3;
                break;
            case MENU_EIGO:
                mCharColumn = 6;
                break;
            }
        }

        mCharRow = row;
        field_0x30c[mSelMenu][0] = mCharColumn;
        field_0x30c[mSelMenu][1] = mCharRow;
        field_0x30c[mSelMenu][2] = 1;
    }
}

void dName_c::menuCursorPosSet() {
    mPrevSelMenu = mSelMenu;
    mSelMenu = getMenuOfColumn();
}

// HD: new, the name of the pane under the finger
BOOL dName_c::getPointedTag(u64* o_tag) {
    if (l_csr->m_pointed_obj != NULL) {
        J2DPane* pane = ((dCsr_mng_c::bloObj_c*)l_csr->m_pointed_obj)->m_pane_handle;
        if (pane != NULL) {
            *o_tag = pane->mInfoTag;
            return TRUE;
        }
    }
    return FALSE;
}

// HD: new, selects what belongs to a pane. The result is the process for it, 0xFF for none
u8 dName_c::selectTouch(u64 i_tag) {
    static u64 l_usMenuTag[4] = {
        MULTI_CHAR('AAAAAAAA'), MULTI_CHAR('AAAAAAAA'), MULTI_CHAR('AAAAAAAA'), MULTI_CHAR('N_p_end'),
    };
    static u64 l_jpnMenuTag[4] = {
        MULTI_CHAR('N_j_hira'), MULTI_CHAR('N_j_kata'), MULTI_CHAR('N_j_eigo'), MULTI_CHAR('N_j_end'),
    };
    static u64 l_palMenuTag[3] = {
        MULTI_CHAR('N_p_ABC'), MULTI_CHAR('N_p_abc'), MULTI_CHAR('N_p_end'),
    };
    static u64 l_mojiTag[65] = {
    MULTI_CHAR('N_m_00_0'), MULTI_CHAR('N_m_00_1'), MULTI_CHAR('N_m_00_2'), MULTI_CHAR('N_m_00_3'), MULTI_CHAR('N_m_00_4'),
    MULTI_CHAR('N_m_01_0'), MULTI_CHAR('N_m_01_1'), MULTI_CHAR('N_m_01_2'), MULTI_CHAR('N_m_01_3'), MULTI_CHAR('N_m_01_4'),
    MULTI_CHAR('N_m_02_0'), MULTI_CHAR('N_m_02_1'), MULTI_CHAR('N_m_02_2'), MULTI_CHAR('N_m_02_3'), MULTI_CHAR('N_m_02_4'),
    MULTI_CHAR('N_m03_0'), MULTI_CHAR('N_m03_1'), MULTI_CHAR('N_m03_2'), MULTI_CHAR('N_m03_3'), MULTI_CHAR('N_m03_4'),
    MULTI_CHAR('N_m_04_0'), MULTI_CHAR('N_m_04_1'), MULTI_CHAR('N_m_04_2'), MULTI_CHAR('N_m_04_3'), MULTI_CHAR('N_m_04_4'),
    MULTI_CHAR('N_m_05_0'), MULTI_CHAR('N_m_05_1'), MULTI_CHAR('N_m_05_2'), MULTI_CHAR('N_m_05_3'), MULTI_CHAR('N_m_05_4'),
    MULTI_CHAR('N_m_06_0'), MULTI_CHAR('N_m_06_1'), MULTI_CHAR('N_m_06_2'), MULTI_CHAR('N_m_06_3'), MULTI_CHAR('N_m_06_4'),
    MULTI_CHAR('N_m_07_0'), MULTI_CHAR('N_m_07_1'), MULTI_CHAR('N_m_07_2'), MULTI_CHAR('N_m_07_3'), MULTI_CHAR('N_m_07_4'),
    MULTI_CHAR('N_m_08_0'), MULTI_CHAR('N_m_08_1'), MULTI_CHAR('N_m_08_2'), MULTI_CHAR('N_m_08_3'), MULTI_CHAR('N_m_08_4'),
    MULTI_CHAR('N_m_09_0'), MULTI_CHAR('N_m_09_1'), MULTI_CHAR('N_m_09_2'), MULTI_CHAR('N_m_09_3'), MULTI_CHAR('N_m_09_4'),
    MULTI_CHAR('N_m_10_0'), MULTI_CHAR('N_m_10_1'), MULTI_CHAR('N_m_10_2'), MULTI_CHAR('N_m_10_3'), MULTI_CHAR('N_m_10_4'),
    MULTI_CHAR('N_m_11_0'), MULTI_CHAR('N_m_11_1'), MULTI_CHAR('N_m_11_2'), MULTI_CHAR('N_m_11_3'), MULTI_CHAR('N_m_11_4'),
    MULTI_CHAR('N_m_12_0'), MULTI_CHAR('N_m_12_1'), MULTI_CHAR('N_m_12_2'), MULTI_CHAR('N_m_12_3'), MULTI_CHAR('N_m_12_4'),
    };

    u64* menuTag;
    int menuNum;
    switch (mLayout) {
    case LAYOUT_JPN:
        menuTag = l_jpnMenuTag;
        menuNum = 4;
        break;
    case LAYOUT_US:
        menuTag = l_usMenuTag;
        menuNum = 4;
        break;
    default:
        menuTag = l_palMenuTag;
        menuNum = 3;
        break;
    }

    for (int i = 0; i < menuNum; i++) {
        if (i_tag == menuTag[i]) {
            mTouchNum = i;
            mPrevSelMenu = mSelMenu;
            mSelMenu = i;
            return PROC_MENU_SELECT;
        }
    }

    for (int i = 0; i < 65; i++) {
        if (i_tag == l_mojiTag[i]) {
            if (i == mTouchNum) {
                mPrevColumn = mCharColumn;
                mPrevRow = mCharRow;
                return field_0x2ad;
            }

            mTouchNum = i;
            mPrevColumn = mCharColumn;
            mPrevRow = mCharRow;
            mCharColumn = i / 5;
            mCharRow = i % 5;
            return PROC_MOJI_SELECT;
        }
    }

    mTouchNum = 0xFF;
    return 0xFF;
}

void dName_getUserName(char* o_name) {
    dMeter2Info_getString(0x382, o_name, NULL);
}

void dName_getHorseName(char* o_name) {
    dMeter2Info_getString(0x383, o_name, NULL);
}

void dName_c::initial() {
    displayInit();

    if (mNextNameStr[0] != 0) {
        NameStrSet();
        mNextNameStr[0] = 0;
    }

    mTouchNum = 0xFF;
    mojiSetDisp();
}

void dName_c::showIcon() {
    Vec pos;

    switch (mSelProc) {
    case PROC_MOJI_SELECT:
        if (mCharColumn != 255 && mCharRow != 255) {
            pos = mMojiIcon[mCharRow + mCharColumn * 5]->getGlobalVtxCenter(true, 0);
            mSelIcon->setPos(pos.x, pos.y, mMojiIcon[mCharRow + mCharColumn * 5]->getPanePtr(),
                             true);
            ((J2DTextBox*)mMojiIcon[mCharRow + mCharColumn * 5]->getPanePtr())
                ->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));
            mSelIcon->setAlphaRate(1.0f);
        }
        break;
    case PROC_MENU_SELECT:
        if (mSelMenu != 255) {
            int menu_i = getMenuPosIdx(mSelMenu);

            pos = mMenuIcon[menu_i]->getGlobalVtxCenter(true, 0);
            mSelIcon->setPos(pos.x, pos.y, mMenuIcon[menu_i]->getPanePtr(), true);
            mMenuText[menu_i]->setWhite(JUtility::TColor(0xC8, 0xC8, 0xC8, 0xFF));
            mSelIcon->setAlphaRate(1.0f);
        }
        break;
    }
}

void dName_c::MojiSelect() {
    if (dMw_A_TRIGGER()) {
        selectMojiSet();
        return;
    }

    u64 tag = getTouchTag();
    bool isTouchEnd = tag != 0;
    bool isTouch = true;
    if (!isTouchEnd && !getPointedTag(&tag)) {
        isTouch = false;
    }

    if (isTouch) {
        u8 proc = selectTouch(tag);
        if (proc != 0xFF) {
            field_0x2ae = field_0x2ad;
            field_0x2ad = proc;

            if (field_0x2ae != proc) {
                mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, NULL, 1, 0);
                mSelIcon->setAlphaRate(0.0f);
                mMojiIcon[mCharRow + mCharColumn * 5]->scaleAnimeStart(0);
                ((J2DTextBox*)mMojiIcon[mCharRow + mCharColumn * 5]->getPanePtr())
                    ->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
                mSelProc = PROC_MOJI_SEL_ANM3;
            } else if (mPrevColumn != mCharColumn || mPrevRow != mCharRow) {
                mDoAud_seStart(Z2SE_SY_NAME_CURSOR, NULL, 1, 0);
                MojiSelectAnmInit();
                mSelProc = PROC_MOJI_SEL_ANM;
            } else if (isTouchEnd) {
                selectMojiSet();
            }
            return;
        }
    } else {
        mTouchNum = 0xFF;
    }

    field_0x2ad = mSelProc;
    if (l_csr->m_touch_pane != NULL) {
        return;
    }

    if (dHdPad_isMenuRight()) {
        mDoAud_seStart(Z2SE_SY_NAME_CURSOR, 0, 0, 0);
        mPrevColumn = mCharColumn;
        mPrevRow = mCharRow;
        mCharColumn++;

        if (mCharColumn > 12) {
            mCharColumn = 0;
        }
        MojiSelectAnmInit();
        mSelProc = PROC_MOJI_SEL_ANM;
    } else if (dHdPad_isMenuLeft()) {
        mDoAud_seStart(Z2SE_SY_NAME_CURSOR, 0, 0, 0);
        mPrevColumn = mCharColumn;
        mPrevRow = mCharRow;

        if (mCharColumn == 0) {
            mCharColumn = 12;
        } else {
            mCharColumn--;
        }
        MojiSelectAnmInit();
        mSelProc = PROC_MOJI_SEL_ANM;
    } else if (dHdPad_isMenuUp()) {
        mPrevColumn = mCharColumn;
        mPrevRow = mCharRow;
        MojiSelectAnmInit();

        if (mCharRow == 0) {
            mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, 0, 0, 0);
            menuCursorPosSet();
            menuLightAnmInit();
            mSelProc = PROC_MOJI_SEL_ANM2;
        } else {
            mDoAud_seStart(Z2SE_SY_NAME_CURSOR, 0, 0, 0);
            mCharRow--;
            mSelProc = PROC_MOJI_SEL_ANM;
        }
    } else if (dHdPad_isMenuDown()) {
        mPrevColumn = mCharColumn;
        mPrevRow = mCharRow;
        MojiSelectAnmInit();
        mCharRow++;

        if (mCharRow > 4) {
            mCharRow = 4;
            mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, 0, 0, 0);
            menuCursorPosSet();
            menuLightAnmInit();
            mSelProc = PROC_MOJI_SEL_ANM2;
        } else {
            mDoAud_seStart(Z2SE_SY_NAME_CURSOR, 0, 0, 0);
            mSelProc = PROC_MOJI_SEL_ANM;
        }
    }
}

void dName_c::MojiSelectAnm() {
    if (mMojiIcon[mPrevRow + mPrevColumn * 5]->scaleAnime(mCursorDelay, g_nmHIO.mSelCharScale,
                                                          1.0f, 0) == 1)
    {
        selectCursorMove();
        mSelProc = PROC_MOJI_SELECT;
        field_0x2ad = mSelProc;
    }
}

void dName_c::MojiSelectAnm2() {
    bool isMojiEnd = mMojiIcon[mPrevRow + mPrevColumn * 5]->scaleAnime(
        mCursorDelay, g_nmHIO.mSelCharScale, 1.0f, 0);

    int menu_i = getMenuPosIdx(mSelMenu);
    int mojiSet_i = getMenuPosIdx(mMojiSet);

    bool isScaleEnd = true;
    bool isLightEnd = true;
    if (menu_i != mojiSet_i) {
        isScaleEnd = mMenuIcon[menu_i]->scaleAnime(mCursorDelay, 1.0f, g_nmHIO.mMenuScale, 0);
        isLightEnd = mMenuLight[menu_i]->alphaAnime(mCursorDelay, 0, 255, 0);
    }

    if (isMojiEnd && isScaleEnd && isLightEnd) {
        menuCursorMove2();
        mSelProc = PROC_MENU_SELECT;
        field_0x2ad = mSelProc;
    }
}

// HD: from a character to a menu that was touched
void dName_c::MojiSelectAnm3() {
    if (mMojiIcon[mCharRow + mCharColumn * 5]->scaleAnime(mCursorDelay, g_nmHIO.mSelCharScale,
                                                          1.0f, 0))
    {
        menuCursorMove2();
        mSelProc = PROC_MENU_SELECT;
        field_0x2ad = mSelProc;
    }
}

void dName_c::MenuSelect() {
    static s16 l_lightTime = 60;
    static s16 l_lightMin = 32;
    static s16 l_lightMax = 255;
    mMenuLight[getMenuPosIdx(mSelMenu)]->alphaAnimeLoop(l_lightTime, l_lightMax, l_lightMin, 0);

    static dInputAction_c exitMenu("Exit Menu");
    if (dMw_A_TRIGGER() || (exitMenu.get()->checkTrig() && mSelMenu == mEndMenu)) {
        dMeter2Info_set2DVibrationM();
        if (mSelMenu == mEndMenu) {
            if (nameCheck() != 0) {
                mDoAud_seStart(Z2SE_SY_NAME_OK, NULL, 0, 0);
            } else {
                mDoAud_seStart(Z2SE_SYS_ERROR, NULL, 0, 0);
            }
        } else {
            mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
        }
        menuAbtnSelect();
    }

    u64 tag = getTouchTag();
    bool isTouchEnd = tag != 0;
    bool isTouch = true;
    if (!isTouchEnd && !getPointedTag(&tag)) {
        isTouch = false;
    }

    if (isTouch) {
        u8 proc = selectTouch(tag);
        if (proc == PROC_MENU_SELECT && isTouchEnd && mPrevSelMenu == mSelMenu) {
            dMeter2Info_set2DVibrationM();
            if (mSelMenu == mEndMenu) {
                if (nameCheck() != 0) {
                    mDoAud_seStart(Z2SE_SY_NAME_OK, NULL, 0, 0);
                } else {
                    mDoAud_seStart(Z2SE_SYS_ERROR, NULL, 0, 0);
                }
            } else if (mSelMenu != mMojiSet) {
                mDoAud_seStart(Z2SE_SY_CURSOR_OK, NULL, 0, 0);
            }
            menuAbtnSelect();
        }

        if (proc != 0xFF) {
            field_0x2ae = field_0x2ad;
            field_0x2ad = proc;

            if (field_0x2ae != proc) {
                mDoAud_seStart(Z2SE_SY_NAME_CURSOR, NULL, 0, 0);
                dMeter2Info_set2DVibration();
                mSelIcon->setAlphaRate(0.0f);
                int menu_i = getMenuPosIdx(mSelMenu);
                mSelProc = PROC_MENU_SEL_ANM3;
                mMenuIcon[menu_i]->scaleAnimeStart(0);
                mMenuLight[menu_i]->alphaAnimeStart(0);
            } else if (mPrevSelMenu != mSelMenu) {
                mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0);
                dMeter2Info_set2DVibration();
                MenuSelectAnmInit();
                mSelProc = PROC_MENU_SEL_ANM;
            }
            return;
        }
    } else {
        mTouchNum = 0xFF;
    }

    field_0x2ad = mSelProc;
    if (l_csr->m_touch_pane != NULL) {
        return;
    }

    if (dHdPad_isMenuRight()) {
        if (mLayout != LAYOUT_US) {
            mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0);
            mPrevSelMenu = mSelMenu;
            mSelMenu++;
            if (mSelMenu > mEndMenu) {
                mSelMenu = MENU_HIRA;
            }
            MenuSelectAnmInit();
            mSelProc = PROC_MENU_SEL_ANM;
        }
    } else if (dHdPad_isMenuLeft()) {
        if (mLayout != LAYOUT_US) {
            mDoAud_seStart(Z2SE_SY_CURSOR_OPTION, NULL, 0, 0);
            mPrevSelMenu = mSelMenu;
            if (mSelMenu == MENU_HIRA) {
                mSelMenu = mEndMenu;
            } else {
                mSelMenu--;
            }
            MenuSelectAnmInit();
            mSelProc = PROC_MENU_SEL_ANM;
        }
    } else if (dHdPad_isMenuUp()) {
        mDoAud_seStart(Z2SE_SY_NAME_CURSOR, NULL, 0, 0);
        mPrevSelMenu = mSelMenu;
        selectCursorPosSet(4);
        MenuSelectAnmInit();
        mSelProc = PROC_MENU_SEL_ANM2;
    } else if (dHdPad_isMenuDown()) {
        mDoAud_seStart(Z2SE_SY_NAME_CURSOR, NULL, 0, 0);
        mPrevSelMenu = mSelMenu;
        selectCursorPosSet(0);
        MenuSelectAnmInit();
        mSelProc = PROC_MENU_SEL_ANM2;
    }
}

void dName_c::MenuSelectAnm() {
    int prevMenu_i = getMenuPosIdx(mPrevSelMenu);
    bool isPrevScaleEnd = mMenuIcon[prevMenu_i]->scaleAnime(mCursorDelay, g_nmHIO.mMenuScale, 1.0f, 0);
    bool isPrevLightEnd = mMenuLight[prevMenu_i]->alphaAnime(mCursorDelay, 255, 0, 0);

    bool isScaleEnd = true;
    bool isLightEnd = true;
    if (mSelMenu != 255) {
        int menu_i = getMenuPosIdx(mSelMenu);
        isScaleEnd = mMenuIcon[menu_i]->scaleAnime(mCursorDelay, 1.0f, g_nmHIO.mMenuScale, 0);
        isLightEnd = mMenuLight[menu_i]->alphaAnime(mCursorDelay, 0, 255, 0);
    }

    if (isPrevScaleEnd && isPrevLightEnd && isScaleEnd && isLightEnd) {
        mMenuText[prevMenu_i]->setWhite(JUtility::TColor(0x96, 0x96, 0x96, 0xFF));
        menuCursorMove();
        mSelProc = PROC_MENU_SELECT;
        field_0x2ad = mSelProc;
    }
}

void dName_c::MenuSelectAnm2() {
    menuToMoji(mPrevSelMenu, true);
}

// HD: from a menu to a character that was touched
void dName_c::MenuSelectAnm3() {
    menuToMoji(mSelMenu, false);
}

void dName_c::Wait() {}

// HD: new
void dName_c::resetMoji() {
    mPrevColumn = mCharColumn;
    mPrevRow = mCharRow;
    mMojiIcon[mCharRow + mCharColumn * 5]->scale(1.0f, 1.0f);

    for (int i = 0; i < 4; i++) {
        if (mMenuIcon[i] != NULL && mMenuLight[i] != NULL) {
            mMenuIcon[i]->scale(1.0f, 1.0f);
            mMenuLight[i]->setAlpha(0);
        }
    }

    mSelProc = PROC_MENU_SEL_ANM;
    mPrevSelMenu = mEndMenu;
    mSelMenu = mEndMenu;
}
