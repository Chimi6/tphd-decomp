#ifndef D_D_HD_MAP_H
#define D_D_HD_MAP_H

#include "SSystem/SComponent/c_xyz.h"
#include "d/d_cursor_mng.h"
#include "m_Do/m_Do_graphic.h"

class CSTControl;
class J2DPicture;
class J2DTextBox;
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
    enum {
        LEVEL_MAX = 10,
        SPOT_MAX = 37,
    };

    struct spot_c {
        /* 0x0 */ char mStageName[8];
        /* 0x8 */ u8 mRoomNo;  // 0xFF: every room of the stage
        /* 0x9 */ u8 field_0x9;
        /* 0xA */ u16 mNameNo;
    };

    dGamepad_Fmap_c(dCsr_mng_c::csr_c* i_csr);
    virtual ~dGamepad_Fmap_c();

    void close();
    void open();
    void move(bool i_isShown);
    void draw(bool i_isFrame);
    bool isOpen() const { return mpMap != NULL; }

    void readFieldData();
    void create();
    void moveText();
    int getSpotNo(const char* i_stage, int i_roomNo);

    /* 0x000 */ JKRExpHeap* mpHeap;
    /* 0x004 */ dMsgString_c* mpString;
    /* 0x008 */ dMap_c* mpMap;
    /* 0x00C */ J2DScreen* mpBaseScreen;
    /* 0x010 */ J2DScreen* mpMapScreen;
    /* 0x014 */ J2DPane* mpMapPane;
    /* 0x018 */ J2DPicture* mpMapPicture;
    /* 0x01C */ J2DTextBox* mpLevelText;
    /* 0x020 */ J2DTextBox* mpSpotText;
    /* 0x024 */ mDoGph_gInf_c::csr_c* mpAnmCsr;
    /* 0x028 */ dCsr_mng_c::csr_c* mpCsr;
    /* 0x02C */ dCsr_mng_c::bloObj_c* mpTouchObj;
    // what the texts show now
    /* 0x030 */ u8 mLevel;
    /* 0x031 */ char mStageName[8];
    /* 0x039 */ u8 mRoomNo;
    /* 0x03A */ u8 mPoeFound;
    /* 0x03B */ u8 mPoeAll;
    // moving the map with the finger
    /* 0x03C */ bool mIsDrag;
    /* 0x040 */ f32 mDragX;
    /* 0x044 */ f32 mDragY;
    /* 0x048 */ bool mIsCenterMoved;
    /* 0x04C */ cXyz mPlayerPos;  // where the player was when the map was moved
    /* 0x058 */ cXyz mCenter;
    /* 0x064 */ f32 mCenterRate;  // 0: the player is in the middle, 1: mCenter is
    /* 0x068 */ u16 mWorldNameNo;
    /* 0x06A */ u16 mLevelNameNo[LEVEL_MAX];
    /* 0x07E */ spot_c mSpot[SPOT_MAX];
};

#endif /* D_D_HD_MAP_H */
