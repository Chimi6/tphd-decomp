#ifndef MSG_SCRN_D_MSG_SCRN_BOOK_H
#define MSG_SCRN_D_MSG_SCRN_BOOK_H

#include "d/d_msg_scrn_base.h"

class CPaneMgr;
class J2DAnmColor;
class J2DAnmTextureSRTKey;
class J2DAnmTransform;
class J2DScreen;
class JKRExpHeap;
class dMsgScrnArrow_c;

class dMsgScrnBook_c : public dMsgScrnBase_c {
public:
    dMsgScrnBook_c(JKRExpHeap* i_heap);

    virtual ~dMsgScrnBook_c();
    virtual void exec();
    virtual void draw();
    virtual void arwAnimeInit();
    virtual void arwAnimeMove();
    virtual void dotAnimeInit();
    virtual void dotAnimeMove();
    virtual void fukiScale(f32 i_rate);
    virtual void fukiTrans(f32, f32);
    virtual void fukiAlpha(f32 i_rate);

    /* 0x0D0 */ J2DScreen* mpSpotScreen;
    /* 0x0D4 */ dMsgScrnArrow_c* mpArrow_c;
    /* 0x0D8 */ CPaneMgr* mpArrowPos_c;
    /* 0x0DC */ CPaneMgr* mpBack_c;
    /* 0x0E0 */ CPaneMgr* mpWhite_c;
    /* 0x0E4 */ CPaneMgr* mpSpotParent_c;
    /* 0x0E8 */ CPaneMgr* mpSpot_c[2];
    /* 0x0F0 */ J2DAnmTransform* mpBookBck;
    /* 0x0F4 */ J2DAnmTransform* mpSpotBck;
    /* 0x0F8 */ J2DAnmTextureSRTKey* mpBookBtk;
    /* 0x0FC */ J2DAnmColor* mpBookBpk;
    /* 0x100 */ JKRExpHeap* mpHeap;
    /* 0x104 */ f32 mBookBtkFrame;
    /* 0x108 */ f32 mBookBpkFrame;
    /* 0x10C */ f32 mSpotBckFrame;
    /* 0x110 */ bool mIsBpkSet;
};  // Size: 0x114

#endif /* MSG_SCRN_D_MSG_SCRN_BOOK_H */
