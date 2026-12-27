#ifndef D_D_INPUT_ACTION_H
#define D_D_INPUT_ACTION_H

#include "SSystem/SComponent/c_xyz.h"

namespace SRInput {
class Controller;
}

// HD: buttons and sticks are read as named actions ("LockOn", "Camera"), not from the pad itself.
// All names here are ours.

struct dInputStick_c {
    f32 x, y;
};

extern f32 g_inputTime;  // seconds since the start

struct dInputState_c {
    enum {
        HOLD_e = 0x1,
        TRIG_e = 0x2,
    };

    bool checkHold() const { return (mButton & HOLD_e) != 0; }
    bool checkTrig() const { return (mButton & TRIG_e) != 0; }

    const dInputStick_c& getStick();

    // seconds since the button was let go
    f32 getReleaseTime() const { return checkHold() ? 0.0f : g_inputTime - mReleaseTime; }

    /* 0x00 */ f32 mReleaseTime;
    /* 0x04 */ f32 mPressTime;
    /* 0x08 */ u8 mButton;
    /* 0x09 */ u8 field_0x9;
    /* 0x0A */ u8 field_0xa;
    /* 0x0B */ u8 field_0xb;
    /* 0x0C */ u8 field_0xc[8];
    /* 0x14 */ void* field_0x14;
    /* 0x18 */ dInputStick_c* mStick;
};

// a group of actions that is switched on and off as a whole
struct dInputSet_c {
    void enable(bool i_enable);
};

class dInputAction_c;
class dInputSetRef_c;

class dInputMap_c {
public:
    dInputMap_c(int i_index);  // its place in g_inputMaps
    ~dInputMap_c();
    void load(const char* i_path);
    void setController(SRInput::Controller* i_controller);
    void setLayout(int i_layout);  // of the buttons
    void find(dInputAction_c* o_action, const char* i_name);
    void findSet(dInputSetRef_c* o_set, const char* i_name);
    void update(f32 i_time);  // works out the actions from the buttons and sticks

    /* 0x00 */ u8 field_0x0[8];
    /* 0x08 */ void* mTable;
    /* 0x0C */ u8 field_0xc[4];
    /* 0x10 */ u32 mVersion;  // changes when the table is loaded again
};

extern dInputMap_c* g_inputMaps[];
void dInputMap_updateAll(f32 i_time);  // reads the controllers of all maps

class dInputAction_c {
public:
    dInputAction_c() : mState(NULL), mName(NULL), mMap(-1), mVersion(-1) {}

    dInputAction_c(const char* i_name) {
        mName = i_name;
        mMap = 0;
        g_inputMaps[0]->find(this, i_name);
    }

    dInputState_c* get() {
        dInputMap_c* map = g_inputMaps[mMap];
        if (map->mVersion != (u32)mVersion) {
            map->find(this, mName);
        }
        return mState;
    }

    /* 0x0 */ dInputState_c* mState;
    /* 0x4 */ const char* mName;
    /* 0x8 */ s16 mMap;
    /* 0xA */ s16 mVersion;
};

class dInputSetRef_c {
public:
    dInputSetRef_c() {}
    dInputSetRef_c(const char* i_name) {
        mName = i_name;
        mMap = 0;
        g_inputMaps[0]->findSet(this, i_name);
    }

    dInputSet_c* get() {
        dInputMap_c* map = g_inputMaps[mMap];
        if (map->mVersion != (u32)mVersion) {
            map->findSet(this, mName);
        }
        return mSet;
    }

    /* 0x0 */ dInputSet_c* mSet;
    /* 0x4 */ const char* mName;
    /* 0x8 */ s16 mMap;
    /* 0xA */ s16 mVersion;
};

#endif /* D_D_INPUT_ACTION_H */
