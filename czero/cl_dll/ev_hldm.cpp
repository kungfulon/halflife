/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "entity_types.h"
#include "usercmd.h"
#include "pm_defs.h"
#include "pm_materials.h"

#include "eventscripts.h"
#include "ev_hldm.h"
#include "materials/z_materials.h"

void CreateCustomGib( Vector origin, Vector vNormal, const char *szSpriteName, float flVelMod, materials_t *pGib );
void CreateSpark( Vector origin, Vector vNormal, const char *szSpriteName );
void CreateDebrisWallPuff( Vector origin, Vector vVelocity, Vector vColor, int iPuff, bool bBlood );
void CreateTriangle( Vector pos, Vector normal, float width, float height, int index );
void CreateDustRing( Vector origin, Vector vVelocity, float flScale );
void CreateGrenadeSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke );
void CreateHEGrenadeFlash( Vector origin );
void DecayGlass( float xDecay, float yDecay, int size, int index, float xDecay2, float yDecay2, Vector vDir );

#include "r_efx.h"
#include "dlight.h"
#include "tempent.h"
#include "tri.h"

extern IParticleMan *g_pParticleMan;
#include "event_api.h"
#include "event_args.h"
#include "in_defs.h"

#include <string.h>

#include "r_studioint.h"
#include "com_model.h"

extern engine_studio_api_t IEngineStudio;

static int tracerCount[ 32 ];

extern "C"
{
#include "pm_shared.h"
}

void V_PunchAxis( int axis, float punch );
void VectorAngles( const float *forward, float *angles );

extern cvar_t *cl_lw;

extern int g_iShotsFired;
extern cvar_t *cl_righthand;
BEAM *pBeam, *pBeam2;
int blowTorchFiring;

#define VECTOR_CONE_1DEGREES Vector( 0.00873, 0.00873, 0.00873 )
#define VECTOR_CONE_2DEGREES Vector( 0.01745, 0.01745, 0.01745 )
#define VECTOR_CONE_3DEGREES Vector( 0.02618, 0.02618, 0.02618 )
#define VECTOR_CONE_4DEGREES Vector( 0.03490, 0.03490, 0.03490 )
#define VECTOR_CONE_5DEGREES Vector( 0.04362, 0.04362, 0.04362 )
#define VECTOR_CONE_6DEGREES Vector( 0.05234, 0.05234, 0.05234 )
#define VECTOR_CONE_7DEGREES Vector( 0.06105, 0.06105, 0.06105 )
#define VECTOR_CONE_8DEGREES Vector( 0.06976, 0.06976, 0.06976 )
#define VECTOR_CONE_9DEGREES Vector( 0.07846, 0.07846, 0.07846 )
#define VECTOR_CONE_10DEGREES Vector( 0.08716, 0.08716, 0.08716 )
#define VECTOR_CONE_15DEGREES Vector( 0.13053, 0.13053, 0.13053 )
#define VECTOR_CONE_20DEGREES Vector( 0.17365, 0.17365, 0.17365 )


char EV_HLDM_PlayTextureSound( int idx, pmtrace_t *ptr, float *vecSrc, float *vecEnd, int iBulletType )
{
	// hit the world, try to play sound based on texture material type
	char chTextureType = CHAR_TEX_CONCRETE;
	cl_entity_t *cl_entity = NULL;
	float fvol;
	float fvolbar;
	char *rgsz[4];
	int cnt;
	float fattn = ATTN_NORM;
	int entity;
	char *pTextureName;
	char texname[ 64 ];
	char szbuffer[ 64 ];

	entity = gEngfuncs.pEventAPI->EV_IndexFromTrace( ptr );

	// FIXME check if playtexture sounds movevar is set
	//

	chTextureType = 0;

	// Player
	if ( entity == 0 )
	{
		// get texture from entity or world (world is ent(0))
		pTextureName = (char *)gEngfuncs.pEventAPI->EV_TraceTexture( ptr->ent, vecSrc, vecEnd );

		if ( pTextureName )
		{
			strcpy( texname, pTextureName );
			pTextureName = texname;

			// strip leading '-0' or '+0~' or '{' or '!'
			if (*pTextureName == '-' || *pTextureName == '+')
			{
				pTextureName += 2;
			}

			if (*pTextureName == '{' || *pTextureName == '!' || *pTextureName == '~' || *pTextureName == ' ')
			{
				pTextureName++;
			}

			// '}}'
			strcpy( szbuffer, pTextureName );
			szbuffer[ CBTEXTURENAMEMAX - 1 ] = 0;

			// get texture type
			chTextureType = PM_FindTextureType( szbuffer );
		}
	}
	else
	{
		// JoshA: Look up the entity and find the EFLAG_FLESH_SOUND flag.
		// This broke at some point then TF:C added prediction.
		//
		// It used to use Classify of pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE
		// to determine what sound to play, but that's server side and isn't available on the client
		// and got lost in the translation to that.
		// Now the server will replicate that state via an eflag.
		cl_entity = gEngfuncs.GetEntityByIndex( entity );

		if ( cl_entity && !!( cl_entity->curstate.eflags & EFLAG_FLESH_SOUND ) )
			chTextureType = CHAR_TEX_FLESH;
	}

	switch (chTextureType)
	{
	default:
	case CHAR_TEX_CONCRETE: fvol = 0.9;	fvolbar = 0.6;
		rgsz[0] = "player/pl_step1.wav";
		rgsz[1] = "player/pl_step2.wav";
		cnt = 2;
		break;
	case CHAR_TEX_METAL: fvol = 0.9; fvolbar = 0.3;
		rgsz[0] = "player/pl_metal1.wav";
		rgsz[1] = "player/pl_metal2.wav";
		cnt = 2;
		break;
	case CHAR_TEX_DIRT:	fvol = 0.9; fvolbar = 0.1;
		rgsz[0] = "player/pl_dirt1.wav";
		rgsz[1] = "player/pl_dirt2.wav";
		rgsz[2] = "player/pl_dirt3.wav";
		cnt = 3;
		break;
	case CHAR_TEX_VENT:	fvol = 0.5; fvolbar = 0.3;
		rgsz[0] = "player/pl_duct1.wav";
		rgsz[1] = "player/pl_duct1.wav";
		cnt = 2;
		break;
	case CHAR_TEX_GRATE: fvol = 0.9; fvolbar = 0.5;
		rgsz[0] = "player/pl_grate1.wav";
		rgsz[1] = "player/pl_grate4.wav";
		cnt = 2;
		break;
	case CHAR_TEX_TILE:	fvol = 0.8; fvolbar = 0.2;
		rgsz[0] = "player/pl_tile1.wav";
		rgsz[1] = "player/pl_tile3.wav";
		rgsz[2] = "player/pl_tile2.wav";
		rgsz[3] = "player/pl_tile4.wav";
		cnt = 4;
		break;
	case CHAR_TEX_SLOSH: fvol = 0.9; fvolbar = 0.0;
		rgsz[0] = "player/pl_slosh1.wav";
		rgsz[1] = "player/pl_slosh3.wav";
		rgsz[2] = "player/pl_slosh2.wav";
		rgsz[3] = "player/pl_slosh4.wav";
		cnt = 4;
		break;
	case CHAR_TEX_SNOW:
		fvol = 0.7; fvolbar = 0.0;
		rgsz[0] = "player/pl_snow1.wav";
		rgsz[1] = "player/pl_snow2.wav";
		rgsz[2] = "player/pl_snow3.wav";
		rgsz[3] = "player/pl_snow4.wav";
		cnt = 4;
		break;
	case CHAR_TEX_WOOD: fvol = 0.9; fvolbar = 0.2;
		rgsz[0] = "debris/wood1.wav";
		rgsz[1] = "debris/wood2.wav";
		cnt = 2;
		break;
	case CHAR_TEX_GLASS:
	case CHAR_TEX_COMPUTER:
		fvol = 0.8; fvolbar = 0.2;
		rgsz[0] = "debris/glass1.wav";
		rgsz[1] = "debris/glass2.wav";
		rgsz[2] = "debris/glass3.wav";
		cnt = 3;
		break;
	case CHAR_TEX_FLESH:
		if (iBulletType == BULLET_PLAYER_CROWBAR)
			return chTextureType; // crowbar already makes this sound
		fvol = 1.0;	fvolbar = 0.2;
		rgsz[0] = "weapons/bullet_hit1.wav";
		rgsz[1] = "weapons/bullet_hit2.wav";
		fattn = 1.0;
		cnt = 2;
		break;
	}

	// play material hit sound
	gEngfuncs.pEventAPI->EV_PlaySound( 0, ptr->endpos, CHAN_STATIC, rgsz[gEngfuncs.pfnRandomLong(0,cnt-1)], fvol, fattn, 0, 96 + gEngfuncs.pfnRandomLong(0,0xf) );
	return chTextureType;
}

void EV_HLDM_CreateLight( float *origin, float radius, int r, int g, int b, float time )
{
	dlight_t *dl = gEngfuncs.pEfxAPI->CL_AllocDlight( 0 );
	VectorCopy( gHUD.m_vecOrigin, dl->origin );
	dl->radius = radius;
	dl->color.r = r;
	dl->color.g = g;
	dl->color.b = b;
	dl->die = gHUD.m_flTime + time;
}

static int g_xWindDirection = 1;
static int g_yWindDirection = 1;
static float g_xWindMagnitude;
static float g_yWindMagnitude;

void SmokeRise_Wind( TEMPENTITY *te, float frametime, float current_time )
{
	if ( te->entity.curstate.frame > 7 )
	{
		te->entity.baseline.origin.x *= 0.97;
		te->entity.baseline.origin.y *= 0.97;
		te->entity.baseline.origin.z *= 0.97;
		te->entity.baseline.origin.z += 0.7;
		if ( te->entity.baseline.origin.z > 70 )
			te->entity.baseline.origin.z = 70;
	}

	if ( te->entity.curstate.frame > 6 )
	{
		if ( g_xWindDirection == 1 )
		{
			g_xWindMagnitude += 0.075;
			if ( g_xWindMagnitude > 5 )
				g_xWindMagnitude = 5;
			te->entity.baseline.origin.x += g_xWindMagnitude;
		}
		else if ( g_xWindDirection == 0 )
		{
			g_xWindMagnitude += 0.075;
			if ( g_xWindMagnitude > 5 )
				g_xWindMagnitude = 5;
			te->entity.baseline.origin.x -= g_xWindMagnitude;
		}
		if ( g_yWindDirection == 1 )
		{
			g_yWindMagnitude += 0.075;
			if ( g_yWindMagnitude > 5 )
				g_yWindMagnitude = 5;
			te->entity.baseline.origin.y += g_yWindMagnitude;
		}
		else if ( g_yWindDirection == 0 )
		{
			g_yWindMagnitude += 0.075;
			if ( g_yWindMagnitude > 5 )
				g_yWindMagnitude = 5;
			te->entity.baseline.origin.y -= g_yWindMagnitude;
		}
		if ( gEngfuncs.pfnRandomLong( 0, 10 ) == 0 && g_yWindMagnitude > 3 )
		{
			g_yWindMagnitude = 0;
			g_yWindDirection = 1 - g_yWindDirection;
		}
		if ( gEngfuncs.pfnRandomLong( 0, 10 ) == 0 && g_xWindMagnitude > 3 )
		{
			g_xWindMagnitude = 0;
			g_xWindDirection = 1 - g_xWindDirection;
		}
	}
}

void SmokeRise_Wind_Expand( TEMPENTITY *te, float frametime, float current_time )
{
	if ( te->entity.curstate.renderamt >= 75 )
		te->entity.curstate.renderamt -= !gEngfuncs.pfnRandomLong( 0, 9 );

	if ( te->entity.curstate.scale < te->entity.baseline.fuser1 )
		te->entity.curstate.scale += te->entity.curstate.scale / 40;
}

void SmokeRise( TEMPENTITY *te, float frametime, float current_time )
{
	if ( te->entity.curstate.frame > 7 )
	{
		te->entity.baseline.origin.x *= 0.97;
		te->entity.baseline.origin.y *= 0.97;
		te->entity.baseline.origin.z *= 0.97;
		te->entity.baseline.origin.z += 0.7;
		if ( te->entity.baseline.origin.z > 70 )
			te->entity.baseline.origin.z = 70;
	}
}

void HugWalls( TEMPENTITY *te, struct pmtrace_s *ptr )
{
	Vector wall_normal;
	Vector smoke_velocity;
	Vector new_velocity;
	float flLength;

	smoke_velocity = te->entity.baseline.origin;
	wall_normal = ptr->plane.normal;
	flLength = sqrt( DotProduct( smoke_velocity, smoke_velocity ) );

	if ( flLength == 0 )
	{
		smoke_velocity.x = 0;
		smoke_velocity.y = 0;
		smoke_velocity.z = 0;
	}
	else
	{
		smoke_velocity.x /= flLength;
		smoke_velocity.y /= flLength;
		smoke_velocity.z /= flLength;
	}

	new_velocity = CrossProduct( smoke_velocity, wall_normal );
	new_velocity = CrossProduct( new_velocity, wall_normal );
	if ( flLength > 2000 )
		flLength = 2000;
	new_velocity.x *= flLength * 1.5;
	new_velocity.y *= flLength * 1.5;
	new_velocity.z *= flLength * 1.5;
	te->entity.baseline.origin = new_velocity;
}

enum smoketypes
{
	SGSMOKE = 0,
	SGSMOKE_SMALL,
	WALLPUFF,
	PISTOLSMOKE,
	RIFLESMOKE,
};

char extern_i[25];

void EV_HLDM_CreateSmoke( float *origin, float *dir, int speed, float scale, int r, int g, int b, int iSmokeType, float *base_velocity, bool bWind, int framerate )
{
	if ( g_SmokePuffQueue.Full() && iSmokeType != SGSMOKE )
		return;

	g_SmokePuffQueue.Add( gHUD.m_flTime );

	int m_iSmokePuff;
	TEMPENTITY *te;

	if ( iSmokeType == WALLPUFF )
	{
		switch ( gEngfuncs.pfnRandomLong( 0, 3 ) )
		{
		case 0: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/wall_puff1.spr" ); break;
		case 1: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/wall_puff2.spr" ); break;
		case 2: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/wall_puff3.spr" ); break;
		case 3: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/wall_puff4.spr" ); break;
		default: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/wall_puff1.spr" ); break;
		}
	}
	else if ( iSmokeType == SGSMOKE || iSmokeType == SGSMOKE_SMALL )
	{
		// Keep the name setup in a separate block. GCC 5 removes this
		// redundant guard after estimating the smoke dispatch frequencies.
		if ( iSmokeType <= SGSMOKE_SMALL )
		{
			extern_i[0] = 's'; extern_i[1] = 'p';
			extern_i[2] = 'r'; extern_i[3] = 'i';
			extern_i[4] = 't'; extern_i[5] = 'e';
			extern_i[6] = 's'; extern_i[7] = '/';
			extern_i[8] = 'b'; extern_i[9] = 'l';
			extern_i[10] = 'a'; extern_i[11] = 'c';
			extern_i[12] = 'k'; extern_i[13] = '_';
			extern_i[14] = 's'; extern_i[15] = 'm';
			extern_i[16] = 'o'; extern_i[17] = 'k';
			extern_i[18] = 'e'; extern_i[19] = '1';
			extern_i[20] = '.'; extern_i[21] = 's';
			extern_i[22] = 'p'; extern_i[23] = 'r';
			extern_i[24] = '\0';
		}

		switch ( gEngfuncs.pfnRandomLong( 0, 3 ) )
		{
		case 0: extern_i[19] = '1'; break;
		case 1: extern_i[19] = '2'; break;
		case 2: extern_i[19] = '3'; break;
		case 3: extern_i[19] = '4'; break;
		default: extern_i[19] = '1'; break;
		}

		m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( extern_i );
		if ( CVAR_GET_FLOAT( "fastsprites" ) > 1 )
		{
			char j[27];
			j[0] = 's'; j[1] = 'p';
			j[2] = 'r'; j[3] = 'i';
			j[4] = 't'; j[5] = 'e';
			j[6] = 's'; j[7] = '/';
			j[8] = 'f'; j[9] = 'a';
			j[10] = 's'; j[11] = 't';
			j[12] = '_'; j[13] = 'w';
			j[14] = 'a'; j[15] = 'l';
			j[16] = 'l'; j[17] = 'p';
			j[18] = 'u'; j[19] = 'f';
			j[20] = 'f'; j[21] = '1';
			j[22] = '.'; j[23] = 's';
			j[24] = 'p'; j[25] = 'r';
			j[26] = '\0';
			m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( j );
		}

		if ( !m_iSmokePuff )
			m_iSmokePuff = 293;
	}
	else if ( iSmokeType == PISTOLSMOKE )
	{
		if ( gEngfuncs.pfnRandomLong( 0, 1 ) )
			m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/pistol_smoke1.spr" );
		else
			m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/pistol_smoke2.spr" );
	}
	else if ( iSmokeType == RIFLESMOKE )
	{
		switch ( gEngfuncs.pfnRandomLong( 0, 2 ) )
		{
		case 0: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/rifle_smoke1.spr" ); break;
		case 1: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/rifle_smoke2.spr" ); break;
		case 2: m_iSmokePuff = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/rifle_smoke3.spr" ); break;
		}
	}

	te = gEngfuncs.pEfxAPI->R_DefaultSprite( origin, m_iSmokePuff, framerate );
	if ( !te )
		return;

	te->flags |= FTENT_COLLIDEWORLD | FTENT_CLIENTCUSTOM;
	te->entity.curstate.scale = scale + gEngfuncs.pfnRandomFloat( 0, scale * 0.5 );

	if ( iSmokeType == SGSMOKE || iSmokeType == SGSMOKE_SMALL )
	{
		if ( CVAR_GET_FLOAT( "fastsprites" ) == 1 )
		{
			te->entity.curstate.rendermode = kRenderTransAdd;
			te->entity.curstate.renderamt = 200;
		}
		else if ( CVAR_GET_FLOAT( "fastsprites" ) > 1 )
		{
			te->entity.curstate.rendermode = kRenderNormal;
		}
		else
		{
			te->entity.curstate.rendermode = kRenderTransAlpha;
			te->entity.curstate.renderamt = 200;
		}

		te->callback = SmokeRise_Wind_Expand;
		// Full-size grenades keep the value supplied by R_DefaultSprite.
		if ( iSmokeType == SGSMOKE_SMALL )
			te->entity.baseline.fuser1 = 1.0;


		if ( CVAR_GET_FLOAT( "fastsprites" ) > 1 )
			te->entity.baseline.fuser1 -= 3;
	}
	else
	{
		if ( !bWind )
			te->callback = SmokeRise;
		else
			te->callback = SmokeRise_Wind;
		te->entity.curstate.rendermode = kRenderTransAdd;
		te->entity.curstate.renderamt = 150;
		te->entity.curstate.renderfx = kRenderFxFadeSlow;
	}

	te->hitcallback = HugWalls;
	te->entity.curstate.rendercolor.r = r;
	te->entity.curstate.rendercolor.g = g;
	te->entity.curstate.rendercolor.b = b;

	if ( speed )
		speed += gEngfuncs.pfnRandomLong( 0, 5 );

	if ( origin[0] != dir[0] && origin[1] != dir[1] && origin[2] != dir[2] )
	{
		te->entity.origin = Vector( origin );
		te->entity.baseline.origin = Vector( dir );
		te->entity.baseline.origin.x *= speed;
		te->entity.baseline.origin.y *= speed;
		te->entity.baseline.origin.z *= speed;
		if ( base_velocity )
		{
			te->entity.baseline.origin.x += base_velocity[0] * 0.9;
			te->entity.baseline.origin.y += base_velocity[1] * 0.9;
			te->entity.baseline.origin.z += base_velocity[2] * 0.5;
		}
	}
}

// Keep the shared damage-name routine out of the individual weapon callbacks.
__attribute__((optimize("O3")))
char *EV_HLDM_DamageDecal( physent_t *pe )
{
	static char decalname[ 32 ];
	int idx;

	if ( pe->classnumber == 1 )
	{
		idx = gEngfuncs.pfnRandomLong( 0, 2 );
		sprintf( decalname, "{break%i", idx + 1 );
	}
	else if ( pe->rendermode != kRenderNormal )
	{
		sprintf( decalname, "{bproof1" );
	}
	else
	{
		idx = gEngfuncs.pfnRandomLong( 0, 4 );
		sprintf( decalname, "{shot%i", idx + 1 );
	}
	return decalname;
}

void MAT_AddMetalSpark( Vector origin, Vector angles )
{
	Vector vEnd, vNormal, vDir;
	float ofs, incr;

	int iSparkSprite = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/metalspark.spr" );
	int iSparkNum = gEngfuncs.pfnRandomLong( 4, 6 );
	float length = gEngfuncs.pfnRandomFloat( 8, 10 );

	if ( !iSparkSprite )
		return;

	if ( gEngfuncs.pfnRandomLong( 0, 3 ) == 1 )
	{
		if ( gEngfuncs.pfnRandomLong( 0, 1 ) )
			gEngfuncs.pEventAPI->EV_PlaySound( -1, origin, 0, "debris/r_metal3.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		else
			gEngfuncs.pEventAPI->EV_PlaySound( -1, origin, 0, "debris/r_metal4.wav", 1, ATTN_NORM, 0, PITCH_NORM );
	}

	for ( int j = 0; j < iSparkNum; j++ )
	{
		if ( j == 0 )
		{
			for ( int k = 0; k < 3; k++ )
				vNormal[k] = gEngfuncs.pfnRandomFloat( -0.2, 0.2 ) + angles[k];

			VectorMA( origin, length, vNormal, vEnd );
			VectorCopy( vNormal, vDir );
			length *= 0.75;
			incr = length / iSparkNum;
		}
		else
		{
			for ( int k = 0; k < 3; k++ )
				vDir[k] = gEngfuncs.pfnRandomFloat( -0.2, 0.2 ) + vNormal[k];
			length -= incr;
			VectorNormalize( vDir );
			VectorMA( origin, length, vDir, vEnd );
		}

		gEngfuncs.pEfxAPI->R_BeamPoints( origin, vEnd, iSparkSprite, 0.05, 0.8, 0, 255, 0, 0, 0, 250, 220, 192 );
	}
}

__attribute__((optimize("no-early-inlining")))
void EV_HLDM_GunshotDecalTrace( pmtrace_t *pTrace, char *decalName, char cTextureType )
{
	int iRand;
	physent_t *pe;

	iRand = gEngfuncs.pfnRandomLong(0, 100);
	if ( iRand > 50 )// not every bullet makes a sound.
	{
		switch ( cTextureType )
		{
		case CHAR_TEX_METAL:
		case CHAR_TEX_VENT:
			if ( __builtin_expect( (iRand & 1) != 0, 1 ) )
				gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric_metal-1.wav", 1.0, ATTN_NORM, 0, PITCH_NORM );
			else
				gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric_metal-2.wav", 1.0, ATTN_NORM, 0, PITCH_NORM );
			break;

		case CHAR_TEX_SNOW:
		case 'L':
			switch ( iRand % 5 )
			{
			case 0: gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "player/pl_snow1.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 1: gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "player/pl_snow2.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 2: gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "player/pl_snow3.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 3: gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "player/pl_snow4.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 4: gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "player/pl_snow5.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			}
			break;

		default:
			switch ( iRand % 6 )
			{
			case 0:	gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric1.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 1:	gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric2.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 2:	gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric3.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 3:	gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric4.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 4:	gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric5.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			case 5:	gEngfuncs.pEventAPI->EV_PlaySound( -1, pTrace->endpos, 0, "weapons/ric_conc-1.wav", 1.0, ATTN_NORM, 0, PITCH_NORM ); break;
			}
		}
	}

	pe = gEngfuncs.pEventAPI->EV_GetPhysent( pTrace->ent );

	// Only decal brush models such as the world etc.
	if (  decalName && decalName[0] && pe && ( pe->solid == SOLID_BSP || pe->movetype == MOVETYPE_PUSHSTEP ) )
	{
		if ( CVAR_GET_FLOAT( "r_decals" ) )
		{
			gEngfuncs.pEfxAPI->R_DecalShoot(
				gEngfuncs.pEfxAPI->Draw_DecalIndex( gEngfuncs.pEfxAPI->Draw_DecalIndexFromName( decalName ) ),
				gEngfuncs.pEventAPI->EV_IndexFromTrace( pTrace ), 0, pTrace->endpos, 0 );
		}
	}
}

void EV_DebriSystem( char cTextureType, pmtrace_t *pTrace, int iBulletType, int iMaterialIndex )
{
	if ( iMaterialIndex == -1 )
		return;

	int entity = gEngfuncs.pEventAPI->EV_IndexFromTrace( pTrace );
	if ( entity >= 1 && entity <= gEngfuncs.GetMaxClients() )
		return;

	Vector position;
	float flVelMod = 1.0;
	int iGibNum = 4;
	int iSmokePuffs = 4;
	int iSparks = 5;
	int j;
	materials_t *pGib = g_pMaterialSystem.GetMaterialByIndex( iMaterialIndex );
	if ( !pGib )
		return;

	position.x = pTrace->endpos[0] + pTrace->plane.normal[0] * 5;
	position.y = pTrace->endpos[1] + pTrace->plane.normal[1] * 5;
	position.z = pTrace->endpos[2] + pTrace->plane.normal[2] * 5;
	switch ( iBulletType )
	{
	case BULLET_PLAYER_9MM:
		iGibNum += gEngfuncs.pfnRandomLong( 0, 2 );
		flVelMod = 1.05;
		break;
	case BULLET_PLAYER_45ACP:
		iGibNum += gEngfuncs.pfnRandomLong( 0, 2 );
		flVelMod = 1.05;
		break;
	case BULLET_PLAYER_50AE:
		iGibNum += gEngfuncs.pfnRandomLong( 1, 3 );
		flVelMod = 1.15;
		break;
	case BULLET_PLAYER_762MM:
		iGibNum += gEngfuncs.pfnRandomLong( 2, 4 );
		flVelMod = 1.2;
		break;
	case BULLET_PLAYER_556MM:
		iGibNum += gEngfuncs.pfnRandomLong( 1, 3 );
		flVelMod = 1.3;
		break;
	case BULLET_PLAYER_338MAG:
		iGibNum += gEngfuncs.pfnRandomLong( 3, 5 );
		flVelMod = 1.5;
		break;
	case BULLET_PLAYER_57MM:
		iGibNum += gEngfuncs.pfnRandomLong( 0, 2 );
		flVelMod = 1.15;
		break;
	case BULLET_PLAYER_357SIG:
		iGibNum += gEngfuncs.pfnRandomLong( 1, 3 );
		flVelMod = 1.15;
		break;
	case BULLET_PLAYER_BUCKSHOT:
		iGibNum += gEngfuncs.pfnRandomLong( 1, 3 );
		break;
	case BULLET_PLAYER_BLOWTORCH:
		iGibNum = gEngfuncs.pfnRandomLong( 0, 2 );
		flVelMod = 0.2;
		// Scout discards the puff count here because the material's smoke
		// flag is cleared below. The value of this assignment is inferred.
		iSmokePuffs = 1;
		iSparks = 1;
		// The original changes the shared material itself for torch hits.
		pGib->m_iSpawnSmoke = 0;
		pGib->m_iSpawnSparks = 1;
		pGib->m_iSpawnDebris = 0;
		break;
	}

	if ( pGib->m_iSpawnSmoke && gEngfuncs.PM_PointContents( position, NULL ) != CONTENTS_WATER )
	{
		float scale_smoke = gEngfuncs.pfnRandomFloat( 0, 0.2 );
		int r_smoke, g_smoke, b_smoke; // Recorded but discarded by Scout.

		for ( int i = 0; i < iSmokePuffs; i++ )
			CreateDebrisWallPuff( position + pTrace->plane.normal * gEngfuncs.pfnRandomLong( 1, 3 ),
				pTrace->plane.normal, pGib->m_vSmokeColor, i, false );
	}

	if ( pGib->m_iSpawnSparks )
	{
		MAT_AddMetalSpark( pTrace->endpos, pTrace->plane.normal );
		for ( int i = 0; i < iSparks; i++ )
			CreateSpark( pTrace->endpos, pTrace->plane.normal, "sprites/richo1.spr" );

		dlight_t *dl = gEngfuncs.pEfxAPI->CL_AllocDlight( 0 );
		VectorCopy( pTrace->endpos, dl->origin );
		dl->radius = 55;
		dl->color.r = 240;
		dl->color.g = 240;
		dl->color.b = 180;
		dl->die = gHUD.m_flTime + 0.1;
		dl->decay = 5;
	}

	if ( pGib->m_iSpawnDebris )
	{
		for ( j = 0; j < iGibNum; j++ )
			CreateCustomGib( position, pTrace->plane.normal, pGib->m_szTextName, flVelMod, pGib );
	}
}

void EV_HLDM_DecalGunshot( pmtrace_t *pTrace, int iBulletType, float scale, int r, int g, int b, bool bCreateSparks, char cTextureType, int iMaterialIndex = -1 )
{
	physent_t *pe = gEngfuncs.pEventAPI->EV_GetPhysent( pTrace->ent );

	if ( pe && pe->solid == SOLID_BSP )
	{
		char decal[255];
		materials_t *pMat = g_pMaterialSystem.GetMaterialByIndex( iMaterialIndex );
		if ( pMat )
		{
			strcpy( decal, pMat->m_szBulletImpactName );
			if ( iBulletType != BULLET_PLAYER_BLOWTORCH )
				EV_HLDM_GunshotDecalTrace( pTrace, decal, pMat->m_chMaterialType );
		}
		else
		{
			strcpy( decal, EV_HLDM_DamageDecal( pe ) );
			if ( iBulletType != BULLET_PLAYER_BLOWTORCH )
				EV_HLDM_GunshotDecalTrace( pTrace, decal, cTextureType );
		}

		EV_DebriSystem( cTextureType, pTrace, iBulletType, iMaterialIndex );
	}
}

int EV_HLDM_CheckTracer( int idx, float *vecSrc, float *end, float *forward, float *right, int iBulletType, int iTracerFreq, int *tracerCount )
{
	int tracer = 0;
	int i;
	qboolean player = idx >= 1 && idx <= gEngfuncs.GetMaxClients() ? true : false;

	if ( iTracerFreq != 0 && ( (*tracerCount)++ % iTracerFreq) == 0 )
	{
		vec3_t vecTracerSrc;

		if ( player )
		{
			vec3_t offset( 0, 0, -4 );

			// adjust tracer position for player
			for ( i = 0; i < 3; i++ )
			{
				vecTracerSrc[ i ] = vecSrc[ i ] + offset[ i ];
				vecTracerSrc[ i ] += right[ i ] * 2;
				vecTracerSrc[ i ] += forward[ i ] * 16;
			}
		}
		else
		{
			for ( i = 0; i < 3; i++ )
				vecTracerSrc[i] = vecSrc[i];
		}

		if ( iTracerFreq != 1 )		// guns that always trace also always decal
			tracer = 1;

		switch( iBulletType )
		{
		case BULLET_PLAYER_MP5:
		case BULLET_MONSTER_MP5:
		case BULLET_MONSTER_9MM:
		case BULLET_MONSTER_12MM:
		default:
			EV_CreateTracer( vecTracerSrc, end );
			break;
		}
	}

	return tracer;
}

char UTIL_TextureHit( pmtrace_t *ptr, Vector vecSrc, Vector vecEnd )
{
	char chTextureType = 0;
	int entity;
	char *pTextureName;
	char texname[64];
	char szbuffer[64];

	entity = gEngfuncs.pEventAPI->EV_IndexFromTrace( ptr );
	if ( entity >= 1 && entity <= gEngfuncs.GetMaxClients() )
	{
		chTextureType = CHAR_TEX_FLESH;
	}
	else if ( entity == 0 )
	{
		// get texture from entity or world (world is ent(0))
		pTextureName = (char *)gEngfuncs.pEventAPI->EV_TraceTexture( ptr->ent, vecSrc, vecEnd );

		if ( pTextureName )
		{
			strcpy( texname, pTextureName );
			pTextureName = texname;

			// strip leading '-0' or '+0~' or '{' or '!'
			if (*pTextureName == '-' || *pTextureName == '+')
			{
				pTextureName += 2;
			}

			if (*pTextureName == '{' || *pTextureName == '!' || *pTextureName == '~' || *pTextureName == ' ')
			{
				pTextureName++;
			}

			// '}}'
			strcpy( szbuffer, pTextureName );
			szbuffer[ CBTEXTURENAMEMAX - 1 ] = 0;

			// get texture type
			chTextureType = PM_FindTextureType( szbuffer );
		}
	}
	return chTextureType;
}

char *vstr( float *v )
{
	static int idx;
	static char string[16][1024];

	idx = (idx + 1) & 15;
	sprintf( string[idx], "%.4f %.4f %.4f", v[0], v[1], v[2] );
	return string[idx];
}

void EV_HLDM_FireBullets( int idx, float *forward, float *right, float *up, int cShots, float *vecSrc, float *vecDirShooting,
	float *vecSpread, float flDistance, int iBulletType, int iTracerFreq, int *tracerCount, int iPenetration )
{
	int i;
	pmtrace_t tr;
	int iShot;
	Vector vecRight, vecUp;
	int tracer;

	float scale_smoke = 0.4;
	int r_smoke = 40, g_smoke = 40, b_smoke = 40;

	int iInitialPenetration = iPenetration;
	float flPenetrationDistance;
	float flCurrentDistance;
	int iPenetrationPower;

	switch ( iBulletType )
	{
	case BULLET_PLAYER_9MM: iPenetrationPower = 21; flPenetrationDistance = 800; break;
	case BULLET_PLAYER_BUCKSHOT: iPenetrationPower = 8; flPenetrationDistance = 500; break;
	case BULLET_PLAYER_45ACP: iPenetrationPower = 15; flPenetrationDistance = 500; break;
	case BULLET_PLAYER_338MAG: iPenetrationPower = 45; flPenetrationDistance = 8000; break;
	case BULLET_PLAYER_762MM: iPenetrationPower = 39; flPenetrationDistance = 5000; break;
	case BULLET_PLAYER_556MM: iPenetrationPower = 35; flPenetrationDistance = 4000; break;
	case BULLET_PLAYER_50AE: iPenetrationPower = 30; flPenetrationDistance = 1000; break;
	case BULLET_PLAYER_57MM: iPenetrationPower = 30; flPenetrationDistance = 2000; break;
	case BULLET_PLAYER_357SIG: iPenetrationPower = 25; flPenetrationDistance = 800; break;
	default: iPenetrationPower = 0; flPenetrationDistance = 0; break;
	}
	iPenetrationPower *= 2;
	for ( i = 0; i < 3; ++i )
		vecRight[i] = right[i];
	VectorCopy( up, vecUp );

	for ( iShot = 1; iShot <= cShots; ++iShot )
	{
		Vector vecDir, vecEnd;
		Vector spread;

		iPenetration = iInitialPenetration;
		if ( iBulletType == BULLET_PLAYER_BUCKSHOT )
		{
			do
			{
				spread.x = gEngfuncs.pfnRandomFloat( -0.5, 0.5 ) + gEngfuncs.pfnRandomFloat( -0.5, 0.5 );
				spread.y = gEngfuncs.pfnRandomFloat( -0.5, 0.5 ) + gEngfuncs.pfnRandomFloat( -0.5, 0.5 );
			} while ( spread.x * spread.x + spread.y * spread.y > 1 );

			for ( i = 0; i < 3; ++i )
			{
				vecDir[i] = vecDirShooting[i] + spread.x * vecSpread[0] * vecRight[i] + spread.y * vecSpread[1] * up[i];
				vecEnd[i] = vecSrc[i] + flDistance * vecDir[i];
			}
		}
		else
		{
			for ( i = 0; i < 3; ++i )
			{
				vecDir[i] = vecDirShooting[i] + vecSpread[0] * right[i] + vecSpread[1] * up[i];
				vecEnd[i] = vecSrc[i] + flDistance * vecDir[i];
			}
		}

		gEngfuncs.pEventAPI->EV_SetUpPlayerPrediction( false, true );
		gEngfuncs.pEventAPI->EV_PushPMStates();
		gEngfuncs.pEventAPI->EV_SetSolidPlayers( idx - 1 );
		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );

		// The original skips the texture assignment on the silent branches below.
		char cTextureType;
		bool bCreateSparks = false;
		bool impactSoundPlayed = false;

		while ( iPenetration > 0 )
		{
			gEngfuncs.pEventAPI->EV_PlayerTrace( vecSrc, vecEnd, PM_NORMAL, -1, &tr );
			tracer = EV_HLDM_CheckTracer( idx, vecSrc, tr.endpos, forward, right, iBulletType, iTracerFreq, tracerCount );

			flCurrentDistance = tr.fraction * flDistance;
			if ( !(flCurrentDistance > 0.01) )
			{
				iPenetration = 0;
				continue;
			}

			--iPenetration;
			if ( flCurrentDistance > flPenetrationDistance )
				iPenetration = 0;

			switch ( iBulletType )
			{
			case BULLET_PLAYER_9MM:
			case BULLET_PLAYER_MP5:
			case BULLET_PLAYER_357:
				if ( !tracer && !impactSoundPlayed )
				{
					cTextureType = EV_HLDM_PlayTextureSound( idx, &tr, vecSrc, vecEnd, iBulletType );
					impactSoundPlayed = true;
				}
				break;
			case BULLET_PLAYER_BUCKSHOT:
			case BULLET_PLAYER_BLOWTORCH:
				break;
			default:
				if ( !impactSoundPlayed )
				{
					cTextureType = EV_HLDM_PlayTextureSound( idx, &tr, vecSrc, vecEnd, iBulletType );
					impactSoundPlayed = true;
				}
				break;
			}

			switch ( cTextureType )
			{
			case CHAR_TEX_METAL:
				iPenetrationPower *= 0.15;
				bCreateSparks = true;
				break;
			case CHAR_TEX_CONCRETE:
				iPenetrationPower *= 0.25;
				bCreateSparks = true;
				r_smoke = g_smoke = b_smoke = 65;
				break;
			case CHAR_TEX_GRATE:
				iPenetrationPower *= 0.5;
				bCreateSparks = true;
				break;
			case CHAR_TEX_VENT:
				iPenetrationPower *= 0.5;
				bCreateSparks = true;
				break;
			case CHAR_TEX_TILE:
				iPenetrationPower *= 0.65;
				bCreateSparks = true;
				break;
			case CHAR_TEX_COMPUTER:
				iPenetrationPower *= 0.4;
				bCreateSparks = true;
				break;
			case CHAR_TEX_GLASS:
				iPenetration = iPenetrationPower = 0;
				break;
			case CHAR_TEX_WOOD:
				bCreateSparks = false;
				r_smoke = 75;
				g_smoke = 42;
				b_smoke = 15;
				scale_smoke = 0.5;
				break;
			default:
				break;
			}

			int iMaterialIndex = g_pMaterialSystem.GetMaterialIndexAtPos( &tr, tr.endpos, vecEnd );
			EV_HLDM_DecalGunshot( &tr, iBulletType, scale_smoke, r_smoke, g_smoke, b_smoke, bCreateSparks, cTextureType, iMaterialIndex );
			if ( iPenetration )
			{
				flDistance = (flDistance - flCurrentDistance) * 0.5;
				for ( int i = 0; i < 3; ++i )
				{
					vecSrc[i] = tr.endpos[i] + vecDir[i] * iPenetrationPower;
					vecEnd[i] = vecSrc[i] + vecDir[i] * flDistance;
				}
			}
		}

		gEngfuncs.pEventAPI->EV_PopPMStates();
	}
}

void EV_FireGlock1( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;
	int empty;

	int i;
	vec3_t ShellVelocity;
	vec3_t ShellOrigin;
	int shell;
	vec3_t vecSrc, vecAiming, vecSpread;
	vec3_t up, right, forward;
	float flSpread = 0.01;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	empty = args->bparam1;
	AngleVectors( angles, forward, right, up );

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex ("models/shell.mdl");// brass shell

	if ( EV_IsLocal( idx ) )
	{
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( empty ? GLOCK_SHOOT_EMPTY : GLOCK_SHOOT, 2 );

	}

	EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4 );

	EV_EjectBrass ( ShellOrigin, ShellVelocity, angles[ YAW ], shell, TE_BOUNCE_SHELL, idx, 1 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/pl_gun3.wav", gEngfuncs.pfnRandomFloat(0.92, 1.0), ATTN_NORM, 0, 98 + gEngfuncs.pfnRandomLong( 0, 3 ) );

	EV_GetGunPosition( args, vecSrc, origin );

	VectorCopy( forward, vecAiming );

	for ( i = 0; i < 3; i++ )
		vecSpread[i] = flSpread;
	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vecSpread, 8192, BULLET_PLAYER_9MM, 0, 0 );
	if ( EV_IsLocal( idx ) )
		V_PunchAxis( 0, -2.0 );
}

// Inferred Scout alignment. Both boundaries leave the Glock code unchanged
// and let the assembler select the original long branch in EV_FireUMP45.
#if defined( __i386__ ) && __GNUC__ == 5 && __GNUC_MINOR__ == 4
__attribute__((optimize("align-functions=8")))
#endif
void EV_FireGlock2( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;

	int i;
	vec3_t ShellVelocity;
	vec3_t ShellOrigin;
	int shell;
	vec3_t vecSrc, vecAiming;
	vec3_t vecSpread;
	vec3_t up, right, forward;
	float flSpread = 0.1;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	AngleVectors( angles, forward, right, up );

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex ("models/shell.mdl");// brass shell

	if ( EV_IsLocal( idx ) )
	{
		// Add muzzle flash to current weapon model
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( GLOCK_SHOOT, 2 );

	}

	EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4 );

	EV_EjectBrass ( ShellOrigin, ShellVelocity, angles[ YAW ], shell, TE_BOUNCE_SHELL, idx, 1 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/pl_gun3.wav", gEngfuncs.pfnRandomFloat(0.92, 1.0), ATTN_NORM, 0, 98 + gEngfuncs.pfnRandomLong( 0, 3 ) );

	EV_GetGunPosition( args, vecSrc, origin );

	VectorCopy( forward, vecAiming );

	for ( i = 0; i < 3; i++ )
		vecSpread[i] = flSpread;
	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vecSpread, 8192, BULLET_PLAYER_9MM, 0, &tracerCount[idx-1] );

	if ( EV_IsLocal( idx ) )
		V_PunchAxis( 0, -2.0 );
}

void EV_FireShotGunDouble( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;

	int i, j;
	vec3_t ShellVelocity;
	vec3_t ShellOrigin;
	int shell;
	vec3_t vecSrc, vecAiming;
	vec3_t vecSpread;
	vec3_t up, right, forward;
	float flSpread = 0.01;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	AngleVectors( angles, forward, right, up );

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex ("models/shotgunshell.mdl");// brass shell

	if ( EV_IsLocal( idx ) )
	{
		// Add muzzle flash to current weapon model
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( SHOTGUN_FIRE2, 2 );
	}

	for ( j = 0; j < 2; j++ )
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 32, -12, 6 );

		EV_EjectBrass ( ShellOrigin, ShellVelocity, angles[ YAW ], shell, TE_BOUNCE_SHOTSHELL, idx, 1 );
	}

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/dbarrel1.wav", gEngfuncs.pfnRandomFloat(0.98, 1.0), ATTN_NORM, 0, 85 + gEngfuncs.pfnRandomLong( 0, 0x1f ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	if ( gEngfuncs.GetMaxClients() > 1 )
	{
		for ( i = 0; i < 3; i++ )
			vecSpread[i] = 0.17365;
		vecSpread.y = 0.04362;
		vecSpread.z = 0;
		EV_HLDM_FireBullets( idx, forward, right, up, 8, vecSrc, vecAiming, vecSpread, 2048, BULLET_PLAYER_BUCKSHOT, 0, &tracerCount[idx-1] );
	}
	else
	{
		EV_HLDM_FireBullets( idx, forward, right, up, 12, vecSrc, vecAiming, VECTOR_CONE_10DEGREES, 2048, BULLET_PLAYER_BUCKSHOT, 0, &tracerCount[idx-1] );
	}
	if ( EV_IsLocal( idx ) )
		V_PunchAxis( 0, -10.0 );
}

void EV_FireShotGunSingle( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;

	int i;
	vec3_t ShellVelocity;
	vec3_t ShellOrigin;
	int shell;
	vec3_t vecSrc, vecAiming;
	vec3_t vecSpread;
	vec3_t up, right, forward;
	float flSpread = 0.01;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	AngleVectors( angles, forward, right, up );

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex ("models/shotgunshell.mdl");// brass shell

	if ( EV_IsLocal( idx ) )
	{
		// Add muzzle flash to current weapon model
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( SHOTGUN_FIRE, 2 );

	}

	EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 32, -12, 6 );

	EV_EjectBrass ( ShellOrigin, ShellVelocity, angles[ YAW ], shell, TE_BOUNCE_SHOTSHELL, idx, 1 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/sbarrel1.wav", gEngfuncs.pfnRandomFloat(0.95, 1.0), ATTN_NORM, 0, 93 + gEngfuncs.pfnRandomLong( 0, 0x1f ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	if ( gEngfuncs.GetMaxClients() > 1 )
	{
		for ( i = 0; i < 3; i++ )
			vecSpread[i] = 0.08716;
		vecSpread.y = 0.04362;
		vecSpread.z = 0;
		EV_HLDM_FireBullets( idx, forward, right, up, 4, vecSrc, vecAiming, vecSpread, 2048, BULLET_PLAYER_BUCKSHOT, 0, &tracerCount[idx-1] );
	}
	else
	{
		EV_HLDM_FireBullets( idx, forward, right, up, 6, vecSrc, vecAiming, VECTOR_CONE_10DEGREES, 2048, BULLET_PLAYER_BUCKSHOT, 0, &tracerCount[idx-1] );
	}
	if ( EV_IsLocal( idx ) )
		V_PunchAxis( 0, -5.0 );
}

void EV_FireMP5( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;

	vec3_t ShellVelocity;
	vec3_t ShellOrigin;
	int shell;
	vec3_t vecSrc, vecAiming;
	vec3_t up, right, forward;
	float flSpread = 0.01;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	AngleVectors( angles, forward, right, up );

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex ("models/shell.mdl");// brass shell

	if ( EV_IsLocal( idx ) )
	{
		// Add muzzle flash to current weapon model
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( MP5_FIRE1 + gEngfuncs.pfnRandomLong(0,2), 2 );

	}

	EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4 );

	EV_EjectBrass ( ShellOrigin, ShellVelocity, angles[ YAW ], shell, TE_BOUNCE_SHOTSHELL, idx, 1 );

	switch( gEngfuncs.pfnRandomLong( 0, 1 ) )
	{
	case 0:
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/hks1.wav", 1, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 0xf ) );
		break;
	case 1:
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/hks2.wav", 1, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 0xf ) );
		break;
	}

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	if ( gEngfuncs.GetMaxClients() > 1 )
	{
		EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, VECTOR_CONE_6DEGREES, 8192, BULLET_PLAYER_MP5, 2, &tracerCount[idx-1] );
	}
	else
	{
		EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, VECTOR_CONE_3DEGREES, 8192, BULLET_PLAYER_MP5, 2, &tracerCount[idx-1] );
	}
	if ( EV_IsLocal( idx ) )
		V_PunchAxis( 0, gEngfuncs.pfnRandomFloat( -2, 2 ) );
}

void EV_FirePython( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;

	vec3_t vecSrc, vecAiming;
	vec3_t up, right, forward;
	float flSpread = 0.01;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	AngleVectors( angles, forward, right, up );

	if ( EV_IsLocal( idx ) )
	{
		// Python uses different body in multiplayer versus single player
		int multiplayer = gEngfuncs.GetMaxClients() == 1 ? 0 : 1;

		// Add muzzle flash to current weapon model
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( PYTHON_FIRE1, multiplayer );

	}

	switch( gEngfuncs.pfnRandomLong( 0, 1 ) )
	{
	case 0:
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/357_shot1.wav", gEngfuncs.pfnRandomFloat(0.8, 0.9), ATTN_NORM, 0, PITCH_NORM );
		break;
	case 1:
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/357_shot2.wav", gEngfuncs.pfnRandomFloat(0.8, 0.9), ATTN_NORM, 0, PITCH_NORM );
		break;
	}

	EV_GetGunPosition( args, vecSrc, origin );

	VectorCopy( forward, vecAiming );

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, VECTOR_CONE_1DEGREES, 8192, BULLET_PLAYER_357, 0, 0 );
	if ( EV_IsLocal( idx ) )
		V_PunchAxis( 0, -10.0 );
}

#define SND_CHANGE_PITCH (1 << 7)

void EV_SpinGauss( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;
	int iSoundState = 0;

	int pitch;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	pitch = args->iparam1;

	iSoundState = args->bparam1 ? SND_CHANGE_PITCH : 0;

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "ambience/pulsemachine.wav", 1.0, ATTN_NORM, iSoundState, pitch );
}

__attribute__((optimize("no-inline-functions")))
void EV_FireGauss( event_args_t *args )
{
	int idx;
	vec3_t origin;
	vec3_t angles;
	vec3_t velocity;
	float flDamage = args->fparam1;
	int primaryfire = args->bparam1;

	int m_fPrimaryFire = args->bparam1;
	int m_iWeaponVolume = GAUSS_PRIMARY_FIRE_VOLUME;
	vec3_t vecSrc;
	vec3_t vecDest;
	edict_t		*pentIgnore;
	pmtrace_t tr, beam_tr;
	float flMaxFrac = 1.0;
	int	nTotal = 0;
	int fHasPunched = 0;
	int fFirstBeam = 1;
	int	nMaxHits = 10;
	physent_t *pEntity;
	int m_iBeam, m_iGlow, m_iBalls;
	vec3_t up, right, forward;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	gEngfuncs.pEventAPI->EV_KillEvents( idx, "events/gaussspin.sc" );

//	Con_Printf( "Firing gauss with %f\n", flDamage );
	EV_GetGunPosition( args, vecSrc, origin );

	m_iBeam = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/smoke.spr" );
	m_iBalls = m_iGlow = gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/hotglow.spr" );

	AngleVectors( angles, forward, right, up );

	VectorMA( vecSrc, 8192, forward, vecDest );

	if ( EV_IsLocal( idx ) )
	{
		V_PunchAxis( 0, -2.0 );
		gEngfuncs.pEventAPI->EV_WeaponAnimation( GAUSS_FIRE2, 2 );

	}

	gEngfuncs.pEventAPI->EV_StopSound( idx, CHAN_WEAPON, "ambience/pulsemachine.wav" );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/gauss2.wav", 0.5 + flDamage * (1.0 / 400.0), ATTN_NORM, 0, 85 + gEngfuncs.pfnRandomLong( 0, 0x1f ) );

	while (flDamage > 10 && nMaxHits > 0)
	{
		nMaxHits--;

		gEngfuncs.pEventAPI->EV_SetUpPlayerPrediction( false, true );

		// Store off the old count
		gEngfuncs.pEventAPI->EV_PushPMStates();

		// Now add in all of the players.
		gEngfuncs.pEventAPI->EV_SetSolidPlayers ( idx - 1 );

		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( vecSrc, vecDest, PM_STUDIO_BOX, -1, &tr );

		gEngfuncs.pEventAPI->EV_PopPMStates();

		if ( tr.allsolid )
			break;

		pEntity = gEngfuncs.pEventAPI->EV_GetPhysent( tr.ent );
		if ( pEntity == NULL )
			break;

		if (fFirstBeam)
		{
			if ( EV_IsLocal( idx ) )
			{
				// Add muzzle flash to current weapon model
				EV_MuzzleFlash();
			}
			fFirstBeam = 0;

			gEngfuncs.pEfxAPI->R_BeamEntPoint(
				idx | 0x1000,
				tr.endpos,
				m_iBeam,
				0.1,
				m_fPrimaryFire ? 1.0 : 2.5,
				0.0,
				m_fPrimaryFire ? 128.0 : flDamage,
				0,
				0,
				0,
				m_fPrimaryFire ? 255 : 255,
				m_fPrimaryFire ? 128 : 255,
				m_fPrimaryFire ? 0 : 255
			);
		}
		else
		{
			gEngfuncs.pEfxAPI->R_BeamPoints( vecSrc,
				tr.endpos,
				m_iBeam,
				0.1,
				m_fPrimaryFire ? 1.0 : 2.5,
				0.0,
				m_fPrimaryFire ? 128.0 : flDamage,
				0,
				0,
				0,
				m_fPrimaryFire ? 255 : 255,
				m_fPrimaryFire ? 128 : 255,
				m_fPrimaryFire ? 0 : 255
			);
		}

		if ( pEntity->solid == SOLID_BSP )
		{
			float n;

			pentIgnore = NULL;

			n = -DotProduct( tr.plane.normal, forward );

			if (n < 0.5) // 60 degrees
			{
				// ALERT( at_console, "reflect %f\n", n );
				// reflect
				vec3_t r;

				VectorMA( forward, 2.0 * n, tr.plane.normal, r );

				flMaxFrac = flMaxFrac - tr.fraction;

				VectorCopy( r, forward );

				VectorMA( tr.endpos, 8.0, forward, vecSrc );
				VectorMA( vecSrc, 8192.0, forward, vecDest );

				gEngfuncs.pEfxAPI->R_TempSprite( tr.endpos, vec3_origin, 0.2, m_iGlow, kRenderGlow, kRenderFxNoDissipation, flDamage * n / 255.0, flDamage * n * 0.5 * 0.1, FTENT_FADEOUT );

				{
					vec3_t fwd;
					VectorAdd( tr.endpos, tr.plane.normal, fwd );

					gEngfuncs.pEfxAPI->R_Sprite_Trail( TE_SPRITETRAIL, tr.endpos, fwd, m_iBalls, (int)(flDamage * n * 0.3), 0.1, gEngfuncs.pfnRandomFloat( 10, 20 ) / 100.0, 100,
										255, 200 );
				}

				// lose energy
				if ( n == 0 )
				{
					n = 0.1;
				}

				flDamage = flDamage * (1 - n);

			}
			else
			{
				// tunnel
				EV_HLDM_DecalGunshot( &tr, BULLET_MONSTER_12MM, 0.5, 75, 75, 75, false, CHAR_TEX_CONCRETE );

				gEngfuncs.pEfxAPI->R_TempSprite( tr.endpos, vec3_origin, 1.0, m_iGlow, kRenderGlow, kRenderFxNoDissipation, flDamage / 255.0, 6.0, FTENT_FADEOUT );

				// limit it to one hole punch
				if (fHasPunched)
				{
					break;
				}
				fHasPunched = 1;

				// try punching through wall if secondary attack (primary is incapable of breaking through)
				if ( !m_fPrimaryFire )
				{
					vec3_t start;

					VectorMA( tr.endpos, 8.0, forward, start );

					// Store off the old count
					gEngfuncs.pEventAPI->EV_PushPMStates();

					// Now add in all of the players.
					gEngfuncs.pEventAPI->EV_SetSolidPlayers ( idx - 1 );

					gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
					gEngfuncs.pEventAPI->EV_PlayerTrace( start, vecDest, PM_STUDIO_BOX, -1, &beam_tr );

					if ( !beam_tr.allsolid )
					{
						vec3_t delta;
						float n;

						// trace backwards to find exit point

						gEngfuncs.pEventAPI->EV_PlayerTrace( beam_tr.endpos, tr.endpos, PM_STUDIO_BOX, -1, &beam_tr );

						VectorSubtract( beam_tr.endpos, tr.endpos, delta );

						n = Length( delta );

						if (n < flDamage)
						{
							if (n == 0)
								n = 1;
							flDamage -= n;

							// absorption balls
							{
								vec3_t fwd;
								VectorSubtract( tr.endpos, forward, fwd );
								gEngfuncs.pEfxAPI->R_Sprite_Trail( TE_SPRITETRAIL, tr.endpos, fwd, m_iBalls, 3, 0.1, gEngfuncs.pfnRandomFloat( 10, 20 ) / 100.0, 100,
									255, 100 );
							}

	//////////////////////////////////// WHAT TO DO HERE
							// CSoundEnt::InsertSound ( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0 );

							EV_HLDM_DecalGunshot( &beam_tr, BULLET_MONSTER_12MM, 0.65, 65, 65, 65, false, CHAR_TEX_CONCRETE );

							gEngfuncs.pEfxAPI->R_TempSprite( beam_tr.endpos, vec3_origin, 0.1, m_iGlow, kRenderGlow, kRenderFxNoDissipation, flDamage / 255.0, 6.0, FTENT_FADEOUT );

							// balls
							{
								vec3_t fwd;
								VectorSubtract( beam_tr.endpos, forward, fwd );
								gEngfuncs.pEfxAPI->R_Sprite_Trail( TE_SPRITETRAIL, beam_tr.endpos, fwd, m_iBalls, (int)(flDamage * 0.3), 0.1, gEngfuncs.pfnRandomFloat( 10, 20 ) / 100.0, 200,
									255, 40 );
							}

							VectorAdd( beam_tr.endpos, forward, vecSrc );
						}
					}
					else
					{
						flDamage = 0;
					}

					gEngfuncs.pEventAPI->EV_PopPMStates();
				}
				else
				{
					if ( m_fPrimaryFire )
					{
						// slug doesn't punch through ever with primary
						// fire, so leave a little glowy bit and make some balls
						gEngfuncs.pEfxAPI->R_TempSprite( tr.endpos, vec3_origin, 0.2, m_iGlow, kRenderGlow, kRenderFxNoDissipation, 200.0 / 255.0, 0.3, FTENT_FADEOUT );

						{
							vec3_t fwd;
							VectorAdd( tr.endpos, tr.plane.normal, fwd );
							gEngfuncs.pEfxAPI->R_Sprite_Trail( TE_SPRITETRAIL, tr.endpos, fwd, m_iBalls, 8, 0.6, gEngfuncs.pfnRandomFloat( 10, 20 ) / 100.0, 100,
								255, 200 );
						}
					}

					flDamage = 0;
				}
			}
		}
		else
		{
			VectorAdd( tr.endpos, forward, vecSrc );
		}
	}
}

void EV_VehiclePitchAdjust( event_args_t *args )
{
	int idx;
	vec3_t origin;

	unsigned short us_params;
	int noise;
	float m_flVolume;
	int pitch;
	int stop;

	char sz[ 256 ];

	idx = args->entindex;

	VectorCopy( args->origin, origin );

	us_params = (unsigned short)args->iparam1;
	stop	  = args->bparam1;

	m_flVolume	= (float)(us_params & 0x003f)/40.0;
	noise		= (int)(((us_params) >> 12 ) & 0x0007);
	pitch		= (int)( 10.0 * (float)( ( us_params >> 6 ) & 0x003f ) );

	switch ( noise )
	{
	case 1: strcpy( sz, "plats/vehicle1.wav"); break;
	case 2: strcpy( sz, "plats/vehicle2.wav"); break;
	case 3: strcpy( sz, "plats/vehicle3.wav"); break;
	case 4: strcpy( sz, "plats/vehicle4.wav"); break;
	case 5: strcpy( sz, "plats/vehicle6.wav"); break;
	case 6: strcpy( sz, "plats/vehicle7.wav"); break;
	default:
		// no sound
		strcpy( sz, "" );
		return;
	}

	if ( stop )
	{
		gEngfuncs.pEventAPI->EV_StopSound( idx, CHAN_STATIC, sz );
	}
	else
	{
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_STATIC, sz, m_flVolume, ATTN_NORM, SND_CHANGE_PITCH, pitch );
	}
}

void EV_TrainPitchAdjust( event_args_t *args )
{
	int idx;
	vec3_t origin;

	unsigned short us_params;
	int noise;
	float m_flVolume;
	int pitch;
	int stop;

	char sz[ 256 ];

	idx = args->entindex;

	VectorCopy( args->origin, origin );

	us_params = (unsigned short)args->iparam1;
	stop	  = args->bparam1;

	m_flVolume	= (float)(us_params & 0x003f)/40.0;
	noise		= (int)(((us_params) >> 12 ) & 0x0007);
	pitch		= (int)( 10.0 * (float)( ( us_params >> 6 ) & 0x003f ) );

	switch ( noise )
	{
	case 1: strcpy( sz, "plats/ttrain1.wav"); break;
	case 2: strcpy( sz, "plats/ttrain2.wav"); break;
	case 3: strcpy( sz, "plats/ttrain3.wav"); break;
	case 4: strcpy( sz, "plats/ttrain4.wav"); break;
	case 5: strcpy( sz, "plats/ttrain6.wav"); break;
	case 6: strcpy( sz, "plats/ttrain7.wav"); break;
	default:
		// no sound
		strcpy( sz, "" );
		return;
	}

	if ( stop )
	{
		gEngfuncs.pEventAPI->EV_StopSound( idx, CHAN_STATIC, sz );
	}
	else
	{
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_STATIC, sz, m_flVolume, ATTN_NORM, SND_CHANGE_PITCH, pitch );
	}
}

int EV_TFC_IsAllyTeam( int iTeam1, int iTeam2 )
{
	return 0;
}

void EV_FireUSP( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int empty;
	int silencer_on;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	empty = args->bparam1;
	silencer_on = args->bparam2;

	angles.x += args->iparam1 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		if ( silencer_on )
		{
			if ( empty )
				gEngfuncs.pEventAPI->EV_WeaponAnimation( USP_SHOOT_EMPTY, 2 );
			else
				gEngfuncs.pEventAPI->EV_WeaponAnimation( USP_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );
		}
		else
		{
			EV_MuzzleFlash();
			if ( empty )
				gEngfuncs.pEventAPI->EV_WeaponAnimation( USP_UNSIL_SHOOT_EMPTY, 2 );
			else
				gEngfuncs.pEventAPI->EV_WeaponAnimation( USP_UNSIL_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );
		}

		if ( gHUD.m_bRenderGunSmoke )
		{
			Vector smoke_origin;
			smoke_origin = ent->attachment[0];
			smoke_origin.x -= forward.x * 3;
			smoke_origin.y -= forward.y * 3;
			smoke_origin.z -= forward.z * 3;
			float base_scale = gEngfuncs.pfnRandomFloat( 0.1, 0.25 );
			EV_HLDM_CreateSmoke( smoke_origin, forward, 0, base_scale, 7, 7, 7, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( smoke_origin, forward, 20, base_scale + 0.1, 10, 10, 10, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( smoke_origin, forward, 40, base_scale, 13, 13, 13, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, -14, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, 14, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 0.5;
		ShellVelocity.z += 45;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 5 );

	if ( silencer_on )
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/usp1.wav", 1.0, 2.0, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
	else
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/usp_unsil-1.wav", 1.0, ATTN_NORM, 0, 87 + gEngfuncs.pfnRandomLong( 0, 18 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 4096, BULLET_PLAYER_45ACP, 0, &tracerCount[idx-1], 2 );
}

void EV_FireMP5N( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( MP5N_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.25, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 34, -10, -11, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 34, -10, 11, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity.z -= 50;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 13 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/mp5-1.wav", 1.0, 0.64, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_9MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireAK47( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( AK47_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.35, 20, 20, 20, RIFLESMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, -10, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, 10, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity.z -= 75;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 9 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/ak47-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_762MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireAug( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( AUG_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.26, 15, 15, 15, RIFLESMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 17, -8, -14, true );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 17, -8, 14, true );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.25;
		ShellVelocity.z -= 122;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 8 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/aug-1.wav", 1.0, ATTN_NORM * 0.6f, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_556MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireDeagle( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int empty;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	empty = args->bparam1;

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		if ( empty )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( DEAGLE_SHOOT_EMPTY, 2 );
		else
			gEngfuncs.pEventAPI->EV_WeaponAnimation( DEAGLE_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 0, 0.25, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 25, 0.3, 15, 15, 15, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 50, 0.2, 25, 25, 25, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 35, -11, -16, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 35, -11, 16, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 0.75;
		ShellVelocity.z += 25;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 5 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/deagle-1.wav", 1.0, 0.6, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_50AE, 0, &tracerCount[idx-1], 2 );
}

void EV_FireG3SG1( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( G3SG1_SHOOT + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.3, 35, 35, 35, RIFLESMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 35, 0.35, 30, 30, 30, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 70, 0.3, 25, 25, 25, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, -10, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 17, -8, 10, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.5;
		ShellVelocity.z -= 50;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 17 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/g3sg1-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.x = args->fparam1;
	vSpread.y = args->fparam2;
	vSpread.z = args->fparam1;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_762MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireGlock18( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int empty;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	empty = args->bparam1;

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		EV_MuzzleFlash();
		{
			if ( empty )
				gEngfuncs.pEventAPI->EV_WeaponAnimation( GLOCK18_SHOOT_EMPTY, 2 );
			else
				gEngfuncs.pEventAPI->EV_WeaponAnimation( GLOCK18_SHOOT3, 2 );
		}

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 0, 0.2, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 40, 0.4, 20, 20, 20, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, -14, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, 14, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 0.65;
		ShellVelocity.z += 25;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 4 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/glock18-2.wav", 1.0, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.x = args->fparam1;
	vSpread.y = args->fparam2;
	vSpread.z = args->fparam1;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 4096, BULLET_PLAYER_9MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireM249( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( M249_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.26, 15, 15, 15, RIFLESMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -10, -13, true );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -10, 13, true );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.2;
		ShellVelocity.z -= 75;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 10 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/m249-1.wav", 1.0, 0.52, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_556MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireM60( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( M60_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.26, 15, 15, 15, RIFLESMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -10, -13, true );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -10, 13, true );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.2;
		ShellVelocity.z -= 75;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 10 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/m60-1.wav", 1.0, 0.52, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_762MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireM3( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	velocity = Vector( args->velocity );

	AngleVectors( angles, forward, right, up );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( M3_FIRE1 + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.5, 25, 25, 25, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 25, 0.5, 20, 20, 20, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 50, 0.45, 15, 15, 15, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 75, 0.35, 7, 7, 7, WALLPUFF, velocity, false, 35 );
		}
	}

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/m3-1.wav", 1.0, ATTN_NORM * 0.6f, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.x = 0.0675;
	vSpread.y = 0.0675;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 9, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_BUCKSHOT, 0, &tracerCount[idx-1], 1 );
}

void EV_FireM4A1( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int silencer_on;
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	silencer_on = args->bparam1;

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		EV_MuzzleFlash();
		if ( silencer_on )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( M4A1_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );
		else
			gEngfuncs.pEventAPI->EV_WeaponAnimation( M4A1_UNSIL_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			if ( silencer_on )
				EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.3, 16, 16, 16, PISTOLSMOKE, velocity, false, 35 );
			else
				EV_HLDM_CreateSmoke( ent->attachment[2], forward, 3, 0.2, 16, 16, 16, RIFLESMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, -10, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, 10, false );

		ShellVelocity.z -= 45;
		ShellOrigin = ent->attachment[1];
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 10 );

	if ( silencer_on )
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/m4a1-1.wav", 1.0, 1.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
	else if ( gEngfuncs.pfnRandomLong( 0, 1 ) )
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/m4a1_unsil-1.wav", 1.0, 0.52, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
	else
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/m4a1_unsil-2.wav", 1.0, 0.52, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_556MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireMac10( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( MAC10_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 2, 0.25, 8, 8, 8, PISTOLSMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 32, -9, -11, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 32, -9, 11, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 0.75;
		ShellVelocity.z -= 65;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 7 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/mac10-1.wav", 1.0, 0.72, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_9MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireP228( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int empty;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	empty = args->bparam1;

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		{
			if ( empty )
				gEngfuncs.pEventAPI->EV_WeaponAnimation( P228_SHOOT_EMPTY, 2 );
			else
				gEngfuncs.pEventAPI->EV_WeaponAnimation( P228_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );
		}

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 0, 0.25, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 25, 0.3, 15, 15, 15, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 50, 0.2, 20, 20, 20, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, -14, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, 14, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 0.75;
		ShellVelocity.z += 35;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 4 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/p228-1.wav", 1.0, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_357SIG, 0, &tracerCount[idx-1], 2 );
}

void EV_FireP90( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( P90_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.16, 7, 7, 7, RIFLESMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 35, -16, -22, true );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 35, -16, 22, true );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.25;
		ShellVelocity.z -= 50;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 10 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/p90-1.wav", 1.0, 0.64, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_57MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireXM1014( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/shotgunshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( XM1014_FIRE1 + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.45, 15, 15, 15, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 40, 0.35, 9, 9, 9, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 22, -9, -11, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 22, -9, 11, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.25;
		ShellVelocity.z -= 50;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHOTSHELL, idx, 3 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/xm1014-1.wav", 1.0, 0.52, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.x = 0.0725;
	vSpread.y = 0.0725;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 6, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_BUCKSHOT, 0, &tracerCount[idx-1], 1 );
}

void EV_FireScout( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( SCOUT_SHOOT + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.45, 25, 25, 25, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 35, 0.45, 20, 20, 20, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 70, 0.35, 15, 15, 15, WALLPUFF, velocity, false, 35 );
		}
	}

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/scout_fire-1.wav", 1.0, 1.6, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.x = args->fparam1 / 1000.0;
	vSpread.y = args->fparam2 / 1000.0;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_762MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireAWP( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( AWP_SHOOT + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.5, 20, 20, 20, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 40, 0.5, 15, 15, 15, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 80, 0.45, 10, 10, 10, WALLPUFF, velocity, false, 35 );
		}
	}

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/awp1.wav", 1.0, 0.28, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_338MAG, 0, &tracerCount[idx-1], 3 );
}

void EV_FireSG552( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( SG552_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.2, 18, 18, 18, RIFLESMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, -10, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, 10, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.65;
		ShellVelocity.z -= 120;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 15 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/sg552-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_556MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireTMP( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( TMP_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.2, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 32, -6, -11, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 32, -6, 11, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.2;
		ShellVelocity.z -= 50;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
		Vector forwardscaled;
		ShellOrigin = origin;
		VectorScale( forward, 10, forwardscaled );
		VectorAdd( origin, forwardscaled, ShellOrigin );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 8 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/tmp-1.wav", 1.0, 1.6, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	vecAiming = Vector( forward );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_9MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireEliteLeft( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int bullets_left;
	float time_diff;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	bullets_left = args->iparam2;
	time_diff = args->fparam1;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		if ( bullets_left <= 1 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTLEFTLAST, 2 );
		else if ( time_diff >= 0.5 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTLEFT5, 2 );
		else if ( time_diff >= 0.4 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTLEFT4, 2 );
		else if ( time_diff >= 0.3 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTLEFT3, 2 );
		else if ( time_diff >= 0.2 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTLEFT2, 2 );
		else if ( time_diff >= 0 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTLEFT1, 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 0, 0.25, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 25, 0.3, 15, 15, 15, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 50, 0.2, 25, 25, 25, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 35, -11, -16, false );

		ShellOrigin = ent->attachment[2];
		ShellVelocity = ShellVelocity * 0.75;
		ShellVelocity.z += 25;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 5 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/elite_fire.wav", 1.0, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );
	vecSrc = vecSrc - right * 5;

	Vector vSpread;
	vSpread.x = args->fparam2;
	vSpread.y = args->iparam1 / 100.0f;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_50AE, 0, &tracerCount[idx-1], 2 );
}

void EV_FireEliteRight( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int bullets_left;
	float time_diff;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	bullets_left = args->iparam2;
	time_diff = args->fparam1;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		if ( bullets_left <= 1 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTRIGHTLAST, 2 );
		else if ( time_diff >= 0.5 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTRIGHT5, 2 );
		else if ( time_diff >= 0.4 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTRIGHT4, 2 );
		else if ( time_diff >= 0.3 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTRIGHT3, 2 );
		else if ( time_diff >= 0.2 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTRIGHT2, 2 );
		else if ( time_diff >= 0 )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( ELITE_SHOOTRIGHT1, 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[1], forward, 0, 0.25, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[1], forward, 25, 0.3, 15, 15, 15, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[1], forward, 50, 0.2, 25, 25, 25, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 35, -11, 16, false );

		ShellOrigin = ent->attachment[3];
		ShellVelocity = ShellVelocity * 0.75;
		ShellVelocity.z += 25;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 5 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/elite_fire.wav", 1.0, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );
	vecSrc = vecSrc + right * 5;

	Vector vSpread;
	vSpread = Vector( args->fparam2, args->iparam1 / 100.0f, args->fparam2 );

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_50AE, 0, &tracerCount[idx-1], 2 );
}

void EV_Knife( event_args_t *args )
{
	int idx = args->entindex;
	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( args->iparam1, 2 );
}

void EV_FireFiveSeven( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int empty;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	empty = args->bparam1;

	AngleVectors( angles, forward, right, up );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		if ( empty )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( FIVESEVEN_SHOOT_EMPTY, 2 );
		else
			gEngfuncs.pEventAPI->EV_WeaponAnimation( FIVESEVEN_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 0, 0.25, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 25, 0.3, 15, 15, 15, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 50, 0.2, 20, 20, 20, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, -14, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, 14, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 0.75;
		ShellVelocity.z += 35;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 4 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/fiveseven-1.wav", 1.0, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_57MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireUMP45( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( UMP45_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.25, 10, 10, 10, PISTOLSMOKE, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 34, -10, -11, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 34, -10, 11, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity.z -= 50;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 13 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/ump45-1.wav", 1.0, 0.64, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_45ACP, 0, &tracerCount[idx-1], 2 );
}

void EV_FireSG550( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	AngleVectors( angles, forward, right, up );

	angles.x += args->iparam1 / 100.0;
	angles.y += args->iparam2 / 100.0;

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( SG550_SHOOT + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );

		if ( gHUD.m_bRenderGunSmoke )
		{
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 3, 0.3, 35, 35, 35, RIFLESMOKE, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 35, 0.35, 30, 30, 30, WALLPUFF, velocity, false, 35 );
			EV_HLDM_CreateSmoke( ent->attachment[0], forward, 70, 0.3, 25, 25, 25, WALLPUFF, velocity, false, 35 );
		}
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, -10, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 17, -8, 10, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.5;
		ShellVelocity.z -= 50;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 17 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/sg550-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.x = args->fparam1;
	vSpread.y = args->fparam2;
	vSpread.z = args->fparam1;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_556MM, 0, &tracerCount[idx-1], 2 );
}

void CreatePoisonPop( event_args_t *args )
{
	Vector vOrigin;
	Vector vAngles, vforward, vright, vup;

	switch ( gEngfuncs.pfnRandomLong( 0, 2 ) )
	{
	case 0:
		if ( args->bparam2 )
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/law_explode.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		else
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/explode3.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		// Fall through. Each choice plays the remaining sounds.
	case 1:
		if ( args->bparam2 )
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/law_explode.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		else
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/explode4.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		// Fall through. Play the third sound as well.
	case 2:
		if ( args->bparam2 )
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/law_explode.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		else
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/explode5.wav", 1, ATTN_NORM, 0, PITCH_NORM );
	}

	int i;

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		AngleVectors( vAngles, vforward, vright, vup );
		VectorNormalize( vforward );
		vOrigin = vforward * 375 + vup * 165;
		CreatePoisonSmoke( args->origin, vOrigin, false, false, true );
	}

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		AngleVectors( vAngles, vforward, vright, vup );
		VectorNormalize( vforward );
		vOrigin = vforward * 375 + vup * 265;
		CreatePoisonSmoke( args->origin, vOrigin, false, false, true );
	}

	vAngles = Vector( 0, 45, 0 );
	AngleVectors( vAngles, vforward, vright, vup );
	VectorNormalize( vforward );
	vOrigin = vforward * 375 + vup * 120;
	CreatePoisonSmoke( args->origin, vOrigin, false, false, true );

	vAngles = Vector( 0, 270, 0 );
	AngleVectors( vAngles, vforward, vright, vup );
	VectorNormalize( vforward );
	vOrigin = vforward * 375 + vup * 120;
	CreatePoisonSmoke( args->origin, vOrigin, false, true, true );
}

void CreateSmokePop( event_args_t *args )
{
	Vector vOrigin;
	Vector vAngles, vforward, vright, vup;
	int i;

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		AngleVectors( vAngles, vforward, vright, vup );
		VectorNormalize( vforward );
		vOrigin = vforward * 375 + vup * 165;
		CreateGasSmoke( args->origin, vOrigin, false, false, true );
	}

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		AngleVectors( vAngles, vforward, vright, vup );
		VectorNormalize( vforward );
		vOrigin = vforward * 375 + vup * 265;
		CreateGasSmoke( args->origin, vOrigin, false, false, true );
	}

	vAngles = Vector( 0, 45, 0 );
	AngleVectors( vAngles, vforward, vright, vup );
	VectorNormalize( vforward );
	vOrigin = vforward * 375 + vup * 120;
	CreateGasSmoke( args->origin, vOrigin, false, false, true );

	vAngles = Vector( 0, 270, 0 );
	AngleVectors( vAngles, vforward, vright, vup );
	VectorNormalize( vforward );
	vOrigin = vforward * 375 + vup * 120;
	CreateGasSmoke( args->origin, vOrigin, false, true, true );
}

void EV_CreateSmoke( event_args_t *args )
{
	Vector origin;
	Vector angles;
	Vector velocity;
	Vector dir;

	if ( args->iparam2 == 1 )
	{
		CreateSmokePop( args );
		return;
	}

	if ( args->iparam2 == 2 )
	{
		CreatePoisonPop( args );
		return;
	}

	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	dir.x = args->fparam1;
	dir.y = args->fparam2;
	dir.z = args->iparam1 / 100.0;

	int colour = gEngfuncs.pfnRandomLong( 155, 175 );

	EV_HLDM_CreateSmoke( origin, dir, gEngfuncs.pfnRandomFloat( 5, 10 ), 1.0, colour, colour, colour, SGSMOKE_SMALL, NULL, true, 25 );

	float old_z = dir.z;
	dir = RotateVectorZ( dir, 15 );
	dir.z = old_z;
	dir.x *= 0.75;
	dir.y *= 0.75;
	dir.z *= 0.75;

	EV_HLDM_CreateSmoke( origin, dir, gEngfuncs.pfnRandomFloat( 2, 5 ), 1.2, colour, colour, colour, SGSMOKE_SMALL, NULL, true, 20 );
}

TEMPENTITY *g_DeadPlayerModels[64];

void EV_RemoveAllDecals( event_args_t *args )
{
	for ( int har = 0; har < (int)CVAR_GET_FLOAT( "r_decals" ); ++har )
		gEngfuncs.pEfxAPI->R_DecalRemoveAll( har );

	if ( g_pParticleMan )
		g_pParticleMan->ResetParticles();

	if ( g_DeadPlayerModels[0] )
	{
		for ( int i = 0; i < 64; ++i )
		{
			if ( g_DeadPlayerModels[i] )
			{
				g_DeadPlayerModels[i]->die = 0;
				g_DeadPlayerModels[i] = NULL;
			}
		}
	}
}

void RemoveBody( TEMPENTITY *te, float frametime, float current_time )
{
	if ( current_time >= te->entity.curstate.fuser2 + 5 + CVAR_GET_FLOAT( "cl_corpsestay" ) )
		te->entity.origin.z -= 5 * frametime;
}

void HitBody( TEMPENTITY *ent, struct pmtrace_s *ptr )
{
	if ( ptr->plane.normal.z > 0 )
		ent->flags |= FTENT_NOGRAVITYORCOLLISION;
}

void CreateCorpse( Vector vOrigin, Vector vAngles, const char *pModel, float flAnimTime, int iSequence, int iBody )
{
	int framecount = 255;
	int iModelIndex = gEngfuncs.pEventAPI->EV_FindModelIndex( pModel );
	TEMPENTITY *pBody = gEngfuncs.pEfxAPI->R_TempModel( vOrigin, Vector( 0, 0, 0 ), vAngles, 100,
		gEngfuncs.pEventAPI->EV_FindModelIndex( pModel ), 0 );
	if ( !pBody )
		return;

	pBody->flags |= FTENT_COLLIDEWORLD | FTENT_SPRANIMATE | FTENT_PERSIST | FTENT_CLIENTCUSTOM | FTENT_LONGTRACE;
	pBody->frameMax = framecount;
	pBody->entity.curstate.animtime = flAnimTime;
	pBody->entity.curstate.framerate = 1;
	pBody->entity.curstate.sequence = iSequence;
	pBody->entity.curstate.frame = 0;
	pBody->entity.curstate.body = iBody;
	pBody->entity.curstate.renderamt = 255;
	pBody->entity.curstate.fuser1 = gHUD.m_flTime + 1;
	pBody->entity.curstate.fuser2 = gHUD.m_flTime + CVAR_GET_FLOAT( "cl_corpsestay" );
	pBody->die = gEngfuncs.GetClientTime() + pBody->entity.curstate.fuser2 + 5;
	pBody->callback = RemoveBody;
	pBody->hitcallback = HitBody;
	pBody->bounceFactor = 0;

	for ( int i = 0; i < 64; ++i )
	{
		if ( !g_DeadPlayerModels[i] )
		{
			g_DeadPlayerModels[i] = pBody;
			break;
		}
	}
}

void EV_FireGalil( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 10000000;
	angles.y += args->iparam2 / 10000000;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( 3 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, -10, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -8, 10, false );

		ShellVelocity.z -= 75;
		ShellOrigin = ent->attachment[1];
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 9 );

	if ( gEngfuncs.pfnRandomLong( 0, 1 ) )
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/galil-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
	else
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/galil-2.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_762MM, 0, &tracerCount[idx-1], 2 );
}

void EV_FireCamera( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( CAMERA_SHOOT, 2 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/camera-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
}

void EV_FireFiberOpticCamera( event_args_t *args )
{
	int idx = args->entindex;
}

void EV_HolsterBlowtorch( event_args_t *args )
{
	blowTorchFiring = 0;
}

void EV_IdleBlowtorch( event_args_t *args )
{
	blowTorchFiring = 1;
}

// Inferred Scout setting. Retain the x87 distance copy for the first
// component of the next trace in the inlined EV_HLDM_FireBullets.
#if defined( __i386__ ) && __GNUC__ == 5 && __GNUC_MINOR__ == 4
__attribute__((optimize("no-tree-copy-prop")))
#endif
void EV_FireBlowtorch( event_args_t *args )
{
	blowTorchFiring = 2;

	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );
	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( BLOWTORCH_USE, 2 );

	Vector angles;
	VectorCopy( args->angles, angles );
	angles.x += args->iparam1 / 10000000;
	angles.y += args->iparam2 / 10000000;

	Vector up, right, forward;
	AngleVectors( angles, forward, right, up );
	Vector vecSrc;
	EV_GetGunPosition( args, vecSrc, origin );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;
	EV_HLDM_FireBullets( args->entindex, forward, right, up, 1, vecSrc, forward, vSpread, 36, BULLET_PLAYER_BLOWTORCH, 0, &tracerCount[idx-1], 2 );
}

void EV_FireFamas( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );

	angles.x += args->iparam1 / 10000000;
	angles.y += args->iparam2 / 10000000;

	AngleVectors( angles, forward, right, up );
	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/rshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( 3 + gEngfuncs.pfnRandomLong( 0, 2 ), 2 );
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 17, -8, -14, true );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 17, -8, 14, true );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 1.25;
		ShellVelocity.z -= 122;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 8 );

	if ( gEngfuncs.pfnRandomLong( 0, 1 ) )
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/famas-1.wav", 1.0, ATTN_NORM * 0.6f, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
	else
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/famas-2.wav", 1.0, ATTN_NORM * 0.6f, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_556MM, 0, &tracerCount[idx-1], 2 );
}

// The bomb and medkit events both use the torch sound in Deleted Scenes.

void EV_FireRadioControlledBomb( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( 2, 2 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/blowtorch-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
}

void EV_FireLaws( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( LAWS_SHOOT, 2 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/law_fire.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
}

void EV_FireBriefcase( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( BRIEFCASE_USE, 2 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/briefcase_use.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
}

void EV_FireMedkit( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( MEDKIT_THROW, 2 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/blowtorch-1.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
}

void EV_FireSyringe( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( 2, 2 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/syringe_use.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
}

void EV_FireZipline( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( 3, 2 );
}

void EV_FireRadio( event_args_t *args )
{
	int idx = args->entindex;
	Vector origin;
	VectorCopy( args->origin, origin );

	if ( EV_IsLocal( idx ) )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( 1, 2 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/radio_activate.wav", 1.0, 0.4, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );
}

void EV_FireShieldGun( event_args_t *args )
{
	int idx;
	Vector origin;
	Vector angles;
	Vector velocity;
	int empty;

	Vector ShellVelocity;
	Vector ShellOrigin;
	int shell;
	Vector vecSrc, vecAiming;
	Vector up, right, forward;
	float flSpread = 0.01;
	cl_entity_t *ent = GetViewEntity();
	int lefthand = !cl_righthand->value;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	velocity = Vector( args->velocity );
	VectorCopy( args->angles, angles );
	empty = args->bparam1;

	AngleVectors( angles, forward, right, up );

	angles.x += args->iparam1 / 10000000;
	angles.y += args->iparam2 / 10000000;

	shell = gEngfuncs.pEventAPI->EV_FindModelIndex( "models/pshell.mdl" );

	if ( EV_IsLocal( idx ) )
	{
		g_iShotsFired++;
		EV_MuzzleFlash();
		if ( empty )
			gEngfuncs.pEventAPI->EV_WeaponAnimation( SHIELDGUN_SHOOT_EMPTY, 2 );
		else
			gEngfuncs.pEventAPI->EV_WeaponAnimation( SHIELDGUN_SHOOT1 + gEngfuncs.pfnRandomLong( 0, 1 ), 2 );
	}

	if ( EV_IsLocal( idx ) )
	{
		if ( lefthand )
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, -14, false );
		else
			EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 36, -14, 14, false );

		ShellOrigin = ent->attachment[1];
		ShellVelocity = ShellVelocity * 0.75;
		ShellVelocity.z += 35;
	}
	else
	{
		EV_GetDefaultShellInfo( args, origin, velocity, ShellVelocity, ShellOrigin, forward, right, up, 20, -12, 4, false );
	}

	EV_EjectBrass( ShellOrigin, ShellVelocity, angles[YAW], shell, TE_BOUNCE_SHELL, idx, 4 );

	gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "weapons/fiveseven-1.wav", 1.0, ATTN_NORM, 0, 94 + gEngfuncs.pfnRandomLong( 0, 15 ) );

	EV_GetGunPosition( args, vecSrc, origin );
	VectorCopy( forward, vecAiming );

	Vector vSpread;
	vSpread.y = args->fparam2;
	vSpread.x = args->fparam1;
	vSpread.z = 0;

	EV_HLDM_FireBullets( idx, forward, right, up, 1, vecSrc, vecAiming, vSpread, 8192, BULLET_PLAYER_57MM, 0, &tracerCount[idx-1], 2 );
}

void EV_CreateGlass( event_args_t *args )
{
	if ( !args->bparam1 )
		CreateTriangle( args->origin, args->angles, args->fparam1, args->fparam2, args->iparam1 );
	else
		DecayGlass( args->origin[0], args->origin[1], args->iparam2, args->iparam1, args->fparam1, args->fparam2, args->angles );
}

void EV_GrenadeExplosion( event_args_t *args )
{
	Vector vOrigin, vVelocity;
	Vector vAngles, vforward, vright, vup;
	float flOffset;
	int i;

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		AngleVectors( vAngles, vforward, vright, vup );
		VectorNormalize( vforward );
		vVelocity = vforward * 500 + vup * 25;

		Vector vDown = args->origin;
		pmtrace_t tr;
		vDown.z -= 100;
		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( args->origin, vDown, PM_NORMAL, -1, &tr );
		if ( tr.fraction != 1.0 )
			CreateDustRing( tr.endpos, vVelocity, gEngfuncs.pfnRandomFloat( 75, 80 ) );
	}

	for ( i = 0; i < 180; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		AngleVectors( vAngles, vforward, vright, vup );

		flOffset = gEngfuncs.pfnRandomFloat( 5, 25 );
		vOrigin = Vector( args->origin ) + vup * flOffset;
		VectorNormalize( vforward );
		vVelocity = vup * (55 - 2 * flOffset);
		CreateGrenadeSmoke( vOrigin, vVelocity, true );
	}

	for ( i = 0; i < 16; i++ )
	{
		vAngles = Vector( 0, i * 45, 0 );
		AngleVectors( vAngles, vforward, vright, vup );
		VectorNormalize( vforward );
		vVelocity = vforward * gEngfuncs.pfnRandomFloat( 300, 400 ) + vup * (gEngfuncs.pfnRandomFloat( 25, 40 ) * i);
		Vector vSmokeOrigin = Vector( args->origin ) + vup * (i * 5);
		CreateGrenadeSmoke( vSmokeOrigin, vVelocity, false );
	}

	switch ( gEngfuncs.pfnRandomLong( 0, 2 ) )
	{

	case 0:
		if ( args->bparam2 )
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/law_explode.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		else
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/explode3.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		// Fall through. Each choice plays the remaining sounds.
	case 1:
		if ( args->bparam2 )
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/law_explode.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		else
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/explode4.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		// Fall through. Play the third sound as well.
	case 2:
		if ( args->bparam2 )
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/law_explode.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		else
			gEngfuncs.pEventAPI->EV_PlaySound( -1, args->origin, 0, "weapons/explode5.wav", 1, ATTN_NORM, 0, PITCH_NORM );
		break;
	}

	dlight_t *dl = gEngfuncs.pEfxAPI->CL_AllocDlight( 0 );
	VectorCopy( args->origin, dl->origin );
	dl->radius = 300;
	dl->color.r = 255;
	dl->color.g = 190;
	dl->color.b = 40;
	dl->die = gEngfuncs.GetClientTime() + 1;
	dl->decay = 275;

	Vector vDown = args->origin;
	pmtrace_t tr;
	vDown.z -= 100;
	gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
	gEngfuncs.pEventAPI->EV_PlayerTrace( args->origin, vDown, PM_NORMAL, -1, &tr );
	CreateHEGrenadeFlash( tr.endpos );

	int iMaterialIndex = g_pMaterialSystem.GetMaterialIndexAtPos( &tr, tr.endpos, vDown );
	if ( g_pMaterialSystem.GetMaterialByIndex( iMaterialIndex ) )
	{
		materials_t pGib = *g_pMaterialSystem.GetMaterialByIndex( iMaterialIndex );
		if ( pGib.m_iSpawnDebris )
		{
			int iGibNum = gEngfuncs.pfnRandomLong( 30, 55 );
			for ( int j = 0; j < iGibNum; j++ )
			{
				Vector vOrigin = tr.endpos;
				vOrigin.x += gEngfuncs.pfnRandomFloat( -50, 50 );
				vOrigin.y += gEngfuncs.pfnRandomFloat( -50, 50 );
				vOrigin.z += 1;
				pGib.m_flGravity = 0.3;
				pGib.m_flSize = pGib.m_flSize < 3 ? 20 : 10;
				CreateCustomGib( vOrigin, tr.plane.normal, pGib.m_szTextName, 3.0, &pGib );
			}
		}
	}
}
