#ifndef D_D_S_LOAD_H
#define D_D_S_LOAD_H

#include "f_op/f_op_camera_mng.h"
#include "f_op/f_op_scene.h"

class dScnLoad_camera_c : public camera_class {
public:
    dScnLoad_camera_c() { field_0x22f = 84; }
    virtual ~dScnLoad_camera_c() {}
};

// HD: the scene that takes over a save and opens the game 
class dScnLoad_c : public scene_class {
public:
    enum { SAVE_SIZE = 0xE00 };

    dScnLoad_c() {}
    ~dScnLoad_c();

    s32 create();
    s32 execute();
    s32 draw();
    void setView();
    void resetPlay();
    int loadDebugSave();
    void startGame();

private:
    /* 0x1C4 */ dScnLoad_camera_c mCamera;
    /* 0x404 */ u8 mStep;
    /* 0x405 */ u8 mWaitTimer;
};

void dScnName_openGame(u8 i_dataNo, bool i_isSaved);
void dScnLoad_openDebugSave(const char* i_save, const char* i_stage, s16 i_point, s8 i_roomNo,
                                s8 i_layer, u32 i_roomParam, u8 i_life, u8 i_maxLife);

#endif /* D_D_S_LOAD_H */
