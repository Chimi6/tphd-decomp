#ifndef D_FILE_D_FILE_SEL_AMIIBO_H
#define D_FILE_D_FILE_SEL_AMIIBO_H

#include "d/d_drawlist.h"

class CPaneMgrAlpha;
class J2DPane;
class J2DScreen;
class JKRArchive;
class JUTFont;

// HD: what a figure (amiibo) remembers
struct dFigureData_c {
    /* 0x00 */ u8 field_0x0[0x11];
    /* 0x11 */ s8 mLevel;
    /* 0x12 */ s8 mLife;     // in quarters of a heart
    /* 0x13 */ s8 mMaxLife;  // five for each heart
};

class dDlst_FileAmiibo_c : public dDlst_base_c {
public:
    virtual void draw();
    virtual ~dDlst_FileAmiibo_c() {}

    /* 0x04 */ J2DScreen* Scr;
    /* 0x08 */ JUTFont* mFont;
    /* 0x0C */ J2DPane* mBasePane;
    /* 0x10 */ J2DPane* mDatPane;
};

// HD: the window with the hearts and the level of a figure
class dFile_amiibo_c {
public:
    dFile_amiibo_c(JKRArchive*);
    void screenSet();
    bool setNum(dFigureData_c* i_data, bool i_isForce);
    void draw();

    // the names of these are ours
    void setHeart(int i_life, int i_maxLife);
    void setLevel(int i_level);
    bool moveLife(int i_life, int i_maxLife, bool i_isForce);
    void setLifeDiff(int i_diff);
    void setNewRecord(bool i_isNew);
    void showHomeMark(bool i_isShow);

    void setBasePane(J2DPane* i_pane) { mDraw.mBasePane = i_pane; }

    /* 0x00 */ u8 field_0x0;
    /* 0x08 */ OSTime field_0x8;
    /* 0x10 */ JKRArchive* mpArchive;
    /* 0x14 */ dDlst_FileAmiibo_c mDraw;
    /* 0x28 */ u8 field_0x28[4];
    /* 0x2C */ u8 field_0x2c;
    /* 0x2D */ u8 field_0x2d;
    /* 0x2E */ bool mIsForce;
    /* 0x30 */ CPaneMgrAlpha* mDatBase;
    /* 0x34 */ char* mLevelText;
    /* 0x38 */ char* mLifeText;
    /* 0x3C */ char* mSignText;
    /* 0x40 */ char* mNewText;
    /* 0x44 */ int mLife;
    /* 0x48 */ int mMaxLife;
    /* 0x4C */ int mLevel;
    /* 0x50 */ virtual ~dFile_amiibo_c();
};

#endif
