#ifndef D_HD_POE_H
#define D_HD_POE_H

// New in HD, next to the poe actor: which stage and room still hold a poe whose soul is missing. The Ghost Lantern
// burns while one is left.
bool dHdPoe_isLeft(const char* i_stageName);
bool dHdPoe_isLeft(const char* i_stageName, int i_roomNo, int i_layer);

#endif /* D_HD_POE_H */
