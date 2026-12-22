#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "cl_draw.h"
#include "cl_tent.h"
#include "render.h"
#include "engine_color.h"
#include "sys.h"

static int clip_current;
static vec_t clip_verts[2][20][5];
static int sprite_width;
static int sprite_height;
spritedesc_t r_spritedesc;

int R_ClipSpriteFace( int nump, clipplane_t *pclipplane )
{
	int i, outcount;
	float dists[21];
	float frac, clipdist, *pclipnormal;
	float *in, *instep, *outstep, *vert2;

	pclipnormal = pclipplane->normal;
	clipdist = pclipplane->dist;

	if ( clip_current )
	{
		in = clip_verts[1][0];
		outstep = clip_verts[0][0];
		clip_current = 0;
	}
	else
	{
		in = clip_verts[0][0];
		outstep = clip_verts[1][0];
		clip_current = 1;
	}

	for ( i = 0, instep = in; i < nump; i++, instep += 5 )
		dists[i] = DotProduct(instep, pclipnormal) - clipdist;

	dists[nump] = dists[0];
	Q_memcpy(instep, in, sizeof(vec5_t));

	outcount = 0;
	for ( i = 0, instep = in; i < nump; i++, instep += 5 )
	{
		if ( dists[i] >= 0 )
		{
			Q_memcpy(outstep, instep, sizeof(vec5_t));
			outstep += 5;
			outcount++;
		}

		if ( dists[i] == 0 || dists[i+1] == 0 )
			continue;
		if ( (dists[i] > 0) == (dists[i+1] > 0) )
			continue;

		frac = dists[i] / (dists[i] - dists[i+1]);
		vert2 = instep + 5;
		outstep[0] = instep[0] + frac * (vert2[0] - instep[0]);
		outstep[1] = instep[1] + frac * (vert2[1] - instep[1]);
		outstep[2] = instep[2] + frac * (vert2[2] - instep[2]);
		outstep[3] = instep[3] + frac * (vert2[3] - instep[3]);
		outstep[4] = instep[4] + frac * (vert2[4] - instep[4]);
		outstep += 5;
		outcount++;
	}
	return outcount;
}

void R_SetupAndDrawSprite( void )
{
	int i, nump;
	float dot, scale, *pv;
	vec5_t *pverts;
	vec3_t left, up, right, down, transformed, local;
	emitpoint_t outverts[21], *pout;

	dot = DotProduct(r_spritedesc.vpn, modelorg);
	if ( dot >= 0 )
		return;

	scale = r_spritedesc.scale;
	VectorScale(r_spritedesc.vright, r_spritedesc.pspriteframe->right * scale, right);
	VectorScale(r_spritedesc.vup, r_spritedesc.pspriteframe->up * scale, up);
	VectorScale(r_spritedesc.vright, r_spritedesc.pspriteframe->left * scale, left);
	VectorScale(r_spritedesc.vup, r_spritedesc.pspriteframe->down * scale, down);

	pverts = clip_verts[0];
	pverts[0][0] = r_entorigin[0] + up[0] + left[0];
	pverts[0][1] = r_entorigin[1] + up[1] + left[1];
	pverts[0][2] = r_entorigin[2] + up[2] + left[2];
	pverts[0][3] = 0;
	pverts[0][4] = 0;

	pverts[1][0] = r_entorigin[0] + up[0] + right[0];
	pverts[1][1] = r_entorigin[1] + up[1] + right[1];
	pverts[1][2] = r_entorigin[2] + up[2] + right[2];
	pverts[1][3] = sprite_width;
	pverts[1][4] = 0;

	pverts[2][0] = r_entorigin[0] + down[0] + right[0];
	pverts[2][1] = r_entorigin[1] + down[1] + right[1];
	pverts[2][2] = r_entorigin[2] + down[2] + right[2];
	pverts[2][3] = sprite_width;
	pverts[2][4] = sprite_height;

	pverts[3][0] = r_entorigin[0] + down[0] + left[0];
	pverts[3][1] = r_entorigin[1] + down[1] + left[1];
	pverts[3][2] = r_entorigin[2] + down[2] + left[2];
	pverts[3][3] = 0;
	pverts[3][4] = sprite_height;

	clip_current = 0;
	nump = 4;
	for ( i = 0; i < 4; i++ )
	{
		nump = R_ClipSpriteFace(nump, &view_clipplanes[i]);
		if ( nump < 3 )
			return;
		if ( nump >= 20 )
			Sys_Error("R_SetupAndDrawSprite: too many points");
	}

	r_spritedesc.nearzi = -999999.0;
	pv = clip_verts[clip_current][0];
	for ( i = 0; i < nump; i++ )
	{
		VectorSubtract(pv, r_origin, local);
		TransformVector(local, transformed);
		if ( transformed[2] < 1.0 )
			return;

		pout = &outverts[i];
		pout->zi = 1.0 / transformed[2];
		if ( pout->zi > r_spritedesc.nearzi )
			r_spritedesc.nearzi = pout->zi;
		pout->s = pv[3];
		pout->t = pv[4];

		pout->u = xcenter + xscale * pout->zi * transformed[0];
		if ( pout->u < 0 )
			pout->u = 0;

		pout->v = ycenter - yscale * pout->zi * transformed[1];
		if ( pout->v < 0 )
			pout->v = 0;

		pv += 5;
	}
	r_spritedesc.nump = nump;
	r_spritedesc.pverts = outverts;
	D_DrawSprite();
}

void R_DrawSprite( void )
{
	msprite_t *psprite;
	word palette[256];
	colorVec color;

	psprite = (msprite_t *)currententity->model->cache.data;
	r_spritedesc.pspriteframe = R_GetSpriteFrame(psprite, currententity->curstate.frame);
	r_spritedesc.scale = currententity->curstate.scale > 0 ? currententity->curstate.scale : 1;
	R_SpriteColor(&color, currententity, r_blend);
	UnpackPalette(palette, (word *)((byte *)psprite + psprite->paloffset), color.r, color.g, color.b);
	r_palette = palette;

	sprite_width = r_spritedesc.pspriteframe->width;
	sprite_height = r_spritedesc.pspriteframe->height;
	R_GetSpriteAxes(currententity, psprite->type, r_spritedesc.vpn, r_spritedesc.vright, r_spritedesc.vup);
	R_SetupAndDrawSprite();
}
