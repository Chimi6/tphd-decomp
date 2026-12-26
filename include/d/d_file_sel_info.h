#ifndef D_FILE_D_FILE_SEL_INFO_H
#define D_FILE_D_FILE_SEL_INFO_H

#include "d/d_save.h"
#include "d/d_drawlist.h"

class dDlst_FileInfo_c : public dDlst_base_c {
public:
    dDlst_FileInfo_c() {}
    virtual void draw();
    virtual ~dDlst_FileInfo_c() {}

    /* 0x04 */ J2DScreen* Scr;
    /* 0x08 */ JUTFont* mFont;
    /* 0x0C */ J2DPane* mBasePane;
    /* 0x10 */ J2DPane* field_0x10;
};

class CPaneMgrAlpha;

class dFile_info_c {
public:
    // HD: new, what is drawn next to an opened slot
    enum {
        ITEM_WOOD_STICK_e = 0x1,
        ITEM_SWORD_e = 0x2,
        ITEM_MASTER_SWORD_e = 0x4,
        ITEM_SHIELD_e = 0x8,
        ITEM_WOOD_SHIELD_e = 0x10,
        ITEM_HYLIA_SHIELD_e = 0x20,
        ITEM_KOKIRI_e = 0x40,
        ITEM_ZORA_e = 0x80,
        ITEM_ARMOR_e = 0x100,
    };

    dFile_info_c(JKRArchive*, u8);
    void screenSet();
    int setSaveData(dSv_save_c*, int, u8);
    void setHeartCnt(dSv_save_c*);
    void setSaveDate(dSv_save_c*);
    void setPlayTime(dSv_save_c*);
    void setItem(int i_no, bool i_on);           // HD: new
    void setProgress(dSv_save_c* i_savedata);    // HD: new
    void setLocation(dSv_save_c* i_savedata);    // HD: new
    void setStampNum(dSv_save_c* i_savedata);    // HD: new
    void setHeroMark(dSv_save_c* i_savedata);    // HD: new
    void modeWait();
    void modeMove();
    void _draw();

    virtual ~dFile_info_c();

    void setBasePane(J2DPane* pane) { mFileInfo.mBasePane = pane; }
    CPaneMgrAlpha* getDatBase() { return mDatBase; }
    CPaneMgrAlpha* getNoDatBase() { return mNoDatBase; }
    void draw() { _draw(); }

    // HD: new, for an empty slot
    void clearProgress() {
        mSaveTime = 0;
        mItemFlags = 0;
        mCrystalNum = 0;
        mMirrorNum = 0;
        mStampNum = 0;
        mStampFlags = 0;
    }

    bool isItem(u16 i_flag) { return (mItemFlags & i_flag) != 0; }
    u8 getStampNum() { return mStampNum; }
    u8 getCrystalNum() { return mCrystalNum; }
    u8 getMirrorNum() { return mMirrorNum; }

    // HD: the time of the save, 0 for an empty slot
    OSTime getSaveTime() { return mSaveTime; }
    dSv_save_c* getSaveData() { return &mSave; }

    /* 0x00 */ OSTime mSaveTime;  // HD: new, 0 for an empty slot
    /* 0x08 */ JKRArchive* mArchive;
    /* 0x0C */ dDlst_FileInfo_c mFileInfo;
    /* 0x20 */ u8 field_0x1c[4];
    /* 0x24 */ u8 field_0x20;
    /* 0x25 */ u8 field_0x21;
    /* 0x26 */ u8 field_0x22;
    /* 0x28 */ CPaneMgrAlpha* mDatBase;
    /* 0x2C */ CPaneMgrAlpha* mNoDatBase;
    /* 0x30 */ char* mPlayerName;
    /* 0x34 */ char* mSaveDate;
    /* 0x38 */ char* mPlayTime;
    /* 0x3C */ char* mSaveStatus;
    /* 0x40 */ char* mLocation;  // HD: new
    /* 0x44 */ u16 mItemFlags;  // HD: new, ITEM_*_e
    /* 0x46 */ u8 mCrystalNum;  // HD: new
    /* 0x47 */ u8 mMirrorNum;  // HD: new
    /* 0x48 */ u8 mStampNum;  // HD: new
    /* 0x50 */ u64 mStampFlags;  // HD: new
    /* 0x58 */ dSv_save_c mSave;  // HD: new, a copy of the slot
};

typedef void (dFile_info_c::*warningFunc)(void);

#endif /* D_FILE_D_FILE_SEL_INFO_H */
