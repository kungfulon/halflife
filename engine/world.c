#ifdef SW_ENGINE
#define HL_ENGINE_CORE_ONLY
#elif defined( HW_ENGINE )
#define HL_BSP_COLLISION_ONLY
#endif

#include "engine_common.h"
#include "engine_files.h"
#include "conprint.h"
#include "mem.h"
#include "server.h"
#include "cmodel.h"
#include "world.h"
#include "sys.h"
#include "cmd.h"
#include "sv_proto.h"
#include "pr_edict.h"
#include "host.h"
#include "host_cmd.h"
#include "pr_dlls.h"
#include "r_studio.h"
#include "pm_defs.h"
#include "pm_movevars.h"
#include "delta.h"
#include "filter.h"
#include "inst_baseline.h"
#include "cvar.h"
#include "sv_log.h"

typedef struct
{
	vec3_t boxmins, boxmaxs;
	const float *mins, *maxs;
	vec3_t mins2, maxs2;
	const float *start, *end;
	trace_t trace;
	short type;
	short ignoretrans;
	edict_t *passedict;
	qboolean monsterClipBrush;
} moveclip_t;

void ClearLink( link_t *l )
{
	l->prev = l->next = l;
}

void RemoveLink( link_t *l )
{
	l->next->prev = l->prev;
	l->prev->next = l->next;
}

void InsertLinkBefore( link_t *l, link_t *before )
{
	l->next = before;
	l->prev = before->prev;
	l->prev->next = l;
	l->next->prev = l;
}

void InsertLinkAfter( link_t *l, link_t *after )
{
	l->next = after->next;
	l->prev = after;
	l->prev->next = l;
	l->next->prev = l;
}

static hull_t box_hull;
static hull_t beam_hull;
static dclipnode_t box_clipnodes[6];
static mplane_t box_planes[6];
static mplane_t beam_planes[6];

void SV_InitBoxHull( void )
{
	int i, side;

	box_hull.clipnodes = box_clipnodes;
	box_hull.planes = box_planes;
	box_hull.firstclipnode = 0;
	box_hull.lastclipnode = 5;

	beam_hull = box_hull;
	beam_hull.planes = beam_planes;
	for ( i = 0; i < 6; i++ )
	{
		box_clipnodes[i].planenum = i;
		side = i & 1;
		box_clipnodes[i].children[side] = CONTENTS_EMPTY;
		if ( i != 5 )
			box_clipnodes[i].children[side ^ 1] = i + 1;
		else
			box_clipnodes[i].children[side ^ 1] = CONTENTS_SOLID;

		box_planes[i].type = i >> 1;
		box_planes[i].normal[i >> 1] = 1;
		beam_planes[i].type = PLANE_ANYZ;
	}
}

hull_t *SV_HullForBox( const vec_t *mins, const vec_t *maxs )
{
	box_planes[0].dist = maxs[0];
	box_planes[1].dist = mins[0];
	box_planes[2].dist = maxs[1];
	box_planes[3].dist = mins[1];
	box_planes[4].dist = maxs[2];
	box_planes[5].dist = mins[2];
	return &box_hull;
}

#define DotProductAbs( a, b ) (fabs( (a)[0] * (b)[0] ) + fabs( (a)[1] * (b)[1] ) + fabs( (a)[2] * (b)[2] ))

hull_t *SV_HullForBeam( const vec_t *start, const vec_t *end, const vec_t *size )
{
	vec3_t tmp;

	VectorSubtract( end, start, beam_planes[0].normal );
	VectorNormalize( beam_planes[0].normal );
	VectorCopy( beam_planes[0].normal, beam_planes[1].normal );
	beam_planes[0].dist = DotProduct( beam_planes[0].normal, end );
	beam_planes[1].dist = DotProduct( beam_planes[1].normal, start );

	if ( fabs( beam_planes[0].normal[2] ) < 0.9 )
	{
		tmp[2] = 1;
		tmp[0] = tmp[1] = 0;
	}
	else
	{
		tmp[0] = 1;
		tmp[1] = tmp[2] = 0;
	}

	CrossProduct( beam_planes[0].normal, tmp, beam_planes[2].normal );
	VectorNormalize( beam_planes[2].normal );
	VectorCopy( beam_planes[2].normal, beam_planes[3].normal );
	VectorAdd( start, beam_planes[2].normal, tmp );
	beam_planes[2].dist = DotProduct( beam_planes[2].normal, tmp );
	VectorSubtract( start, beam_planes[3].normal, tmp );
	beam_planes[3].dist = DotProduct( beam_planes[3].normal, tmp );

	CrossProduct( beam_planes[2].normal, beam_planes[0].normal, beam_planes[4].normal );
	VectorNormalize( beam_planes[4].normal );
	VectorCopy( beam_planes[4].normal, beam_planes[5].normal );
	VectorAdd( start, beam_planes[4].normal, tmp );
	beam_planes[4].dist = DotProduct( beam_planes[4].normal, tmp );
	VectorSubtract( start, beam_planes[5].normal, tmp );
	beam_planes[5].dist = DotProduct( beam_planes[5].normal, tmp );

	beam_planes[0].dist += DotProductAbs( beam_planes[0].normal, size );
	beam_planes[1].dist -= DotProductAbs( beam_planes[1].normal, size );
	beam_planes[2].dist += DotProductAbs( beam_planes[2].normal, size );
	beam_planes[3].dist -= DotProductAbs( beam_planes[3].normal, size );
	beam_planes[4].dist += DotProductAbs( beam_planes[4].normal, size );
	beam_planes[5].dist -= DotProductAbs( beam_planes[5].normal, size );

	return &beam_hull;
}

struct hull_s *SV_HullForBsp( edict_t *ent, const vec_t *mins, const vec_t *maxs, vec_t *offset )
{
	model_t *model;
	hull_t *hull;
	vec3_t size;

	model = sv.models[ent->v.modelindex];
	if ( !model )
		Sys_Error( "Hit a %s with no model (%s)", pr_strings + ent->v.classname, pr_strings + ent->v.model );
	if ( !model || model->type != mod_brush )
	{
		Sys_Error( "Hit a %s with no model (%s)", pr_strings + ent->v.classname, pr_strings + ent->v.model );
		Sys_Error( "MOVETYPE_PUSH with a non bsp model" );
	}

	VectorSubtract( maxs, mins, size );
	if ( size[0] <= 8 )
	{
		hull = &model->hulls[0];
		VectorCopy( hull->clip_mins, offset );
	}
	else
	{
		if ( size[0] <= 36 && size[2] <= 36 )
			hull = &model->hulls[3];
		else if ( size[0] <= 36 )
			hull = &model->hulls[1];
		else
			hull = &model->hulls[2];

		VectorSubtract( hull->clip_mins, mins, offset );
	}
	VectorAdd( offset, ent->v.origin, offset );
	return hull;
}

hull_t *SV_HullForEntity( edict_t *ent, const vec_t *mins, const vec_t *maxs, vec_t *offset )
{
	vec3_t hullmins, hullmaxs;
	hull_t *hull;

	if ( ent->v.solid == SOLID_BSP )
	{
		if ( ent->v.movetype != MOVETYPE_PUSH && ent->v.movetype != MOVETYPE_PUSHSTEP )
			Sys_Error( "SOLID_BSP without MOVETYPE_PUSH" );
		hull = SV_HullForBsp( ent, mins, maxs, offset );
	}
	else
	{
		VectorSubtract( ent->v.mins, maxs, hullmins );
		VectorSubtract( ent->v.maxs, mins, hullmaxs );
		hull = SV_HullForBox( hullmins, hullmaxs );
		VectorCopy( ent->v.origin, offset );
	}
	return hull;
}

#define AREA_DEPTH 4
#define AREA_NODES 32

areanode_t sv_areanodes[AREA_NODES];
int sv_numareanodes;

areanode_t *SV_CreateAreaNode( int depth, vec_t *mins, vec_t *maxs )
{
	areanode_t *anode;
	vec3_t size;
	vec3_t mins1, maxs1, mins2, maxs2;

	anode = &sv_areanodes[sv_numareanodes];
	sv_numareanodes++;
	ClearLink( &anode->trigger_edicts );
	ClearLink( &anode->solid_edicts );
	if ( depth == AREA_DEPTH )
	{
		anode->axis = -1;
		anode->children[0] = anode->children[1] = NULL;
		return anode;
	}

	VectorSubtract( maxs, mins, size );
	if ( size[0] > size[1] )
		anode->axis = 0;
	else
		anode->axis = 1;
	anode->dist = 0.5 * (maxs[anode->axis] + mins[anode->axis]);

	VectorCopy( mins, mins1 );
	VectorCopy( mins, mins2 );
	VectorCopy( maxs, maxs1 );
	VectorCopy( maxs, maxs2 );
	maxs1[anode->axis] = mins2[anode->axis] = anode->dist;
	anode->children[0] = SV_CreateAreaNode( depth + 1, mins2, maxs2 );
	anode->children[1] = SV_CreateAreaNode( depth + 1, mins1, maxs1 );
	return anode;
}

void SV_ClearWorld( void )
{
	SV_InitBoxHull();
	Q_memset( sv_areanodes, 0, sizeof( sv_areanodes ) );
	sv_numareanodes = 0;
	SV_CreateAreaNode( 0, sv.worldmodel->mins, sv.worldmodel->maxs );
}

void SV_UnlinkEdict( edict_t *ent )
{
	if ( !ent->area.prev )
		return;
	RemoveLink( &ent->area );
	ent->area.prev = ent->area.next = NULL;
}

void SV_TouchLinks( edict_t *ent, areanode_t *node )
{
	link_t *l, *next;
	edict_t *touch;
	model_t *pModel;

	for ( l = node->trigger_edicts.next; l != &node->trigger_edicts; l = next )
	{
		next = l->next;
		touch = EDICT_FROM_AREA( l );
		if ( touch == ent )
			continue;

		if ( touch->v.groupinfo && ent->v.groupinfo )
		{
			if ( g_groupop == 0 )
			{
				if ( !(touch->v.groupinfo & ent->v.groupinfo) )
					continue;
			}
			else if ( g_groupop == 1 )
			{
				if ( touch->v.groupinfo & ent->v.groupinfo )
					continue;
			}
		}

		if ( touch->v.solid != SOLID_TRIGGER )
			continue;
		if ( ent->v.absmin[0] > touch->v.absmax[0] ||
			 ent->v.absmin[1] > touch->v.absmax[1] ||
			 ent->v.absmin[2] > touch->v.absmax[2] ||
			 ent->v.absmax[0] < touch->v.absmin[0] ||
			 ent->v.absmax[1] < touch->v.absmin[1] ||
			 ent->v.absmax[2] < touch->v.absmin[2] )
			continue;

		pModel = sv.models[touch->v.modelindex];
		if ( pModel && pModel->type == mod_brush )
		{
			int contents;
			hull_t *hull;
			vec3_t offset, localPosition;

			hull = SV_HullForBsp( touch, ent->v.mins, ent->v.maxs, offset );
			VectorSubtract( ent->v.origin, offset, localPosition );
			contents = SV_HullPointContents( hull, hull->firstclipnode, localPosition );
			if ( contents != CONTENTS_SOLID )
				continue;
		}

		gGlobalVariables.time = sv.time;
		gEntityInterface.pfnTouch( touch, ent );
	}

	if ( node->axis == -1 )
		return;
	if ( ent->v.absmax[node->axis] > node->dist )
		SV_TouchLinks( ent, node->children[0] );
	if ( ent->v.absmin[node->axis] < node->dist )
		SV_TouchLinks( ent, node->children[1] );
}

void SV_FindTouchedLeafs( edict_t *ent, mnode_t *node, int *topnode )
{
	mplane_t *splitplane;
	mleaf_t *leaf;
	int sides, leafnum;

	if ( node->contents == CONTENTS_SOLID )
		return;
	if ( node->contents < 0 )
	{
		if ( ent->num_leafs >= MAX_ENT_LEAFS )
		{
			ent->num_leafs = MAX_ENT_LEAFS + 1;
			return;
		}

		leaf = (mleaf_t *)node;
		leafnum = leaf - sv.worldmodel->leafs - 1;
		ent->leafnums[ent->num_leafs] = leafnum;
		ent->num_leafs++;
		return;
	}

	splitplane = node->plane;
	sides = BOX_ON_PLANE_SIDE( ent->v.absmin, ent->v.absmax, splitplane );
	if ( sides == 3 && *topnode == -1 )
		*topnode = node - sv.worldmodel->nodes;

	if ( sides & 1 )
		SV_FindTouchedLeafs( ent, node->children[0], topnode );
	if ( sides & 2 )
		SV_FindTouchedLeafs( ent, node->children[1], topnode );
}

void SV_LinkEdict( edict_t *ent, qboolean touch_triggers )
{
	static int iTouchLinkSemaphore;
	areanode_t *node;
	int topnode;

	if ( ent->area.prev )
		SV_UnlinkEdict( ent );
	if ( ent == sv.edicts )
		return;
	if ( ent->free )
		return;

	gEntityInterface.pfnSetAbsBox( ent );
	if ( ent->v.movetype == MOVETYPE_FOLLOW && ent->v.aiment )
	{
		ent->headnode = ent->v.aiment->headnode;
		ent->num_leafs = ent->v.aiment->num_leafs;
		Q_memcpy( ent->leafnums, ent->v.aiment->leafnums, sizeof( ent->leafnums ) );
	}
	else
	{
		topnode = -1;
		ent->num_leafs = 0;
		ent->headnode = -1;
		if ( ent->v.modelindex )
		{
			SV_FindTouchedLeafs( ent, sv.worldmodel->nodes, &topnode );
			if ( ent->num_leafs > MAX_ENT_LEAFS )
			{
				ent->headnode = topnode;
				ent->num_leafs = 0;
				Q_memset( ent->leafnums, 0xff, sizeof( ent->leafnums ) );
			}
		}
	}

	if ( ent->v.solid == SOLID_NOT && ent->v.skin >= CONTENTS_EMPTY )
		return;
	if ( ent->v.solid == SOLID_BSP )
	{
		model_t *model = sv.models[ent->v.modelindex];
		if ( !model && !Q_strlen( pr_strings + ent->v.model ) )
		{
			Con_DPrintf( "Inserted %s with no model\n", pr_strings + ent->v.classname );
			return;
		}
	}

	node = sv_areanodes;
	while ( node->axis != -1 )
	{
		if ( ent->v.absmin[node->axis] > node->dist )
			node = node->children[0];
		else if ( ent->v.absmax[node->axis] < node->dist )
			node = node->children[1];
		else
			break;
	}

	if ( ent->v.solid == SOLID_TRIGGER )
		InsertLinkBefore( &ent->area, &node->trigger_edicts );
	else
		InsertLinkBefore( &ent->area, &node->solid_edicts );

	if ( touch_triggers && !iTouchLinkSemaphore )
	{
		iTouchLinkSemaphore = 1;
		SV_TouchLinks( ent, sv_areanodes );
		iTouchLinkSemaphore = 0;
	}
}

int SV_HullPointContents( hull_t *hull, int num, const vec_t *p )
{
	float d;
	dclipnode_t *node;
	mplane_t *plane;

	while ( num >= 0 )
	{
		if ( num < hull->firstclipnode || num > hull->lastclipnode )
			Sys_Error( "SV_HullPointContents: bad node number" );

		node = &hull->clipnodes[num];
		plane = &hull->planes[node->planenum];
		if ( plane->type < 3 )
			d = p[plane->type] - plane->dist;
		else
			d = DotProduct( plane->normal, p ) - plane->dist;

		if ( d < 0 )
			num = node->children[1];
		else
			num = node->children[0];
	}
	return num;
}

int SV_LinkContents( areanode_t *node, const vec_t *pos )
{
	link_t *l, *next;
	edict_t *touch;
	int contents;
	hull_t *hull;
	vec3_t offset, localPosition;
	model_t *pModel;

	for ( l = node->solid_edicts.next; l != &node->solid_edicts; l = next )
	{
		next = l->next;
		touch = EDICT_FROM_AREA( l );
		if ( touch->v.solid != SOLID_NOT )
			continue;

		if ( touch->v.groupinfo )
		{
			if ( g_groupop == 0 )
			{
				if ( !(touch->v.groupinfo & g_groupmask) )
					continue;
			}
			else if ( g_groupop == 1 )
			{
				if ( touch->v.groupinfo & g_groupmask )
					continue;
			}
		}

		pModel = sv.models[touch->v.modelindex];
		if ( !pModel || pModel->type != mod_brush )
			continue;

		if ( pos[0] > touch->v.absmax[0] ||
			 pos[1] > touch->v.absmax[1] ||
			 pos[2] > touch->v.absmax[2] ||
			 pos[0] < touch->v.absmin[0] ||
			 pos[1] < touch->v.absmin[1] ||
			 pos[2] < touch->v.absmin[2] )
			continue;

		if ( touch->v.skin < -100 || touch->v.skin > 100 )
			Con_DPrintf( "Invalid contents on trigger field: %s\n", pr_strings + touch->v.classname );

		hull = SV_HullForBsp( touch, vec3_origin, vec3_origin, offset );
		VectorSubtract( pos, offset, localPosition );
		contents = SV_HullPointContents( hull, hull->firstclipnode, localPosition );
		if ( contents == CONTENTS_EMPTY )
			continue;
		return touch->v.skin;
	}

	if ( node->axis == -1 )
		return CONTENTS_EMPTY;
	if ( pos[node->axis] > node->dist )
		return SV_LinkContents( node->children[0], pos );
	if ( pos[node->axis] < node->dist )
		return SV_LinkContents( node->children[1], pos );
	return CONTENTS_EMPTY;
}

int SV_PointContents( const vec_t *p )
{
	int cont, entityContents;

	cont = SV_HullPointContents( &sv.worldmodel->hulls[0], 0, p );
	if ( cont <= CONTENTS_CURRENT_0 && cont >= CONTENTS_CURRENT_DOWN )
		cont = CONTENTS_WATER;

	if ( cont == CONTENTS_SOLID )
		return cont;

	entityContents = SV_LinkContents( sv_areanodes, p );
	if ( entityContents != CONTENTS_EMPTY )
		return entityContents;
	return cont;
}

edict_t *SV_TestEntityPosition( edict_t *ent )
{
	trace_t trace;
	qboolean monsterClip = (ent->v.flags & FL_MONSTERCLIP) != 0;

	trace = SV_Move( ent->v.origin, ent->v.mins, ent->v.maxs, ent->v.origin, 0, ent, monsterClip );
	if ( trace.startsolid )
	{
		SV_SetGlobalTrace( &trace );
		return trace.ent;
	}
	return NULL;
}

#define DIST_EPSILON 0.03125

qboolean SV_RecursiveHullCheck( hull_t *hull, int num, float p1f, float p2f, vec_t *p1, vec_t *p2, trace_t *trace )
{
	dclipnode_t *node;
	mplane_t *plane;
	float t1, t2, frac;
	int i;
	vec3_t mid;
	int side;
	float midf;

	if ( num < 0 )
	{
		if ( num != CONTENTS_SOLID )
		{
			trace->allsolid = false;
			if ( num == CONTENTS_EMPTY )
				trace->inopen = true;
			else if ( num != CONTENTS_TRANSLUCENT )
				trace->inwater = true;
		}
		else
			trace->startsolid = true;
		return true;
	}

	if ( num < hull->firstclipnode || num > hull->lastclipnode || !hull->planes )
		Sys_Error( "SV_RecursiveHullCheck: bad node number" );

	node = &hull->clipnodes[num];
	plane = &hull->planes[node->planenum];
	if ( plane->type < 3 )
	{
		t1 = p1[plane->type] - plane->dist;
		t2 = p2[plane->type] - plane->dist;
	}
	else
	{
		t1 = DotProduct( plane->normal, p1 ) - plane->dist;
		t2 = DotProduct( plane->normal, p2 ) - plane->dist;
	}

	if ( t1 >= 0 && t2 >= 0 )
		return SV_RecursiveHullCheck( hull, node->children[0], p1f, p2f, p1, p2, trace );
	if ( t1 < 0 && t2 < 0 )
		return SV_RecursiveHullCheck( hull, node->children[1], p1f, p2f, p1, p2, trace );

	if ( t1 < 0 )
		frac = ( t1 + DIST_EPSILON ) / ( t1 - t2 );
	else
		frac = ( t1 - DIST_EPSILON ) / ( t1 - t2 );

	if ( frac < 0 )
		frac = 0;
	if ( frac > 1 )
		frac = 1;

	if ( IS_NAN( frac ) )
		return false;

	midf = p1f + ( p2f - p1f ) * frac;
	for ( i = 0; i < 3; i++ )
		mid[i] = p1[i] + ( p2[i] - p1[i] ) * frac;

	side = t1 < 0;
	if ( !SV_RecursiveHullCheck( hull, node->children[side], p1f, midf, p1, mid, trace ) )
		return false;

	if ( SV_HullPointContents( hull, node->children[side ^ 1], mid ) != CONTENTS_SOLID )
		return SV_RecursiveHullCheck( hull, node->children[side ^ 1], midf, p2f, mid, p2, trace );

	if ( trace->allsolid )
		return false;

	if ( !side )
	{
		VectorCopy( plane->normal, trace->plane.normal );
		trace->plane.dist = plane->dist;
	}
	else
	{
		VectorSubtract( vec3_origin, plane->normal, trace->plane.normal );
		trace->plane.dist = -plane->dist;
	}

	while ( SV_HullPointContents( hull, hull->firstclipnode, mid ) == CONTENTS_SOLID )
	{
		frac -= 0.1;
		if ( frac < 0 )
		{
			trace->fraction = midf;
			VectorCopy( mid, trace->endpos );
			Con_DPrintf( "backup past 0\n" );
			return false;
		}
		midf = p1f + ( p2f - p1f ) * frac;
		for ( i = 0; i < 3; i++ )
			mid[i] = p1[i] + ( p2[i] - p1[i] ) * frac;
	}

	trace->fraction = midf;
	VectorCopy( mid, trace->endpos );
	return false;
}

void SV_SingleClipMoveToEntity( edict_t *ent, const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end, trace_t *trace )
{
	vec3_t offset, start_l, end_l;
	hull_t *hull;
	model_t *pmodel;
	int numhulls, i;
	int rotated;
	int idx;

	if ( !trace || !ent )
		return;

	Q_memset( trace, 0, sizeof( *trace ) );
	trace->fraction = 1;
	trace->allsolid = true;
	VectorCopy( end, trace->endpos );

	idx = ent->v.modelindex;
	pmodel = idx >= 0 ? sv.models[idx] : NULL;
	if ( pmodel && pmodel->type == mod_studio )
		hull = SV_HullForStudioModel( ent, mins, maxs, offset, &numhulls );
	else
	{
		hull = SV_HullForEntity( ent, mins, maxs, offset );
		numhulls = 1;
	}

	VectorSubtract( start, offset, start_l );
	VectorSubtract( end, offset, end_l );
	rotated = ent->v.solid == SOLID_BSP && (ent->v.angles[0] || ent->v.angles[1] || ent->v.angles[2]);
	if ( rotated )
	{
		vec3_t forward, right, up;
		vec3_t temp;

		AngleVectors( ent->v.angles, forward, right, up );

		VectorCopy( start_l, temp );
		start_l[0] = DotProduct( forward, temp );
		start_l[1] = -DotProduct( right, temp );
		start_l[2] = DotProduct( up, temp );

		VectorCopy( end_l, temp );
		end_l[0] = DotProduct( forward, temp );
		end_l[1] = -DotProduct( right, temp );
		end_l[2] = DotProduct( up, temp );
	}

	if ( numhulls == 1 )
		SV_RecursiveHullCheck( hull, hull->firstclipnode, 0, 1, start_l, end_l, trace );
	else
	{
		int closest = 0;
		trace_t testtrace;

		for ( i = 0; i < numhulls; i++ )
		{
			Q_memset( &testtrace, 0, sizeof( testtrace ) );
			testtrace.fraction = 1;
			testtrace.allsolid = true;
			VectorCopy( end, testtrace.endpos );

			SV_RecursiveHullCheck( &hull[i], hull[i].firstclipnode, 0, 1, start_l, end_l, &testtrace );
			if ( !i || testtrace.allsolid || testtrace.startsolid || testtrace.fraction < trace->fraction )
			{
				if ( trace->startsolid )
				{
					*trace = testtrace;
					trace->startsolid = true;
				}
				else
					*trace = testtrace;
				closest = i;
			}
		}
		trace->hitgroup = SV_HitgroupForStudioHull( closest );
	}

	if ( trace->fraction != 1 )
	{
		if ( rotated )
		{
			vec3_t forward, right, up;
			vec3_t temp;

			AngleVectorsTranspose( ent->v.angles, forward, right, up );
			VectorCopy( trace->plane.normal, temp );
			trace->plane.normal[0] = DotProduct( forward, temp );
			trace->plane.normal[1] = DotProduct( right, temp );
			trace->plane.normal[2] = DotProduct( up, temp );
		}
		trace->endpos[0] = start[0] + trace->fraction * (end[0] - start[0]);
		trace->endpos[1] = start[1] + trace->fraction * (end[1] - start[1]);
		trace->endpos[2] = start[2] + trace->fraction * (end[2] - start[2]);
	}

	if ( trace->fraction < 1 || trace->startsolid )
		trace->ent = ent;
}

trace_t SV_ClipMoveToEntity( edict_t *ent, const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end )
{
	trace_t goodtrace;
	SV_SingleClipMoveToEntity( ent, start, mins, maxs, end, &goodtrace );
	return goodtrace;
}

void SV_ClipToLinks( areanode_t *node, moveclip_t *clip )
{
	link_t *l, *next;
	edict_t *touch;
	trace_t trace;

	for ( l = node->solid_edicts.next; l != &node->solid_edicts; l = next )
	{
		next = l->next;
		touch = EDICT_FROM_AREA( l );

		if ( touch->v.groupinfo && clip->passedict && clip->passedict->v.groupinfo )
		{
			if ( g_groupop == 0 )
			{
				if ( !(touch->v.groupinfo & clip->passedict->v.groupinfo) )
					continue;
			}
			else if ( g_groupop == 1 )
			{
				if ( touch->v.groupinfo & clip->passedict->v.groupinfo )
					continue;
			}
		}

		if ( touch->v.solid == SOLID_NOT )
			continue;
		if ( touch == clip->passedict )
			continue;
		if ( touch->v.solid == SOLID_TRIGGER )
			Sys_Error( "Trigger in clipping list" );

		if ( gNewDLLFunctions.pfnShouldCollide )
		{
			if ( !gNewDLLFunctions.pfnShouldCollide( touch, clip->passedict ) )
				continue;
		}

		if ( touch->v.solid == SOLID_BSP )
		{
			if ( (touch->v.flags & FL_MONSTERCLIP) && !clip->monsterClipBrush )
				continue;
		}
		else if ( clip->type == MOVE_NOMONSTERS && touch->v.movetype != MOVETYPE_PUSHSTEP )
			continue;

		if ( clip->ignoretrans && touch->v.rendermode != kRenderNormal && !(touch->v.flags & FL_WORLDBRUSH) )
			continue;

		if ( clip->boxmins[0] > touch->v.absmax[0] ||
			 clip->boxmins[1] > touch->v.absmax[1] ||
			 clip->boxmins[2] > touch->v.absmax[2] ||
			 clip->boxmaxs[0] < touch->v.absmin[0] ||
			 clip->boxmaxs[1] < touch->v.absmin[1] ||
			 clip->boxmaxs[2] < touch->v.absmin[2] )
			continue;

		if ( touch->v.solid != SOLID_SLIDEBOX && !SV_CheckSphereIntersection( touch, clip->start, clip->end ) )
			continue;

		if ( clip->passedict && clip->passedict->v.size[0] && !touch->v.size[0] )
			continue;

		if ( clip->trace.allsolid )
			return;

		if ( clip->passedict )
		{
			if ( touch->v.owner == clip->passedict )
				continue;
			if ( clip->passedict->v.owner == touch )
				continue;
		}

		if ( touch->v.flags & FL_MONSTER )
			trace = SV_ClipMoveToEntity( touch, clip->start, clip->mins2, clip->maxs2, clip->end );
		else
			trace = SV_ClipMoveToEntity( touch, clip->start, clip->mins, clip->maxs, clip->end );

		if ( trace.allsolid || trace.startsolid || trace.fraction < clip->trace.fraction )
		{
			trace.ent = touch;
			if ( clip->trace.startsolid )
			{
				clip->trace = trace;
				clip->trace.startsolid = true;
			}
			else
				clip->trace = trace;
		}
	}

	if ( node->axis == -1 )
		return;
	if ( clip->boxmaxs[node->axis] > node->dist )
		SV_ClipToLinks( node->children[0], clip );
	if ( clip->boxmins[node->axis] < node->dist )
		SV_ClipToLinks( node->children[1], clip );
}

void SV_ClipToWorldbrush( areanode_t *node, moveclip_t *clip )
{
	link_t *l, *next;
	edict_t *touch;
	trace_t trace;

	for ( l = node->solid_edicts.next; l != &node->solid_edicts; l = next )
	{
		next = l->next;
		touch = EDICT_FROM_AREA( l );

		if ( touch->v.solid != SOLID_BSP )
			continue;
		if ( touch == clip->passedict )
			continue;
		if ( !(touch->v.flags & FL_WORLDBRUSH) )
			continue;

		if ( clip->boxmins[0] > touch->v.absmax[0] ||
			 clip->boxmins[1] > touch->v.absmax[1] ||
			 clip->boxmins[2] > touch->v.absmax[2] ||
			 clip->boxmaxs[0] < touch->v.absmin[0] ||
			 clip->boxmaxs[1] < touch->v.absmin[1] ||
			 clip->boxmaxs[2] < touch->v.absmin[2] )
			continue;

		if ( clip->trace.allsolid )
			return;

		trace = SV_ClipMoveToEntity( touch, clip->start, clip->mins, clip->maxs, clip->end );

		if ( trace.allsolid || trace.startsolid || trace.fraction < clip->trace.fraction )
		{
			trace.ent = touch;
			if ( clip->trace.startsolid )
			{
				clip->trace = trace;
				clip->trace.startsolid = true;
			}
			else
				clip->trace = trace;
		}
	}

	if ( node->axis == -1 )
		return;
	if ( clip->boxmaxs[node->axis] > node->dist )
		SV_ClipToWorldbrush( node->children[0], clip );
	if ( clip->boxmins[node->axis] < node->dist )
		SV_ClipToWorldbrush( node->children[1], clip );
}

void SV_MoveBounds( const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end, vec_t *boxmins, vec_t *boxmaxs )
{
	int i;
	for ( i = 0; i < 3; i++ )
	{
		if ( end[i] > start[i] )
		{
			boxmins[i] = start[i] + mins[i] - 1;
			boxmaxs[i] = end[i] + maxs[i] + 1;
		}
		else
		{
			boxmins[i] = end[i] + mins[i] - 1;
			boxmaxs[i] = start[i] + maxs[i] + 1;
		}
	}
}

trace_t SV_MoveNoEnts( const vec_t *start, vec_t *mins, vec_t *maxs, const vec_t *end, int type, edict_t *passedict )
{
	moveclip_t clip;
	vec3_t worldEndPoint;
	float worldFraction;

	Q_memset( &clip, 0, sizeof( clip ) );
	clip.trace = SV_ClipMoveToEntity( sv.edicts, start, mins, maxs, end );
	if ( clip.trace.fraction == 0 )
		return clip.trace;

	VectorCopy( clip.trace.endpos, worldEndPoint );
	worldFraction = clip.trace.fraction;
	clip.trace.fraction = 1;
	clip.start = start;
	clip.end = worldEndPoint;
	clip.mins = mins;
	clip.maxs = maxs;
	clip.type = type & 0xff;
	clip.ignoretrans = type >> 8;
	clip.passedict = passedict;
	clip.monsterClipBrush = false;

	VectorCopy( mins, clip.mins2 );
	VectorCopy( maxs, clip.maxs2 );

	SV_MoveBounds( start, clip.mins2, clip.maxs2, worldEndPoint, clip.boxmins, clip.boxmaxs );
	SV_ClipToWorldbrush( sv_areanodes, &clip );
	gGlobalVariables.trace_ent = clip.trace.ent;
	clip.trace.fraction *= worldFraction;
	return clip.trace;
}

trace_t SV_Move( const vec_t *start, const vec_t *mins, const vec_t *maxs, const vec_t *end, int type, edict_t *passedict, qboolean monsterClipBrush )
{
	moveclip_t clip;
	int i;
	vec3_t worldEndPoint;
	float worldFraction;

	Q_memset( &clip, 0, sizeof( clip ) );
	clip.trace = SV_ClipMoveToEntity( sv.edicts, start, mins, maxs, end );
	if ( clip.trace.fraction == 0 )
		return clip.trace;

	VectorCopy( clip.trace.endpos, worldEndPoint );
	worldFraction = clip.trace.fraction;
	clip.trace.fraction = 1;
	clip.start = start;
	clip.end = worldEndPoint;
	clip.mins = mins;
	clip.maxs = maxs;
	clip.type = type & 0xff;
	clip.ignoretrans = type >> 8;
	clip.passedict = passedict;
	clip.monsterClipBrush = monsterClipBrush;

	if ( type == MOVE_MISSILE )
	{
		for ( i = 0; i < 3; i++ )
		{
			clip.mins2[i] = -15;
			clip.maxs2[i] = 15;
		}
	}
	else
	{
		VectorCopy( mins, clip.mins2 );
		VectorCopy( maxs, clip.maxs2 );
	}

	SV_MoveBounds( start, clip.mins2, clip.maxs2, worldEndPoint, clip.boxmins, clip.boxmaxs );
	SV_ClipToLinks( sv_areanodes, &clip );
	gGlobalVariables.trace_ent = clip.trace.ent;
	clip.trace.fraction *= worldFraction;
	return clip.trace;
}
