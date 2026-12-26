#ifndef D_MENU_D_MENU_DMAP_MAP_H
#define D_MENU_D_MENU_DMAP_MAP_H

#include "d/d_menu_dmap.h"
#include "d/d_map_gx.h"
#include <cmath>

class dMenu_DmapMap_c {
public:
    virtual ~dMenu_DmapMap_c() {}
    void _create(u16, u16, u16, u16, void*, bool);
    void _delete();
    void setTexture(u16, u16, u16, u16);
    void setPos(int, int, f32, f32, f32, bool, f32, bool);

    const renderingDmap_c* getRendPointer(int i_no) const { return &mRend[i_no]; }
    ResTIMG* getResTIMGPointer(int i_no) const { return mResTIMG[i_no]; }

    /* 0x00 */ renderingDmap_c mRend[2];
    /* 0xD0 */ ResTIMG* mResTIMG[2];
    /* 0xD8 */ u8* mMapImage_p[2];
    /* 0xE0 */ int field_0x84;
    /* 0xE4 */ u8 field_0xe4;
    /* 0xE5 */ bool mIsFreeMove;  // HD: the center goes where it is put, without the limits
};

class dMenu_StageMapCtrl_c : public dMenu_DmapMap_c {
public:
    dMenu_StageMapCtrl_c() {
        field_0x8c = NULL;
        field_0x90 = 0.0f;
        field_0x94 = 0.0f;
        field_0x98 = 0.0f;
        field_0x9c = 0.0f;
        field_0xa0 = 0.0f;
        field_0xa4 = 0.0f;
        field_0xa8 = 0.0f;
        field_0xac = 0.0f;
        field_0xb0 = 0.0f;
        field_0xb4 = 0.0f;
        field_0xb8 = 0.0f;
        field_0xbc = 0.0f;
        field_0xc0 = 0.0f;
        field_0xc4 = 0.0f;
        field_0xc8 = 0.0f;
        field_0xcc = 0.0f;
        field_0xd0 = 0.0f;
        field_0xd4 = 0.0f;
        field_0xd8 = 0.0f;
        field_0xe4 = 0;
        field_0xe6 = 0;
        field_0xe7 = 0;
        field_0xe8 = 0;
        field_0xe9 = 0;
        field_0xea = 0;
        field_0xeb = 0;
        field_0xec = 0;
        field_0xed = 0;
        field_0xee = 0;
        field_0xef = 0;
        field_0xf0 = 0;
        field_0xf1 = 0;
        field_0xf2 = 0;
        field_0xf3 = 0;
        field_0xf4 = 0;
        field_0xf5 = 0;
        field_0xf6 = 0;
        field_0xf7 = 0;
        field_0xf8 = false;
        field_0xf9 = false;
    }

    virtual ~dMenu_StageMapCtrl_c() {}
    virtual bool isEnableZoomMove() const = 0;
    virtual void calcZoomCenter(f32*, f32*) = 0;
    virtual void getInitWholeMapScale(f32*, f32, f32, f32, f32) = 0;
    virtual void getInitDispCenter(f32*, f32*) = 0;
    virtual void getZoomMinMaxCheck(f32*, f32*, f32*, f32*, bool*, bool*) = 0;
    virtual f32 getZoomCmPerPixel() = 0;
    void draw() {}

    f32 getMapBlendPer() const;
    f32 getPixelStageSizeX() const;
    f32 getPixelStageSizeZ() const;
    f32 getPixelCenterX() const;
    f32 getPixelCenterZ() const;
    void initGetTreasureList(u8, s8);
    bool getTreasureList(f32*, f32*, s8*, u8*, s8*);
    void cnvPosTo2Dpos(f32, f32, f32*, f32*) const;
    void getPlayerDrawInfo(f32*, f32*, s16*) const;
    s8 getRestartDrawInfo(f32*, f32*, s16*) const;
    void setPlusNowStayFloorNo(s8, u8);
    void moveFloor();
    void wait_init_proc();
    void wait_proc();
    void zoomIn_init_proc();
    void initZoomIn(u8);
    void initZoomIn(u8, f32, f32);
    void initZoomInCenterHold(u8);
    void zoomCalcSet(f32);
    void zoomIn_proc();
    void initZoomOut(u8);
    void initZoomWait(f32, f32);
    void zoomWait_init_proc();
    void zoomWait_proc();
    void zoomOut_init_proc();
    void zoomOut_proc();
    void move();
    s8 getPlayerStayFloorNo() const;
    void _create(u16, u16, u16, u16, void*, bool);
    void _create(u16, u16, u16, u16, s8, void*, bool);
    void _delete();
    bool isEnableZoomIn();
    bool isEnableZoomOut();
    void setPlusZoomCenterX(f32);
    void setPlusZoomCenterZ(f32);

    u8 getDisableZoomMoveFlgX() const { return field_0xf8; }
    u8 getDisableZoomMoveFlgZ() const { return field_0xf9; }

    s8 getNowStayFloorNo() const { return field_0xe7; }
    s8 getTopFloorNo() const { return field_0xed; }
    s8 getBottomFloorNo() const { return field_0xee; }
    s8 getDispFloorNo() const { return field_0xeb; }
    s8 getDispFloor2No() const { return field_0xec; }

    f32 getDispCenterX() const { return field_0x9c; }
    f32 getDispCenterZ() const { return field_0xa0; }

    f32 getStageMapSizeX() const { return dMpath_c::getSizeX(); }
    f32 getStageMapSizeZ() const { return dMpath_c::getSizeZ(); }

    f32 getZoomCenterMaxX() { return field_0xcc; }
    f32 getZoomCenterMinX() { return field_0xc8; }
    f32 getZoomCenterMaxZ() { return field_0xd4; }
    f32 getZoomCenterMinZ() { return field_0xd0; }

    f32 getPixelPerCm() const { return 1.0f / field_0xbc; }

    f32 makeStayFloorBlendPer(int param_0, f32 param_1) {
        return param_0 + param_1;
    }

    int getFloorNo(f32 param_0) const {
        return std::ceil(param_0);
    }

    f32 getBlendPer(f32 param_0) const {
        return std::fmod(param_0, 1.0f);
    }

    bool isEndZoomIn() const { return field_0xf5 == 2; }
    bool isEndZoomOut() const { return field_0xf5 == 0; }

    ResTIMG* getResTIMGPointer(int i_no) const { return dMenu_DmapMap_c::getResTIMGPointer(i_no); }

    static f32 m_zoomCenterMinX;
    static f32 m_zoomCenterMaxX;
    static f32 m_zoomCenterMinZ;
    static f32 m_zoomCenterMaxZ;

    /* 0xEC */ dTres_c::typeGroupData_c* field_0x8c;
    /* 0xF0 */ f32 field_0x90;
    /* 0xF4 */ f32 field_0x94;
    /* 0xF8 */ f32 field_0x98;
    /* 0xFC */ f32 field_0x9c;
    /* 0x100 */ f32 field_0xa0;
    /* 0x104 */ f32 field_0xa4;
    /* 0x108 */ f32 field_0xa8;
    /* 0x10C */ f32 field_0xac;
    /* 0x110 */ f32 field_0xb0;
    /* 0x114 */ f32 field_0xb4;
    /* 0x118 */ f32 field_0xb8;
    /* 0x11C */ f32 field_0xbc;
    /* 0x120 */ f32 field_0xc0;
    /* 0x124 */ f32 field_0xc4;
    /* 0x128 */ f32 field_0xc8;
    /* 0x12C */ f32 field_0xcc;
    /* 0x130 */ f32 field_0xd0;
    /* 0x134 */ f32 field_0xd4;
    /* 0x138 */ f32 field_0xd8;
    /* 0x13C */ f32 field_0xdc;
    /* 0x140 */ f32 field_0xe0;
    /* 0x144 */ u16 field_0xe4;
    /* 0x146 */ s8 field_0xe6;
    /* 0x147 */ s8 field_0xe7;
    /* 0x148 */ s8 field_0xe8;
    /* 0x149 */ u8 field_0xe9;
    /* 0x14A */ s8 field_0xea;
    /* 0x14B */ s8 field_0xeb;
    /* 0x14C */ s8 field_0xec;
    /* 0x14D */ s8 field_0xed;
    /* 0x14E */ s8 field_0xee;
    /* 0x14F */ u8 field_0xef;
    /* 0x150 */ u8 field_0xf0;
    /* 0x151 */ u8 field_0xf1;
    /* 0x152 */ u8 field_0xf2;
    /* 0x153 */ u8 field_0xf3;
    /* 0x154 */ s8 field_0xf4;
    /* 0x155 */ u8 field_0xf5;
    /* 0x156 */ u8 field_0xf6;
    /* 0x157 */ s8 field_0xf7;
    /* 0x158 */ bool field_0xf8;
    /* 0x159 */ bool field_0xf9;
};

class dMenu_DmapMapCtrl_c : public dMenu_StageMapCtrl_c {
public:
    virtual bool isEnableZoomMove() const;
    virtual void calcZoomCenter(f32*, f32*);
    virtual void getInitWholeMapScale(f32*, f32, f32, f32, f32);
    virtual void getInitDispCenter(f32*, f32*);
    virtual void getZoomMinMaxCheck(f32*, f32*, f32*, f32*, bool*, bool*);
    virtual f32 getZoomCmPerPixel();
    virtual void draw(bool);
};

#endif /* D_MENU_D_MENU_DMAP_MAP_H */
