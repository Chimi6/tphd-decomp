#ifndef JPARESOURCEMANAGER_H
#define JPARESOURCEMANAGER_H

#include "JSystem/JParticle/JPATexture.h"

class JKRHeap;
class JPAResource;
struct ResTIMG;

/**
 * @ingroup jsystem-jparticle
 * 
 */
class JPAResourceManager {
public:
    JPAResourceManager(void const* p_jpc, JKRHeap* pHeap, void const* p_gtx);
    ~JPAResourceManager();
    JPAResource* getResource(u16) const;
    bool checkUserIndexDuplication(u16) const;
    const ResTIMG* swapTexture(ResTIMG const*, char const*);
    void registRes(JPAResource*);
    void registTex(JPATexture*);
    u32 getResUserWork(u16) const;

    void load(u16 idx, GXTexMapID texMapID) { pTexAry[idx]->load(texMapID); }

public:
    /* 0x00 */ JKRHeap* mpHeap;
    /* 0x04 */ JPAResource** pResAry;
    /* 0x08 */ JPATexture** pTexAry;
    /* 0x0C */ void** pTexKeyAry;  // HD: stands for the pixels, which are in the .gtx file
    /* 0x10 */ u16 resMaxNum;
    /* 0x12 */ u16 resRegNum;
    /* 0x14 */ u16 texMaxNum;
    /* 0x16 */ u16 texRegNum;
};

#endif /* JPARESOURCEMANAGER_H */
