#ifndef D_D_HD_MAP_H
#define D_D_HD_MAP_H

#include "SSystem/SComponent/c_xyz.h"
#include "d/d_cursor_mng.h"

class CSTControl;
class JKRArchive;
class JKRExpHeap;
class STControl;
class dMap_c;
class dMenu_DmapMapCtrl_c;
class dMsgString_c;
class mDoDvdThd_mountArchive_c;

// HD: the maps on the GamePad while the game is played. The class names are the original's, the members ours.

class dGamepad_DmapBg_c;

// the map of a dungeon
class dGamepad_Dmap_c {
public:
    dGamepad_Dmap_c(dCsr_mng_c::csr_c* i_csr);
    virtual ~dGamepad_Dmap_c();

    void close();
    void open();
    void move(bool i_isShown);
    void draw();
    dCsr_mng_c::obj_c* getFloorObj();
    dCsr_mng_c::obj_c* getMapObj();
    bool isOpen() const { return mpMapCtrl != NULL; }

    /* 0x000 */ dMenu_DmapMapCtrl_c* mpMapCtrl;
    /* 0x004 */ dGamepad_DmapBg_c* mpDrawBg;
    /* 0x008 */ u8 field_0x8[0x144 - 0x8];
};

// the map of the field
class dGamepad_Fmap_c {
public:
    dGamepad_Fmap_c(dCsr_mng_c::csr_c* i_csr);
    virtual ~dGamepad_Fmap_c();

    void close();
    void open();
    void move(bool i_isShown);
    void draw(bool i_isFrame);
    bool isOpen() const { return mpMap != NULL; }

    /* 0x000 */ JKRExpHeap* mpHeap;
    /* 0x004 */ dMsgString_c* mpString;
    /* 0x008 */ dMap_c* mpMap;
    /* 0x00C */ J2DScreen* mpBaseScreen;
    /* 0x010 */ J2DScreen* mpMapScreen;
    /* 0x014 */ J2DPane* field_0x14;
    /* 0x018 */ J2DPane* field_0x18;
    /* 0x01C */ u8 field_0x1c[0x28 - 0x1c];
    /* 0x028 */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x02C */ dCsr_mng_c::bloObj_c* mpTouchObj;
    /* 0x030 */ u8 field_0x30[0x23c - 0x30];
};

#endif /* D_D_HD_MAP_H */
