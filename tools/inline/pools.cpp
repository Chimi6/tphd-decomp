// Inline functions that the original has as functions of their own and that our compiler always builds in or merges with
// another: this file makes it write them out, so that tools/check.py can compare one of each. No part of the game.
#include "Z2AudioLib/Z2SoundHandles.h"

void destroyPool(JASMemPool<Z2SoundHandlePool>* pool) {
    pool->~JASMemPool();
}
