#ifndef HL_ENGINE_CL_EXTRAP_H
#define HL_ENGINE_CL_EXTRAP_H

#include "cl_entity.h"
#include "cvardef.h"

#ifdef __cplusplus
extern "C" {
#endif

extern cvar_t ex_interp;

void CL_InitExtrap( void );
qboolean CL_FindInterpolationUpdates( cl_entity_t *ent, float targettime, position_history_t **ph0, position_history_t **ph1, int *ph0Index );
void CL_BoundInterpolationFraction( float *frac );
void CL_UpdatePositions( cl_entity_t *ent );
void CL_ResetPositions( cl_entity_t *ent );
void CL_PureOrigin( cl_entity_t *ent, float t, vec_t *outorigin, vec_t *outangles );
void CL_ComputePlayerOrigin( cl_entity_t *ent );
void CL_InterpolateEntity( cl_entity_t *ent );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_EXTRAP_H
