#ifndef MSG_SCRN_D_MSG_SCRN_BASE_H
#define MSG_SCRN_D_MSG_SCRN_BASE_H

#include "JSystem/J2DGraph/J2DTextBox.h"
#include "d/d_drawlist.h"

class COutFont_c;
class CPaneMgr;
struct CharInfo_c;

// HD: an entry of a new interface manager, found by name. Every message screen has one.
struct dHdUiHandle_c {
    dHdUiHandle_c() : mpEntry(NULL), mpName(NULL), field_0x08(-1), field_0x0a(-1) {}
    dHdUiHandle_c(const char* i_name);

    /* 0x00 */ void* mpEntry;
    /* 0x04 */ const char* mpName;
    /* 0x08 */ s16 field_0x08;
    /* 0x0A */ s16 field_0x0a;
};

class dHdUiMgr_c {
public:
    void find(dHdUiHandle_c*, const char*);
    void regist(dHdUiHandle_c*);
    void release(dHdUiHandle_c*);
};

extern dHdUiMgr_c* g_dHdUiMgr;

inline dHdUiHandle_c::dHdUiHandle_c(const char* i_name) {
    mpName = i_name;
    field_0x08 = 0;
    g_dHdUiMgr->find(this, i_name);
}

class dMsgScrnBase_c : public dDlst_base_c {
public:
    dMsgScrnBase_c(const char*);
    void init();
    void drawOutFont(f32, f32, f32);
    void setString(char*, char*);
    void setRubyString(char*);
    bool isTalkNow();

    virtual void draw();
    virtual ~dMsgScrnBase_c();
    virtual void exec() {}
    virtual void multiDraw();
    virtual void drawSelf();
    virtual void setSelectString(char*, char*, char*) {}
    virtual void setSelectRubyString(char*, char*, char*) {}
    virtual void arwAnimeInit() {}
    virtual void arwAnimeMove() {}
    virtual void dotAnimeInit() {}
    virtual void dotAnimeMove() {}
    virtual bool isSelect() { return true; }
    // HD: a choice can be picked with the GamePad
    virtual bool isPointSelect() { return false; }
    virtual bool isTouchSelect(int) { return false; }
    virtual void selectAnimeInit(u8, u8, f32, u8) {}
    virtual bool selectAnimeMove(u8, u8, bool) { return true; }
    virtual bool selectAnimeEnd() { return true; }
    virtual void fukiScale(f32);
    virtual void fukiTrans(f32, f32);
    virtual void fukiAlpha(f32);
    virtual void fontAlpha(f32);
    virtual void fukiPosCalc(u8) {}

    f32 getSelTextBoxPosX(int idx) { return mSelTextBoxPosX[idx]; }
    f32 getSelTextBoxPosY(int idx) { return mSelTextBoxPosY[idx]; }
    f32 getTextBoxPosX() { return mTextBoxPosX; }
    f32 getTextBoxPosY() { return mTextBoxPosY; }
    f32 getTextBoxScaleX() { return mTextBoxScaleX; }
    f32 getTextBoxScaleY() { return mTextBoxScaleY; }
    f32 getTextBoxPosOffsetY() { return mTextBoxPosOffsetY; }
    f32 getFontSizeX() { return mFontSize.mSizeX; }
    f32 getFontSizeY() { return mFontSize.mSizeY; }
    f32 getRubySize() { return mRubySize; }
    f32 getTBoxWidth() { return mTBoxWidth; }
    f32 getTBoxHeight() { return mTBoxHeight; }
    f32 getLineSpace() { return mLineSpace; }
    f32 getCharSpace() { return mCharSpace; }
    f32 getRubyCharSpace() { return mRubyCharSpace; }
    f32 getSelFontSize() { return mSelFontSize; }
    f32 getSelRubySize() { return mSelRubySize; }
    f32 getSelTBoxWidth() { return mSelTBoxWidth; }
    f32 getSelCharSpace() { return mSelCharSpace; }
    f32 getSelRubyCharSpace() { return mSelRubyCharSpace; }
    CharInfo_c* getCharInfoPtr() { return mCharInfoPtr; }
    void setCharAlphaRate(f32 rate) { mCharAlphaRate = rate; }
    void setTextBoxPosOffsetY(f32 offset) { mTextBoxPosOffsetY = offset; }
    void setMsgID(u16 msgID) { mMsgID = msgID; }
    void setOutFont(COutFont_c* font) { mpOutFont = font; }

    /* 0x04 */ dHdUiHandle_c mUiHandle;
    /* 0x10 */ J2DScreen* mpScreen;
    /* 0x14 */ CPaneMgr* mpPmP_c;
    /* 0x18 */ CPaneMgr* mpTm_c[7];
    /* 0x34 */ CPaneMgr* mpTmr_c[7];
    /* 0x50 */ COutFont_c* mpOutFont;
    /* 0x54 */ dDlst_base_c* field_0x48;
    /* 0x58 */ u32 field_0x4c;
    /* 0x5C */ CharInfo_c* mCharInfoPtr;
    /* 0x60 */ JUTFont* field_0x54;
    /* 0x64 */ J2DTextBox::TFontSize mFontSize;
    /* 0x6C */ f32 mRubySize;
    /* 0x70 */ f32 mTextBoxPosX;
    /* 0x74 */ f32 mTextBoxPosY;
    /* 0x78 */ f32 mTextBoxScaleX;
    /* 0x7C */ f32 mTextBoxScaleY;
    /* 0x80 */ f32 mTBoxWidth;
    /* 0x84 */ f32 mTBoxHeight;
    /* 0x88 */ f32 mLineSpace;
    /* 0x8C */ f32 mCharSpace;
    /* 0x90 */ f32 mRubyCharSpace;
    /* 0x94 */ f32 mSelFontSize;
    /* 0x98 */ f32 mSelRubySize;
    /* 0x9C */ f32 mSelTextBoxPosX[3];
    /* 0xA8 */ f32 mSelTextBoxPosY[3];
    /* 0xB4 */ f32 mSelTBoxWidth;
    /* 0xB8 */ f32 mSelCharSpace;
    /* 0xBC */ f32 mSelRubyCharSpace;
    /* 0xC0 */ f32 mTextBoxPosOffsetY;
    /* 0xC4 */ f32 field_0xb8;
    /* 0xC8 */ f32 mCharAlphaRate;
    /* 0xCC */ u16 mMsgID;
};

#endif /* MSG_SCRN_D_MSG_SCRN_BASE_H */
