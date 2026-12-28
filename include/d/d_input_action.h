#ifndef D_D_INPUT_ACTION_H
#define D_D_INPUT_ACTION_H

#include "SSystem/SComponent/c_xyz.h"

namespace SRInput {
class Controller;
}

// HD: buttons and sticks are read as named actions ("LockOn", "Camera"), not from the pad itself. Which button or
// stick an action means is written in a file (InputMap_game.binput), see d_input_table.h and docs/input.md.
// All names here are ours.

struct dInputStick_c {
    f32 x, y;
};

extern f32 g_inputTime;  // seconds since the start
extern int g_inputLayout;  // of the map that is worked out just now, see dInputMap_c::setLayout

// something that is on or off and knows since when
struct dInputButton_c {
    enum {
        HOLD_e = 0x1,
        TRIG_e = 0x2,
        RELEASE_e = 0x4,
        NEXT_e = 0x8,  // what HOLD_e becomes, a change is shown for one whole frame first
    };

    dInputButton_c() {
        mButton = 0;
        mPressTime = -10000.0f;
        mReleaseTime = -10000.0f;
    }

    // true if it was pressed or let go
    bool set(bool i_on) {
        if (i_on) {
            if (!(mButton & HOLD_e)) {
                mButton = (mButton | (HOLD_e | TRIG_e)) & ~RELEASE_e;
                mPressTime = g_inputTime;
                return true;
            }
        } else if (mButton & HOLD_e) {
            mReleaseTime = g_inputTime;
            mButton = (mButton | RELEASE_e) & ~(HOLD_e | TRIG_e);
            return true;
        }
        return false;
    }

    void clearChange() { mButton &= ~(TRIG_e | RELEASE_e); }
    bool isChanged() const { return (mButton & (TRIG_e | RELEASE_e)) != 0; }

    /* 0x0 */ f32 mReleaseTime;
    /* 0x4 */ f32 mPressTime;
    /* 0x8 */ u8 mButton;
    // what these are for depends on whose button it is
    /* 0x9 */ u8 field_0x9;
    /* 0xA */ u8 field_0xa;
    /* 0xB */ u8 field_0xb;
};  // Size: 0xC

struct dInputTable_c;
struct dInputContext_c;

// An action. field_0x9: how many numbers the stick has, 0 to 3. field_0xb: the layout it was last worked out for.
struct dInputState_c : public dInputButton_c {
    // the flags, field_0xa
    enum {
        ACTIVE_e = 0x1,          // its context is entered
        LAYOUT_BUTTON_e = 0x40,  // another button for each layout
        LAYOUT_VALUE_e = 0x80,   // another stick for each layout
    };

    dInputState_c();  // an action that does nothing

    bool checkHold() const { return (mButton & HOLD_e) != 0; }
    bool checkTrig() const { return (mButton & TRIG_e) != 0; }

    const dInputStick_c& getStick();

    // seconds since the button was let go
    f32 getReleaseTime() const { return checkHold() ? 0.0f : g_inputTime - mReleaseTime; }

    bool resolve(dInputTable_c* i_table);
    const f32* getValue() const;
    bool update();

    /* 0x0C */ const char* mName;
    /* 0x10 */ union {
        dInputButton_c* mSource;
        dInputButton_c** mSources;  // LAYOUT_BUTTON_e
    };
    /* 0x14 */ union {
        const f32* mValue;
        const f32** mValues;  // LAYOUT_VALUE_e
    };
    /* 0x18 */ dInputStick_c* mStick;  // where the stick was when the button was pressed, then when it was let go
};

extern dInputState_c g_inputNullState;  // for names that are not in the file

// a switch that the game itself turns on and off, the actions can depend on it ("FishingRod")
struct dInputSet_c : public dInputButton_c {
    void enable(bool i_enable);
    bool resolve(dInputTable_c* i_table);
    void update();

    /* 0xC */ const char* mName;
};

class dInputAction_c;
class dInputSetRef_c;
class dInputScaleRef_c;
struct dInputContextRef_c;
struct dInputContextNode_c;

class dInputMap_c {
public:
    dInputMap_c(int i_index);  // its place in g_inputMaps
    ~dInputMap_c();
    bool load(const char* i_path);
    bool setTable(dInputTable_c* i_table);
    void deleteTable();
    SRInput::Controller* setController(SRInput::Controller* i_controller);
    int getLayoutNum() const;
    void setLayout(int i_layout);  // of the buttons
    void find(dInputAction_c* o_action, const char* i_name);
    void findSet(dInputSetRef_c* o_set, const char* i_name);
    void read(f32 i_time);    // brings the actions one frame further
    void update(f32 i_time);  // works out the actions from the buttons and sticks

    // The contexts are a stack. The actions of the entered ones work, down to the first exclusive one.
    void findContext(dInputContextRef_c* o_context, const char* i_name);
    void enter(dInputContextRef_c* i_context);
    void leave(dInputContextRef_c* i_context);
    bool isActive(dInputContextRef_c* i_context);
    void updateActive();
    dInputContextNode_c** findNode(dInputContext_c* i_context);

    /* 0x00 */ dInputContextNode_c* mTop;
    /* 0x04 */ SRInput::Controller* mController;
    /* 0x08 */ dInputTable_c* mTable;
    /* 0x0C */ s16 mIndex;
    /* 0x0E */ s16 mLayout;
    /* 0x10 */ u32 mVersion;  // changes when the table is loaded again
};

extern dInputMap_c* g_inputMaps[8];
void dInputMap_updateAll(f32 i_time);  // reads the controllers of all maps

// a group of actions that belongs to one part of the game ("InGame", "Hawkeye")
struct dInputContextRef_c {
    dInputContextRef_c() {}
    dInputContextRef_c(const char* i_name) {
        mName = i_name;
        mMap = 0;
        g_inputMaps[0]->findContext(this, i_name);
    }
    dInputContext_c* get() {
        dInputMap_c* map = g_inputMaps[mMap];
        if (map->mVersion != (u32)mVersion) {
            map->findContext(this, mName);
        }
        return mContext;
    }

    /* 0x0 */ dInputContext_c* mContext;
    /* 0x4 */ const char* mName;
    /* 0x8 */ s16 mMap;
    /* 0xA */ s16 mVersion;
};

struct dInputContextNode_c {
    /* 0x0 */ dInputContextNode_c* mNext;
    /* 0x4 */ dInputContextRef_c mRef;
};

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

// how strongly an action answers: one number, or one for each axis (-1 turns it around)
struct dInputScale_c {
    /* 0x00 */ union {
        f32 mValue;
        dInputStick_c* mAxis;
    };
};

class dInputScaleRef_c;
void dInputMap_findScale(dInputMap_c* i_map, dInputScaleRef_c* o_scale, const char* i_name);

class dInputScaleRef_c {
public:
    dInputScaleRef_c(const char* i_name) {
        mName = i_name;
        mMap = 0;
        dInputMap_findScale(g_inputMaps[0], this, i_name);
    }

    dInputScale_c* get() {
        dInputMap_c* map = g_inputMaps[mMap];
        if (map->mVersion != (u32)mVersion) {
            dInputMap_findScale(map, this, mName);
        }
        return mScale;
    }

    /* 0x0 */ dInputScale_c* mScale;
    /* 0x4 */ const char* mName;
    /* 0x8 */ s16 mMap;
    /* 0xA */ s16 mVersion;
};

#endif /* D_D_INPUT_ACTION_H */
