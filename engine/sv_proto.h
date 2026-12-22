#ifndef HL_ENGINE_SV_PROTO_H
#define HL_ENGINE_SV_PROTO_H

#include "world.h"

#ifdef __cplusplus
extern "C" {
#endif

struct hull_s *SV_HullForBsp( edict_t *ent, const vec_t *mins, const vec_t *maxs, vec_t *offset );
qboolean SV_movetest( edict_t *ent, vec_t *move, qboolean relink );
trace_t SV_ClipMoveToEntity( edict_t *ent, const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end );
void SV_SetGlobalTrace( trace_t *ptrace );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_PROTO_H
