#include "d/dolzel.h" // IWYU pragma: keep

#include "d/d_hd_screen.h"
#include "d/d_input_action.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_hd_controller.h"
#include "m_Do/m_Do_hd_system.h"
#include <revolution/wpad.h>

// HD: this file is new. It keeps the controllers that are in use and hands the chosen one to the named inputs.

extern "C" {
void KPADInit();
void KPADShutdown();
void* KPADSetConnectCallback(s32 i_channel, void (*i_callback)(s32, s32));
}

// what WPADProbe() says is connected
enum {
    WPAD_DEV_REMOTE_MAX_e = 7,  // the Wii Remote with any extension
    WPAD_DEV_PRO_e = 0x1f,
};

static dHdController_c* l_instance;

void SRInput::Controller_HybridALL::setDRC(Controller_CafeDRC* i_drc) {
    mpDRC = i_drc;
}

void SRInput::Controller_HybridALL::setPro(Controller_CafePro* i_pro) {
    mpPro = i_pro;
}

void SRInput::Controller_HybridALL::setWiiMote(Controller_WiiMote* i_wiiMote) {
    mpWiiMote = i_wiiMote;
}

void SRInput::Controller_HybridPro::setDRC(Controller_CafeDRC* i_drc) {
    mpDRC = i_drc;
}

void SRInput::Controller_HybridPro::setPro(Controller_CafePro* i_pro) {
    mpPro = i_pro;
    if (i_pro != NULL) {
        mFlags |= i_pro->mFlags & FLAG_CONNECT_e;
    } else {
        mFlags &= ~FLAG_CONNECT_e;
    }
}

template <class T>
static void createPad(T** io_pad) {
    if (*io_pad == NULL) {
        *io_pad = new T();
    }
}

template <class T>
static void deletePad(T** io_pad) {
    delete *io_pad;
    *io_pad = NULL;
}

dHdController_c::dHdController_c() {
    l_instance = this;
    field_0x18 = 3;
    mType = NONE_e;
    mpWiiMote = NULL;
    mpPro = NULL;
    mpDRC = NULL;
    mpAll = NULL;
    mpHybridPro = NULL;
    KPADInit();
    for (int i = 0; i < 4; i++) {
        KPADSetConnectCallback(i, connectCallback);
    }
}

void dHdController_c::select(int i_type) {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getGameHeap());

    // the GamePad stays usable beside the Pro Controller
    if (i_type == PRO_e) {
        i_type = HYBRID_PRO_e;
    }

    switch (i_type) {
    case NONE_e:
        deletePad(&mpHybridPro);
        deletePad(&mpAll);
        deletePad(&mpDRC);
        deletePad(&mpPro);
        deletePad(&mpWiiMote);
        g_inputMaps[0]->setController(NULL);
        g_inputMaps[0]->setLayout(0);
        break;
    case DRC_e:
        deletePad(&mpHybridPro);
        deletePad(&mpAll);
        deletePad(&mpPro);
        deletePad(&mpWiiMote);
        createPad(&mpDRC);
        g_inputMaps[0]->setController(mpDRC);
        g_inputMaps[0]->setLayout(0);
        break;
    case WIIMOTE_e:
        deletePad(&mpHybridPro);
        deletePad(&mpAll);
        deletePad(&mpDRC);
        deletePad(&mpPro);
        createPad(&mpWiiMote);
        g_inputMaps[0]->setController(mpWiiMote);
        g_inputMaps[0]->setLayout(2);
        break;
    case HYBRID_PRO_e:
        deletePad(&mpAll);
        deletePad(&mpWiiMote);
        createPad(&mpDRC);
        createPad(&mpPro);
        createPad(&mpHybridPro);
        mpHybridPro->setDRC(mpDRC);
        mpHybridPro->setPro(mpPro);
        g_inputMaps[0]->setController(mpHybridPro);
        g_inputMaps[0]->setLayout(1);
        break;
    case HYBRID_ALL_e:
        deletePad(&mpHybridPro);
        createPad(&mpDRC);
        createPad(&mpPro);
        deletePad(&mpWiiMote);
        createPad(&mpAll);
        mpAll->setDRC(mpDRC);
        mpAll->setPro(mpPro);
        mpAll->setWiiMote(mpWiiMote);
        g_inputMaps[0]->setController(mpAll);
        g_inputMaps[0]->setLayout(0);
        break;
    default:
        return;
    }

    if (mType == DRC_e && i_type != DRC_e) {
        // without the GamePad in the hands the game is on the TV
        func_02BDE9A4(false);
        mDoAud_setPadOutput(false);
    }
    mType = i_type;
    if (mpDRC != NULL) {
        mpDRC->setChannel(0);
    }
    mDoExt_setCurrentHeap(heap);
}

dHdController_c::~dHdController_c() {
    JKRHeap* heap = mDoExt_setCurrentHeap((JKRHeap*)mDoExt_getGameHeap());
    select(NONE_e);
    delete mpHybridPro;
    delete mpAll;
    delete mpDRC;
    delete mpPro;
    delete mpWiiMote;
    for (int i = 0; i < 4; i++) {
        KPADSetConnectCallback(i, NULL);
    }
    KPADShutdown();
    l_instance = NULL;
    mDoExt_setCurrentHeap(heap);
}

dHdController_c* dHdController_c::getInstance() {
    return l_instance;
}

// A controller found the console, or went away.
void dHdController_c::connectCallback(s32 i_channel, s32 i_reason) {
    if (i_reason == WPAD_ERR_OK) {
        u32 type;
        WPADProbe(i_channel, &type);
        if (type == WPAD_DEV_PRO_e) {
            SRInput::Controller_CafePro* pro = l_instance->mpPro;
            if (pro != NULL && (pro->mChannel == i_channel || !pro->isConnected())) {
                pro->setChannel(i_channel);
                return;
            }
        }
        if (type <= WPAD_DEV_REMOTE_MAX_e) {
            SRInput::Controller_WiiMote* wiiMote = l_instance->mpWiiMote;
            if (wiiMote != NULL && (wiiMote->mChannel == i_channel || !wiiMote->isConnected())) {
                wiiMote->setChannel(i_channel);
                return;
            }
        }
        // nobody wants this one
        WPADDisconnect(i_channel);
    } else if (i_reason == WPAD_ERR_NO_CONTROLLER && !mDoHdThreadListener_c::sIsPause) {
        if (l_instance->mpPro != NULL && l_instance->mpPro->mChannel == i_channel) {
            l_instance->mpPro->setChannel(-1);
        } else if (l_instance->mpWiiMote != NULL && l_instance->mpWiiMote->mChannel == i_channel) {
            l_instance->mpWiiMote->setChannel(-1);
        }
    }
}

bool dHdController_c::isConnected(int i_type) {
    switch (i_type) {
    case DRC_e:
        return mpDRC != NULL && mpDRC->isConnected();
    case PRO_e:
        return mpPro != NULL && mpPro->isConnected();
    case WIIMOTE_e:
        return mpWiiMote != NULL && mpWiiMote->isConnected();
    case HYBRID_PRO_e:
        return mpHybridPro != NULL && mpHybridPro->isConnected();
    case HYBRID_ALL_e:
        return mpAll != NULL && mpAll->isConnected();
    }
    return false;
}

void dHdController_c::updateMotor() {
    if (mpDRC != NULL) {
        mpDRC->updateMotor();
    }
    if (mpPro != NULL) {
        mpPro->updateMotor();
    }
    if (mpWiiMote != NULL) {
        mpWiiMote->updateMotor();
    }
}
