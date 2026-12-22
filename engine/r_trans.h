#ifndef HL_ENGINE_R_TRANS_H
#define HL_ENGINE_R_TRANS_H

#include "cl_entity.h"

#ifdef __cplusplus
extern "C" {
#endif

extern qboolean r_intentities;
extern int max_translucent_objects;
#ifdef SW_ENGINE
extern int r_blend;
#else
extern float r_blend;
#endif

void R_AllocObjects( int nMax );
void R_DestroyObjects( void );
float GlowBlend( cl_entity_t *pEntity );
void RotatedBBox( vec_t *mins, vec_t *maxs, vec_t *angles, vec_t *tmins, vec_t *tmaxs );
void AddTEntity( cl_entity_t *pEnt );
void AppendTEntity( cl_entity_t *pEnt );
void R_DrawTEntitiesOnList( qboolean clientOnly );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_R_TRANS_H
