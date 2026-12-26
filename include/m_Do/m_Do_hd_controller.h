#ifndef M_DO_M_DO_HD_CONTROLLER_H
#define M_DO_M_DO_HD_CONTROLLER_H

#include <types.h>

// HD: the controllers of the Wii U. The class names are the original's, the members ours.
namespace SRInput {

class Controller {
public:
    enum {
        FLAG_CONNECT_e = 0x1,
    };

    Controller() : field_0x0(0), mFlags(0) {}

    virtual ~Controller() {}
    virtual int getKind();
    virtual bool isConnected();
    virtual void startMotor(int i_pattern, int i_length);
    virtual void read();
    virtual void stopMotor();
    virtual void hd_v6();

    /* 0x0 */ int field_0x0;
    /* 0x4 */ u32 mFlags;
};

// the GamePad
class Controller_CafeDRC : public Controller {
public:
    Controller_CafeDRC();
    virtual ~Controller_CafeDRC();
    void setChannel(int i_channel);
    void updateMotor();

    /* 0x00C */ u8 field_0xc[0x9c - 0xc];
    /* 0x09C */ int field_0x9c;
    /* 0x0A0 */ u8 field_0xa0[0x574 - 0xa0];
    /* 0x574 */ int field_0x574;
    /* 0x578 */ int mChannel;
    /* 0x57C */ u8 mMotorLength;
};  // Size: 0x580

// the Wii U Pro Controller
class Controller_CafePro : public Controller {
public:
    Controller_CafePro();
    virtual ~Controller_CafePro();
    void setChannel(int i_channel);
    void updateMotor();

    /* 0x00C */ u8 field_0xc[0x3d0 - 0xc];
    /* 0x3D0 */ int field_0x3d0;
    /* 0x3D4 */ int mChannel;
    /* 0x3D8 */ u8 field_0x3d8[8];
};  // Size: 0x3E0

// the Wii Remote with its extensions
class Controller_WiiMote : public Controller {
public:
    Controller_WiiMote();
    virtual ~Controller_WiiMote();
    void setChannel(int i_channel);
    void updateMotor();

    /* 0x00C */ u8 field_0xc[0x3d4 - 0xc];
    /* 0x3D4 */ int mChannel;
    /* 0x3D8 */ u8 field_0x3d8[8];
};  // Size: 0x3E0

// the GamePad and the Pro Controller at once
class Controller_HybridPro : public Controller {
public:
    Controller_HybridPro();
    virtual ~Controller_HybridPro();
    void setDRC(Controller_CafeDRC* i_drc);
    void setPro(Controller_CafePro* i_pro);

    /* 0x0C */ Controller_CafeDRC* mpDRC;
    /* 0x10 */ Controller_CafePro* mpPro;
};

// every controller at once
class Controller_HybridALL : public Controller {
public:
    Controller_HybridALL();
    virtual ~Controller_HybridALL();
    void setDRC(Controller_CafeDRC* i_drc);
    void setPro(Controller_CafePro* i_pro);
    void setWiiMote(Controller_WiiMote* i_wiiMote);

    /* 0x0C */ Controller_CafeDRC* mpDRC;
    /* 0x10 */ Controller_CafePro* mpPro;
    /* 0x14 */ Controller_WiiMote* mpWiiMote;
    /* 0x18 */ int field_0x18;
};

}  // namespace SRInput

#endif /* M_DO_M_DO_HD_CONTROLLER_H */
