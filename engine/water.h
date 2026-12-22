#ifndef HL_ENGINE_WATER_H
#define HL_ENGINE_WATER_H

#include "model.h"

#ifdef __cplusplus
extern "C" {
#endif

void D_SetScreenFade( int r, int g, int b, int alpha, int type );
void WaterTextureUpdate( word *pPalette, float dropTime, texture_t *texture );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_WATER_H
