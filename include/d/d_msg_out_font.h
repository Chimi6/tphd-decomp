#ifndef D_MSG_D_MSG_OUT_FONT_H
#define D_MSG_D_MSG_OUT_FONT_H

#include <types.h>

class J2DPicture;
class J2DTextBox;

enum {
    // HD: 8 more icons (the last two are the NFC and amiibo marks) and 5 more slots
    OUTFONT_ICON_MAX_e = 78,
    OUTFONT_SET_MAX_e = 40,
    OUTFONT_NONE_e = 0x4F,
};

class COutFontSet_c {
public:
    COutFontSet_c();
    void initialize();
    void drawFont(J2DTextBox*, u8, f32, f32, f32, f32, u32, u8);

    virtual ~COutFontSet_c();

    u8 getType() { return mType; }
    u32 getColor() { return mColor; }
    f32 getPosX() { return mPosX; }
    f32 getPosY() { return mPosY; }
    f32 getSizeX() { return mSizeX; }
    f32 getSizeY() { return mSizeY; }
    u8 getAlpha() { return mAlpha; }
    J2DTextBox* getTextBoxPtr() { return mpTextBoxPtr; }
    void setTextBoxPtr(J2DTextBox* p_textBox) { mpTextBoxPtr = p_textBox; }
    void resetType() { mType = OUTFONT_NONE_e; }

private:
    /* 0x00 */ J2DTextBox* mpTextBoxPtr;
    /* 0x04 */ f32 mPosX;
    /* 0x08 */ f32 mPosY;
    /* 0x0C */ f32 mSizeX;
    /* 0x10 */ f32 mSizeY;
    /* 0x14 */ u32 mColor;
    /* 0x18 */ u8 mAlpha;
    /* 0x19 */ u8 mType;
    /* 0x1C vtable */
};

class COutFont_c {
public:
    COutFont_c(u8);
    void initialize();
    void setBlendAnime(J2DPicture*, s16);
    const char* getBtiName(int);

    virtual ~COutFont_c();
    virtual void setPane(J2DPicture*);
    virtual void createPane();
    virtual void draw(J2DTextBox*, f32, f32, f32);
    virtual void reset(J2DTextBox*);
    virtual void drawFont(J2DTextBox*, u8, f32, f32, f32, f32, u32, u8);
    virtual void setAlphaRatio(f32);

    void setRupeeColor(u8 color) { mRupeeColor = color; }
    J2DPicture* getPane(int i_no) { return mpPane[i_no]; }

private:
    /* 0x000 */ COutFontSet_c* mpOfs[OUTFONT_SET_MAX_e];
    /* 0x0A0 */ J2DPicture* mpPane[OUTFONT_ICON_MAX_e];
    /* 0x1D8 */ f32 mAlphaRatio;
    /* 0x1DC */ f32 field_0x1dc;
    /* 0x1E0 */ f32 field_0x1e0;
    /* 0x1E4 */ s16 field_0x1e4[OUTFONT_ICON_MAX_e];
    /* 0x280 */ bool field_0x280;
    /* 0x281 */ u8 mRupeeColor;
    /* 0x282 */ u8 field_0x282;
    /* 0x284 vtable */
};

#endif /* D_MSG_D_MSG_OUT_FONT_H */
