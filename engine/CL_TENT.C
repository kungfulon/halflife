#include "quakedef.h"
#include "cl_tent.h"
#include "cl_main.h"
#include "sound.h"
#include "tmessage.h"
#include "draw.h"
#include <stdlib.h>
#include "entity_types.h"
#include "pm_movevars.h"
#include <math.h>

void *Draw_CustomCacheGet( cachewad_t *wad, void *raw, int rawsize, int index );
void R_CustomDecalShoot( texture_t *ptexture, int playernum, int entity, int modelIndex, vec_t *position, int flags );
short R_LookupColor( unsigned char r, unsigned char g, unsigned char b );
void PM_ParticleLine( vec_t *start, vec_t *end, int pcolor, float life, float vert );
void PM_DrawBBox( vec_t *mins, vec_t *maxs, vec_t *origin, int pcolor, float life );
void AppendTEntity( cl_entity_t *pEnt );
int MSG_ReadWord( void );
extern cvar_t r_decals;
extern word *host_basepal;
int ModelFrameCount( model_t *model );
mnode_t *PVSNode( mnode_t *node, vec_t *emins, vec_t *emaxs );
int ClientDLL_AddEntity( int type, struct cl_entity_s *ent );
void ClientDLL_TempEntUpdate(double ft, double ct, double grav, struct tempent_s **ppFreeTE, struct tempent_s **ppActiveTE, int (*addTEntity)(struct cl_entity_s *), void (*playTESound)(struct tempent_s *, float));
extern qboolean filterMode;
extern float filterColorRed;
extern float filterColorGreen;
extern float filterColorBlue;
void S_StartDynamicSound( int entnum, int entchannel, sfx_t *sfx, vec_t *origin, float fvol, float attenuation, int flags, int pitch );
extern cl_entity_t *currententity;
extern vec3_t modelorg;
extern vec3_t vpn;
extern vec3_t vup;
extern vec3_t vright;
extern vec3_t r_origin;
extern cvar_t violence_hblood;
extern cvar_t violence_ablood;
void Mod_MarkClient( model_t *pModel );
sfx_t *S_PrecacheSound( char *name );

#define MAX_TEMPENTS 500

static TEMPENTITY gTempEnts[MAX_TEMPENTS];
static TEMPENTITY *gpTempEntFree;
static TEMPENTITY *gpTempEntActive;
sfx_t *cl_sfx_ric1;
sfx_t *cl_sfx_ric2;
sfx_t *cl_sfx_ric3;
sfx_t *cl_sfx_ric4;
sfx_t *cl_sfx_ric5;
sfx_t *cl_sfx_r_exp1;
sfx_t *cl_sfx_r_exp2;
sfx_t *cl_sfx_r_exp3;
sfx_t *cl_sfx_pl_shell1;
sfx_t *cl_sfx_pl_shell2;
sfx_t *cl_sfx_pl_shell3;
sfx_t *cl_sfx_sshell1;
sfx_t *cl_sfx_sshell2;
sfx_t *cl_sfx_sshell3;
sfx_t *cl_sfx_wood1;
sfx_t *cl_sfx_wood2;
sfx_t *cl_sfx_wood3;
sfx_t *cl_sfx_metal1;
sfx_t *cl_sfx_metal2;
sfx_t *cl_sfx_metal3;
sfx_t *cl_sfx_glass1;
sfx_t *cl_sfx_glass2;
sfx_t *cl_sfx_glass3;
sfx_t *cl_sfx_concrete1;
sfx_t *cl_sfx_concrete2;
sfx_t *cl_sfx_concrete3;
sfx_t *cl_sfx_flesh1;
sfx_t *cl_sfx_flesh2;
sfx_t *cl_sfx_flesh3;
sfx_t *cl_sfx_flesh4;
sfx_t *cl_sfx_flesh5;
sfx_t *cl_sfx_flesh6;
sfx_t *cl_sfx_geiger1;
sfx_t *cl_sfx_geiger2;
sfx_t *cl_sfx_geiger3;
sfx_t *cl_sfx_geiger4;
sfx_t *cl_sfx_geiger5;
sfx_t *cl_sfx_geiger6;
sfx_t *cl_sfx_imp;
sfx_t *cl_sfx_rail;
model_t *cl_sprite_white;
model_t *cl_sprite_dot;
model_t *cl_sprite_lightning;
model_t *cl_sprite_glow;
model_t *cl_sprite_muzzleflash[3];
model_t *cl_sprite_ricochet;
model_t *cl_sprite_shell;
cvar_t tracerSpeed = { "tracerspeed", "6000" };
cvar_t tracerOffset = { "traceroffset", "30" };
cvar_t tracerLength = { "tracerlength", "0.8" };
cvar_t tracerRed = { "tracerred", "0.8" };
cvar_t tracerGreen = { "tracergreen", "0.8" };
cvar_t tracerBlue = { "tracerblue", "0.4" };
cvar_t tracerAlpha = { "traceralpha", "0.5" };
cvar_t egon_amplitude = { "egon_amplitude", "0.0" };

qboolean CL_ShowTEBlood( void )
{
	return violence_hblood.value || violence_ablood.value;
}

model_t *CL_TentModel( const char *pName )
{
	model_t *pModel = Mod_ForName( pName, true, false );
	Mod_MarkClient( pModel );
	return pModel;
}

void CL_InitTEnts( void )
{
	Cvar_RegisterVariable( &tracerSpeed );
	Cvar_RegisterVariable( &tracerOffset );
	Cvar_RegisterVariable( &tracerLength );
	Cvar_RegisterVariable( &tracerRed );
	Cvar_RegisterVariable( &tracerGreen );
	Cvar_RegisterVariable( &tracerBlue );
	Cvar_RegisterVariable( &tracerAlpha );

	cl_sfx_ric1 = S_PrecacheSound( "weapons/ric1.wav" );
	cl_sfx_ric2 = S_PrecacheSound( "weapons/ric2.wav" );
	cl_sfx_ric3 = S_PrecacheSound( "weapons/ric3.wav" );
	cl_sfx_ric4 = S_PrecacheSound( "weapons/ric4.wav" );
	cl_sfx_ric5 = S_PrecacheSound( "weapons/ric5.wav" );
	cl_sfx_r_exp1 = S_PrecacheSound( "weapons/explode3.wav" );
	cl_sfx_r_exp2 = S_PrecacheSound( "weapons/explode4.wav" );
	cl_sfx_r_exp3 = S_PrecacheSound( "weapons/explode5.wav" );
	cl_sfx_pl_shell1 = S_PrecacheSound( "player/pl_shell1.wav" );
	cl_sfx_pl_shell2 = S_PrecacheSound( "player/pl_shell2.wav" );
	cl_sfx_pl_shell3 = S_PrecacheSound( "player/pl_shell3.wav" );
	cl_sfx_sshell1 = S_PrecacheSound( "weapons/sshell1.wav" );
	cl_sfx_sshell2 = S_PrecacheSound( "weapons/sshell2.wav" );
	cl_sfx_sshell3 = S_PrecacheSound( "weapons/sshell3.wav" );
	cl_sfx_wood1 = S_PrecacheSound( "debris/wood1.wav" );
	cl_sfx_wood2 = S_PrecacheSound( "debris/wood2.wav" );
	cl_sfx_wood3 = S_PrecacheSound( "debris/wood3.wav" );
	cl_sfx_metal1 = S_PrecacheSound( "debris/metal1.wav" );
	cl_sfx_metal2 = S_PrecacheSound( "debris/metal2.wav" );
	cl_sfx_metal3 = S_PrecacheSound( "debris/metal3.wav" );
	cl_sfx_glass1 = S_PrecacheSound( "debris/glass1.wav" );
	cl_sfx_glass2 = S_PrecacheSound( "debris/glass2.wav" );
	cl_sfx_glass3 = S_PrecacheSound( "debris/glass3.wav" );
	cl_sfx_concrete1 = S_PrecacheSound( "debris/concrete1.wav" );
	cl_sfx_concrete2 = S_PrecacheSound( "debris/concrete2.wav" );
	cl_sfx_concrete3 = S_PrecacheSound( "debris/concrete3.wav" );
	cl_sfx_flesh1 = S_PrecacheSound( "debris/flesh1.wav" );
	cl_sfx_flesh2 = S_PrecacheSound( "debris/flesh2.wav" );
	cl_sfx_flesh3 = S_PrecacheSound( "debris/flesh3.wav" );
	cl_sfx_flesh4 = S_PrecacheSound( "debris/flesh5.wav" );
	cl_sfx_flesh5 = S_PrecacheSound( "debris/flesh6.wav" );
	cl_sfx_flesh6 = S_PrecacheSound( "debris/flesh7.wav" );
	cl_sfx_geiger1 = S_PrecacheSound( "player/geiger1.wav" );
	cl_sfx_geiger2 = S_PrecacheSound( "player/geiger2.wav" );
	cl_sfx_geiger3 = S_PrecacheSound( "player/geiger3.wav" );
	cl_sfx_geiger4 = S_PrecacheSound( "player/geiger4.wav" );
	cl_sfx_geiger5 = S_PrecacheSound( "player/geiger5.wav" );
	cl_sfx_geiger6 = S_PrecacheSound( "player/geiger6.wav" );

	cl_sprite_dot = CL_TentModel( "sprites/dot.spr" );
	cl_sprite_lightning = CL_TentModel( "sprites/lgtning.spr" );
	cl_sprite_white = CL_TentModel( "sprites/white.spr" );
	cl_sprite_glow = CL_TentModel( "sprites/animglow01.spr" );
	cl_sprite_muzzleflash[0] = CL_TentModel( "sprites/muzzleflash1.spr" );
	cl_sprite_muzzleflash[1] = CL_TentModel( "sprites/muzzleflash2.spr" );
	cl_sprite_muzzleflash[2] = CL_TentModel( "sprites/muzzleflash3.spr" );
	cl_sprite_ricochet = CL_TentModel( "sprites/richo1.spr" );
	cl_sprite_shell = CL_TentModel( "sprites/shellchrome.spr" );

	CL_TempEntInit();
}

void R_RicochetSound( vec_t *pos )
{
	switch ( RandomLong( 0, 4 ) )
	{
		case 0: S_StartDynamicSound( -1, 0, cl_sfx_ric1, pos, 1, 1, 0, 100 ); break;
		case 1: S_StartDynamicSound( -1, 0, cl_sfx_ric2, pos, 1, 1, 0, 100 ); break;
		case 2: S_StartDynamicSound( -1, 0, cl_sfx_ric3, pos, 1, 1, 0, 100 ); break;
		case 3: S_StartDynamicSound( -1, 0, cl_sfx_ric4, pos, 1, 1, 0, 100 ); break;
		case 4: S_StartDynamicSound( -1, 0, cl_sfx_ric5, pos, 1, 1, 0, 100 ); break;
	}
}

void R_TracerEffect( vec_t *start, vec_t *end )
{
	vec3_t temp, vel;
	float len;

	if ( tracerSpeed.value <= 0 )
		tracerSpeed.value = 3;
	VectorSubtract( end, start, temp );
	len = Length( temp );
	VectorScale( temp, 1.0 / len, temp );
	VectorScale( temp, tracerOffset.value + RandomLong( -10, 9 ), vel );
	VectorAdd( start, vel, start );
	VectorScale( temp, tracerSpeed.value, vel );
	efx.R_TracerParticles( start, vel, len / tracerSpeed.value );
}

void R_FizzEffect( struct cl_entity_s *pent, int modelIndex, int density )
{
	TEMPENTITY *pTemp;
	model_t *model;
	int i, width, depth, count, frameCount;
	float maxHeight, speed, xspeed, yspeed;
	vec3_t origin;

	if ( !pent->model || !modelIndex )
		return;
	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
		return;

	count = density + 1;
	maxHeight = pent->model->maxs[2] - pent->model->mins[2];
	width = pent->model->maxs[0] - pent->model->mins[0];
	depth = pent->model->maxs[1] - pent->model->mins[1];
	speed = (float)pent->curstate.rendercolor.r * 256.0 + (float)pent->curstate.rendercolor.g;
	if ( pent->curstate.rendercolor.b )
		speed = -speed;
	xspeed = speed * cos( pent->angles[1] * M_PI / 180.0 );
	yspeed = speed * sin( pent->angles[1] * M_PI / 180.0 );
	frameCount = ModelFrameCount( model );
	for ( i = 0; i < count; ++i )
	{
		origin[0] = pent->model->mins[0] + RandomLong( 0, width - 1 );
		origin[1] = pent->model->mins[1] + RandomLong( 0, depth - 1 );
		origin[2] = pent->model->mins[2];
		pTemp = efx.CL_TempEntAlloc( origin, model );
		if ( !pTemp )
			return;
		pTemp->flags |= FTENT_SINEWAVE;
		pTemp->x = origin[0];
		pTemp->y = origin[1];
		pTemp->entity.baseline.origin[0] = xspeed;
		pTemp->entity.baseline.origin[1] = yspeed;
		pTemp->entity.baseline.origin[2] = RandomLong( 80, 140 );
		pTemp->die = cl.time + maxHeight / pTemp->entity.baseline.origin[2] - 0.1;
		pTemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
		pTemp->entity.curstate.scale = 1.0 / RandomFloat( 2, 5 );
		pTemp->entity.curstate.rendermode = kRenderTransAlpha;
		pTemp->entity.curstate.renderamt = 255;
	}
}

void R_Bubbles( vec_t *mins, vec_t *maxs, float height, int modelIndex, int count, float speed )
{
	TEMPENTITY *pTemp;
	model_t *model;
	int i, frameCount;
	float angle;
	vec3_t origin;

	if ( !modelIndex )
		return;
	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
		return;
	frameCount = ModelFrameCount( model );
	for ( i = 0; i < count; ++i )
	{
		origin[0] = RandomLong( mins[0], maxs[0] );
		origin[1] = RandomLong( mins[1], maxs[1] );
		origin[2] = RandomLong( mins[2], maxs[2] );
		pTemp = efx.CL_TempEntAlloc( origin, model );
		if ( !pTemp )
			return;
		pTemp->flags |= FTENT_SINEWAVE;
		pTemp->x = origin[0];
		pTemp->y = origin[1];
		angle = RandomLong( -M_PI, M_PI );
		pTemp->entity.baseline.origin[0] = speed * cos( angle );
		pTemp->entity.baseline.origin[1] = speed * sin( angle );
		pTemp->entity.baseline.origin[2] = RandomLong( 80, 140 );
		pTemp->die = cl.time + (height - (origin[2] - mins[2])) / pTemp->entity.baseline.origin[2] - 0.1;
		pTemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
		pTemp->entity.curstate.scale = 1.0 / RandomFloat( 2, 5 );
		pTemp->entity.curstate.rendermode = kRenderTransAlpha;
		pTemp->entity.curstate.renderamt = 255;
	}
}

void R_BubbleTrail( vec_t *start, vec_t *end, float height, int modelIndex, int count, float speed )
{
	TEMPENTITY *pTemp;
	model_t *model;
	int i, frameCount;
	float dist, angle;
	vec3_t origin;

	if ( !modelIndex )
		return;
	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
		return;
	frameCount = ModelFrameCount( model );
	for ( i = 0; i < count; ++i )
	{
		dist = RandomFloat( 0, 1 );
		origin[0] = start[0] + dist * (end[0] - start[0]);
		origin[1] = start[1] + dist * (end[1] - start[1]);
		origin[2] = start[2] + dist * (end[2] - start[2]);
		pTemp = efx.CL_TempEntAlloc( origin, model );
		if ( !pTemp )
			return;
		pTemp->flags |= FTENT_SINEWAVE;
		pTemp->x = origin[0];
		pTemp->y = origin[1];
		angle = RandomLong( -M_PI, M_PI );
		pTemp->entity.baseline.origin[0] = speed * cos( angle );
		pTemp->entity.baseline.origin[1] = speed * sin( angle );
		pTemp->entity.baseline.origin[2] = RandomLong( 80, 140 );
		pTemp->die = cl.time + (height - (origin[2] - start[2])) / pTemp->entity.baseline.origin[2] - 0.1;
		pTemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
		pTemp->entity.curstate.scale = 1.0 / RandomFloat( 2, 5 );
		pTemp->entity.curstate.rendermode = kRenderTransAlpha;
		pTemp->entity.curstate.renderamt = 255;
	}
}

void R_Projectile(vec_t *origin, vec_t *velocity, int modelIndex, int life, int owner, void (*hitcallback)(struct tempent_s *, struct pmtrace_s *))
{
	TEMPENTITY *ptemp;
	model_t *model;
	vec3_t orientation;
	int frameCount;

	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
		return;
	ptemp = efx.CL_TempEntAllocHigh( origin, model );
	if ( !ptemp )
	{
		Con_Printf( "Couldn't allocate temp ent in R_Projectile!\n" );
		return;
	}
	if ( owner < 0 || owner > cl.maxclients )
	{
		Con_Printf( "Bad ent in R_Projectile!\n" );
		return;
	}
	ptemp->flags |= FTENT_COLLIDEALL | FTENT_PERSIST | FTENT_COLLIDEKILL;
	VectorCopy( velocity, ptemp->entity.baseline.origin );
	ptemp->clientIndex = owner;
	if ( ptemp->entity.model->type == mod_sprite )
	{
		frameCount = ModelFrameCount( model );
		ptemp->flags |= FTENT_SPRANIMATE;
		ptemp->frameMax = frameCount;
		if ( frameCount < 10 )
		{
			ptemp->entity.curstate.framerate = 10;
			ptemp->flags |= FTENT_SPRANIMATELOOP;
		}
		else
			ptemp->entity.curstate.framerate = frameCount / life;
	}
	else
	{
		ptemp->frameMax = 0;
		VectorNormalize( velocity );
		VectorAngles( velocity, orientation );
		VectorCopy( orientation, ptemp->entity.angles );
	}
	ptemp->entity.curstate.rendermode = kRenderNormal;
	ptemp->entity.curstate.renderfx = kRenderFxNone;
	ptemp->entity.baseline.renderamt = ptemp->entity.curstate.renderamt = 255;
	ptemp->die = cl.time + life;
	ptemp->entity.curstate.frame = 0;
	ptemp->entity.curstate.body = 0;
	ptemp->entity.curstate.scale = 1;
	ptemp->entity.curstate.rendercolor.r = 255;
	ptemp->entity.curstate.rendercolor.g = 255;
	ptemp->entity.curstate.rendercolor.b = 255;
	ptemp->hitcallback = hitcallback;
}

void R_Sprite_Trail( int type, vec_t *start, vec_t *end, int modelIndex, int count, float life, float size, float amplitude, int renderamt, float speed )
{
	TEMPENTITY *ptemp;
	model_t *model;
	int i, frameCount;
	vec3_t delta, pos, dir;

	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
		return;
	frameCount = ModelFrameCount( model );
	VectorSubtract( end, start, delta );
	VectorCopy( delta, dir );
	VectorNormalize( dir );
	amplitude /= 256.0;
	for ( i = 0; i < count; ++i )
	{
		if ( !i )
			VectorMA( start, 0, delta, pos );
		else
			VectorMA( start, i / (count - 1.0), delta, pos );
		ptemp = efx.CL_TempEntAlloc( pos, model );
		if ( !ptemp )
			return;
		ptemp->flags |= FTENT_SPRCYCLE | FTENT_FADEOUT | FTENT_COLLIDEWORLD | FTENT_SLOWGRAVITY;
		VectorScale( dir, speed, ptemp->entity.baseline.origin );
		ptemp->entity.baseline.origin[0] += RandomLong( -127, 128 ) * amplitude;
		ptemp->entity.baseline.origin[1] += RandomLong( -127, 128 ) * amplitude;
		ptemp->entity.baseline.origin[2] += RandomLong( -127, 128 ) * amplitude;
		ptemp->entity.curstate.renderamt = renderamt;
		ptemp->entity.curstate.scale = size;
		ptemp->entity.curstate.rendermode = kRenderGlow;
		ptemp->entity.curstate.renderfx = kRenderFxNoDissipation;
		ptemp->die = cl.time + life + RandomFloat( 0, 4 );
		ptemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
		ptemp->entity.baseline.renderamt = renderamt;
		ptemp->entity.curstate.rendercolor.r = 255;
		ptemp->entity.curstate.rendercolor.g = 255;
		ptemp->entity.curstate.rendercolor.b = 255;
		ptemp->frameMax = frameCount;
	}
}

void R_TempSphereModel( float *pos, float speed, float life, int count, int modelIndex )
{
	int i, frameCount;
	TEMPENTITY *pTemp;
	model_t *model;

	if ( !modelIndex )
		return;
	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
		return;
	frameCount = ModelFrameCount( model );
	for ( i = 0; i < count; ++i )
	{
		pTemp = efx.CL_TempEntAlloc( pos, model );
		if ( !pTemp )
			return;
		pTemp->entity.curstate.body = RandomLong( 0, frameCount - 1 );
		if ( RandomLong( 0, 255 ) < 10 )
			pTemp->flags |= FTENT_SLOWGRAVITY;
		else
			pTemp->flags |= FTENT_GRAVITY;
		if ( RandomLong( 0, 255 ) < 220 )
		{
			pTemp->flags |= FTENT_ROTATE;
			// The sphere effect has a narrow, negative spin range on all axes.
			pTemp->entity.baseline.angles[0] = RandomFloat( -256, -255 );
			pTemp->entity.baseline.angles[1] = RandomFloat( -256, -255 );
			pTemp->entity.baseline.angles[2] = RandomFloat( -256, -255 );
		}
		if ( RandomLong( 0, 255 ) < 100 )
			pTemp->flags |= FTENT_SMOKETRAIL;
		pTemp->flags |= FTENT_COLLIDEWORLD | FTENT_FLICKER;
		pTemp->entity.curstate.effects = i & 31;
		pTemp->entity.curstate.rendermode = kRenderNormal;
		pTemp->entity.baseline.origin[0] = RandomFloat( -1, 1 );
		pTemp->entity.baseline.origin[1] = RandomFloat( -1, 1 );
		pTemp->entity.baseline.origin[2] = RandomFloat( -1, 1 );
		VectorNormalize( pTemp->entity.baseline.origin );
		VectorScale( pTemp->entity.baseline.origin, speed, pTemp->entity.baseline.origin );
		pTemp->die = cl.time + life;
	}
}

void R_BreakModel( float *pos, float *size, float *dir, float random, float life, int count, int modelIndex, char flags )
{
	int i, frameCount;
	TEMPENTITY *pTemp;
	model_t *pModel;
	char type;

	if ( !modelIndex )
		return;
	type = flags & BREAK_TYPEMASK;
	pModel = CL_GetModelByIndex( modelIndex );
	if ( !pModel )
		return;
	frameCount = ModelFrameCount( pModel );
	if ( !count )
		count = (size[0] * size[1] + size[1] * size[2] + size[0] * size[2]) / 432.0;
	if ( count > 100 )
		count = 100;
	for ( i = 0; i < count; ++i )
	{
		vec3_t vecSpot;

		vecSpot[0] = pos[0] + RandomFloat( -0.5, 0.5 ) * size[0];
		vecSpot[1] = pos[1] + RandomFloat( -0.5, 0.5 ) * size[1];
		vecSpot[2] = pos[2] + RandomFloat( -0.5, 0.5 ) * size[2];
		pTemp = efx.CL_TempEntAlloc( vecSpot, pModel );
		if ( !pTemp )
			return;
		pTemp->hitSound = type;
		if ( pModel->type == mod_sprite )
			pTemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
		else if ( pModel->type == mod_studio )
			pTemp->entity.curstate.body = RandomLong( 0, frameCount - 1 );
		pTemp->flags |= FTENT_FADEOUT | FTENT_COLLIDEWORLD | FTENT_SLOWGRAVITY;
		if ( RandomLong( 0, 255 ) < 200 )
		{
			pTemp->flags |= FTENT_ROTATE;
			pTemp->entity.baseline.angles[0] = RandomFloat( -256, 255 );
			pTemp->entity.baseline.angles[1] = RandomFloat( -256, 255 );
			pTemp->entity.baseline.angles[2] = RandomFloat( -256, 255 );
		}
		if ( RandomLong( 0, 255 ) < 100 && (flags & BREAK_SMOKE) )
			pTemp->flags |= FTENT_SMOKETRAIL;
		if ( type == BREAK_GLASS || (flags & BREAK_TRANS) )
		{
			pTemp->entity.curstate.rendermode = kRenderTransTexture;
			pTemp->entity.curstate.renderamt = pTemp->entity.baseline.renderamt = 128;
		}
		else
		{
			pTemp->entity.curstate.rendermode = kRenderNormal;
			pTemp->entity.baseline.renderamt = 255;
		}
		pTemp->entity.baseline.origin[0] = dir[0] + RandomFloat( -random, random );
		pTemp->entity.baseline.origin[1] = dir[1] + RandomFloat( -random, random );
		pTemp->entity.baseline.origin[2] = dir[2] + RandomFloat( 0, random );
		pTemp->die = cl.time + life + RandomFloat( 0, 1 );
	}
}

TEMPENTITY *R_TempModel( float *pos, float *dir, float *angles, float life, int modelIndex, int soundtype )
{
	TEMPENTITY *pTemp;
	model_t *model;
	int frameCount;

	if ( !modelIndex )
		return NULL;
	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return NULL;
	}
	frameCount = ModelFrameCount( model );
	pTemp = efx.CL_TempEntAlloc( pos, model );
	if ( !pTemp )
		return NULL;

	VectorCopy( angles, pTemp->entity.angles );
	pTemp->flags |= FTENT_COLLIDEWORLD | FTENT_GRAVITY;
	pTemp->frameMax = frameCount;
	switch ( soundtype )
	{
	case TE_BOUNCE_NULL:
		pTemp->hitSound = 0;
		break;
	case TE_BOUNCE_SHELL:
		pTemp->hitSound = BOUNCE_SHELL;
		pTemp->entity.baseline.angles[0] = RandomFloat( -512, 511 );
		pTemp->entity.baseline.angles[1] = RandomFloat( -256, 255 );
		pTemp->entity.baseline.angles[2] = RandomFloat( -256, 255 );
		pTemp->flags |= FTENT_ROTATE;
		break;
	case TE_BOUNCE_SHOTSHELL:
		pTemp->hitSound = BOUNCE_SHOTSHELL;
		pTemp->entity.baseline.angles[0] = RandomFloat( -512, 511 );
		pTemp->entity.baseline.angles[1] = RandomFloat( -256, 255 );
		pTemp->entity.baseline.angles[2] = RandomFloat( -256, 255 );
		pTemp->flags |= FTENT_ROTATE | FTENT_SLOWGRAVITY;
		break;
	}
	VectorCopy( dir, pTemp->entity.baseline.origin );
	pTemp->die = cl.time + life;
	if ( model->type == mod_sprite )
		pTemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
	else
		pTemp->entity.curstate.body = RandomLong( 0, frameCount - 1 );
	return pTemp;
}

void R_SparkShower( float *pos )
{
	TEMPENTITY *pTemp = efx.CL_TempEntAllocNoModel( pos );
	if ( !pTemp )
		return;
	pTemp->entity.baseline.origin[0] = RandomFloat( -300, 300 );
	pTemp->entity.baseline.origin[1] = RandomFloat( -300, 300 );
	pTemp->entity.baseline.origin[2] = RandomFloat( -200, 200 );
	pTemp->flags |= FTENT_SPARKSHOWER | FTENT_COLLIDEWORLD | FTENT_SLOWGRAVITY;
	VectorClear( pTemp->entity.baseline.angles );
	pTemp->die = cl.time + 0.5;
	pTemp->entity.curstate.framerate = RandomFloat( 0.5, 1.5 );
	pTemp->entity.curstate.scale = cl.time;
}

TEMPENTITY *R_TempSprite( float *pos, float *dir, float scale, int modelIndex, int rendermode, int renderfx, float a, float life, int flags )
{
	TEMPENTITY *pTemp;
	model_t *model;
	int frameCount;

	if ( !modelIndex )
		return NULL;
	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return NULL;
	}
	frameCount = ModelFrameCount( model );
	pTemp = efx.CL_TempEntAlloc( pos, model );
	if ( !pTemp )
		return NULL;

	pTemp->entity.curstate.framerate = 10;
	pTemp->entity.curstate.rendermode = rendermode;
	pTemp->entity.curstate.scale = scale;
	pTemp->frameMax = frameCount;
	pTemp->entity.curstate.renderfx = renderfx;
	pTemp->entity.curstate.rendercolor.r = 255;
	pTemp->entity.curstate.rendercolor.g = 255;
	pTemp->entity.curstate.rendercolor.b = 255;
	pTemp->entity.baseline.renderamt = pTemp->entity.curstate.renderamt = a * 255;
	pTemp->flags |= flags;
	VectorCopy( dir, pTemp->entity.baseline.origin );
	VectorCopy( pos, pTemp->entity.origin );
	if ( life )
		pTemp->die = cl.time + life;
	else
		pTemp->die = cl.time + frameCount * 0.1 + 1;
	pTemp->entity.curstate.frame = 0;
	return pTemp;
}

void R_Sprite_Spray( vec_t *pos, vec_t *dir, int modelIndex, int count, int speed, int iRand )
{
	TEMPENTITY *pTemp;
	model_t *pModel;
	float noise = iRand / 100.0f;
	float znoise = noise * 1.5f;
	int frameCount, i;

	if ( znoise > 1.0 )
		znoise = 1.0;
	pModel = CL_GetModelByIndex( modelIndex );
	if ( !pModel )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return;
	}
	frameCount = ModelFrameCount( pModel ) - 1;
	for ( i = 0; i < count; ++i )
	{
		pTemp = efx.CL_TempEntAlloc( pos, pModel );
		if ( !pTemp )
			return;
		pTemp->entity.curstate.rendermode = kRenderTransAlpha;
		pTemp->flags |= FTENT_SLOWGRAVITY | FTENT_FADEOUT;
		pTemp->entity.baseline.renderamt = pTemp->entity.curstate.renderamt = 255;
		pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
		pTemp->entity.curstate.framerate = 0.5;
		pTemp->fadeSpeed = 2;
		pTemp->entity.baseline.origin[0] = dir[0] + RandomFloat( -noise, noise );
		pTemp->entity.baseline.origin[1] = dir[1] + RandomFloat( -noise, noise );
		pTemp->entity.baseline.origin[2] = dir[2] + RandomFloat( 0, znoise );
		VectorScale( pTemp->entity.baseline.origin, RandomFloat( speed * 0.8, speed * 1.2 ), pTemp->entity.baseline.origin );
		VectorCopy( pos, pTemp->entity.origin );
		pTemp->die = cl.time + 0.35;
		pTemp->entity.curstate.frame = RandomLong( 0, frameCount );
	}
}

void R_Spray( vec_t *pos, vec_t *dir, int modelIndex, int count, int speed, int spread, int rendermode )
{
	TEMPENTITY *pTemp;
	model_t *pModel;
	float noise = spread / 100.0f;
	float znoise = noise * 1.5f;
	int frameCount, i;

	if ( znoise > 1.0 )
		znoise = 1.0;
	pModel = CL_GetModelByIndex( modelIndex );
	if ( !pModel )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return;
	}
	frameCount = ModelFrameCount( pModel ) - 1;
	for ( i = 0; i < count; ++i )
	{
		pTemp = efx.CL_TempEntAlloc( pos, pModel );
		if ( !pTemp )
			return;
		pTemp->entity.curstate.rendermode = rendermode;
		pTemp->entity.baseline.renderamt = pTemp->entity.curstate.renderamt = 255;
		pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
		pTemp->entity.curstate.framerate = 1.0;
		pTemp->flags |= FTENT_SLOWGRAVITY | FTENT_COLLIDEWORLD;
		if ( frameCount > 1 )
		{
			pTemp->flags |= FTENT_SPRANIMATE;
			pTemp->entity.curstate.framerate = 10;
			pTemp->die = cl.time + frameCount * 0.1;
		}
		else
			pTemp->die = cl.time + 0.35;
		pTemp->entity.baseline.origin[0] = dir[0] + RandomFloat( -noise, noise );
		pTemp->entity.baseline.origin[1] = dir[1] + RandomFloat( -noise, noise );
		pTemp->entity.baseline.origin[2] = dir[2] + RandomFloat( 0, znoise );
		VectorScale( pTemp->entity.baseline.origin, RandomFloat( speed * 0.8, speed * 1.2 ), pTemp->entity.baseline.origin );
		VectorCopy( pos, pTemp->entity.origin );
		pTemp->entity.curstate.frame = 0;
		pTemp->frameMax = frameCount;
	}
}

void R_PlayerSprites( int client, int modelIndex, int count, int size )
{
	TEMPENTITY *pTemp;
	model_t *pModel;
	cl_entity_t *pent;
	int frameCount;
	int i;
	float flMinScale = 1.0 - (float)size / 100.0;
	float flMaxScale = 1.0;
	vec3_t position;
	vec3_t dir;

	if ( client < 1 || client > cl.maxclients )
	{
		Con_Printf( "Bad ent in R_PlayerSprites!\n" );
		return;
	}
	pent = &cl_entities[client];
	pModel = CL_GetModelByIndex( modelIndex );
	if ( !pModel )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return;
	}
	frameCount = ModelFrameCount( pModel ) - 1;
	for ( i = 0; i < count; ++i )
	{
		position[0] = pent->origin[0] + RandomFloat( -10, 10 );
		position[1] = pent->origin[1] + RandomFloat( -10, 10 );
		position[2] = pent->origin[2] + RandomFloat( -20, 36 );
		pTemp = efx.CL_TempEntAlloc( position, pModel );
		if ( !pTemp )
			return;
		VectorSubtract( pTemp->entity.origin, pent->origin, pTemp->tentOffset );
		if ( !i )
		{
			VectorSubtract( position, pent->origin, dir );
			VectorNormalize( dir );
			VectorScale( dir, 60, dir );
			pTemp->entity.baseline.origin[0] = dir[0];
			pTemp->entity.baseline.origin[1] = dir[1];
			pTemp->entity.baseline.origin[2] = RandomFloat( 20, 60 );
		}
		else
		{
			pTemp->flags |= FTENT_PLYRATTACHMENT;
			pTemp->clientIndex = client;
		}
		pTemp->entity.curstate.rendermode = kRenderNormal;
		pTemp->entity.curstate.renderamt = 255;
		pTemp->entity.baseline.renderamt = 255;
		pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
		pTemp->entity.curstate.framerate = RandomFloat( flMinScale, flMaxScale );
		if ( frameCount > 1 )
		{
			pTemp->flags |= FTENT_SPRANIMATE;
			pTemp->entity.curstate.framerate = 20;
			pTemp->die = cl.time + frameCount * 0.05;
		}
		else
			pTemp->die = cl.time + 0.35;
		pTemp->entity.curstate.frame = 0;
		pTemp->frameMax = frameCount;
	}
}

void R_FireField( vec_t *org, int radius, int modelIndex, int count, int flags, float life )
{
	TEMPENTITY *pTemp;
	model_t *pModel;
	int frameCount, i;
	float time;
	vec3_t position;

	pModel = CL_GetModelByIndex( modelIndex );
	if ( !pModel )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return;
	}
	frameCount = ModelFrameCount( pModel ) - 1;
	for ( i = 0; i < count; ++i )
	{
		position[0] = org[0] + RandomFloat( -radius, radius );
		position[1] = org[1] + RandomFloat( -radius, radius );
		if ( flags & TEFIRE_FLAG_PLANAR )
			position[2] = org[2];
		else
			position[2] = org[2] + RandomFloat( -radius, radius );
		pTemp = efx.CL_TempEntAlloc( position, pModel );
		if ( !pTemp )
			return;
		if ( flags & TEFIRE_FLAG_ALPHA )
		{
			pTemp->entity.curstate.rendermode = kRenderTransAlpha;
			pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
			pTemp->entity.baseline.renderamt = pTemp->entity.curstate.renderamt = 128;
		}
		else if ( flags & TEFIRE_FLAG_ADDITIVE )
		{
			pTemp->entity.curstate.rendermode = kRenderTransAdd;
			pTemp->entity.curstate.renderamt = 180;
		}
		else
		{
			pTemp->entity.curstate.rendermode = kRenderNormal;
			pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
			pTemp->entity.baseline.renderamt = pTemp->entity.curstate.renderamt = 255;
		}

		pTemp->entity.curstate.framerate = RandomFloat( 0.75, 1.25 );
		time = life + RandomFloat( -0.25, 0.5 );
		pTemp->die = cl.time + time;
		if ( frameCount > 1 )
		{
			pTemp->flags |= FTENT_SPRANIMATE;
			if ( flags & TEFIRE_FLAG_LOOP )
			{
				pTemp->entity.curstate.framerate = 15;
				pTemp->flags |= FTENT_SPRANIMATELOOP;
			}
			else
				pTemp->entity.curstate.framerate = frameCount / time;
		}
		pTemp->frameMax = frameCount;
		pTemp->entity.curstate.frame = 0;
		VectorClear( pTemp->entity.baseline.origin );
		if ( (flags & TEFIRE_FLAG_ALLFLOAT) || ((flags & TEFIRE_FLAG_SOMEFLOAT) && !RandomLong( 0, 1 )) )
			pTemp->entity.baseline.origin[2] = RandomFloat( 10, 30 );
	}
}

void R_AttachTentToPlayer2( int client, struct model_s *pModel, float zoffset, float life )
{
	TEMPENTITY *pTemp;
	cl_entity_t *pent;
	vec3_t position;
	int frameCount;

	if ( client < 0 || client > cl.maxclients )
	{
		Con_Printf( "Bad client in R_AttachTentToPlayer()!\n" );
		return;
	}
	pent = &cl_entities[client];
	if ( pent->curstate.messagenum != cl.parsecount )
		return;
	VectorCopy( pent->origin, position );
	position[2] += zoffset;
	pTemp = efx.CL_TempEntAllocHigh( position, pModel );
	if ( !pTemp )
	{
		Con_Printf( "No temp ent.\n" );
		return;
	}
	pTemp->entity.curstate.rendermode = kRenderNormal;
	pTemp->entity.curstate.renderamt = 255;
	pTemp->entity.baseline.renderamt = 255;
	pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
	pTemp->entity.curstate.framerate = 1;

	pTemp->clientIndex = client;
	pTemp->tentOffset[0] = 0;
	pTemp->tentOffset[1] = 0;
	pTemp->tentOffset[2] = zoffset;
	pTemp->die = cl.time + life;
	pTemp->flags |= FTENT_PERSIST | FTENT_PLYRATTACHMENT;
	if ( pTemp->entity.model->type == mod_sprite )
	{
		frameCount = ModelFrameCount( pModel );
		pTemp->flags |= FTENT_SPRANIMATE | FTENT_SPRANIMATELOOP;
		pTemp->entity.curstate.framerate = 10;
		pTemp->frameMax = frameCount;
	}
	else
		pTemp->frameMax = 0;
	pTemp->entity.curstate.frame = 0;
}

void R_AttachTentToPlayer( int client, int modelIndex, float zoffset, float life )
{
	model_t *pModel;
	pModel = CL_GetModelByIndex( modelIndex );
	if ( !pModel )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return;
	}
	R_AttachTentToPlayer2( client, pModel, zoffset, life );
}

void R_KillAttachedTents( int client )
{
	TEMPENTITY *pTemp;
	if ( client < 0 || client > cl.maxclients )
	{
		Con_Printf( "Bad client in R_KillAttachedTents()!\n" );
		return;
	}
	for ( pTemp = gpTempEntActive; pTemp; pTemp = pTemp->next )
	{
		if ( (pTemp->flags & FTENT_PLYRATTACHMENT) && pTemp->clientIndex == client )
			pTemp->die = cl.time;
	}
}

void R_SparkEffect( float *pos, int count, int velocityMin, int velocityMax )
{
	efx.R_SparkStreaks( pos, count, velocityMin, velocityMax );
	efx.R_RicochetSprite( pos, cl_sprite_ricochet, 0.1, RandomFloat( 0.5, 1.0 ) );
}

void R_FunnelSprite( float *org, int modelIndex, int reverse )
{
	TEMPENTITY *pTemp;
	int i, j;
	float flDist, vel;
	vec3_t dir, dest;
	model_t *model;
	int frameCount;

	if ( !modelIndex )
	{
		Con_Printf( "No modelindex for funnel!!\n" );
		return;
	}
	model = CL_GetModelByIndex( modelIndex );
	if ( !model )
	{
		Con_Printf( "No model %d!\n", modelIndex );
		return;
	}
	frameCount = ModelFrameCount( model );
	for ( i = -256; i <= 256; i += 64 )
	{
		for ( j = -256; j <= 256; j += 64 )
		{
			pTemp = efx.CL_TempEntAlloc( org, model );
			if ( !pTemp )
				return;
			if ( reverse )
			{
				VectorCopy( org, pTemp->entity.origin );
				dest[0] = org[0] + i;
				dest[1] = org[1] + j;
				dest[2] = org[2] + RandomFloat( 100, 800 );
				VectorSubtract( dest, pTemp->entity.origin, dir );
				vel = dest[2] / 8;
			}
			else
			{
				pTemp->entity.origin[0] = org[0] + i;
				pTemp->entity.origin[1] = org[1] + j;
				pTemp->entity.origin[2] = org[2] + RandomFloat( 100, 800 );
				VectorSubtract( org, pTemp->entity.origin, dir );
				vel = pTemp->entity.origin[2] / 8;
			}
			pTemp->frameMax = frameCount;
			pTemp->entity.curstate.framerate = 10;
			pTemp->entity.curstate.rendermode = kRenderGlow;
			pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
			pTemp->entity.curstate.renderamt = 200;
			pTemp->entity.baseline.renderamt = 200;
			pTemp->entity.curstate.framerate = RandomFloat( 0.1, 0.4 );
			pTemp->flags = FTENT_FADEOUT | FTENT_ROTATE;
			flDist = VectorNormalize( dir );
			if ( vel < 64 )
				vel = 64;
			vel += RandomFloat( 64, 128 );
			VectorScale( dir, vel, pTemp->entity.baseline.origin );
			pTemp->fadeSpeed = 2;
			pTemp->die = cl.time + (flDist / vel - 0.5);
		}
	}
}

void R_RicochetSprite( float *pos, model_t *pmodel, float duration, float scale )
{
	TEMPENTITY *pTemp = efx.CL_TempEntAlloc( pos, pmodel );
	if ( !pTemp )
		return;
	pTemp->entity.curstate.rendermode = kRenderGlow;
	pTemp->entity.curstate.scale = scale;
	pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
	pTemp->entity.baseline.renderamt = pTemp->entity.curstate.renderamt = 200;
	pTemp->flags = FTENT_FADEOUT;
	VectorClear( pTemp->entity.baseline.origin );
	VectorCopy( pos, pTemp->entity.origin );
	pTemp->fadeSpeed = 8;
	pTemp->die = cl.time;
	pTemp->entity.curstate.frame = 0;
	pTemp->entity.angles[2] = RandomLong( 0, 7 ) * 45;
}

void R_RocketFlare( float *pos )
{
	TEMPENTITY *pTemp;
	int frameCount;

	if ( cl.time == cl.oldtime )
		return;
	frameCount = ModelFrameCount( cl_sprite_glow );
	pTemp = efx.CL_TempEntAlloc( pos, cl_sprite_glow );
	if ( !pTemp )
		return;
	pTemp->frameMax = frameCount;
	pTemp->entity.curstate.rendermode = kRenderGlow;
	pTemp->entity.curstate.renderamt = 255;
	pTemp->entity.curstate.renderfx = kRenderFxNoDissipation;
	pTemp->entity.curstate.framerate = 1;
	VectorCopy( pos, pTemp->entity.origin );
	pTemp->die = cl.time + 0.01;
	pTemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
}

void R_BloodSprite( vec_t *org, int colorindex, int modelIndex, int modelIndex2, float size )
{
	int i, splatter;
	TEMPENTITY *pTemp;
	model_t *model, *model2;
	int frameCount, frameCount2;
	unsigned int impactindex, spatterindex;
	color24 impactcolor, splattercolor;

	impactindex = colorindex + RandomLong( 1, 3 );
	spatterindex = impactindex - 1;
	impactcolor.r = host_basepal[impactindex * 4 + 2];
	impactcolor.g = host_basepal[impactindex * 4 + 1];
	impactcolor.b = host_basepal[impactindex * 4];
	splattercolor.r = host_basepal[spatterindex * 4 + 2];
	splattercolor.g = host_basepal[spatterindex * 4 + 1];
	splattercolor.b = host_basepal[spatterindex * 4];

	if ( modelIndex2 && (model2 = CL_GetModelByIndex( modelIndex2 )) )
	{
		frameCount2 = ModelFrameCount( model2 );
		splatter = RandomLong( 1, 8 ) + RandomLong( 1, 8 ) + size;
		for ( i = 0; i < splatter; ++i )
		{
			pTemp = efx.CL_TempEntAlloc( org, model2 );
			if ( !pTemp )
				continue;
			pTemp->entity.curstate.rendermode = kRenderNormal;
			pTemp->entity.curstate.renderfx = kRenderFxClampMinScale;
			pTemp->entity.curstate.renderamt = pTemp->entity.baseline.renderamt = 250;
			pTemp->entity.curstate.scale = RandomFloat( size / 15.0, size / 25.0 );
			pTemp->flags = FTENT_COLLIDEWORLD | FTENT_SLOWGRAVITY | FTENT_ROTATE;
			pTemp->entity.curstate.rendercolor = splattercolor;
			pTemp->entity.baseline.origin[0] = RandomFloat( -96, 95 );
			pTemp->entity.baseline.origin[1] = RandomFloat( -96, 95 );
			pTemp->entity.baseline.origin[2] = RandomFloat( -32, 95 );
			pTemp->entity.baseline.angles[0] = RandomFloat( -256, -255 );
			pTemp->entity.baseline.angles[1] = RandomFloat( -256, -255 );
			pTemp->entity.baseline.angles[2] = RandomFloat( -256, -255 );
			pTemp->entity.curstate.framerate = 0;
			pTemp->die = cl.time + RandomFloat( 1, 2 );
			pTemp->entity.curstate.frame = RandomLong( 1, frameCount2 - 1 );
			if ( pTemp->entity.curstate.frame > 8 )
				pTemp->entity.curstate.frame = frameCount2 - 1;
			pTemp->entity.angles[2] = RandomLong( 0, 360 );
			pTemp->bounceFactor = 0;
		}
	}

	if ( modelIndex && (model = CL_GetModelByIndex( modelIndex )) )
	{
		frameCount = ModelFrameCount( model );
		pTemp = efx.CL_TempEntAllocHigh( org, model );
		if ( !pTemp )
			return;
		pTemp->entity.curstate.rendermode = kRenderNormal;
		pTemp->entity.curstate.renderfx = kRenderFxClampMinScale;
		pTemp->entity.curstate.renderamt = pTemp->entity.baseline.renderamt = 250;
		pTemp->entity.curstate.scale = RandomFloat( size / 25.0, size / 35.0 );
		pTemp->flags = FTENT_SPRANIMATE;
		pTemp->entity.curstate.rendercolor = impactcolor;
		pTemp->entity.baseline.origin[0] = 0;
		pTemp->entity.baseline.origin[1] = 0;
		pTemp->entity.baseline.origin[2] = 0;
		pTemp->entity.curstate.framerate = 4 * frameCount;
		pTemp->die = cl.time + frameCount / pTemp->entity.curstate.framerate;
		pTemp->frameMax = frameCount;
		pTemp->entity.curstate.frame = 0;
		pTemp->entity.angles[2] = RandomLong( 0, 360 );
		pTemp->bounceFactor = 0;
	}
}

TEMPENTITY *R_DefaultSprite( float *pos, int spriteIndex, float framerate )
{
	TEMPENTITY *pTemp;
	int frameCount;
	model_t *pSprite;

	if ( cl.time == cl.oldtime )
		return NULL;
	pSprite = CL_GetModelByIndex( spriteIndex );
	if ( !spriteIndex || !pSprite || pSprite->type != mod_sprite )
	{
		Con_DPrintf( "No Sprite %d!\n", spriteIndex );
		return NULL;
	}
	frameCount = ModelFrameCount( pSprite );
	pTemp = efx.CL_TempEntAlloc( pos, pSprite );
	if ( !pTemp )
		return NULL;
	pTemp->flags |= FTENT_SPRANIMATE;
	pTemp->frameMax = frameCount;
	if ( !framerate )
		framerate = 10;
	pTemp->entity.curstate.framerate = framerate;
	pTemp->die = cl.time + frameCount / framerate;
	pTemp->entity.curstate.frame = 0;
	VectorCopy( pos, pTemp->entity.origin );
	return pTemp;
}

void R_Sprite_Smoke( TEMPENTITY *pTemp, float scale )
{
	if ( !pTemp )
		return;
	pTemp->entity.curstate.rendermode = kRenderTransAlpha;
	pTemp->entity.curstate.renderamt = 255;
	pTemp->entity.curstate.renderfx = kRenderFxNone;
	pTemp->entity.baseline.origin[2] = 30;
	pTemp->entity.curstate.rendercolor.b = pTemp->entity.curstate.rendercolor.g =
		pTemp->entity.curstate.rendercolor.r = RandomLong( 20, 35 );
	pTemp->entity.curstate.scale = scale;
	pTemp->entity.origin[2] += 20;
}

void R_Sprite_Explode( TEMPENTITY *pTemp, float scale, int flags )
{
	if ( !pTemp )
		return;
	pTemp->entity.curstate.scale = scale;
	if ( flags & TE_EXPLFLAG_NOADDITIVE )
	{
		pTemp->entity.curstate.rendermode = kRenderNormal;
		pTemp->entity.curstate.renderamt = 255;
	}
	else
	{
		pTemp->entity.curstate.renderamt = 180;
		pTemp->entity.curstate.rendermode = kRenderTransAdd;
	}
	pTemp->entity.origin[2] += 10;
	pTemp->entity.curstate.renderfx = kRenderFxNone;
	pTemp->entity.baseline.origin[2] = 8;
	pTemp->entity.curstate.rendercolor.r = 0;
	pTemp->entity.curstate.rendercolor.g = 0;
	pTemp->entity.curstate.rendercolor.b = 0;
}

void R_Sprite_WallPuff( TEMPENTITY *pTemp, float scale )
{
	if ( !pTemp )
		return;
	pTemp->entity.curstate.rendermode = kRenderTransAlpha;
	pTemp->entity.curstate.scale = scale;
	pTemp->entity.curstate.renderamt = 255;
	pTemp->entity.curstate.renderfx = kRenderFxNone;
	pTemp->entity.curstate.rendercolor.r = 0;
	pTemp->entity.curstate.rendercolor.g = 0;
	pTemp->entity.curstate.rendercolor.b = 0;
	pTemp->die = cl.time + 0.01;
	pTemp->entity.angles[2] = RandomLong( 0, 359 );
	pTemp->entity.curstate.frame = 0;
}

void R_MultiGunshot( vec_t *org, vec_t *dir, vec_t *noise, int count, int decalCount, int *decalIndices )
{
	int i, iDecal;
	float x, y, z, temp;
	vec3_t vecDir, vecEnd, vecSpread1, vecSpread2, vecSpread, vecUp, vecRight, angles;
	pmtrace_t pmtrace;

	VectorAngles( dir, angles );
	AngleVectors( angles, NULL, vecRight, vecUp );
	for ( i = 0; i < count; ++i )
	{
		do
		{
			x = RandomFloat( -0.5, 0.5 ) + RandomFloat( -0.5, 0.5 );
			y = RandomFloat( -0.5, 0.5 ) + RandomFloat( -0.5, 0.5 );
			z = x * x + y * y;
		} while ( z > 1 );

		iDecal = RandomLong( 0, decalCount - 1 );
		temp = x * noise[0];
		VectorScale( vecRight, temp, vecSpread1 );
		temp = y * noise[1];
		VectorScale( vecUp, temp, vecSpread2 );
		VectorAdd( vecSpread1, vecSpread2, vecSpread );
		VectorAdd( vecSpread, dir, vecDir );
		VectorScale( vecDir, 4096, vecEnd );
		VectorAdd( vecEnd, org, vecEnd );
		pmove->usehull = 2;
		pmtrace = PM_PlayerTrace( org, vecEnd, PM_STUDIO_IGNORE, -1 );
		if ( pmtrace.fraction != 1 )
		{
			if ( i & 2 )
				efx.R_RicochetSound( pmtrace.endpos );
			efx.R_BulletImpactParticles( pmtrace.endpos );
			if ( r_decals.value )
				efx.R_DecalShoot( efx.Draw_DecalIndex( decalIndices[iDecal] ), pmove->physents[pmtrace.ent].info, 0, pmtrace.endpos, 0 );
		}
	}
}

void R_MuzzleFlash( float *pos1, int type )
{
	TEMPENTITY *pTemp;
	int index;
	float scale;
	int frameCount;

	index = type % 10;
	index %= 3;

	scale = (type / 10) * 0.1;

	if ( !scale )
		scale = 0.5;
	frameCount = ModelFrameCount( cl_sprite_muzzleflash[index] );
	pTemp = efx.CL_TempEntAlloc( pos1, cl_sprite_muzzleflash[index] );
	if ( !pTemp )
		return;
	pTemp->entity.curstate.rendermode = kRenderTransAdd;
	pTemp->entity.curstate.renderamt = 255;
	pTemp->entity.curstate.renderfx = kRenderFxNone;
	pTemp->entity.curstate.rendercolor.r = 255;
	pTemp->entity.curstate.rendercolor.g = 255;
	pTemp->entity.curstate.rendercolor.b = 255;
	pTemp->entity.curstate.scale = scale;
	VectorCopy( pos1, pTemp->entity.origin );
	pTemp->die = cl.time + 0.01;
	pTemp->entity.curstate.frame = RandomLong( 0, frameCount - 1 );
	pTemp->frameMax = frameCount;
	VectorClear( pTemp->entity.angles );
	if ( !index )
		pTemp->entity.angles[2] = RandomLong( 0, 20 );
	else
		pTemp->entity.angles[2] = RandomLong( 0, 359 );
	AppendTEntity( &pTemp->entity );
}

void R_ParticleLine( float *start, float *end, unsigned char r, unsigned char g, unsigned char b, float life )
{
	int pcolor = R_LookupColor( r, g, b );
	PM_ParticleLine( start, end, pcolor, life, 0 );
}

void R_ParticleBox( float *mins, float *maxs, unsigned char r, unsigned char g, unsigned char b, float life )
{
	int i, pcolor;
	vec3_t mmin, mmax, origin;
	pcolor = R_LookupColor( r, g, b );
	for ( i = 0; i < 3; ++i )
	{
		origin[i] = (maxs[i] + mins[i]) * 0.5;
		mmax[i] = maxs[i] - origin[i];
		mmin[i] = mins[i] - origin[i];
	}
	PM_DrawBBox( mmin, mmax, origin, pcolor, life );
}

void CL_ParseTextMessage( void )
{
	int channel;
	client_textmessage_t *pNetMessage;

	channel = MSG_ReadByte() % MAX_NETWORK_MESSAGES;
	pNetMessage = gNetworkTextMessage + channel;
	pNetMessage->x = MSG_ReadShort() / 8192.0f;
	pNetMessage->y = MSG_ReadShort() / 8192.0f;
	pNetMessage->effect = MSG_ReadByte();
	pNetMessage->r1 = MSG_ReadByte();
	pNetMessage->g1 = MSG_ReadByte();
	pNetMessage->b1 = MSG_ReadByte();
	pNetMessage->a1 = MSG_ReadByte();
	pNetMessage->r2 = MSG_ReadByte();
	pNetMessage->g2 = MSG_ReadByte();
	pNetMessage->b2 = MSG_ReadByte();
	pNetMessage->a2 = MSG_ReadByte();
	pNetMessage->fadein = MSG_ReadWord() / 256.0f;
	pNetMessage->fadeout = MSG_ReadWord() / 256.0f;
	pNetMessage->holdtime = MSG_ReadWord() / 256.0f;
	if ( pNetMessage->effect == 2 )
		pNetMessage->fxtime = MSG_ReadWord() / 256.0f;
	pNetMessage->pName = gNetworkMessageNames[channel];
	pNetMessage->pMessage = gNetworkTextMessageBuffer[channel];
	Q_strncpy( gNetworkTextMessageBuffer[channel], MSG_ReadString(), 511 );
	gNetworkTextMessageBuffer[channel][511] = 0;
	CL_HudMessage( pNetMessage->pName );
}

void CL_ParseTEnt( void )
{
	char c;
	int type, soundtype, speed, color, iRand, entnumber;
	int modelIndex, modelIndex2;
	vec3_t pos, size, dir;
	vec3_t endpos;
	dlight_t *dl;
	int colorStart, colorLength;
	int startEnt, endEnt, startFrame, count;
	float life, r, g, b, a, frameRate;
	int flags;
	int index_array[1];
	unsigned char br, bg, bb;

	type = MSG_ReadByte();
	switch ( type )
	{
	case TE_LINE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		size[0] = MSG_ReadShort() * 0.1;
		br = MSG_ReadByte();
		bg = MSG_ReadByte();
		bb = MSG_ReadByte();
		R_ParticleLine( pos, endpos, br, bg, bb, size[0] );
		break;

	case TE_BOX:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		size[0] = MSG_ReadShort() * 0.1;
		br = MSG_ReadByte();
		bg = MSG_ReadByte();
		bb = MSG_ReadByte();
		R_ParticleBox( pos, endpos, br, bg, bb, size[0] );
		break;

	case TE_ARMOR_RICOCHET:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		size[0] = MSG_ReadByte() * 0.1;
		efx.R_RicochetSprite( pos, cl_sprite_ricochet, 0.1, size[0] );
		efx.R_RicochetSound( pos );
		break;

	case TE_STREAK_SPLASH:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		color = MSG_ReadByte();
		count = MSG_ReadShort();
		speed = MSG_ReadShort();
		iRand = MSG_ReadShort();
		efx.R_StreakSplash( pos, dir, color, count, speed, -iRand, iRand );
		break;

	case TE_SPARKS:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		efx.R_SparkEffect( pos, 8, -200, 200 );
		break;

	case TE_GUNSHOT:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		efx.R_RunParticleEffect( pos, vec3_origin, 0, 20 );
		efx.R_RicochetSound( pos );
		break;

	case TE_BSPDECAL:
	case TE_DECAL:
	case TE_DECALHIGH:
	case TE_WORLDDECAL:
	case TE_WORLDDECALHIGH:
	{
		int decalTextureIndex;

		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		modelIndex = 0;
		if ( type == TE_BSPDECAL )
		{
			flags = 1;
			decalTextureIndex = MSG_ReadShort();
		}
		else
		{
			flags = 0;
			decalTextureIndex = MSG_ReadByte();
		}
		if ( type == TE_DECAL || type == TE_DECALHIGH || type == TE_BSPDECAL )
		{
			entnumber = MSG_ReadShort();
			if ( entnumber && type == TE_BSPDECAL )
				modelIndex = MSG_ReadShort();
		}
		else
			entnumber = 0;
		if ( type == TE_DECALHIGH || type == TE_WORLDDECALHIGH )
			decalTextureIndex += 256;
		if ( entnumber >= cl.max_edicts )
			Sys_Error( "Decal: entity = %i", entnumber );
		if ( r_decals.value )
			efx.R_DecalShoot( efx.Draw_DecalIndex( decalTextureIndex ), entnumber, modelIndex, pos, flags );
		break;
	}

	case TE_PROJECTILE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		life = MSG_ReadByte();
		entnumber = MSG_ReadByte();
		efx.R_Projectile( pos, dir, modelIndex, life, entnumber, NULL );
		break;

	case TE_SPRAY:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		speed = MSG_ReadByte();
		iRand = MSG_ReadByte();
		flags = MSG_ReadByte();
		efx.R_Spray( pos, dir, modelIndex, count, speed, iRand, flags );
		break;

	case TE_PLAYERSPRITES:
	{
		int isize;

		entnumber = MSG_ReadShort();
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		isize = MSG_ReadByte();
		efx.R_PlayerSprites( entnumber, modelIndex, count, isize );
		break;
	}

	case TE_PARTICLEBURST:
	{
		int radius;

		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		radius = MSG_ReadShort();
		color = MSG_ReadByte();
		life = MSG_ReadByte() / 10.0f;
		efx.R_ParticleBurst( pos, radius, color, life );
		break;
	}

	case TE_FIREFIELD:
	{
		int radius;

		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		radius = MSG_ReadShort();
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		flags = MSG_ReadByte();
		life = MSG_ReadByte() / 10.0f;
		efx.R_FireField( pos, radius, modelIndex, count, flags, life );
		break;
	}

	case TE_PLAYERATTACHMENT:
	{
		float offset;

		entnumber = MSG_ReadByte();
		offset = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		life = MSG_ReadShort() / 10.0f;
		efx.R_AttachTentToPlayer( entnumber, modelIndex, offset, life );
		break;
	}

	case TE_KILLPLAYERATTACHMENTS:
		entnumber = MSG_ReadByte();
		efx.R_KillAttachedTents( entnumber );
		break;

	case TE_MULTIGUNSHOT:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message ) / 10.0f;
		dir[1] = MSG_ReadCoord( &net_message ) / 10.0f;
		dir[2] = MSG_ReadCoord( &net_message ) / 10.0f;
		size[0] = MSG_ReadCoord( &net_message );
		size[1] = MSG_ReadCoord( &net_message );
		size[0] /= 100.0;
		size[1] /= 100.0;
		size[2] = 0;
		count = MSG_ReadByte();
		index_array[0] = MSG_ReadByte();
		efx.R_MultiGunshot( pos, dir, size, count, 1, index_array );
		break;

	case TE_USERTRACER:
	{
		float length;

		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		life = MSG_ReadByte() / 10.0f;
		color = MSG_ReadByte();
		length = MSG_ReadByte() / 10.0f;
		efx.R_UserTracerParticle( pos, dir, life, color, length, 0, NULL );
		break;
	}

	case TE_PLAYERDECAL:
	{
		int decalTextureIndex, playernum;
		customization_t *pCust;
		texture_t *pTexture;

		playernum = MSG_ReadByte() - 1;
		pCust = NULL;
		if ( playernum >= 0 && playernum < 32 )
			pCust = cl.players[playernum].customdata.pNext;
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		entnumber = MSG_ReadShort();
		decalTextureIndex = MSG_ReadByte();
		if ( entnumber >= cl.max_edicts )
			Sys_Error( "Decal: entity = %i", entnumber );
		pTexture = NULL;
		if ( pCust && pCust->pBuffer && pCust->pInfo && (pCust->resource.ucFlags & RES_CUSTOM) &&
			pCust->resource.type == t_decal && pCust->bTranslated )
		{
			decalTextureIndex = min( decalTextureIndex, ((cachewad_t *)pCust->pInfo)->lumpCount - 1 );
			pCust->nUserData1 = decalTextureIndex;
			pTexture = Draw_CustomCacheGet( pCust->pInfo, pCust->pBuffer, pCust->resource.nDownloadSize, decalTextureIndex );
		}

		if ( r_decals.value )
		{
			if ( pCust )
			{
				if ( pTexture )
					R_CustomDecalShoot( pTexture, playernum, entnumber, 0, pos, 4 );
			}
			else
				efx.R_DecalShoot( efx.Draw_DecalIndex( decalTextureIndex ), entnumber, 0, pos, 4 );
		}
		break;
	}

	case TE_GUNSHOTDECAL:
	{
		int decalTextureIndex;

		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		entnumber = MSG_ReadShort();
		decalTextureIndex = MSG_ReadByte();
		efx.R_BulletImpactParticles( pos );
		iRand = RandomLong( 0, 0x7fff );
		if ( iRand < 0x7fff / 2 )
		{
			switch ( iRand % 5 )
			{
			case 0: S_StartDynamicSound( -1, 0, cl_sfx_ric1, pos, 1, 1, 0, 100 ); break;
			case 1: S_StartDynamicSound( -1, 0, cl_sfx_ric2, pos, 1, 1, 0, 100 ); break;
			case 2: S_StartDynamicSound( -1, 0, cl_sfx_ric3, pos, 1, 1, 0, 100 ); break;
			case 3: S_StartDynamicSound( -1, 0, cl_sfx_ric4, pos, 1, 1, 0, 100 ); break;
			case 4: S_StartDynamicSound( -1, 0, cl_sfx_ric5, pos, 1, 1, 0, 100 ); break;
			}
		}
		if ( entnumber >= cl.max_edicts )
			Sys_Error( "Decal: entity = %i", entnumber );
		if ( r_decals.value )
			efx.R_DecalShoot( efx.Draw_DecalIndex( decalTextureIndex ), entnumber, 0, pos, 0 );
		break;
	}

	case TE_TRACER:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		efx.R_TracerEffect( pos, endpos );
		break;

	case TE_LIGHTNING:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		life = (float)MSG_ReadByte() * 0.1;
		size[0] = MSG_ReadByte();
		size[1] = MSG_ReadByte();
		modelIndex = MSG_ReadShort();
		efx.R_BeamLightning( pos, endpos, modelIndex, life, size[0] * 0.1, size[1] * 0.01, 0.6, 3.5 );
		break;

	case TE_BEAMPOINTS:
	case TE_BEAMENTPOINT:
	case TE_BEAMENTS:
		if ( type == TE_BEAMENTS )
		{
			startEnt = MSG_ReadShort();
			endEnt = MSG_ReadShort();
		}
		else
		{
			if ( type == TE_BEAMENTPOINT )
				startEnt = MSG_ReadShort();
			else
			{
				pos[0] = MSG_ReadCoord( &net_message );
				pos[1] = MSG_ReadCoord( &net_message );
				pos[2] = MSG_ReadCoord( &net_message );
			}
			endpos[0] = MSG_ReadCoord( &net_message );
			endpos[1] = MSG_ReadCoord( &net_message );
			endpos[2] = MSG_ReadCoord( &net_message );
		}
		modelIndex = MSG_ReadShort();
		startFrame = MSG_ReadByte();
		frameRate = (float)(unsigned int)MSG_ReadByte() * 0.1;
		life = (float)(unsigned int)MSG_ReadByte() * 0.1;
		size[0] = (unsigned int)MSG_ReadByte();
		size[1] = MSG_ReadByte();
		r = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		g = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		b = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		a = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		speed = (float)MSG_ReadByte() * 0.1;
		if ( type == TE_BEAMENTS )
			efx.R_BeamEnts( startEnt, endEnt, modelIndex, life, size[0] * 0.1, size[1] * 0.01, a, speed, startFrame, frameRate, r, g, b );
		else if ( type == TE_BEAMENTPOINT )
			efx.R_BeamEntPoint( startEnt, endpos, modelIndex, life, size[0] * 0.1, size[1] * 0.01, a, speed, startFrame, frameRate, r, g, b );
		else if ( type == TE_BEAMPOINTS )
			efx.R_BeamPoints( pos, endpos, modelIndex, life, size[0] * 0.1, size[1] * 0.01, a, speed, startFrame, frameRate, r, g, b );
		break;

	case TE_BEAMTORUS:
	case TE_BEAMDISK:
	case TE_BEAMCYLINDER:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		startFrame = MSG_ReadByte();
		frameRate = (float)(unsigned int)MSG_ReadByte() * 0.1;
		life = (float)(unsigned int)MSG_ReadByte() * 0.1;
		size[0] = (unsigned int)MSG_ReadByte();
		size[1] = MSG_ReadByte();
		r = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		g = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		b = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		a = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		speed = (float)MSG_ReadByte() * 0.1;
		efx.R_BeamCirclePoints( type, pos, endpos, modelIndex, life, size[0], size[1] * 0.01, a, speed, startFrame, frameRate, r, g, b );
		break;

	case TE_BEAMRING:
		startEnt = MSG_ReadShort();
		endEnt = MSG_ReadShort();
		modelIndex = MSG_ReadShort();
		startFrame = MSG_ReadByte();
		frameRate = (float)(unsigned int)MSG_ReadByte() * 0.1;
		life = (float)(unsigned int)MSG_ReadByte() * 0.1;
		size[0] = (unsigned int)MSG_ReadByte();
		size[1] = MSG_ReadByte();
		r = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		g = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		b = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		a = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		speed = (float)MSG_ReadByte() * 0.1;
		efx.R_BeamRing( startEnt, endEnt, modelIndex, life, size[0] * 0.1, size[1] * 0.01, a, speed, startFrame, frameRate, r, g, b );
		break;

	case TE_SMOKE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		size[0] = MSG_ReadByte() * 0.1;
		size[1] = MSG_ReadByte();
		efx.R_Sprite_Smoke( R_DefaultSprite( pos, modelIndex, size[1] ), size[0] );
		break;

	case TE_EXPLOSION:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		size[0] = MSG_ReadByte() * 0.1;
		size[1] = MSG_ReadByte();
		flags = MSG_ReadByte();
		if ( size[0] )
		{
			efx.R_Sprite_Explode( R_DefaultSprite( pos, modelIndex, size[1] ), size[0], flags );
			if ( !(flags & TE_EXPLFLAG_NOPARTICLES) )
				efx.R_FlickerParticles( pos );
			if ( !(flags & TE_EXPLFLAG_NODLIGHTS) )
			{
				dl = efx.CL_AllocDlight( 0 );
				VectorCopy( pos, dl->origin );
				dl->radius = 200;
				dl->color.r = dl->color.g = 250;
				dl->color.b = 150;
				dl->die = cl.time + 0.01;
				dl->decay = 800;
				dl = efx.CL_AllocDlight( 0 );
				VectorCopy( pos, dl->origin );
				dl->radius = 150;
				dl->color.r = 255;
				dl->color.g = 190;
				dl->color.b = 40;
				dl->die = cl.time + 1.0;
				dl->decay = 200;
			}
		}
		if ( !(flags & TE_EXPLFLAG_NOSOUND) )
		{
			switch ( RandomLong( 0, 2 ) )
			{
			case 0: S_StartDynamicSound( -1, 0, cl_sfx_r_exp1, pos, 1, 0.3, 0, 100 ); break;
			case 1: S_StartDynamicSound( -1, 0, cl_sfx_r_exp2, pos, 1, 0.3, 0, 100 ); break;
			case 2: S_StartDynamicSound( -1, 0, cl_sfx_r_exp3, pos, 1, 0.3, 0, 100 ); break;
			}
		}
		break;

	case TE_SPRITE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		size[0] = MSG_ReadByte() * 0.1;
		a = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		efx.R_TempSprite( pos, vec3_origin, size[0], modelIndex, kRenderTransAdd, kRenderFxNone, a, 0, FTENT_SPRANIMATE );
		break;

	case TE_GLOWSPRITE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		life = (float)(unsigned int)MSG_ReadByte() * 0.1;
		size[0] = MSG_ReadByte() * 0.1;
		a = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		efx.R_TempSprite( pos, vec3_origin, size[0], modelIndex, kRenderGlow, kRenderFxNoDissipation, a, life, FTENT_FADEOUT );
		break;

	case TE_TAREXPLOSION:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		efx.R_BlobExplosion( pos );
		S_StartDynamicSound( -1, 0, cl_sfx_r_exp1, pos, 1, 1, 0, 100 );
		break;

	case TE_LAVASPLASH:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		efx.R_LavaSplash( pos );
		break;

	case TE_TELEPORT:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		efx.R_TeleportSplash( pos );
		break;

	case TE_EXPLOSION2:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		colorStart = MSG_ReadByte();
		colorLength = MSG_ReadByte();
		efx.R_ParticleExplosion2( pos, colorStart, colorLength );
		dl = efx.CL_AllocDlight( 0 );
		VectorCopy( pos, dl->origin );
		dl->radius = 350;
		dl->die = cl.time + 0.5;
		dl->decay = 300;
		S_StartDynamicSound( -1, 0, cl_sfx_r_exp1, pos, 1, 0.6, 0, 100 );
		break;

	case TE_LARGEFUNNEL:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		flags = MSG_ReadShort();
		efx.R_LargeFunnel( pos, flags );
		efx.R_FunnelSprite( pos, modelIndex, flags );
		break;

	case TE_SHOWLINE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		efx.R_ShowLine( pos, endpos );
		break;

	case TE_BEAMSPRITE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		modelIndex2 = MSG_ReadShort();
		efx.R_BeamPoints( pos, endpos, modelIndex, 0.01, 0.4, 0, RandomFloat( 0.5, 0.655 ), 5, 0, 0, 1, 0, 0 );
		efx.R_TempSprite( endpos, vec3_origin, 0.1, modelIndex2, kRenderTransAdd, kRenderFxNone, 0.35, 0.01, 0 );
		break;

	case TE_BLOODSTREAM:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		color = MSG_ReadByte();
		speed = MSG_ReadByte();
		if ( CL_ShowTEBlood() )
			efx.R_BloodStream( pos, dir, color, speed );
		break;

	case TE_BLOOD:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		color = MSG_ReadByte();
		speed = MSG_ReadByte();
		if ( CL_ShowTEBlood() )
			efx.R_Blood( pos, dir, color, speed );
		break;

	case TE_BLOODSPRITE:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		modelIndex2 = MSG_ReadShort();
		color = MSG_ReadByte();
		size[0] = MSG_ReadByte();
		if ( CL_ShowTEBlood() )
			efx.R_BloodSprite( pos, color, modelIndex, modelIndex2, size[0] );
		break;

	case TE_FIZZ:
		entnumber = MSG_ReadShort();
		if ( entnumber >= cl.max_edicts )
			Sys_Error( "Bubble: entity = %i", entnumber );
		modelIndex = MSG_ReadShort();
		efx.R_FizzEffect( &cl_entities[entnumber], modelIndex, MSG_ReadByte() );
		break;

	case TE_MODEL:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		endpos[0] = 0;
		endpos[1] = MSG_ReadAngle();
		endpos[2] = 0;
		modelIndex = MSG_ReadShort();
		soundtype = MSG_ReadByte();
		efx.R_TempModel( pos, dir, endpos, (float)MSG_ReadByte() * 0.1, modelIndex, soundtype );
		break;

	case TE_EXPLODEMODEL:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		count = MSG_ReadShort();
		efx.R_TempSphereModel( pos, dir[0], (float)MSG_ReadByte() * 0.1, count, modelIndex );
		break;

	case TE_BREAKMODEL:
	{
		float flTime;

		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		size[0] = MSG_ReadCoord( &net_message );
		size[1] = MSG_ReadCoord( &net_message );
		size[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		iRand = MSG_ReadByte();
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		flTime = (float)MSG_ReadByte() * 0.1;
		c = MSG_ReadByte();
		efx.R_BreakModel( pos, size, dir, iRand * 10.0, flTime, count, modelIndex, c );
		break;
	}

	case TE_IMPLOSION:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		size[0] = MSG_ReadByte();
		size[1] = MSG_ReadByte();
		size[2] = MSG_ReadByte() / 10.0;
		efx.R_Implosion( pos, size[0], size[1], size[2] );
		break;

	case TE_SPRITETRAIL:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		life = (float)(unsigned int)MSG_ReadByte() * 0.1;
		size[0] = (unsigned int)MSG_ReadByte();
		if ( size[0] )
			size[0] *= 0.1;
		else
			size[0] = 1;
		size[1] = MSG_ReadByte() * 10.0;
		speed = MSG_ReadByte() * 10.0;
		efx.R_Sprite_Trail( type, pos, endpos, modelIndex, count, life, size[0], size[1], 255, speed );
		break;

	case TE_BEAMFOLLOW:
		startEnt = MSG_ReadShort();
		modelIndex = MSG_ReadShort();
		life = (float)(unsigned int)MSG_ReadByte() * 0.1;
		size[0] = (unsigned int)MSG_ReadByte();
		r = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		g = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		b = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		a = (float)(unsigned int)MSG_ReadByte() * (1.0 / 255.0);
		efx.R_BeamFollow( startEnt, modelIndex, life, size[0], r, g, b, a );
		break;

	case TE_DLIGHT:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dl = efx.CL_AllocDlight( 0 );
		VectorCopy( pos, dl->origin );
		dl->radius = MSG_ReadByte() * 10;
		dl->color.r = MSG_ReadByte();
		dl->color.g = MSG_ReadByte();
		dl->color.b = MSG_ReadByte();
		dl->die = cl.time + MSG_ReadByte() * 0.1;
		dl->decay = MSG_ReadByte() * 10;
		break;

	case TE_ELIGHT:
		entnumber = MSG_ReadShort();
		dl = efx.CL_AllocElight( entnumber );
		dl->origin[0] = MSG_ReadCoord( &net_message );
		dl->origin[1] = MSG_ReadCoord( &net_message );
		dl->origin[2] = MSG_ReadCoord( &net_message );
		dl->radius = MSG_ReadCoord( &net_message );
		dl->color.r = MSG_ReadByte();
		dl->color.g = MSG_ReadByte();
		dl->color.b = MSG_ReadByte();
		life = MSG_ReadByte() * 0.1;
		dl->die = cl.time + life;
		dl->decay = MSG_ReadCoord( &net_message );
		if ( life )
			dl->decay /= life;
		break;

	case TE_KILLBEAM:
		entnumber = MSG_ReadShort();
		efx.R_BeamKill( entnumber );
		break;

	case TE_SPRITE_SPRAY:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		dir[0] = MSG_ReadCoord( &net_message );
		dir[1] = MSG_ReadCoord( &net_message );
		dir[2] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		speed = MSG_ReadByte() * 2;
		iRand = MSG_ReadByte();
		efx.R_Sprite_Spray( pos, dir, modelIndex, count, speed, iRand );
		break;

	case TE_BUBBLES:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		size[0] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		size[1] = MSG_ReadCoord( &net_message );
		efx.R_Bubbles( pos, endpos, size[0], modelIndex, count, size[1] );
		break;

	case TE_BUBBLETRAIL:
		pos[0] = MSG_ReadCoord( &net_message );
		pos[1] = MSG_ReadCoord( &net_message );
		pos[2] = MSG_ReadCoord( &net_message );
		endpos[0] = MSG_ReadCoord( &net_message );
		endpos[1] = MSG_ReadCoord( &net_message );
		endpos[2] = MSG_ReadCoord( &net_message );
		size[0] = MSG_ReadCoord( &net_message );
		modelIndex = MSG_ReadShort();
		count = MSG_ReadByte();
		size[1] = MSG_ReadCoord( &net_message );
		efx.R_BubbleTrail( pos, endpos, size[0], modelIndex, count, size[1] );
		break;

	case TE_TEXTMESSAGE:
		CL_ParseTextMessage();
		break;

	default:
		Sys_Error( "CL_ParseTEnt: bad type" );
	}
}

void CL_TempEntInit( void )
{
	int i;

	Q_memset( gTempEnts, 0, sizeof( gTempEnts ) );
	for ( i = 0; i < MAX_TEMPENTS - 1; i++ )
		gTempEnts[i].next = &gTempEnts[i + 1];
	gTempEnts[MAX_TEMPENTS - 1].next = NULL;
	gpTempEntFree = gTempEnts;
	gpTempEntActive = NULL;
}

void CL_TempEntPrepare( TEMPENTITY *pTemp, model_t *model )
{
	Q_memset( &pTemp->entity, 0, sizeof( pTemp->entity ) );
	pTemp->flags = 0;
	pTemp->entity.curstate.colormap = 0;
	pTemp->die = cl.time + 0.75;
	pTemp->entity.model = model;
	pTemp->entity.curstate.rendermode = kRenderNormal;
	pTemp->entity.curstate.renderfx = kRenderFxNone;
	pTemp->fadeSpeed = 0.5;
	pTemp->hitSound = 0;
	pTemp->clientIndex = -1;
	pTemp->bounceFactor = 1.0;
	pTemp->hitcallback = NULL;
	pTemp->callback = NULL;
}

TEMPENTITY *CL_TempEntAlloc( vec_t *org, model_t *model )
{
	TEMPENTITY *pTemp;
	if ( !gpTempEntFree )
	{
		Con_DPrintf( "Overflow %d temporary ents!\n", MAX_TEMPENTS );
		return NULL;
	}
	if ( !model )
	{
		Con_DPrintf( "efx.CL_TempEntAlloc: No model\n" );
		return NULL;
	}
	pTemp = gpTempEntFree;
	gpTempEntFree = pTemp->next;
	CL_TempEntPrepare( pTemp, model );
	pTemp->priority = TENTPRIORITY_LOW;
	VectorCopy( org, pTemp->entity.origin );
	pTemp->next = gpTempEntActive;
	gpTempEntActive = pTemp;
	return pTemp;
}

TEMPENTITY *CL_TempEntAllocNoModel( vec_t *org )
{
	TEMPENTITY *pTemp;
	if ( !gpTempEntFree )
	{
		Con_DPrintf( "Overflow %d temporary ents!\n", MAX_TEMPENTS );
		return NULL;
	}
	pTemp = gpTempEntFree;
	gpTempEntFree = pTemp->next;
	CL_TempEntPrepare( pTemp, NULL );
	pTemp->priority = TENTPRIORITY_LOW;
	pTemp->flags = FTENT_NOMODEL;
	VectorCopy( org, pTemp->entity.origin );
	pTemp->next = gpTempEntActive;
	gpTempEntActive = pTemp;
	return pTemp;
}

TEMPENTITY *CL_TempEntAllocHigh( vec_t *org, model_t *model )
{
	TEMPENTITY *pTemp, *pActive;

	if ( !model )
	{
		Con_DPrintf( "temporary ent model invalid\n" );
		return NULL;
	}
	if ( gpTempEntFree )
	{
		pTemp = gpTempEntFree;
		gpTempEntFree = pTemp->next;
		pTemp->next = gpTempEntActive;
		gpTempEntActive = pTemp;
	}
	else
	{
		for ( pActive = gpTempEntActive; pActive; pActive = pActive->next )
			if ( pActive->priority == TENTPRIORITY_LOW )
				break;
		if ( !pActive )
		{
			Con_DPrintf( "Couldn't alloc a high priority TENT!\n" );
			return NULL;
		}
		pTemp = pActive;
	}
	CL_TempEntPrepare( pTemp, model );
	pTemp->priority = TENTPRIORITY_HIGH;
	VectorCopy( org, pTemp->entity.origin );
	return pTemp;
}

void CL_TempEntPlaySound( TEMPENTITY *pTemp, float damp )
{
	sfx_t *rgsfx[6];
	int i = -1;
	float fvol;
	int fShell = 0;
	int zvel;

	Q_memset( rgsfx, 0, sizeof( rgsfx ) );
	switch ( pTemp->hitSound )
	{
	case BOUNCE_GLASS:
		rgsfx[0] = cl_sfx_glass1;
		rgsfx[1] = cl_sfx_glass2;
		rgsfx[2] = cl_sfx_glass3;
		i = 3;
		fvol = 0.8f;
		break;
	case BOUNCE_METAL:
		rgsfx[0] = cl_sfx_metal1;
		rgsfx[1] = cl_sfx_metal2;
		rgsfx[2] = cl_sfx_metal3;
		i = 3;
		fvol = 0.8f;
		break;
	case BOUNCE_FLESH:
		rgsfx[0] = cl_sfx_flesh1;
		rgsfx[1] = cl_sfx_flesh2;
		rgsfx[2] = cl_sfx_flesh3;
		rgsfx[3] = cl_sfx_flesh4;
		rgsfx[4] = cl_sfx_flesh5;
		rgsfx[5] = cl_sfx_flesh6;
		i = 6;
		fvol = 0.8f;
		break;
	case BOUNCE_WOOD:
		rgsfx[0] = cl_sfx_wood1;
		rgsfx[1] = cl_sfx_wood2;
		rgsfx[2] = cl_sfx_wood3;
		i = 3;
		fvol = 0.8f;
		break;
	case BOUNCE_SHRAP:
		rgsfx[0] = cl_sfx_ric1;
		rgsfx[1] = cl_sfx_ric2;
		rgsfx[2] = cl_sfx_ric3;
		rgsfx[3] = cl_sfx_ric4;
		rgsfx[4] = cl_sfx_ric5;
		i = 5;
		fvol = 0.8f;
		break;
	case BOUNCE_SHOTSHELL:
		rgsfx[0] = cl_sfx_sshell1;
		rgsfx[1] = cl_sfx_sshell2;
		rgsfx[2] = cl_sfx_sshell3;
		i = 3;
		fShell = 1;
		fvol = 0.5f;
		break;
	case BOUNCE_SHELL:
		rgsfx[0] = cl_sfx_pl_shell1;
		rgsfx[1] = cl_sfx_pl_shell2;
		rgsfx[2] = cl_sfx_pl_shell3;
		i = 3;
		fShell = 1;
		fvol = 0.8f;
		break;
	case BOUNCE_CONCRETE:
		rgsfx[0] = cl_sfx_concrete1;
		rgsfx[1] = cl_sfx_concrete2;
		rgsfx[2] = cl_sfx_concrete3;
		i = 3;
		fvol = 0.8f;
		break;
	default:
		return;
	}

	zvel = abs( (int)pTemp->entity.baseline.origin[2] );
	if ( fShell )
	{
		if ( zvel < 200 && RandomLong( 0, 3 ) )
			return;
	}
	else if ( RandomLong( 0, 5 ) )
		return;

	if ( damp > 0 )
	{
		int pitch;

		if ( fShell )
			fvol *= min( 1.0, zvel / 350.0 );
		else
			fvol *= min( 1.0, zvel / 450.0 );

		if ( RandomLong( 0, 3 ) || fShell )
			pitch = 100;
		else
			pitch = RandomLong( 90, 124 );

		S_StartDynamicSound( -1, 0, rgsfx[RandomLong( 0, i - 1 )], pTemp->entity.origin, fvol, 1, 0, pitch );
	}
}

int CL_AddVisibleEntity( cl_entity_t *pEntity )
{
	int i;
	vec3_t mins, maxs;

	if ( !pEntity->model )
		return 0;
	for ( i = 0; i < 3; ++i )
	{
		mins[i] = pEntity->model->mins[i] + pEntity->origin[i];
		maxs[i] = pEntity->model->maxs[i] + pEntity->origin[i];
	}
	if ( !PVSNode( cl.worldmodel->nodes, mins, maxs ) )
		return 0;
	VectorCopy( pEntity->angles, pEntity->curstate.angles );
	VectorCopy( pEntity->angles, pEntity->latched.prevangles );
	ClientDLL_AddEntity( ET_TEMPENTITY, pEntity );
	return 1;
}

void CL_TempEntUpdate( void )
{
	double frametime;
	if ( !cl.worldmodel )
		return;
	frametime = cl.time - cl.oldtime;
	ClientDLL_TempEntUpdate( frametime, cl.time, movevars.gravity, &gpTempEntFree, &gpTempEntActive,
		CL_AddVisibleEntity, CL_TempEntPlaySound );
}

int CL_FxBlend( cl_entity_t *ent )
{
	int blend;
	float offset;

	offset = ent->curstate.number * 363.0;

	switch ( ent->curstate.renderfx )
	{
	case kRenderFxPulseSlowWide:
		blend = ent->curstate.renderamt + 64 * sin( cl.time * 2 + offset );
		break;
	case kRenderFxPulseFastWide:
		blend = ent->curstate.renderamt + 64 * sin( cl.time * 8 + offset );
		break;
	case kRenderFxPulseSlow:
		blend = ent->curstate.renderamt + 16 * sin( cl.time * 2 + offset );
		break;
	case kRenderFxPulseFast:
		blend = ent->curstate.renderamt + 16 * sin( cl.time * 8 + offset );
		break;
	case kRenderFxFadeSlow:
		if ( ent->curstate.renderamt > 0 )
			ent->curstate.renderamt--;
		else
			ent->curstate.renderamt = 0;
		blend = ent->curstate.renderamt;
		break;
	case kRenderFxFadeFast:
		if ( ent->curstate.renderamt >= 4 )
			ent->curstate.renderamt -= 4;
		else
			ent->curstate.renderamt = 0;
		blend = ent->curstate.renderamt;
		break;
	case kRenderFxSolidSlow:
		if ( ent->curstate.renderamt < 255 )
			ent->curstate.renderamt++;
		else
			ent->curstate.renderamt = 255;
		blend = ent->curstate.renderamt;
		break;
	case kRenderFxSolidFast:
		if ( ent->curstate.renderamt <= 251 )
			ent->curstate.renderamt += 4;
		else
			ent->curstate.renderamt = 255;
		blend = ent->curstate.renderamt;
		break;
	case kRenderFxStrobeSlow:
		blend = 20 * sin( cl.time * 4 + offset );
		if ( blend < 0 )
			blend = 0;
		else
			blend = ent->curstate.renderamt;
		break;
	case kRenderFxStrobeFast:
		blend = 20 * sin( cl.time * 16 + offset );
		if ( blend < 0 )
			blend = 0;
		else
			blend = ent->curstate.renderamt;
		break;
	case kRenderFxStrobeFaster:
		blend = 20 * sin( cl.time * 36 + offset );
		if ( blend < 0 )
			blend = 0;
		else
			blend = ent->curstate.renderamt;
		break;
	case kRenderFxFlickerSlow:
		blend = 20 * (sin( cl.time * 2 ) + sin( cl.time * 17 + offset ));
		if ( blend < 0 )
			blend = 0;
		else
			blend = ent->curstate.renderamt;
		break;
	case kRenderFxFlickerFast:
		blend = 20 * (sin( cl.time * 16 ) + sin( cl.time * 23 + offset ));
		if ( blend < 0 )
			blend = 0;
		else
			blend = ent->curstate.renderamt;
		break;
	case kRenderFxDistort:
	case kRenderFxHologram:
	{
		vec3_t tmp;
		float dist;

		VectorSubtract( ent->origin, r_origin, tmp );
		dist = DotProduct( tmp, vpn );
		if ( ent->curstate.renderfx == kRenderFxDistort )
			dist = 1;
		if ( dist <= 0 )
		{
			blend = 0;
			break;
		}
		ent->curstate.renderamt = 180;
		if ( dist <= 100 )
			blend = ent->curstate.renderamt;
		else
			blend = (1.0 - (dist - 100) * 0.0025) * ent->curstate.renderamt;
		blend += RandomLong( -32, 31 );
		break;
	}
	default:
		blend = ent->curstate.renderamt;
		break;
	}
	if ( blend > 255 )
		return 255;
	if ( blend < 0 )
		return 0;
	return blend;
}

void CL_FxTransform(cl_entity_t *ent, float (*transform)[4])
{
	switch ( ent->curstate.renderfx )
	{
	case kRenderFxDistort:
	case kRenderFxHologram:
		if ( !RandomLong( 0, 49 ) )
		{
			int axis = RandomLong( 0, 1 );
			if ( axis == 1 )
				axis = 2;
			VectorScale( transform[axis], RandomFloat( 1, 1.484 ), transform[axis] );
		}
		else if ( !RandomLong( 0, 49 ) )
		{
			float offset;
			int axis = RandomLong( 0, 1 );
			if ( axis == 1 )
				axis = 2;
			offset = RandomFloat( -10, 10 );
			transform[RandomLong( 0, 2 )][3] += offset;
		}
		break;
	case kRenderFxExplode:
		{
			float scale = 1.0 + (cl.time - ent->curstate.animtime) * 10.0;
			if ( scale > 2 )
				scale = 2;
			transform[0][1] *= scale;
			transform[1][1] *= scale;
			transform[2][1] *= scale;
		}
		break;
	}
}

mspriteframe_t *R_GetSpriteFrame( msprite_t *pSprite, int frame )
{
	mspriteframe_t *pspriteframe;
	if ( !pSprite )
	{
		Con_Printf( "Sprite:  no pSprite!!!\n" );
		return NULL;
	}
	if ( !pSprite->numframes )
	{
		Con_Printf( "Sprite:  pSprite has no frames!!!\n" );
		return NULL;
	}
	if ( frame >= pSprite->numframes || frame < 0 )
	{
		Con_DPrintf( "Sprite: no such frame %d\n", frame );
		frame = 0;
	}
	if ( pSprite->frames[frame].type != SPR_SINGLE )
		return NULL;
	pspriteframe = pSprite->frames[frame].frameptr;
	return pspriteframe;
}

void R_GetSpriteAxes( cl_entity_t *pEntity, int type, vec_t *forward, vec_t *right, vec_t *up )
{
	int i;
	float dot, angle, sr, cr;
	vec3_t tvec;

	if ( pEntity->angles[2] && type == SPR_VP_PARALLEL )
		type = SPR_VP_PARALLEL_ORIENTED;
	switch ( type )
	{
	case SPR_FACING_UPRIGHT:
		for ( i = 0; i < 3; ++i )
			tvec[i] = -modelorg[i];
		VectorNormalize( tvec );
		dot = tvec[2];
		if ( dot > 0.999848 || dot < -0.999848 )
			return;
		up[0] = 0;
		up[1] = 0;
		up[2] = 1;
		right[0] = tvec[1];
		right[1] = -tvec[0];
		right[2] = 0;
		VectorNormalize( right );
		forward[0] = -right[1];
		forward[1] = right[0];
		forward[2] = 0;
		break;
	case SPR_VP_PARALLEL:
		for ( i = 0; i < 3; i++ )
		{
			up[i] = vup[i];
			right[i] = vright[i];
			forward[i] = vpn[i];
		}
		break;
	case SPR_VP_PARALLEL_UPRIGHT:
		dot = vpn[2];
		if ( dot > 0.999848 || dot < -0.999848 )
			return;
		up[0] = 0;
		up[1] = 0;
		up[2] = 1;
		right[0] = vpn[1];
		right[1] = -vpn[0];
		right[2] = 0;
		VectorNormalize( right );
		forward[0] = -right[1];
		forward[1] = right[0];
		forward[2] = 0;
		break;
	case SPR_ORIENTED:
		AngleVectors( pEntity->angles, forward, right, up );
		break;
	case SPR_VP_PARALLEL_ORIENTED:
		angle = currententity->angles[2] * (M_PI / 180);
		sr = sin( angle );
		cr = cos( angle );
		for ( i = 0; i < 3; i++ )
		{
			forward[i] = vpn[i];
			right[i] = vright[i] * cr + vup[i] * sr;
			up[i] = vright[i] * -sr + vup[i] * cr;
		}
		break;
	default:
		Sys_Error( "R_DrawSprite: Bad sprite type %d", type );
		break;
	}
}

void R_SpriteColor( colorVec *pColor, cl_entity_t *pEntity, int alpha )
{
	int a = 256;
	if ( pEntity->curstate.rendermode == kRenderGlow || pEntity->curstate.rendermode == kRenderTransAdd )
		a = alpha;
	if ( !pEntity->curstate.rendercolor.r && !pEntity->curstate.rendercolor.g && !pEntity->curstate.rendercolor.b )
		pColor->r = pColor->g = pColor->b = (255 * a) >> 8;
	else
	{
		pColor->r = (pEntity->curstate.rendercolor.r * a) >> 8;
		pColor->g = (pEntity->curstate.rendercolor.g * a) >> 8;
		pColor->b = (pEntity->curstate.rendercolor.b * a) >> 8;
		if ( filterMode )
		{
			pColor->r = (int)( pColor->r * filterColorRed );
			pColor->g = (int)( pColor->g * filterColorGreen );
			pColor->b = (int)( pColor->b * filterColorBlue );
		}
	}
}

float *R_GetAttachmentPoint( int entity, int attachment )
{
	cl_entity_t *pEntity = &cl_entities[entity];
	if ( attachment )
		return pEntity->attachment[attachment - 1];
	return pEntity->origin;
}

void R_Explosion( float *pos, int model, float scale, float framerate, int flags )
{
	dlight_t *dl;

	if ( scale )
	{
		efx.R_Sprite_Explode( R_DefaultSprite( pos, model, framerate ), scale, flags );
		if ( !(flags & TE_EXPLFLAG_NOPARTICLES) )
			efx.R_FlickerParticles( pos );
		if ( !(flags & TE_EXPLFLAG_NODLIGHTS) )
		{
			dl = efx.CL_AllocDlight( 0 );
			VectorCopy( pos, dl->origin );
			dl->radius = 200;
			dl->color.g = 250;
			dl->color.r = 250;
			dl->color.b = 150;
			dl->die = cl.time + 0.01;
			dl->decay = 800;
			dl = efx.CL_AllocDlight( 0 );
			VectorCopy( pos, dl->origin );
			dl->radius = 150;
			dl->color.r = 255;
			dl->color.g = 190;
			dl->color.b = 40;
			dl->die = cl.time + 1.0;
			dl->decay = 200;
		}
	}
	if ( !(flags & TE_EXPLFLAG_NOSOUND) )
	{
		switch ( RandomLong( 0, 2 ) )
		{
		case 0: S_StartDynamicSound( -1, 0, cl_sfx_r_exp1, pos, 1, 0.3, 0, 100 ); break;
		case 1: S_StartDynamicSound( -1, 0, cl_sfx_r_exp2, pos, 1, 0.3, 0, 100 ); break;
		case 2: S_StartDynamicSound( -1, 0, cl_sfx_r_exp3, pos, 1, 0.3, 0, 100 ); break;
		}
	}
}

TEMPENTITY *CL_AllocCustomTempEntity(float *origin, struct model_s *model, int high, void (*callback)(struct tempent_s *, float, float))
{
	TEMPENTITY *p;
	if ( high )
		p = efx.CL_TempEntAllocHigh( origin, model );
	else
		p = efx.CL_TempEntAlloc( origin, model );
	if ( p )
	{
		p->flags |= FTENT_CLIENTCUSTOM;
		p->callback = callback;
		p->die = cl.time;
	}
	return p;
}
