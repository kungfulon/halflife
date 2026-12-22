#ifndef HL_ENGINE_WORLD_H
#define HL_ENGINE_WORLD_H

#include "engine_common.h"
#include "progs.h"
#include "model.h"

#define MOVE_NORMAL 0
#define MOVE_NOMONSTERS 1
#define MOVE_MISSILE 2

typedef struct areanode_s areanode_t;

struct areanode_s
{
	int axis;
	float dist;
	struct areanode_s *children[2];
	link_t trigger_edicts;
	link_t solid_edicts;
};

#ifdef __cplusplus
extern "C" {
#endif

extern areanode_t sv_areanodes[32];
extern int sv_numareanodes;
hull_t *SV_HullForBox( const vec_t *mins, const vec_t *maxs );
void ClearLink( link_t *l );
void RemoveLink( link_t *l );
void InsertLinkBefore( link_t *l, link_t *before );
void SV_SingleClipMoveToEntity( edict_t *ent, const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end, trace_t *trace );
void InsertLinkAfter( link_t *l, link_t *after );
void SV_InitBoxHull( void );
hull_t *SV_HullForBeam( const vec_t *start, const vec_t *end, const vec_t *size );
hull_t *SV_HullForEntity( edict_t *ent, const vec_t *mins, const vec_t *maxs, vec_t *offset );
areanode_t *SV_CreateAreaNode( int depth, vec_t *mins, vec_t *maxs );
int SV_HullPointContents( hull_t *hull, int num, const vec_t *p );
void SV_TouchLinks( edict_t *ent, areanode_t *node );
void SV_FindTouchedLeafs( edict_t *ent, mnode_t *node, int *topnode );
int SV_LinkContents( areanode_t *node, const vec_t *pos );
qboolean SV_RecursiveHullCheck( hull_t *hull, int num, float p1f, float p2f, vec_t *p1, vec_t *p2, trace_t *trace );
void SV_MoveBounds( const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end, vec_t *boxmins, vec_t *boxmaxs );
trace_t SV_MoveNoEnts( const vec_t *start, vec_t *mins, vec_t *maxs, const vec_t *end, int type, edict_t *passedict );
void SV_ClearWorld( void );
void SV_UnlinkEdict( edict_t *ent );
void SV_LinkEdict( edict_t *ent, qboolean touch_triggers );
int SV_PointContents( const vec_t *p );
edict_t *SV_TestEntityPosition( edict_t *ent );
trace_t SV_Move( const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end, int type, edict_t *passedict, qboolean monsterClipBrush );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_WORLD_H
