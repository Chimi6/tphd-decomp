#ifndef D_D_HD_PAGE_H
#define D_D_HD_PAGE_H

#include "JSystem/JUtility/TColor.h"
#include "d/d_cursor_mng.h"

// HD: the parts the letter page is built from. All names here are ours.

class CPaneMgr;
class J2DPicture;
class J2DScreen;
class J2DTextBox;
class JKRArchive;
class dMsgString_c;
class dSelect_cursor_c;

class dHdPagePart_c {
public:
    virtual ~dHdPagePart_c() {}
    virtual void move() {}
    virtual void draw() {}
};

// a dark picture behind the page
class dHdPageBg_c : public dHdPagePart_c {
public:
    dHdPageBg_c();
    virtual ~dHdPageBg_c();
    virtual void draw();

    /* 0x04 */ J2DPicture* mpPicture;
};

// a layout with texts
class dHdPageScreen_c : public dHdPagePart_c {
public:
    dHdPageScreen_c(JKRArchive* i_archive, const char* i_name, u64 i_parentTag,
                    dMsgString_c* i_string);
    virtual ~dHdPageScreen_c();
    virtual void draw();
    void setText(u32 i_stringID, u64 i_tag, bool i_rubyFont);
    void setVisible(u64 i_tag, bool i_visible);
    void setAlpha(u64 i_tag, u8 i_alpha);
    J2DScreen* getScreen() { return mpScreen; }

    /* 0x04 */ J2DScreen* mpScreen;
    /* 0x08 */ CPaneMgr* mpParent;
    /* 0x0C */ dMsgString_c* mpString;
};

// the A and B buttons
class dHdPageButtons_c : public dHdPageScreen_c {
public:
    dHdPageButtons_c(JKRArchive* i_archive, const char* i_name, u64 i_parentTag,
                     dMsgString_c* i_string);
    virtual ~dHdPageButtons_c();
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
class dHdPageItem_c {
public:
    void setRead(int i_read);
    int getValue() { return mValue; }

    /* 0x00 */ u8 field_0x0[0x34];
    /* 0x34 */ int mValue;
};

// a list with a cursor
class dHdPageList_c : public dHdPageScreen_c {
public:
    dHdPageList_c(JKRArchive* i_archive, const char* i_name, u64 i_parentTag,
                  dMsgString_c* i_string);
    virtual ~dHdPageList_c();
    virtual void draw();
    void add(u32 i_title, u32 i_name, int i_value);
    int select(int i_index);
    int getTouchIndex();
    int getNum() { return mNum; }
    dHdPageItem_c* getItem(int i_index) { return mpItem[i_index]; }

    /* 0x10 */ dSelect_cursor_c* mpDrawCursor;
    /* 0x14 */ dCsr_mng_c::bloObj_c* mpBloObj;
    /* 0x18 */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x1C */ u8 field_0x1c[4];
    /* 0x20 */ int mItemMax;
    /* 0x24 */ int mNum;
    /* 0x28 */ dHdPageItem_c* mpItem[26];
    /* 0x90 */ u8 field_0x90[0xb0 - 0x90];
    /* 0xB0 */ int mTop;
};

#endif /* D_D_HD_PAGE_H */
