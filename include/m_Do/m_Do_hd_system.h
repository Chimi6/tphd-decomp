#ifndef M_DO_M_DO_HD_SYSTEM_H
#define M_DO_M_DO_HD_SYSTEM_H

#include <types.h>

// HD: parts that have to do with the Wii U's system. The names are ours.

// A thread that wants to be told when the game goes to the background or ends.
class mDoHdThreadListener_c {
public:
    typedef void (*callback_func)(void*);

    mDoHdThreadListener_c(callback_func i_callback, void* i_data);
    ~mDoHdThreadListener_c();
    static void wait();  // until the game is in the foreground again

    static u8 sIsExit;
    static u8 sIsPause;

private:
    /* 0x00 */ mDoHdThreadListener_c* mPrev;
    /* 0x04 */ mDoHdThreadListener_c* mNext;
    /* 0x08 */ void* mData;
    /* 0x0C */ callback_func mCallback;
};  // Size: 0x10

// While one of these exists, a thread is in the middle of something that the background has to wait for.
class mDoHdThreadBusy_c {
public:
    mDoHdThreadBusy_c();
    ~mDoHdThreadBusy_c();
};

// The system's window for errors of the storage.
class mDoHdErrorViewer_c {
public:
    static void create();
    static void remove();
    void show(u32 i_errorCode, void* i_client, int, int);
    void move();
    void drawTV();
    void drawPad();
    bool isShown() { return mIsShown != 0; }

    static mDoHdErrorViewer_c* sInstance;

private:
    /* 0x0000 */ u8 field_0x0[0x21A8];
    /* 0x21A8 */ int mIsShown;
};

// The console's settings for the sound: 0 mono, 1 stereo, 2 surround
u32 mDoAud_getTvOutputMode();
u32 mDoAud_getPadOutputMode();

// whether the GamePad has the main sound
bool mDoAud_isPadOutput();
// The thread that talks to Miiverse. Only its size is known, nothing of the game needs it.
class mDoHdMiiverse_c {
public:
    mDoHdMiiverse_c();
    ~mDoHdMiiverse_c();

private:
    /* 0x000 */ u8 field_0x0[0x6e0];
};  // Size: 0x6E0

void mDoAud_setPadOutput(bool i_on);

#endif /* M_DO_M_DO_HD_SYSTEM_H */
