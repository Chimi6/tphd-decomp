#ifndef D_HD_LOS_H
#define D_HD_LOS_H

#include "SSystem/SComponent/c_sxyz.h"
#include "SSystem/SComponent/c_xyz.h"

// HD: the rooms of the Cave of Shadows and how they follow each other, from los.bin.

struct dHdLos_room_c {
    /* 0x00 */ int mRoomNo;
    /* 0x04 */ int mNextRoomNo;
    /* 0x08 */ int mPrevRoomNo;
    /* 0x0C */ int mFloor;
    /* 0x10 */ cXyz mStartPos;
    /* 0x1C */ int mStartAngleY;
};

struct dHdLos_table_c {
    /* 0x00 */ int mNum;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ dHdLos_room_c mRooms[1];
};

extern int g_hdLosActive;  // the Cave of Shadows is being played

void dHdLos_load(const char* i_path);
int dHdLos_getNextRoomNo(int i_roomNo);
int dHdLos_getPrevRoomNo(int i_roomNo);
int dHdLos_getFloor(int i_roomNo);
BOOL dHdLos_getStart(int i_roomNo, cXyz* o_pos, csXyz* o_angle);
int dHdLos_getRoomNo(int i_floor);

#endif /* D_HD_LOS_H */
