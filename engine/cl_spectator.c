#include "quakedef.h"
#include "cl_spectator.h"
#include "cl_pred.h"
#include "in_buttons.h"
#include "triangleapi.h"

extern cl_entity_t *cl_entities;
void CL_AddStateToEntlist( physent_t *pe, entity_state_t *state );
void CL_SetUpPlayerPrediction( qboolean dopred, qboolean bIncludeLocalClient );
void CL_SetSolidPlayers( int playernum );

overviewInfo_t gDevOverview;
local_state_t spectatorState;
cvar_t dev_overview = { "dev_overview", "0" };

int CL_IsSpectateOnly( void )
{
	RecEngCL_IsSpectateOnly();
	return cls.spectator != 0;
}

int CL_IsDevOverviewMode( void )
{
	return dev_overview.value && (sv_cheats.value || cls.spectator);
}

void CL_CalculateDevOverviewParameters( void )
{
	vec3_t min, max, v;
	float xSize, ySize, xScale, yScale;
	int i;

	min[0] = min[1] = min[2] = 32000;
	max[0] = max[1] = max[2] = -32000;
	for ( i = 0; i < cl.worldmodel->numvertexes; i++ )
	{
		VectorCopy( cl.worldmodel->vertexes[i].position, v );
		if ( v[0] > max[0] ) max[0] = v[0];
		if ( v[1] > max[1] ) max[1] = v[1];
		if ( v[2] > max[2] ) max[2] = v[2];
		if ( v[0] < min[0] ) min[0] = v[0];
		if ( v[1] < min[1] ) min[1] = v[1];
		if ( v[2] < min[2] ) min[2] = v[2];
	}

	gDevOverview.z_min = max[2] + 1;
	gDevOverview.z_max = min[2] - 1;

	gDevOverview.origin[0] = (max[0] + min[0]) * 0.5;
	gDevOverview.origin[1] = (max[1] + min[1]) * 0.5;
	gDevOverview.origin[2] = (max[2] + min[2]) * 0.5;

	xSize = max[0] - min[0];
	ySize = max[1] - min[1];

	if ( xSize < ySize )
	{
		gDevOverview.rotated = false;
		xScale = 8192 / (xSize * 1.3333f);
		yScale = 8192 / ySize;
	}
	else
	{
		gDevOverview.rotated = true;
		xScale = 8192 / xSize;
		yScale = 8192 / (ySize * 1.3333f);
	}
	gDevOverview.zoom = xScale < yScale ? xScale : yScale;
}

void CL_InitSpectator( void )
{
	Q_memset( &spectatorState, 0, sizeof( spectatorState ) );
	Q_memset( &gDevOverview, 0, sizeof( gDevOverview ) );
	CL_CalculateDevOverviewParameters();

	if ( cls.spectator )
	{
		spectatorState.playerstate.number = cl.playernum + 1;
		spectatorState.playerstate.friction = 1;
		spectatorState.playerstate.usehull = 1;
		spectatorState.playerstate.movetype = MOVETYPE_NOCLIP;
		spectatorState.playerstate.gravity = 1;
		spectatorState.client.maxspeed = movevars.spectatormaxspeed;
	}
}

qboolean CL_AddEntityToPhysList( int entIndex )
{
	physent_t *pe;

	if ( pmove->numphysent >= MAX_PHYSENTS )
	{
		Con_DPrintf( "CL_AddEntityToPhysList:  pmove->numphysent >= MAX_PHYSENTS\n" );
		return false;
	}
	if ( !cl_entities[entIndex].curstate.modelindex )
		return false;

	pe = &pmove->physents[pmove->numphysent++];
	CL_AddStateToEntlist( pe, &cl_entities[entIndex].curstate );
	return true;
}

void CL_MoveSpectatorCamera( void )
{
	double time = cl.time;
	// The original records this flag as true throughout the camera update.
	qboolean added = true;

	if ( cls.state != ca_active || !cls.spectator )
		return;
	CL_SetUpPlayerPrediction( false, true );
	CL_SetSolidPlayers( cl.playernum );
	CL_RunUsercmd( &spectatorState, &spectatorState, &cl.cmd, true, &time, (unsigned int)(time * 100) );

	VectorCopy( spectatorState.client.velocity, cl.simvel );
	VectorCopy( spectatorState.playerstate.origin, cl.simorg );
	VectorCopy( spectatorState.client.punchangle, cl.punchangle );
	VectorCopy( spectatorState.client.view_ofs, cl.viewheight );
}

void CL_SetDevOverView( refdef_t *refdef )
{
	gDevOverview.origin[0] -= cl.cmd.sidemove / 128;
	gDevOverview.origin[1] -= cl.cmd.forwardmove / 128;

	if ( cl.cmd.upmove > 0 )
		gDevOverview.z_min++;
	if ( cl.cmd.upmove < 0 )
		gDevOverview.z_min--;
	if ( cl.cmd.buttons & IN_DUCK )
		gDevOverview.z_max--;
	if ( cl.cmd.buttons & IN_JUMP )
		gDevOverview.z_max++;
	if ( cl.cmd.buttons & IN_ATTACK )
		gDevOverview.zoom += 0.01f;
	if ( cl.cmd.buttons & IN_ATTACK2 )
		gDevOverview.zoom -= 0.01f;

	refdef->onlyClientDraws = false;
	VectorCopy( gDevOverview.origin, refdef->vieworg );
	refdef->vieworg[2] = 16000;
	refdef->viewangles[0] = 90;
	refdef->viewangles[1] = gDevOverview.rotated ? 90 : 0;
	refdef->viewangles[2] = 0;

	if ( dev_overview.value < 2 )
		Con_Printf( " Overview: Zoom %.2f, Map Origin (%.2f, %.2f, %.2f), Z Min %.2f, Z Max %.2f, Rotated %i\n",
			gDevOverview.zoom, gDevOverview.origin[0], gDevOverview.origin[1], gDevOverview.origin[2],
			gDevOverview.z_min, gDevOverview.z_max, gDevOverview.rotated );
}
