#include "engine_common.h"
#include "client.h"
#include "client_api.h"
#include "pr_dlls.h"
#include "pm_movevars.h"
#include "cvar.h"
#include "sys.h"
#include "conprint.h"
#include "zone.h"
#include "mem.h"
#include "sound.h"
#include "GLQUAKE.H"
#include "gl_cvars.h"
#include "view.h"
#include "vid.h"
#include "screen.h"
#include "r_triangle.h"
#include "r_part.h"
#include "r_trans.h"
#include "cl_tent.h"
#include "chase.h"
#include "cl_spectator.h"
#include "cshift.h"
#include "r_studio.h"
#include <math.h>

extern cvar_t gl_widescreen_yfov;
void Mod_SpriteTextureName( char *pszName, int nNameSize, const char *pcszModelName, int framenum );
char *Q_strlwr( char *src );
void LoadBMP8( FileHandle_t hFile, byte **pPalette, int *nPalette, byte **pImage, int *nWidth, int *nHeight );
qboolean LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height );
void *Hunk_AllocName( int size, char *name );
extern cvar_t snd_show;
extern cvar_t sv_cheats;
void R_MarkLeaves( void );
void R_DrawWorld( void );
void S_ExtraUpdate( void );
void ClientDLL_DrawNormalTriangles( void );
int InvertMatrix( const float *m, float *out );
extern int TEXTURE0_SGIS;
extern int TEXTURE1_SGIS;
extern int TEXTURE2_SGIS;
extern float gldepthmin;
extern float gldepthmax;
int ClientDLL_IsThirdPerson( void );
void Sys_Warning( char *pszWarning, ... );
extern float scr_fov_value;

cl_entity_t r_worldentity;
qboolean r_cache_thrash;
vec3_t modelorg;
vec3_t r_entorigin;
cl_entity_t *currententity;
int r_visframecount;
int r_framecount;
mplane_t frustum[4];
int c_brush_polys;
int c_alias_polys;
qboolean envmap;
int currenttexture = -1;
int cnttextures[2] = { -1, -1 };
int particletexture;
int playertextures[16];
int mirrortexturenum;
qboolean mirror;
mplane_t *mirror_plane;
alight_t r_viewlighting;
vec3_t r_plightvec;
vec3_t vup;
vec3_t vpn;
vec3_t vright;
vec3_t r_origin;
float r_world_matrix[16];
float r_base_world_matrix[16];
float gProjectionMatrix[16];
float gWorldToScreen[16];
float gScreenToWorld[16];
refdef_t r_refdef;
mleaf_t *r_viewleaf;
mleaf_t *r_oldviewleaf;
texture_t *r_notexture_mip;
int d_lightstylevalue[256];
float r_avertexnormals[162][3] = {
#include "anorms.h"
};
vec3_t shadevector;
float shadelight;
float ambientlight;
float r_avertexnormal_dots[16][256] = {
#include "anorm_dots.h"
};
float *shadedots = r_avertexnormal_dots[0];
int lastposenum;

void ProjectPointOnPlane( vec_t *dst, const vec_t *p, const vec_t *normal )
{
	float d;
	vec3_t n;
	float inv_denom;

	inv_denom = 1.0 / DotProduct( normal, normal );
	d = DotProduct( normal, p ) * inv_denom;
	n[0] = normal[0] * inv_denom;
	n[1] = normal[1] * inv_denom;
	n[2] = normal[2] * inv_denom;
	dst[0] = p[0] - d * n[0];
	dst[1] = p[1] - d * n[1];
	dst[2] = p[2] - d * n[2];
}

void PerpendicularVector( vec_t *dst, const vec_t *src )
{
	int pos, i;
	float minelem = 1.0;
	vec3_t tempvec;
	for ( pos = 0, i = 0; i < 3; i++ )
	{
		if ( fabs( src[i] ) < minelem )
		{
			pos = i;
			minelem = fabs( src[i] );
		}
	}
	tempvec[0] = tempvec[1] = tempvec[2] = 0.0;
	tempvec[pos] = 1.0;
	ProjectPointOnPlane( dst, tempvec, src );
	VectorNormalize( dst );
}

void RotatePointAroundVector( vec_t *dst, const vec_t *dir, const vec_t *point, float degrees )
{
	float m[3][3], im[3][3], zrot[3][3], tmpmat[3][3], rot[3][3];
	int i;
	vec3_t vr, vup, vf;

	VectorCopy( dir, vf );
	PerpendicularVector( vr, dir );
	CrossProduct( vr, vf, vup );
	m[0][0] = vr[0];
	m[1][0] = vr[1];
	m[2][0] = vr[2];
	m[0][1] = vup[0];
	m[1][1] = vup[1];
	m[2][1] = vup[2];
	m[0][2] = vf[0];
	m[1][2] = vf[1];
	m[2][2] = vf[2];
	Q_memcpy( im, m, sizeof( im ) );
	im[0][1] = m[1][0];
	im[0][2] = m[2][0];
	im[1][0] = m[0][1];
	im[1][2] = m[2][1];
	im[2][0] = m[0][2];
	im[2][1] = m[1][2];

	Q_memset( zrot, 0, sizeof( zrot ) );
	zrot[2][2] = 1;
	zrot[0][0] = cos( degrees * M_PI / 180.0 );
	zrot[0][1] = sin( degrees * M_PI / 180.0 );
	zrot[1][0] = -sin( degrees * M_PI / 180.0 );
	zrot[1][1] = cos( degrees * M_PI / 180.0 );
	R_ConcatRotations( m, zrot, tmpmat );
	R_ConcatRotations( tmpmat, im, rot );
	for ( i = 0; i < 3; i++ )
		dst[i] = DotProduct( rot[i], point );
}

qboolean R_CullBox( vec_t *mins, vec_t *maxs )
{
	int i;
	for ( i = 0; i < 4; i++ )
		if ( BoxOnPlaneSide( mins, maxs, &frustum[i] ) == 2 )
			return true;
	return false;
}

void R_RotateForEntity( vec_t *origin, cl_entity_t *e )
{
	int i;
	vec3_t angles, modelpos;
	VectorCopy( origin, modelpos );
	angles[2] = e->angles[2];
	angles[0] = e->angles[0];
	angles[1] = e->angles[1];
	if ( e->curstate.movetype != MOVETYPE_NONE )
	{
		float f = 0;
		float d;
		if ( cl.time < e->curstate.animtime + 0.2 && e->curstate.animtime != e->latched.prevanimtime )
			f = (cl.time - e->curstate.animtime) / (e->curstate.animtime - e->latched.prevanimtime);
		for ( i = 0; i < 3; i++ )
			modelpos[i] -= (e->latched.prevorigin[i] - e->origin[i]) * f;
		if ( f > 0 && f < 1.5 )
		{
			for ( i = 0; i < 3; i++ )
			{
				d = e->latched.prevangles[i] - e->angles[i];
				if ( d > 180 )
					d -= 360;
				else if ( d < -180 )
					d += 360;
				angles[i] += (1.0 - f) * d;
			}
		}
	}
	qglTranslatef( modelpos[0], modelpos[1], modelpos[2] );
	qglRotatef( angles[1], 0, 0, 1 );
	qglRotatef( angles[0], 0, 1, 0 );
	qglRotatef( angles[2], 1, 0, 0 );
}

void R_DrawSpriteModel( cl_entity_t *e )
{
	vec3_t point;
	vec3_t forward, right, up;
	mspriteframe_t *frame;
	float scale;
	msprite_t *psprite;
	colorVec color;

	psprite = e->model->cache.data;
	frame = R_GetSpriteFrame( psprite, (int)e->curstate.frame );
	if ( !frame )
	{
		Sys_Warning( "R_DrawSpriteModel:  couldn't get sprite frame for %s\n", e->model->name );
		return;
	}
	scale = e->curstate.scale > 0 ? e->curstate.scale : 1;
	if ( e->curstate.rendermode == kRenderNormal )
		r_blend = 1;

	R_SpriteColor( &color, e, r_blend * 255 );
	if ( gl_spriteblend.value || e->curstate.rendermode != kRenderNormal )
	{
		if ( e->curstate.rendermode == kRenderTransColor )
		{
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
			qglTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ALPHA );
			qglColor4ub( color.r, color.g, color.b, r_blend * 255 );
		}
		else if ( e->curstate.rendermode == kRenderTransAdd )
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_ONE, GL_ONE );
			qglColor4ub( color.r, color.g, color.b, 255 );
			qglDepthMask( GL_FALSE );
		}
		else if ( e->curstate.rendermode == kRenderGlow )
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_ONE, GL_ONE );
			qglColor4ub( color.r, color.g, color.b, 255 );
			qglDisable( GL_DEPTH_TEST );
			qglDepthMask( GL_FALSE );
		}
		else if ( e->curstate.rendermode == kRenderTransAlpha )
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
			qglColor4ub( color.r, color.g, color.b, r_blend * 255 );
			qglDepthMask( GL_FALSE );
		}
		else
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
			qglColor4ub( color.r, color.g, color.b, r_blend * 255 );
		}
		qglEnable( GL_BLEND );
	}
	else
	{
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
		qglColor4ub( color.r, color.g, color.b, 255 );
		qglDisable( GL_BLEND );
	}
	R_GetSpriteAxes( e, psprite->type, forward, right, up );
	GL_DisableMultitexture();
	GL_Bind( frame->gl_texturenum );
	qglEnable( GL_ALPHA_TEST );
	qglBegin( GL_QUADS );
	qglTexCoord2f( 0, 1 );
	VectorMA( r_entorigin, scale * frame->down, up, point );
	VectorMA( point, scale * frame->left, right, point );
	qglVertex3fv( point );
	qglTexCoord2f( 0, 0 );
	VectorMA( r_entorigin, scale * frame->up, up, point );
	VectorMA( point, scale * frame->left, right, point );
	qglVertex3fv( point );
	qglTexCoord2f( 1, 0 );
	VectorMA( r_entorigin, scale * frame->up, up, point );
	VectorMA( point, scale * frame->right, right, point );
	qglVertex3fv( point );
	qglTexCoord2f( 1, 1 );
	VectorMA( r_entorigin, scale * frame->down, up, point );
	VectorMA( point, scale * frame->right, right, point );
	qglVertex3fv( point );
	qglEnd();
	qglDisable( GL_ALPHA_TEST );
	qglDepthMask( GL_TRUE );
	if ( e->curstate.rendermode != kRenderNormal || gl_spriteblend.value )
	{
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
		qglDisable( GL_BLEND );
		qglEnable( GL_DEPTH_TEST );
	}
}

void GL_DrawAliasFrame( aliashdr_t *paliashdr, int posenum )
{
	float l;
	trivertx_t *verts;
	int *order;
	int count;
	lastposenum = posenum;
	verts = (trivertx_t *)((byte *)paliashdr + paliashdr->posedata) + posenum * paliashdr->poseverts;
	order = (int *)((byte *)paliashdr + paliashdr->commands);
	while ( (count = *order++) != 0 )
	{
		if ( count < 0 )
		{
			count = -count;
			qglBegin( GL_TRIANGLE_FAN );
		}
		else
			qglBegin( GL_TRIANGLE_STRIP );
		do
		{
			qglTexCoord2f( ((float *)order)[0], ((float *)order)[1] );
			order += 2;
			l = shadedots[verts->lightnormalindex] * shadelight;
			qglColor3f( l, l, l );
			qglVertex3f( verts->v[0], verts->v[1], verts->v[2] );
			verts++;
		} while ( --count );
		qglEnd();
	}
}

void GL_DrawAliasShadow( aliashdr_t *paliashdr, int posenum )
{
	trivertx_t *verts;
	int *order;
	vec3_t point;
	float height, lheight;
	int count;
	lheight = currententity->origin[2] - lightspot[2];
	verts = (trivertx_t *)((byte *)paliashdr + paliashdr->posedata) + posenum * paliashdr->poseverts;
	order = (int *)((byte *)paliashdr + paliashdr->commands);
	height = -lheight + 1;
	while ( (count = *order++) != 0 )
	{
		if ( count < 0 )
		{
			count = -count;
			qglBegin( GL_TRIANGLE_FAN );
		}
		else
			qglBegin( GL_TRIANGLE_STRIP );
		do
		{
			order += 2;
			point[0] = verts->v[0] * paliashdr->scale[0] + paliashdr->scale_origin[0];
			point[1] = verts->v[1] * paliashdr->scale[1] + paliashdr->scale_origin[1];
			point[2] = verts->v[2] * paliashdr->scale[2] + paliashdr->scale_origin[2];
			point[0] -= shadevector[0] * (point[2] + lheight);
			point[1] -= shadevector[1] * (point[2] + lheight);
			point[2] = height;
			qglVertex3fv( point );
			verts++;
		} while ( --count );
		qglEnd();
	}
}

void R_SetupAliasFrame( int frame, aliashdr_t *paliashdr )
{
	int pose, numposes;
	float interval;
	if ( frame >= paliashdr->numframes || frame < 0 )
	{
		Con_DPrintf( "R_AliasSetupFrame: no such frame %d\n", frame );
		frame = 0;
	}
	pose = paliashdr->frames[frame].firstpose;
	numposes = paliashdr->frames[frame].numposes;
	if ( numposes > 1 )
	{
		interval = paliashdr->frames[frame].interval;
		pose += (int)(cl.time / interval) % numposes;
	}
	GL_DrawAliasFrame( paliashdr, pose );
}

void R_DrawAliasModel( cl_entity_t *e )
{
	int lnum;
	vec3_t dist;
	float add;
	model_t *clmodel;
	vec3_t mins, maxs;
	aliashdr_t *paliashdr;
	float an;

	clmodel = currententity->model;
	VectorAdd( currententity->origin, clmodel->mins, mins );
	VectorAdd( currententity->origin, clmodel->maxs, maxs );
	if ( R_CullBox( mins, maxs ) )
		return;
	VectorCopy( currententity->origin, r_entorigin );
	VectorSubtract( r_origin, r_entorigin, modelorg );
	if ( e == &cl.viewent && ambientlight < 24 )
		ambientlight = shadelight = 24;
	for ( lnum = 0; lnum < MAX_DLIGHTS; lnum++ )
	{
		if ( cl_dlights[lnum].die >= cl.time )
		{
			VectorSubtract( currententity->origin, cl_dlights[lnum].origin, dist );
			add = cl_dlights[lnum].radius - Length( dist );
			if ( add > 0 )
				ambientlight += add;
		}
	}
	if ( ambientlight > 128 )
		ambientlight = 128;
	if ( ambientlight + shadelight > 192 )
		shadelight = 192 - ambientlight;
	if ( !Q_strcmp( clmodel->name, "progs/flame2.mdl" ) || !Q_strcmp( clmodel->name, "progs/flame.mdl" ) )
		ambientlight = shadelight = 256;
	shadedots = r_avertexnormal_dots[(int)(e->angles[1] * (16 / 360.0)) & 15];
	shadelight /= 200.0;
	an = e->angles[1] / 180 * M_PI;
	shadevector[0] = cos( -an );
	shadevector[1] = sin( -an );
	shadevector[2] = 1;
	VectorNormalize( shadevector );
	paliashdr = Mod_Extradata( currententity->model );
	c_alias_polys += paliashdr->numtris;
	qglPushMatrix();
	R_RotateForEntity( e->origin, e );
	qglTranslatef( paliashdr->scale_origin[0], paliashdr->scale_origin[1], paliashdr->scale_origin[2] );
	qglScalef( paliashdr->scale[0], paliashdr->scale[1], paliashdr->scale[2] );
	GL_Bind( paliashdr->gl_texturenum[currententity->curstate.skin] );
	qglShadeModel( GL_SMOOTH );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	if ( gl_affinemodels.value )
		qglHint( GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST );
	R_SetupAliasFrame( currententity->curstate.frame, paliashdr );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
	qglShadeModel( GL_FLAT );
	if ( gl_affinemodels.value )
		qglHint( GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST );
	qglPopMatrix();
	if ( r_shadows.value )
	{
		qglPushMatrix();
		R_RotateForEntity( e->origin, e );
		qglDisable( GL_TEXTURE_2D );
		qglEnable( GL_BLEND );
		qglColor4f( 0, 0, 0, 0.5 );
		GL_DrawAliasShadow( paliashdr, lastposenum );
		qglEnable( GL_TEXTURE_2D );
		qglDisable( GL_BLEND );
		qglColor4f( 1, 1, 1, 1 );
		qglPopMatrix();
	}
}

void R_DrawEntitiesOnList( void )
{
	int i, j;
	if ( !r_drawentities.value )
		return;
	for ( i = 0; i < cl_numvisedicts; ++i )
	{
		currententity = cl_visedicts[i];
		if ( currententity->curstate.rendermode != kRenderNormal )
		{
			AddTEntity( currententity );
			continue;
		}
		switch ( currententity->model->type )
		{
		case mod_brush:
			R_DrawBrushModel( currententity );
			break;
		case mod_studio:
			if ( currententity->player )
			{
				pStudioAPI->StudioDrawPlayer( STUDIO_RENDER | STUDIO_EVENTS,
					&cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
			}
			else if ( currententity->curstate.movetype == MOVETYPE_FOLLOW )
			{
				for ( j = 0; j < cl_numvisedicts; ++j )
				{
					if ( cl_visedicts[j]->index == currententity->curstate.aiment )
					{
						currententity = cl_visedicts[j];
						if ( currententity->player )
							pStudioAPI->StudioDrawPlayer( 0, &cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
						else
							pStudioAPI->StudioDrawModel( 0 );
						currententity = cl_visedicts[i];
						pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
						break;
					}
				}
			}
			else
				pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
			break;
		default:
			break;
		}
	}

	r_blend = 1;
	for ( i = 0; i < cl_numvisedicts; ++i )
	{
		currententity = cl_visedicts[i];
		if ( currententity->curstate.rendermode != kRenderNormal )
			continue;
		switch ( currententity->model->type )
		{
		case mod_sprite:
			if ( currententity->curstate.body )
			{
				float *pAttachment = R_GetAttachmentPoint( currententity->curstate.skin, currententity->curstate.body );
				VectorCopy( pAttachment, r_entorigin );
			}
			else
			{
				VectorCopy( currententity->origin, r_entorigin );
			}
			R_DrawSpriteModel( currententity );
			break;
		}
	}
}

void R_DrawViewModel( void )
{
	float lightvec[3] = { -1, 0, 0 };
	colorVec c;
	int j, lnum;
	vec3_t dist;
	float add, oldShadows;
	dlight_t *dl;

	currententity = &cl.viewent;
	if ( !r_drawviewmodel.value || ClientDLL_IsThirdPerson() || chase_active.value || envmap ||
		!r_drawentities.value || cl.stats[STAT_HEALTH] <= 0 || !currententity->model || cl.viewentity > cl.maxclients )
	{
		c = R_LightPoint( currententity->origin );
		cl.light_level = (c.r + c.g + c.b) / 3;
		return;
	}
	qglDepthRange( gldepthmin, gldepthmin + 0.3 * (gldepthmax - gldepthmin) );
	switch ( currententity->model->type )
	{
	case mod_alias:
		c = R_LightPoint( currententity->origin );
		j = (c.r + c.g + c.b) / 3;
		if ( j < 24 )
			j = 24;
		r_viewlighting.ambientlight = j;
		r_viewlighting.shadelight = j;
		for ( lnum = 0; lnum < MAX_DLIGHTS; lnum++ )
		{
			dl = &cl_dlights[lnum];
			if ( !dl->radius )
				continue;
			if ( dl->die < cl.time )
				continue;
			VectorSubtract( currententity->origin, dl->origin, dist );
			add = dl->radius - Length( dist );
			if ( add > 0 )
				r_viewlighting.ambientlight += add;
		}
		if ( r_viewlighting.ambientlight > 128 )
			r_viewlighting.ambientlight = 128;
		if ( r_viewlighting.ambientlight + r_viewlighting.shadelight > 192 )
			r_viewlighting.shadelight = 192 - r_viewlighting.ambientlight;
		r_viewlighting.plightvec = lightvec;
		R_DrawAliasModel( currententity );
		break;
	case mod_studio:
		if ( !cl.weaponstarttime )
			cl.weaponstarttime = cl.time;
		currententity->curstate.sequence = cl.weaponsequence;
		currententity->curstate.frame = 0;
		currententity->curstate.framerate = 1;
		currententity->curstate.animtime = cl.weaponstarttime;
		currententity->curstate.colormap = cl.players[cl.playernum].topcolor & 0xff;
		currententity->curstate.colormap |= (cl.players[cl.playernum].bottomcolor & 0xff) << 8;
		c = R_LightPoint( currententity->origin );
		cl.light_level = (c.r + c.g + c.b) / 3;
		oldShadows = r_shadows.value;
		r_shadows.value = 0;
		pStudioAPI->StudioDrawModel( STUDIO_RENDER );
		r_shadows.value = oldShadows;
		break;
	case mod_brush:
		R_DrawBrushModel( currententity );
		break;
	default:
		break;
	}
	qglDepthRange( gldepthmin, gldepthmax );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
}

void R_PreDrawViewModel( void )
{
	int i;
	currententity = &cl.viewent;
	if ( !r_drawviewmodel.value || ClientDLL_IsThirdPerson() || chase_active.value || envmap ||
		!r_drawentities.value || cl.stats[STAT_HEALTH] <= 0 || !currententity->model || cl.viewentity > cl.maxclients )
		return;
	if ( currententity->model->type == mod_studio )
	{
		if ( !cl.weaponstarttime )
			cl.weaponstarttime = cl.time;
		currententity->curstate.sequence = cl.weaponsequence;
		currententity->curstate.frame = 0;
		currententity->curstate.framerate = 1;
		currententity->curstate.animtime = cl.weaponstarttime;
		for ( i = 0; i < 4; ++i )
		{
			VectorCopy( cl_entities[currententity->index].origin, currententity->attachment[i] );
		}
		pStudioAPI->StudioDrawModel( STUDIO_EVENTS );
	}
}

void AllowFog( int allowed )
{
	static int isFogEnabled;
	if ( allowed )
	{
		if ( isFogEnabled == GL_TRUE )
			R_SetFogEnabled( true );
	}
	else
	{
		isFogEnabled = qglIsEnabled( GL_FOG );
		if ( isFogEnabled == GL_TRUE )
			R_SetFogEnabled( false );
	}
}

void R_PolyBlend( void )
{
	byte color[4];
	int alpha;
	alpha = V_FadeAlpha();
	if ( !alpha )
		return;
	GL_DisableMultitexture();
	qglDisable( GL_ALPHA_TEST );
	qglEnable( GL_BLEND );
	qglDisable( GL_DEPTH_TEST );
	qglDisable( GL_TEXTURE_2D );
	if ( cl.sf.fadeFlags & FFADE_MODULATE )
	{
		qglBlendFunc( GL_ZERO, GL_SRC_COLOR );
		color[0] = (255 * (255 - alpha) + alpha * cl.sf.fader) >> 8;
		color[1] = (255 * (255 - alpha) + alpha * cl.sf.fadeg) >> 8;
		color[2] = (255 * (255 - alpha) + alpha * cl.sf.fadeb) >> 8;
		color[3] = 255;
	}
	else
	{
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		color[0] = cl.sf.fader;
		color[1] = cl.sf.fadeg;
		color[2] = cl.sf.fadeb;
		color[3] = alpha;
	}
	AllowFog( false );
	qglViewport( glx, gly, glwidth, glheight );
	qglMatrixMode( GL_PROJECTION );
	qglPushMatrix();
	qglLoadIdentity();
	qglOrtho( 0, glwidth, glheight, 0, -99999, 99999 );
	qglMatrixMode( GL_MODELVIEW );
	qglPushMatrix();
	qglLoadIdentity();
	qglDisable( GL_CULL_FACE );
	qglColor4ubv( color );
	qglBegin( GL_QUADS );
	qglVertex2f( 0, 0 );
	qglVertex2f( 0, glheight );
	qglVertex2f( glwidth, glheight );
	qglVertex2f( glwidth, 0 );
	qglEnd();
	qglPopMatrix();
	qglMatrixMode( GL_PROJECTION );
	qglPopMatrix();
	qglEnable( GL_DEPTH_TEST );
	qglEnable( GL_CULL_FACE );
	qglEnable( GL_TEXTURE_2D );
	qglEnable( GL_ALPHA_TEST );
	AllowFog( true );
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

void R_SetFrustum( void )
{
	int i;
	float fovx, fovy, screenaspect;
	screenaspect = (float)glwidth / glheight;
	fovx = scr_fov_value;
	if ( gl_widescreen_yfov.value && screenaspect > 1.5 )
		fovx = ScaleFOVByWidthRatio( fovx, screenaspect );
	fovy = CalcFov( fovx, glwidth, glheight );
	fovx *= 0.5f;
	fovy *= 0.5f;

	RotatePointAroundVector( frustum[0].normal, vup, vpn, -(90 - fovx) );
	RotatePointAroundVector( frustum[1].normal, vup, vpn, 90 - fovx );
	RotatePointAroundVector( frustum[2].normal, vright, vpn, 90 - fovy );
	RotatePointAroundVector( frustum[3].normal, vright, vpn, -(90 - fovy) );
	for ( i = 0; i < 4; i++ )
	{
		frustum[i].type = PLANE_ANYZ;
		frustum[i].dist = DotProduct( r_origin, frustum[i].normal );
		frustum[i].signbits = SignbitsForPlane( &frustum[i] );
	}
}

void R_ForceCVars( qboolean mp )
{
	if ( !mp )
		return;
	if ( r_lightmap.value )
		Cvar_DirectSet( &r_lightmap, "0" );
	if ( gl_clear.value )
		Cvar_DirectSet( &gl_clear, "0" );
	if ( r_novis.value )
		Cvar_DirectSet( &r_novis, "0" );
	if ( r_fullbright.value )
		Cvar_DirectSet( &r_fullbright, "0" );
	if ( snd_show.value )
		Cvar_DirectSet( &snd_show, "0" );
	if ( chase_active.value )
		Cvar_DirectSet( &chase_active, "0" );
	if ( v_lambert.value != 1.5 )
		Cvar_DirectSet( &v_lambert, "1.5" );
	if ( gl_monolights.value )
	{
		Cvar_DirectSet( &gl_monolights, "0" );
		GL_BuildLightmaps();
	}
	if ( gl_wireframe.value )
		Cvar_DirectSet( &gl_wireframe, "0" );
	if ( r_dynamic.value != 1 )
		Cvar_DirectSet( &r_dynamic, "1" );
	if ( gl_alphamin.value != 0.25 )
		Cvar_DirectSet( &gl_alphamin, "0.25" );
	if ( gl_max_size.value < 255 )
		Cvar_DirectSet( &gl_max_size, "256" );
	if ( gl_polyoffset.value > 0 )
	{
		if ( gl_polyoffset.value < 0.001f )
			Cvar_DirectSet( &gl_polyoffset, "0.001" );
		else if ( gl_polyoffset.value > 25 )
			Cvar_DirectSet( &gl_polyoffset, "25" );
	}
	else if ( gl_polyoffset.value < -0.001f )
		Cvar_DirectSet( &gl_polyoffset, "-0.001" );
	if ( !sv_cheats.value && r_drawentities.value != 1 )
		Cvar_DirectSet( &r_drawentities, "1.0" );
	if ( !sv_cheats.value && r_shadows.value != 0 )
		Cvar_DirectSet( &r_shadows, "0.0" );
	if ( v_lightgamma.value < 1.8f )
	{
		Cvar_DirectSet( &v_lightgamma, "1.8" );
		D_FlushCaches();
	}
}

void R_SetupFrame( void )
{
	R_ForceCVars( cl.maxclients > 1 );
	R_CheckVariables();
	R_AnimateLight();
	r_framecount++;
	VectorCopy( r_refdef.vieworg, r_origin );
	AngleVectors( r_refdef.viewangles, vpn, vright, vup );
	r_oldviewleaf = r_viewleaf;
	r_viewleaf = Mod_PointInLeaf( r_origin, cl.worldmodel );
	if ( cl.waterlevel > 2 && !r_refdef.onlyClientDraws )
	{
		float fogColor[4];
		fogColor[0] = cshift_water.destcolor[0] / 255.0;
		fogColor[1] = cshift_water.destcolor[1] / 255.0;
		fogColor[2] = cshift_water.destcolor[2] / 255.0;
		fogColor[3] = 1;
		R_SetFogMode( GL_LINEAR );
		qglFogfv( GL_FOG_COLOR, fogColor );
		qglFogf( GL_FOG_START, 0 );
		qglFogf( GL_FOG_END, 1536 - (cshift_water.percent << 2) );
		R_SetFogEnabled( true );
	}
	V_CalcBlend();
	r_cache_thrash = false;
	c_brush_polys = 0;
	c_alias_polys = 0;
}

void MYgluPerspective( GLdouble fovy, GLdouble aspect, GLdouble zNear, GLdouble zFar )
{
	GLdouble xmin, xmax, ymin, ymax;
	ymax = zNear * tan( fovy * M_PI / 360.0 );
	ymin = -ymax;
	xmin = ymin * aspect;
	xmax = ymax * aspect;
	qglFrustum( xmin, xmax, ymin, ymax, zNear, zFar );
}

float CalcFov( float fov_x, float width, float height )
{
	float a, x;
	if ( fov_x < 1 || fov_x > 179 )
		fov_x = 90;
	x = width / tan( fov_x / 360 * M_PI );
	a = atan( height / x );
	a = a * 360 / M_PI;
	return a;
}

float ScaleFOVByWidthRatio( float fovDegrees, float ratio )
{
	float halfAngleRadians, retDegrees, t;
	halfAngleRadians = fovDegrees * (M_PI / 360.0);
	ratio *= 0.75f;
	t = tan( halfAngleRadians ) * ratio;
	retDegrees = atan( t ) * (180.0 / M_PI);
	return retDegrees * 2;
}

void R_SetupGL( void )
{
	float screenaspect, xfov, yfov;
	int i, j, k;
	int x, x2, y2, y, w, h;
	extern int glwidth, glheight;

	if ( gl_mtexable )
	{
		qglMatrixMode( GL_TEXTURE );
		qglSelectTextureSGIS( TEXTURE0_SGIS );
		qglLoadIdentity();
		qglSelectTextureSGIS( TEXTURE1_SGIS );
		qglLoadIdentity();
		qglSelectTextureSGIS( TEXTURE2_SGIS );
		qglLoadIdentity();
		qglSelectTextureSGIS( TEXTURE0_SGIS );
	}
	qglMatrixMode( GL_PROJECTION );
	qglLoadIdentity();
	x = r_refdef.vrect.x;
	x2 = x + r_refdef.vrect.width;
	y = glheight - r_refdef.vrect.y;
	y2 = glheight - (r_refdef.vrect.y + r_refdef.vrect.height);
	if ( x > 0 )
		x--;
	if ( x2 < glwidth )
		x2++;
	if ( y2 < 0 )
		y2--;
	if ( y < glheight )
		y++;
	w = x2 - x;
	h = y - y2;
	if ( envmap )
	{
		x = y2 = 0;
		glwidth = glheight = w = h = gl_envmapsize.value;
	}
	qglViewport( glx + x, gly + y2, w, h );
	screenaspect = (float)r_refdef.vrect.width / r_refdef.vrect.height;
	xfov = scr_fov_value;
	if ( gl_widescreen_yfov.value && screenaspect > 1.5 )
		xfov = ScaleFOVByWidthRatio( xfov, screenaspect );
	yfov = CalcFov( xfov, r_refdef.vrect.width, r_refdef.vrect.height );
	if ( r_refdef.onlyClientDraws )
		MYgluPerspective( yfov, screenaspect, 4, 16000 );
	else if ( CL_IsDevOverviewMode() )
	{
		x = 4096 / gDevOverview.zoom;
		y = 4096 / (screenaspect * gDevOverview.zoom);
		qglOrtho( -x, x, -y, y, 16000 - gDevOverview.z_min, 16000 - gDevOverview.z_max );
	}
	else
		MYgluPerspective( yfov, screenaspect, 4, movevars.zmax );

	if ( mirror )
	{
		if ( mirror_plane->normal[2] )
			qglScalef( 1, -1, 1 );
		else
			qglScalef( -1, 1, 1 );
		qglCullFace( GL_BACK );
	}
	else
		qglCullFace( GL_FRONT );
	qglGetFloatv( GL_PROJECTION_MATRIX, gProjectionMatrix );
	qglMatrixMode( GL_MODELVIEW );
	qglLoadIdentity();
	qglRotatef( -90, 1, 0, 0 );
	qglRotatef( 90, 0, 0, 1 );
	qglRotatef( -r_refdef.viewangles[2], 1, 0, 0 );
	qglRotatef( -r_refdef.viewangles[0], 0, 1, 0 );
	qglRotatef( -r_refdef.viewangles[1], 0, 0, 1 );
	qglTranslatef( -r_refdef.vieworg[0], -r_refdef.vieworg[1], -r_refdef.vieworg[2] );
	qglGetFloatv( GL_MODELVIEW_MATRIX, r_world_matrix );
	if ( gl_cull.value )
		qglEnable( GL_CULL_FACE );
	else
		qglDisable( GL_CULL_FACE );
	qglDisable( GL_BLEND );
	qglDisable( GL_ALPHA_TEST );
	qglEnable( GL_DEPTH_TEST );

	if ( gl_flipmatrix.value )
	{
		for ( i = 0; i < 4; i++ )
		{
			for ( j = 0; j < 4; j++ )
			{
				gWorldToScreen[i*4+j] = 0;
				for ( k = 0; k < 4; k++ )
					gWorldToScreen[i*4+j] += gProjectionMatrix[j*4+k] * r_world_matrix[k*4+i];
			}
		}
	}
	else
	{
		for ( i = 0; i < 4; i++ )
		{
			for ( j = 0; j < 4; j++ )
			{
				gWorldToScreen[i*4+j] = 0;
				for ( k = 0; k < 4; k++ )
					gWorldToScreen[i*4+j] += r_world_matrix[i*4+k] * gProjectionMatrix[k*4+j];
			}
		}
	}
	InvertMatrix( gWorldToScreen, gScreenToWorld );
}

void R_Clear( void )
{
	R_ForceCVars( cl.maxclients > 1 );
	if ( r_mirroralpha.value != 1 )
	{
		if ( gl_clear.value )
			qglClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
		else
			qglClear( GL_DEPTH_BUFFER_BIT );
		gldepthmin = 0;
		gldepthmax = 0.5;
		qglDepthFunc( GL_LEQUAL );
	}
	else if ( gl_ztrick.value )
	{
		static int trickframe;
		if ( gl_clear.value )
			qglClear( GL_COLOR_BUFFER_BIT );
		trickframe++;
		if ( trickframe & 1 )
		{
			gldepthmin = 0;
			gldepthmax = 0.49999;
			qglDepthFunc( GL_LEQUAL );
		}
		else
		{
			gldepthmin = 1;
			gldepthmax = 0.5;
			qglDepthFunc( GL_GEQUAL );
		}
	}
	else
	{
		if ( gl_clear.value )
			qglClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
		else
			qglClear( GL_DEPTH_BUFFER_BIT );
		gldepthmin = 0;
		gldepthmax = 1;
		qglDepthFunc( GL_LEQUAL );
	}
	qglDepthRange( gldepthmin, gldepthmax );
}

void R_LoadOverviewSpriteModel( model_t *mod, byte *pdata, int XTiles, int yTiles )
{
	mspriteframe_t *pspriteframe;
	int width = 128, height = 128;
	int origin[2] = { 0, 0 };
	int textureType = 4;
	char name[256];
	int numframes = XTiles * yTiles;
	int size, i;
	msprite_t *psprite;

	size = sizeof( msprite_t ) + (numframes - 1) * sizeof( mspriteframedesc_t );
	psprite = Hunk_AllocName( size, mod->name );
	mod->cache.data = psprite;
	psprite->maxwidth = width;
	psprite->maxheight = height;
	psprite->type = SPR_VP_PARALLEL_ORIENTED;
	psprite->texFormat = SPR_ALPHTEST;
	psprite->beamlength = 0;
	mod->synctype = ST_SYNC;
	psprite->numframes = numframes;
	mod->mins[0] = mod->mins[1] = -psprite->maxwidth / 2;
	mod->maxs[0] = mod->maxs[1] = psprite->maxwidth / 2;
	mod->mins[2] = -psprite->maxheight / 2;
	mod->maxs[2] = psprite->maxheight / 2;
	mod->numframes = numframes;
	mod->flags = 0;
	for ( i = 0; i < numframes; i++ )
	{
		psprite->frames[i].type = SPR_SINGLE;
		pspriteframe = Hunk_AllocName( sizeof( mspriteframe_t ), mod->name );
		Q_memset( pspriteframe, 0, sizeof( mspriteframe_t ) );
		psprite->frames[i].frameptr = pspriteframe;
		pspriteframe->width = width;
		pspriteframe->height = height;
		pspriteframe->up = origin[1];
		pspriteframe->down = origin[1] - height;
		pspriteframe->left = origin[0];
		pspriteframe->right = origin[0] + width;
		Mod_SpriteTextureName( name, sizeof( name ), mod->name, i );
		pspriteframe->gl_texturenum = GL_LoadTexture( name, GLT_SPRITE, width, height, pdata, false, textureType, NULL );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP );
		pdata += width * height * 4;
	}
	mod->type = mod_sprite;
}

model_t *R_LoadMapSprite( const char *szFilename )
{
	char filename[260];
	int i, x, y, width, height, palCount;
	int xStep, yStep;
	unsigned int *yStart1, *yStart2;
	model_t *mod;
	int colorBytes = 0;
	byte *buffer1 = NULL, *buffer2 = NULL, *buffer3 = NULL;

	RecEngR_LoadMapSprite( szFilename );
	Q_strncpy( filename, szFilename, sizeof( filename ) - 1 );
	filename[sizeof( filename ) - 1] = 0;
	Q_strlwr( filename );
	mod = Mod_FindName( false, filename );
	mod->needload = NL_PRESENT;
	if ( !Q_strcmp( "tga", filename + Q_strlen( filename ) - 3 ) )
		colorBytes = 4;
	else if ( !Q_strcmp( "bmp", filename + Q_strlen( filename ) - 3 ) )
		colorBytes = 1;
	else
	{
		Sys_Error( "Unsupported map image file format.\n" );
		return NULL;
	}

	buffer1 = Mem_Malloc( 1024 * 768 * 4 );
	if ( !buffer1 )
	{
		Sys_Error( "Not enough memory to load map images (1).\n" );
		return NULL;
	}
	if ( colorBytes == 4 )
	{
		if ( !LoadTGA( filename, buffer1, 1024 * 768 * 4, &width, &height ) )
		{
			Con_Printf( "Couldn't open %s\n", szFilename );
			Mem_Free( buffer1 );
			Mem_Free( buffer2 );
			return NULL;
		}
		for ( i = 0; i < width * height; i++ )
		{
			if ( buffer1[4*i] == 0 && buffer1[4*i+1] == 255 && buffer1[4*i+2] == 0 )
				*(unsigned int *)(buffer1 + 4*i) = 0;
		}
	}
	else
	{
		FileHandle_t hFile;
		int c, r, g, b;
		byte *packPalette = NULL;
		hFile = FS_Open( filename, "rb" );
		if ( !hFile )
		{
			Con_Printf( "Couldn't open %s\n", filename );
			Mem_Free( buffer1 );
			Mem_Free( buffer2 );
			return NULL;
		}
		LoadBMP8( hFile, &packPalette, &palCount, &buffer3, &width, &height );
		if ( !buffer3 || !packPalette )
		{
			Con_Printf( "Error loading %s\n", filename );
			Mem_Free( buffer1 );
			Mem_Free( buffer2 );
			if ( buffer3 )
				Mem_Free( buffer3 );
			if ( packPalette )
				Mem_Free( packPalette );
			return NULL;
		}
		for ( i = 0; i < width * height; i++ )
		{
			c = buffer3[i];
			buffer1[i*4] = r = packPalette[c*3];
			buffer1[i*4+1] = g = packPalette[c*3+1];
			buffer1[i*4+2] = b = packPalette[c*3+2];
			if ( !r && g == 255 && !b )
				*(unsigned int *)(buffer1 + 4*i) = 0;
			else
				buffer1[i*4+3] = 255;
		}
		Mem_Free( buffer3 );
		Mem_Free( packPalette );
	}
	if ( width * height == 0 || width % 128 || height % 128 )
	{
		Con_Printf( "Wrong map image dimensions or file could not be loaded in %s\n", filename );
		Mem_Free( buffer1 );
		Mem_Free( buffer2 );
		return NULL;
	}
	buffer2 = Mem_Malloc( 1024 * 768 * 4 );
	if ( !buffer2 )
	{
		Sys_Error( "Not enough memory to load map images (2).\n" );
		return NULL;
	}
	yStart2 = (unsigned int *)buffer2;
	for ( yStep = 0; yStep < height; yStep += 128 )
	{
		for ( xStep = 0; xStep < width; xStep += 128 )
		{
			yStart1 = (unsigned int *)buffer1 + yStep * width + xStep;
			for ( y = 0; y < 128; ++y )
			{
				for ( x = 0; x < 128; x++ )
					*yStart2++ = *yStart1++;
				yStart1 += width - 128;
			}
		}
	}
	R_LoadOverviewSpriteModel( mod, buffer2, width / 128, height / 128 );
	Mem_Free( buffer1 );
	Mem_Free( buffer2 );
	return mod;
}

void R_RenderScene( void )
{
	if ( CL_IsDevOverviewMode() )
		CL_SetDevOverView( &r_refdef );
	R_SetupFrame();
	R_SetFrustum();
	R_SetupGL();
	R_MarkLeaves();
	if ( !r_refdef.onlyClientDraws )
	{
		if ( CL_IsDevOverviewMode() )
		{
			qglClearColor( 0, 1, 0, 0 );
			qglClear( GL_COLOR_BUFFER_BIT );
		}
		R_DrawWorld();
		S_ExtraUpdate();
		R_DrawEntitiesOnList();
	}
	if ( g_bUserFogOn )
		R_RenderFinalFog();
	AllowFog( false );
	ClientDLL_DrawNormalTriangles();
	AllowFog( true );
	if ( (cl.waterlevel > 2 && !r_refdef.onlyClientDraws) || !g_bUserFogOn )
		R_SetFogEnabled( false );
	R_DrawTEntitiesOnList( r_refdef.onlyClientDraws );
	S_ExtraUpdate();
	if ( !r_refdef.onlyClientDraws )
	{
		R_RenderDlights();
		GL_DisableMultitexture();
		R_DrawParticles();
	}
}

void R_SetStackBase( void )
{
}

void R_RenderView( void )
{
	double time1, time2;

	if ( r_norefresh.value )
		return;
	if ( !r_worldentity.model || !cl.worldmodel )
		Sys_Error( "R_RenderView: NULL worldmodel" );
	if ( r_speeds.value )
	{
		qglFinish();
		time1 = Sys_FloatTime();
		c_brush_polys = 0;
		c_alias_polys = 0;
	}
	mirror = false;
	R_Clear();
	if ( !r_refdef.onlyClientDraws )
		R_PreDrawViewModel();
	R_RenderScene();
	if ( !r_refdef.onlyClientDraws )
	{
		R_DrawViewModel();
		R_PolyBlend();
	}
	S_ExtraUpdate();
	if ( r_speeds.value )
	{
		float framerate = cl.time - cl.oldtime;
		if ( framerate > 0 )
			framerate = 1 / framerate;
		time2 = Sys_FloatTime();
		Con_Printf( "%3ifps %3i ms  %4i wpoly %4i epoly\n", (int)(framerate + 0.5),
			(int)((time2 - time1) * 1000), c_brush_polys, c_alias_polys );
	}
}
