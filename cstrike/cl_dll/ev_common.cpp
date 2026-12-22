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
// shared event functions
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "entity_state.h"
#include "cl_entity.h"

#include "r_efx.h"

#include "eventscripts.h"
#include "event_api.h"
#include "pm_shared.h"

#define IS_FIRSTPERSON_SPEC ( g_iUser1 == OBS_IN_EYE || (g_iUser1 && (gHUD.m_Spectator.m_pip->value == INSET_IN_EYE)) )
/*
=================
GetEntity

Return's the requested cl_entity_t
=================
*/
struct cl_entity_s *GetEntity( int idx )
{
	return gEngfuncs.GetEntityByIndex( idx );
}

/*
=================
GetViewEntity

Return's the current weapon/view model
=================
*/
struct cl_entity_s *GetViewEntity( void )
{
	return gEngfuncs.GetViewModel();
}

/*
=================
EV_CreateTracer

Creates a tracer effect
=================
*/
void EV_CreateTracer( float *start, float *end )
{
	gEngfuncs.pEfxAPI->R_TracerEffect( start, end );
}

/*
=================
EV_IsPlayer

Is the entity's index in the player range?
=================
*/
qboolean EV_IsPlayer( int idx )
{
	if ( idx >= 1 && idx <= gEngfuncs.GetMaxClients() )
		return true;

	return false;
}

/*
=================
EV_IsLocal

Is the entity == the local player
=================
*/
qboolean EV_IsLocal( int idx )
{
	// check if we are in some way in first person spec mode
	if ( IS_FIRSTPERSON_SPEC  )
		return (g_iUser2 == idx);
	else
		return gEngfuncs.pEventAPI->EV_IsLocal( idx - 1 ) ? true : false;
}

/*
=================
EV_GetGunPosition

Figure out the height of the gun
=================
*/
void EV_GetGunPosition( event_args_t *args, float *pos, float *origin )
{
	int idx;
	vec3_t view_ofs;

	idx = args->entindex;

	view_ofs = Vector( 0, 0, 0 );
	view_ofs[2] = 17;

	if ( EV_IsPlayer( idx ) )
	{
		// in spec mode use entity viewheigh, not own
		if ( EV_IsLocal( idx ) && !IS_FIRSTPERSON_SPEC )
		{
			// Grab predicted result for local player
			gEngfuncs.pEventAPI->EV_LocalPlayerViewheight( view_ofs );
		}
		else if ( args->ducking == 1 )
		{
			view_ofs[2] = VEC_DUCK_VIEW;
		}
	}

	VectorAdd( origin, view_ofs, pos );
}

/*
=================
EV_EjectBrass

Bullet shell casings
=================
*/
void EV_EjectBrass( float *origin, float *velocity, float rotation, int model, int soundtype, int idx, int angle_velocity )
{
	TEMPENTITY *te;
	if ( EV_IsLocal( idx ) )
	{
		vec3_t endpos;
		endpos = Vector( 0, 0, 0 );
		endpos[1] = rotation;

		g_ShellQueue.Add( gHUD.m_flTime );
		te = gEngfuncs.pEfxAPI->R_TempModel( origin, velocity, endpos, 2.0, model, soundtype );
		if ( te )
		{
			te->entity.baseline.angles[0] *= angle_velocity;
			te->entity.baseline.angles[1] *= angle_velocity;
			te->entity.baseline.angles[2] *= angle_velocity;
		}
	}
	else if ( !g_ShellQueue.Full() )
	{
		vec3_t endpos;
		endpos = Vector( 0, 0, 0 );
		endpos[1] = rotation;

		g_ShellQueue.Add( gHUD.m_flTime );
		te = gEngfuncs.pEfxAPI->R_TempModel( origin, velocity, endpos, 2.0, model, soundtype );
		if ( te )
		{
			te->entity.baseline.angles[0] *= angle_velocity;
			te->entity.baseline.angles[1] *= angle_velocity;
			te->entity.baseline.angles[2] *= angle_velocity;
		}
	}
}

/*
=================
EV_GetDefaultShellInfo

Determine where to eject shells from
=================
*/
void EV_GetDefaultShellInfo( event_args_t *args, float *origin, float *velocity, float *ShellVelocity, float *ShellOrigin, float *forward, float *right, float *up, float forwardScale, float upScale, float rightScale, bool bReverseDirection )
{
	int i;
	vec3_t view_ofs;
	float fR, fU, fF;

	int idx;

	idx = args->entindex;

	view_ofs = Vector( 0, 0, 0 );
	view_ofs[2] = DEFAULT_VIEWHEIGHT;

	if ( EV_IsPlayer( idx ) )
	{
		if ( EV_IsLocal( idx ) )
		{
			gEngfuncs.pEventAPI->EV_LocalPlayerViewheight( view_ofs );
		}
		else if ( args->ducking == 1 )
		{
			view_ofs[2] = VEC_DUCK_VIEW;
		}
	}

	float fDirection;
	if ( rightScale > 0 )
		fDirection = -1;
	else
		fDirection = 1;

	fR = gEngfuncs.pfnRandomFloat( 50, 90 ) * fDirection;
	fU = gEngfuncs.pfnRandomFloat( 75, 175 );
	fF = gEngfuncs.pfnRandomFloat( 25, 150 );

	velocity[0] *= 0.5;
	velocity[1] *= 0.5;
	velocity[2] *= 0.5;

	for ( i = 0; i < 3; i++ )
	{
		if ( bReverseDirection )
			ShellVelocity[i] = velocity[i] - right[i] * fR + up[i] * fU + forward[i] * fF;
		else
			ShellVelocity[i] = velocity[i] + right[i] * fR + up[i] * fU + forward[i] * fF;
		ShellOrigin[i] = origin[i] + velocity[i] / 5 + view_ofs[i] + up[i] * upScale + forward[i] * forwardScale + right[i] * rightScale;
	}
}

/*
=================
EV_MuzzleFlash

Flag weapon/view model for muzzle flash
=================
*/
void EV_MuzzleFlash( void )
{
	// Add muzzle flash to current weapon model
	cl_entity_t *ent = GetViewEntity();
	if ( !ent )
	{
		return;
	}

	// Or in the muzzle flash
	ent->curstate.effects |= EF_MUZZLEFLASH;
}
