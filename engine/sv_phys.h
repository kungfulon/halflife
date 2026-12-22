#ifndef HL_ENGINE_SV_PHYS_H
#define HL_ENGINE_SV_PHYS_H

#include "server_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

void SV_CheckAllEnts( void );
void SV_CheckVelocity( edict_t *ent );
qboolean SV_RunThink( edict_t *ent );
int ClipVelocity( vec_t *in, vec_t *normal, vec_t *out, float overbounce );
int SV_FlyMove( edict_t *ent, float time, trace_t *steptrace );
void SV_AddGravity( edict_t *ent );
void SV_AddCorrectGravity( edict_t *ent );
void SV_FixupGravityVelocity( edict_t *ent );
trace_t SV_PushEntity( edict_t *ent, vec_t *push );
void SV_PushMove( edict_t *pusher, float movetime );
int SV_PushRotate( edict_t *pusher, float movetime );
void SV_Physics_Pusher( edict_t *ent );
qboolean SV_CheckWater( edict_t *ent );
float SV_RecursiveWaterLevel( vec_t *center, float out, float in, int count );
float SV_Submerged( edict_t *ent );
void SV_Physics_None( edict_t *ent );
void SV_Physics_Follow( edict_t *ent );
void SV_Physics_Noclip( edict_t *ent );
void SV_CheckWaterTransition( edict_t *ent );
void SV_Physics_Toss( edict_t *ent );
void PF_WaterMove( edict_t *pSelf );
void SV_Physics_Step( edict_t *ent );
trace_t SV_Trace_Toss( edict_t *ent, edict_t *ignore );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_PHYS_H
