#ifndef MSG_SCRN_D_MSG_SCRN_ITEM_H
#define MSG_SCRN_D_MSG_SCRN_ITEM_H

#include <types.h>
#include "d/d_msg_scrn_base.h"

class dMsgScrnArrow_c;
class dMsgScrn3Select_c;
class dMsgScrnLight_c;

struct dMsgScrnItem_c : public dMsgScrnBase_c {
    dMsgScrnItem_c(u8, u8, JKRExpHeap*);
    ~dMsgScrnItem_c();
    void exec();
    void drawSelf();
    void arwAnimeInit();
    void arwAnimeMove();
    void dotAnimeInit();
    void dotAnimeMove();
    void setSelectString(char*, char*, char*);
    void setSelectRubyString(char*, char*, char*);
    bool isSelect();
    bool isPointSelect();
    bool isTouchSelect(int);
    void selectAnimeInit(u8, u8, f32, u8);
    bool selectAnimeMove(u8, u8, bool);
    bool selectAnimeEnd();
    void fukiScale(f32);
    void fukiTrans(f32, f32);
    void fukiAlpha(f32);
    void fukiPosCalc(u8);
    void setBtk0Animation(J2DAnmTextureSRTKey*);
    void setBpk0Animation(J2DAnmColor*);
    void setBpk1Animation(J2DAnmColor*);
    bool isOugiID();

    /* 0x0D0 */ J2DScreen* mpTxScreen;
    /* 0x0D4 */ J2DPicture* mpItemPane[3];
    /* 0x0E0 */ void* mpItemTex[3];
    /* 0x0EC */ ResTIMG* field_0x0e0[3];
    /* 0x0F8 */ dMsgScrnArrow_c* mpArrow_c;
    /* 0x0FC */ dMsgScrn3Select_c* mpSelect_c;
    /* 0x100 */ dMsgScrnLight_c* mpLight_c;
    /* 0x104 */ u8 field_0xf8[0x108 - 0xf8];
    /* 0x114 */ CPaneMgr* mpArw_c;
    /* 0x118 */ CPaneMgr* mpMg_c[2];
    /* 0x120 */ u32 field_0x114;
    /* 0x124 */ J2DAnmTextureSRTKey* field_0x118[1];
    /* 0x128 */ u32 field_0x11c;
    /* 0x12C */ u8 field_0x120[0x12c - 0x120];
    /* 0x138 */ J2DAnmColorKey* field_0x12c[2];
    /* 0x140 */ u32 field_0x134;
    /* 0x144 */ JKRExpHeap* field_0x138;
    /* 0x148 */ f32 field_0x13c;
    /* 0x14C */ f32 field_0x140[1];
    /* 0x148 */ u8 field_0x144[0x154 - 0x144];
    /* 0x160 */ f32 field_0x154[2];
    /* 0x168 */ f32 field_0x15c;
    /* 0x16C */ f32 field_0x160;
    /* 0x170 */ f32 field_0x164;
    /* 0x174 */ f32 field_0x168;
    /* 0x178 */ f32 field_0x16c;
    /* 0x17C */ f32 field_0x170;
    /* 0x180 */ f32 field_0x174;
    /* 0x184 */ f32 field_0x178;
    /* 0x188 */ f32 field_0x17c;
    /* 0x18C */ f32 field_0x180;
    /* 0x190 */ f32 field_0x184;
    /* 0x194 */ f32 field_0x188[3];
    /* 0x1A0 */ f32 field_0x194;
    /* 0x1A4 */ int mItemIndex;
    /* 0x1A8 */ u8 field_0x19c;
    /* 0x1A9 */ bool field_0x19d;
    /* 0x1AA */ bool field_0x19e;
    /* 0x1AB */ u8 field_0x19f;
};

#endif /* MSG_SCRN_D_MSG_SCRN_ITEM_H */
