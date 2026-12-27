#ifndef D_D_HD_2D_CAPTURE_H
#define D_D_HD_2D_CAPTURE_H

#include "d/d_drawlist.h"

// HD: takes a part of the drawn picture as a texture, in the middle of the 2D drawing
class dDlst_2DCapture_c : public dDlst_base_c {
public:
    virtual void draw();
    virtual ~dDlst_2DCapture_c();

private:
    /* 0x04 */ f32 mPosX;
    /* 0x08 */ f32 mPosY;
    /* 0x0C */ f32 mWidth;
    /* 0x10 */ f32 mHeight;
    /* 0x14 */ void* mpImage;
};  // Size: 0x18

#endif /* D_D_HD_2D_CAPTURE_H */
