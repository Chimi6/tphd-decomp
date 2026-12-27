#ifndef D_D_CHAIN_PACKET_H
#define D_D_CHAIN_PACKET_H

#include "JSystem/J3DGraphBase/J3DPacket.h"
#include "SSystem/SComponent/c_xyz.h"

class dKy_tevstr_c;

// HD: a chain of single links along a line of points. The member names are ours.
class dChain_packet_c : public J3DPacket {
public:
    virtual void draw();
    virtual ~dChain_packet_c();

    static int m_users;  // how many chains use the texture of the display list

    /* 0x10 */ dKy_tevstr_c* mpTevStr;
    /* 0x14 */ cXyz mScale;
    /* 0x20 */ int mPointNum;
    /* 0x24 */ cXyz* mpPoint;
};

#endif /* D_D_CHAIN_PACKET_H */
