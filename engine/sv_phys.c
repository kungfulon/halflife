#define HL_ENGINE_CORE_ONLY

#include "engine_common.h"
#include "engine_files.h"
#include "conprint.h"
#include "mem.h"
#include "server.h"
#include "cmodel.h"
#include "world.h"
#include "sys.h"
#include "cmd.h"
#include "sv_proto.h"
#include "pr_edict.h"
#include "host.h"
#include "host_cmd.h"
#include "pr_dlls.h"
#include "r_studio.h"

#define PITCH 0
#define YAW   1
#define ROLL  2

cvar_t sv_friction = { "sv_friction", "4", FCVAR_SERVER };
cvar_t sv_stopspeed = { "sv_stopspeed", "100", FCVAR_SERVER };
cvar_t sv_gravity = { "sv_gravity", "800", FCVAR_SERVER };
cvar_t sv_maxvelocity = { "sv_maxvelocity", "2000" };
cvar_t sv_stepsize = { "sv_stepsize", "18", FCVAR_SERVER };
cvar_t sv_bounce = { "sv_bounce", "1", FCVAR_SERVER };
cvar_t sv_spectatormaxspeed = { "sv_spectatormaxspeed", "500" };
cvar_t sv_airaccelerate = { "sv_airaccelerate", "10", FCVAR_SERVER };
cvar_t sv_wateraccelerate = { "sv_wateraccelerate", "10", FCVAR_SERVER };
cvar_t sv_waterfriction = { "sv_waterfriction", "1", FCVAR_SERVER };
cvar_t sv_zmax = { "sv_zmax", "4096", FCVAR_SPONLY };
cvar_t sv_wateramp = { "sv_wateramp", "0" };
cvar_t sv_skyname = { "sv_skyname", "desert" };
static vec3_t vec_origin;

// This first function starts on a 16-byte boundary in .text. Stating both
// constraints keeps Scout's branch width in SV_FlyMove stable.
__attribute__((section(".text"), aligned(16)))
void SV_CheckAllEnts( void )
{
	int e;
	edict_t *check;

	for ( e = 1; e < sv.num_edicts; e++ )
	{
		check = &sv.edicts[e];
		if ( check->free )
			continue;
		if ( check->v.movetype == MOVETYPE_PUSH || check->v.movetype == MOVETYPE_NONE
			|| check->v.movetype == MOVETYPE_NOCLIP || check->v.movetype == MOVETYPE_FOLLOW )
			continue;
		if ( SV_TestEntityPosition( check ) )
			Con_Printf( "entity in invalid position\n" );
	}
}

void SV_CheckVelocity( edict_t *ent )
{
	int i;

	for ( i = 0; i < 3; i++ )
	{
		if ( IS_NAN( ent->v.velocity[i] ) )
		{
			Con_Printf( "Got a NaN velocity on %s\n", pr_strings + ent->v.classname );
			ent->v.velocity[i] = 0;
		}
		if ( IS_NAN( ent->v.origin[i] ) )
		{
			Con_Printf( "Got a NaN origin on %s\n", pr_strings + ent->v.classname );
			ent->v.origin[i] = 0;
		}
		if ( ent->v.velocity[i] > sv_maxvelocity.value )
		{
			Con_DPrintf( "Got a velocity too high on %s\n", pr_strings + ent->v.classname );
			ent->v.velocity[i] = sv_maxvelocity.value;
		}
		else if ( ent->v.velocity[i] < -sv_maxvelocity.value )
		{
			Con_DPrintf( "Got a velocity too low on %s\n", pr_strings + ent->v.classname );
			ent->v.velocity[i] = -sv_maxvelocity.value;
		}
	}
}

qboolean SV_RunThink( edict_t *ent )
{
	float thinktime;

	if ( !( ent->v.flags & FL_KILLME ) )
	{
		thinktime = ent->v.nextthink;
		if ( thinktime <= 0 || thinktime > sv.time + host_frametime )
			return true;
		if ( thinktime < sv.time )
			thinktime = sv.time;
		ent->v.nextthink = 0;
		gGlobalVariables.time = thinktime;
		gEntityInterface.pfnThink( ent );
	}

	if ( ent->v.flags & FL_KILLME )
		ED_Free( ent );
	return !ent->free;
}

void SV_Impact( edict_t *e1, edict_t *e2, trace_t *ptrace )
{
	gGlobalVariables.time = sv.time;
	if ( ( e1->v.flags | e2->v.flags ) & FL_KILLME )
		return;

	if ( e1->v.groupinfo && e2->v.groupinfo )
	{
		if ( !g_groupop )
		{
			if ( !( e1->v.groupinfo & e2->v.groupinfo ) )
				return;
		}
		else if ( g_groupop == 1 )
		{
			if ( e1->v.groupinfo & e2->v.groupinfo )
				return;
		}
	}

	if ( e1->v.solid != SOLID_NOT )
	{
		SV_SetGlobalTrace( ptrace );
		gEntityInterface.pfnTouch( e1, e2 );
	}
	if ( e2->v.solid != SOLID_NOT )
	{
		SV_SetGlobalTrace( ptrace );
		gEntityInterface.pfnTouch( e2, e1 );
	}
}

#define STOP_EPSILON 0.1

int ClipVelocity( vec_t *in, vec_t *normal, vec_t *out, float overbounce )
{
	float backoff, change, angle;
	int i, blocked;

	angle = normal[2];
	blocked = 0;
	if ( angle > 0 )
		blocked |= 1;
	if ( !angle )
		blocked |= 2;

	backoff = DotProduct( in, normal ) * overbounce;
	for ( i = 0; i < 3; i++ )
	{
		change = normal[i] * backoff;
		out[i] = in[i] - change;
		if ( out[i] > -STOP_EPSILON && out[i] < STOP_EPSILON )
			out[i] = 0;
	}
	return blocked;
}

#define MAX_CLIP_PLANES 5

int SV_FlyMove( edict_t *ent, float time, trace_t *steptrace )
{
	int bumpcount, numbumps;
	vec3_t dir;
	float d;
	int numplanes;
	vec3_t planes[MAX_CLIP_PLANES];
	vec3_t primal_velocity, original_velocity, new_velocity;
	int i, j;
	trace_t trace, test;
	vec3_t end;
	float time_left;
	int blocked;
	qboolean monsterClip = ( ent->v.flags & FL_MONSTERCLIP ) != 0;

	numbumps = 4;
	blocked = 0;
	numplanes = 0;
	VectorCopy( ent->v.velocity, original_velocity );
	VectorCopy( ent->v.velocity, primal_velocity );
	time_left = time;

	for ( bumpcount = 0; bumpcount < numbumps; bumpcount++ )
	{
		if ( !ent->v.velocity[0] && !ent->v.velocity[1] && !ent->v.velocity[2] )
			break;

		for ( i = 0; i < 3; i++ )
			end[i] = ent->v.origin[i] + time_left * ent->v.velocity[i];

		trace = SV_Move( ent->v.origin, ent->v.mins, ent->v.maxs, end, MOVE_NORMAL, ent, monsterClip );
		if ( trace.allsolid )
		{
			VectorCopy( vec3_origin, ent->v.velocity );
			return 4;
		}

		if ( trace.fraction > 0 )
		{
			test = SV_Move( trace.endpos, ent->v.mins, ent->v.maxs, trace.endpos, MOVE_NORMAL, ent, monsterClip );
			if ( test.allsolid != true )
			{
				VectorCopy( trace.endpos, ent->v.origin );
				VectorCopy( ent->v.velocity, original_velocity );
				numplanes = 0;
			}
		}
		if ( trace.fraction == 1 )
			break;

		if ( !trace.ent )
			Sys_Error( "SV_FlyMove: !trace.ent" );

		if ( trace.plane.normal[2] > 0.7 )
		{
			blocked |= 1;
			if ( trace.ent->v.solid == SOLID_BSP || trace.ent->v.movetype == MOVETYPE_PUSHSTEP
				|| trace.ent->v.solid == SOLID_SLIDEBOX || ( ent->v.flags & FL_CLIENT ) )
			{
				ent->v.flags |= FL_ONGROUND;
				ent->v.groundentity = trace.ent;
			}
		}

		if ( !trace.plane.normal[2] )
		{
			blocked |= 2;
			if ( steptrace )
				*steptrace = trace;
		}

		SV_Impact( ent, trace.ent, &trace );
		if ( ent->free )
			break;

		time_left -= time_left * trace.fraction;

		if ( numplanes >= MAX_CLIP_PLANES )
		{
			VectorCopy( vec3_origin, ent->v.velocity );
			break;
		}
		VectorCopy( trace.plane.normal, planes[numplanes] );
		numplanes++;

		if ( numplanes == 1 && ent->v.movetype == MOVETYPE_WALK
			&& ( !( ent->v.flags & FL_ONGROUND ) || ent->v.friction != 1 ) )
		{
			for ( i = 0; i < numplanes; i++ )
			{
				if ( planes[i][2] > 0.7 )
				{
					ClipVelocity( original_velocity, planes[i], new_velocity, 1 );
					VectorCopy( new_velocity, original_velocity );
				}
				else
					ClipVelocity( original_velocity, planes[i], new_velocity, 1 + sv_bounce.value * ( 1 - ent->v.friction ) );
			}
			VectorCopy( new_velocity, ent->v.velocity );
			VectorCopy( new_velocity, original_velocity );
		}
		else
		{
			// Keep a clipped velocity only if it clears every other contact plane.
			for ( i = 0; i < numplanes; i++ )
			{
				ClipVelocity( original_velocity, planes[i], new_velocity, 1 );
				for ( j = 0; j < numplanes; j++ )
				{
					if ( j != i )
						if ( DotProduct( new_velocity, planes[j] ) < 0 )
							break;
				}
				if ( j == numplanes )
					break;
			}

			if ( i != numplanes )
			{
				VectorCopy( new_velocity, ent->v.velocity );
			}
			else
			{
				if ( numplanes != 2 )
					break;
				CrossProduct( planes[0], planes[1], dir );
				d = DotProduct( dir, ent->v.velocity );
				VectorScale( dir, d, ent->v.velocity );
			}
			if ( DotProduct( ent->v.velocity, primal_velocity ) <= 0 )
			{
				VectorCopy( vec3_origin, ent->v.velocity );
				break;
			}
		}
	}
	return blocked;
}

void SV_AddGravity( edict_t *ent )
{
	float ent_gravity;

	if ( ent->v.gravity )
		ent_gravity = ent->v.gravity;
	else
		ent_gravity = 1;

	ent->v.velocity[2] -= ent_gravity * sv_gravity.value * host_frametime;
	ent->v.velocity[2] += ent->v.basevelocity[2] * host_frametime;
	ent->v.basevelocity[2] = 0;
	SV_CheckVelocity( ent );
}

void SV_AddCorrectGravity( edict_t *ent )
{
	float ent_gravity;

	if ( ent->v.gravity )
		ent_gravity = ent->v.gravity;
	else
		ent_gravity = 1;

	ent->v.velocity[2] -= ent_gravity * sv_gravity.value * 0.5 * host_frametime;
	ent->v.velocity[2] += ent->v.basevelocity[2] * host_frametime;
	ent->v.basevelocity[2] = 0;
	SV_CheckVelocity( ent );
}

void SV_FixupGravityVelocity( edict_t *ent )
{
	float ent_gravity;

	if ( ent->v.gravity )
		ent_gravity = ent->v.gravity;
	else
		ent_gravity = 1;

	ent->v.velocity[2] -= ent_gravity * sv_gravity.value * host_frametime * 0.5;
	SV_CheckVelocity( ent );
}

trace_t SV_PushEntity( edict_t *ent, vec_t *push )
{
	trace_t trace;
	vec3_t end;
	qboolean monsterClip = ( ent->v.flags & FL_MONSTERCLIP ) != 0;
	int moveType;

	VectorAdd( ent->v.origin, push, end );
	if ( ent->v.movetype == MOVETYPE_FLYMISSILE )
		moveType = MOVE_MISSILE;
	else if ( ent->v.solid == SOLID_TRIGGER || ent->v.solid == SOLID_NOT )
		moveType = MOVE_NOMONSTERS;
	else
		moveType = MOVE_NORMAL;

	trace = SV_Move( ent->v.origin, ent->v.mins, ent->v.maxs, end, moveType, ent, monsterClip );
	if ( trace.fraction != 0 )
	{
		VectorCopy( trace.endpos, ent->v.origin );
	}
	SV_LinkEdict( ent, true );
	if ( trace.ent )
		SV_Impact( ent, trace.ent, &trace );
	return trace;
}

edict_t **g_moved_edict;
vec3_t *g_moved_from;

void SV_PushMove( edict_t *pusher, float movetime )
{
	int i, e;
	edict_t *check;
	vec3_t mins, maxs, move, entorig, pushorig;
	int num_moved;

	if ( !pusher->v.velocity[0] && !pusher->v.velocity[1] && !pusher->v.velocity[2] )
	{
		pusher->v.ltime += movetime;
		return;
	}

	VectorCopy( pusher->v.origin, pushorig );
	for ( i = 0; i < 3; i++ )
	{
		move[i] = pusher->v.velocity[i] * movetime;
		mins[i] = pusher->v.absmin[i] + move[i];
		maxs[i] = pusher->v.absmax[i] + move[i];
		pusher->v.origin[i] += move[i];
	}

	pusher->v.ltime += movetime;
	SV_LinkEdict( pusher, false );
	if ( pusher->v.solid == SOLID_NOT )
		return;

	num_moved = 0;
	for ( e = 1; e < sv.num_edicts; e++ )
	{
		check = &sv.edicts[e];
		if ( check->free )
			continue;
		if ( check->v.movetype == MOVETYPE_PUSH || check->v.movetype == MOVETYPE_NONE
			|| check->v.movetype == MOVETYPE_FOLLOW || check->v.movetype == MOVETYPE_NOCLIP )
			continue;

		if ( !( check->v.flags & FL_ONGROUND ) || check->v.groundentity != pusher )
		{
			if ( check->v.absmin[0] >= maxs[0] || check->v.absmin[1] >= maxs[1]
				|| check->v.absmin[2] >= maxs[2] || check->v.absmax[0] <= mins[0]
				|| check->v.absmax[1] <= mins[1] || check->v.absmax[2] <= mins[2] )
				continue;
			if ( !SV_TestEntityPosition( check ) )
				continue;
		}

		if ( check->v.movetype != MOVETYPE_WALK )
			check->v.flags &= ~FL_ONGROUND;

		VectorCopy( check->v.origin, entorig );
		VectorCopy( check->v.origin, g_moved_from[num_moved] );
		g_moved_edict[num_moved] = check;
		num_moved++;

		pusher->v.solid = SOLID_NOT;
		SV_PushEntity( check, move );
		pusher->v.solid = SOLID_BSP;

		if ( SV_TestEntityPosition( check ) )
		{
			if ( check->v.mins[0] == check->v.maxs[0] )
				continue;
			if ( check->v.solid == SOLID_NOT || check->v.solid == SOLID_TRIGGER )
			{
				check->v.mins[0] = check->v.mins[1] = 0;
				VectorCopy( check->v.mins, check->v.maxs );
				continue;
			}

			// Restore the pusher before calling the game's blocked handler.
			VectorCopy( entorig, check->v.origin );
			SV_LinkEdict( check, true );

			VectorCopy( pushorig, pusher->v.origin );
			SV_LinkEdict( pusher, false );
			pusher->v.ltime -= movetime;

			gEntityInterface.pfnBlocked( pusher, check );

			for ( i = 0; i < num_moved; i++ )
			{
				VectorCopy( g_moved_from[i], g_moved_edict[i]->v.origin );
				SV_LinkEdict( g_moved_edict[i], false );
			}
			return;
		}
	}
}

int SV_PushRotate( edict_t *pusher, float movetime )
{
	int i, e;
	edict_t *check;
	vec3_t move, amove, entorig, pushorig;
	int num_moved;
	vec3_t org, start, end;
	vec3_t forward, right, up;
	vec3_t forwardNow, rightNow, upNow;

	if ( !pusher->v.avelocity[0] && !pusher->v.avelocity[1] && !pusher->v.avelocity[2] )
	{
		pusher->v.ltime += movetime;
		return 1;
	}

	for ( i = 0; i < 3; i++ )
		amove[i] = pusher->v.avelocity[i] * movetime;

	AngleVectors( pusher->v.angles, forwardNow, rightNow, upNow );
	VectorCopy( pusher->v.angles, pushorig );
	VectorAdd( pusher->v.angles, amove, pusher->v.angles );
	AngleVectorsTranspose( pusher->v.angles, forward, right, up );

	pusher->v.ltime += movetime;
	SV_LinkEdict( pusher, false );
	if ( pusher->v.solid == SOLID_NOT )
		return 1;

	num_moved = 0;
	for ( e = 1; e < sv.num_edicts; e++ )
	{
		check = &sv.edicts[e];
		if ( check->free )
			continue;
		if ( check->v.movetype == MOVETYPE_PUSH || check->v.movetype == MOVETYPE_NONE
			|| check->v.movetype == MOVETYPE_FOLLOW || check->v.movetype == MOVETYPE_NOCLIP )
			continue;

		if ( !( check->v.flags & FL_ONGROUND ) || check->v.groundentity != pusher )
		{
			if ( check->v.absmin[0] >= pusher->v.absmax[0] || check->v.absmin[1] >= pusher->v.absmax[1]
				|| check->v.absmin[2] >= pusher->v.absmax[2] || check->v.absmax[0] <= pusher->v.absmin[0]
				|| check->v.absmax[1] <= pusher->v.absmin[1] || check->v.absmax[2] <= pusher->v.absmin[2] )
				continue;
			if ( !SV_TestEntityPosition( check ) )
				continue;
		}

		if ( check->v.movetype != MOVETYPE_WALK )
			check->v.flags &= ~FL_ONGROUND;

		VectorCopy( check->v.origin, entorig );
		VectorCopy( check->v.origin, g_moved_from[num_moved] );
		g_moved_edict[num_moved] = check;
		num_moved++;

		if ( num_moved >= sv.max_edicts )
			Sys_Error( "Out of edicts in simulator!\n" );

		if ( check->v.movetype == MOVETYPE_PUSHSTEP )
		{
			VectorAdd( check->v.absmin, check->v.absmax, start );
			for ( i = 0; i < 3; i++ )
				start[i] = start[i] * 0.5f - pusher->v.origin[i];
		}
		else
		{
			VectorSubtract( check->v.origin, pusher->v.origin, start );
		}

		org[0] = DotProduct( start, forwardNow );
		org[1] = -DotProduct( start, rightNow );
		org[2] = DotProduct( start, upNow );

		end[0] = DotProduct( org, forward );
		end[1] = DotProduct( org, right );
		end[2] = DotProduct( org, up );
		VectorSubtract( end, start, move );

		pusher->v.solid = SOLID_NOT;
		SV_PushEntity( check, move );
		pusher->v.solid = SOLID_BSP;

		if ( check->v.movetype != MOVETYPE_PUSHSTEP )
		{
			if ( check->v.flags & FL_CLIENT )
			{
				check->v.avelocity[YAW] += amove[YAW];
				check->v.fixangle = 2;
			}
			else
			{
				check->v.angles[PITCH] += 0;
				check->v.angles[YAW] += amove[YAW];
				check->v.angles[ROLL] += 0;
			}
		}

		if ( SV_TestEntityPosition( check ) )
		{
			if ( check->v.mins[0] == check->v.maxs[0] )
				continue;
			if ( check->v.solid == SOLID_NOT || check->v.solid == SOLID_TRIGGER )
			{
				check->v.mins[0] = check->v.mins[1] = 0;
				VectorCopy( check->v.mins, check->v.maxs );
				continue;
			}

			// Restore the pusher before calling the game's blocked handler.
			VectorCopy( entorig, check->v.origin );
			SV_LinkEdict( check, true );

			VectorCopy( pushorig, pusher->v.angles );
			SV_LinkEdict( pusher, false );
			pusher->v.ltime -= movetime;

			gEntityInterface.pfnBlocked( pusher, check );

			for ( i = 0; i < num_moved; i++ )
			{
				VectorCopy( g_moved_from[i], g_moved_edict[i]->v.origin );
				if ( g_moved_edict[i]->v.flags & FL_CLIENT )
					g_moved_edict[i]->v.avelocity[YAW] = 0;
				else if ( g_moved_edict[i]->v.movetype != MOVETYPE_PUSHSTEP )
					g_moved_edict[i]->v.angles[YAW] -= amove[YAW];
				SV_LinkEdict( g_moved_edict[i], false );
			}
			return 0;
		}
	}
	return 1;
}

void SV_Physics_Pusher( edict_t *ent )
{
	float thinktime, oldltime, movetime;
	int i;

	oldltime = ent->v.ltime;
	thinktime = ent->v.nextthink;
	if ( thinktime < ent->v.ltime + host_frametime )
	{
		movetime = thinktime - ent->v.ltime;
		if ( movetime < 0 )
			movetime = 0;
	}
	else
		movetime = host_frametime;

	if ( movetime )
	{
		if ( !ent->v.avelocity[0] && !ent->v.avelocity[1] && !ent->v.avelocity[2] )
			SV_PushMove( ent, movetime );
		else if ( !ent->v.velocity[0] && !ent->v.velocity[1] && !ent->v.velocity[2] )
			SV_PushRotate( ent, movetime );
		else if ( SV_PushRotate( ent, movetime ) )
		{
			float savetime = ent->v.ltime;
			ent->v.ltime = oldltime;
			SV_PushMove( ent, movetime );
			if ( ent->v.ltime < savetime )
				ent->v.ltime = savetime;
		}
	}

	for ( i = 0; i < 3; i++ )
	{
		if ( ent->v.angles[i] < -3600 || ent->v.angles[i] > 3600 )
			ent->v.angles[i] = fmod( ent->v.angles[i], 3600 );
	}

	if ( thinktime > oldltime && ( ( ent->v.flags & FL_ALWAYSTHINK ) || thinktime <= ent->v.ltime ) )
	{
		ent->v.nextthink = 0;
		gGlobalVariables.time = sv.time;
		gEntityInterface.pfnThink( ent );
	}
}

qboolean SV_CheckWater( edict_t *ent )
{
	vec3_t point;
	int cont, truecont;

	point[0] = ( ent->v.absmin[0] + ent->v.absmax[0] ) * 0.5;
	point[1] = ( ent->v.absmin[1] + ent->v.absmax[1] ) * 0.5;
	point[2] = ent->v.absmin[2] + 1;

	ent->v.waterlevel = 0;
	ent->v.watertype = CONTENTS_EMPTY;
	g_groupmask = ent->v.groupinfo;
	truecont = cont = SV_PointContents( point );
	if ( cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT )
	{
		ent->v.watertype = cont;
		ent->v.waterlevel = 1;

		if ( ent->v.absmin[2] == ent->v.absmax[2] )
			ent->v.waterlevel = 3;
		else
		{
			point[2] = ( ent->v.absmin[2] + ent->v.absmax[2] ) * 0.5;
			g_groupmask = ent->v.groupinfo;
			cont = SV_PointContents( point );
			if ( cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT )
			{
				ent->v.waterlevel = 2;
				VectorAdd( point, ent->v.view_ofs, point );
				g_groupmask = ent->v.groupinfo;
				cont = SV_PointContents( point );
				if ( cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT )
					ent->v.waterlevel = 3;
			}
		}

		if ( truecont <= CONTENTS_CURRENT_0 && truecont >= CONTENTS_CURRENT_DOWN )
		{
			static vec3_t current_table[6] =
			{
				{ 1, 0, 0 }, { 0, 1, 0 }, { -1, 0, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }
			};
			VectorMA( ent->v.basevelocity, 50.0 * ent->v.waterlevel,
				current_table[CONTENTS_CURRENT_0 - truecont], ent->v.basevelocity );
		}
	}
	return ent->v.waterlevel > 1;
}

float SV_RecursiveWaterLevel( vec_t *center, float out, float in, int count )
{
	vec3_t test;
	float offset;

	offset = ( out - in ) * 0.5 + in;
	if ( ++count > 5 )
		return offset;

	VectorCopy( center, test );
	test[2] += offset;
	if ( SV_PointContents( test ) == CONTENTS_WATER )
		return SV_RecursiveWaterLevel( center, out, offset, count );
	return SV_RecursiveWaterLevel( center, offset, in, count );
}

float SV_Submerged( edict_t *ent )
{
	float start, end, bottom;
	vec3_t center;

	center[0] = ( ent->v.absmin[0] + ent->v.absmax[0] ) * 0.5;
	center[1] = ( ent->v.absmin[1] + ent->v.absmax[1] ) * 0.5;
	center[2] = ( ent->v.absmin[2] + ent->v.absmax[2] ) * 0.5;

	bottom = ent->v.absmin[2] - center[2];
	switch ( ent->v.waterlevel )
	{
	case 1:
		start = 0;
		end = bottom;
		return SV_RecursiveWaterLevel( center, start, end, 0 ) - bottom;
	case 3:
	{
		vec3_t point;
		VectorCopy( center, point );
		point[2] = ent->v.absmax[2];
		g_groupmask = ent->v.groupinfo;
		if ( SV_PointContents( point ) == CONTENTS_WATER )
			return ent->v.maxs[2] - ent->v.mins[2];
		// Fall through for an entity whose eye point is below its top.
	}
	case 2:
		start = ent->v.absmax[2] - center[2];
		end = 0;
		return SV_RecursiveWaterLevel( center, start, end, 0 ) - bottom;
	}
	return 0;
}

void SV_Physics_None( edict_t *ent )
{
	SV_RunThink( ent );
}

void SV_Physics_Follow( edict_t *ent )
{
	if ( !SV_RunThink( ent ) )
		return;

	if ( ent->v.aiment )
	{
		VectorAdd( ent->v.aiment->v.origin, ent->v.v_angle, ent->v.origin );
		VectorCopy( ent->v.aiment->v.angles, ent->v.angles );
		SV_LinkEdict( ent, true );
	}
	else
	{
		Con_DPrintf( "%s movetype FOLLOW with NULL aiment\n", pr_strings + ent->v.classname );
		ent->v.movetype = MOVETYPE_NONE;
	}
}

void SV_Physics_Noclip( edict_t *ent )
{
	if ( !SV_RunThink( ent ) )
		return;

	VectorMA( ent->v.angles, host_frametime, ent->v.avelocity, ent->v.angles );
	VectorMA( ent->v.origin, host_frametime, ent->v.velocity, ent->v.origin );
	SV_LinkEdict( ent, false );
}

void SV_CheckWaterTransition( edict_t *ent )
{
	int cont;
	vec3_t point;

	point[0] = ( ent->v.absmin[0] + ent->v.absmax[0] ) * 0.5;
	point[1] = ( ent->v.absmin[1] + ent->v.absmax[1] ) * 0.5;
	point[2] = ent->v.absmin[2] + 1;

	g_groupmask = ent->v.groupinfo;
	cont = SV_PointContents( point );
	if ( !ent->v.watertype )
	{
		ent->v.watertype = cont;
		ent->v.waterlevel = 1;
		return;
	}

	if ( cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT )
	{
		if ( ent->v.watertype == CONTENTS_EMPTY )
		{
			SV_StartSound( SND_ANYPLAYER, ent, 0, "player/pl_wade1.wav", 255, 1, 0, PITCH_NORM );
			ent->v.velocity[2] *= 0.5;
		}

		ent->v.watertype = cont;
		ent->v.waterlevel = 1;

		if ( ent->v.absmin[2] == ent->v.absmax[2] )
			ent->v.waterlevel = 3;
		else
		{
			point[2] = ( ent->v.absmin[2] + ent->v.absmax[2] ) * 0.5;
			g_groupmask = ent->v.groupinfo;
			cont = SV_PointContents( point );
			if ( cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT )
			{
				ent->v.waterlevel = 2;
				VectorAdd( point, ent->v.view_ofs, point );
				g_groupmask = ent->v.groupinfo;
				cont = SV_PointContents( point );
				if ( cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT )
					ent->v.waterlevel = 3;
			}
		}
		return;
	}

	if ( ent->v.watertype != CONTENTS_EMPTY )
		SV_StartSound( SND_ANYPLAYER, ent, 0, "player/pl_wade2.wav", 255, 1, 0, PITCH_NORM );
	ent->v.watertype = CONTENTS_EMPTY;
	ent->v.waterlevel = 0;
}

void SV_Physics_Toss( edict_t *ent )
{
	trace_t trace;
	vec3_t move;
	float backoff;

	SV_CheckWater( ent );
	if ( !SV_RunThink( ent ) )
		return;

	if ( ent->v.velocity[2] > 0 || !ent->v.groundentity
		|| ( ent->v.groundentity->v.flags & ( FL_MONSTER | FL_CLIENT ) ) )
		ent->v.flags &= ~FL_ONGROUND;

	if ( ( ent->v.flags & FL_ONGROUND ) && VectorCompare( ent->v.velocity, vec_origin ) )
	{
		VectorCopy( vec3_origin, ent->v.avelocity );
		if ( VectorCompare( ent->v.basevelocity, vec_origin ) )
			return;
	}

	SV_CheckVelocity( ent );
	if ( ent->v.movetype != MOVETYPE_FLY && ent->v.movetype != MOVETYPE_FLYMISSILE
		&& ent->v.movetype != MOVETYPE_BOUNCEMISSILE )
		SV_AddGravity( ent );

	VectorMA( ent->v.angles, host_frametime, ent->v.avelocity, ent->v.angles );
	VectorAdd( ent->v.velocity, ent->v.basevelocity, ent->v.velocity );
	SV_CheckVelocity( ent );
	VectorScale( ent->v.velocity, host_frametime, move );
	VectorSubtract( ent->v.velocity, ent->v.basevelocity, ent->v.velocity );

	trace = SV_PushEntity( ent, move );
	SV_CheckVelocity( ent );

	if ( trace.allsolid )
	{
		VectorCopy( vec3_origin, ent->v.velocity );
		VectorCopy( vec3_origin, ent->v.avelocity );
		return;
	}

	if ( trace.fraction == 1 )
	{
		SV_CheckWaterTransition( ent );
		return;
	}
	if ( ent->free )
		return;

	if ( ent->v.movetype == MOVETYPE_BOUNCE )
		backoff = 2 - ent->v.friction;
	else if ( ent->v.movetype == MOVETYPE_BOUNCEMISSILE )
		backoff = 2;
	else
		backoff = 1;

	ClipVelocity( ent->v.velocity, trace.plane.normal, ent->v.velocity, backoff );

	if ( trace.plane.normal[2] > 0.7 )
	{
		float vel;
		VectorAdd( ent->v.velocity, ent->v.basevelocity, move );
		vel = DotProduct( move, move );

		if ( move[2] < sv_gravity.value * host_frametime )
		{
			ent->v.flags |= FL_ONGROUND;
			ent->v.groundentity = trace.ent;
			ent->v.velocity[2] = 0;
		}

		if ( vel < 30 * 30 || ( ent->v.movetype != MOVETYPE_BOUNCE && ent->v.movetype != MOVETYPE_BOUNCEMISSILE ) )
		{
			ent->v.flags |= FL_ONGROUND;
			ent->v.groundentity = trace.ent;
			VectorCopy( vec3_origin, ent->v.velocity );
			VectorCopy( vec3_origin, ent->v.avelocity );
		}
		else
		{
			VectorScale( ent->v.velocity, ( 1.0 - trace.fraction ) * host_frametime * 0.9, move );
			VectorMA( move, ( 1.0 - trace.fraction ) * host_frametime * 0.9, ent->v.basevelocity, move );
			trace = SV_PushEntity( ent, move );
		}
	}
	SV_CheckWaterTransition( ent );
}

void PF_WaterMove( edict_t *pSelf )
{
	int flags, waterlevel, watertype;
	float drownlevel;

	if ( pSelf->v.movetype == MOVETYPE_NOCLIP )
	{
		pSelf->v.air_finished = sv.time + 12;
		return;
	}
	if ( pSelf->v.health < 0 )
		return;

	flags = pSelf->v.flags;
	waterlevel = pSelf->v.waterlevel;
	watertype = pSelf->v.watertype;
	drownlevel = pSelf->v.deadflag == DEAD_NO ? 3 : 1;

	if ( !( flags & ( FL_IMMUNE_WATER | FL_GODMODE ) ) )
	{
		if ( ( flags & FL_SWIM ) || waterlevel >= drownlevel )
		{
			if ( pSelf->v.air_finished < sv.time && pSelf->v.pain_finished < sv.time )
			{
				pSelf->v.dmg += 2;
				if ( pSelf->v.dmg > 15 )
					pSelf->v.dmg = 10;
				pSelf->v.pain_finished = sv.time + 1;
			}
		}
		else
		{
			pSelf->v.air_finished = sv.time + 12;
			pSelf->v.dmg = 2;
		}
	}

	if ( !waterlevel )
	{
		if ( flags & FL_INWATER )
		{
			switch ( RandomLong( 0, 3 ) )
			{
			case 0: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade1.wav", 255, 0.8, 0, PITCH_NORM ); break;
			case 1: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade2.wav", 255, 0.8, 0, PITCH_NORM ); break;
			case 2: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade3.wav", 255, 0.8, 0, PITCH_NORM ); break;
			case 3: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade4.wav", 255, 0.8, 0, PITCH_NORM ); break;
			}
			pSelf->v.flags = flags & ~FL_INWATER;
		}
		pSelf->v.air_finished = sv.time + 12;
		return;
	}

	if ( watertype == CONTENTS_LAVA )
	{
		if ( !( flags & ( FL_IMMUNE_LAVA | FL_GODMODE ) ) && pSelf->v.dmgtime < sv.time )
		{
			if ( pSelf->v.radsuit_finished < sv.time )
				pSelf->v.dmgtime = sv.time + 0.2;
			else
				pSelf->v.dmgtime = sv.time + 1;
		}
	}
	else if ( watertype == CONTENTS_SLIME )
	{
		if ( !( flags & ( FL_IMMUNE_SLIME | FL_GODMODE ) ) && pSelf->v.dmgtime < sv.time )
		{
			if ( pSelf->v.radsuit_finished < sv.time )
				pSelf->v.dmgtime = sv.time + 1;
		}
	}

	if ( !( flags & FL_INWATER ) )
	{
		if ( watertype == CONTENTS_WATER )
		{
			switch ( RandomLong( 0, 3 ) )
			{
			case 0: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade1.wav", 255, 0.8, 0, PITCH_NORM ); break;
			case 1: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade2.wav", 255, 0.8, 0, PITCH_NORM ); break;
			case 2: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade3.wav", 255, 0.8, 0, PITCH_NORM ); break;
			case 3: SV_StartSound( SND_ANYPLAYER, pSelf, CHAN_BODY, "player/pl_wade4.wav", 255, 0.8, 0, PITCH_NORM ); break;
			}
		}
		pSelf->v.flags = flags | FL_INWATER;
		pSelf->v.dmgtime = 0;
	}
	if ( !( flags & FL_WATERJUMP ) )
		VectorMA( pSelf->v.velocity, -0.8 * pSelf->v.waterlevel * host_frametime, pSelf->v.velocity, pSelf->v.velocity );
}

void SV_Physics_Step( edict_t *ent )
{
	qboolean wasonground, inwater;
	qboolean hitsound = false;
	float *vel;
	float speed, newspeed, control, friction;

	PF_WaterMove( ent );
	SV_CheckVelocity( ent );
	wasonground = ( ent->v.flags & FL_ONGROUND ) != 0;
	inwater = SV_CheckWater( ent );

	if ( ( ent->v.flags & FL_FLOAT ) && ent->v.waterlevel > 0 )
	{
		float waterLevel = SV_Submerged( ent ) * ent->v.skin * host_frametime;
		SV_AddGravity( ent );
		ent->v.velocity[2] += waterLevel;
	}

	if ( !wasonground && !( ent->v.flags & FL_FLY )
		&& ( !( ent->v.flags & FL_SWIM ) || ent->v.waterlevel <= 0 ) && !inwater )
	{
		SV_AddGravity( ent );
	}

	if ( !VectorCompare( ent->v.velocity, vec_origin ) || !VectorCompare( ent->v.basevelocity, vec_origin ) )
	{
		ent->v.flags &= ~FL_ONGROUND;
		if ( wasonground && !( ent->v.health <= 0 && !SV_CheckBottom( ent ) ) )
		{
			vel = ent->v.velocity;
			speed = sqrt( vel[0] * vel[0] + vel[1] * vel[1] );
			if ( speed )
			{
				friction = sv_friction.value * ent->v.friction;
				ent->v.friction = 1;
				control = speed < sv_stopspeed.value ? sv_stopspeed.value : speed;
				newspeed = speed - host_frametime * control * friction;
				if ( newspeed < 0 )
					newspeed = 0;
				newspeed /= speed;

				vel[0] *= newspeed;
				vel[1] *= newspeed;
			}
		}

		VectorAdd( ent->v.velocity, ent->v.basevelocity, ent->v.velocity );
		SV_CheckVelocity( ent );
		SV_FlyMove( ent, host_frametime, NULL );
		SV_CheckVelocity( ent );
		VectorSubtract( ent->v.velocity, ent->v.basevelocity, ent->v.velocity );
		SV_CheckVelocity( ent );

		{
			vec3_t mins, maxs, point;
			int x, y;
			VectorAdd( ent->v.origin, ent->v.mins, mins );
			VectorAdd( ent->v.origin, ent->v.maxs, maxs );
			point[2] = mins[2] - 1;
			for ( x = 0; x <= 1; x++ )
			{
				for ( y = 0; y <= 1; y++ )
				{
					point[0] = x ? maxs[0] : mins[0];
					point[1] = y ? maxs[1] : mins[1];
					g_groupmask = ent->v.groupinfo;
					if ( SV_PointContents( point ) == CONTENTS_SOLID )
					{
						ent->v.flags |= FL_ONGROUND;
						break;
					}
				}
			}
		}
		SV_LinkEdict( ent, true );
	}
	else if ( gGlobalVariables.force_retouch )
	{
		trace_t trace = SV_Move( ent->v.origin, ent->v.mins, ent->v.maxs, ent->v.origin, MOVE_NORMAL, ent,
			( ent->v.flags & FL_MONSTERCLIP ) != 0 );
		if ( ( trace.fraction < 1 || trace.startsolid ) && trace.ent )
			SV_Impact( ent, trace.ent, &trace );
	}

	SV_RunThink( ent );
	SV_CheckWaterTransition( ent );
}

void SV_Physics( void )
{
	int i;
	edict_t *ent, *groundentity;

	gGlobalVariables.time = sv.time;
	gEntityInterface.pfnStartFrame();
	for ( i = 0; i < sv.num_edicts; i++ )
	{
		ent = &sv.edicts[i];
		if ( ent->free )
			continue;

		if ( gGlobalVariables.force_retouch )
			SV_LinkEdict( ent, true );
		if ( i > 0 && i <= svs.maxclients )
			continue;

		if ( ent->v.flags & FL_ONGROUND )
		{
			groundentity = ent->v.groundentity;
			if ( groundentity && ( groundentity->v.flags & FL_CONVEYOR ) )
			{
				if ( ent->v.flags & FL_BASEVELOCITY )
					VectorMA( ent->v.basevelocity, groundentity->v.speed, groundentity->v.movedir, ent->v.basevelocity );
				else
					VectorScale( groundentity->v.movedir, groundentity->v.speed, ent->v.basevelocity );
				ent->v.flags |= FL_BASEVELOCITY;
			}
		}

		if ( !( ent->v.flags & FL_BASEVELOCITY ) )
		{
			VectorMA( ent->v.velocity, 1.0 + host_frametime * 0.5, ent->v.basevelocity, ent->v.velocity );
			VectorCopy( vec3_origin, ent->v.basevelocity );
		}
		ent->v.flags &= ~FL_BASEVELOCITY;

		if ( ent->v.movetype == MOVETYPE_PUSH )
			SV_Physics_Pusher( ent );
		else if ( ent->v.movetype == MOVETYPE_NONE )
			SV_Physics_None( ent );
		else if ( ent->v.movetype == MOVETYPE_FOLLOW )
			SV_Physics_Follow( ent );
		else if ( ent->v.movetype == MOVETYPE_NOCLIP )
			SV_Physics_Noclip( ent );
		else if ( ent->v.movetype == MOVETYPE_STEP || ent->v.movetype == MOVETYPE_PUSHSTEP )
			SV_Physics_Step( ent );
		else if ( ent->v.movetype == MOVETYPE_TOSS || ent->v.movetype == MOVETYPE_BOUNCE
			|| ent->v.movetype == MOVETYPE_BOUNCEMISSILE || ent->v.movetype == MOVETYPE_FLY
			|| ent->v.movetype == MOVETYPE_FLYMISSILE )
			SV_Physics_Toss( ent );
		else
			Sys_Error( "SV_Physics: %s bad movetype %d", pr_strings + ent->v.classname, ent->v.movetype );

		if ( ent->v.flags & FL_KILLME )
			ED_Free( ent );
	}

	if ( gGlobalVariables.force_retouch )
		gGlobalVariables.force_retouch--;
}

trace_t SV_Trace_Toss( edict_t *ent, edict_t *ignore )
{
	edict_t tempent;
	edict_t *tent;
	trace_t trace;
	vec3_t move, end;
	double save_frametime;

	save_frametime = host_frametime;
	host_frametime = 0.05;
	tent = &tempent;
	Q_memcpy( tent, ent, sizeof( *tent ) );

	do
	{
		SV_CheckVelocity( tent );
		SV_AddGravity( tent );
		VectorMA( tent->v.angles, host_frametime, tent->v.avelocity, tent->v.angles );
		VectorScale( tent->v.velocity, host_frametime, move );
		VectorAdd( tent->v.origin, move, end );
		trace = SV_Move( tent->v.origin, tent->v.mins, tent->v.maxs, end, MOVE_NORMAL, tent, false );
		VectorCopy( trace.endpos, tent->v.origin );
	} while ( !trace.ent || trace.ent == ignore );
	host_frametime = save_frametime;
	return trace;
}
