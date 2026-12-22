#define HL_ENGINE_NO_DRAW
#define HL_ENGINE_CORE_ONLY
#include "engine_common.h"
#include "model.h"
#include "vmodes.h"
#include "client.h"
#include "d_local.h"
#include "render.h"
#include "engine_color.h"
#include "water.h"
#include "Random.h"

extern cvar_t r_drawflat;
extern cl_entity_t *cl_entities;
void R_RotateBmodel( void );
void R_TransformFrustum( void );

static int miplevel;
float scale_for_mip;
int ubasestep;
int errorterm;
int erroradjustup;
int erroradjustdown;
vec3_t transformed_modelorg;

void D_DrawPoly( void )
{
}

int D_MipLevelForScale( float scale )
{
	int lmiplevel;

	if ( scale >= d_scalemip[0] )
		lmiplevel = 0;
	else if ( scale >= d_scalemip[1] )
		lmiplevel = 1;
	else if ( scale >= d_scalemip[2] )
		lmiplevel = 2;
	else
		lmiplevel = 3;

	if ( lmiplevel < d_minmip )
		lmiplevel = d_minmip;

	return lmiplevel;
}

void D_DrawSolidSurface( surf_t *surf, int color )
{
	espan_t *span;
	unsigned short *pdest;
	int u, u2;

	for ( span = surf->spans; span; span = span->pnext )
	{
		pdest = (unsigned short *)(d_viewbuffer + screenwidth * span->v);
		u2 = span->u + span->count;
		for ( u = span->u; u < u2; u++ )
			pdest[u] = color;
	}
}

void D_CalcGradients( msurface_t *pface )
{
	float mipscale;
	vec3_t p_temp1;
	vec3_t p_saxis, p_taxis;
	float t;

	mipscale = 1.0f / (1 << miplevel);
	TransformVector(pface->texinfo->vecs[0], p_saxis);
	TransformVector(pface->texinfo->vecs[1], p_taxis);

	t = xscaleinv * mipscale;
	d_sdivzstepu = p_saxis[0] * t;
	d_tdivzstepu = p_taxis[0] * t;
	t = yscaleinv * mipscale;
	d_sdivzstepv = -p_saxis[1] * t;
	d_tdivzstepv = -p_taxis[1] * t;

	d_sdivzorigin = p_saxis[2] * mipscale - xcenter * d_sdivzstepu - ycenter * d_sdivzstepv;
	d_tdivzorigin = p_taxis[2] * mipscale - xcenter * d_tdivzstepu - ycenter * d_tdivzstepv;

	VectorScale(transformed_modelorg, mipscale, p_temp1);
	t = 65536 * mipscale;
	sadjust = (int)(DotProduct(p_temp1, p_saxis) * 65536 + 0.5)
		- ((pface->texturemins[0] << 16) >> miplevel)
		+ pface->texinfo->vecs[0][3] * t;
	tadjust = (int)(DotProduct(p_temp1, p_taxis) * 65536 + 0.5)
		- ((pface->texturemins[1] << 16) >> miplevel)
		+ pface->texinfo->vecs[1][3] * t;

	bbextents = ((pface->extents[0] << 16) >> miplevel) - 1;
	bbextentt = ((pface->extents[1] << 16) >> miplevel) - 1;
}

int LeafId( msurface_t *psurface )
{
	int i, surfIndex;

	for ( i = 0; i < cl.worldmodel->numleafs; i++ )
	{
		for ( surfIndex = 0; surfIndex < cl.worldmodel->leafs[i].nummarksurfaces; surfIndex++ )
		{
			if ( cl.worldmodel->leafs[i].firstmarksurface[surfIndex] == psurface )
				return i;
		}
	}

	// The original divides the already element-based offset by the surface size.
	surfIndex = (psurface - cl.worldmodel->surfaces) / sizeof(msurface_t);
	for ( i = 0; i < cl.worldmodel->numnodes; i++ )
	{
		if ( surfIndex >= cl.worldmodel->nodes[i].firstsurface &&
			 surfIndex < cl.worldmodel->nodes[i].firstsurface + cl.worldmodel->nodes[i].numsurfaces )
			return cl.worldmodel->numleafs + i;
	}
	return 1;
}

void D_DrawSurfaces( void )
{
	surf_t *s;
	msurface_t *pface;
	surfcache_t *pcurrentcache;
	vec3_t world_transformed_modelorg;
	vec3_t local_modelorg;
	static word flatcolors[1024];

	currententity = cl_entities;
	TransformVector(modelorg, transformed_modelorg);
	VectorCopy(transformed_modelorg, world_transformed_modelorg);

	if ( r_drawflat.value )
	{
		if ( !flatcolors[1] )
		{
			int i;
			for ( i = 0; i < 256; i++ )
			{
				do
				{
					flatcolors[4*i] = RandomLong(0, 255);
					flatcolors[4*i+1] = RandomLong(0, 255);
					flatcolors[4*i+2] = RandomLong(0, 255);
				} while ( flatcolors[4*i] + flatcolors[4*i+1] + flatcolors[4*i+2] < 256 );
				flatcolors[0] = 0;
				flatcolors[1] = 255;
				flatcolors[2] = 255;
				flatcolors[3] = 0;
				flatcolors[4] = 255;
				flatcolors[5] = 255;
				flatcolors[6] = 255;
				flatcolors[7] = 0;
			}
		}

		for ( s = &surfaces[1]; s < surface_p; s++ )
		{
			if ( !s->spans )
				continue;
			if ( r_intentities && (s->flags & SURF_DRAWBACKGROUND) )
				continue;

			d_zistepu = s->d_zistepu;
			d_zistepv = s->d_zistepv;
			d_ziorigin = s->d_ziorigin;

			if ( s->flags & SURF_DRAWBACKGROUND )
				D_DrawSolidSurface(s, 0);
			else if ( r_drawflat.value == 2 )
			{
				if ( s->insubmodel )
					D_DrawSolidSurface(s, hlRGB(flatcolors, 0));
				else
				{
					int id = LeafId(s->data);
					if ( id > 2 )
					{
						id %= 255;
						if ( id < 2 )
							id += 2;
					}
					D_DrawSolidSurface(s, hlRGB(flatcolors, id));
				}
			}
			else
				D_DrawSolidSurface(s, hlRGB(flatcolors, ((int)s->data >> 4) % 255));

			D_DrawZSpans(s->spans);
		}
	}
	else
	{
		for ( s = &surfaces[1]; s < surface_p; s++ )
		{
			if ( !s->spans )
				continue;

			r_drawnpolycount++;
			d_zistepu = s->d_zistepu;
			d_zistepv = s->d_zistepv;
			d_ziorigin = s->d_ziorigin;

			if ( s->flags & SURF_DRAWSKY )
			{
				currententity = s->entity;
				if ( currententity->index > 0 )
					continue;

				VectorSubtract(r_origin, currententity->origin, local_modelorg);
				TransformVector(local_modelorg, transformed_modelorg);
				pface = s->data;
				cacheblock = (byte *)pface->samples;
				cachewidth = pface->extents[0];
				miplevel = 0;
				D_CalcGradients(pface);
				d_drawspans(s->spans);

				d_zistepu = 0;
				d_zistepv = 0;
				d_ziorigin = -0.9;
				D_DrawZSpans(s->spans);
			}
			else if ( s->flags & SURF_DRAWBACKGROUND )
			{
				if ( r_intentities )
					continue;
				d_zistepu = 0;
				d_zistepv = 0;
				d_ziorigin = -0.9;
				D_DrawSolidSurface(s, 0);
				D_DrawZSpans(s->spans);
			}
			else if ( s->flags & SURF_DRAWTILED )
			{
				pface = s->data;
				if ( s->insubmodel )
				{
					currententity = s->entity;
					VectorSubtract(r_origin, currententity->origin, local_modelorg);
					TransformVector(local_modelorg, transformed_modelorg);
					R_RotateBmodel();
				}

				if ( s->flags & SURF_DRAWTURB )
				{
					miplevel = 0;
					cacheblock = (byte *)pface->texinfo->texture + pface->texinfo->texture->offsets[0];
					r_palette = (word *)((byte *)pface->texinfo->texture + pface->texinfo->texture->paloffset);
					D_CalcGradients(pface);
					WaterTextureUpdate(r_palette, 0.1, pface->texinfo->texture);
				}
				else
				{
					float speed;
					int width, height;

					miplevel = D_MipLevelForScale(s->nearzi * scale_for_mip * pface->texinfo->mipadjust);
					pcurrentcache = D_CacheSurface(pface, miplevel);
					cacheblock = pcurrentcache->data;
					cachewidth = pcurrentcache->width;
					D_CalcGradients(pface);

					width = pface->texinfo->texture->width >> miplevel;
					height = pface->texinfo->texture->height >> miplevel;
					TilingSetup(width - 1, height - 1, Q_log2(width));

					speed = (currententity->curstate.rendercolor.g * 256 + currententity->curstate.rendercolor.b) / 16.0;
					if ( !currententity->curstate.rendercolor.r )
						speed = -speed;
					sadjust += speed * cl.time * 65536 * (1.0 / (1 << miplevel));
				}

				if ( r_intentities )
					D_DrawTiled8Trans(s->spans);
				else
				{
					D_DrawTiled8(s->spans);
					D_DrawZSpans(s->spans);
				}

				if ( s->insubmodel )
				{
					currententity = cl_entities;
					VectorCopy(world_transformed_modelorg, transformed_modelorg);
					VectorCopy(base_vpn, vpn);
					VectorCopy(base_vup, vup);
					VectorCopy(base_vright, vright);
					VectorCopy(base_modelorg, modelorg);
					R_TransformFrustum();
				}
			}
			else
			{
				if ( s->insubmodel )
				{
					currententity = s->entity;
					VectorSubtract(r_origin, currententity->origin, local_modelorg);
					TransformVector(local_modelorg, transformed_modelorg);
					R_RotateBmodel();
				}

				pface = s->data;
				miplevel = D_MipLevelForScale(s->nearzi * scale_for_mip * pface->texinfo->mipadjust);
				pcurrentcache = D_CacheSurface(pface, miplevel);
				cacheblock = pcurrentcache->data;
				cachewidth = pcurrentcache->width;
				D_CalcGradients(pface);
				d_drawspans(s->spans);

				if ( !r_intentities )
					D_DrawZSpans(s->spans);
				if ( s->insubmodel )
				{
					VectorCopy(world_transformed_modelorg, transformed_modelorg);
					VectorCopy(base_vpn, vpn);
					VectorCopy(base_vup, vup);
					VectorCopy(base_vright, vright);
					VectorCopy(base_modelorg, modelorg);
					R_TransformFrustum();
					currententity = cl_entities;
				}
			}
		}
	}
}
