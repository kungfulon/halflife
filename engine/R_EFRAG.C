#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "entity_types.h"
#include "sys.h"
#include "conprint.h"

mnode_t *r_pefragtopnode;
efrag_t **lastlink;
vec3_t r_emins;
vec3_t r_emaxs;
cl_entity_t *r_addent;

void R_RemoveEfrags( cl_entity_t *ent )
{
	efrag_t *ef, *old, *walk;
	efrag_t **prev;

	ef = ent->efrag;
	while ( ef )
	{
		prev = &ef->leaf->efrags;
		while ( (walk = *prev) != NULL )
		{
			if ( walk == ef )
			{
				*prev = ef->leafnext;
				break;
			}
			prev = &walk->leafnext;
		}
		old = ef;
		ef = ef->entnext;
		old->entnext = cl.free_efrags;
		cl.free_efrags = old;
	}
	ent->efrag = NULL;
}

void R_SplitEntityOnNode( mnode_t *node )
{
	efrag_t *ef;
	mplane_t *splitplane;
	mleaf_t *leaf;
	int sides;

	if ( node->contents == CONTENTS_SOLID )
		return;
	if ( node->contents < 0 )
	{
		if ( !r_pefragtopnode )
			r_pefragtopnode = node;
		ef = cl.free_efrags;
		if ( !ef )
		{
			Con_Printf( "Too many efrags!\n" );
			return;
		}
		cl.free_efrags = ef->entnext;
		ef->entity = r_addent;
		*lastlink = ef;
		ef->entnext = NULL;
		lastlink = &ef->entnext;
		leaf = (mleaf_t *)node;
		ef->leaf = leaf;
		ef->leafnext = leaf->efrags;
		leaf->efrags = ef;
		return;
	}

	splitplane = node->plane;
	sides = BOX_ON_PLANE_SIDE( r_emins, r_emaxs, splitplane );
	if ( sides == 3 && !r_pefragtopnode )
		r_pefragtopnode = node;
	if ( sides & 1 )
		R_SplitEntityOnNode( node->children[0] );
	if ( sides & 2 )
		R_SplitEntityOnNode( node->children[1] );
}

void R_SplitEntityOnNode2( mnode_t *node )
{
	mplane_t *splitplane;
	int sides;

	if ( node->visframe != r_visframecount )
		return;
	if ( node->contents < 0 )
	{
		if ( node->contents != CONTENTS_SOLID )
			r_pefragtopnode = node;
		return;
	}

	splitplane = node->plane;
	sides = BOX_ON_PLANE_SIDE( r_emins, r_emaxs, splitplane );
	if ( sides == 3 )
	{
		r_pefragtopnode = node;
		return;
	}
	if ( sides & 1 )
		R_SplitEntityOnNode2( node->children[0] );
	else
		R_SplitEntityOnNode2( node->children[1] );
}

void R_AddEfrags( cl_entity_t *ent )
{
	model_t *entmodel;
	int i;
	entmodel = ent->model;
	if ( !entmodel )
		return;

	if ( ent == cl_entities )
		return;

	r_addent = ent;
	lastlink = &ent->efrag;
	r_pefragtopnode = NULL;
	for ( i = 0; i < 3; i++ )
	{
		r_emins[i] = ent->origin[i] + entmodel->mins[i];
		r_emaxs[i] = ent->origin[i] + entmodel->maxs[i];
	}
	R_SplitEntityOnNode( cl.worldmodel->nodes );
	ent->topnode = r_pefragtopnode;
}

void R_StoreEfrags( efrag_t **ppefrag )
{
	cl_entity_t *pent;
	model_t *clmodel;
	efrag_t *pefrag;

	while ( (pefrag = *ppefrag) != NULL )
	{
		pent = pefrag->entity;
		clmodel = pent->model;
		switch ( clmodel->type )
		{
		case mod_alias:
		case mod_brush:
		case mod_sprite:
		case mod_studio:
			if ( pent->visframe != r_framecount )
			{
				if ( ClientDLL_AddEntity( ET_FRAGMENTED, pent ) )
					pent->visframe = r_framecount;
			}
			ppefrag = &pefrag->leafnext;
			break;
		default:
			Sys_Error( "R_StoreEfrags: Bad entity type %d\n", clmodel->type );
		}
	}
}
