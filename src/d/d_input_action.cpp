#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_input_table.h"

// HD: this file is new. An action: a button, a stick or both, under a name.

const f32 dHd_zeroValue[3] = {0.0f, 0.0f, 0.0f};

dInputState_c g_inputNullState;

dInputState_c::dInputState_c() {
    mName = "NULL";
    mSource = &g_inputNullButton;
    field_0x9 = 3;
    mValue = dHd_zeroValue;
}

// from indices to pointers
bool dInputState_c::resolve(dInputTable_c* i_table) {
    i_table->toPointer(&mName);

    bool isOk = true;
    if (field_0xa & LAYOUT_BUTTON_e) {
        i_table->toPointer(&mSources);
        for (int i = 0; i < i_table->mLayoutNum; i++) {
            isOk = i_table->findButton(&mSources[i]) && isOk;
        }
    } else {
        isOk = i_table->findButton(&mSource);
    }

    if (field_0xa & LAYOUT_VALUE_e) {
        i_table->toPointer(&mValues);
        for (int i = 0; i < i_table->mLayoutNum; i++) {
            f32* value = (f32*)mValues[i];
            isOk = i_table->findValue(&value) && isOk;
            if (!isOk || value == &g_inputNullNumber || field_0x9 == 0) {
                mValues[i] = dHd_zeroValue;
            } else if (field_0x9 == 1) {
                mValues[i] = value;
            } else {
                mValues[i] = *(f32**)value;
            }
        }
    } else {
        f32* value = (f32*)mValue;
        isOk = i_table->findValue(&value) && isOk;
        if (!isOk || field_0x9 == 0) {
            mValue = dHd_zeroValue;
        } else if (field_0x9 == 1) {
            mValue = value;
        } else {
            mValue = *(f32**)value;
        }
    }

    i_table->toPointer(&mStick);
    return isOk;
}

const f32* dInputState_c::getValue() const {
    if (field_0xa & LAYOUT_VALUE_e) {
        return mValues[field_0xb];
    }
    return mValue;
}

// where the stick is, or where it was if the button was pressed or let go in this frame
const dInputStick_c& dInputState_c::getStick() {
    if (field_0xa & ACTIVE_e) {
        if (mStick != NULL) {
            if (mButton & TRIG_e) {
                return *mStick;
            }
            if (mButton & RELEASE_e) {
                return *(const dInputStick_c*)((const f32*)mStick + field_0x9);
            }
        }
        return *(const dInputStick_c*)getValue();
    }
    return *(const dInputStick_c*)dHd_zeroValue;
}

bool dInputState_c::update() {
    dInputButton_c* source = (field_0xa & LAYOUT_BUTTON_e) ? mSources[g_inputLayout] : mSource;
    u8 button = mButton;
    bool wasOn = (button & NEXT_e) != 0;
    bool isOn = (source->mButton & HOLD_e) != 0;
    f32* stick = (f32*)mStick;
    field_0xb = g_inputLayout;

    if (stick != NULL) {
        int num = field_0x9;
        if (!wasOn) {
            if (isOn) {
                for (int i = 0; i < num; i++) {
                    stick[i] = getValue()[i];
                }
            }
        } else if (!isOn) {
            for (int i = 0; i < num; i++) {
                stick[num + i] = getValue()[i];
            }
        }
    }

    if (isOn) {
        button |= NEXT_e;
    } else {
        button &= ~NEXT_e;
    }
    mButton = button;

    // a controller gives several samples in a frame: the first change stays until the next frame
    if (isChanged()) {
        return false;
    }
    return set(isOn);
}
