#ifndef D_D_HD_BOOT_LOGO_H
#define D_D_HD_BOOT_LOGO_H

#include "types.h"

class JKRHeap;
class dDlst_2D_c;

// HD: the Nintendo logo, shown while the game starts, before there are scenes. It has a heap of its own.
class dHdBootLogo_c {
public:
    dHdBootLogo_c(void* i_buffer, JKRHeap* i_heap);
    ~dHdBootLogo_c();

    static void create();
    static void remove();

    void createPicture();
    void draw();
    void end();

    /* 0x00 */ void* mpBuffer;
    /* 0x04 */ JKRHeap* mpHeap;
    /* 0x08 */ dDlst_2D_c* mpPicture[4];
    /* 0x18 */ bool mIsEnd;  // fades out, then goes
};

extern dHdBootLogo_c* g_bootLogo;

#endif /* D_D_HD_BOOT_LOGO_H */
