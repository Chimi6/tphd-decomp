#ifndef M_DO_M_DO_HD_SYSTEM_H
#define M_DO_M_DO_HD_SYSTEM_H

#include <types.h>
#include <revolution/os.h>
#include "m_Do/m_Do_hd_fs.h"

extern "C" void OSCoherencyBarrier();

// the Wii U's event
struct mDoHdEvent {
    /* 0x00 */ u8 field_0x0[0x24];
};

// HD: parts that have to do with the Wii U's system. The names are ours.

// While one of these exists, a thread is in the middle of something that the background has to wait for.
class mDoHdThreadBusy_c {
public:
    mDoHdThreadBusy_c();
    ~mDoHdThreadBusy_c();
};

// A thread that wants to be told when the game goes to the background or ends.
class mDoHdThreadListener_c : public mDoHdThreadBusy_c {
public:
    typedef void (*callback_func)(void*);

    mDoHdThreadListener_c(callback_func i_callback, void* i_data);
    ~mDoHdThreadListener_c();
    static bool wait();  // until the game is in the foreground again

    static void callAll();  // the game goes to the background

    static u8 sIsExit;
    static u8 sIsPause;
    static mDoHdThreadListener_c* sFirst;

private:
    /* 0x00 */ mDoHdThreadListener_c* mPrev;
    /* 0x04 */ mDoHdThreadListener_c* mNext;
    /* 0x08 */ callback_func mCallback;
    /* 0x0C */ void* mData;
};  // Size: 0x10

// The system's window for errors of the storage.
class mDoHdErrorViewer_c {
public:
    mDoHdErrorViewer_c();
    ~mDoHdErrorViewer_c();

    static void create();
    static void remove();
    bool show(u32 i_errorCode, void* i_client, const char16_t* i_text, const char16_t* i_button);
    void close();
    void move();
    void drawTV();
    void drawPad();
    bool isShown() { return mIsShown != 0; }
    bool isRightDecided() { return mIsRightDecided; }  // left with the right button

    static mDoHdErrorViewer_c* sInstance;
    bool isShown() const { return mIsShown != 0; }

private:
    void init();
    void showHomeNix();  // the sign that the HOME menu is locked
    void clearHomeNix();
    static u32 homeCallback(void*);

    /* 0x0000 */ FSClient mClient;
    /* 0x1700 */ FSCmdBlock mBlock;
    /* 0x2180 */ mDoHdEvent mEvent;
    /* 0x21A4 */ int field_0x21a4;
    /* 0x21A8 */ int mIsShown;        // the error code, or 1 for a text
    /* 0x21AC */ bool mIsHomeEnabled;  // the HOME menu was, before
    /* 0x21AD */ bool mIsRightDecided;
};  // Size: 0x21B0

// The console's settings for the sound: 0 mono, 1 stereo, 2 surround
u32 mDoAud_getTvOutputMode();
u32 mDoAud_getPadOutputMode();

// whether the GamePad has the main sound
bool mDoAud_isPadOutput();
// The thread that talks to Miiverse.
class mDoHdMiiverse_c {
public:
    mDoHdMiiverse_c();
    ~mDoHdMiiverse_c();

    bool open();  // never does anything in this version
    bool getError(int* o_code, bool i_clear);
    bool isBusy() {
        OSCoherencyBarrier();
        return mState >= 1 && mState <= 2;
    }

    static mDoHdMiiverse_c* sInstance;

private:
    /* 0x000 */ u8 field_0x0[0x6c4];
    /* 0x6C4 */ volatile u32 mState;
    /* 0x6C8 */ u8 field_0x6c8[0x18];
};  // Size: 0x6E0

void mDoAud_setPadOutput(bool i_on);

#endif /* M_DO_M_DO_HD_SYSTEM_H */
