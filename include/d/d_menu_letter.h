#ifndef D_MENU_D_MENU_LETTER_H
#define D_MENU_D_MENU_LETTER_H

#include "d/d_drawlist.h"

struct CSTControl;
class J2DTextBox;
class STControl;
class dMenuElement_Background;
class dMenuElement_ButtonHelp;
class dMenuElement_VerticalMenu;
class dMenuElement_Screen;
class dMsgString_c;
class mDoDvdThd_mountArchive_c;

// HD: written anew, the list and the letter are on one page
class dMenu_Letter_c : public dDlst_base_c {
public:
    enum {
        ARROW_NONE = -1,
        ARROW_UP,
        ARROW_DOWN,
    };

    dMenu_Letter_c(JKRExpHeap*, STControl*, CSTControl*);
    void _create();
    void _move();
    void _draw();
    void init();
    int _open();
    int _close();
    void wait_init();
    void wait_move();
    void updateReadMark();
    void setLetter(int i_index, int i_page);

    virtual void draw() { _draw(); }
    virtual ~dMenu_Letter_c();

    u8 getStatus() { return mStatus; }
    bool isSync() { return mpMount == NULL || mpMount->sync(); }

private:
    /* 0x04 */ u8 mStatus;
    /* 0x05 */ u8 mProcess;
    /* 0x08 */ JKRExpHeap* mpHeap;
    /* 0x0C */ JKRArchive* mpArchive;
    /* 0x10 */ STControl* mpStick;
    /* 0x14 */ mDoDvdThd_mountArchive_c* mpMount;
    /* 0x18 */ dMenuElement_Background* mpBg;
    /* 0x1C */ dMenuElement_Screen* mpBaseScreen;
    /* 0x20 */ dMenuElement_VerticalMenu* mpMenuScreen;
    /* 0x24 */ dMenuElement_Screen* mpTitleScreen;
    /* 0x28 */ dMenuElement_ButtonHelp* mpIconScreen;
    /* 0x2C */ dMenuElement_VerticalMenu* mpList;  // the same as mpMenuScreen
    /* 0x30 */ dMsgString_c* mpString;
    /* 0x34 */ J2DTextBox* mpText;
    /* 0x38 */ J2DTextBox* mpRubyText;
    /* 0x3C */ int mTextID;
    /* 0x40 */ int mTextPage;
    /* 0x44 */ int mLineMax;
    /* 0x48 */ int mIndex;
    /* 0x4C */ int mLetterNum;
    /* 0x50 */ int mPage;
    /* 0x54 */ int mPageMax;
    /* 0x58 */ int field_0x58;
    /* 0x5C */ int mTouchArrow;
};  // Size: 0x60

#endif /* D_MENU_D_MENU_LETTER_H */
