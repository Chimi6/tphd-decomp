#ifndef JPARESOURCELOADER_H
#define JPARESOURCELOADER_H

#include <types.h>

class JPAResourceManager;

class JPAResourceLoader {
public:
    JPAResourceLoader(u8 const* data, JPAResourceManager* mgr, void const* gtx);
    void load_jpc(u8 const* data, JPAResourceManager* mgr, void const* gtx);
};

#endif /* JPARESOURCELOADER_H */
