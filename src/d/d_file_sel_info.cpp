/**
 * d_file_sel_info.cpp
 * File Select Screen File Info
 */

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_file_sel_info.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_com_inf_game.h"
#include "d/d_item_data.h"
#include "d/d_meter2_info.h"
#include "d/d_msg_string.h"
#include "d/d_name.h"
#include "d/d_pane_class_alpha.h"
#include <cstdio>
#include <cstring>
#include "f_op/f_op_msg_mng.h"

dFile_info_c::dFile_info_c(JKRArchive* i_archive, u8 param_1) {
    mArchive = i_archive;
    field_0x22 = param_1;
    mFileInfo.mBasePane = NULL;
    screenSet();
    field_0x20 = 0;
}

dFile_info_c::~dFile_info_c() {
    delete mFileInfo.Scr;
    delete mDatBase;
    delete mNoDatBase;

    mDoExt_removeMesgFont();
}

void dFile_info_c::screenSet() {
    mFileInfo.Scr = new J2DScreen();

    mFileInfo.Scr->setPriority("zelda_file_select_info_text.blo", 0x1100000, mArchive);
    mFileInfo.mFont = mDoExt_getMesgFont();
    mFileInfo.Scr->search(MULTI_CHAR('w_cp_ef1'))->hide();
    mFileInfo.field_0x10 = mFileInfo.Scr->search(MULTI_CHAR('w_dat_i1'));
    mDatBase = new CPaneMgrAlpha(mFileInfo.Scr, MULTI_CHAR('w_dat_i1'), 2, NULL);
    mNoDatBase = new CPaneMgrAlpha(mFileInfo.Scr, MULTI_CHAR('w_nda_i1'), 2, NULL);

    J2DTextBox* info_text[5];

    if (dComIfGp_getLanguage() == 0) {
        info_text[0] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('w_s_t_01'));
        info_text[1] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('w_p_t_01'));
        mFileInfo.Scr->search(MULTI_CHAR('f_s_t_02'))->hide();
        mFileInfo.Scr->search(MULTI_CHAR('f_p_t_02'))->hide();
    } else {
        info_text[0] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('f_s_t_02'));
        info_text[1] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('f_p_t_02'));
        mFileInfo.Scr->search(MULTI_CHAR('w_s_t_01'))->hide();
        mFileInfo.Scr->search(MULTI_CHAR('w_p_t_01'))->hide();
    }

    for (int i = 0; i < 2; i++) {
        info_text[i]->setFont(mFileInfo.mFont);
        info_text[i]->setString(0x20, "");
    }
    dMeter2Info_getString(0x3D0, info_text[0]->getStringPtr(), NULL);  // Save time
    dMeter2Info_getString(0x3D1, info_text[1]->getStringPtr(), NULL);  // Total play time

    if (dComIfGp_getLanguage() == 0) {
        info_text[0] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('w_name01'));
        info_text[1] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('w_new_1'));
        mFileInfo.Scr->search(MULTI_CHAR('f_name01'))->hide();
        mFileInfo.Scr->search(MULTI_CHAR('f_new_1'))->hide();
    } else {
        info_text[0] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('f_name01'));
        info_text[1] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('f_new_1'));
        mFileInfo.Scr->search(MULTI_CHAR('w_name01'))->hide();
        mFileInfo.Scr->search(MULTI_CHAR('w_new_1'))->hide();
    }

    info_text[2] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('w_time01'));
    info_text[3] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('w_ptim01'));
    info_text[4] = (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('location'));

    for (int i = 0; i < 5; i++) {
        info_text[i]->setFont(mFileInfo.mFont);
        info_text[i]->setString(0x40, "");
    }

    // HD: the mark of the Hero mode
    char buf[32];
    fopMsgM_messageGet(buf, 0x144);
    J2DTextBox* heroText = (J2DTextBox*)mFileInfo.Scr->search('w_hm');
    heroText->setFont(mFileInfo.mFont);
    heroText->setString(buf);

    mPlayerName = info_text[0]->getStringPtr();
    mSaveStatus = info_text[1]->getStringPtr();
    mSaveDate = info_text[2]->getStringPtr();
    mPlayTime = info_text[3]->getStringPtr();
    mLocation = info_text[4]->getStringPtr();
}

int dFile_info_c::setSaveData(dSv_save_c* i_savedata, BOOL i_validChksum, u8 i_dataNo) {
    int result;
    mSave = *i_savedata;

    if (i_validChksum) {
        char* player_name = i_savedata->getPlayer().getPlayerInfo().getPlayerName();
        if (*player_name == 0) {
            if (field_0x22 == 1 && i_dataNo == dComIfGs_getDataNum()) {
                i_savedata->getPlayer().getPlayerStatusA().setLife(dComIfGs_getLife());
                i_savedata->getPlayer().getPlayerInfo().setHeroMode(dComIfGs_getHeroMode() != 0);
                setHeartCnt(i_savedata);
                setHeroMark(i_savedata);
                i_savedata->getPlayer().getPlayerStatusA().setLife(12);
                copyString(mPlayerName, dComIfGs_getPlayerName(), 17);
                strcpy(mSaveDate, "");
                strcpy(mPlayTime, "");
                strcpy(mLocation, "");
                dMeter2Info_getString(0x4D, mSaveStatus, NULL);  // New Quest Log
                clearProgress();
                result = 2;
            } else {
                dMeter2Info_getString(0x4D, mSaveStatus, NULL);  // New Quest Log
                clearProgress();
                result = 1;
            }
        } else {
            setHeartCnt(i_savedata);
            copyString(mPlayerName, player_name, 17);
            setSaveDate(i_savedata);
            setPlayTime(i_savedata);
            setProgress(i_savedata);
            setLocation(i_savedata);
            setStampNum(i_savedata);
            setHeroMark(i_savedata);
            result = 0;
        }
    } else {
        dMeter2Info_getString(0x51, mSaveStatus, NULL);  // This Quest Log is Corrupted
        result = -1;
    }
    return result;
}

void dFile_info_c::setHeartCnt(dSv_save_c* i_savedata) {
    static u64 l_htag[] = {
        MULTI_CHAR('hear_20'), MULTI_CHAR('hear_21'), MULTI_CHAR('hear_22'), MULTI_CHAR('hear_23'), MULTI_CHAR('hear_24'), MULTI_CHAR('hear_25'), MULTI_CHAR('hear_26'),
        MULTI_CHAR('hear_27'), MULTI_CHAR('hear_28'), MULTI_CHAR('hear_29'), MULTI_CHAR('hear_30'), MULTI_CHAR('hear_31'), MULTI_CHAR('hear_32'), MULTI_CHAR('hear_33'),
        MULTI_CHAR('hear_34'), MULTI_CHAR('hear_35'), MULTI_CHAR('hear_36'), MULTI_CHAR('hear_37'), MULTI_CHAR('hear_38'), MULTI_CHAR('hear_39'),
    };

    // HD: only the containers are shown, always full
    J2DPane* heart_tex[20];
    for (int i = 0; i < 20; i++) {
        heart_tex[i] = mFileInfo.Scr->search(l_htag[i]);
        if (i < i_savedata->getPlayer().getPlayerStatusA().getMaxLife() / 5) {
            heart_tex[i]->show();
        } else {
            heart_tex[i]->hide();
        }
    }
}

typedef void (dFile_info_c::*procFunc)();
static procFunc fileWarningProc[] = {&dFile_info_c::modeWait, &dFile_info_c::modeMove};

void dFile_info_c::setSaveDate(dSv_save_c* i_savedata) {
    OSCalendarTime time;
    mSaveTime = i_savedata->getPlayer().getPlayerStatusB().getDateIpl();
    OSTicksToCalendarTime(mSaveTime, &time);

    switch (dComIfGp_getLanguage()) {
    case 0:  // Japanese
        sprintf(mSaveDate, "%d.%02d.%02d %02d:%02d", time.year, time.mon + 1, time.mday,
                time.hour, time.min);
        break;
    case 1:  // English
        sprintf(mSaveDate, "%02d/%02d/%d %02d:%02d", time.mon + 1, time.mday, time.year,
                time.hour, time.min);
        break;
    default:
        sprintf(mSaveDate, "%02d/%02d/%d %02d:%02d", time.mday, time.mon + 1, time.year,
                time.hour, time.min);
        break;
    }
}

void dFile_info_c::setPlayTime(dSv_save_c* i_savedata) {
    s64 time = i_savedata->getPlayer().getPlayerInfo().getTotalTime() / OS_TIMER_CLOCK;

    // 3599940 = 999:59 in seconds
    if (time >= 3599940) {
        sprintf(mPlayTime, "999:59");
    } else {
        u32 min = (time % 3600) / 60;
        u32 hours = time / 3600;
        sprintf(mPlayTime, "%d:%02d", hours, min);
    }
}

// HD: new
void dFile_info_c::setItem(int i_no, bool i_on) {
    if (i_on) {
        mItemFlags |= 1 << i_no;
    } else {
        mItemFlags &= ~(1 << i_no);
    }
}

// HD: new, the items, Fused Shadows and pieces of the mirror next to an opened slot
void dFile_info_c::setProgress(dSv_save_c* i_savedata) {
    dSv_player_get_item_c& item = i_savedata->getPlayer().getGetItem();
    dSv_player_collect_c& collect = i_savedata->getPlayer().getCollect();
    dSv_event_c& event = i_savedata->getEvent();

    setItem(0, item.isFirstBit(dItemNo_WOOD_STICK_e) && !event.isEventBit(0x302));
    setItem(1, item.isFirstBit(dItemNo_SWORD_e) != 0);
    setItem(2, item.isFirstBit(dItemNo_MASTER_SWORD_e) || item.isFirstBit(dItemNo_LIGHT_SWORD_e));
    setItem(3, item.isFirstBit(dItemNo_SHIELD_e) != 0);
    setItem(4, item.isFirstBit(dItemNo_WOOD_SHIELD_e) != 0);
    setItem(5, item.isFirstBit(dItemNo_HYLIA_SHIELD_e) != 0);
    setItem(6, item.isFirstBit(dItemNo_WEAR_KOKIRI_e) != 0);
    setItem(7, item.isFirstBit(dItemNo_WEAR_ZORA_e) != 0);
    setItem(8, item.isFirstBit(dItemNo_ARMOR_e) != 0);

    mCrystalNum = 0;
    mMirrorNum = 0;

    if (event.isEventBit(0xC01) && !collect.isCollectMirror(0)) {
        return;
    }
    if (event.isEventBit(0x2B08) && !collect.isCollectCrystal(3)) {
        return;
    }

    for (int i = 0; i < 4 && collect.isCollectMirror(i); i++) {
        mMirrorNum++;
    }
    for (int i = 0; i < 4 && collect.isCollectCrystal(i); i++) {
        mCrystalNum++;
    }

    if (collect.isCollectCrystal(3)) {
        mMirrorNum = 0;
    }
}

// HD: new, the name of the place where the game was saved
void dFile_info_c::setLocation(dSv_save_c* i_savedata) {
    dSv_savePoint_c& point = i_savedata->getSavePoint();
    const char* stage = point.mStageName;
    s16 roomNo = point.mRoomNo;
    s8 startLayer = point.mStartLayer;
    s8 layerNo = point.mLayerNo;
    u32 msg = 0x579;

    if (strcmp(stage, "D_MN01") == 0 || strcmp(stage, "D_MN01A") == 0 ||
        strcmp(stage, "D_MN01B") == 0) {
        msg = 0x373;
    } else if (strcmp(stage, "D_MN04") == 0 || strcmp(stage, "D_MN04A") == 0 ||
        strcmp(stage, "D_MN04B") == 0) {
        msg = 0x372;
    } else if (strcmp(stage, "D_MN05") == 0 || strcmp(stage, "D_MN05A") == 0 ||
        strcmp(stage, "D_MN05B") == 0) {
        msg = 0x371;
    } else if (strcmp(stage, "D_MN06") == 0 || strcmp(stage, "D_MN06A") == 0 ||
        strcmp(stage, "D_MN06B") == 0) {
        msg = 0x376;
    } else if (strcmp(stage, "D_MN07") == 0 || strcmp(stage, "D_MN07A") == 0 ||
        strcmp(stage, "D_MN07B") == 0) {
        msg = 0x377;
    } else if (strcmp(stage, "D_MN08") == 0 || strcmp(stage, "D_MN08A") == 0 ||
        strcmp(stage, "D_MN08B") == 0 || strcmp(stage, "D_MN08C") == 0 ||
        strcmp(stage, "D_MN08D") == 0) {
        msg = 0x378;
    } else if (strcmp(stage, "D_MN09") == 0 || strcmp(stage, "D_MN09A") == 0 ||
        strcmp(stage, "D_MN09B") == 0 || strcmp(stage, "D_MN09C") == 0) {
        msg = 0x370;
    } else if (strcmp(stage, "D_MN10") == 0 || strcmp(stage, "D_MN10A") == 0 ||
        strcmp(stage, "D_MN10B") == 0) {
        msg = 0x374;
    } else if (strcmp(stage, "D_MN11") == 0 || strcmp(stage, "D_MN11A") == 0 ||
        strcmp(stage, "D_MN11B") == 0) {
        msg = 0x375;
    } else if (strcmp(stage, "D_SB00") == 0) {
        msg = 0x583;
    } else if (strcmp(stage, "D_SB01") == 0) {
        msg = 0x58B;
    } else if (strcmp(stage, "D_SB02") == 0) {
        msg = 0x583;
    } else if (strcmp(stage, "D_SB03") == 0) {
        msg = 0x587;
    } else if (strcmp(stage, "D_SB04") == 0) {
        msg = 0x583;
    } else if (strcmp(stage, "D_SB05") == 0) {
        switch (startLayer) {
        case 0:
        case 1:
        case 3:
            msg = 0x583;
            break;
        case 2:
            msg = 0x580;
            break;
        }
    } else if (strcmp(stage, "D_SB06") == 0) {
        switch (startLayer) {
        case 0:
        case 1:
        case 3:
            msg = 0x583;
            break;
        case 2:
            msg = 0x58D;
            break;
        }
    } else if (strcmp(stage, "D_SB07") == 0) {
        switch (startLayer) {
        case 0:
        case 1:
            msg = 0x58B;
            break;
        case 2:
            msg = 0x58A;
            break;
        case 3:
            msg = 0x583;
            break;
        }
    } else if (strcmp(stage, "D_SB08") == 0) {
        switch (startLayer) {
        case 0:
        case 3:
            msg = 0x583;
            break;
        case 1:
            msg = 0x58B;
            break;
        case 2:
            msg = 0x58A;
            break;
        }
    } else if (strcmp(stage, "D_SB09") == 0) {
        switch (startLayer) {
        case 0:
        case 1:
        case 3:
            msg = 0x583;
            break;
        case 2:
        case 4:
            msg = 0x587;
            break;
        }
    } else if (strcmp(stage, "D_SB10") == 0) {
        msg = 0x580;
    } else if (strcmp(stage, "F_SP00") == 0) {
        msg = 0x57A;
    } else if (strcmp(stage, "F_SP102") == 0) {
        msg = 0x583;
    } else if (strcmp(stage, "F_SP103") == 0) {
        msg = 0x57B;
    } else if (strcmp(stage, "F_SP104") == 0) {
        msg = 0x57C;
    } else if (strcmp(stage, "F_SP108") == 0) {
        msg = 0x580;
    } else if (strcmp(stage, "F_SP109") == 0) {
        msg = 0x581;
    } else if (strcmp(stage, "F_SP110") == 0) {
        msg = 0x582;
    } else if (strcmp(stage, "F_SP111") == 0) {
        msg = 0x589;
    } else if (strcmp(stage, "F_SP112") == 0) {
        msg = 0x585;
    } else if (strcmp(stage, "F_SP113") == 0) {
        msg = 0x586;
    } else if (strcmp(stage, "F_SP114") == 0) {
        msg = 0x58A;
    } else if (strcmp(stage, "F_SP115") == 0) {
        msg = 0x587;
    } else if (strcmp(stage, "F_SP116") == 0) {
        msg = 0x58C;
    } else if (strcmp(stage, "F_SP117") == 0) {
        msg = 0x58D;
    } else if (strcmp(stage, "F_SP118") == 0) {
        msg = 0x58B;
    } else if (strcmp(stage, "F_SP121") == 0 || strcmp(stage, "F_SP122") == 0 ||
        strcmp(stage, "F_SP123") == 0) {
        msg = 0x583;
    } else if (strcmp(stage, "F_SP124") == 0) {
        msg = 0x58B;
    } else if (strcmp(stage, "F_SP125") == 0) {
        msg = 0x5CD;
    } else if (strcmp(stage, "F_SP126") == 0 || strcmp(stage, "F_SP127") == 0) {
        msg = 0x585;
    } else if (strcmp(stage, "F_SP128") == 0) {
        msg = 0x58F;
    } else if (strcmp(stage, "F_SP200") == 0) {
        msg = 0x579;
    } else if (strcmp(stage, "R_SP01") == 0) {
        msg = 0x57B;
    } else if (strcmp(stage, "R_SP107") == 0) {
        if (layerNo != 13) {
            msg = 0x592;
        } else if (roomNo == 1) {
            msg = 0x58C;
        } else {
            msg = 0x370;
        }
    } else if (strcmp(stage, "R_SP108") == 0) {
        msg = 0x580;
    } else if (strcmp(stage, "R_SP109") == 0) {
        msg = 0x581;
    } else if (strcmp(stage, "R_SP110") == 0) {
        msg = 0x582;
    } else if (strcmp(stage, "R_SP116") == 0) {
        msg = 0x58C;
    } else if (strcmp(stage, "R_SP127") == 0) {
        msg = 0x585;
    } else if (strcmp(stage, "R_SP128") == 0) {
        msg = 0x58F;
    } else if (strcmp(stage, "R_SP160") == 0 || strcmp(stage, "R_SP161") == 0) {
        msg = 0x58C;
    } else if (strcmp(stage, "R_SP209") == 0) {
        msg = 0x581;
    } else if (strcmp(stage, "R_SP301") == 0) {
        msg = 0x58E;
    }

    dMsgString_c string;
    string.getString(msg, (J2DTextBox*)mFileInfo.Scr->search(MULTI_CHAR('location')), NULL, NULL,
                     NULL, 0);
}

// HD: new
void dFile_info_c::setStampNum(dSv_save_c* i_savedata) {
    int num = 0;
    for (int i = 0; i < 50; i++) {
        if (i_savedata->getStamp().isStamp(i)) {
            num++;
        }
    }
    mStampNum = num;
    mStampFlags = i_savedata->getStamp().mFlags;
}

// HD: new
void dFile_info_c::setHeroMark(dSv_save_c* i_savedata) {
    J2DPane* mark = mFileInfo.Scr->search(MULTI_CHAR('t_w_01'));
    J2DPane* text = mFileInfo.Scr->search('w_hm');
    if (i_savedata->getPlayer().getPlayerInfo().getHeroMode()) {
        mark->show();
        text->show();
    } else {
        mark->hide();
        text->hide();
    }
}

void dFile_info_c::modeWait() {}

void dFile_info_c::modeMove() {}

void dFile_info_c::_draw() {
    dComIfGd_set2DOpa(&mFileInfo);
}

void dDlst_FileInfo_c::draw() {
    Mtx m;
    J2DGrafContext* graf_ctx = dComIfGp_getCurrentGrafPort();

    if (mBasePane != NULL) {
        // fake match?
        MtxP glb_mtx = (MtxP)&mBasePane->getGlbMtx()[0][0];

        MTXScale(m, mBasePane->getWidth() / field_0x10->getWidth(),
                 mBasePane->getHeight() / field_0x10->getHeight(), 1.0f);
        MTXConcat(glb_mtx, m, glb_mtx);
        Scr->search(MULTI_CHAR('Nm_02'))->setMtx(glb_mtx);
    }

    Scr->draw(0.0f, 0.0f, graf_ctx);
}
