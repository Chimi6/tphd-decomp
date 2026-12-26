#ifndef D_D_HD_PAGE_H
#define D_D_HD_PAGE_H

#include "JSystem/JUtility/TColor.h"
#include "d/d_com_inf_game.h"
#include "d/d_cursor_mng.h"

// HD: the parts the letter page is built from. The class names are the game's, the others are ours.

class CPaneMgr;
class J2DPicture;
class J2DScreen;
class J2DTextBox;
class JKRArchive;
class dMsgString_c;
class dSelect_cursor_c;

class dMenuElement_Base {
public:
    virtual ~dMenuElement_Base() {}
    virtual void move() {}
    virtual void draw() {}
};

// a dark picture behind the page
class dMenuElement_Background : public dMenuElement_Base {
public:
    dMenuElement_Background();
    virtual ~dMenuElement_Background();
    virtual void draw();

    /* 0x04 */ J2DPicture* mpPicture;
};

// a layout with texts
class dMenuElement_Screen : public dMenuElement_Base {
public:
    dMenuElement_Screen(JKRArchive* i_archive, const char* i_name, u64 i_parentTag,
                    dMsgString_c* i_string);
    virtual ~dMenuElement_Screen();
    virtual void draw();
    void setText(u32 i_stringID, u64 i_tag, bool i_rubyFont);
    u8 setTextPage(u32 i_stringID, u64 i_tag, u8 i_page, bool i_rubyFont);
    void setVisible(u64 i_tag, bool i_visible);
    void setAlpha(u64 i_tag, u8 i_alpha);
    J2DScreen* getScreen() { return mpScreen; }

    /* 0x04 */ J2DScreen* mpScreen;
    /* 0x08 */ CPaneMgr* mpParent;
    /* 0x0C */ dMsgString_c* mpString;
};

// the A and B buttons
class dMenuElement_ButtonHelp : public dMenuElement_Screen {
public:
    dMenuElement_ButtonHelp(JKRArchive* i_archive, const char* i_name, u64 i_parentTag,
                     dMsgString_c* i_string);
    virtual ~dMenuElement_ButtonHelp();
    void setAButtonString(u32 i_stringID);
    void setBButtonString(u32 i_stringID);

    /* 0x10 */ J2DTextBox* mpAButtonString[2];
    /* 0x18 */ J2DTextBox* mpBButtonString[2];
    /* 0x20 */ J2DPicture* mpAButtonPicture;
    /* 0x24 */ J2DPicture* mpBButtonPicture;
    /* 0x28 */ CPaneMgr* mpButtonAB[2];
    /* 0x30 */ CPaneMgr* mpButtonText[2];
};

// a line of the list
class dMenuElement_VerticalMenuItem {
public:
    dMenuElement_VerticalMenuItem(int i_index, J2DScreen* i_screen, dMsgString_c* i_string);
    virtual ~dMenuElement_VerticalMenuItem();
    void setRead(int i_read);
    void set(u32 i_title, u32 i_name, int i_value);
    CPaneMgr* getPaneMgr() { return mpPaneMgr; }
    J2DPane* getPane() { return mpPane; }
    J2DPane* getTouchPane() { return mpTouchPane; }
    int getValue() { return mValue; }

    /* 0x00 */ J2DScreen* mpScreen;
    /* 0x04 */ dMsgString_c* mpString;
    /* 0x08 */ CPaneMgr* mpPaneMgr;
    /* 0x0C */ J2DPane* mpPane;
    /* 0x10 */ J2DPane* mpTouchPane;
    /* 0x14 */ J2DTextBox* mpTitle;
    /* 0x18 */ J2DTextBox* mpName;
    /* 0x1C */ J2DPicture* mpFrame;
    /* 0x20 */ J2DPicture* mpSelectFrame;
    /* 0x24 */ J2DPicture* mpNewIcon;
    /* 0x28 */ J2DPicture* mpReadIcon;
    /* 0x2C */ JUtility::TColor mTitleColor[2];
    /* 0x34 */ int mValue;
};

// a layout with a cursor
class dMenuElement_Cursur : public dMenuElement_Screen {
public:
    dMenuElement_Cursur(JKRArchive* i_archive, const char* i_name, u64 i_parentTag,
                        dMsgString_c* i_string);
    virtual ~dMenuElement_Cursur();
    virtual void draw();
    void setCursorPos(const Vec& i_pos, J2DPane* i_pane);

    /* 0x10 */ dSelect_cursor_c* mpDrawCursor;
    /* 0x14 */ dCsr_mng_c::bloObj_c* mpBloObj;
    /* 0x18 */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x1C */ dComIfG_inf_c::baseCsr_c* mpBaseCsr;
};

// a list with a cursor
class dMenuElement_VerticalMenu : public dMenuElement_Cursur {
public:
    enum {
        ITEM_MAX_e = 26,
        LINE_NUM_e = 7,
    };

    dMenuElement_VerticalMenu(JKRArchive* i_archive, const char* i_name, u64 i_parentTag,
                              dMsgString_c* i_string);
    virtual ~dMenuElement_VerticalMenu();
    virtual void draw();
    void add(u32 i_title, u32 i_name, int i_value);
    int select(int i_index);
    int getTouchIndex();
    int getNum() { return mNum; }
    dMenuElement_VerticalMenuItem* getItem(int i_index) { return mpItem[i_index]; }

    /* 0x20 */ int mItemMax;
    /* 0x24 */ int mNum;
    /* 0x28 */ dMenuElement_VerticalMenuItem* mpItem[ITEM_MAX_e];
    /* 0x90 */ J2DPane* mpItemRoot;
    /* 0x94 */ f32 mItemRootPosX;
    /* 0x98 */ f32 mItemRootPosY;
    /* 0x9C */ J2DPane* mpSlider;
    /* 0xA0 */ J2DPane* mpSliderBase;
    /* 0xA4 */ J2DPane* mpSliderKnob;
    /* 0xA8 */ f32 mSliderKnobPosX;
    /* 0xAC */ f32 mSliderKnobPosY;
    /* 0xB0 */ int mTop;
};

#endif /* D_D_HD_PAGE_H */
