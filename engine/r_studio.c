#ifndef HW_ENGINE
#include "quakedef.h"
#include "triangleapi.h"
#include "event_api.h"
struct net_response_s;
#include "net_api.h"
#include "demo_api.h"
#include "ivoicetweak.h"
#else
#include "engine_common.h"
#include <ctype.h>
#ifdef SW_ENGINE
#include "cvar_internal.h"
#include "pm_movevars.h"
#include "d_local.h"
#include "cmd.h"
#include "client_api.h"
#include "r_studio.h"
#include "server_internal.h"
#include "triangleapi.h"
#include "render.h"
#else
#include "cmd_internal.h"
#include "cvar_internal.h"
#include "sv_game.h"
#include "sv_proto.h"
#include "pmove.h"
#include "pm_movevars.h"
#include "inst_baseline.h"
#include "r_studio.h"
#include "d_local.h"
#include "vgui_intwrap2.h"
#include "sv_user.h"
#include "engine_api.h"
#include "triangleapi.h"
#include "GLQUAKE.H"
#include "gl_cvars.h"
#include "r_trans.h"
#endif
#include "cl_tent.h"
#include "r_triangle.h"
#include "sound.h"
#include "view.h"

#ifdef SW_ENGINE
#include "r_local.h"
#include "d_iface.h"
#include "engine_color.h"
extern vec3_t r_plightvec;
extern int r_ambientlight;
extern float r_shadelight;
extern float ziscale;
extern float zishift;
extern int r_anumverts;

typedef struct
{
	int index0;
	int index1;
} aedge_t;

extern float aliastransform[3][4];
void R_StudioTransformVector( vec_t *in, vec_t *out );
void R_StudioTransformAuxVert( auxvert_t *av, int bone, vec_t *vert );
void R_StudioLighting( float *lv, int bone, int flags, vec_t *normal );

void R_StudioProjectFinalVert( finalvert_t *fv, auxvert_t *av );
void R_StudioSetupSkin( studiohdr_t *ptexturehdr, int index );
#else
void GLR_StudioDrawShadow( void );
void R_GLStudioDrawPoints( void );
qboolean IsATISmoothing( void );
void GenerateNormals( auxvert_t *pts );
#endif
void R_StudioDrawPoints( void );
void R_StudioSetupLighting( alight_t *plighting );
int R_StudioDrawPlayer( int flags, entity_state_t *pplayer );
#ifndef SW_ENGINE
void R_StudioDynamicLight( cl_entity_t *ent, alight_t *plight );
void R_StudioEntityLight( alight_t *plight );
void R_StudioCalcAttachments( void );
void R_StudioClientEvents( void );
void R_StudioRenderModel( void );
#endif
void R_StudioRenderFinal( void );
extern r_studio_interface_t *pStudioAPI;
extern engine_studio_api_t engine_studio_api;
extern model_t *cl_sprite_shell;
#ifndef SW_ENGINE
extern int gD3DMode;
extern vec3_t shadevector;
extern float gldepthmin;
void GL_DisableMultitexture( void );
extern qboolean atismoothing;
extern cvar_t ati_npatch;
#endif
qboolean R_CullBox( vec_t *mins, vec_t *maxs );
int SignbitsForPlane( mplane_t *out );
extern vec3_t vec3_origin;
extern cvar_t cl_gaitestimation;
void ClientDLL_StudioEvent( const struct mstudioevent_s *event, const struct cl_entity_s *entity );
extern cvar_t cl_himodels;
#ifndef SW_ENGINE
dlight_t *CL_AllocDlight( int key );
dlight_t *CL_AllocElight( int key );
#endif
model_t *CL_GetModelByIndex( int index );
extern float v_lambert1;
extern qboolean filterMode;
extern float filterBrightness;
extern float filterColorRed;
extern float filterColorGreen;
extern float filterColorBlue;
msurface_t *SurfaceAtPoint( model_t *pModel, mnode_t *node, vec_t *start, vec_t *end );
byte *COM_LoadFileForMe( char *filename, int *pLength );
extern cvar_t gl_dither;
extern model_t *cl_sprite_white;
#ifdef SW_ENGINE
extern cvar_t r_drawentities;
#else
extern int c_alias_polys;
extern cvar_t r_drawentities;
extern cvar_t r_shadows;
extern cvar_t gl_affinemodels;
extern cvar_t gl_ztrick;
#endif
extern cvar_t r_glowshellfreq;
#endif

extern int g_bIsCZero;
extern int g_bIsCStrike;
extern int g_bIsTerrorStrike;

cvar_t *cl_righthand = NULL;
static studiohdr_t *pstudiohdr;
vec3_t r_colormix;
colorVec r_icolormix;
vec_t r_blightvec[128][3];
float rotationmatrix[3][4];
float bonetransform[128][3][4];
float lighttransform[128][3][4];
int cached_numbones;
char cached_bonename[128][32];
float cached_bonetransform[128][3][4];
float cached_lighttransform[128][3][4];

// The dedicated renderer retains these declarations in DWARF only.
static auxvert_t auxverts[MAXSTUDIOVERTS];
static vec3_t lightvalues[MAXSTUDIOVERTS];

static int cache_hull_hitgroup[128];
static hull_t cache_hull[128];
static mplane_t cache_planes[768];
static int nCurrentHull;
static int nCurrentPlane;

typedef struct
{
	float frame;
	int sequence;
	vec3_t angles, origin, size;
	byte controller[4];
	byte blending[2];
	model_t *pModel;
	int nStartHull;
	int nStartPlane;
	int numhulls;
} r_studiocache_t;

static r_studiocache_t rgStudioCache[16];
static int r_cachecurrent;
int r_dointerp = 1;
cvar_t r_cachestudio = { "r_cachestudio", "1" };
cvar_t r_cullsequencebox = { "r_cullsequencebox", "1" };
static int studio_hull_hitgroup[128];
static hull_t studio_hull[128];
static dclipnode_t studio_clipnodes[6];
static mplane_t studio_planes[768];
int g_iBackFaceCull = 0;

hull_t *SV_HullForEntity( edict_t *ent, const vec_t *mins, const vec_t *maxs, vec_t *offset );

void SV_InitStudioHull()
{
	int i, side;
	if ( studio_hull[0].planes )
		return;

	for ( i = 0; i < 6; i++ )
	{
		studio_clipnodes[i].planenum = i;
		side = i & 1;
		studio_clipnodes[i].children[side] = CONTENTS_EMPTY;
		studio_clipnodes[i].children[side ^ 1] = i == 5 ? CONTENTS_SOLID : i + 1;
	}

	for ( i = 0; i < 128; i++ )
	{
		studio_hull[i].clipnodes = studio_clipnodes;
		studio_hull[i].planes = &studio_planes[i * 6];
		studio_hull[i].firstclipnode = 0;
		studio_hull[i].lastclipnode = 5;
	}
}

r_studiocache_t *R_CheckStudioCache( model_t *pModel, float frame, int sequence,
	const vec_t *angles, const vec_t *origin, const vec_t *size, const byte *controller, const byte *blending )
{
	int i;
	r_studiocache_t *pCached;

	for ( i = 0; i < 16; i++ )
	{
		pCached = &rgStudioCache[(r_cachecurrent - i) & 15];
		if ( pCached->pModel == pModel && pCached->frame == frame && pCached->sequence == sequence &&
			 VectorCompare( pCached->angles, angles ) && VectorCompare( pCached->origin, origin ) &&
			 VectorCompare( pCached->size, size ) && !Q_memcmp( pCached->controller, (void *)controller, 4 ) &&
			 !Q_memcmp( pCached->blending, (void *)blending, 2 ) )
			return pCached;
	}
	return NULL;
}

void R_AddToStudioCache( float frame, int sequence, const vec_t *angles, const vec_t *origin, const vec_t *size,
	const byte *controller, const byte *pblending, model_t *pModel, hull_t *pHulls, int numhulls )
{
	r_studiocache_t *p;
	if ( nCurrentHull + numhulls >= 128 )
		R_FlushStudioCache();

	r_cachecurrent++;
	p = &rgStudioCache[r_cachecurrent & 15];
	p->frame = frame;
	p->sequence = sequence;
	VectorCopy( angles, p->angles );
	VectorCopy( origin, p->origin );
	VectorCopy( size, p->size );
	Q_memcpy( p->controller, controller, 4 );
	Q_memcpy( p->blending, pblending, 2 );
	p->pModel = pModel;
	p->nStartHull = nCurrentHull;
	p->nStartPlane = nCurrentPlane;

	Q_memcpy( &cache_hull[nCurrentHull], pHulls, numhulls * sizeof( hull_t ) );
	Q_memcpy( &cache_planes[nCurrentPlane], studio_planes, numhulls * 6 * sizeof( mplane_t ) );
	Q_memcpy( &cache_hull_hitgroup[nCurrentHull], studio_hull_hitgroup, numhulls * sizeof( int ) );
	nCurrentHull += numhulls;
	nCurrentPlane += numhulls * 6;
	p->numhulls = numhulls;
}

void AngleQuaternion( vec_t *angles, vec4_t quaternion )
{
	float		angle;
	float		sr, sp, sy, cr, cp, cy;

	angle = angles[2] * 0.5;
	sy = sin(angle);
	cy = cos(angle);
	angle = angles[1] * 0.5;
	sp = sin(angle);
	cp = cos(angle);
	angle = angles[0] * 0.5;
	sr = sin(angle);
	cr = cos(angle);

	quaternion[0] = sr*cp*cy-cr*sp*sy; // X
	quaternion[1] = cr*sp*cy+sr*cp*sy; // Y
	quaternion[2] = cr*cp*sy-sr*sp*cy; // Z
	quaternion[3] = cr*cp*cy+sr*sp*sy; // W
}

float omega, cosom, sinom, sclp, sclq;
void QuaternionSlerp( vec4_t p, vec4_t q, float t, vec4_t qt )
{
	int i;

	float a = 0;
	float b = 0;

	for (i = 0; i < 4; i++)
	{
		a += (p[i]-q[i])*(p[i]-q[i]);
		b += (p[i]+q[i])*(p[i]+q[i]);
	}
	if (a > b)
	{
		for (i = 0; i < 4; i++)
		{
			q[i] = -q[i];
		}
	}

	cosom = p[0]*q[0] + p[1]*q[1] + p[2]*q[2] + p[3]*q[3];

	if ((1.0 + cosom) > 0.000001)
	{
		if ((1.0 - cosom) > 0.000001)
		{
			omega = acos( cosom );
			sinom = sin( omega );
			sclp = sin( (1.0 - t)*omega) / sinom;
			sclq = sin( t*omega ) / sinom;
		}
		else
		{
			sclp = 1.0 - t;
			sclq = t;
		}
		for (i = 0; i < 4; i++) {
			qt[i] = sclp * p[i] + sclq * q[i];
		}
	}
	else
	{
		qt[0] = -q[1];
		qt[1] = q[0];
		qt[2] = -q[3];
		qt[3] = q[2];
		sclp = sin( (1.0 - t) * (0.5 * M_PI));
		sclq = sin( t * (0.5 * M_PI));
		for (i = 0; i < 3; i++)
		{
			qt[i] = sclp * p[i] + sclq * qt[i];
		}
	}
}

void QuaternionMatrix( vec4_t quaternion, float (*matrix)[4] )
{
	matrix[0][0] = 1.0 - 2.0 * quaternion[1] * quaternion[1] - 2.0 * quaternion[2] * quaternion[2];
	matrix[1][0] = 2.0 * quaternion[0] * quaternion[1] + 2.0 * quaternion[3] * quaternion[2];
	matrix[2][0] = 2.0 * quaternion[0] * quaternion[2] - 2.0 * quaternion[3] * quaternion[1];

	matrix[0][1] = 2.0 * quaternion[0] * quaternion[1] - 2.0 * quaternion[3] * quaternion[2];
	matrix[1][1] = 1.0 - 2.0 * quaternion[0] * quaternion[0] - 2.0 * quaternion[2] * quaternion[2];
	matrix[2][1] = 2.0 * quaternion[1] * quaternion[2] + 2.0 * quaternion[3] * quaternion[0];

	matrix[0][2] = 2.0 * quaternion[0] * quaternion[2] + 2.0 * quaternion[3] * quaternion[1];
	matrix[1][2] = 2.0 * quaternion[1] * quaternion[2] - 2.0 * quaternion[3] * quaternion[0];
	matrix[2][2] = 1.0 - 2.0 * quaternion[0] * quaternion[0] - 2.0 * quaternion[1] * quaternion[1];
}

void R_StudioCalcBoneAdj( float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, byte mouthopen )
{
	int					i, j;
	float				value;
	mstudiobonecontroller_t *pbonecontroller;

	pbonecontroller = (mstudiobonecontroller_t *)((byte *)pstudiohdr + pstudiohdr->bonecontrollerindex);

	for (j = 0; j < pstudiohdr->numbonecontrollers; j++)
	{
		i = pbonecontroller[j].index;
		if (i <= 3)
		{

			if (pbonecontroller[j].type & STUDIO_RLOOP)
			{
				if (abs(pcontroller1[i] - pcontroller2[i]) > 128)
				{
					int a, b;
					a = (pcontroller1[j] + 128) % 256;
					b = (pcontroller2[j] + 128) % 256;
					value = ((a * dadt) + (b * (1 - dadt)) - 128) * (360.0/256.0) + pbonecontroller[j].start;
				}
				else
				{
					value = ((pcontroller1[i] * dadt + (pcontroller2[i]) * (1.0 - dadt))) * (360.0/256.0) + pbonecontroller[j].start;
				}
			}
			else
			{
				value = (pcontroller1[i] * dadt + pcontroller2[i] * (1.0 - dadt)) / 255.0;
				if (value < 0) value = 0;
				if (value > 1.0) value = 1.0;
				value = (1.0 - value) * pbonecontroller[j].start + value * pbonecontroller[j].end;
			}

		}
		else
		{
			value = mouthopen / 64.0;
			if (value > 1.0) value = 1.0;
			value = (1.0 - value) * pbonecontroller[j].start + value * pbonecontroller[j].end;

		}
		switch(pbonecontroller[j].type & STUDIO_TYPES)
		{
		case STUDIO_XR:
		case STUDIO_YR:
		case STUDIO_ZR:
			adj[j] = value * (M_PI / 180.0);
			break;
		case STUDIO_X:
		case STUDIO_Y:
		case STUDIO_Z:
			adj[j] = value;
			break;
		}
	}
}

void R_StudioCalcBoneQuaterion( int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *q )
{
	int					j, k;
	vec4_t				q1, q2;
	vec3_t				angle1, angle2;
	mstudioanimvalue_t	*panimvalue;

	for (j = 0; j < 3; j++)
	{
		if (panim->offset[j+3] == 0)
		{
			angle2[j] = angle1[j] = pbone->value[j+3]; // default;
		}
		else
		{
			panimvalue = (mstudioanimvalue_t *)((byte *)panim + panim->offset[j+3]);
			k = frame;

			if (panimvalue->num.total < panimvalue->num.valid)
				k = 0;
			while (panimvalue->num.total <= k)
			{
				k -= panimvalue->num.total;
				panimvalue += panimvalue->num.valid + 1;

				if (panimvalue->num.total < panimvalue->num.valid)
					k = 0;
			}

			if (panimvalue->num.valid > k)
			{
				angle1[j] = panimvalue[k+1].value;

				if (panimvalue->num.valid > k + 1)
				{
					angle2[j] = panimvalue[k+2].value;
				}
				else
				{
					if (panimvalue->num.total > k + 1)
						angle2[j] = angle1[j];
					else
						angle2[j] = panimvalue[panimvalue->num.valid+2].value;
				}
			}
			else
			{
				angle1[j] = panimvalue[panimvalue->num.valid].value;
				if (panimvalue->num.total > k + 1)
				{
					angle2[j] = angle1[j];
				}
				else
				{
					angle2[j] = panimvalue[panimvalue->num.valid + 2].value;
				}
			}
			angle1[j] = pbone->value[j+3] + angle1[j] * pbone->scale[j+3];
			angle2[j] = pbone->value[j+3] + angle2[j] * pbone->scale[j+3];
		}

		if (pbone->bonecontroller[j+3] != -1)
		{
			angle1[j] += adj[pbone->bonecontroller[j+3]];
			angle2[j] += adj[pbone->bonecontroller[j+3]];
		}
	}

	if (!VectorCompare( angle1, angle2 ))
	{
		AngleQuaternion( angle1, q1 );
		AngleQuaternion( angle2, q2 );
		QuaternionSlerp( q1, q2, s, q );
	}
	else
	{
		AngleQuaternion( angle1, q );
	}
}

void R_StudioCalcBonePosition( int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *pos )
{
	int					j, k;
	mstudioanimvalue_t	*panimvalue;

	for (j = 0; j < 3; j++)
	{
		pos[j] = pbone->value[j]; // default;
		if (panim->offset[j] != 0)
		{
			panimvalue = (mstudioanimvalue_t *)((byte *)panim + panim->offset[j]);

			k = frame;

			if (panimvalue->num.total < panimvalue->num.valid)
				k = 0;

			while (panimvalue->num.total <= k)
			{
				k -= panimvalue->num.total;
				panimvalue += panimvalue->num.valid + 1;

				if (panimvalue->num.total < panimvalue->num.valid)
					k = 0;
			}

			if (panimvalue->num.valid > k)
			{

				if (panimvalue->num.valid > k + 1)
				{
					pos[j] += (panimvalue[k+1].value * (1.0 - s) + s * panimvalue[k+2].value) * pbone->scale[j];
				}
				else
				{
					pos[j] += panimvalue[k+1].value * pbone->scale[j];
				}
			}
			else
			{

				if (panimvalue->num.total <= k + 1)
				{
					pos[j] += (panimvalue[panimvalue->num.valid].value * (1.0 - s) + s * panimvalue[panimvalue->num.valid + 2].value) * pbone->scale[j];
				}
				else
				{
					pos[j] += panimvalue[panimvalue->num.valid].value * pbone->scale[j];
				}
			}
		}
		if ( pbone->bonecontroller[j] != -1 && adj )
		{
			pos[j] += adj[pbone->bonecontroller[j]];
		}
	}
}

void R_StudioSlerpBones( vec4_t *q1, vec3_t *pos1, vec4_t *q2, vec3_t *pos2, float s )
{
	int			i;
	vec4_t		q3;
	float		s1;

	if (s < 0) s = 0;
	else if (s > 1.0) s = 1.0;

	s1 = 1.0 - s;

	for (i = 0; i < pstudiohdr->numbones; i++)
	{
		QuaternionSlerp( q1[i], q2[i], s, q3 );
		q1[i][0] = q3[0];
		q1[i][1] = q3[1];
		q1[i][2] = q3[2];
		q1[i][3] = q3[3];
		pos1[i][0] = pos1[i][0] * s1 + pos2[i][0] * s;
		pos1[i][1] = pos1[i][1] * s1 + pos2[i][1] * s;
		pos1[i][2] = pos1[i][2] * s1 + pos2[i][2] * s;
	}
}

mstudioanim_t *R_GetAnim( model_t *psubmodel, mstudioseqdesc_t *pseqdesc )
{
	mstudioseqgroup_t	*pseqgroup;
	cache_user_t *paSequences;

	pseqgroup = (mstudioseqgroup_t *)((byte *)pstudiohdr + pstudiohdr->seqgroupindex) + pseqdesc->seqgroup;

	if (pseqdesc->seqgroup == 0)
	{
		return (mstudioanim_t *)((byte *)pstudiohdr + pseqdesc->animindex);
	}

	paSequences = (cache_user_t *)psubmodel->submodels;

	if (paSequences == NULL)
	{
		paSequences = (cache_user_t *)Mem_Calloc( 16, sizeof( cache_user_t ) );
		psubmodel->submodels = (dmodel_t *)paSequences;
	}

	if (!Cache_Check( (struct cache_user_s *)&(paSequences[pseqdesc->seqgroup])))
	{
		Con_DPrintf( "loading %s\n", pseqgroup->name );
		COM_LoadCacheFile( pseqgroup->name, (struct cache_user_s *)&paSequences[pseqdesc->seqgroup] );
	}
	return (mstudioanim_t *)((byte *)paSequences[pseqdesc->seqgroup].data + pseqdesc->animindex);
}

void SV_StudioSetupBones( model_t *pModel, float frame, int sequence, const vec_t *angles, const vec_t *origin,
	const byte *pcontroller, const byte *pblending, int iBone, const edict_t *edict )
{
	int i, j;
	float f, s;
	float adj[MAXSTUDIOCONTROLLERS];
	mstudiobone_t *pbones;
	mstudioseqdesc_t *pseqdesc;
	mstudioanim_t *panim;

	static vec3_t pos[MAXSTUDIOBONES];
	float bonematrix[3][4];
	static vec4_t q[MAXSTUDIOBONES];

	int chain[MAXSTUDIOBONES];
	int chainlength;

	if ( sequence < 0 || sequence >= pstudiohdr->numseq )
	{
		Con_DPrintf( "SV_StudioSetupBones:  sequence %i/%i out of range for model %s\n", sequence, pstudiohdr->numseq, pstudiohdr->name );
		sequence = 0;
	}

	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + sequence;
	pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
	panim = R_GetAnim( pModel, pseqdesc );

	if ( iBone < -1 || iBone >= pstudiohdr->numbones )
		iBone = 0;

	if ( iBone == -1 )
	{
		chainlength = pstudiohdr->numbones;
		for ( i = 0; i < chainlength; i++ )
			chain[chainlength - i - 1] = i;
	}
	else
	{
		chainlength = 0;
		for ( i = iBone; i != -1; i = pbones[i].parent )
			chain[chainlength++] = i;
	}

	if ( pseqdesc->numframes > 1 )
		f = frame * (pseqdesc->numframes - 1) / 256.0;
	else
		f = 0;
	s = f - (int)f;

	R_StudioCalcBoneAdj( 0, adj, pcontroller, pcontroller, 0 );
	for ( i = chainlength - 1; i >= 0; i-- )
	{
		j = chain[i];
		R_StudioCalcBoneQuaterion( (int)f, s, &pbones[j], &panim[j], adj, q[j] );
		R_StudioCalcBonePosition( (int)f, s, &pbones[j], &panim[j], adj, pos[j] );
	}

	if ( pseqdesc->numblends > 1 )
	{
		static vec3_t pos2[MAXSTUDIOBONES];
		static vec4_t q2[MAXSTUDIOBONES];
		float b;

		pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + sequence;
		panim = R_GetAnim( pModel, pseqdesc );
		panim += pstudiohdr->numbones;
		for ( i = chainlength - 1; i >= 0; i-- )
		{
			j = chain[i];
			R_StudioCalcBoneQuaterion( (int)f, s, &pbones[j], &panim[j], adj, q2[j] );
			R_StudioCalcBonePosition( (int)f, s, &pbones[j], &panim[j], adj, pos2[j] );
		}

		b = pblending[0] / 255.0;
		R_StudioSlerpBones( q, pos, q2, pos2, b );
	}

	AngleMatrix( angles, rotationmatrix );
	rotationmatrix[0][3] = origin[0];
	rotationmatrix[1][3] = origin[1];
	rotationmatrix[2][3] = origin[2];
	for ( i = chainlength - 1; i >= 0; i-- )
	{
		j = chain[i];
		QuaternionMatrix( q[j], bonematrix );
		bonematrix[0][3] = pos[j][0];
		bonematrix[1][3] = pos[j][1];
		bonematrix[2][3] = pos[j][2];
		if ( pbones[j].parent == -1 )
			R_ConcatTransforms( rotationmatrix, bonematrix, bonetransform[j] );
		else
			R_ConcatTransforms( bonetransform[pbones[j].parent], bonematrix, bonetransform[j] );
	}
}

void SV_SetStudioHullPlane( mplane_t *pplane, int iBone, int k, float dist )
{
	pplane->type = PLANE_ANYZ;
	pplane->normal[0] = bonetransform[iBone][0][k];
	pplane->normal[1] = bonetransform[iBone][1][k];
	pplane->normal[2] = bonetransform[iBone][2][k];
	pplane->dist = pplane->normal[0] * bonetransform[iBone][0][3] +
		pplane->normal[1] * bonetransform[iBone][1][3] +
		pplane->normal[2] * bonetransform[iBone][2][3] + dist;
}

#define DotProductAbs( a, b ) (fabs( (a)[0] * (b)[0] ) + fabs( (a)[1] * (b)[1] ) + fabs( (a)[2] * (b)[2] ))

hull_t *R_StudioHull( model_t *pModel, float frame, int sequence, const vec_t *angles, const vec_t *origin,
	const vec_t *size, const byte *pcontroller, const byte *pblending, int *pNumHulls, const edict_t *pEdict, int bSkipShield )
{
	int i, j;
	mstudiobbox_t *pbbox;
	vec3_t angles2;
	r_studiocache_t *pCached;
	int numHitBoxes;

	SV_InitStudioHull();
	if ( r_cachestudio.value )
	{
		pCached = R_CheckStudioCache( pModel, frame, sequence, angles, origin, size, pcontroller, pblending );
		if ( pCached )
		{
			Q_memcpy( studio_planes, &cache_planes[pCached->nStartPlane], pCached->numhulls * 6 * sizeof( mplane_t ) );
			Q_memcpy( studio_hull, &cache_hull[pCached->nStartHull], pCached->numhulls * sizeof( hull_t ) );
			Q_memcpy( studio_hull_hitgroup, &cache_hull_hitgroup[pCached->nStartHull], pCached->numhulls * sizeof( int ) );
			*pNumHulls = pCached->numhulls;
			return studio_hull;
		}
	}

	pstudiohdr = Mod_Extradata( pModel );
	angles2[2] = angles[2];
	angles2[0] = -angles[0];
	angles2[1] = angles[1];

	g_pSvBlendingAPI->SV_StudioSetupBones( pModel, frame, sequence, angles2, origin, pcontroller, pblending, -1, pEdict );

	pbbox = (mstudiobbox_t *)((byte *)pstudiohdr + pstudiohdr->hitboxindex);
	for ( i = 0; i < pstudiohdr->numhitboxes; i++ )
	{
		if ( bSkipShield == 1 && i == 21 )
			continue;

		j = i * 6;
		studio_hull_hitgroup[i] = pbbox[i].group;
		SV_SetStudioHullPlane( &studio_planes[j + 0], pbbox[i].bone, 0, pbbox[i].bbmax[0] );
		SV_SetStudioHullPlane( &studio_planes[j + 1], pbbox[i].bone, 0, pbbox[i].bbmin[0] );
		SV_SetStudioHullPlane( &studio_planes[j + 2], pbbox[i].bone, 1, pbbox[i].bbmax[1] );
		SV_SetStudioHullPlane( &studio_planes[j + 3], pbbox[i].bone, 1, pbbox[i].bbmin[1] );
		SV_SetStudioHullPlane( &studio_planes[j + 4], pbbox[i].bone, 2, pbbox[i].bbmax[2] );
		SV_SetStudioHullPlane( &studio_planes[j + 5], pbbox[i].bone, 2, pbbox[i].bbmin[2] );

		studio_planes[j + 0].dist += DotProductAbs( studio_planes[j + 0].normal, size );
		studio_planes[j + 1].dist -= DotProductAbs( studio_planes[j + 1].normal, size );
		studio_planes[j + 2].dist += DotProductAbs( studio_planes[j + 2].normal, size );
		studio_planes[j + 3].dist -= DotProductAbs( studio_planes[j + 3].normal, size );
		studio_planes[j + 4].dist += DotProductAbs( studio_planes[j + 4].normal, size );
		studio_planes[j + 5].dist -= DotProductAbs( studio_planes[j + 5].normal, size );

	}

	numHitBoxes = pstudiohdr->numhitboxes;
	if ( bSkipShield == 1 )
		numHitBoxes--;
	*pNumHulls = numHitBoxes;

	if ( r_cachestudio.value )
		R_AddToStudioCache( frame, sequence, angles, origin, size, pcontroller, pblending, pModel, studio_hull, numHitBoxes );
	return studio_hull;
}

int SV_HitgroupForStudioHull( int index )
{
	return studio_hull_hitgroup[index];
}

void R_InitStudioCache( void )
{
	Q_memset( rgStudioCache, 0, sizeof( rgStudioCache ) );
	r_cachecurrent = 0;
	nCurrentHull = 0;
	nCurrentPlane = 0;
}

void R_FlushStudioCache( void )
{
	R_InitStudioCache();
}

int R_StudioBodyVariations( model_t *model )
{
	studiohdr_t *pstudiohdr;
	mstudiobodyparts_t *pbodypart;
	int i, count;

	if ( model->type != mod_studio )
		return 0;
	pstudiohdr = Mod_Extradata( model );
	if ( !pstudiohdr )
		return 0;

	count = 1;
	pbodypart = (mstudiobodyparts_t *)((byte *)pstudiohdr + pstudiohdr->bodypartindex);
	for ( i = 0; i < pstudiohdr->numbodyparts; i++ )
		count *= pbodypart[i].nummodels;
	return count;
}

void R_StudioPlayerBlend( mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch )
{
	*pBlend = *pPitch * 3;
	if ( *pBlend < pseqdesc->blendstart[0] )
	{
		*pPitch -= pseqdesc->blendstart[0] / 3.0;
		*pBlend = 0;
	}
	else if ( *pBlend > pseqdesc->blendend[0] )
	{
		*pPitch -= pseqdesc->blendend[0] / 3.0;
		*pBlend = 255;
	}
	else
	{
		if ( pseqdesc->blendend[0] - pseqdesc->blendstart[0] < 0.1 )
			*pBlend = 127;
		else
			*pBlend = (*pBlend - pseqdesc->blendstart[0]) * 255 / (pseqdesc->blendend[0] - pseqdesc->blendstart[0]);
		*pPitch = 0;
	}
}

#define STUDIO_TRACE_HITBOX 0x200

#ifndef SW_ENGINE
extern cvar_t sv_clienttrace;
#endif

hull_t *SV_HullForStudioModel( const edict_t *pEdict, const vec_t *mins, const vec_t *maxs, vec_t *offset, int *pNumHulls )
{
	qboolean useComplexHull = false;
	vec3_t size;
	float factor = 0.5;
	int bSkipShield = 0;

	VectorSubtract( maxs, mins, size );
	if ( VectorCompare( vec3_origin, size ) && !(gGlobalVariables.trace_flags & FTRACE_SIMPLEBOX) )
	{
		if ( pEdict->v.flags & FL_CLIENT )
		{
			if ( sv_clienttrace.value )
			{
				useComplexHull = true;
				factor = sv_clienttrace.value * 0.5;
				size[0] = size[1] = size[2] = 1;
			}
		}
		else
			useComplexHull = true;
	}

	if ( pEdict->v.gamestate == 1 && (g_bIsTerrorStrike == 1 || g_bIsCStrike == 1 || g_bIsCZero == 1) )
		bSkipShield = 1;

	if ( (sv.models[pEdict->v.modelindex]->flags & STUDIO_TRACE_HITBOX) || useComplexHull )
	{
		VectorScale( size, factor, size );
		VectorClear( offset );
		if ( pEdict->v.flags & FL_CLIENT )
		{
			vec3_t angles;
			int iBlend;
			byte blending[2], controller[4];
			mstudioseqdesc_t *pseqdesc;

			pstudiohdr = Mod_Extradata( sv.models[pEdict->v.modelindex] );
			pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + pEdict->v.sequence;
			VectorCopy( pEdict->v.angles, angles );
			R_StudioPlayerBlend( pseqdesc, &iBlend, &angles[0] );
			blending[0] = iBlend;
			blending[1] = 0;
			controller[0] = 127;
			controller[1] = 127;
			controller[2] = 127;
			controller[3] = 127;
			return R_StudioHull( sv.models[pEdict->v.modelindex], pEdict->v.frame, pEdict->v.sequence,
				angles, pEdict->v.origin, size, controller, blending, pNumHulls, pEdict, bSkipShield );
		}
		return R_StudioHull( sv.models[pEdict->v.modelindex], pEdict->v.frame, pEdict->v.sequence,
			pEdict->v.angles, pEdict->v.origin, size, pEdict->v.controller, pEdict->v.blending, pNumHulls, pEdict, bSkipShield );
	}
	*pNumHulls = 1;
	return SV_HullForEntity( (edict_t *)pEdict, mins, maxs, offset );
}

qboolean DoesSphereIntersect( float *vSphereCenter, float fSphereRadiusSquared, float *vLinePt, float *vLineDir )
{
	vec3_t P;
	float a, b, c, insideSqr;

	VectorSubtract( vLinePt, vSphereCenter, P );
	a = DotProduct( vLineDir, vLineDir );
	b = 2 * DotProduct( P, vLineDir );
	c = DotProduct( P, P ) - fSphereRadiusSquared;
	insideSqr = b * b - 4 * a * c;
	if ( insideSqr <= 0.000001f )
		return false;
	return true;
}

qboolean SV_CheckSphereIntersection( edict_t *ent, const vec_t *start, const vec_t *end )
{
	int i;
	float radiusSquared = 0;
	vec3_t maxDim;
	vec3_t traceOrg, traceDir;
	studiohdr_t *pstudiohdr;
	mstudioseqdesc_t *pseqdesc;

	if ( !(ent->v.flags & FL_CLIENT) )
		return true;

	VectorCopy( start, traceOrg );
	VectorSubtract( end, start, traceDir );

	pstudiohdr = Mod_Extradata( sv.models[ent->v.modelindex] );
	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + ent->v.sequence;
	for ( i = 0; i < 3; i++ )
	{
		maxDim[i] = fabs( pseqdesc->bbmin[i] ) > fabs( pseqdesc->bbmax[i] ) ? fabs( pseqdesc->bbmin[i] ) : fabs( pseqdesc->bbmax[i] );
		radiusSquared += maxDim[i] * maxDim[i];
	}
	return DoesSphereIntersect( ent->v.origin, radiusSquared, traceOrg, traceDir );
}

void AnimationAutomove( const edict_t *pEdict, float flTime )
{
}

void GetBonePosition( const edict_t *pEdict, int iBone, float *rgflOrigin, float *rgflAngles )
{
	pstudiohdr = Mod_Extradata( sv.models[pEdict->v.modelindex] );
	g_pSvBlendingAPI->SV_StudioSetupBones( sv.models[pEdict->v.modelindex], pEdict->v.frame,
		pEdict->v.sequence, pEdict->v.angles, pEdict->v.origin, pEdict->v.controller,
		pEdict->v.blending, iBone, pEdict );

	if ( rgflOrigin )
	{
		rgflOrigin[0] = bonetransform[iBone][0][3];
		rgflOrigin[1] = bonetransform[iBone][1][3];
		rgflOrigin[2] = bonetransform[iBone][2][3];
	}
}

void GetAttachment( const edict_t *pEdict, int iAttachment, float *rgflOrigin, float *rgflAngles )
{
	mstudioattachment_t *pattachment;
	vec3_t angles;

	pstudiohdr = Mod_Extradata( sv.models[pEdict->v.modelindex] );
	pattachment = (mstudioattachment_t *)((byte *)pstudiohdr + pstudiohdr->attachmentindex) + iAttachment;
	angles[2] = pEdict->v.angles[2];
	angles[0] = -pEdict->v.angles[0];
	angles[1] = pEdict->v.angles[1];
	g_pSvBlendingAPI->SV_StudioSetupBones( sv.models[pEdict->v.modelindex], pEdict->v.frame,
		pEdict->v.sequence, angles, pEdict->v.origin, pEdict->v.controller,
		pEdict->v.blending, pattachment->bone, pEdict );
	if ( rgflOrigin )
		VectorTransform( pattachment->org, bonetransform[pattachment->bone], rgflOrigin );
}

int ModelFrameCount( model_t *model )
{
	int count = 1;

	if ( !model )
		return 1;

	if ( model->type == mod_sprite )
	{
		msprite_t *psprite = (msprite_t *)model->cache.data;
		count = psprite->numframes;
	}
	else if ( model->type == mod_studio )
		count = R_StudioBodyVariations( model );
	if ( count <= 0 )
		count = 1;
	return count;
}

#ifdef HW_ENGINE

// These shared software renderer declarations survive in the hardware
// debug records without allocated storage.
static float viewmatrix[3][4];

static vec3_t gFakeHullMins = { -16, -16, -16 };
static vec3_t gFakeHullMaxs = { 16, 16, 16 };

static mstudiobodyparts_t *pbodypart;
static mstudiomodel_t *psubmodel;
// The software renderer sets this style. Hardware leaves it at zero,
// and Scout records it as const after eliminating its storage.
static int drawstyle;
static player_info_t *r_playerinfo;
static int r_playerindex;
static model_t *r_model;
static float r_gaitmovement;
static int g_ForcedFaceFlags;
static vec3_t g_ChromeOrigin;

static int chrome[2048][2];
static int g_NormalIndex[2048];
static int chromeage[128];
static vec_t r_chromeup[128][3];
static vec_t r_chromeright[128][3];
static int numlights;
static dlight_t *locallight[3];
static int locallinearlight[3][3];
static float locallightR2[3];
static float lightpos[2048][3][4];
static vec_t lightbonepos[128][3][3];
static int lightage[128];

static float *plightvalues;

#ifndef SW_ENGINE
auxvert_t *pauxverts;

int r_ambientlight;
float r_shadelight;
int r_amodels_drawn;
#endif
int r_smodels_total;

#ifndef SW_ENGINE
void R_StudioTransformVector( vec_t *in, vec_t *out );
void R_StudioTransformAuxVert( auxvert_t *av, int bone, vec_t *vert );
void R_StudioLighting( float *lv, int bone, int flags, vec_t *normal );
#else
static aedge_t aedges[12] =
{
	{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
	{ 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
	{ 0, 5 }, { 1, 4 }, { 2, 7 }, { 3, 6 }
};
#endif

qboolean R_StudioCheckBBox( void )
{
#ifdef SW_ENGINE
	int i, flags, numv;
	float zi, basepts[8][3], v0, v1, frac;
	finalvert_t *pv0, *pv1, viewpts[16];
	auxvert_t *pa0, *pa1, viewaux[16];
	mstudioseqdesc_t *pseqdesc;
	qboolean zclipped, zfullyclipped;
	unsigned int anyclip, allclip;
	int minz;

	currententity->trivial_accept = 0;
	if ( currententity->curstate.sequence >= pstudiohdr->numseq )
		currententity->curstate.sequence = 0;

	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + currententity->curstate.sequence;

	basepts[0][0] = basepts[1][0] = basepts[2][0] = basepts[3][0] = min( pstudiohdr->bbmin[0], pseqdesc->bbmin[0] );
	basepts[4][0] = basepts[5][0] = basepts[6][0] = basepts[7][0] = max( pstudiohdr->bbmax[0], pseqdesc->bbmax[0] );
	basepts[0][1] = basepts[3][1] = basepts[5][1] = basepts[6][1] = min( pstudiohdr->bbmin[1], pseqdesc->bbmin[1] );
	basepts[1][1] = basepts[2][1] = basepts[4][1] = basepts[7][1] = max( pstudiohdr->bbmax[1], pseqdesc->bbmax[1] );
	basepts[0][2] = basepts[1][2] = basepts[4][2] = basepts[5][2] = min( pstudiohdr->bbmin[2], pseqdesc->bbmin[2] );
	basepts[2][2] = basepts[3][2] = basepts[6][2] = basepts[7][2] = max( pstudiohdr->bbmax[2], pseqdesc->bbmax[2] );

	zclipped = false;
	zfullyclipped = true;
	minz = 9999;
	for ( i = 0; i < 8; ++i )
	{
		R_StudioTransformVector( basepts[i], viewaux[i].fv );
		if ( viewaux[i].fv[2] < ALIAS_Z_CLIP_PLANE )
		{
			viewpts[i].flags = ALIAS_Z_CLIP;
			zclipped = true;
		}
		else
		{
			if ( viewaux[i].fv[2] < minz )
				minz = viewaux[i].fv[2];
			viewpts[i].flags = 0;
			zfullyclipped = false;
		}
	}
	if ( zfullyclipped )
		return false;

	numv = 8;
	if ( zclipped )
	{
		for ( i = 0; i < 12; ++i )
		{
			pv0 = &viewpts[aedges[i].index0];
			pv1 = &viewpts[aedges[i].index1];
			if ( pv0->flags == pv1->flags )
				continue;
			pa0 = &viewaux[aedges[i].index0];
			pa1 = &viewaux[aedges[i].index1];
			frac = (ALIAS_Z_CLIP_PLANE - pa0->fv[2]) / (pa1->fv[2] - pa0->fv[2]);
			viewaux[numv].fv[0] = pa0->fv[0] + frac * (pa1->fv[0] - pa0->fv[0]);
			viewaux[numv].fv[1] = pa0->fv[1] + frac * (pa1->fv[1] - pa0->fv[1]);
			viewaux[numv].fv[2] = ALIAS_Z_CLIP_PLANE;
			viewpts[numv].flags = 0;
			numv++;
		}
	}

	anyclip = 0;
	allclip = ALIAS_XY_CLIP_MASK;
	for ( i = 0; i < numv; ++i )
	{
		if ( viewpts[i].flags & ALIAS_Z_CLIP )
			continue;
		zi = 1.0 / viewaux[i].fv[2];
		v0 = viewaux[i].fv[0] * xscale * zi + xcenter;
		v1 = viewaux[i].fv[1] * yscale * zi + ycenter;
		flags = 0;
		if ( v0 < r_refdef.fvrectx )
			flags |= ALIAS_LEFT_CLIP;
		if ( v1 < r_refdef.fvrecty )
			flags |= ALIAS_TOP_CLIP;
		if ( v0 > r_refdef.fvrectright )
			flags |= ALIAS_RIGHT_CLIP;
		if ( v1 > r_refdef.fvrectbottom )
			flags |= ALIAS_BOTTOM_CLIP;
		anyclip |= flags;
		allclip &= flags;
	}
	if ( allclip )
		return false;
	// Inferred loop completion test. Scout keeps only the common clip mask.
	return i == numv;
#else
	{
		mplane_t plane;
		vec3_t mins, maxs;
		int i;
		mstudioseqdesc_t *pseqdesc;

		if ( !VectorCompare( vec3_origin, pstudiohdr->bbmin ) )
		{
			VectorAdd( pstudiohdr->bbmin, currententity->origin, mins );
			VectorAdd( pstudiohdr->bbmax, currententity->origin, maxs );
		}
		else if ( !VectorCompare( vec3_origin, pstudiohdr->min ) )
		{
			VectorAdd( currententity->origin, pstudiohdr->min, mins );
			VectorAdd( currententity->origin, pstudiohdr->max, maxs );
		}
		else
		{
			VectorAdd( currententity->origin, gFakeHullMins, mins );
			VectorAdd( currententity->origin, gFakeHullMaxs, maxs );
		}

		if ( currententity->curstate.sequence >= pstudiohdr->numseq )
			currententity->curstate.sequence = 0;
		pseqdesc = (mstudioseqdesc_t *)( (byte *)pstudiohdr + pstudiohdr->seqindex ) + currententity->curstate.sequence;
		for ( i = 0; i < 8; ++i )
		{
			vec3_t p1, p2;

			p1[0] = ( i & 1 ) ? pseqdesc->bbmin[0] : pseqdesc->bbmax[0];
			p1[1] = ( i & 2 ) ? pseqdesc->bbmin[1] : pseqdesc->bbmax[1];
			p1[2] = ( i & 4 ) ? pseqdesc->bbmin[2] : pseqdesc->bbmax[2];

			R_StudioTransformVector( p1, p2 );
			if ( p2[0] < mins[0] ) mins[0] = p2[0];
			if ( p2[0] > maxs[0] ) maxs[0] = p2[0];
			if ( p2[1] < mins[1] ) mins[1] = p2[1];
			if ( p2[1] > maxs[1] ) maxs[1] = p2[1];
			if ( p2[2] < mins[2] ) mins[2] = p2[2];
			if ( p2[2] > maxs[2] ) maxs[2] = p2[2];
		}

		if ( !Host_IsSinglePlayerGame() && r_cullsequencebox.value )
		{
			if ( R_CullBox( mins, maxs ) )
				return false;
		}
		else
		{
			VectorCopy( vpn, plane.normal );
			plane.dist = DotProduct( plane.normal, r_origin );
			plane.type = 5;
			plane.signbits = SignbitsForPlane( &plane );
			if ( BoxOnPlaneSide( mins, maxs, &plane ) == 2 )
				return false;
		}
	}
	return true;
#endif
}

void R_StudioTransformVector( vec_t *in, vec_t *out )
{
#ifdef SW_ENGINE
	out[0] = DotProduct( in, aliastransform[0] ) + aliastransform[0][3];
	out[1] = DotProduct( in, aliastransform[1] ) + aliastransform[1][3];
	out[2] = DotProduct( in, aliastransform[2] ) + aliastransform[2][3];
#else
	out[0] = DotProduct( in, rotationmatrix[0] ) + rotationmatrix[0][3];
	out[1] = DotProduct( in, rotationmatrix[1] ) + rotationmatrix[1][3];
	out[2] = DotProduct( in, rotationmatrix[2] ) + rotationmatrix[2][3];
#endif
}

void BuildNormalIndexTable( void )
{
	int j, i;
	mstudiomesh_t *pmesh;

	for ( i = 0; i < psubmodel->numverts; i++ )
		g_NormalIndex[i] = -1;

	for ( j = 0; j < psubmodel->nummesh; j++ )
	{
		short *ptricmds;

		pmesh = (mstudiomesh_t *)((byte *)pstudiohdr + psubmodel->meshindex) + j;
		ptricmds = (short *)((byte *)pstudiohdr + pmesh->triindex);
		while ( (i = *ptricmds++) != 0 )
		{
			if ( i < 0 )
				i = -i;
			for ( ; i > 0; i--, ptricmds += 4 )
				if ( g_NormalIndex[ptricmds[0]] < 0 )
					g_NormalIndex[ptricmds[0]] = ptricmds[1];
		}
	}
}

#ifdef SW_ENGINE
void R_LightStrength( int bone, float *vert, float (*light)[4] );
void R_LightLambert( float (*light)[4], float *normal, int *lambert );
void R_StudioChrome( int *pchrome, int bone, vec_t *normal );
studiohdr_t *R_LoadTextures( model_t *psubmodel );
#endif
void BuildGlowShellVerts( vec3_t *pstudioverts, auxvert_t *pauxverts )
{
	int i;
	byte *pvertbone;
	vec3_t *pstudionorms;
	auxvert_t *av;
	float vscale = currententity->curstate.renderamt * 0.05;
#ifdef SW_ENGINE
	finalvert_t *fv = pfinalverts;
#endif

	pvertbone = (byte *)pstudiohdr + psubmodel->vertinfoindex;
	pstudionorms = (vec3_t *)((byte *)pstudiohdr + psubmodel->normindex);

	for ( i = 0; i < pstudiohdr->numbones; i++ )
		chromeage[i] = 0;

	for ( i = 0, av = pauxverts; i < psubmodel->numverts; i++, av++, pstudioverts++ )
	{
		vec3_t vert;

		VectorMA( *pstudioverts, vscale, pstudionorms[g_NormalIndex[i]], vert );
		R_StudioTransformAuxVert( av, pvertbone[i], vert );
#ifdef SW_ENGINE
		fv->flags = 0;
		if ( av->fv[2] < ALIAS_Z_CLIP_PLANE )
		{
			fv->flags |= ALIAS_Z_CLIP;
		}
		else
		{
			R_StudioProjectFinalVert( fv, av );
			if ( fv->v[0] < r_refdef.aliasvrect.x )
				fv->flags |= ALIAS_LEFT_CLIP;
			if ( fv->v[1] < r_refdef.aliasvrect.y )
				fv->flags |= ALIAS_TOP_CLIP;
			if ( fv->v[0] > r_refdef.aliasvrectright )
				fv->flags |= ALIAS_RIGHT_CLIP;
			if ( fv->v[1] > r_refdef.aliasvrectbottom )
				fv->flags |= ALIAS_BOTTOM_CLIP;
		}
		fv++;
#endif
	}
	g_ChromeOrigin[0] = cos( r_glowshellfreq.value * cl.time ) * 4000;
	g_ChromeOrigin[1] = sin( r_glowshellfreq.value * cl.time ) * 4000;
	g_ChromeOrigin[2] = cos( r_glowshellfreq.value * cl.time * 0.33 ) * 4000;
	tri.Color4ub( currententity->curstate.rendercolor.r, currententity->curstate.rendercolor.g,
		currententity->curstate.rendercolor.b, 255 );
}

#ifdef SW_ENGINE

void R_StudioDrawPoints( void )
{
	int i, j;
	byte *pvertbone;
	byte *pnormbone;
	vec3_t *pstudioverts;
	vec3_t *pstudionorms;
	studiohdr_t *ptexturehdr;
	mstudiotexture_t *ptexture;
	mstudiomesh_t *pmesh;
	finalvert_t *fv;
	auxvert_t *av;
	finalvert_t *pfv[3];
	float *lv;
	short *pskinref;

	pvertbone = (byte *)pstudiohdr + psubmodel->vertinfoindex;
	pnormbone = (byte *)pstudiohdr + psubmodel->norminfoindex;
	ptexturehdr = R_LoadTextures( r_model );
	ptexture = (mstudiotexture_t *)((byte *)ptexturehdr + ptexturehdr->textureindex);
	pmesh = (mstudiomesh_t *)((byte *)pstudiohdr + psubmodel->meshindex);
	pstudioverts = (vec3_t *)((byte *)pstudiohdr + psubmodel->vertindex);
	pstudionorms = (vec3_t *)((byte *)pstudiohdr + psubmodel->normindex);
	pskinref = (short *)((byte *)ptexturehdr + ptexturehdr->skinindex);
	if ( currententity->curstate.skin && currententity->curstate.skin < ptexturehdr->numskinfamilies )
		pskinref += currententity->curstate.skin * ptexturehdr->numskinref;

	r_anumverts = psubmodel->numverts;
	fv = pfinalverts;
	av = pauxverts;
	lv = plightvalues;

	if ( currententity->curstate.renderfx == kRenderFxGlowShell )
	{
		BuildNormalIndexTable();
		BuildGlowShellVerts( pstudioverts, pauxverts );
	}
	else
	{
		for ( i = 0; i < r_anumverts; i++, av++, pstudioverts++ )
		{
			R_StudioTransformAuxVert( av, pvertbone[i], *pstudioverts );
			fv->flags = 0;
			if ( av->fv[2] < ALIAS_Z_CLIP_PLANE )
			{
				fv->flags |= ALIAS_Z_CLIP;
			}
			else
			{
				R_StudioProjectFinalVert( fv, av );
				if ( fv->v[0] < r_refdef.aliasvrect.x )
					fv->flags |= ALIAS_LEFT_CLIP;
				if ( fv->v[1] < r_refdef.aliasvrect.y )
					fv->flags |= ALIAS_TOP_CLIP;
				if ( fv->v[0] > r_refdef.aliasvrectright )
					fv->flags |= ALIAS_RIGHT_CLIP;
				if ( fv->v[1] > r_refdef.aliasvrectbottom )
					fv->flags |= ALIAS_BOTTOM_CLIP;
			}
			fv++;
		}
	}

	drawstyle = r_fullbright.value > 1;
	for ( j = 0; j < psubmodel->nummesh; j++ )
	{
		int flags;
		flags = ptexture[pskinref[pmesh[j].skinref]].flags | g_ForcedFaceFlags;
		for ( i = 0; i < pmesh[j].numnorms; i++, lv++, pnormbone++, pstudionorms++ )
		{
			R_StudioLighting( lv, *pnormbone, flags, *pstudionorms );
			if ( flags & STUDIO_NF_CHROME )
				R_StudioChrome( chrome[lv - plightvalues], *pnormbone, *pstudionorms );
		}
	}

	pvertbone = (byte *)pstudiohdr + psubmodel->vertinfoindex;
	pstudioverts = (vec3_t *)((byte *)pstudiohdr + psubmodel->vertindex);
	pstudionorms = (vec3_t *)((byte *)pstudiohdr + psubmodel->normindex);
	for ( i = 0; i < r_anumverts; i++, pstudioverts++, pvertbone++ )
		R_LightStrength( *pvertbone, *pstudioverts, lightpos[i] );

	r_affinetridesc.numtriangles = 1;
	for ( j = 0; j < psubmodel->nummesh; j++, pmesh++ )
	{
		short *ptricmds;
		int k;

		switch ( (int)r_fullbright.value )
		{
		case 0:
		case 1:
			if ( ptexture[pskinref[pmesh->skinref]].flags & STUDIO_NF_CHROME )
				drawstyle = 2;
			else
				drawstyle = 0;
			break;
		default:
			drawstyle = 1;
			break;
		}
		if ( g_ForcedFaceFlags & STUDIO_NF_CHROME )
			drawstyle = 2;

		R_StudioSetupSkin( ptexturehdr, pskinref[pmesh->skinref] );
		r_affinetridesc.drawtype = 0;
		ptricmds = (short *)((byte *)pstudiohdr + pmesh->triindex);
		while ( (i = *ptricmds++) != 0 )
		{
			int type;
			mtriangle_t *ptri;
			mtriangle_t tri;

			ptri = &tri;
			ptri->facesfront = 1;
			if ( i < 0 )
			{
				i = -i;
				type = 0;
			}
			else
				type = 1;

			for ( k = 0; k < i; k++ )
			{
				ptri->vertindex[2] = ptricmds[0];
				pfv[2] = &pfinalverts[ptri->vertindex[2]];
				switch ( drawstyle )
				{
				case 0:
					pfv[2]->v[2] = ptricmds[2] << 16;
					pfv[2]->v[3] = ptricmds[3] << 16;
					pfv[2]->v[4] = plightvalues[ptricmds[1]];
					R_LightLambert( lightpos[ptricmds[0]], pstudionorms[ptricmds[1]], &pfv[2]->v[4] );
					break;
				case 1:
					pfv[2]->v[2] = 0;
					pfv[2]->v[3] = 0;
					pfv[2]->v[4] = plightvalues[ptricmds[1]];
					R_LightLambert( lightpos[ptricmds[0]], pstudionorms[ptricmds[1]], &pfv[2]->v[4] );
					break;
				case 2:
					pfv[2]->v[2] = chrome[ptricmds[1]][0];
					pfv[2]->v[3] = chrome[ptricmds[1]][1];
					pfv[2]->v[4] = plightvalues[ptricmds[1]];
					R_LightLambert( lightpos[ptricmds[0]], pstudionorms[ptricmds[1]], &pfv[2]->v[4] );
					break;
				}

				if ( k >= 2 )
				{
					if ( !(pfv[0]->flags & pfv[1]->flags & pfv[2]->flags & ALIAS_CLIP_MASK) )
					{
						if ( !((pfv[0]->flags | pfv[1]->flags | pfv[2]->flags) & ALIAS_CLIP_MASK) )
						{
							r_affinetridesc.pfinalverts = pfinalverts;
							r_affinetridesc.ptriangles = ptri;
							D_PolysetDraw();
						}
						else
							R_AliasClipTriangle( ptri );
					}
				}
				if ( type == 1 )
				{
					if ( !(k & 1) )
					{
						ptri->vertindex[0] = ptri->vertindex[2];
						pfv[0] = pfv[2];
					}
					else
					{
						ptri->vertindex[1] = ptri->vertindex[2];
						pfv[1] = pfv[2];
					}
				}
				else
				{
					if ( k == 0 )
					{
						ptri->vertindex[0] = ptri->vertindex[2];
						pfv[0] = pfv[2];
					}
					ptri->vertindex[1] = ptri->vertindex[2];
					pfv[1] = pfv[2];
				}
				ptricmds += 4;
			}
		}
	}
}
#endif
qboolean IsFlippedViewModel( void )
{
	return cl_righthand && cl_righthand->value > 0 && &cl.viewent && cl.viewent.index == currententity->index;
}

float h_scale = 1.5f;

void R_StudioSetUpTransform( int trivial_accept )
{
	int i;
	vec3_t angles;
	vec3_t modelpos;

	VectorCopy( currententity->origin, modelpos );

	angles[2] = currententity->curstate.angles[2];
	angles[0] = currententity->curstate.angles[0];
	angles[1] = currententity->curstate.angles[1];

	if (currententity->curstate.movetype == MOVETYPE_STEP)
	{
		float f = 0;
		float d;

		if ( ( cl.time < currententity->curstate.animtime + 1.0f ) &&
			 ( currententity->curstate.animtime != currententity->latched.prevanimtime ) )
		{
			f = (cl.time - currententity->curstate.animtime) / (currententity->curstate.animtime - currententity->latched.prevanimtime);
		}

		if (r_dointerp)
		{
			f = f - 1.0;
		}
		else
		{
			f = 0;
		}

		for (i = 0; i < 3; i++)
		{
			modelpos[i] += (currententity->origin[i] - currententity->latched.prevorigin[i]) * f;
		}

		for (i = 0; i < 3; i++)
		{
			float ang1, ang2;

			ang1 = currententity->angles[i];
			ang2 = currententity->latched.prevangles[i];

			d = ang1 - ang2;
			if (d > 180)
			{
				d -= 360;
			}
			else if (d < -180)
			{
				d += 360;
			}

			angles[i] += d * f;
		}
	}
	else if ( currententity->curstate.movetype != MOVETYPE_NONE )
	{
		VectorCopy( currententity->angles, angles );
	}

	angles[0] = -angles[0];
	AngleMatrix (angles, rotationmatrix);
#ifdef SW_ENGINE
	VectorCopy( vright, viewmatrix[0] );
	VectorCopy( vup, viewmatrix[1] );
	VectorInverse( viewmatrix[1] );
	VectorCopy( vpn, viewmatrix[2] );
	rotationmatrix[0][3] = modelpos[0] - r_origin[0];
	rotationmatrix[1][3] = modelpos[1] - r_origin[1];
	rotationmatrix[2][3] = modelpos[2] - r_origin[2];
	R_ConcatTransforms( viewmatrix, rotationmatrix, aliastransform );

	if ( trivial_accept )
	{
		for ( i = 0; i < 4; ++i )
		{
			aliastransform[0][i] *= aliasxscale * (1.0 / 0x80000000);
			aliastransform[1][i] *= aliasyscale * (1.0 / 0x80000000);
			aliastransform[2][i] *= 1.0 / 0x80000000;
		}
	}
#endif
	rotationmatrix[0][3] = modelpos[0];
	rotationmatrix[1][3] = modelpos[1];
	rotationmatrix[2][3] = modelpos[2];
}

void VectorIRotate(vec_t *in1, float (*in2)[4], vec_t *out)
{
	out[0] = in1[0]*in2[0][0] + in1[1]*in2[1][0] + in1[2]*in2[2][0];
	out[1] = in1[0]*in2[0][1] + in1[1]*in2[1][1] + in1[2]*in2[2][1];
	out[2] = in1[0]*in2[0][2] + in1[1]*in2[1][2] + in1[2]*in2[2][2];
}

float CL_StudioEstimateInterpolant( void )
{
	float dadt = 1.0;
	if ( r_dointerp && currententity->curstate.animtime >= currententity->latched.prevanimtime + 0.01 )
	{
		dadt = ( cl.time - currententity->curstate.animtime ) / 0.1;
		if ( dadt > 2 )
			dadt = 2;
	}
	return dadt;
}

void R_StudioCalcRotations( vec3_t *pos, vec4_t *q, mstudioseqdesc_t *pseqdesc, mstudioanim_t *panim, float f )
{
	int i;
	int frame;
	mstudiobone_t *pbone;

	float s;
	float adj[MAXSTUDIOCONTROLLERS];
	float dadt;

	if (f > pseqdesc->numframes - 1)
	{
		f = 0;
	}
	else if ( f < -0.01 )
	{
		f = -0.01;
	}

	frame = (int)f;

	dadt = CL_StudioEstimateInterpolant( );
	s = (f - frame);

	pbone = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);

	R_StudioCalcBoneAdj( dadt, adj, currententity->curstate.controller, currententity->latched.prevcontroller, currententity->mouth.mouthopen );

	for (i = 0; i < pstudiohdr->numbones; i++, pbone++, panim++)
	{
		R_StudioCalcBoneQuaterion( frame, s, pbone, panim, adj, q[i] );

		R_StudioCalcBonePosition( frame, s, pbone, panim, adj, pos[i] );
	}

	if (pseqdesc->motiontype & STUDIO_X)
	{
		pos[pseqdesc->motionbone][0] = 0.0;
	}
	if (pseqdesc->motiontype & STUDIO_Y)
	{
		pos[pseqdesc->motionbone][1] = 0.0;
	}
	if (pseqdesc->motiontype & STUDIO_Z)
	{
		pos[pseqdesc->motionbone][2] = 0.0;
	}

	s = 0 * ((1.0 - (f - (int)(f))) / (pseqdesc->numframes)) * currententity->curstate.framerate;

	if (pseqdesc->motiontype & STUDIO_LX)
	{
		pos[pseqdesc->motionbone][0] += s * pseqdesc->linearmovement[0];
	}
	if (pseqdesc->motiontype & STUDIO_LY)
	{
		pos[pseqdesc->motionbone][1] += s * pseqdesc->linearmovement[1];
	}
	if (pseqdesc->motiontype & STUDIO_LZ)
	{
		pos[pseqdesc->motionbone][2] += s * pseqdesc->linearmovement[2];
	}
}

float CL_StudioEstimateFrame( mstudioseqdesc_t *pseqdesc )
{
	double dfdt, f;

	if ( r_dointerp )
	{
		if ( cl.time < currententity->curstate.animtime )
			dfdt = 0;
		else
			dfdt = ( cl.time - currententity->curstate.animtime ) * currententity->curstate.framerate * pseqdesc->fps;
	}
	else
		dfdt = 0;

	if ( pseqdesc->numframes > 1 )
	{
		float baseframe = currententity->curstate.frame;
		f = baseframe * ( pseqdesc->numframes - 1 ) / 256.0;
	}
	else
		f = 0;
	f += dfdt;
	if ( pseqdesc->flags & STUDIO_LOOPING )
	{
		if ( pseqdesc->numframes > 1 )
			f -= (int)( f / ( pseqdesc->numframes - 1 ) ) * ( pseqdesc->numframes - 1 );
		if ( f < 0 )
			f += pseqdesc->numframes - 1;
	}
	else
	{
		if ( f >= pseqdesc->numframes - 1.001 )
			f = pseqdesc->numframes - 1.001;
		if ( f < 0 )
			f = 0;
	}
	return f;
}

float CL_GetEstimatedFrame( cl_entity_t *ent )
{
	float f;
	studiohdr_t *pstudiohdr;
	mstudioseqdesc_t *pseqdesc;
	cl_entity_t *oldce = currententity;
	if ( !ent->model )
		return 0;
	if ( ent->model->type != mod_studio )
		return 0;
	pstudiohdr = Mod_Extradata( ent->model );
	if ( !pstudiohdr )
		return 0;

	pseqdesc = (mstudioseqdesc_t *)( (byte *)pstudiohdr + pstudiohdr->seqindex ) + ent->curstate.sequence;
	currententity = ent;
	f = CL_StudioEstimateFrame( pseqdesc );
	currententity = oldce;
	return f;
}

void R_StudioSetupBones( void )
{
	int i;
	double f;

	mstudiobone_t *pbones;
	mstudioseqdesc_t *pseqdesc;
	mstudioanim_t *panim;

	static vec_t pos[MAXSTUDIOBONES][3];
	static vec4_t q[MAXSTUDIOBONES];
	float bonematrix[3][4];

	static vec_t pos2[MAXSTUDIOBONES][3];
	static vec4_t q2[MAXSTUDIOBONES];
	static vec_t pos3[MAXSTUDIOBONES][3];
	static vec4_t q3[MAXSTUDIOBONES];
	static vec_t pos4[MAXSTUDIOBONES][3];
	static vec4_t q4[MAXSTUDIOBONES];

	if (currententity->curstate.sequence >=  pstudiohdr->numseq)
	{
		currententity->curstate.sequence = 0;
	}

	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + currententity->curstate.sequence;

	f = CL_StudioEstimateFrame( pseqdesc );
	panim = R_GetAnim( r_model, pseqdesc );
	R_StudioCalcRotations( pos, q, pseqdesc, panim, f );

	if (pseqdesc->numblends > 1)
	{
		float s;
		float dadt;

		panim += pstudiohdr->numbones;
		R_StudioCalcRotations( pos2, q2, pseqdesc, panim, f );

		dadt = CL_StudioEstimateInterpolant();
		s = (currententity->curstate.blending[0] * dadt + currententity->latched.prevblending[0] * (1.0 - dadt)) / 255.0;

		R_StudioSlerpBones( q, pos, q2, pos2, s );

		if (pseqdesc->numblends == 4)
		{
			panim += pstudiohdr->numbones;
			R_StudioCalcRotations( pos3, q3, pseqdesc, panim, f );

			panim += pstudiohdr->numbones;
			R_StudioCalcRotations( pos4, q4, pseqdesc, panim, f );

			s = (currententity->curstate.blending[0] * dadt + currententity->latched.prevblending[0] * (1.0 - dadt)) / 255.0;
			R_StudioSlerpBones( q3, pos3, q4, pos4, s );

			s = (currententity->curstate.blending[1] * dadt + currententity->latched.prevblending[1] * (1.0 - dadt)) / 255.0;
			R_StudioSlerpBones( q, pos, q3, pos3, s );
		}
	}

	if (r_dointerp &&
		currententity->latched.sequencetime &&
		( currententity->latched.sequencetime + 0.2 > cl.time ) &&
		( currententity->latched.prevsequence < pstudiohdr->numseq ))
	{
		static vec_t pos1b[MAXSTUDIOBONES][3];
		static vec4_t q1b[MAXSTUDIOBONES];
		float s;

		pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + currententity->latched.prevsequence;
		panim = R_GetAnim( r_model, pseqdesc );

		R_StudioCalcRotations( pos1b, q1b, pseqdesc, panim, currententity->latched.prevframe );

		if (pseqdesc->numblends > 1)
		{
			panim += pstudiohdr->numbones;
			R_StudioCalcRotations( pos2, q2, pseqdesc, panim, currententity->latched.prevframe );

			s = (currententity->latched.prevseqblending[0]) / 255.0;
			R_StudioSlerpBones( q1b, pos1b, q2, pos2, s );

			if (pseqdesc->numblends == 4)
			{
				panim += pstudiohdr->numbones;
				R_StudioCalcRotations( pos3, q3, pseqdesc, panim, currententity->latched.prevframe );

				panim += pstudiohdr->numbones;
				R_StudioCalcRotations( pos4, q4, pseqdesc, panim, currententity->latched.prevframe );

				s = (currententity->latched.prevseqblending[0]) / 255.0;
				R_StudioSlerpBones( q3, pos3, q4, pos4, s );

				s = (currententity->latched.prevseqblending[1]) / 255.0;
				R_StudioSlerpBones( q1b, pos1b, q3, pos3, s );
			}
		}

		s = 1.0 - (cl.time - currententity->latched.sequencetime) / 0.2;
		R_StudioSlerpBones( q, pos, q1b, pos1b, s );
	}
	else
	{
		currententity->latched.prevframe = f;
	}

	pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
	if ( r_playerinfo && r_playerinfo->gaitsequence != 0 )
	{
		if (r_playerinfo->gaitsequence >=  pstudiohdr->numseq)
		{
			r_playerinfo->gaitsequence = 0;
		}
		pseqdesc = (mstudioseqdesc_t *)( (byte *)pstudiohdr + pstudiohdr->seqindex ) + r_playerinfo->gaitsequence;

		panim = R_GetAnim( r_model, pseqdesc );
		R_StudioCalcRotations( pos2, q2, pseqdesc, panim, r_playerinfo->gaitframe );

		for ( i = 0; i < pstudiohdr->numbones; ++i )
		{
			if ( !Q_strcmp( pbones[i].name, "Bip01 Spine" ) )
				break;
			Q_memcpy( pos[i], pos2[i], sizeof( pos[i] ) );
			Q_memcpy( q[i], q2[i], sizeof( q[i] ) );
		}
	}

	for ( i = 0; i < pstudiohdr->numbones; ++i )
	{
		QuaternionMatrix( q[i], bonematrix );
		bonematrix[0][3] = pos[i][0];
		bonematrix[1][3] = pos[i][1];
		bonematrix[2][3] = pos[i][2];

		if ( pbones[i].parent == -1 )
		{
#ifdef SW_ENGINE
			R_ConcatTransforms( aliastransform, bonematrix, bonetransform[i] );
#else
			R_ConcatTransforms( rotationmatrix, bonematrix, bonetransform[i] );
#endif
			R_ConcatTransforms( rotationmatrix, bonematrix, lighttransform[i] );
			CL_FxTransform( currententity, bonetransform[i] );
		}
		else
		{
			R_ConcatTransforms( bonetransform[pbones[i].parent], bonematrix, bonetransform[i] );
			R_ConcatTransforms( lighttransform[pbones[i].parent], bonematrix, lighttransform[i] );
		}
	}
}

void MatrixCopy(float (*in)[4], float (*out)[4])
{
	Q_memcpy( out, in, sizeof( float ) * 12 );
}

void R_StudioSaveBones()
{
	int i;
	mstudiobone_t *pbones = (mstudiobone_t *)( (byte *)pstudiohdr + pstudiohdr->boneindex );
	cached_numbones = pstudiohdr->numbones;
	for ( i = 0; i < pstudiohdr->numbones; ++i )
	{
		Q_strncpy( cached_bonename[i], pbones[i].name, sizeof( cached_bonename[i] ) - 1 );
		cached_bonename[i][sizeof( cached_bonename[i] ) - 1] = 0;
		MatrixCopy( bonetransform[i], cached_bonetransform[i] );
		MatrixCopy( lighttransform[i], cached_lighttransform[i] );
	}
}

void R_StudioMergeBones( model_t *psubmodel )
{
	int i, j;
	double f;
	int do_hunt = true;
	mstudiobone_t *pbones;
	mstudioseqdesc_t *pseqdesc;
	mstudioanim_t *panim;
	static vec3_t pos[MAXSTUDIOBONES];
	float bonematrix[3][4];
	static vec4_t q[MAXSTUDIOBONES];

	if ( currententity->curstate.sequence >= pstudiohdr->numseq )
		currententity->curstate.sequence = 0;
	pseqdesc = (mstudioseqdesc_t *)( (byte *)pstudiohdr + pstudiohdr->seqindex ) + currententity->curstate.sequence;
	f = CL_StudioEstimateFrame( pseqdesc );
	panim = R_GetAnim( psubmodel, pseqdesc );
	R_StudioCalcRotations( pos, q, pseqdesc, panim, f );

	pbones = (mstudiobone_t *)( (byte *)pstudiohdr + pstudiohdr->boneindex );
	for ( i = 0; i < pstudiohdr->numbones; ++i )
	{
		for ( j = 0; j < cached_numbones; ++j )
		{
			if ( !Q_stricmp( pbones[i].name, cached_bonename[j] ) )
			{
				MatrixCopy( cached_bonetransform[j], bonetransform[i] );
				MatrixCopy( cached_lighttransform[j], lighttransform[i] );
				break;
			}
		}
		if ( j >= cached_numbones )
		{
			QuaternionMatrix( q[i], bonematrix );
			bonematrix[0][3] = pos[i][0];
			bonematrix[1][3] = pos[i][1];
			bonematrix[2][3] = pos[i][2];

			if ( pbones[i].parent == -1 )
			{
#ifdef SW_ENGINE
				R_ConcatTransforms( aliastransform, bonematrix, bonetransform[i] );
#else
				R_ConcatTransforms( rotationmatrix, bonematrix, bonetransform[i] );
#endif
				R_ConcatTransforms( rotationmatrix, bonematrix, lighttransform[i] );
				CL_FxTransform( currententity, bonetransform[i] );
			}
			else
			{
				R_ConcatTransforms( bonetransform[pbones[i].parent], bonematrix, bonetransform[i] );
				R_ConcatTransforms( lighttransform[pbones[i].parent], bonematrix, lighttransform[i] );
			}
		}
	}
}

int boxpnt[6][4] =
{
	{ 0, 4, 6, 2 },
	{ 0, 1, 5, 4 },
	{ 0, 2, 3, 1 },
	{ 7, 5, 1, 3 },
	{ 7, 3, 2, 6 },
	{ 7, 6, 4, 5 }
};

vec_t hullcolor[8][3] =
{
	{ 1.0, 1.0, 1.0 },
	{ 1.0, 0.5, 0.5 },
	{ 0.5, 1.0, 0.5 },
	{ 1.0, 1.0, 0.5 },
	{ 0.5, 0.5, 1.0 },
	{ 1.0, 0.5, 1.0 },
	{ 0.5, 1.0, 1.0 },
	{ 1.0, 1.0, 1.0 }
};

void R_StudioDrawHulls( void )
{
	int i, j;
	float lv;
	vec3_t tmp, p[8];
	mstudiobbox_t *pbbox = (mstudiobbox_t *)((byte *)pstudiohdr + pstudiohdr->hitboxindex);

	tri.SpriteTexture( cl_sprite_white, 0 );
	for ( i = 0; i < pstudiohdr->numhitboxes; i++ )
	{
		for ( j = 0; j < 8; j++ )
		{
			tmp[0] = (j & 1) ? pbbox[i].bbmin[0] : pbbox[i].bbmax[0];
			tmp[1] = (j & 2) ? pbbox[i].bbmin[1] : pbbox[i].bbmax[1];
			tmp[2] = (j & 4) ? pbbox[i].bbmin[2] : pbbox[i].bbmax[2];
			VectorTransform( tmp, lighttransform[pbbox[i].bone], p[j] );
		}
		tri.Begin( TRI_QUADS );
		j = pbbox[i].group % 8;
		tri.Color4f( hullcolor[j][0], hullcolor[j][1], hullcolor[j][2], 1 );
		tri.TexCoord2f( 0, 0 );
		for ( j = 0; j < 6; j++ )
		{
			tmp[0] = tmp[1] = tmp[2] = 0;
			tmp[j % 3] = j < 3 ? 1 : -1;
			R_StudioLighting( &lv, pbbox[i].bone, 0, tmp );
#ifdef SW_ENGINE
			lv *= 1.0 / 65536;
#endif
			tri.Brightness( lv );
			tri.Vertex3fv( p[boxpnt[j][0]] );
			tri.Vertex3fv( p[boxpnt[j][1]] );
			tri.Vertex3fv( p[boxpnt[j][2]] );
			tri.Vertex3fv( p[boxpnt[j][3]] );
		}
		tri.End();
	}
}

void R_StudioAbsBB( void )
{
	int j;
	float lv;
	vec3_t tmp, p[8];
	mstudiobone_t *pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
	mstudioseqdesc_t *pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + currententity->curstate.sequence;

	tri.RenderMode( kRenderTransAdd );
	tri.SpriteTexture( cl_sprite_white, 0 );

	for ( j = 0; j < 8; j++ )
	{
		p[j][0] = (j & 1) ? pseqdesc->bbmin[0] : pseqdesc->bbmax[0];
		p[j][1] = (j & 2) ? pseqdesc->bbmin[1] : pseqdesc->bbmax[1];
		p[j][2] = (j & 4) ? pseqdesc->bbmin[2] : pseqdesc->bbmax[2];
		VectorAdd( p[j], currententity->origin, p[j] );
	}
	tri.Begin( TRI_QUADS );
	tri.Color4f( 0.5, 0.5, 1, 1 );
	for ( j = 0; j < 6; j++ )
	{
		tmp[0] = tmp[1] = tmp[2] = 0;
		tmp[j % 3] = j < 3 ? 1 : -1;
		R_StudioLighting( &lv, -1, 0, tmp );
#ifdef SW_ENGINE
		lv *= 1.0 / 65536;
#endif
		tri.Brightness( lv );
		tri.Vertex3fv( p[boxpnt[j][0]] );
		tri.Vertex3fv( p[boxpnt[j][1]] );
		tri.Vertex3fv( p[boxpnt[j][2]] );
		tri.Vertex3fv( p[boxpnt[j][3]] );
	}
	tri.End();
	tri.RenderMode( kRenderNormal );
}

void R_StudioDrawBones( void )
{
	int i, j, k;
	float lv;
	vec3_t tmp, p[8];
	vec3_t up, right, forward, a1;
	mstudiobone_t *pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);

	tri.SpriteTexture( cl_sprite_white, 0 );
	for ( i = 0; i < pstudiohdr->numbones; i++ )
	{
		k = pbones[i].parent;
		if ( k == -1 )
			continue;

		up[0] = lighttransform[i][0][3] - lighttransform[k][0][3];
		up[1] = lighttransform[i][1][3] - lighttransform[k][1][3];
		up[2] = lighttransform[i][2][3] - lighttransform[k][2][3];
		a1[0] = a1[1] = a1[2] = 1;
		if ( up[0] > up[1] )
		{
			if ( up[0] > up[2] ) a1[0] = 0;
			else a1[2] = 0;
		}
		else
		{
			if ( up[1] > up[2] ) a1[1] = 0;
			else a1[2] = 0;
		}

		CrossProduct( up, a1, right );
		VectorNormalize( right );
		CrossProduct( up, right, forward );
		VectorNormalize( forward );
		VectorScale( right, 2, right );
		VectorScale( forward, 2, forward );

		for ( j = 0; j < 8; j++ )
		{
			p[j][0] = lighttransform[k][0][3];
			p[j][1] = lighttransform[k][1][3];
			p[j][2] = lighttransform[k][2][3];
			if ( j & 1 )
			{
				VectorSubtract( p[j], right, p[j] );
			}
			else
			{
				VectorAdd( p[j], right, p[j] );
			}
			if ( j & 2 )
			{
				VectorSubtract( p[j], forward, p[j] );
			}
			else
			{
				VectorAdd( p[j], forward, p[j] );
			}
			if ( !(j & 4) )
			{
				VectorAdd( p[j], up, p[j] );
			}
		}
		VectorNormalize( up );
		VectorNormalize( right );
		VectorNormalize( forward );

		tri.Begin( TRI_QUADS );
		tri.Color4f( 1, 1, 1, 1 );
		tri.TexCoord2f( 0, 0 );
		for ( j = 0; j < 6; j++ )
		{
			switch ( j )
			{
			case 0: VectorCopy( right, tmp ); break;
			case 1: VectorCopy( forward, tmp ); break;
			case 2: VectorCopy( up, tmp ); break;
			case 3: VectorScale( right, -1, tmp ); break;
			case 4: VectorScale( forward, -1, tmp ); break;
			case 5: VectorScale( up, -1, tmp ); break;
			}
			R_StudioLighting( &lv, -1, 0, tmp );
#ifdef SW_ENGINE
			lv *= 1.0 / 65536;
#endif
			tri.Brightness( lv );
			tri.Vertex3fv( p[boxpnt[j][0]] );
			tri.Vertex3fv( p[boxpnt[j][1]] );
			tri.Vertex3fv( p[boxpnt[j][2]] );
			tri.Vertex3fv( p[boxpnt[j][3]] );
		}
		tri.End();
	}
}

void R_StudioTransformAuxVert( auxvert_t *av, int bone, vec_t *vert )
{
	av->fv[0] = DotProduct( vert, bonetransform[bone][0] ) + bonetransform[bone][0][3];
	av->fv[1] = DotProduct( vert, bonetransform[bone][1] ) + bonetransform[bone][1][3];
	av->fv[2] = DotProduct( vert, bonetransform[bone][2] ) + bonetransform[bone][2][3];
}

#ifdef SW_ENGINE
void R_StudioProjectFinalVert( finalvert_t *fv, auxvert_t *av )
{
	float zi = 1.0 / av->fv[2];

	fv->v[5] = zi * ziscale;
	fv->v[0] = av->fv[0] * aliasxscale * zi + aliasxcenter;
	fv->v[1] = av->fv[1] * aliasyscale * zi + aliasycenter;
}
#endif
void R_StudioLighting( float *lv, int bone, int flags, vec_t *normal )
{
	float illum, lightcos;

	illum = r_ambientlight;
	if ( (flags & STUDIO_NF_FLATSHADE) && drawstyle != 1 )
	{
		illum += r_shadelight * 0.8;
	}
	else
	{
		float r;

		if ( bone != -1 )
			lightcos = DotProduct( normal, r_blightvec[bone] );
		else
			lightcos = DotProduct( normal, r_plightvec );
		if ( lightcos > 1 )
			lightcos = 1;

		r = v_lambert1;
		if ( r >= 1.0 )
		{
			illum += r_shadelight;
			lightcos = (lightcos + (r - 1.0)) / r;
			if ( lightcos > 0 )
				illum -= r_shadelight * lightcos;
		}
		else
		{
			lightcos = (r - lightcos) / (r + 1);
			if ( lightcos > 0 )
				illum += r_shadelight * lightcos;
		}
		if ( illum <= 0 )
			illum = 0;
	}

	if ( illum > 255 )
		illum = 255;
#ifdef SW_ENGINE
	*lv = (float)lightgammatable[(int)(illum * 4)] * 64;
#else
	*lv = (1.0 / 1023.0) * (float)lightgammatable[(int)(illum * 4)];
#endif
}

void R_LightStrength(int bone, float *vert, float (*light)[4])
{
	int i;
	if ( lightage[bone] != r_smodels_total )
	{
		for ( i = 0; i < numlights; i++ )
		{
			vec3_t lpos;
			lpos[0] = locallight[i]->origin[0] - lighttransform[bone][0][3];
			lpos[1] = locallight[i]->origin[1] - lighttransform[bone][1][3];
			lpos[2] = locallight[i]->origin[2] - lighttransform[bone][2][3];
			VectorIRotate( lpos, lighttransform[bone], lightbonepos[bone][i] );
		}
		lightage[bone] = r_smodels_total;
	}

	for ( i = 0; i < numlights; i++ )
	{
		VectorSubtract( vert, lightbonepos[bone][i], light[i] );
		light[i][3] = 0;
	}
}

#ifdef SW_ENGINE
void R_LightLambert( float (*light)[4], float *normal, int *lambert )
{
	int i;
	int adj = 0;
	float c;

	if ( !numlights )
		return;

	for ( i = 0; i < numlights; i++ )
	{
		c = -DotProduct( normal, light[i] );
		if ( c > 0 )
		{
			if ( !light[i][3] )
			{
				float r, r2;
				r2 = DotProduct( light[i], light[i] );
				if ( r2 > 0 )
				{
					r = sqrt( r2 );
					light[i][3] = locallightR2[i] / (r2 * r);
					if ( light[i][3] > 2 )
						light[i][3] = 2;
				}
				else
					light[i][3] = 1;
			}
			c *= light[i][3];
			adj += c * 1024;
		}
	}
	if ( adj )
	{
		*lambert = lineargammatable[*lambert >> 6] + adj;
		if ( *lambert > 1023 )
			*lambert = 65408;
		else
			*lambert = screengammatable[*lambert] << 6;
	}
}
#else
void R_LightLambert( float (*light)[4], float *normal, float *src, float *lambert )
{
	int i;
	float adjr = 0, adjg = 0, adjb = 0;
	float c;

	if ( !numlights )
	{
		VectorCopy( src, lambert );
		return;
	}

	for ( i = 0; i < numlights; i++ )
	{
		c = -DotProduct( normal, light[i] );
		if ( c > 0 )
		{
			if ( !light[i][3] )
			{
				float r, r2;
				r2 = DotProduct( light[i], light[i] );
				if ( r2 > 0 )
				{
					r = sqrt( r2 );
					light[i][3] = locallightR2[i] / (r2 * r);
				}
				else
					light[i][3] = 1;
			}
			c *= light[i][3];
			adjr += locallinearlight[i][0] * c;
			adjg += locallinearlight[i][1] * c;
			adjb += locallinearlight[i][2] * c;
		}
	}

	if ( adjr || adjg || adjb )
	{
		int j;
		j = lineargammatable[(int)(src[0] * 1023)] + adjr;
		if ( j > 1023 )
			lambert[0] = 1;
		else
			lambert[0] = screengammatable[j] / 1023.0;
		j = lineargammatable[(int)(src[1] * 1023)] + adjg;
		if ( j > 1023 )
			lambert[1] = 1;
		else
			lambert[1] = screengammatable[j] / 1023.0;
		j = lineargammatable[(int)(src[2] * 1023)] + adjb;
		if ( j > 1023 )
			lambert[2] = 1;
		else
			lambert[2] = screengammatable[j] / 1023.0;
	}
	else
	{
		VectorCopy( src, lambert );
	}
}
#endif
#ifdef SW_ENGINE
#define STUDIO_TEX_SCALE (32 * 65536)
#else
#define STUDIO_TEX_SCALE 32 * 1024
#endif
void R_StudioChrome( int *pchrome, int bone, vec_t *normal )
{
	float n;
	if ( chromeage[bone] != r_smodels_total )
	{
		vec3_t chromeupvec, chromerightvec, tmp;
		VectorScale( g_ChromeOrigin, -1, tmp );
		tmp[0] += lighttransform[bone][0][3];
		tmp[1] += lighttransform[bone][1][3];
		tmp[2] += lighttransform[bone][2][3];
		VectorNormalize( tmp );
		CrossProduct( tmp, vright, chromeupvec );
		VectorNormalize( chromeupvec );
		CrossProduct( chromeupvec, tmp, chromerightvec );
		VectorNormalize( chromerightvec );
		VectorIRotate( chromeupvec, lighttransform[bone], r_chromeup[bone] );
		VectorIRotate( chromerightvec, lighttransform[bone], r_chromeright[bone] );
		chromeage[bone] = r_smodels_total;
	}

	n = DotProduct( normal, r_chromeright[bone] );
	pchrome[0] = (n + 1.0) * STUDIO_TEX_SCALE;
	n = DotProduct( normal, r_chromeup[bone] );
	pchrome[1] = (n + 1.0) * STUDIO_TEX_SCALE;
}

studiohdr_t *R_LoadTextures( model_t *psubmodel )
{
	model_t *texmodel;

	if ( pstudiohdr->textureindex )
		return pstudiohdr;

	texmodel = (model_t *)psubmodel->texinfo;
	if ( !texmodel || !Cache_Check( &texmodel->cache ) )
	{
		studiohdr_t *ptexturehdr;
		char modelname[260];

		Q_strncpy( modelname, psubmodel->name, sizeof( modelname ) - 2 );
		modelname[sizeof( modelname ) - 2] = 0;
		Q_strcpy( modelname + Q_strlen( modelname ) - 4, "T.mdl" );
		texmodel = Mod_ForName( modelname, true, false );
		psubmodel->texinfo = (mtexinfo_t *)texmodel;
		ptexturehdr = texmodel->cache.data;
		Q_strncpy( ptexturehdr->name, modelname, sizeof( ptexturehdr->name ) - 1 );
		ptexturehdr->name[sizeof( ptexturehdr->name ) - 1] = 0;
	}
	return texmodel->cache.data;
}

#ifdef SW_ENGINE
void PaletteHueReplace( word *palette, int newHue, int start, int end )
#else
void PaletteHueReplace( byte *palette, int newHue, int start, int end )
#endif
{
	int i;
	float r, b, g, maxcol, mincol;
	float hue, val, sat;

	hue = newHue * (360.0 / 255.0);
	for ( i = start; i <= end; i++ )
	{
#ifdef SW_ENGINE
		r = palette[i * 4];
		g = palette[i * 4 + 1];
		b = palette[i * 4 + 2];
#else
		r = palette[i * 3];
		g = palette[i * 3 + 1];
		b = palette[i * 3 + 2];
#endif

		maxcol = max( max( r, g ), b ) / 255;
		mincol = min( min( r, g ), b ) / 255;
		val = maxcol;
		sat = (maxcol - mincol) / maxcol;

		r = val;
		b = (1.0 - sat) * val;
		g = b;
		if ( hue <= 120 )
		{
			if ( hue < 60 )
				g = (val - g) * hue / (120 - hue) + g;
			else
			{
				r = (120 - hue) * (val - g) / hue + g;
				g = val;
			}
		}
		else if ( hue <= 240 )
		{
			r = g;
			if ( hue < 180 )
			{
				b = (hue - 120) * (val - g) / (240 - hue) + g;
				g = val;
			}
			else
			{
				g = (240 - hue) * (val - g) / (hue - 120) + g;
				b = val;
			}
		}
		else
		{
			if ( hue < 300 )
			{
				b = val;
				r = (hue - 240) * (val - g) / (360 - hue) + g;
			}
			else
				b = (360 - hue) * (val - g) / (hue - 240) + g;
		}
#ifdef SW_ENGINE
		palette[i * 4] = r * 255;
		palette[i * 4 + 1] = g * 255;
		palette[i * 4 + 2] = b * 255;
#else
		palette[i * 3] = r * 255;
		palette[i * 3 + 1] = g * 255;
		palette[i * 3 + 2] = b * 255;
#endif
	}
}

typedef struct
{
	char name[260];
	char modelname[260];
	model_t *model;
} player_model_t;

player_model_t DM_PlayerState[32];

typedef struct
{
	int keynum;
	int topcolor;
	int bottomcolor;
	model_t *model;
#ifdef SW_ENGINE
	word palette[256 * 4];
#else
	char name[260];
	int index;
	int source;
	int width;
	int height;
	int gl_index;
#endif
} skin_t;

static int r_topcolor;
static int r_bottomcolor;

skin_t DM_RemapSkin[64][11];
int r_remapindex;
static skin_t *pDM_RemapSkin[2528][11];

void R_StudioFlushSkins( int keynum )
{
	int index;
	for ( index = 0; index < 11; ++index )
		if ( pDM_RemapSkin[keynum][index] )
			pDM_RemapSkin[keynum][index]->model = NULL;
}

skin_t *R_StudioGetSkin( int keynum, int index )
{
	skin_t *pskin;
	if ( index >= 11 )
		index = 0;
	pskin = pDM_RemapSkin[keynum][index];
	if ( !pskin || pskin->keynum != keynum )
	{
		pskin = &DM_RemapSkin[r_remapindex][index];
		r_remapindex = ( r_remapindex + 1 ) % 64;
		pDM_RemapSkin[keynum][index] = pskin;
		pskin->keynum = keynum;
		pskin->topcolor = -1;
		pskin->bottomcolor = -1;
	}
	return pskin;
}

int R_IsRemapSkin( const char *texture, int *low, int *mid, int *high )
{
	char sz[32], *p;
	int len;
	char ch;
	if ( Q_strnicmp( texture, "Remap", 5 ) )
		return 0;

	len = Q_strlen( texture );
	if ( len != 18 && len != 22 )
		return 0;

	if ( len == 18 )
	{
		ch = texture[5];
		if ( ch != 'C' && ch != 'c' )
			return 0;
	}

	Q_memset( sz, 0, sizeof( sz ) );
	p = (char *)texture + 7;
	Q_strncpy( sz, p, 3 );
	*low = Q_atoi( sz );
	p += 4;
	Q_strncpy( sz, p, 3 );
	*mid = Q_atoi( sz );

	if ( len == 22 )
	{
		p += 4;
		Q_strncpy( sz, p, 3 );
		*high = Q_atoi( sz );
	}
	else
		*high = 0;
	return 1;
}

#ifdef SW_ENGINE
void R_StudioSetupSkin( studiohdr_t *ptexturehdr, int index )
{
	mstudiotexture_t *ptexture;

	if ( g_ForcedFaceFlags & STUDIO_NF_CHROME )
		return;
	ptexture = (mstudiotexture_t *)((byte *)ptexturehdr + ptexturehdr->textureindex) + index;
	a_skinwidth = ptexture->width;

	r_affinetridesc.pskindesc = NULL;
	r_affinetridesc.pskin = (byte *)ptexturehdr + ptexture->index;
	r_affinetridesc.skinwidth = ptexture->width;
	r_affinetridesc.seamfixupX16 = (ptexture->width >> 1) << 16;
	r_affinetridesc.skinheight = ptexture->height;
	r_palette = (word *)((byte *)r_affinetridesc.pskin + ptexture->width * ptexture->height);

	if ( drawstyle == 1 )
	{
		static int white_texture;
		static word white_pal[4] = { 192, 192, 192, 0 };
		r_affinetridesc.pskin = &white_texture;
		r_palette = white_pal;
	}
	else if ( currententity->index > 0 )
	{
		int l = 160, m = 191, h = 223;

		if ( !Q_stricmp( ptexture->name, "DM_Base.bmp" ) || R_IsRemapSkin( ptexture->name, &l, &m, &h ) )
		{
			skin_t *pskin = R_StudioGetSkin( currententity->index, index );
			if ( pskin->model != r_model || pskin->topcolor != r_topcolor ||
				pskin->bottomcolor != r_bottomcolor )
			{
				pskin->model = r_model;
				pskin->topcolor = r_topcolor;
				pskin->bottomcolor = r_bottomcolor;
				Q_memcpy( pskin->palette, r_palette, sizeof( pskin->palette ) );
				PaletteHueReplace( pskin->palette, pskin->topcolor, l, m );
				if ( h )
					PaletteHueReplace( pskin->palette, pskin->bottomcolor, m + 1, h );
			}
			r_palette = pskin->palette;
		}
	}
}
#else
cache_user_t model_texture_cache[1024][32];
extern model_t mod_known[MAX_KNOWN_MODELS];

byte *R_StudioReloadSkin( model_t *pModel, int index, skin_t *pskin )
{
	int modelindex;
	cache_user_t *pCache;
	mstudiotexture_t *ptexture;
	int *pData;
	byte *pbase;
	int size;

	modelindex = pModel - mod_known;
	if ( modelindex < 0 || modelindex >= 1024 )
		return NULL;
	pCache = &model_texture_cache[modelindex][index];
	if ( !Cache_Check( pCache ) )
	{
		pbase = COM_LoadFileForMe( pModel->name, NULL );
		ptexture = (mstudiotexture_t *)(pbase + ((studiohdr_t *)pbase)->textureindex) + index;
		size = ptexture->width * ptexture->height;

		Cache_Alloc( pCache, size + 768 + 2 * sizeof( int ), pskin->name );
		pData = pCache->data;
		pData[0] = ptexture->width;
		pData[1] = ptexture->height;
		Q_memcpy( pData + 2, pbase + ptexture->index, size + 768 );
		Mem_Free( pbase );
	}
	else
		pData = pCache->data;
	pskin->index = index;
	pskin->width = pData[0];
	pskin->height = pData[1];
	return (byte *)(pData + 2);
}

void R_StudioSetupSkin( studiohdr_t *ptexturehdr, int index )
{
	mstudiotexture_t *ptexture;
	float temp;

	if ( g_ForcedFaceFlags & STUDIO_NF_CHROME )
		return;
	ptexture = (mstudiotexture_t *)((byte *)ptexturehdr + ptexturehdr->textureindex) + index;

	if ( currententity->index > 0 )
	{
		int l = 160, m = 191, h = 223;

		if ( !Q_stricmp( ptexture->name, "DM_Base.bmp" ) || R_IsRemapSkin( ptexture->name, &l, &m, &h ) )
		{
			skin_t *pskin = R_StudioGetSkin( currententity->index, index );
			if ( pskin->model != r_model || pskin->topcolor != r_topcolor ||
				pskin->bottomcolor != r_bottomcolor )
			{
				static byte tmp_palette[768];
				byte *orig_palette;
				char name[256];
				byte *pData;

				if ( pskin->model )
					R_StudioFlushSkins( currententity->index );

				pData = R_StudioReloadSkin( r_model, index, pskin );
				if ( !pData )
					return;

				snprintf( name, sizeof( name ), "%s%d", ptexture->name, currententity->index );
				orig_palette = pData + ptexture->width * ptexture->height;
				Q_memcpy( tmp_palette, orig_palette, sizeof( tmp_palette ) );

				pskin->model = r_model;
				pskin->topcolor = r_topcolor;
				pskin->bottomcolor = r_bottomcolor;

				PaletteHueReplace( tmp_palette, pskin->topcolor, l, m );
				if ( h )
					PaletteHueReplace( tmp_palette, pskin->bottomcolor, m + 1, h );

				GL_UnloadTexture( name );
				temp = gl_dither.value;
				gl_dither.value = 0;
				pskin->gl_index = GL_LoadTexture( name, GLT_STUDIO, pskin->width, pskin->height, pData, 0, 0, tmp_palette );
				gl_dither.value = temp;
			}

			if ( pskin->gl_index )
			{
				GL_Bind( pskin->gl_index );
				return;
			}
		}
	}
	GL_Bind( ptexture->index );
}
#endif
void R_StudioSetupLighting( alight_t *plighting )
{
	int i;

	r_ambientlight = plighting->ambientlight;
	r_shadelight = plighting->shadelight;
	VectorCopy( plighting->plightvec, r_plightvec );

	for ( i = 0; i < pstudiohdr->numbones; i++ )
		VectorIRotate( r_plightvec, lighttransform[i], r_blightvec[i] );

	r_icolormix.r = (int)(plighting->color[0] * 49407) & 0xff00;
	r_icolormix.g = (int)(plighting->color[1] * 49407) & 0xff00;
	r_icolormix.b = (int)(plighting->color[2] * 49407) & 0xff00;
	VectorCopy( plighting->color, r_colormix );
}

void R_StudioSetupModel( int bodypart )
{
	int index;
	if ( bodypart > pstudiohdr->numbodyparts )
	{
		Con_DPrintf( "R_StudioSetupModel: no such bodypart %d\n", bodypart );
		bodypart = 0;
	}
	pbodypart = (mstudiobodyparts_t *)( (byte *)pstudiohdr + pstudiohdr->bodypartindex ) + bodypart;
	index = currententity->curstate.body / pbodypart->base % pbodypart->nummodels;
	psubmodel = (mstudiomodel_t *)( (byte *)pstudiohdr + pbodypart->modelindex ) + index;
}

#ifdef SW_ENGINE
void R_StudioDynamicLight( cl_entity_t *ent, alight_t *plight );
void R_StudioEntityLight( alight_t *plight );
void R_StudioCalcAttachments( void );
void R_StudioClientEvents( void );
void R_StudioRenderModel( void );
#endif

int R_StudioDrawModel( int flags )
{
	alight_t lighting;
	vec3_t dir;

	if ( currententity->curstate.renderfx == kRenderFxDeadPlayer )
	{
		entity_state_t deadplayer;
		int result, save_interp;

		if ( currententity->curstate.renderamt <= 0 || currententity->curstate.renderamt > cl.maxclients )
			return 0;

		deadplayer = cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->curstate.renderamt - 1];
		deadplayer.number = currententity->curstate.renderamt;
		deadplayer.weaponmodel = 0;
		deadplayer.gaitsequence = 0;
		deadplayer.movetype = MOVETYPE_NONE;
		VectorCopy( currententity->curstate.angles, deadplayer.angles );
		VectorCopy( currententity->curstate.origin, deadplayer.origin );

		save_interp = r_dointerp;
		r_dointerp = 0;
		result = R_StudioDrawPlayer( flags, &deadplayer );
		r_dointerp = save_interp;
		return result;
	}

	r_model = currententity->model;
	pstudiohdr = Mod_Extradata( r_model );
	R_StudioSetUpTransform( 0 );
	if ( flags & STUDIO_RENDER )
	{
		if ( !R_StudioCheckBBox() )
			return 0;

		r_amodels_drawn++;
		r_smodels_total++;
		if ( !pstudiohdr->numbodyparts )
			return 1;
	}
	if ( currententity->curstate.movetype == MOVETYPE_FOLLOW )
		R_StudioMergeBones( r_model );
	else
		R_StudioSetupBones();
	R_StudioSaveBones();

	if ( flags & STUDIO_EVENTS )
	{
		R_StudioCalcAttachments();
		R_StudioClientEvents();
		if ( currententity->index > 0 )
			Q_memcpy( cl_entities[currententity->index].attachment, currententity->attachment, sizeof( currententity->attachment ) );
	}

	if ( flags & STUDIO_RENDER )
	{
		lighting.plightvec = dir;
		R_StudioDynamicLight( currententity, &lighting );
		R_StudioEntityLight( &lighting );
		R_StudioSetupLighting( &lighting );
		r_topcolor = currententity->curstate.colormap & 0xff;
		r_bottomcolor = ( currententity->curstate.colormap >> 8 ) & 0xff;
		R_StudioRenderModel();
	}
	return 1;
}

void R_StudioEstimateGait( entity_state_t *pplayer )
{
	float dt;
	vec3_t est_velocity;

	dt = (cl.time - cl.oldtime);
	if (dt < 0)
	dt = 0;
	else if (dt > 1.0)
	dt = 1;

	if (dt == 0 || r_playerinfo->renderframe == r_framecount)
	{
	r_gaitmovement = 0;
	return;
	}

	if ( cl_gaitestimation.value )
	{
	VectorSubtract( currententity->origin, r_playerinfo->prevgaitorigin, est_velocity );
	VectorCopy( currententity->origin, r_playerinfo->prevgaitorigin );
	r_gaitmovement = Length( est_velocity );
	if (dt <= 0 || r_gaitmovement / dt < 5)
	{
		r_gaitmovement = 0;
		est_velocity[0] = 0;
		est_velocity[1] = 0;
	}
	}
	else
	{
	VectorCopy( pplayer->velocity, est_velocity );
	r_gaitmovement = Length( est_velocity ) * dt;
	}

	if (est_velocity[1] == 0 && est_velocity[0] == 0)
	{
	float flYawDiff = currententity->angles[1] - r_playerinfo->gaityaw;
	flYawDiff = flYawDiff - (int)(flYawDiff / 360) * 360;
	if (flYawDiff > 180)
		flYawDiff -= 360;
	if (flYawDiff < -180)
		flYawDiff += 360;

	if (dt < 0.25)
		flYawDiff *= dt * 4;
	else
		flYawDiff *= dt;

	r_playerinfo->gaityaw += flYawDiff;
	r_playerinfo->gaityaw = r_playerinfo->gaityaw - (int)(r_playerinfo->gaityaw / 360) * 360;

	r_gaitmovement = 0;
	}
	else
	{
	r_playerinfo->gaityaw = (atan2(est_velocity[1], est_velocity[0]) * 180 / M_PI);
	if (r_playerinfo->gaityaw > 180)
		r_playerinfo->gaityaw = 180;
	if (r_playerinfo->gaityaw < -180)
		r_playerinfo->gaityaw = -180;
	}
}

void R_StudioProcessGait( entity_state_t *pplayer )
{
	mstudioseqdesc_t	*pseqdesc;
	float dt;
	int iBlend;
	float flYaw;

	if (currententity->curstate.sequence >=  pstudiohdr->numseq)
	{
		currententity->curstate.sequence = 0;
	}

	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + currententity->curstate.sequence;

	R_StudioPlayerBlend( pseqdesc, &iBlend, &currententity->angles[0] );

	currententity->latched.prevangles[0] = currententity->angles[0];
	currententity->curstate.blending[0] = iBlend;
	currententity->latched.prevblending[0] = currententity->curstate.blending[0];
	currententity->latched.prevseqblending[0] = currententity->curstate.blending[0];

	dt = (cl.time - cl.oldtime);
	if (dt < 0)
		dt = 0;
	else if (dt > 1.0)
		dt = 1;

	R_StudioEstimateGait( pplayer );

	flYaw = currententity->angles[1] - r_playerinfo->gaityaw;
	flYaw = flYaw - (int)(flYaw / 360) * 360;
	if (flYaw < -180)
		flYaw = flYaw + 360;
	if (flYaw > 180)
		flYaw = flYaw - 360;

	if (flYaw > 120)
	{
		r_playerinfo->gaityaw = r_playerinfo->gaityaw - 180;
		r_gaitmovement = -r_gaitmovement;
		flYaw = flYaw - 180;
	}
	else if (flYaw < -120)
	{
		r_playerinfo->gaityaw = r_playerinfo->gaityaw + 180;
		r_gaitmovement = -r_gaitmovement;
		flYaw = flYaw + 180;
	}

	currententity->curstate.controller[0] = ((flYaw / 4.0) + 30) / (60.0 / 255.0);
	currententity->curstate.controller[1] = ((flYaw / 4.0) + 30) / (60.0 / 255.0);
	currententity->curstate.controller[2] = ((flYaw / 4.0) + 30) / (60.0 / 255.0);
	currententity->curstate.controller[3] = ((flYaw / 4.0) + 30) / (60.0 / 255.0);
	currententity->latched.prevcontroller[0] = currententity->curstate.controller[0];
	currententity->latched.prevcontroller[1] = currententity->curstate.controller[1];
	currententity->latched.prevcontroller[2] = currententity->curstate.controller[2];
	currententity->latched.prevcontroller[3] = currententity->curstate.controller[3];

	currententity->angles[1] = r_playerinfo->gaityaw;
	if (currententity->angles[1] < 0)
		currententity->angles[1] += 360;
	currententity->latched.prevangles[1] = currententity->angles[1];

	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + pplayer->gaitsequence;

	if (pseqdesc->linearmovement[0] > 0)
	{
		r_playerinfo->gaitframe += (r_gaitmovement / pseqdesc->linearmovement[0]) * pseqdesc->numframes;
	}
	else
	{
		r_playerinfo->gaitframe += pseqdesc->fps * dt;
	}

	r_playerinfo->gaitframe = r_playerinfo->gaitframe - (int)(r_playerinfo->gaitframe / pseqdesc->numframes) * pseqdesc->numframes;
	if (r_playerinfo->gaitframe < 0)
		r_playerinfo->gaitframe += pseqdesc->numframes;
}

void R_StudioChangePlayerModel( void )
{
	int i;
	skin_t *pskin;
	for ( i = 0; i < 11; ++i )
	{
		pskin = R_StudioGetSkin( currententity->index, i );
		pskin->topcolor = -1;
		pskin->bottomcolor = -1;
	}
}

BOOL WeaponHasAttachments( entity_state_t *pplayer )
{
	studiohdr_t *modelheader;
	if ( !pplayer )
		return FALSE;

	modelheader = Mod_Extradata( CL_GetModelByIndex( pplayer->weaponmodel ) );
	return modelheader->numattachments != 0;
}

int R_StudioDrawPlayer( int flags, entity_state_t *pplayer )
{
	alight_t lighting;
	vec3_t dir;

	r_playerindex = pplayer->number - 1;
	if ( r_playerindex < 0 || r_playerindex >= cl.maxclients )
		return 0;

	if ( ( !developer.value && Host_IsSinglePlayerGame() ) || !cl.players[r_playerindex].model[0] )
	{
		DM_PlayerState[r_playerindex].name[0] = 0;
		if ( DM_PlayerState[r_playerindex].model != currententity->model )
		{
			DM_PlayerState[r_playerindex].model = currententity->model;
			R_StudioChangePlayerModel();
		}
	}
	else if ( Q_strcmp( DM_PlayerState[r_playerindex].name, cl.players[r_playerindex].model ) )
	{
		Q_strncpy( DM_PlayerState[r_playerindex].name, cl.players[r_playerindex].model, sizeof( DM_PlayerState[r_playerindex].name ) - 1 );
		DM_PlayerState[r_playerindex].name[sizeof( DM_PlayerState[r_playerindex].name ) - 1] = 0;
		snprintf( DM_PlayerState[r_playerindex].modelname, sizeof( DM_PlayerState[r_playerindex].modelname ), "models/player/%s/%s.mdl",
			cl.players[r_playerindex].model, cl.players[r_playerindex].model );
		DM_PlayerState[r_playerindex].model = Mod_ForName( DM_PlayerState[r_playerindex].modelname, false, true );
		if ( !DM_PlayerState[r_playerindex].model )
			DM_PlayerState[r_playerindex].model = currententity->model;
		R_StudioChangePlayerModel();
	}
	r_model = DM_PlayerState[r_playerindex].model;

	if ( !r_model )
		return 0;
	pstudiohdr = Mod_Extradata( r_model );

	if ( pplayer->gaitsequence )
	{
		vec3_t orig_angles;

		r_playerinfo = &cl.players[r_playerindex];
		VectorCopy( currententity->angles, orig_angles );
		R_StudioProcessGait( pplayer );
		r_playerinfo->gaitsequence = pplayer->gaitsequence;
		r_playerinfo = NULL;

		R_StudioSetUpTransform( 0 );
		VectorCopy( orig_angles, currententity->angles );
	}
	else
	{
		currententity->curstate.controller[0] = 127;
		currententity->curstate.controller[1] = 127;
		currententity->curstate.controller[2] = 127;
		currententity->curstate.controller[3] = 127;
		currententity->latched.prevcontroller[0] = 127;
		currententity->latched.prevcontroller[1] = 127;
		currententity->latched.prevcontroller[2] = 127;
		currententity->latched.prevcontroller[3] = 127;
		cl.players[r_playerindex].gaitsequence = 0;
		R_StudioSetUpTransform( 0 );
	}

	if ( flags & STUDIO_RENDER )
	{
		if ( !R_StudioCheckBBox() )
			return 0;

		r_amodels_drawn++;
		r_smodels_total++;
		if ( !pstudiohdr->numbodyparts )
			return 1;
	}
	r_playerinfo = &cl.players[r_playerindex];
	R_StudioSetupBones();
	R_StudioSaveBones();
	r_playerinfo->renderframe = r_framecount;
	r_playerinfo = NULL;

	if ( ( flags & STUDIO_EVENTS ) && !( ( flags & STUDIO_RENDER ) && pplayer->weaponmodel && WeaponHasAttachments( pplayer ) ) )
	{
		R_StudioCalcAttachments();
		R_StudioClientEvents();
		if ( currententity->index > 0 )
			Q_memcpy( cl_entities[currententity->index].attachment, currententity->attachment, sizeof( currententity->attachment ) );
	}

	if ( flags & STUDIO_RENDER )
	{
		if ( cl_himodels.value && DM_PlayerState[r_playerindex].model != currententity->model )
			currententity->curstate.body = 255;
		if ( ( developer.value || !Host_IsSinglePlayerGame() ) && DM_PlayerState[r_playerindex].name[0] &&
			DM_PlayerState[r_playerindex].model == currententity->model )
			currententity->curstate.body = 1;

		lighting.plightvec = dir;
		R_StudioDynamicLight( currententity, &lighting );
		R_StudioEntityLight( &lighting );
		R_StudioSetupLighting( &lighting );
		r_playerinfo = &cl.players[r_playerindex];
		r_topcolor = r_playerinfo->topcolor;
		if ( r_topcolor < 0 )
			r_topcolor = 0;
		if ( r_topcolor > 360 )
			r_topcolor = 360;
		r_bottomcolor = r_playerinfo->bottomcolor;
		if ( r_bottomcolor < 0 )
			r_bottomcolor = 0;
		if ( r_bottomcolor > 360 )
			r_bottomcolor = 360;
		R_StudioRenderModel();
		r_playerinfo = NULL;

		if ( pplayer->weaponmodel )
		{
			studiohdr_t *saveheader = pstudiohdr;
			cl_entity_t saveent = *currententity;
			model_t *pweaponmodel = CL_GetModelByIndex( pplayer->weaponmodel );

			pstudiohdr = Mod_Extradata( pweaponmodel );
			R_StudioMergeBones( pweaponmodel );
			R_StudioSetupLighting( &lighting );
			R_StudioRenderModel();
			R_StudioCalcAttachments();
			if ( currententity->index > 0 )
				Q_memcpy( saveent.attachment, currententity->attachment, sizeof( vec3_t ) * pstudiohdr->numattachments );
			*currententity = saveent;
			pstudiohdr = saveheader;
			if ( flags & STUDIO_EVENTS )
				R_StudioClientEvents();
		}
	}
	return 1;
}

void R_StudioDynamicLight( cl_entity_t *ent, alight_t *plight )
{
	int lnum;
	vec3_t dist;
	colorVec down;
	vec3_t light;
	float total, r, add;
	vec3_t uporigin, upend;
	float floor;
	vec3_t color;

	if ( filterMode )
	{
		plight->shadelight = 0;
		plight->ambientlight = 192 * filterBrightness;
		plight->plightvec[0] = 0;
		plight->plightvec[1] = 0;
		plight->plightvec[2] = -1;
		plight->color[0] = filterColorRed * filterBrightness;
		plight->color[1] = filterColorGreen * filterBrightness;
		plight->color[2] = filterColorBlue * filterBrightness;
		return;
	}
	if ( r_fullbright.value == 1 )
	{
		plight->shadelight = 0;
		plight->ambientlight = 192;
		plight->plightvec[0] = 0;
		plight->plightvec[1] = 0;
		plight->plightvec[2] = -1;
		plight->color[0] = 1;
		plight->color[1] = 1;
		plight->color[2] = 1;
		return;
	}

	if ( ent->curstate.effects & EF_INVLIGHT )
	{
		light[0] = 0;
		light[1] = 0;
		light[2] = 1;
	}
	else
	{
		light[0] = 0;
		light[1] = 0;
		light[2] = -1;
	}
	uporigin[0] = ent->origin[0];
	uporigin[1] = ent->origin[1];
	uporigin[2] = ent->origin[2] - light[2] * 8;

	down.r = down.g = down.b = 0;
	if ( movevars.skycolor_r + movevars.skycolor_g + movevars.skycolor_b != 0 )
	{
		vec3_t end;
		msurface_t *psurf;

		end[0] = ent->origin[0] - movevars.skyvec_x * 8192;
		end[1] = ent->origin[1] - movevars.skyvec_y * 8192;
		end[2] = ent->origin[2] - movevars.skyvec_z * 8192;
		psurf = SurfaceAtPoint( cl.worldmodel, cl.worldmodel->nodes, uporigin, end );
		if ( (ent->model->flags & 0x400) || (psurf && (psurf->flags & SURF_DRAWSKY)) )
		{
			down.r = movevars.skycolor_r;
			down.g = movevars.skycolor_g;
			down.b = movevars.skycolor_b;
			light[0] = movevars.skyvec_x;
			light[1] = movevars.skyvec_y;
			light[2] = movevars.skyvec_z;
		}
	}

	if ( down.r + down.g + down.b == 0 )
	{
		colorVec gcolor;
		float grad[4];

		VectorScale( light, 2048, upend );
		VectorAdd( upend, uporigin, upend );
		down = R_LightVec( uporigin, upend );

		// Estimate the horizontal gradient from the surrounding samples.
		uporigin[0] -= 16;
		uporigin[1] -= 16;
		upend[0] -= 16;
		upend[1] -= 16;
		gcolor = R_LightVec( uporigin, upend );
		grad[0] = (gcolor.r + gcolor.g + gcolor.b) / (3.0 * 256);

		uporigin[0] += 32;
		upend[0] += 32;
		gcolor = R_LightVec( uporigin, upend );
		grad[1] = (gcolor.r + gcolor.g + gcolor.b) / (3.0 * 256);

		uporigin[1] += 32;
		upend[1] += 32;
		gcolor = R_LightVec( uporigin, upend );
		grad[2] = (gcolor.r + gcolor.g + gcolor.b) / (3.0 * 256);

		uporigin[0] -= 32;
		upend[0] -= 32;
		gcolor = R_LightVec( uporigin, upend );
		grad[3] = (gcolor.r + gcolor.g + gcolor.b) / (3.0 * 256);

		light[0] = grad[0] - grad[1] - grad[2] + grad[3];
		light[1] = grad[0] + grad[1] - grad[2] - grad[3];
		VectorNormalize( light );
	}

	if ( currententity->curstate.renderfx == kRenderFxLightMultiplier && currententity->curstate.iuser4 != 10 )
	{
		down.r *= currententity->curstate.iuser4 / 10.0;
		down.g *= currententity->curstate.iuser4 / 10.0;
		down.b *= currententity->curstate.iuser4 / 10.0;
	}
	currententity->cvFloorColor = down;
	color[0] = down.r;
	color[1] = down.g;
	color[2] = down.b;

	total = max( down.r, down.g );
	total = max( total, down.b );
	if ( total == 0 )
		total = 1;
	VectorScale( light, total, light );

	for ( lnum = 0; lnum < MAX_DLIGHTS; lnum++ )
	{
		if ( cl_dlights[lnum].die >= cl.time )
		{
			VectorSubtract( ent->origin, cl_dlights[lnum].origin, dist );
			r = Length( dist );
			add = cl_dlights[lnum].radius - r;
			if ( add > 0 )
			{
				r = r <= 1 ? add : add / r;
				total += add;
				VectorScale( dist, r, dist );
				VectorAdd( light, dist, light );
				color[0] += cl_dlights[lnum].color.r * add / 256.0;
				color[1] += cl_dlights[lnum].color.g * add / 256.0;
				color[2] += cl_dlights[lnum].color.b * add / 256.0;
			}
		}
	}

	if ( ent->model->flags & 0x100 )
		floor = 0.6;
	else
	{
		floor = v_direct.value;
		if ( floor > 1 ) floor = 1;
		if ( floor < 0.75 ) floor = 0.75;
	}

	VectorScale( light, floor, light );
	plight->shadelight = Length( light );
	plight->ambientlight = total - plight->shadelight;

	r = max( color[0], color[1] );
	r = max( r, color[2] );
	if ( r == 0 )
	{
		plight->color[0] = 1;
		plight->color[1] = 1;
		plight->color[2] = 1;
	}
	else
	{
		r = 1.0 / r;
		plight->color[0] = color[0] * r;
		plight->color[1] = color[1] * r;
		plight->color[2] = color[2] * r;
	}

	if ( plight->ambientlight > 128 )
		plight->ambientlight = 128;
	if ( plight->ambientlight + plight->shadelight > 255 )
		plight->shadelight = 255 - plight->ambientlight;

	VectorNormalize( light );
	VectorCopy( light, plight->plightvec );
}

void R_StudioEntityLight( alight_t *plight )
{
	int i, j, k;
	dlight_t *el;
	vec3_t mid, pos;
	float dist2, f, lstrength[3], minstrength;

	numlights = 0;
	// This threshold persists across replacements in the same scan.
	minstrength = 1000000;
	VectorCopy( currententity->origin, mid );
	VectorClear( lstrength );
	for ( i = 0, el = cl_elights; i < MAX_ELIGHTS; i++, el++ )
	{
		if ( el->die > cl.time && el->radius > 0 )
		{
			if ( (el->key & 0xfff) == currententity->index )
			{
				int att = (el->key >> 12) & 15;
				if ( !att )
				{
					VectorCopy( currententity->origin, el->origin );
				}
				else
				{
					VectorCopy( currententity->attachment[att - 1], el->origin );
				}
			}
			VectorSubtract( mid, el->origin, pos );
			dist2 = DotProduct( pos, pos );
			if ( dist2 > el->radius * el->radius )
				f = el->radius * el->radius / dist2;
			else
				f = 1;

			if ( f > 0.004 )
			{
				if ( numlights < 3 )
					k = numlights;
				else
				{
					k = -1;
					for ( j = 0; j < numlights; j++ )
					{
						if ( lstrength[j] < minstrength && f > lstrength[j] )
						{
							minstrength = lstrength[j];
							k = j;
						}
					}
				}

				if ( k != -1 )
				{
					lstrength[k] = f;
					locallight[k] = el;
					locallightR2[k] = el->radius * el->radius;
#ifndef SW_ENGINE
					locallinearlight[k][0] = lineargammatable[el->color.r * 4];
					locallinearlight[k][1] = lineargammatable[el->color.g * 4];
					locallinearlight[k][2] = lineargammatable[el->color.b * 4];
#endif
					if ( k >= numlights )
						numlights = k + 1;
				}
			}
		}
	}
}

struct sfx_s *CL_LookupSound( const char *pName )
{
	int i;
	sfx_t *pSound;
	for ( i = 0; i < 512; ++i )
	{
		pSound = cl.sound_precache[i];
		if ( pSound && !Q_strcmp( pName, pSound->name ) )
			return pSound;
	}
	return S_PrecacheSound( (char *)pName );
}

void R_StudioCalcAttachments( void )
{
	int i;
	mstudioattachment_t *pattachment;
	if ( pstudiohdr->numattachments > 4 )
		Sys_Error( "Too many attachments on %s\n", currententity->model->name );
	pattachment = (mstudioattachment_t *)((byte *)pstudiohdr + pstudiohdr->attachmentindex);
	for ( i = 0; i < pstudiohdr->numattachments; i++ )
		VectorTransform( pattachment[i].org, lighttransform[pattachment[i].bone], currententity->attachment[i] );
}

void R_StudioClientEvents( void )
{
	int i;
	mstudioevent_t *pevent;
	mstudioseqdesc_t *pseqdesc;
	float flStart, flEnd;

	pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + currententity->curstate.sequence;

	if ( cl.time == cl.oldtime )
		return;

	if ( currententity->curstate.effects & EF_MUZZLEFLASH )
	{
		if ( g_bIsTerrorStrike )
		{
			dlight_t *el = CL_AllocDlight( 0 );
			VectorCopy( currententity->attachment[0], el->origin );
			el->radius = 300;
			el->die = cl.time + 0.05;
			el->color.r = 255;
			el->color.g = 192;
			el->color.b = 128;
		}
		else
		{
			dlight_t *el = CL_AllocElight( 0 );
			VectorCopy( currententity->attachment[0], el->origin );
			el->radius = 16;
			el->decay = 320;
			el->die = cl.time + 0.05;
			el->color.r = 255;
			el->color.g = 192;
			el->color.b = 64;
		}
		currententity->curstate.effects &= ~EF_MUZZLEFLASH;
	}

	if ( !pseqdesc->numevents )
		return;

	pevent = (mstudioevent_t *)((byte *)pstudiohdr + pseqdesc->eventindex);
	flEnd = CL_StudioEstimateFrame( pseqdesc );
	flStart = flEnd - currententity->curstate.framerate * host_frametime * pseqdesc->fps;
	if ( currententity->latched.sequencetime == currententity->curstate.animtime && !( pseqdesc->flags & STUDIO_LOOPING ) )
		flStart = -0.01;

	for ( i = 0; i < pseqdesc->numevents; i++ )
	{
		if ( pevent[i].event < 5000 )
			continue;
		if ( pevent[i].frame > flStart && pevent[i].frame <= flEnd )
			ClientDLL_StudioEvent( &pevent[i], currententity );
	}
}

void R_StudioRenderModel( void )
{
	VectorCopy( r_origin, g_ChromeOrigin );
	g_ForcedFaceFlags = 0;
	if ( currententity->curstate.renderfx == kRenderFxGlowShell )
	{
		currententity->curstate.renderfx = kRenderFxNone;
		R_StudioRenderFinal();
#ifdef SW_ENGINE
		tri.RenderMode( kRenderTransAdd );
#endif
		g_ForcedFaceFlags = STUDIO_NF_CHROME;
		tri.SpriteTexture( cl_sprite_shell, 0 );
		currententity->curstate.renderfx = kRenderFxGlowShell;
		R_StudioRenderFinal();
#ifdef SW_ENGINE
		tri.RenderMode( kRenderNormal );
#endif
	}
	else
		R_StudioRenderFinal();
}

#ifdef SW_ENGINE
void R_StudioVertBuffer( void )
{
	static finalvert_t finalverts[MAXSTUDIOVERTS + 1];

	pfinalverts = (finalvert_t *)(((unsigned int)finalverts + CACHE_SIZE - 1) & ~(CACHE_SIZE - 1));
	pauxverts = auxverts;
	plightvalues = (float *)lightvalues;
}

int SignbitsForPlane( mplane_t *out )
{
	int bits = 0;
	int j;
	for ( j = 0; j < 3; ++j )
		if ( out->normal[j] < 0 )
			bits |= 1 << j;
	return bits;
}

void R_StudioRenderFinal( void )
{
	int i;

	R_StudioVertBuffer();
	if ( currententity->curstate.sequence < 0 || currententity->curstate.sequence >= pstudiohdr->numseq )
	{
		Con_DPrintf( "R_StudioRenderFinal:  sequence %i/%i out of range for model %s\n",
			currententity->curstate.sequence, pstudiohdr->numseq, pstudiohdr->name );
		currententity->curstate.sequence = 0;
	}
	if ( currententity != &cl.viewent )
		ziscale = 1.0 * 0x80000000;
	else
		ziscale = 3.0 * 0x80000000;
	zishift = 0;
	r_affinetridesc.drawtype = 0;

	if ( r_drawentities.value == 2 )
		R_StudioDrawBones();
	else if ( r_drawentities.value == 3 )
		R_StudioDrawHulls();
	else
	{
		for ( i = 0; i < pstudiohdr->numbodyparts; i++ )
		{
			R_StudioSetupModel( i );
			R_StudioDrawPoints();
		}
	}
	if ( r_drawentities.value == 4 )
	{
		tri.RenderMode( kRenderTransAdd );
		R_StudioDrawHulls();
		tri.RenderMode( kRenderNormal );
	}
	if ( r_drawentities.value == 5 )
		R_StudioAbsBB();
}
#else
static vec3_t *pvlightvalues;
static int pvlightvalues_size;

void R_StudioRenderFinal( void )
{
	int i;
	float an = 0;
	int rendermode;

	pauxverts = auxverts;
	pvlightvalues = lightvalues;
	pvlightvalues_size = MAXSTUDIOVERTS;
	shadevector[0] = cos( -an );
	shadevector[1] = sin( -an );
	shadevector[2] = 1;
	VectorNormalize( shadevector );

	GL_DisableMultitexture();
	qglPushMatrix();
	qglShadeModel( GL_SMOOTH );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	if ( gl_affinemodels.value )
		qglHint( GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST );

	rendermode = g_ForcedFaceFlags ? kRenderTransAdd : currententity->curstate.rendermode;
	if ( r_drawentities.value == 2 )
		R_StudioDrawBones();
	else if ( r_drawentities.value == 3 )
		R_StudioDrawHulls();
	else
	{
		for ( i = 0; i < pstudiohdr->numbodyparts; i++ )
		{
			float color;
			R_StudioSetupModel( i );
			if ( r_dointerp )
				currententity->trivial_accept = 0;
			if ( rendermode != kRenderNormal )
			{
				if ( rendermode == kRenderTransColor )
				{
					qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
					qglTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ALPHA );
				}
				else if ( rendermode == kRenderTransAdd )
				{
					qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
					qglBlendFunc( GL_ONE, GL_ONE );
					qglColor4f( r_blend, r_blend, r_blend, 1 );
					qglDepthMask( GL_FALSE );
				}
				else
				{
					qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
					qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
					qglColor4f( 1, 1, 1, r_blend );
					qglDepthMask( GL_TRUE );
				}
				qglEnable( GL_BLEND );
			}
			R_StudioDrawPoints();
			qglDepthMask( GL_TRUE );
			if ( r_shadows.value && rendermode != kRenderTransAdd && !( r_model->flags & 0x100 ) )
			{
				color = 1.0 - r_blend * 0.5;
				qglDisable( GL_TEXTURE_2D );
				qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
				qglEnable( GL_BLEND );
				qglColor4f( 0, 0, 0, 1.0 - color );
				if ( !gl_ztrick.value || gldepthmin < 0.5 )
					qglDepthFunc( GL_LESS );
				else
					qglDepthFunc( GL_GREATER );
				GLR_StudioDrawShadow();
				if ( !gl_ztrick.value || gldepthmin < 0.5 )
					qglDepthFunc( GL_LEQUAL );
				else
					qglDepthFunc( GL_GEQUAL );
				qglEnable( GL_TEXTURE_2D );
				qglDisable( GL_BLEND );
				qglColor4f( 1, 1, 1, 1 );
				qglShadeModel( GL_SMOOTH );
			}
		}
	}

	if ( r_drawentities.value == 4 )
	{
		tri.RenderMode( kRenderTransAdd );
		R_StudioDrawHulls();
		tri.RenderMode( kRenderNormal );
	}

	if ( rendermode != kRenderNormal )
		qglDisable( GL_BLEND );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
	qglShadeModel( GL_FLAT );
	if ( gl_affinemodels.value )
		qglHint( GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST );
	qglPopMatrix();
}

void R_GLStudioDrawPoints( void )
{
	int i, j;
	byte *pvertbone, *pnormbone;
	vec3_t *pstudioverts, *pstudionorms;
	studiohdr_t *ptexturehdr;
	mstudiotexture_t *ptexture;
	mstudiomesh_t *pmesh;
	auxvert_t *av;
	float *lv;
	vec3_t fl;
	float lv_tmp;
	short *pskinref;
	int flags;
	int iFlippedVModel = 0;
	pvertbone = (byte *)pstudiohdr + psubmodel->vertinfoindex;
	pnormbone = (byte *)pstudiohdr + psubmodel->norminfoindex;
	ptexturehdr = R_LoadTextures( r_model );
	ptexture = (mstudiotexture_t *)((byte *)ptexturehdr + ptexturehdr->textureindex);
	pmesh = (mstudiomesh_t *)((byte *)pstudiohdr + psubmodel->meshindex);

	pstudioverts = (vec3_t *)((byte *)pstudiohdr + psubmodel->vertindex);
	pstudionorms = (vec3_t *)((byte *)pstudiohdr + psubmodel->normindex);
	pskinref = (short *)((byte *)ptexturehdr + ptexturehdr->skinindex);
	if ( currententity->curstate.skin && currententity->curstate.skin < ptexturehdr->numskinfamilies )
		pskinref += currententity->curstate.skin * ptexturehdr->numskinref;

	if ( currententity->curstate.renderfx == kRenderFxGlowShell )
	{
		BuildNormalIndexTable();
		BuildGlowShellVerts( pstudioverts, pauxverts );
	}
	else
	{
		av = pauxverts;
		for ( i = 0; i < psubmodel->numverts; i++, av++, pstudioverts++ )
			R_StudioTransformAuxVert( av, pvertbone[i], *pstudioverts );
	}

	pvertbone = (byte *)pstudiohdr + psubmodel->vertinfoindex;
	pstudioverts = (vec3_t *)((byte *)pstudiohdr + psubmodel->vertindex);
	for ( i = 0; i < psubmodel->numverts; i++, pstudioverts++, pvertbone++ )
		R_LightStrength( *pvertbone, *pstudioverts, lightpos[i] );

	lv = (float *)pvlightvalues;
	for ( j = 0; j < psubmodel->nummesh; j++ )
	{
		flags = ptexture[pskinref[pmesh[j].skinref]].flags | g_ForcedFaceFlags;
		if ( r_fullbright.value >= 2 )
			flags &= ~(STUDIO_NF_FLATSHADE | STUDIO_NF_CHROME);
		if ( currententity->curstate.rendermode == kRenderTransAdd )
		{
			for ( i = 0; i < pmesh[j].numnorms; i++, lv += 3 )
			{
				int idx = (vec3_t *)lv - pvlightvalues;
				if ( idx >= pvlightvalues_size )
					break;
				lv[0] = lv[1] = lv[2] = r_blend;
				if ( flags & STUDIO_NF_CHROME )
					R_StudioChrome( chrome[idx], *pnormbone, *pstudionorms );
			}
		}
		else
		{
			for ( i = 0; i < pmesh[j].numnorms; i++, lv += 3, pnormbone++, pstudionorms++ )
			{
				int k;
				int idx = (vec3_t *)lv - pvlightvalues;
				if ( idx >= pvlightvalues_size )
					break;
				R_StudioLighting( &lv_tmp, *pnormbone, flags, *pstudionorms );
				if ( flags & STUDIO_NF_CHROME )
					R_StudioChrome( chrome[idx], *pnormbone, *pstudionorms );
				lv[0] = lv_tmp * r_colormix[0];
				lv[1] = lv_tmp * r_colormix[1];
				lv[2] = lv_tmp * r_colormix[2];
			}
		}
	}

	qglCullFace( GL_FRONT );
	if ( IsFlippedViewModel() )
	{
		qglDisable( GL_CULL_FACE );
		iFlippedVModel = 1;
	}

	pstudionorms = (vec3_t *)((byte *)pstudiohdr + psubmodel->normindex);
	for ( j = 0; j < psubmodel->nummesh; j++ )
	{
		float s, t;
		short *ptricmds;
		pmesh = (mstudiomesh_t *)((byte *)pstudiohdr + psubmodel->meshindex) + j;
		c_alias_polys += pmesh->numtris;
		ptricmds = (short *)((byte *)pstudiohdr + pmesh->triindex);
		flags = ptexture[pskinref[pmesh->skinref]].flags | g_ForcedFaceFlags;
		if ( r_fullbright.value >= 2 )
			flags &= ~(STUDIO_NF_FLATSHADE | STUDIO_NF_CHROME);

		if ( flags & STUDIO_NF_MASKED )
		{
			qglEnable( GL_ALPHA_TEST );
			qglAlphaFunc( GL_GREATER, 0.5 );
			qglDepthMask( GL_TRUE );
		}

		if ( (flags & STUDIO_NF_ADDITIVE) && currententity->curstate.rendermode == kRenderNormal )
		{
			qglBlendFunc( GL_ONE, GL_ONE );
			qglEnable( GL_BLEND );
			qglDepthMask( GL_FALSE );
			qglShadeModel( GL_SMOOTH );
		}

		if ( r_fullbright.value < 2 )
		{
			s = 1.0f / ptexture[pskinref[pmesh->skinref]].width;
			t = 1.0f / ptexture[pskinref[pmesh->skinref]].height;
			R_StudioSetupSkin( ptexturehdr, pskinref[pmesh->skinref] );
		}
		else
		{
			tri.SpriteTexture( cl_sprite_white, 0 );
			s = t = 1.0 / 256;
		}

		if ( flags & STUDIO_NF_CHROME )
		{
			s /= 1024;
			t /= 1024;
			if ( g_ForcedFaceFlags & STUDIO_NF_CHROME )
			{
				while ( (i = *ptricmds++) != 0 )
				{
					if ( i < 0 )
					{
						i = -i;
						qglBegin( GL_TRIANGLE_FAN );
					}
					else
						qglBegin( GL_TRIANGLE_STRIP );

					for ( ; i > 0; i--, ptricmds += 4 )
					{
						int normalIndex = g_NormalIndex[ptricmds[0]];
						qglTexCoord2f( chrome[normalIndex][0] * s, chrome[normalIndex][1] * t );
						av = &pauxverts[ptricmds[0]];
						qglVertex3f( av->fv[0], av->fv[1], av->fv[2] );
					}
					qglEnd();
				}
			}
			else
			{
				while ( (i = *ptricmds++) != 0 )
				{
					if ( i < 0 )
					{
						i = -i;
						qglBegin( GL_TRIANGLE_FAN );
					}
					else
						qglBegin( GL_TRIANGLE_STRIP );

					for ( ; i > 0; i--, ptricmds += 4 )
					{
						if ( ptricmds[1] >= pvlightvalues_size )
							break;

						qglTexCoord2f( chrome[ptricmds[1]][0] * s, chrome[ptricmds[1]][1] * t );
						lv = pvlightvalues[ptricmds[1]];
						R_LightLambert( lightpos[ptricmds[0]], pstudionorms[ptricmds[1]], lv, fl );
						qglColor4f( fl[0], fl[1], fl[2], r_blend );
						av = &pauxverts[ptricmds[0]];
						qglVertex3f( av->fv[0], av->fv[1], av->fv[2] );
					}
					qglEnd();
				}
			}
		}
		else
		{
			while ( (i = *ptricmds++) != 0 )
			{
				if ( i < 0 )
				{
					i = -i;
					qglBegin( GL_TRIANGLE_FAN );
				}
				else
					qglBegin( GL_TRIANGLE_STRIP );

				for ( ; i > 0; i--, ptricmds += 4 )
				{
					if ( ptricmds[1] >= pvlightvalues_size )
						break;

					qglTexCoord2f( ptricmds[2] * s, ptricmds[3] * t );
					lv = pvlightvalues[ptricmds[1]];
					if ( iFlippedVModel == 1 )
					{
						vec3_t vNormal;
						vNormal[0] = pstudionorms[ptricmds[1]][0];
						vNormal[1] = -pstudionorms[ptricmds[1]][1];
						vNormal[2] = pstudionorms[ptricmds[1]][2];
						R_LightLambert( lightpos[ptricmds[0]], vNormal, lv, fl );
					}
					else
						R_LightLambert( lightpos[ptricmds[0]], pstudionorms[ptricmds[1]], lv, fl );
					qglColor4f( fl[0], fl[1], fl[2], r_blend );
					av = &pauxverts[ptricmds[0]];
					qglVertex3f( av->fv[0], av->fv[1], av->fv[2] );
				}
				qglEnd();
			}
		}

		if ( flags & STUDIO_NF_MASKED )
		{
			qglAlphaFunc( GL_NOTEQUAL, 0 );
			qglDisable( GL_ALPHA_TEST );
		}
		if ( (flags & STUDIO_NF_ADDITIVE) && currententity->curstate.rendermode == kRenderNormal )
		{
			qglDisable( GL_BLEND );
			qglDepthMask( GL_TRUE );
			qglShadeModel( GL_FLAT );
		}
	}
	qglEnable( GL_CULL_FACE );
}

qboolean IsATISmoothing( void )
{
	return atismoothing && ati_npatch.value;
}

static vec_t g_txformednormal[2048][3];

void GenerateNormals( auxvert_t *pts )
{
	int ii, jj;
	mstudiomesh_t *pmesh;
	int v0, v1, v2;
	vec3_t e0, e1, norm;

	for ( ii = 0; ii < psubmodel->numverts; ii++ )
	{
		VectorClear( g_txformednormal[ii] );
	}

	for ( jj = 0; jj < psubmodel->nummesh; jj++ )
	{
		short *ptricmds;

		pmesh = (mstudiomesh_t *)((byte *)pstudiohdr + psubmodel->meshindex) + jj;
		ptricmds = (short *)((byte *)pstudiohdr + pmesh->triindex);
		while ( (ii = *ptricmds++) != 0 )
		{
			if ( ii < 0 )
			{
				ii = -ii;
				v0 = ptricmds[0];
				v1 = ptricmds[4];
				ptricmds += 8;
				ii--;
				for ( ; ii > 1; ii--, ptricmds += 4 )
				{
					v2 = ptricmds[0];
					VectorSubtract( pts[v1].fv, pts[v0].fv, e0 );
					VectorSubtract( pts[v2].fv, pts[v0].fv, e1 );
					CrossProduct( e1, e0, norm );
					VectorAdd( g_txformednormal[v0], norm, g_txformednormal[v0] );
					VectorAdd( g_txformednormal[v1], norm, g_txformednormal[v1] );
					VectorAdd( g_txformednormal[v2], norm, g_txformednormal[v2] );

					v1 = v2;
				}
			}
			else
			{
				qboolean odd = false;
				v0 = ptricmds[0];
				v1 = ptricmds[4];
				ptricmds += 8;
				for ( ii -= 2; ii > 0; ii--, ptricmds += 4 )
				{
					v2 = ptricmds[0];
					VectorSubtract( pts[v1].fv, pts[v0].fv, e0 );
					VectorSubtract( pts[v2].fv, pts[v0].fv, e1 );
					CrossProduct( e1, e0, norm );
					VectorAdd( g_txformednormal[v0], norm, g_txformednormal[v0] );
					VectorAdd( g_txformednormal[v1], norm, g_txformednormal[v1] );
					VectorAdd( g_txformednormal[v2], norm, g_txformednormal[v2] );

					if ( !odd )
					{
						v0 = v2;
						odd = true;
					}
					else
					{
						v1 = v2;
						odd = false;
					}
				}
			}
		}
	}
	for ( ii = 0; ii < psubmodel->numverts; ii++ )
		VectorNormalize( g_txformednormal[ii] );
}

void R_StudioDrawPoints( void )
{
	R_GLStudioDrawPoints();
}

void GLR_StudioDrawShadow( void )
{
	int i, k;
	vec3_t point;
	float height;
	auxvert_t *av;
	mstudiomesh_t *pmesh;

	for ( k = 0; k < psubmodel->nummesh; k++ )
	{
		short *ptricmds;

		pmesh = (mstudiomesh_t *)((byte *)pstudiohdr + psubmodel->meshindex) + k;
		ptricmds = (short *)((byte *)pstudiohdr + pmesh->triindex);
		c_alias_polys += pmesh->numtris;
		height = lightspot[2] + 1;
		while ( (i = *ptricmds++) != 0 )
		{
			if ( i < 0 )
			{
				i = -i;
				qglBegin( GL_TRIANGLE_FAN );
			}
			else
				qglBegin( GL_TRIANGLE_STRIP );

			for ( ; i > 0; i--, ptricmds += 4 )
			{
				av = &pauxverts[ptricmds[0]];
				VectorCopy( av->fv, point );
				point[0] -= shadevector[0] * (point[2] - lightspot[2]);
				point[1] -= shadevector[1] * (point[2] - lightspot[2]);
				point[2] = height;
				qglVertex3fv( point );
			}
			qglEnd();
		}
	}
}
#endif
void R_UpdateLatchedVars( cl_entity_t *ent )
{
	int i;
	VectorCopy( ent->prevstate.origin, ent->latched.prevorigin );
	VectorCopy( ent->prevstate.angles, ent->latched.prevangles );
	ent->latched.prevanimtime = ent->prevstate.animtime;
	if ( ent->curstate.sequence != ent->prevstate.sequence )
	{
		ent->latched.sequencetime = ent->curstate.animtime;
		ent->latched.prevsequence = ent->prevstate.sequence;
		ent->latched.prevseqblending[0] = ent->prevstate.blending[0];
		ent->latched.prevseqblending[1] = ent->prevstate.blending[1];
	}
	for ( i = 0; i < 4; ++i )
		ent->latched.prevcontroller[i] = ent->prevstate.controller[i];
	ent->latched.prevblending[0] = ent->prevstate.blending[0];
	ent->latched.prevblending[1] = ent->prevstate.blending[1];
}

void R_ResetLatched( cl_entity_t *ent, qboolean full_reset )
{
	if ( full_reset )
	{
		Q_memcpy( ent->latched.prevcontroller, ent->curstate.controller, sizeof( ent->latched.prevcontroller ) );
		Q_memcpy( ent->latched.prevblending, ent->curstate.blending, sizeof( ent->latched.prevblending ) );
		ent->latched.sequencetime = ent->curstate.animtime;
		ent->latched.prevframe = CL_GetEstimatedFrame( ent );
		ent->prevstate = ent->curstate;
	}
	ent->latched.prevanimtime = ent->curstate.animtime = cl.mtime[0];
	ent->latched.prevsequence = ent->curstate.sequence;
	VectorCopy( ent->curstate.origin, ent->latched.prevorigin );
	VectorCopy( ent->curstate.angles, ent->latched.prevangles );
}

#endif // HW_ENGINE

void R_StudioBoundVertex( vec_t *mins, vec_t *maxs, int *vertcount, const vec_t *point )
{
	int i;
	if ( !*vertcount )
	{
		VectorCopy( point, mins );
		VectorCopy( point, maxs );
	}
	else
	{
		for ( i = 0; i < 3; i++ )
		{
			if ( point[i] < mins[i] )
				mins[i] = point[i];
			if ( point[i] > maxs[i] )
				maxs[i] = point[i];
		}
	}
	(*vertcount)++;
}

void R_StudioBoundBone( vec_t *mins, vec_t *maxs, int *bonecount, const vec_t *point )
{
	int i;
	if ( !*bonecount )
	{
		VectorCopy( point, mins );
		VectorCopy( point, maxs );
	}
	else
	{
		for ( i = 0; i < 3; i++ )
		{
			if ( point[i] < mins[i] )
				mins[i] = point[i];
			if ( point[i] > maxs[i] )
				maxs[i] = point[i];
		}
	}
	(*bonecount)++;
}

void R_StudioAccumulateBoneVerts( vec_t *mins, vec_t *maxs, int *vertcount, vec_t *bone_mins, vec_t *bone_maxs, int *bonecount )
{
	vec3_t delta, point;

	if ( *bonecount <= 0 )
		return;

	VectorSubtract( bone_maxs, bone_mins, delta );
	VectorScale( delta, 0.5, point );
	R_StudioBoundVertex( mins, maxs, vertcount, point );
	VectorScale( delta, -0.5, point );
	R_StudioBoundVertex( mins, maxs, vertcount, point );
	VectorClear( bone_mins );
	VectorClear( bone_maxs );
	*bonecount = 0;
}

int R_StudioComputeBounds( byte *pBuffer, float *mins, float *maxs )
{
	studiohdr_t *header;
	mstudiobodyparts_t *bodyparts;
	mstudiomodel_t *pmodel;
	int c, model, nummodels, num_verts, v;
	vec3_t *pverts;
	mstudiobone_t *pbones;
	int bone;
	mstudioseqdesc_t *pseq;
	int sequence;
	mstudioanim_t *panim;
	int f, num_frames;
	char *temp;
	float bone_position[3];
	vec3_t bone_mins, bone_maxs, vert_mins, vert_maxs;
	int bone_count, vert_count;

	bone_count = vert_count = 0;
	VectorClear( bone_mins );
	VectorClear( bone_maxs );
	VectorClear( vert_mins );
	VectorClear( vert_maxs );

	header = (studiohdr_t *)pBuffer;
	bodyparts = (mstudiobodyparts_t *)(pBuffer + header->bodypartindex);
	nummodels = 0;
	for ( c = 0; c < header->numbodyparts; c++ )
		nummodels += bodyparts[c].nummodels;

	temp = (char *)&bodyparts[header->numbodyparts];
	pmodel = (mstudiomodel_t *)temp;
	for ( model = 0; model < nummodels; model++ )
	{
		num_verts = pmodel[model].numverts;
		pverts = (vec3_t *)(pBuffer + pmodel[model].vertindex);
		for ( v = 0; v < num_verts; v++ )
			R_StudioBoundVertex( vert_mins, vert_maxs, &vert_count, pverts[v] );
	}

	pbones = (mstudiobone_t *)(pBuffer + header->boneindex);
	pseq = (mstudioseqdesc_t *)(pBuffer + header->seqindex);
	for ( sequence = 0; sequence < header->numseq; sequence++ )
	{
		num_frames = pseq[sequence].numframes;
		panim = (mstudioanim_t *)(pBuffer + pseq[sequence].animindex);
		for ( bone = 0; bone < header->numbones; bone++ )
		{
			for ( f = 0; f < num_frames; f++ )
			{
				// The bounds pass keeps panim at the start of this sequence.
				R_StudioCalcBonePosition( f, 0, &pbones[bone], panim, NULL, bone_position );
				R_StudioBoundBone( bone_mins, bone_maxs, &bone_count, bone_position );
			}
		}
		R_StudioAccumulateBoneVerts( vert_mins, vert_maxs, &vert_count, bone_mins, bone_maxs, &bone_count );
	}

	VectorCopy( vert_mins, mins );
	VectorCopy( vert_maxs, maxs );
	return 1;
}

#define IDSTUDIOHEADER (('T' << 24) + ('S' << 16) + ('D' << 8) + 'I')

int R_GetStudioBounds( const char *filename, float *mins, float *maxs )
{
	char *pBuffer;
	int iret = 0;
	int length;
	FileHandle_t fp;
	qboolean usingReadBuffer = true;

	VectorCopy( vec3_origin, mins );
	VectorCopy( vec3_origin, maxs );
	if ( !Q_strstr( filename, "models" ) )
		return iret;
	if ( !Q_strstr( filename, ".mdl" ) )
		return iret;

	fp = FS_Open( filename, "rb" );
	if ( !fp )
		return iret;
	pBuffer = FS_GetReadBuffer( fp, &length );
	if ( !pBuffer )
	{
		usingReadBuffer = false;
		pBuffer = (char *)COM_LoadFile( (char *)filename, 5, NULL );
	}

	if ( pBuffer )
	{
		if ( LittleLong( *(int *)pBuffer ) != IDSTUDIOHEADER )
		{
			// Retain the original invalid-header cleanup before the common release path.
			COM_FreeFile( pBuffer );
		}
		else
			iret = R_StudioComputeBounds( (byte *)pBuffer, mins, maxs );
	}
	if ( usingReadBuffer )
		FS_ReleaseReadBuffer( fp, pBuffer );
	else
		COM_FreeFile( pBuffer );
	FS_Close( fp );
	return iret;
}

#ifdef HW_ENGINE

model_t *studioapi_GetModelByIndex( int index )
{
	return CL_GetModelByIndex( index );
}

cl_entity_t *studioapi_GetCurrentEntity( void )
{
	return currententity;
}

player_info_t *studioapi_PlayerInfo( int index )
{
	if ( index < 0 || index >= cl.maxclients )
		return NULL;
	return &cl.players[index];
}

entity_state_t *studioapi_GetPlayerState( int index )
{
	if ( index < 0 || index >= cl.maxclients )
		return NULL;
	return &cl.frames[cl.parsecountmod].playerstate[index];
}

cl_entity_t *studioapi_GetViewEntity( void )
{
	return &cl.viewent;
}

void studioapi_GetTimes( int *framecount, double *cl_time, double *cl_oldtime )
{
	*framecount = r_framecount;
	*cl_time = cl.time;
	*cl_oldtime = cl.oldtime;
}

void studioapi_SetupModel( int bodypart, void **ppbodypart, void **ppsubmodel )
{
	R_StudioSetupModel( bodypart );
	// The two outputs refer to the renderer's active pointer slots.
	*ppbodypart = &pbodypart;
	*ppsubmodel = &psubmodel;
}

static int g_rendermode;

void studioapi_SetBackFaceCull( int iCull )
{
	g_iBackFaceCull = iCull;
}

void studioapi_SetupRenderer( int rendermode )
{
#ifdef SW_ENGINE
	R_StudioVertBuffer();
	if ( currententity->curstate.sequence < 0 || currententity->curstate.sequence >= pstudiohdr->numseq )
	{
		Con_DPrintf( "R_StudioRenderFinal:  sequence %i/%i out of range for model %s\n",
			currententity->curstate.sequence, pstudiohdr->numseq, pstudiohdr->name );
		currententity->curstate.sequence = 0;
	}
	if ( currententity != &cl.viewent )
		ziscale = 1.0 * 0x80000000;
	else
		ziscale = 3.0 * 0x80000000;
	zishift = 0;
	r_affinetridesc.drawtype = 0;
}

void studioapi_RestoreRenderer( void )
{
#else
	float an = 0;
	pauxverts = auxverts;
	pvlightvalues = lightvalues;
	pvlightvalues_size = MAXSTUDIOVERTS;
	shadevector[0] = cos( -an );
	shadevector[1] = sin( -an );
	shadevector[2] = 1;
	VectorNormalize( shadevector );

	GL_DisableMultitexture();
	qglPushMatrix();
	qglShadeModel( GL_SMOOTH );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	if ( gl_affinemodels.value )
		qglHint( GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST );
	g_rendermode = rendermode;
}

void studioapi_RestoreRenderer( void )
{
	if ( g_rendermode != kRenderNormal )
		qglDisable( GL_BLEND );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
	qglShadeModel( GL_FLAT );
	if ( gl_affinemodels.value )
		qglHint( GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST );
	qglPopMatrix();
#endif

}

void studioapi_SetChromeOrigin( void )
{
	VectorCopy( r_origin, g_ChromeOrigin );
}

model_t *studioapi_SetupPlayerModel( int playerindex )
{
	player_model_t *state = &DM_PlayerState[playerindex];
	if ( ( !developer.value && Host_IsSinglePlayerGame() ) || !cl.players[playerindex].model[0] )
	{
		state->name[0] = 0;
		if ( state->model != currententity->model )
		{
			state->model = currententity->model;
			R_StudioChangePlayerModel();
		}
	}
	else if ( Q_strcmp( state->name, cl.players[playerindex].model ) )
	{
		Q_strncpy( state->name, cl.players[playerindex].model, sizeof( state->name ) - 1 );
		state->name[sizeof( state->name ) - 1] = 0;
		snprintf( state->modelname, sizeof( state->modelname ), "models/player/%s/%s.mdl",
			cl.players[playerindex].model, cl.players[playerindex].model );
		state->model = Mod_ForName( state->modelname, false, true );
		if ( !state->model )
			state->model = currententity->model;
		R_StudioChangePlayerModel();
	}
	return state->model;
}

float ****studioapi_StudioGetBoneTransform( void )
{
	return (float ****)bonetransform;
}

float ****studioapi_StudioGetLightTransform( void )
{
	return (float ****)lighttransform;
}

#ifdef SW_ENGINE
float ***studioapi_StudioGetAliasTransform( void )
{
	return (float ***)aliastransform;
#else
float ***studioapi_StudioGetAliasTransform( void )
{
	return NULL;
#endif
}

float ***studioapi_StudioGetRotationMatrix( void )
{
	return (float ***)rotationmatrix;
}

void studioapi_GetViewInfo( float *origin, float *upv, float *rightv, float *vpnv )
{
	VectorCopy( r_origin, origin );
	VectorCopy( vup, upv );
	VectorCopy( vright, rightv );
	VectorCopy( vpn, vpnv );
}

struct cvar_s *studioapi_GetCvar( const char *name )
{
	cvar_t *retval = Cvar_FindVar( name );
	return retval;
}

model_t *studioapi_GetChromeSprite( void )
{
	return cl_sprite_shell;
}

void studioapi_GetModelCounters( int **s, int **a )
{
	*s = &r_smodels_total;
	*a = &r_amodels_drawn;
}

void studioapi_GetAliasScale( float *x, float *y )
{
#ifdef SW_ENGINE
	*x = aliasxscale;
	*y = aliasyscale;
#else
	*x = *y = 1.0;
#endif
}

void studioapi_StudioSetRemapColors( int top, int bottom )
{
	r_topcolor = top;
	r_bottomcolor = bottom;
}

void studioapi_StudioSetRenderamt( int iRenderamt )
{
	currententity->curstate.renderamt = iRenderamt;
#ifdef SW_ENGINE
	r_blend = (1.0 / 255.0) * CL_FxBlend( currententity );
#else
	r_blend = (1.0 / 255.0) * (float)CL_FxBlend( currententity );
#endif
}

int studioapi_GetForceFaceFlags( void )
{
	return g_ForcedFaceFlags;
}

void studioapi_SetForceFaceFlags( int flags )
{
	g_ForcedFaceFlags = flags;
}

void studioapi_StudioSetHeader( void *header )
{
	pstudiohdr = (studiohdr_t *)header;
}

void studioapi_SetRenderModel( struct model_s *model )
{
	r_model = model;
}

int IsHardware( void )
{
#ifdef SW_ENGINE
	return 0;
}

void studioapi_GL_SetRenderMode( int rendermode )
{
}

void studioapi_GL_StudioDrawShadow( void )
{
}

void studioapi_RenderShadow( int iSprite, float *p1, float *p2, float *p3, float *p4 )
{
}
#else
	return gD3DMode ? 2 : 1;
}

void studioapi_GL_SetRenderMode( int rendermode )
{
	if ( rendermode != kRenderNormal )
	{
		if ( rendermode == kRenderTransColor )
		{
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
			qglTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ALPHA );
		}
		else if ( rendermode == kRenderTransAdd )
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_ONE, GL_ONE );
			qglColor4f( r_blend, r_blend, r_blend, 1 );
			qglDepthMask( GL_FALSE );
		}
		else
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
			qglColor4f( 1, 1, 1, r_blend );
			qglDepthMask( GL_TRUE );
		}
		qglEnable( GL_BLEND );
	}
}

void studioapi_GL_StudioDrawShadow( void )
{
	qglDepthMask( GL_TRUE );
	if ( r_shadows.value && g_rendermode != kRenderTransAdd && !( r_model->flags & 0x100 ) )
	{
		float color = 1.0 - r_blend * 0.5;
		qglDisable( GL_TEXTURE_2D );
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		qglEnable( GL_BLEND );
		qglColor4f( 0, 0, 0, 1.0 - color );
		if ( !gl_ztrick.value || gldepthmin < 0.5 )
			qglDepthFunc( GL_LESS );
		else
			qglDepthFunc( GL_GREATER );
		GLR_StudioDrawShadow();
		if ( !gl_ztrick.value || gldepthmin < 0.5 )
			qglDepthFunc( GL_LEQUAL );
		else
			qglDepthFunc( GL_GEQUAL );
		qglEnable( GL_TEXTURE_2D );
		qglDisable( GL_BLEND );
		qglColor4f( 1, 1, 1, 1 );
		qglShadeModel( GL_SMOOTH );
	}
}

void studioapi_RenderShadow( int iSprite, float *p1, float *p2, float *p3, float *p4 )
{
	model_t *sprite;
	float color[4] = { 0, 0, 0, 1 };
	if ( iSprite <= 0 || iSprite >= cl.model_precache_count )
		return;
	sprite = CL_GetModelByIndex( iSprite );
	if ( !sprite || !tri.SpriteTexture( sprite, 0 ) )
		return;
	tri.RenderMode( kRenderTransAlpha );
	tri.Color4f( color[0], color[1], color[2], color[3] );
	tri.Begin( TRI_QUADS );
	tri.TexCoord2f( 0, 0 );
	tri.Vertex3fv( p1 );
	tri.TexCoord2f( 0, 1 );
	tri.Vertex3fv( p2 );
	tri.TexCoord2f( 1, 1 );
	tri.Vertex3fv( p3 );
	tri.TexCoord2f( 1, 0 );
	tri.Vertex3fv( p4 );
	tri.End();
	tri.RenderMode( kRenderNormal );
}
#endif
struct model_s *legacy_Mod_ForName( const char *model, int crash )
{
	return Mod_ForName( model, crash, false );
}

engine_studio_api_t engine_studio_api =
{
	Mem_Calloc,
	Cache_Check,
	COM_LoadCacheFile,
	legacy_Mod_ForName,
	Mod_Extradata,
	studioapi_GetModelByIndex,
	studioapi_GetCurrentEntity,
	studioapi_PlayerInfo,
	studioapi_GetPlayerState,
	studioapi_GetViewEntity,
	studioapi_GetTimes,
	studioapi_GetCvar,
	studioapi_GetViewInfo,
	studioapi_GetChromeSprite,
	studioapi_GetModelCounters,
	studioapi_GetAliasScale,
	studioapi_StudioGetBoneTransform,
	studioapi_StudioGetLightTransform,
	studioapi_StudioGetAliasTransform,
	studioapi_StudioGetRotationMatrix,
	studioapi_SetupModel,
	(int (*)(void))R_StudioCheckBBox,
	R_StudioDynamicLight,
	R_StudioEntityLight,
	R_StudioSetupLighting,
	R_StudioDrawPoints,
	R_StudioDrawHulls,
	R_StudioAbsBB,
	R_StudioDrawBones,
	(void (*)(void *, int))R_StudioSetupSkin,
	studioapi_StudioSetRemapColors,
	studioapi_SetupPlayerModel,
	R_StudioClientEvents,
	studioapi_GetForceFaceFlags,
	studioapi_SetForceFaceFlags,
	studioapi_StudioSetHeader,
	studioapi_SetRenderModel,
	studioapi_SetupRenderer,
	studioapi_RestoreRenderer,
	studioapi_SetChromeOrigin,
	IsHardware,
	studioapi_GL_StudioDrawShadow,
	studioapi_GL_SetRenderMode,
	studioapi_StudioSetRenderamt,
	studioapi_SetBackFaceCull,
	studioapi_RenderShadow
};

r_studio_interface_t studio =
{
	STUDIO_INTERFACE_VERSION,
	R_StudioDrawModel,
	R_StudioDrawPlayer
};

r_studio_interface_t *pStudioAPI = &studio;

void R_ResetStudio( void )
{
	pStudioAPI = &studio;
}

#endif // HW_ENGINE

server_studio_api_t server_studio_api =
{
	Mem_Calloc,
	Cache_Check,
	COM_LoadCacheFile,
	Mod_Extradata
};

sv_blending_interface_t svBlending =
{
	SV_BLENDING_INTERFACE_VERSION,
	SV_StudioSetupBones
};

sv_blending_interface_t *g_pSvBlendingAPI = &svBlending;

void R_ResetSvBlending( void )
{
	g_pSvBlendingAPI = &svBlending;
}
