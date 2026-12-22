#include <map>
#include <string>
#include <vector>
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "bot_util.h"
#include "tutor.h"
#include "tutor_cs_tutor.h"

CBaseTutor *TheTutor;

cvar_t cv_tutor_message_repeats = { "_tutor_message_repeats", "5", FCVAR_SERVER };
cvar_t cv_tutor_debug_level = { "_tutor_debug_level", "0", FCVAR_SERVER };
cvar_t cv_tutor_view_distance = { "_tutor_view_distance", "1000", FCVAR_SERVER };
cvar_t cv_tutor_viewable_check_interval = { "_tutor_bomb_viewable_check_interval", "0.5", FCVAR_SERVER };
cvar_t cv_tutor_look_distance = { "_tutor_look_distance", "200", FCVAR_SERVER };
cvar_t cv_tutor_look_angle = { "_tutor_look_angle", "10", FCVAR_SERVER };
cvar_t cv_tutor_examine_time = { "_tutor_examine_time", "0.5", FCVAR_SERVER };
cvar_t cv_tutor_message_minimum_display_time = { "_tutor_message_minimum_display_time", "1", FCVAR_SERVER };
cvar_t cv_tutor_message_character_display_time_coefficient = { "_tutor_message_character_display_time_coefficient", "0.07", FCVAR_SERVER };
cvar_t cv_tutor_hint_interval_time = { "_tutor_hint_interval_time", "10.0", FCVAR_SERVER };

static bool s_tutorDisabledThisGame;
static float s_nextCvarCheckTime;

void InstallTutor( bool start )
{
	if ( TheTutor )
	{
		delete TheTutor;
		TheTutor = NULL;
	}

	if ( start )
		TheTutor = new CCSTutor;

	s_tutorDisabledThisGame = false;
	s_nextCvarCheckTime = gpGlobals->time;
}

void Tutor_RegisterCVars( void )
{
	CVAR_REGISTER( &cv_tutor_message_repeats );
	CVAR_REGISTER( &cv_tutor_debug_level );
	CVAR_REGISTER( &cv_tutor_view_distance );
	CVAR_REGISTER( &cv_tutor_viewable_check_interval );
	CVAR_REGISTER( &cv_tutor_look_distance );
	CVAR_REGISTER( &cv_tutor_look_angle );
	CVAR_REGISTER( &cv_tutor_examine_time );
	CVAR_REGISTER( &cv_tutor_message_minimum_display_time );
	CVAR_REGISTER( &cv_tutor_message_character_display_time_coefficient );
	CVAR_REGISTER( &cv_tutor_hint_interval_time );
}

void MonitorTutorStatus( void )
{
	static cvar_t *tutor_enable;
	static bool tutor_enableCvarExists = true;

	if ( !tutor_enableCvarExists || gpGlobals->time < s_nextCvarCheckTime )
		return;

	if ( !tutor_enable )
	{
		tutor_enable = CVAR_GET_POINTER( "tutor_enable" );
		if ( !tutor_enable )
			tutor_enableCvarExists = false;
	}

	bool shouldTutorBeOn = tutor_enable && !s_tutorDisabledThisGame && tutor_enable->value > 0;

	int numHumans = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *pPlayer = static_cast<CBasePlayer *>( UTIL_PlayerByIndex( i ) );
		if ( pPlayer && !pPlayer->IsBot() )
			++numHumans;
	}

	if ( numHumans > 1 && shouldTutorBeOn )
	{
		shouldTutorBeOn = false;
		s_tutorDisabledThisGame = true;
	}

	if ( shouldTutorBeOn )
	{
		if ( !TheTutor )
		{
			CBasePlayer *localPlayer = UTIL_GetLocalPlayer();
			if ( localPlayer )
				ClientPrint( localPlayer->pev, HUD_PRINTCENTER, "#CZero_Tutor_Turned_On" );

			TheTutor = new CCSTutor;
		}
	}
	else if ( TheTutor )
	{
		CBasePlayer *localPlayer = UTIL_GetLocalPlayer();
		if ( localPlayer )
			ClientPrint( localPlayer->pev, HUD_PRINTCENTER, "#CZero_Tutor_Turned_Off" );

		delete TheTutor;
		TheTutor = NULL;
	}

	s_nextCvarCheckTime = gpGlobals->time + 1.0f;
}
