#ifndef HL_ENGINE_SV_MOVE_H
#define HL_ENGINE_SV_MOVE_H

#include "server_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean SV_StepDirection( edict_t *ent, float yaw, float dist );
qboolean SV_FlyDirection( edict_t *ent, vec_t *direction );
void SV_FixCheckBottom( edict_t *ent );
void SV_NewChaseDir( edict_t *actor, edict_t *enemy, float dist );
qboolean SV_CloseEnough( edict_t *ent, edict_t *goal, float dist );
qboolean SV_ReachedGoal( edict_t *ent, vec_t *vecGoal, float flDist );
void SV_NewChaseDir2( edict_t *actor, vec_t *vecGoal, float dist );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_MOVE_H
