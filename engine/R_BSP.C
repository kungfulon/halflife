#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "render.h"
#include "sys.h"
#include "conprint.h"

#define MAX_BMODEL_VERTS 500
#define MAX_BMODEL_EDGES 1000
#define MAX_BTOF_POLYS 5000
#define BACKFACE_EPSILON 0.01

qboolean insubmodel;
cl_entity_t *currententity;
vec3_t modelorg;
vec3_t base_modelorg;
vec3_t r_entorigin;
float entity_rotation[3][3];
vec3_t r_worldmodelorg;
int r_currentbkey;
static mvertex_t *pbverts;
static bedge_t *pbedges;
static int numbverts;
static int numbedges;
static mvertex_t *pfrontenter;
static mvertex_t *pfrontexit;
static qboolean makeclippededge;

void R_EntityRotate( vec_t *vec )
{
	vec3_t tvec;

	VectorCopy(vec, tvec);
	vec[0] = DotProduct(entity_rotation[0], tvec);
	vec[1] = DotProduct(entity_rotation[1], tvec);
	vec[2] = DotProduct(entity_rotation[2], tvec);
}

void R_RotateBmodel( void )
{
	float angle;
	float sr, sp, sy, cr, cp, cy;

	angle = currententity->angles[1] * (M_PI * 2 / 360);
	sy = sin(angle);
	cy = cos(angle);
	angle = currententity->angles[0] * (M_PI * 2 / 360);
	sp = sin(angle);
	cp = cos(angle);
	angle = currententity->angles[2] * (M_PI * 2 / 360);
	sr = sin(angle);
	cr = cos(angle);

	entity_rotation[0][0] = cp * cy;
	entity_rotation[0][1] = cp * sy;
	entity_rotation[0][2] = -sp;
	entity_rotation[1][0] = sr * sp * cy + cr * -sy;
	entity_rotation[1][1] = sr * sp * sy + cr * cy;
	entity_rotation[1][2] = sr * cp;
	entity_rotation[2][0] = cr * sp * cy + sr * sy;
	entity_rotation[2][1] = cr * sp * sy + -sr * cy;
	entity_rotation[2][2] = cr * cp;

	R_EntityRotate(modelorg);
	R_EntityRotate(vpn);
	R_EntityRotate(vright);
	R_EntityRotate(vup);
	R_TransformFrustum();
}

void R_RecursiveClipBPoly( bedge_t *pedges, mnode_t *pnode, msurface_t *psurf )
{
	bedge_t *psideedges[2], *pnextedge, *ptedge;
	int i, side, lastside;
	float dist, frac, lastdist;
	mplane_t *splitplane, tplane;
	mvertex_t *pvert, *plastvert, *ptvert;
	mnode_t *pn;

	psideedges[0] = psideedges[1] = NULL;
	makeclippededge = false;

	splitplane = pnode->plane;
	tplane.dist = splitplane->dist - DotProduct(r_entorigin, splitplane->normal);
	VectorCopy(splitplane->normal, tplane.normal);
	R_EntityRotate(tplane.normal);

	for ( ; pedges; pedges = pnextedge )
	{
		pnextedge = pedges->pnext;
		plastvert = pedges->v[0];
		lastdist = DotProduct(plastvert->position, tplane.normal) - tplane.dist;
		lastside = (lastdist > 0) ? 0 : 1;
		pvert = pedges->v[1];
		dist = DotProduct(pvert->position, tplane.normal) - tplane.dist;
		side = (dist > 0) ? 0 : 1;

		if ( side != lastside )
		{
			if ( numbverts >= MAX_BMODEL_VERTS )
			{
				Con_Printf("Out of verts for bmodel\n");
				return;
			}

			frac = lastdist / (lastdist - dist);
			ptvert = &pbverts[numbverts++];
			ptvert->position[0] = plastvert->position[0] +
				frac * (pvert->position[0] - plastvert->position[0]);
			ptvert->position[1] = plastvert->position[1] +
				frac * (pvert->position[1] - plastvert->position[1]);
			ptvert->position[2] = plastvert->position[2] +
				frac * (pvert->position[2] - plastvert->position[2]);

			if ( numbedges >= MAX_BMODEL_EDGES - 1 )
			{
				Con_Printf("Out of edges for bmodel\n");
				return;
			}

			ptedge = &pbedges[numbedges];
			ptedge->pnext = psideedges[lastside];
			psideedges[lastside] = ptedge;
			ptedge->v[0] = plastvert;
			ptedge->v[1] = ptvert;

			ptedge = &pbedges[numbedges+1];
			ptedge->pnext = psideedges[side];
			psideedges[side] = ptedge;
			ptedge->v[0] = ptvert;
			ptedge->v[1] = pvert;
			numbedges += 2;

			if ( side == 0 )
			{
				pfrontenter = ptvert;
				makeclippededge = true;
			}
			else
			{
				pfrontexit = ptvert;
				makeclippededge = true;
			}
		}
		else
		{
			pedges->pnext = psideedges[side];
			psideedges[side] = pedges;
		}
	}

	if ( makeclippededge )
	{
		if ( numbedges >= MAX_BMODEL_EDGES - 2 )
		{
			Con_Printf("Out of edges for bmodel\n");
			return;
		}

		ptedge = &pbedges[numbedges];
		ptedge->pnext = psideedges[0];
		psideedges[0] = ptedge;
		ptedge->v[0] = pfrontexit;
		ptedge->v[1] = pfrontenter;

		ptedge = &pbedges[numbedges+1];
		ptedge->pnext = psideedges[1];
		psideedges[1] = ptedge;
		ptedge->v[0] = pfrontenter;
		ptedge->v[1] = pfrontexit;
		numbedges += 2;
	}

	for ( i = 0; i < 2; i++ )
	{
		if ( psideedges[i] )
		{
			pn = pnode->children[i];
			if ( pn->visframe == r_visframecount )
			{
				if ( pn->contents < 0 )
				{
					if ( pn->contents != CONTENTS_SOLID )
					{
						r_currentbkey = ((mleaf_t *)pn)->key;
						R_RenderBmodelFace(psideedges[i], psurf);
					}
				}
				else
					R_RecursiveClipBPoly(psideedges[i], pn, psurf);
			}
		}
	}
}

void R_DrawSolidClippedSubmodelPolygons( model_t *pmodel )
{
	int i, j, lindex;
	vec_t dot;
	msurface_t *psurf;
	int numsurfaces;
	mplane_t *pplane;
	mvertex_t bverts[MAX_BMODEL_VERTS];
	bedge_t bedges[MAX_BMODEL_EDGES], *pbedge;
	medge_t *pedge, *pedges;

	psurf = &pmodel->surfaces[pmodel->firstmodelsurface];
	numsurfaces = pmodel->nummodelsurfaces;
	pedges = pmodel->edges;

	for ( i = 0; i < numsurfaces; i++, psurf++ )
	{
		pplane = psurf->plane;
		if ( psurf->flags & SURF_DRAWTURB )
		{
			if ( pplane->type != PLANE_Z )
				continue;
			if ( pplane->dist <= pmodel->mins[2] + 1 )
				continue;
		}

		dot = DotProduct(modelorg, pplane->normal) - pplane->dist;
		if ( ((psurf->flags & SURF_PLANEBACK) && dot < -BACKFACE_EPSILON) ||
			 (!(psurf->flags & SURF_PLANEBACK) && dot > BACKFACE_EPSILON) )
		{
			pbverts = bverts;
			pbedges = bedges;
			numbverts = numbedges = 0;
			if ( psurf->numedges > 0 )
			{
				numbedges = psurf->numedges;
				pbedge = &bedges[0];
				for ( j = 0; j < psurf->numedges; j++ )
				{
					lindex = pmodel->surfedges[psurf->firstedge + j];
					if ( lindex > 0 )
					{
						pedge = &pedges[lindex];
						pbedge[j].v[0] = &r_pcurrentvertbase[pedge->v[0]];
						pbedge[j].v[1] = &r_pcurrentvertbase[pedge->v[1]];
					}
					else
					{
						lindex = -lindex;
						pedge = &pedges[lindex];
						pbedge[j].v[0] = &r_pcurrentvertbase[pedge->v[1]];
						pbedge[j].v[1] = &r_pcurrentvertbase[pedge->v[0]];
					}
					pbedge[j].pnext = &pbedge[j+1];
				}
				pbedge[j-1].pnext = NULL;
				R_RecursiveClipBPoly(pbedge, currententity->topnode, psurf);
			}
			else
				Sys_Error("no edges in bmodel");
		}
		else if ( psurf->flags & SURF_DRAWTURB )
		{
			pbverts = bverts;
			pbedges = bedges;
			numbverts = 0;
			numbedges = psurf->numedges;
			pbedge = &bedges[0];
			for ( j = 0; j < psurf->numedges; j++ )
			{
				lindex = pmodel->surfedges[psurf->firstedge + (psurf->numedges - j) - 1];
				if ( lindex > 0 )
				{
					pedge = &pedges[lindex];
					pbedge[j].v[0] = &r_pcurrentvertbase[pedge->v[1]];
					pbedge[j].v[1] = &r_pcurrentvertbase[pedge->v[0]];
				}
				else
				{
					lindex = -lindex;
					pedge = &pedges[lindex];
					pbedge[j].v[0] = &r_pcurrentvertbase[pedge->v[0]];
					pbedge[j].v[1] = &r_pcurrentvertbase[pedge->v[1]];
				}
				pbedge[j].pnext = &pbedge[j+1];
			}
			pbedge[j-1].pnext = NULL;
			R_RecursiveClipBPoly(pbedge, currententity->topnode, psurf);
		}
	}
}

void R_RenderBmodelFaceReverse( model_t *pmodel, msurface_t *psurf )
{
	int j, lindex;
	mvertex_t bverts[32];
	bedge_t bedges[32];
	medge_t *pedge, *pedges;

	pedges = pmodel->edges;
	pbverts = bverts;
	pbedges = bedges;
	numbverts = 0;
	numbedges = psurf->numedges;
	if ( numbedges > 32 )
	{
		Con_Printf("Out of edges!\n");
		return;
	}

	for ( j = 0; j < numbedges; j++ )
	{
		lindex = pmodel->surfedges[psurf->firstedge + (numbedges - j - 1)];
		if ( lindex > 0 )
		{
			pedge = &pedges[lindex];
			bedges[j].v[0] = &r_pcurrentvertbase[pedge->v[1]];
			bedges[j].v[1] = &r_pcurrentvertbase[pedge->v[0]];
		}
		else
		{
			lindex = -lindex;
			pedge = &pedges[lindex];
			bedges[j].v[0] = &r_pcurrentvertbase[pedge->v[0]];
			bedges[j].v[1] = &r_pcurrentvertbase[pedge->v[1]];
		}
		bedges[j].pnext = &bedges[j+1];
	}
	bedges[j-1].pnext = NULL;
	R_RenderBmodelFace(bedges, psurf);
}

void R_DrawSubmodelPolygons( model_t *pmodel, int clipflags )
{
	int i;
	vec_t dot;
	msurface_t *psurf;
	int numsurfaces;
	mplane_t *pplane;

	psurf = &pmodel->surfaces[pmodel->firstmodelsurface];
	numsurfaces = pmodel->nummodelsurfaces;
	for ( i = 0; i < numsurfaces; i++, psurf++ )
	{
		pplane = psurf->plane;
		if ( psurf->flags & SURF_DRAWTURB )
		{
			if ( pplane->type != PLANE_Z )
				continue;
			if ( pplane->dist <= pmodel->mins[2] + 1 )
				continue;
		}

		dot = DotProduct(modelorg, pplane->normal) - pplane->dist;
		if ( ((psurf->flags & SURF_PLANEBACK) && dot < -BACKFACE_EPSILON) ||
			 (!(psurf->flags & SURF_PLANEBACK) && dot > BACKFACE_EPSILON) )
		{
			r_currentkey = ((mleaf_t *)currententity->topnode)->key;
			R_RenderFace(psurf, clipflags);
		}
		else if ( psurf->flags & SURF_DRAWTURB )
		{
			r_currentbkey = ((mleaf_t *)currententity->topnode)->key;
			r_clipflags = clipflags;
			R_RenderBmodelFaceReverse(pmodel, psurf);
		}
	}
}

void R_RecursiveWorldNode( mnode_t *node, int clipflags )
{
	int i, c, side, *pindex;
	vec3_t acceptpt, rejectpt;
	mplane_t *plane;
	msurface_t *surf, **mark;
	mleaf_t *pleaf;
	double d, dot;

	if ( node->contents == CONTENTS_SOLID )
		return;
	if ( node->visframe != r_visframecount )
		return;

	if ( clipflags )
	{
		for ( i = 0; i < 4; i++ )
		{
			if ( !(clipflags & (1 << i)) )
				continue;
			pindex = pfrustum_indexes[i];
			rejectpt[0] = node->minmaxs[pindex[0]];
			rejectpt[1] = node->minmaxs[pindex[1]];
			rejectpt[2] = node->minmaxs[pindex[2]];
			d = DotProduct(rejectpt, view_clipplanes[i].normal);
			d -= view_clipplanes[i].dist;
			if ( d <= 0 )
				return;

			acceptpt[0] = node->minmaxs[pindex[3]];
			acceptpt[1] = node->minmaxs[pindex[4]];
			acceptpt[2] = node->minmaxs[pindex[5]];
			d = DotProduct(acceptpt, view_clipplanes[i].normal);
			d -= view_clipplanes[i].dist;
			if ( d >= 0 )
				clipflags &= ~(1 << i);
		}
	}

	if ( node->contents < 0 )
	{
		pleaf = (mleaf_t *)node;
		mark = pleaf->firstmarksurface;
		c = pleaf->nummarksurfaces;
		if ( c )
		{
			do
			{
				(*mark)->visframe = r_framecount;
				mark++;
			} while ( --c );
		}

		if ( pleaf->efrags )
			R_StoreEfrags(&pleaf->efrags);

		pleaf->key = r_currentkey;
		r_currentkey++;
		return;
	}

	plane = node->plane;
	switch ( plane->type )
	{
	case PLANE_X:
		dot = modelorg[0] - plane->dist;
		break;
	case PLANE_Y:
		dot = modelorg[1] - plane->dist;
		break;
	case PLANE_Z:
		dot = modelorg[2] - plane->dist;
		break;
	default:
		dot = DotProduct(modelorg, plane->normal) - plane->dist;
		break;
	}

	if ( dot >= 0 )
		side = 0;
	else
		side = 1;
	R_RecursiveWorldNode(node->children[side], clipflags);

	c = node->numsurfaces;
	if ( c )
	{
		surf = cl.worldmodel->surfaces + node->firstsurface;
		if ( dot < -BACKFACE_EPSILON )
		{
			do
			{
				if ( (surf->flags & SURF_PLANEBACK) && surf->visframe == r_framecount )
				{
					if ( r_drawpolys )
					{
						if ( r_worldpolysbacktofront )
						{
							if ( numbtofpolys < MAX_BTOF_POLYS )
							{
								pbtofpolys[numbtofpolys].clipflags = clipflags;
								pbtofpolys[numbtofpolys].psurf = surf;
								numbtofpolys++;
							}
						}
						else
							R_RenderPoly(surf, clipflags);
					}
					else
						R_RenderFace(surf, clipflags);
				}
				surf++;
			} while ( --c );
		}
		else if ( dot > BACKFACE_EPSILON )
		{
			do
			{
				if ( !(surf->flags & SURF_PLANEBACK) && surf->visframe == r_framecount )
				{
					if ( r_drawpolys )
					{
						if ( r_worldpolysbacktofront )
						{
							if ( numbtofpolys < MAX_BTOF_POLYS )
							{
								pbtofpolys[numbtofpolys].clipflags = clipflags;
								pbtofpolys[numbtofpolys].psurf = surf;
								numbtofpolys++;
							}
						}
						else
							R_RenderPoly(surf, clipflags);
					}
					else
						R_RenderFace(surf, clipflags);
				}
				surf++;
			} while ( --c );
		}
		r_currentkey++;
	}

	R_RecursiveWorldNode(node->children[!side], clipflags);
}

void R_RenderWorld( void )
{
	int i;
	model_t *clmodel;
	btofpoly_t btofpolys[MAX_BTOF_POLYS];

	R_ClearSkyBox();
	pbtofpolys = btofpolys;

	currententity = cl_entities;
	VectorCopy(r_origin, modelorg);
	clmodel = currententity->model;
	r_pcurrentvertbase = clmodel->vertexes;

	R_RecursiveWorldNode(clmodel->nodes, 15);
	R_DrawSkyBox(r_currentkey);
	if ( r_worldpolysbacktofront )
	{
		for ( i = numbtofpolys - 1; i >= 0; i-- )
			R_RenderPoly(btofpolys[i].psurf, btofpolys[i].clipflags);
	}
}
