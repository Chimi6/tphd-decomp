#ifndef J2DDRAWBATCH_H
#define J2DDRAWBATCH_H

#include "JSystem/JGeometry.h"
#include "JSystem/JUtility/TColor.h"

class J2DMaterial;

/*
 * HD: pictures that follow each other and have the same material are drawn at once.
 * J2DDrawBatch is false when the caller has to draw the picture itself. Whatever draws in another
 * way calls J2DFlushDrawBatch first, so that the order stays.
 */
bool J2DCanDrawBatch(J2DMaterial* i_material);
void J2DBeginDrawBatch();
void J2DEndDrawBatch();
void J2DFlushDrawBatch();

// i_alpha: less than 0 leaves the alpha as it is
bool J2DDrawBatch(J2DMaterial* i_material, const Mtx i_mtx, const JGeometry::TBox2<f32>& i_bounds,
                  const JUtility::TColor* i_color, const JGeometry::TVec2<s16>* i_texCoord, int i_alpha);

#endif /* J2DDRAWBATCH_H */
