
#include "d/d_input_table.h"
#include "m_Do/m_Do_hd_controller.h"
#include <cmath>

// HD: this file is new. It makes pointers out of the indices in the file of the actions, and reads what they lead to.

static f32 l_nullVector[3];

dInputButton_c g_inputNullButton;
f32 g_inputNullNumber = 0.0f;
f32* g_inputNullVector = l_nullVector;

template <class T>
static T* findList(int i_num, u8*& io_place) {
    T* list = (T*)io_place;
    io_place += i_num * sizeof(T);
    return i_num > 0 ? list : NULL;
}

void dInputTable_toVector(f32** io_vector, const dInputTable_c* i_table) {
    i_table->toPointer(io_vector);
}

bool dInputTable_c::resolve() {
    if (mVersion == RESOLVED_e) {
        return true;
    }
    if (mVersion != VERSION_e) {
        return false;
    }

    u8* place = (u8*)(this + 1);
    mNumbers = findList<f32*>(mNumberNum, place);
    mAxes = findList<SRInput::Axis>(mAxisNum, place);
    mFactors = findList<dInputFactor_c>(mFactorNum, place);
    mValues = findList<dInputValue_c>(mValueNum, place);
    mButtons = findList<SRInput::Button>(mButtonNum, place);
    mSets = findList<dInputSet_c>(mSetNum, place);
    mTriggers = findList<dInputTrigger_c>(mTriggerNum, place);
    mActions = findList<dInputState_c>(mActionNum, place);
    mContexts = findList<dInputContext_c>(mContextNum, place);

    for (int i = mVectorStart; i < mNumberNum; i++) {
        dInputTable_toVector(&mNumbers[i], this);
    }

    bool isOk = true;
    for (int i = 0; i < mAxisNum; i++) {
        dInputTable_toVector(&mAxes[i].mValue, this);
    }
    for (int i = 0; i < mFactorNum; i++) {
        isOk = mFactors[i].resolve(this) && isOk;
    }
    for (int i = 0; i < mValueNum; i++) {
        isOk = mValues[i].resolve(this) && isOk;
    }
    for (int i = 0; i < mSetNum; i++) {
        isOk = mSets[i].resolve(this) && isOk;
    }
    for (int i = 0; i < mTriggerNum; i++) {
        isOk = mTriggers[i].resolve(this) && isOk;
    }
    for (int i = 0; i < mActionNum; i++) {
        isOk = mActions[i].resolve(this) && isOk;
    }
    for (int i = 0; i < mContextNum; i++) {
        isOk = mContexts[i].resolve(this) && isOk;
    }

    mVersion = RESOLVED_e;
    return isOk;
}

// A number, or for sticks, factors and results the place of the number or of the pointer to the vector.
bool dInputTable_c::findValue(f32** io_value) {
    int index = (s32)*io_value;
    if (index == -1) {
        *io_value = &g_inputNullNumber;
        return true;
    }
    if (index < mNumberNum) {
        *io_value = (f32*)&mNumbers[index];
        return true;
    }
    index -= mNumberNum;
    if (index < mAxisNum) {
        *io_value = (f32*)&mAxes[index].mValue;
        return true;
    }
    index -= mAxisNum;
    if (index < mFactorNum) {
        *io_value = &mFactors[index].mValue;
        return true;
    }
    index -= mFactorNum;
    if (index < mValueNum) {
        *io_value = &mValues[index].mNumber;
        return true;
    }
    *io_value = NULL;
    return false;
}

bool dInputTable_c::findButton(dInputButton_c** io_button) {
    int index = (s32)*io_button;
    if (index == -1) {
        *io_button = &g_inputNullButton;
        return true;
    }
    if (index < mButtonNum) {
        // a button of the controller begins with the same members
        *io_button = (dInputButton_c*)&mButtons[index];
        return true;
    }
    index -= mButtonNum;
    if (index < mSetNum) {
        *io_button = &mSets[index];
        return true;
    }
    index -= mSetNum;
    if (index < mTriggerNum) {
        *io_button = &mTriggers[index];
        return true;
    }
    *io_button = NULL;
    return false;
}

bool dInputTable_c::findCalculation(dInputValue_c** io_value) {
    int index = (s32)*io_value;
    if (index == -1) {
        *io_value = NULL;
        return true;
    }
    index -= mNumberNum + mAxisNum + mFactorNum;
    if (index >= 0 && index < mValueNum) {
        *io_value = &mValues[index];
        return true;
    }
    *io_value = NULL;
    return false;
}

bool dInputTable_c::findTrigger(dInputTrigger_c** io_trigger) {
    int index = (s32)*io_trigger;
    if (index == -1) {
        *io_trigger = NULL;
        return true;
    }
    int start = mButtonNum + mSetNum;
    if (index >= start && index < start + mTriggerNum) {
        *io_trigger = &mTriggers[index - start];
        return true;
    }
    *io_trigger = NULL;
    return false;
}

bool dInputTable_c::findAction(dInputState_c** io_action) {
    int index = (s32)*io_action;
    if (index == -1) {
        *io_action = NULL;
        return true;
    }
    *io_action = &mActions[index];
    return index < mActionNum;
}

void dInputSet_c::enable(bool i_enable) {
    if (i_enable) {
        mButton |= NEXT_e;
    } else {
        mButton &= ~NEXT_e;
    }
    if (!isChanged()) {
        set(i_enable);
    }
}

void dInputSet_c::update() {
    clearChange();
    set((mButton & NEXT_e) != 0);
}

bool dInputSet_c::resolve(dInputTable_c* i_table) {
    i_table->toPointer(&mName);
    return true;
}

bool dInputFactor_c::resolve(dInputTable_c* i_table) {
    if ((u32)mName & VECTOR_e) {
        dInputTable_toVector((f32**)&mAxis, i_table);
        mName = (const char*)((u32)mName & ~VECTOR_e);
    }
    i_table->toPointer(&mName);
    return true;
}

f32 dInputOperand_c::calc(u8 i_kind) const {
    switch (i_kind) {
    case HOLD_TIME_e:
        return (mButton->mButton & dInputButton_c::HOLD_e) ? g_inputTime - mButton->mPressTime : 0.0f;
    case UP_TIME_e:
        return (mButton->mButton & dInputButton_c::HOLD_e) ? 0.0f : g_inputTime - mButton->mReleaseTime;
    case PRESS_TIME_e:
        return g_inputTime - mButton->mPressTime;
    case RELEASE_TIME_e:
        return g_inputTime - mButton->mReleaseTime;
    case HOLD_e:
        return (mButton->mButton & dInputButton_c::HOLD_e) ? 1.0f : 0.0f;
    case NOT_HOLD_e:
        return (mButton->mButton & dInputButton_c::HOLD_e) ? 0.0f : 1.0f;
    case TRIG_e:
        return (mButton->mButton & dInputButton_c::TRIG_e) ? 1.0f : 0.0f;
    case RELEASE_e:
        return (mButton->mButton & dInputButton_c::RELEASE_e) ? 1.0f : 0.0f;
    case REPEAT_e:
        return (mButton->mButton & dInputButton_c::HOLD_e) && !(mButton->mButton & dInputButton_c::TRIG_e) ? 1.0f :
                                                                                                            0.0f;
    case CONSTANT_e:
        return mNumber;
    case NUMBER_e:
    case X_e:
        return mValue[0];
    case Y_e:
        return mValue[1];
    case Z_e:
        return mValue[2];
    case NEG_NUMBER_e:
    case NEG_X_e:
        return -mValue[0];
    case NEG_Y_e:
        return -mValue[1];
    case NEG_Z_e:
        return -mValue[2];
    case ABS_NUMBER_e:
    case ABS_X_e:
        return fabsf(mValue[0]);
    case ABS_Y_e:
        return fabsf(mValue[1]);
    case ABS_Z_e:
        return fabsf(mValue[2]);
    case LENGTH_3D_e: {
        f32 square = mValue[0] * mValue[0] + mValue[1] * mValue[1] + mValue[2] * mValue[2];
        return square > 1e-8f ? (f32)sqrt(square) : 0.0f;
    }
    case LENGTH_2D_e: {
        f32 square = mValue[0] * mValue[0] + mValue[1] * mValue[1];
        return square > 1e-8f ? (f32)sqrt(square) : 0.0f;
    }
    case SQUARE_LENGTH_3D_e:
        return mValue[0] * mValue[0] + mValue[1] * mValue[1] + mValue[2] * mValue[2];
    case SQUARE_LENGTH_2D_e:
        return mValue[0] * mValue[0] + mValue[1] * mValue[1];
    }
    return 0.0f;
}

f32 dInputOperand_c::get(u8 i_kind) const {
    if (i_kind & LAYOUT_e) {
        return mLayouts[g_inputLayout].calc(i_kind & KIND_MASK_e);
    }
    return calc(i_kind);
}

// a single number is used for all axes
void dInputOperand_c::get(u8 i_kind, f32* o_x, f32* o_y) const {
    const dInputOperand_c* operand = this;
    if (i_kind & LAYOUT_e) {
        operand = &mLayouts[g_inputLayout];
        i_kind &= KIND_MASK_e;
    }
    switch (i_kind) {
    case VECTOR_e:
    case CONSTANT_VECTOR_e:
        *o_x = operand->mValue[0];
        *o_y = operand->mValue[1];
        break;
    case NEG_VECTOR_e:
        *o_x = -operand->mValue[0];
        *o_y = -operand->mValue[1];
        break;
    case ABS_VECTOR_e:
        *o_x = fabsf(operand->mValue[0]);
        *o_y = fabsf(operand->mValue[1]);
        break;
    default: {
        f32 value = operand->calc(i_kind);
        *o_x = value;
        *o_y = value;
        break;
    }
    }
}

void dInputOperand_c::get(u8 i_kind, f32* o_x, f32* o_y, f32* o_z) const {
    const dInputOperand_c* operand = this;
    if (i_kind & LAYOUT_e) {
        operand = &mLayouts[g_inputLayout];
        i_kind &= KIND_MASK_e;
    }
    switch (i_kind) {
    case VECTOR_e:
    case CONSTANT_VECTOR_e:
        *o_x = operand->mValue[0];
        *o_y = operand->mValue[1];
        *o_z = operand->mValue[2];
        break;
    case NEG_VECTOR_e:
        *o_x = -operand->mValue[0];
        *o_y = -operand->mValue[1];
        *o_z = -operand->mValue[2];
        break;
    case ABS_VECTOR_e:
        *o_x = fabsf(operand->mValue[0]);
        *o_y = fabsf(operand->mValue[1]);
        *o_z = fabsf(operand->mValue[2]);
        break;
    default: {
        f32 value = operand->calc(i_kind);
        *o_x = value;
        *o_y = value;
        *o_z = value;
        break;
    }
    }
}

bool dInputOperand_c::resolve(dInputTable_c* i_table, u8 i_kind) {
    if (i_kind & LAYOUT_e) {
        i_kind &= KIND_MASK_e;
        i_table->toPointer(&mLayouts);
        bool isOk = true;
        for (int i = 0; i < i_table->mLayoutNum; i++) {
            isOk = isOk && mLayouts[i].resolve(i_table, i_kind);
        }
        return isOk;
    }

    if (i_kind <= REPEAT_e) {
        return i_table->findButton(&mButton);
    }

    f32* value = mValue;
    switch (i_kind) {
    case NUMBER_e:
    case NEG_NUMBER_e:
    case ABS_NUMBER_e:
        if (!i_table->findValue(&value)) {
            return false;
        }
        mValue = value;
        break;
    case CONSTANT_e:
        break;
    case CONSTANT_VECTOR_e:
        i_table->toPointer(&mValue);
        break;
    default:
        if (!i_table->findValue(&value)) {
            return false;
        }
        if (value == &g_inputNullNumber) {
            value = (f32*)&g_inputNullVector;
        }
        mValue = *(f32**)value;
        break;
    }
    return true;
}

bool dInputContext_c::resolve(dInputTable_c* i_table) {
    i_table->toPointer(&mName);
    i_table->toPointer(&mValues);
    i_table->toPointer(&mTriggers);
    i_table->toPointer(&mActions);

    bool isOk = true;
    for (int i = 0; i < mValueNum; i++) {
        isOk = i_table->findCalculation(&mValues[i]) && isOk;
    }
    for (int i = 0; i < mTriggerNum; i++) {
        isOk = i_table->findTrigger(&mTriggers[i]) && isOk;
    }
    for (int i = 0; i < mActionNum; i++) {
        isOk = i_table->findAction(&mActions[i]) && isOk;
    }
    return isOk;
}
