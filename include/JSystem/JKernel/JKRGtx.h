#ifndef JKRGTX_H
#define JKRGTX_H

#include <types.h>

struct ResTIMG;

/*
 * HD: puts the textures of .gtx files (and the meshes that go with them) into the files of the original game.
 * Pixels and display lists are named by keys, made-up addresses that the layer under GX knows.
 * io_texKeys and io_shapeKeys hold a key for each texture and display list. A key that is there
 * already is used again, the others are made here.
 */
void JKRGtxSetTexture(void** io_texKeys, ResTIMG* i_timg, const void* i_gtx);
void JKRGtxSetModel(void** io_texKeys, void** io_shapeKeys, void* i_model, const void* i_gtx, const void* i_mesh);
void JKRGtxSetFont(void** io_texKeys, void* i_font, const void* i_gtx);
void JKRGtxSetArchive(void** io_texKeys, void** io_shapeKeys, void* i_archive, void** i_gtxFiles);

#endif /* JKRGTX_H */
