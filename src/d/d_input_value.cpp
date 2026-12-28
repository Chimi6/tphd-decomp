#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_input_table.h"
#include <cmath>

// HD: this file is new. The calculations and comparisons between the buttons and sticks and the actions.

extern "C" f32 atanf(f32 x);

// 45 degrees
static const f32 QUARTER = 0.785398185f;

static f32 calcLength(f32 i_square) {
    return i_square > 1e-8f ? (f32)sqrt(i_square) : 0.0f;
}

static inline void setVector(f32* o_vector, f32 i_x, f32 i_y) {
    o_vector[0] = i_x;
    o_vector[1] = i_y;
}

static inline void setVector(f32* o_vector, f32 i_x, f32 i_y, f32 i_z) {
    o_vector[0] = i_x;
    o_vector[1] = i_y;
    o_vector[2] = i_z;
}

static f32 getSign(f32 i_value) {
    return i_value >= 0.0f ? 1.0f : -1.0f;
}

// 0 below the border, from there on evenly up to 1
static f32 cutDeadZone(f32 i_value, f32 i_border) {
    f32 sign = getSign(i_value);
    if (sign * i_value < i_border) {
        return 0.0f;
    }
    return -(sign * i_border - i_value) / (1.0f - i_border);
}

static f32 cutDeadZone2(f32 i_value, f32 i_border) {
    if (i_value > i_border) {
        return (i_value - i_border) / (1.0f - i_border);
    }
    if (i_value < -i_border) {
        return (i_value + i_border) / (1.0f - i_border);
    }
    return 0.0f;
}

// Turns a stick that is nearly level or nearly upright onto the axis, i_x is not 0. The directions between are spread
// out, so that none is lost. The borders are parts of 45 degrees.
static void snapToAxis(f32 i_x, f32 i_y, f32 i_uprightZone, f32 i_levelZone, f32* o_x, f32* o_y) {
    f32 angle = atanf(i_y / i_x);
    f32 length = sqrtf(i_x * i_x + i_y * i_y);

    f32 half = (1.0f - (i_uprightZone + i_levelZone) * 0.5f) * QUARTER;
    f32 middle = i_levelZone * QUARTER + half;
    f32 absAngle = fabsf(angle);
    f32 diff = absAngle - middle;
    f32 turn;
    if (diff > half) {
        turn = i_uprightZone * QUARTER + half - diff;
    } else if (diff < -half) {
        turn = -(middle + diff);
    } else {
        turn = QUARTER * diff / half + QUARTER - absAngle;
    }

    if (i_x < 0.0f) {
        length = -length;
    }
    if (angle < 0.0f) {
        angle -= turn;
    } else {
        angle += turn;
    }
    f32 x = length * cosf(angle);
    f32 y = length * sinf(angle);
    *o_x = x;
    *o_y = y;
}

void dInputValue_c::update1D(u8 i_operation, f32 i_time) {
    f32 a = mA.get(mKindA);
    f32 b = mB.get(mKindB);

    switch (i_operation) {
    case DELTA_e:
        mNumber = a - b;
        mB.mNumber = a;
        return;
    case VELOCITY_e:
        mNumber = (a - b) / i_time;
        mB.mNumber = a;
        return;
    case NEGATE_e:
        mNumber = -a;
        return;
    case MUL_e:
        mNumber = a * b;
        return;
    case ADD_e:
        mNumber = a + b;
        return;
    case MUL_ADD_e:
        mNumber = a * b + mC.get(mKindC);
        return;
    case SUB_e:
        mNumber = a - b;
        return;
    case DIV_e:
        mNumber = a / b;
        return;
    case CUT_e:
    case CUT_ROUND_e:
        mNumber = fabsf(a) >= b ? a : 0.0f;
        return;
    case DEAD_ZONE_e:
    case SNAP_e:
    case DEAD_ZONE_ROUND_e:
        mNumber = cutDeadZone(a, b);
        return;
    case POWER_e:
        if (fabsf(a) == 0.0f) {
            break;
        }
        mNumber = a * powf(fabsf(a), b - 1.0f);
        return;
    case SELECT_e: {
        f32 c = mC.get(mKindC);
        mNumber = a != 0.0f ? b : c;
        return;
    }
    }
    mNumber = 0.0f;
}

void dInputValue_c::update2D(u8 i_operation, f32 i_time) {
    f32 aX, aY, bX, bY;
    mA.get(mKindA, &aX, &aY);
    mB.get(mKindB, &bX, &bY);

    switch (i_operation) {
    case DELTA_e:
        setVector(mVector, aX - bX, aY - bY);
        setVector(mB.mValue, aX, aY);
        return;
    case VELOCITY_e:
        setVector(mVector, (aX - bX) / i_time, (aY - bY) / i_time);
        setVector(mB.mValue, aX, aY);
        return;
    case NEGATE_e:
        setVector(mVector, -aX, -aY);
        return;
    case MUL_e:
        setVector(mVector, aX * bX, aY * bY);
        return;
    case ADD_e:
        setVector(mVector, aX + bX, aY + bY);
        return;
    case MUL_ADD_e: {
        f32 cX, cY;
        mC.get(mKindC, &cX, &cY);
        setVector(mVector, aX * bX + cX, aY * bY + cY);
        return;
    }
    case SUB_e:
        setVector(mVector, aX - bX, aY - bY);
        return;
    case DIV_e:
        setVector(mVector, aX / bX, aY / bY);
        return;
    case CUT_e:
        if (fabsf(aX) < bX || fabsf(aY) < bY) {
            break;
        }
        setVector(mVector, aX, aY);
        return;
    case CUT_ROUND_e: {
        f32 squareX = bX * bX;
        f32 squareY = bY * bY;
        if (aX * aX * squareY + aY * aY * squareX < squareX * squareY) {
            break;
        }
        setVector(mVector, aX, aY);
        return;
    }
    case DEAD_ZONE_e:
        setVector(mVector, cutDeadZone(aX, bX), cutDeadZone(aY, bY));
        return;
    case SNAP_e:
        if (fabsf(aX) < 0.001f) {
            if (fabsf(aY) < 0.001f) {
                break;
            }
            setVector(mVector, 0.0f, aY);
            return;
        }
        snapToAxis(aX, aY, bX, bY, &aX, &aY);
        setVector(mVector, aX, aY);
        return;
    case DEAD_ZONE_ROUND_e: {
        f32 squareX = bX * bX;
        f32 squareY = bY * bY;
        if (bX * bY == 0.0f) {
            setVector(mVector, aX, aY);
            return;
        }
        if (aX * aX * squareY + aY * aY * squareX < squareX * squareY) {
            break;
        }
        f32 length = sqrtf(aX * aX + aY * aY);
        f32 invLength = 1.0f / length;
        // the border in the direction of the stick
        f32 x = bY * aX * invLength;
        f32 y = bX * aY * invLength;
        f32 border = bX * bY / sqrtf(x * x + y * y);
        f32 scale = (length - border) * invLength / (1.0f - border);
        setVector(mVector, aX * scale, aY * scale);
        return;
    }
    case POWER_e: {
        f32 length = sqrtf(aX * aX + aY * aY);
        if (length == 0.0f) {
            break;
        }
        f32 scale = powf(length, bX - 1.0f);
        setVector(mVector, aX * scale, aY * scale);
        return;
    }
    case SELECT_e:
        if (aX != 0.0f) {
            setVector(mVector, bX, bY);
        } else {
            f32 cX, cY;
            mC.get(mKindC, &cX, &cY);
            setVector(mVector, cX, cY);
        }
        return;
    case CROSS_e: {
        f32 yx = aY * bX;
        f32 z = aX * bY - yx;
        setVector(mVector, 0.0f, 0.0f, z);
        return;
    }
    case DOT_e:
        mNumber = aX * bX + aY * bY;
        return;
    case LENGTH_e:
        mNumber = calcLength(aX * aX + aY * aY);
        return;
    case COMBINE_2D_e:
        setVector(mVector, aX, bX);
        return;
    }
    setVector(mVector, 0.0f, 0.0f);
}

void dInputValue_c::update3D(u8 i_operation, f32 i_time) {
    f32 aX, aY, aZ, bX, bY, bZ;
    mA.get(mKindA, &aX, &aY, &aZ);
    mB.get(mKindB, &bX, &bY, &bZ);

    switch (i_operation) {
    case DELTA_e:
        setVector(mVector, aX - bX, aY - bY, aZ - bZ);
        setVector(mB.mValue, aX, aY, aZ);
        return;
    case VELOCITY_e:
        setVector(mVector, (aX - bX) / i_time, (aY - bY) / i_time, (aZ - bZ) / i_time);
        setVector(mB.mValue, aX, aY, aZ);
        return;
    case NEGATE_e:
        setVector(mVector, -aX, -aY, -aZ);
        return;
    case MUL_e:
        setVector(mVector, aX * bX, aY * bY, aZ * bZ);
        return;
    case ADD_e:
        setVector(mVector, aX + bX, aY + bY, aZ + bZ);
        return;
    case MUL_ADD_e: {
        f32 cX, cY, cZ;
        mC.get(mKindC, &cX, &cY, &cZ);
        setVector(mVector, aX * bX + cX, aY * bY + cY, aZ * bZ + cZ);
        return;
    }
    case SUB_e:
        setVector(mVector, aX - bX, aY - bY, aZ - bZ);
        return;
    case DIV_e:
        setVector(mVector, aX / bX, aY / bY, aZ / bZ);
        return;
    case CUT_e:
        if (fabsf(aX) < bX || fabsf(aY) < bY || fabsf(aZ) < bZ) {
            break;
        }
        setVector(mVector, aX, aY, aZ);
        return;
    case CUT_ROUND_e: {
        f32 squareX = bX * bX;
        f32 squareY = bY * bY;
        f32 squareZ = bZ * bZ;
        if (aX * aX * squareY * squareZ + aY * aY * squareX * squareZ + aZ * aZ * squareX * squareY <
            squareX * squareY * squareZ)
        {
            break;
        }
        setVector(mVector, aX, aY, aZ);
        return;
    }
    case DEAD_ZONE_e:
        setVector(mVector, cutDeadZone(aX, bX), cutDeadZone(aY, bY), cutDeadZone(aZ, bZ));
        return;
    case SNAP_e:  // only x and y
        if (fabsf(aX) < 0.001f) {
            aX = 0.0f;
            if (fabsf(aY) < 0.001f) {
                aY = 0.0f;
            }
        } else {
            snapToAxis(aX, aY, bX, bY, &aX, &aY);
        }
        setVector(mVector, aX, aY, aZ);
        return;
    case DEAD_ZONE_ROUND_e:  // not round with three numbers
        setVector(mVector, cutDeadZone2(aX, bX), cutDeadZone2(aY, bY), cutDeadZone2(aZ, bZ));
        return;
    case POWER_e: {
        f32 length = sqrtf(aX * aX + aY * aY + aZ * aZ);
        if (length == 0.0f) {
            break;
        }
        f32 scale = powf(length, bX - 1.0f);
        setVector(mVector, aX * scale, aY * scale, aZ * scale);
        return;
    }
    case SELECT_e:
        if (aX != 0.0f) {
            setVector(mVector, bX, bY, bZ);
        } else {
            f32 cX, cY, cZ;
            mC.get(mKindC, &cX, &cY, &cZ);
            setVector(mVector, cX, cY, cZ);
        }
        return;
    case CROSS_e: {
        f32 zy = aZ * bY;
        f32 xz = aX * bZ;
        f32 yx = aY * bX;
        setVector(mVector, aY * bZ - zy, aZ * bX - xz, aX * bY - yx);
        return;
    }
    case DOT_e:
        mNumber = aX * bX + aY * bY + aZ * bZ;
        return;
    case LENGTH_e:
        mNumber = calcLength(aX * aX + aY * aY + aZ * aZ);
        return;
    case SPHERE_e: {
        f32 square = aX * aX + aY * aY;
        if (square > 1.0f) {  // beside the ball: around its edge to the back
            f32 length = sqrt(square);
            f32 rest = 2.0f - length;
            f32 scale = rest / length;
            aX *= scale;
            aY *= scale;
            aZ = -(f32)sqrt(1.0f - rest * rest);
        } else {
            aZ = sqrt(1.0f - square);
        }
        setVector(mVector, aX, aY, aZ);
        return;
    }
    case COMBINE_3D_e: {
        f32 c = mC.get(mKindC);
        setVector(mVector, aX, bX, c);
        return;
    }
    }
    setVector(mVector, 0.0f, 0.0f, 0.0f);
}

void dInputValue_c::update(f32 i_time) {
    u8 operation = mOperation & 0x3F;
    switch (getDimension()) {
    case 1:
        update1D(operation, i_time);
        break;
    case 2:
        update2D(operation, i_time);
        break;
    case 3:
        update3D(operation, i_time);
        break;
    }
}

bool dInputValue_c::resolve(dInputTable_c* i_table) {
    if (getDimension() > 1) {
        dInputTable_toVector(&mVector, i_table);
    }
    bool isOk = mA.resolve(i_table, mKindA);
    isOk = mB.resolve(i_table, mKindB) && isOk;
    isOk = mC.resolve(i_table, mKindC) && isOk;
    return isOk;
}

void dInputTrigger_c::update() {
    f32 a = mA.get(getKindA());
    f32 b = mB.get(getKindB());

    bool isChanged;
    switch (getOperation()) {
    case GREATER_e:
        isChanged = set(a > b);
        break;
    case GREATER_EQUAL_e:
        isChanged = set(!(a < b));
        break;
    case LESS_e:
        isChanged = set(a < b);
        break;
    case LESS_EQUAL_e:
        isChanged = set(!(a > b));
        break;
    case AND_e:
        isChanged = set(a != 0.0f && b != 0.0f);
        break;
    case OR_e:
        isChanged = set(a != 0.0f || b != 0.0f);
        break;
    case SAME_e:
        isChanged = set((a != 0.0f) == (b != 0.0f));
        break;
    case AND_UNTIL_e:
        if (mButton & HOLD_e) {
            isChanged = set(a != 0.0f || b != 0.0f);
        } else {
            isChanged = set(a != 0.0f && b != 0.0f);
        }
        break;
    case AND_KEEP_A_e:
        if (mButton & HOLD_e) {
            isChanged = set(a != 0.0f);
        } else {
            isChanged = set(a != 0.0f && b != 0.0f);
        }
        break;
    default:
        isChanged = set(false);
        break;
    }

    if (!isChanged) {
        clearChange();
    }
}

bool dInputTrigger_c::resolve(dInputTable_c* i_table) {
    bool isOk = mA.resolve(i_table, getKindA());
    isOk = mB.resolve(i_table, getKindB()) && isOk;
    return isOk;
}
