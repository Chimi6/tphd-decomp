#ifndef D_D_HD_TRIAL_H
#define D_D_HD_TRIAL_H

#include <types.h>

/* HD: exists while the player is in the trial that a figure opens; NULL otherwise. The original's name is not known */
struct dHdTrial_c {
    dHdTrial_c();

    /* 0x0 */ s64 mStartTime;
    /* 0x8 */ int mLife;   // life and rupees from before it
    /* 0xC */ int mRupee;
    /* 0x10 */ bool mIsKeep;  // stays through the next change of the scene
    /* 0x11 */ s8 mFigureNum[2];    // how often the first two kinds of figures helped in this visit
    /* 0x13 */ s8 mFigureList[10];  // the other figures that helped, negative: free
    /* 0x1D */ s8 mWolfLockHitNum;  // the most enemies that one attack of the wolf has hit
    /* 0x1E */ u8 mPart;  // which of its three parts the player is in, 0: none
    /* 0x20 */ s16 mDamage;  // what the player has lost in it

    void setWolfLockHitNum(s8 i_num) {
        if (i_num > mWolfLockHitNum) {
            mWolfLockHitNum = i_num;
        }
    }
};

/* what the figure had when it opened the trial; the names are ours */
struct dHdFigureStart_c {
    /* 0x0 */ s8 mLevel;
    /* 0x1 */ s8 mLife;
    /* 0x2 */ s8 mMaxLife;
};
dHdFigureStart_c* dHdFigure_getStart();

#endif /* D_D_HD_TRIAL_H */
