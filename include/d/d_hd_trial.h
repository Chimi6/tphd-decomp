#ifndef D_D_HD_TRIAL_H
#define D_D_HD_TRIAL_H

#include <types.h>

/* HD: exists while the player is in the trial that a figure opens; NULL otherwise. The original's name is not known */
struct dHdTrial_c {
    /* 0x0 */ s64 mStartTime;
    /* 0x8 */ int mLife;   // life and rupees from before it
    /* 0xC */ int mRupee;
    /* 0x10 */ bool mIsKeep;  // stays through the next change of the scene
    /* 0x11 */ u8 field_0x11[0xC];
    /* 0x1D */ s8 mWolfLockHitNum;  // the most enemies that one attack of the wolf has hit
    /* 0x1E */ u8 field_0x1e[2];
    /* 0x20 */ s16 mDamage;  // what the player has lost in it

    void setWolfLockHitNum(s8 i_num) {
        if (i_num > mWolfLockHitNum) {
            mWolfLockHitNum = i_num;
        }
    }
};

#endif /* D_D_HD_TRIAL_H */
