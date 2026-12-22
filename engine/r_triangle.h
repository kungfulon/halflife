#ifndef HL_ENGINE_R_TRIANGLE_H
#define HL_ENGINE_R_TRIANGLE_H

#include "triangleapi.h"

#ifdef __cplusplus
extern "C" {
#endif

extern triangleapi_t tri;
extern BOOL g_bUserFogOn;
extern BOOL g_bFogSkybox;
extern float flFinalFogColor[4];
extern float flFogDensity;
extern float flFogStart;
extern float flFogEnd;

#ifdef SW_ENGINE
struct finalvert_s;
void R_TriangleSetTexture( byte *pTexture, short width, short height, word *pPalette );
void R_TriangleDraw( int i0, int i1, int i2 );
void R_TriangleProjectFinalVert( struct finalvert_s *fv, vec_t *av );
#endif

void R_RenderFinalFog( void );
void R_RenderFog( float *flFogColor, float flStart, float flEnd, BOOL bOn );
void R_FogParams( float flDensity, int iFogSkybox );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_R_TRIANGLE_H
