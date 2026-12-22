#define HL_ENGINE_NO_DRAW
#define HL_ENGINE_CORE_ONLY
#include "engine_common.h"
#include "model.h"
#include "vmodes.h"
#include "client.h"
#include "r_local.h"
#define HL_ENGINE_SURFCACHE_ONLY
#include "d_local.h"
#include "d_iface.h"
#include "engine_color.h"
#include "vid.h"
#include "conprint.h"

void xR_AliasSetupFrame( void );

mtriangle_t *ptriangles;
affinetridesc_t r_affinetridesc;
trivertx_t *r_apverts;
mdl_t *pmdl;
vec3_t r_plightvec;
int r_ambientlight;
float r_shadelight;
aliashdr_t *paliashdr;
finalvert_t *pfinalverts;
auxvert_t *pauxverts;
float ziscale;
float zishift;
static model_t *pmodel;
static vec3_t alias_forward;
static vec3_t alias_right;
static vec3_t alias_up;
static maliasskindesc_t *pskindesc;
int r_amodels_drawn;
int a_skinwidth;
int r_anumverts;
float aliastransform[3][4];
float r_avertexnormals[162][3] = {
#include "anorms.h"
};
extern int r_dointerp;

void R_AliasTransformAndProjectFinalVerts( finalvert_t *fv, stvert_t *pstverts )
{
	int i, temp;
	float lightcos, *plightnormal, zi;
	trivertx_t *pverts;

	pverts = r_apverts;
	for ( i = 0; i < r_anumverts; i++, fv++, pverts++, pstverts++ )
	{
		zi = 1.0 / (DotProduct( pverts->v, aliastransform[2] ) + aliastransform[2][3]);
		fv->v[5] = zi;
		fv->v[0] = (DotProduct( pverts->v, aliastransform[0] ) + aliastransform[0][3]) * zi + aliasxcenter;
		fv->v[1] = (DotProduct( pverts->v, aliastransform[1] ) + aliastransform[1][3]) * zi + aliasycenter;
		fv->v[2] = pstverts->s;
		fv->v[3] = pstverts->t;
		fv->flags = pstverts->onseam;

		plightnormal = r_avertexnormals[pverts->lightnormalindex];
		lightcos = DotProduct( plightnormal, r_plightvec );
		temp = r_ambientlight;
		if ( lightcos < 0 )
		{
			temp += (int)(r_shadelight * lightcos);
			if ( temp < 0 )
				temp = 0;
		}
		fv->v[4] = temp;
	}
}

void R_AliasProjectFinalVert( finalvert_t *fv, auxvert_t *av )
{
	float zi;

	zi = 1.0 / av->fv[2];
	fv->v[5] = zi * ziscale;
	fv->v[0] = av->fv[0] * aliasxscale * zi + aliasxcenter;
	fv->v[1] = av->fv[1] * aliasyscale * zi + aliasycenter;
}

void xR_AliasSetupFrame( void )
{
	int frame;
	int i, numframes;
	maliasgroup_t *paliasgroup;
	float *pintervals, fullinterval, targettime, time;

	frame = currententity->curstate.frame;
	if ( frame >= pmdl->numframes || frame < 0 )
	{
		Con_DPrintf( "R_AliasSetupFrame: no such frame %d\n", frame );
		frame = 0;
	}

	if ( paliashdr->frames[frame].type == ALIAS_SINGLE )
	{
		static trivertx_t iterpverts[2000];
		trivertx_t *t1, *t2;
		float s1, s2;

		if ( frame != currententity->prevstate.frame )
		{
			currententity->latched.prevanimtime = cl.time;
			currententity->prevstate.frame = frame;
		}

		if ( currententity != &cl.viewent && r_dointerp && currententity->prevstate.frame < pmdl->numframes )
		{
			s2 = (float)cl.time * 10.0 - currententity->latched.prevanimtime * 10.0;
			s1 = 1 - s2;
			if ( s2 > 1 || s2 < 0 )
			{
				s2 = 1;
				s1 = 0;
			}
			t1 = (trivertx_t *)((byte *)paliashdr + paliashdr->frames[(int)currententity->prevstate.frame].frame);
			t2 = (trivertx_t *)((byte *)paliashdr + paliashdr->frames[frame].frame);
			for ( i = 0; i < pmdl->numverts; ++i, ++t1, ++t2 )
			{
				iterpverts[i].v[0] = t1->v[0] * s1 + t2->v[0] * s2;
				iterpverts[i].v[1] = t1->v[1] * s1 + t2->v[1] * s2;
				iterpverts[i].v[2] = t1->v[2] * s1 + t2->v[2] * s2;
				iterpverts[i].lightnormalindex = t2->lightnormalindex;
			}
			r_apverts = iterpverts;
		}
		else
		{
			r_apverts = (trivertx_t *)((byte *)paliashdr + paliashdr->frames[frame].frame);
		}
		return;
	}

	paliasgroup = (maliasgroup_t *)((byte *)paliashdr + paliashdr->frames[frame].frame);
	pintervals = (float *)((byte *)paliashdr + paliasgroup->intervals);
	numframes = paliasgroup->numframes;
	fullinterval = pintervals[numframes - 1];

	time = cl.time + currententity->syncbase;
	targettime = time - (int)(time / fullinterval) * fullinterval;
	for ( i = 0; i < numframes - 1; i++ )
	{
		if ( pintervals[i] > targettime )
			break;
	}
	r_apverts = (trivertx_t *)((byte *)paliashdr + paliasgroup->frames[i].frame);
}
