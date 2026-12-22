#include "quakedef.h"

void CL_Particle( vec_t *origin, int color, float life, int zpos, int zvel );
void Con_NPrintf( int idx, char *fmt, ... );
char *memfgets( byte *pMemFile, int fileSize, int *pFilePos, char *pBuffer, int bufferSize );

movevars_t movevars;
playermove_t *pmove = NULL;
cvar_t pm_showclip = { "pm_showclip", "0" };

vec_t player_mins[4][3] =
{
	{ -16, -16, -36 }, { -16, -16, -18 }, { 0, 0, 0 }, { -32, -32, -32 }
};

vec_t player_maxs[4][3] =
{
	{ 16, 16, 36 }, { 16, 16, 18 }, { 0, 0, 0 }, { 32, 32, 32 }
};

qboolean PM_AddToTouched( pmtrace_t tr, vec_t *impactvelocity )
{
	int i;
	for ( i = 0; i < pmove->numtouch; ++i )
	{
		if ( pmove->touchindex[i].ent == tr.ent )
			break;
	}
	if ( i != pmove->numtouch )
		return false;

	VectorCopy( impactvelocity, tr.deltavelocity );
	if ( pmove->numtouch >= MAX_PHYSENTS )
		pmove->Con_DPrintf( "Too many entities were touched!\n" );

	pmove->touchindex[pmove->numtouch++] = tr;
	return true;
}

void PM_StuckTouch( int hitent, pmtrace_t *ptraceresult )
{
	edict_t *info;
	int n;

	if ( !pmove->server )
		return;

	n = pmove->physents[hitent].info;
	info = EDICT_NUM( n );
	(void)info;
	PM_AddToTouched( *ptraceresult, pmove->velocity );
}

void PM_Init( playermove_t *ppm )
{
	int i;
	PM_InitBoxHull();
	for ( i = 0; i < 4; i++ )
	{
		VectorCopy( player_mins[i], ppm->player_mins[i] );
		VectorCopy( player_maxs[i], ppm->player_maxs[i] );
	}

	ppm->movevars = &movevars;
	ppm->PM_Info_ValueForKey = Info_ValueForKey;
	ppm->PM_Particle = CL_Particle;
	ppm->PM_TestPlayerPosition = PM_TestPlayerPosition;
	ppm->Con_NPrintf = Con_NPrintf;
	ppm->Con_DPrintf = Con_DPrintf;
	ppm->Con_Printf = Con_Printf;
	ppm->Sys_FloatTime = Sys_FloatTime;
	ppm->PM_StuckTouch = PM_StuckTouch;
	ppm->PM_PointContents = PM_PointContents;
	ppm->PM_TruePointContents = PM_TruePointContents;
	ppm->PM_HullPointContents = PM_HullPointContents;
	ppm->PM_PlayerTrace = PM_PlayerTrace;
	ppm->PM_TraceLine = PM_TraceLine;
	ppm->PM_TraceModel = PM_TraceModel;

	ppm->RandomLong = RandomLong;
	ppm->RandomFloat = RandomFloat;

	ppm->PM_GetModelType = PM_GetModelType;
	ppm->PM_HullForBsp = (void *(*)( physent_t *, float * ))PM_HullForBsp;
	ppm->PM_GetModelBounds = PM_GetModelBounds;

	ppm->COM_FileSize = COM_FileSize;
	ppm->COM_LoadFile = COM_LoadFile;
	ppm->COM_FreeFile = COM_FreeFile;
	ppm->memfgets = memfgets;

	ppm->PM_PlayerTraceEx = PM_PlayerTraceEx;
	ppm->PM_TestPlayerPositionEx = PM_TestPlayerPositionEx;
	ppm->PM_TraceLineEx = PM_TraceLineEx;
}
