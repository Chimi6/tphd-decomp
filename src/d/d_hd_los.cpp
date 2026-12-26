// HD: the table of the Cave of Shadows (los.bin). The game reads it once at the start and keeps it.

#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_los.h"
#include "m_Do/m_Do_hd_fs.h"

extern int g_hdLosActive;  // the Cave of Shadows is being played, it seems

static dHdLos_table_c* l_table;

int dHdLos_getNextRoomNo(int i_roomNo) {
    if (i_roomNo >= 0 && i_roomNo < l_table->mNum) {
        return l_table->mRooms[i_roomNo].mNextRoomNo;
    }
    return -1;
}

int dHdLos_getPrevRoomNo(int i_roomNo) {
    if (i_roomNo >= 0 && i_roomNo < l_table->mNum) {
        return l_table->mRooms[i_roomNo].mPrevRoomNo;
    }
    return -1;
}

int dHdLos_getFloor(int i_roomNo) {
    if (i_roomNo >= 0 && i_roomNo < l_table->mNum) {
        return l_table->mRooms[i_roomNo].mFloor;
    }
    return 0;
}

static void setTable(void* i_table) {
    l_table = (dHdLos_table_c*)i_table;
}

void dHdLos_load(const char* i_path) {
    FSClient client;
    FSCmdBlock block;
    void* table = NULL;

    FSAddClient(&client, FS_ERROR_FLAG_ALL);
    FSInitCmdBlock(&block);

    s32 handle;
    if (FSOpenFile(&client, &block, i_path, "r", &handle, FS_ERROR_FLAG_ALL) == 0) {
        FSStat stat;
        if (FSGetStatFile(&client, &block, handle, &stat, FS_ERROR_FLAG_ALL) == 0) {
            table = MEMAllocFromDefaultHeapEx(stat.mSize, 0x40);
            if (FSReadFile(&client, &block, table, 1, stat.mSize, handle, 0, FS_ERROR_FLAG_ALL) != stat.mSize) {
                MEMFreeToDefaultHeap(table);
                table = NULL;
            }
        }
        FSCloseFile(&client, &block, handle, FS_ERROR_FLAG_ALL);
    }
    FSDelClient(&client, FS_ERROR_FLAG_ALL);

    setTable(table);
}

BOOL dHdLos_getStart(int i_roomNo, cXyz* o_pos, csXyz* o_angle) {
    if (g_hdLosActive == 0) {
        o_pos->set(0.0f, 0.0f, 0.0f);
        o_angle->set(0, 0, 0);
        return FALSE;
    }

    dHdLos_room_c* room = &l_table->mRooms[i_roomNo];
    o_pos->set(room->mStartPos.x, room->mStartPos.y, room->mStartPos.z);
    o_angle->set(0, room->mStartAngleY, 0);
    return TRUE;
}

int dHdLos_getRoomNo(int i_floor) {
    for (int i = 0; i < l_table->mNum; i++) {
        if (l_table->mRooms[i].mFloor == i_floor) {
            return l_table->mRooms[i].mRoomNo;
        }
    }
    return -1;
}
