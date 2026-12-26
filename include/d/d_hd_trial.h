#ifndef D_D_HD_TRIAL_H
#define D_D_HD_TRIAL_H

#include <types.h>

/* HD: exists while the player is in the trial that a figure opens; NULL otherwise. The original's name is not known */
struct dHdTrial_c {
    /* 0x0 */ u8 field_0x0[8];
    /* 0x8 */ int mLife;   // life and rupees from before it
    /* 0xC */ int mRupee;
};

extern dHdTrial_c* g_dHdTrial;

#endif /* D_D_HD_TRIAL_H */
