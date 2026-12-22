#ifndef HL_ENGINE_CL_PRED_H
#define HL_ENGINE_CL_PRED_H

#include "client.h"

#ifdef __cplusplus
extern "C" {
#endif

void CL_CheckPredictionError( void );
void CL_RunUsercmd( local_state_t *from, local_state_t *to, usercmd_t *u, qboolean runfuncs, double *pfElapsed, unsigned int random_seed );
void CL_SetIdealPitch( void );
void CL_InterpolateVector( float frac, vec_t *src, vec_t *dest, vec_t *output );
void CL_GetTargetTime( float *target );
void CL_PredictMove( qboolean repredicting );
void CL_PushPMStates( void );
void CL_PopPMStates( void );
void CL_SetLastUpdate( void );
void CL_RedoPrediction( void );
void CL_InitPrediction( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_PRED_H
