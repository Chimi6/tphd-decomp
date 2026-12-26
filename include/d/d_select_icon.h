#ifndef D_D_SELECT_ICON_H
#define D_D_SELECT_ICON_H

#include "JSystem/J2DGraph/J2DScreen.h"
#include "d/d_drawlist.h"
#include "d/d_pane_class.h"

class J2DAnmColor;
class J2DAnmTransformKey;

class dSi_HIO_c {
public:
    virtual ~dSi_HIO_c() {}
    dSi_HIO_c();

    u8 field_0x0[4];
};

class dSelect_icon_c {
public:
    void draw();
    void create();
    void animation();
    void setAlpha(u8);
    void setPos(J2DPane*, f32, f32);
    virtual ~dSelect_icon_c();

    /* 0x00 */ int field_0x0;
    /* 0x04 */ J2DScreen* mpScreen;
    /* 0x08 */ CPaneMgr* mpPaneAll;
    /* 0x0C */ CPaneMgr* mpPaneSelect;
    /* 0x10 */ f32 mScaleX;
    /* 0x14 */ f32 mScaleY;
    /* 0x18 */ J2DAnmTransformKey* mpBck;
    /* 0x1C */ f32 mBckFrame;
    /* 0x20 */ J2DAnmColor* mpBpk;
    /* 0x24 */ f32 mBpkFrame;
    /* 0x28 */ f32 mAnmSpeed;
};

#endif /* D_D_SELECT_ICON_H */
