#ifndef HL_ENGINE_GL_WATER_H
#define HL_ENGINE_GL_WATER_H

#include "model.h"
#include "cvardef.h"

#ifdef __cplusplus
extern "C" {
#endif

extern float turbsin[];
extern cvar_t gl_wateramp;

extern colorVec gWaterColor;
void EmitWaterPolys( msurface_t *fa, int direction );
void GL_SubdivideSurface( msurface_t *fa );
void R_DrawSkyChain( msurface_t *s );
void R_ClearSkyBox( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_GL_WATER_H
