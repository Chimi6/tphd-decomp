// Read behind each source file that tools/check.py compiles. The original's compiler makes this static member of a class
// template in every file that has the header (848 of the 1,063 start-up functions build it, always behind the same guard word);
// clang makes it only where a function uses it. The pools of the other sound classes are in a few files only: not here.
#ifdef Z2SOUNDHANDLES_H
template JASMemPool<Z2SoundHandlePool> JASPoolAllocObject<Z2SoundHandlePool>::memPool_;
#endif
