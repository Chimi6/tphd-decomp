#ifndef D_MENU_D_MENU_FMAP_MAP_H
#define D_MENU_D_MENU_FMAP_MAP_H

#include "SSystem/SComponent/c_counter.h"
#include <types.h>
#include <cstring>
#include "d/d_menu_fmap.h"
#include "d/d_map.h"
#include "d/d_map_path.h"
#include "d/d_map_path_fmap.h"

struct dMfm_prm_res_s {
    /* 0x000 */ dMpath_RGB5A3_palDt_s palette_data[27];
    /* 0x0D8 */ GXColor field_0xd8;
    /* 0x0DC */ GXColor field_0xdc;
    /* 0x0E0 */ GXColor field_0xe0;
    /* 0x0E4 */ GXColor field_0xe4;
    /* 0x0E8 */ GXColor field_0xe8[8];
    /* 0x108 */ GXColor field_0x108[8];
    /* 0x128 */ GXColor field_0x128[8];
    /* 0x148 */ GXColor field_0x148[8];
    /* 0x168 */ s16 field_0x168;
    /* 0x16A */ s16 field_0x16a;
    /* 0x16C */ u8 field_0x16c;
    /* 0x16D */ u8 field_0x16d;
};

struct dMfm_HIO_prm_res_src_s {
    /* 0x0 */ u8 mFlashDuration;

    static const dMfm_HIO_prm_res_src_s m_other;
};

struct dMfm_HIO_prm_res_dst_s {
    static const void* m_res;
};

class renderingFmap_c : public dRenderingFDAmap_c {
public:
    enum palette_e {
        /* 0x11 */ PALETTE_11 = 0x11,
        /* 0x12 */ PALETTE_12,
        /* 0x13 */ PALETTE_13,
        /* 0x14 */ PALETTE_14,
        /* 0x15 */ PALETTE_15,
        /* 0x16 */ PALETTE_16,
        /* 0x17 */ PALETTE_17,
        /* 0x18 */ PALETTE_18,
        /* 0x19 */ PALETTE_19,
        /* 0x1A */ PALETTE_1A,
    };

    renderingFmap_c() {
        mpWorldData = NULL;
        mpRegionData = NULL;
        mpStageData = NULL;
        mpRoomData = NULL;
        mpFmapData = NULL;
        mpStageArc = NULL;
        mStartStageNo = 0;
        mRegionIndex = 0;
        mStageNo = 0;
        mRoomNo = 0;
        mRegionNo = 0;
        mRoomIndex = 0;
        mStageOffsetX = 0.0f;
        mStageOffsetZ = 0.0f;
        mRegionOffsetX = 0.0f;
        mRegionOffsetZ = 0.0f;
        field_0xb8 = 0;
        mSaveTableNo = 0;
        mVisitedRoomSaveTableNo = 0;
        mDrawEnable = false;
    }

    void init(u8*, u16, u16, u16, u16);
    void entry(dMenu_Fmap_world_data_c*, int, f32, f32, f32, bool);
    bool isSwitchSpecialOff(int);
    bool isSwitch(group_class const*);
    void correctBorderIndex(int, int, u16*, int);
    int getPointStagePathInnerNo(dMenu_Fmap_region_data_c*, f32, f32, int, int*,
                                                int*);
    void preDrawPath();
    bool isDrawPath();
    bool isDrawRoom();
    void postDrawPath();
    void postRenderingMap();
    void roomSetteing();
    room_class* getFirstRoomPointer();
    void getFirstRegion();
    void getFirstStage();
    void getFirstRoom();
    bool getNextRoom();
    bool getNextStage();
    bool getNextRegion();
    room_class* getNextRoomPointer();

    ~renderingFmap_c() {}
    bool isRenderingFloor(int) { return true; }
    void beforeDrawPath() {}
    void afterDrawPath();
    int getNowDrawRegionNo() { return mRegionNo; }
    bool isDrawEnable() { return mDrawEnable; }

    /* 0x54 */ Mtx mViewMtx;
    /* 0x84 */ Vec mEye;
    /* 0x90 */ Vec mCenter;
    /* 0x9C */ Vec mUp;
    /* 0x78 */ dMenu_Fmap_world_data_c* mpWorldData;
    /* 0x7C */ dMenu_Fmap_region_data_c* mpRegionData;
    /* 0x80 */ dMenu_Fmap_stage_data_c* mpStageData;
    /* 0x84 */ dMenu_Fmap_room_data_c* mpRoomData;
    /* 0x88 */ dMenu_Fmap_data_c* mpFmapData;
    /* 0x8C */ dMenu_Fmap_stage_arc_data_c* mpStageArc;
    /* 0xC0 */ int mStartStageNo;
    /* 0xC4 */ int mRegionIndex;
    /* 0xC8 */ int mStageNo;
    /* 0xCC */ int mRoomNo;
    /* 0xD0 */ int mRegionNo;
    /* 0xD4 */ int mRoomIndex;
    /* 0xD8 */ f32 mStageOffsetX;
    /* 0xDC */ f32 mStageOffsetZ;
    /* 0xE0 */ f32 mRegionOffsetX;
    /* 0xE4 */ f32 mRegionOffsetZ;
    /* 0xE8 */ u8 field_0xb8;
    /* 0xE9 */ u8 mSaveTableNo;
    /* 0xEA */ u8 mVisitedRoomSaveTableNo;
    /* 0xEB */ bool mDrawEnable;
};

class dMfm_HIO_list_c : public dMpath_HIO_n::hioList_c {
public:
    virtual void copySrcToHio();
    virtual void copyHioToDst();
    virtual void copyBufToHio(const char*);
};

class dMfm_HIO_c : public dMpath_HIO_file_base_c {
public:
    dMfm_HIO_c();
    virtual ~dMfm_HIO_c() { mMySelfPointer = NULL; }
    virtual void listenPropertyEvent(const JORPropertyEvent*);
    virtual void genMessage(JORMContext*);
    virtual u32 addString(char* param_1, u32 param_2, u32 param_3) { return field_0xc.addString(param_1, param_2, param_3); }
    virtual u32 addData(char* param_1, u32 param_2, u32 param_3) {
        UNUSED(param_2);
        UNUSED(param_3);
        memcpy(param_1, dMfm_HIO_prm_res_dst_s::m_res, 366);
        return 366;
    }
    virtual void copyReadBufToData(const char* param_1, s32 param_2) {
        UNUSED(param_2);
        field_0xc.copyBufToHio(param_1);
    }
    virtual u32 addStringBinary(char* param_1, u32 param_2, u32 param_3) { return field_0xc.addStringBinary(param_1, param_2, param_3); }

    /* 0x04 */ u8 field_0x4[0x8 - 0x4];
    /* 0x08 */ dMenu_FmapMap_c* field_0x8;
    /* 0x0C */ dMfm_HIO_list_c field_0xc;
    /* 0x18 */ u8 field_0x18;

    static dMfm_HIO_c* mMySelfPointer;
    static dMpath_HIO_n::list_s l_list;
};

class dMenu_FmapMap_c : public renderingFmap_c {
public:
    void setFmapPaletteColor(palette_e, GXColor const&);
    void setFmapPaletteColor(palette_e, u8, u8, u8, u8);
    bool isFlashRoomNoCheck(int) const;
    void setPointColor(f32);
    dMenu_FmapMap_c();
    ~dMenu_FmapMap_c();
    void _create(u16, u16, u16, u16, void*);
    void _delete();
    void draw();
    void rendering(line_class const*);
    void rendering(poly_class const* i_poly) { dDrawPath_c::rendering(i_poly); }
    void rendering(room_class const* i_room) { dDrawPath_c::rendering(i_room); }
    int getLineWidth(int);
    bool isDrawType(int);
    void setFlashOn(int, int, u8*, int);
    int getColorType();
    const GXColor* getBackColor() const;
    void setTexture(u16, u16, u16, u16);
    void setRendering(dMenu_Fmap_world_data_c*, int, f32, f32, f32, f32, bool);

    f32 getRateWithFrameCount(int param_0) {
        return (f32)(g_Counter.mCounter0 % param_0) / (f32)param_0;
    }

    bool isDrawEnable() {
        // probably a fakematch
        bool ret = true;
        ret &= renderingFmap_c::isDrawEnable();
        return ret;
    }

    void setFlashOff() {
        mLastFlash = mFlash;
        mFlash = false;
    }

    int getPointStagePathInnerNo(dMenu_Fmap_region_data_c* i_regionData, f32 i_offsetX,
                                 f32 i_offsetY, int i_stageNo, int* o_stageNo, int* o_roomNo) {
        return renderingFmap_c::getPointStagePathInnerNo(i_regionData, i_offsetX, i_offsetY,
                                                         i_stageNo, o_stageNo, o_roomNo);
    }

    ResTIMG* getResTIMGPointer() { return mResTIMG; }
#if DEBUG
    dMenu_Fmap_world_data_c* getWorldData() { return mpWorldData; }
#endif
    /* 0x0EC */ ResTIMG* mResTIMG;
    /* 0x0F0 */ u8* mMapImage_p;
    /* 0x0F4 */ dMfm_prm_res_s* m_res;
    /* 0x0F8 */ dMpath_RGB5A3_palDt_s* m_palette;
    /* 0x0FC */ int field_0xcc;
#if DEBUG
    dMenu_Fmap_world_data_c* mpWorldData;
#endif
    /* 0x100 */ f32 mZoomRate;
    /* 0x104 */ bool mFlash;
    /* 0x105 */ bool mLastFlash;
    /* 0x108 */ int mStageCursor;
    /* 0x10C */ int mLastStageCursor;
    /* 0x110 */ u8 mRegionCursor;
    /* 0x111 */ u8 mFlashTimer;
    /* 0x114 */ u8* mp_roomList;
    /* 0x118 */ int m_roomListNumber;

    static dMenu_FmapMap_c* mMySelfPointer;
};  // Size: 0x11C

#endif /* D_MENU_D_MENU_FMAP_MAP_H */
