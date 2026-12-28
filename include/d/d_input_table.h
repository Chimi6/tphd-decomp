#ifndef D_D_INPUT_TABLE_H
#define D_D_INPUT_TABLE_H

#include "d/d_input_action.h"

namespace SRInput {
struct Button;
struct Axis;
}  // namespace SRInput

// HD: the file that says what the actions are made of. Buttons and sticks go through a chain of small calculations
// (dInputValue_c) and comparisons (dInputTrigger_c) that may use each other's results, the actions take the last ones.
// In the file the pointers are numbers: the place in the texts at the end of the file, or the index of an entry, -1 for
// none. resolve() replaces them. All names here are ours.

// what a calculation reads
struct dInputOperand_c {
    enum Kind {
        // of a button
        HOLD_TIME_e,     // seconds since it was pressed, 0 while it is not held
        UP_TIME_e,       // seconds since it was let go, 0 while it is held
        PRESS_TIME_e,    // seconds since it was last pressed
        RELEASE_TIME_e,  // seconds since it was last let go
        HOLD_e,          // 1 or 0
        NOT_HOLD_e,
        TRIG_e,
        RELEASE_e,
        REPEAT_e,  // held, but not just pressed
        // of a number
        NUMBER_e,
        NEG_NUMBER_e,
        ABS_NUMBER_e,
        CONSTANT_e,  // is in the operand itself
        // of a stick
        VECTOR_e,
        NEG_VECTOR_e,
        ABS_VECTOR_e,
        CONSTANT_VECTOR_e,
        X_e,
        Y_e,
        Z_e,
        NEG_X_e,
        NEG_Y_e,
        NEG_Z_e,
        ABS_X_e,
        ABS_Y_e,
        ABS_Z_e,
        LENGTH_3D_e,
        LENGTH_2D_e,
        SQUARE_LENGTH_3D_e,
        SQUARE_LENGTH_2D_e,

        KIND_MASK_e = 0x7F,
        LAYOUT_e = 0x80,  // another operand for each layout
    };

    f32 calc(u8 i_kind) const;
    f32 get(u8 i_kind) const;
    void get(u8 i_kind, f32* o_x, f32* o_y) const;
    void get(u8 i_kind, f32* o_x, f32* o_y, f32* o_z) const;
    bool resolve(dInputTable_c* i_table, u8 i_kind);

    /* 0x0 */ union {
        f32 mNumber;
        dInputButton_c* mButton;
        f32* mValue;
        dInputOperand_c* mLayouts;
    };
};

// a calculation with up to three operands a, b, c
struct dInputValue_c {
    enum Operation {
        DELTA_e,     // a - b, b becomes a: how far a moved in this frame
        VELOCITY_e,  // the same for one second
        NEGATE_e,
        MUL_e,
        ADD_e,
        MUL_ADD_e,  // a * b + c
        SUB_e,
        DIV_e,
        CUT_e,                // a, but 0 below b
        CUT_ROUND_e,          // the same with an ellipse as the border
        DEAD_ZONE_e,          // 0 below b, from there on evenly up to 1
        SNAP_e,               // a stick that is held nearly along an axis is held exactly along it
        DEAD_ZONE_ROUND_e,    // DEAD_ZONE_e with an ellipse as the border
        POWER_e,              // a to the power of b, with the sign or the direction of a
        SELECT_e,             // a ? b : c
        CROSS_e,
        DOT_e,
        LENGTH_e,
        SPHERE_e,  // from a place on a disc to the one on the ball above it
        COMBINE_2D_e,
        COMBINE_3D_e,
    };

    bool resolve(dInputTable_c* i_table);
    void update(f32 i_time);
    void update1D(u8 i_operation, f32 i_time);
    void update2D(u8 i_operation, f32 i_time);
    void update3D(u8 i_operation, f32 i_time);

    int getDimension() const { return mOperation >> 6; }

    /* 0x00 */ union {
        f32 mNumber;
        f32* mVector;
    };
    /* 0x04 */ dInputOperand_c mA;
    /* 0x08 */ dInputOperand_c mB;
    /* 0x0C */ dInputOperand_c mC;
    /* 0x10 */ u8 mKindA;
    /* 0x11 */ u8 mKindB;
    /* 0x12 */ u8 mKindC;
    /* 0x13 */ u8 mOperation;  // the upper two bits: how many numbers the result has
};  // Size: 0x14

// a comparison, its result is used like a button
struct dInputTrigger_c : public dInputButton_c {
    enum Operation {
        GREATER_e,
        GREATER_EQUAL_e,
        LESS_e,
        LESS_EQUAL_e,
        AND_e,
        OR_e,
        SAME_e,         // both on or both off
        AND_UNTIL_e,    // on when both are on, off when both are off
        AND_KEEP_A_e,   // on when both are on, off when a is off
    };

    bool resolve(dInputTable_c* i_table);
    void update();

    u8 getKindA() const { return field_0x9; }
    u8 getKindB() const { return field_0xa; }
    u8 getOperation() const { return field_0xb; }

    /* 0x0C */ dInputOperand_c mA;
    /* 0x10 */ dInputOperand_c mB;
};  // Size: 0x14

// a factor that the options change
struct dInputFactor_c : public dInputScale_c {
    enum { VECTOR_e = 0x80000000 };  // of mName, in the file only

    bool resolve(dInputTable_c* i_table);

    /* 0x4 */ const char* mName;
};

struct dInputContext_c {
    enum {
        EXCLUSIVE_e = 0x1,  // the contexts below it do not work
    };

    bool isExclusive() const { return (mFlags & EXCLUSIVE_e) != 0; }

    void setActive() {
        int num = mActionNum;
        dInputState_c** actions = mActions;
        for (int i = 0; i < num; i++) {
            actions[i]->field_0xa |= dInputState_c::ACTIVE_e;
        }
    }

    bool resolve(dInputTable_c* i_table);

    /* 0x00 */ const char* mName;
    /* 0x04 */ dInputValue_c** mValues;
    /* 0x08 */ int mValueNum;
    /* 0x0C */ dInputTrigger_c** mTriggers;
    /* 0x10 */ int mTriggerNum;
    /* 0x14 */ dInputState_c** mActions;
    /* 0x18 */ int mActionNum;
    /* 0x1C */ u8 mFlags;
};  // Size: 0x20

struct dInputTable_c;
void dInputTable_toVector(f32** io_vector, const dInputTable_c* i_table);

// the head of the file, the lists follow in the order of the members
struct dInputTable_c {
    enum {
        VERSION_e = 0x10,
        RESOLVED_e = 0x12EAD000,
    };

    bool resolve();
    bool findValue(f32** io_value);
    bool findButton(dInputButton_c** io_button);
    bool findCalculation(dInputValue_c** io_value);
    bool findTrigger(dInputTrigger_c** io_trigger);
    bool findAction(dInputState_c** io_action);

    // the texts and vectors behind the last list
    char* getData() const { return (char*)&mContexts[mContextNum]; }

    // from the place in the data
    template <class T>
    void toPointer(T** io_pointer) const {
        s32 offset = (s32)*io_pointer;
        *io_pointer = offset != -1 ? (T*)(getData() + offset) : NULL;
    }

    /* 0x00 */ u32 mVersion;
    /* 0x04 */ int mLayoutNum;
    /* 0x08 */ f32** mNumbers;  // the first ones are the numbers themselves, the others vectors in the data
    /* 0x0C */ int mNumberNum;
    /* 0x10 */ int mVectorStart;
    /* 0x14 */ SRInput::Axis* mAxes;
    /* 0x18 */ int mAxisNum;
    /* 0x1C */ dInputFactor_c* mFactors;
    /* 0x20 */ int mFactorNum;
    /* 0x24 */ dInputValue_c* mValues;
    /* 0x28 */ int mValueNum;
    /* 0x2C */ SRInput::Button* mButtons;
    /* 0x30 */ int mButtonNum;
    /* 0x34 */ dInputSet_c* mSets;
    /* 0x38 */ int mSetNum;
    /* 0x3C */ dInputTrigger_c* mTriggers;
    /* 0x40 */ int mTriggerNum;
    /* 0x44 */ dInputState_c* mActions;
    /* 0x48 */ int mActionNum;
    /* 0x4C */ dInputContext_c* mContexts;
    /* 0x50 */ int mContextNum;
};  // Size: 0x54

// what an entry with the index -1 reads
extern dInputButton_c g_inputNullButton;
extern f32 g_inputNullNumber;
extern f32* g_inputNullVector;

extern const f32 dHd_zeroValue[3];

#endif /* D_D_INPUT_TABLE_H */
