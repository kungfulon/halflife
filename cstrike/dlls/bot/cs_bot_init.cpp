#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"

cvar_t cv_bot_traceview = { "bot_traceview", "0", FCVAR_SERVER };
cvar_t cv_bot_stop = { "bot_stop", "0", FCVAR_SERVER };
cvar_t cv_bot_show_nav = { "bot_show_nav", "0", FCVAR_SERVER };
cvar_t cv_bot_show_danger = { "bot_show_danger", "0", FCVAR_SERVER };
cvar_t cv_bot_nav_edit = { "bot_nav_edit", "0", FCVAR_SERVER };
cvar_t cv_bot_nav_zdraw = { "bot_nav_zdraw", "4", FCVAR_SERVER };
cvar_t cv_bot_walk = { "bot_walk", "0", FCVAR_SERVER };
cvar_t cv_bot_difficulty = { "bot_difficulty", "0", FCVAR_SERVER };
cvar_t cv_bot_debug = { "bot_debug", "0", FCVAR_SERVER };
cvar_t cv_bot_quicksave = { "bot_quicksave", "0", FCVAR_SERVER };
cvar_t cv_bot_quota = { "bot_quota", "0", FCVAR_SERVER };
cvar_t cv_bot_quota_match = { "bot_quota_match", "0", FCVAR_SERVER };
cvar_t cv_bot_prefix = { "bot_prefix", "", FCVAR_SERVER };
cvar_t cv_bot_allow_rogues = { "bot_allow_rogues", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_pistols = { "bot_allow_pistols", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_shotguns = { "bot_allow_shotguns", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_sub_machine_guns = { "bot_allow_sub_machine_guns", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_rifles = { "bot_allow_rifles", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_machine_guns = { "bot_allow_machine_guns", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_grenades = { "bot_allow_grenades", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_snipers = { "bot_allow_snipers", "1", FCVAR_SERVER };
cvar_t cv_bot_allow_shield = { "bot_allow_shield", "1", FCVAR_SERVER };
cvar_t cv_bot_join_team = { "bot_join_team", "any", FCVAR_SERVER };
cvar_t cv_bot_join_after_player = { "bot_join_after_player", "1", FCVAR_SERVER };
cvar_t cv_bot_auto_vacate = { "bot_auto_vacate", "1", FCVAR_SERVER };
cvar_t cv_bot_zombie = { "bot_zombie", "0", FCVAR_SERVER };
cvar_t cv_bot_defer_to_human = { "bot_defer_to_human", "0", FCVAR_SERVER };
cvar_t cv_bot_chatter = { "bot_chatter", "normal", FCVAR_SERVER };
cvar_t cv_bot_profile_db = { "bot_profile_db", "BotProfile.db", FCVAR_SERVER };

extern int gmsgBotProgress;

void InstallBotControl( void )
{
	if ( TheBots )
		delete TheBots;

	TheBots = new CCSBotManager;
}

void Bot_ServerCommand( void )
{
	if ( TheBots )
	{
		const char *pcmd = CMD_ARGV( 0 );
		TheBots->ServerCommand( pcmd );
	}
}

void Bot_RegisterCvars( void )
{
	if ( !UTIL_IsGame( "czero" ) )
		return;

	CVAR_REGISTER( &cv_bot_traceview );
	CVAR_REGISTER( &cv_bot_stop );
	CVAR_REGISTER( &cv_bot_show_nav );
	CVAR_REGISTER( &cv_bot_show_danger );
	CVAR_REGISTER( &cv_bot_nav_edit );
	CVAR_REGISTER( &cv_bot_nav_zdraw );
	CVAR_REGISTER( &cv_bot_walk );
	CVAR_REGISTER( &cv_bot_difficulty );
	CVAR_REGISTER( &cv_bot_debug );
	CVAR_REGISTER( &cv_bot_quicksave );
	CVAR_REGISTER( &cv_bot_quota );
	CVAR_REGISTER( &cv_bot_quota_match );
	CVAR_REGISTER( &cv_bot_prefix );
	CVAR_REGISTER( &cv_bot_allow_rogues );
	CVAR_REGISTER( &cv_bot_allow_pistols );
	CVAR_REGISTER( &cv_bot_allow_shotguns );
	CVAR_REGISTER( &cv_bot_allow_sub_machine_guns );
	CVAR_REGISTER( &cv_bot_allow_rifles );
	CVAR_REGISTER( &cv_bot_allow_machine_guns );
	CVAR_REGISTER( &cv_bot_allow_grenades );
	CVAR_REGISTER( &cv_bot_allow_snipers );
	CVAR_REGISTER( &cv_bot_allow_shield );
	CVAR_REGISTER( &cv_bot_join_team );
	CVAR_REGISTER( &cv_bot_join_after_player );
	CVAR_REGISTER( &cv_bot_auto_vacate );
	CVAR_REGISTER( &cv_bot_zombie );
	CVAR_REGISTER( &cv_bot_defer_to_human );
	CVAR_REGISTER( &cv_bot_chatter );
	CVAR_REGISTER( &cv_bot_profile_db );
}

CCSBot::CCSBot( void ) :
	m_gameState( this ),
	m_chatter( this )
{
}

bool CCSBot::Initialize( const BotProfile *profile )
{
	CBot::Initialize( profile );

	m_diedLastRound = false;
	m_morale = POSITIVE;
	m_navNodeList = NULL;
	m_currentNode = NULL;

	m_combatRange = RANDOM_FLOAT( 325.0f, 425.0f );
	m_safeTime = 15.0f + 5.0f * GetProfile()->GetAggression();
	m_name[0] = '\0';

	ResetValues();
	StartNormalProcess();

	return true;
}

void CCSBot::ResetValues( void )
{
	m_chatter.Reset();
	m_gameState.Reset();

	m_avoid = NULL;
	m_avoidTimestamp = 0;
	m_hurryTimer.Invalidate();
	m_isStuck = false;
	m_stuckTimestamp = 0;
	m_wiggleTimestamp = 0;
	m_stuckJumpTimestamp = 0;

	m_pathLength = 0;
	m_pathIndex = 0;
	m_areaEnteredTimestamp = 0;
	m_currentArea = NULL;
	m_lastKnownArea = NULL;
	m_avoidFriendTimer.Invalidate();
	m_isFriendInTheWay = false;
	m_isWaitingBehindFriend = false;

	m_disposition = ENGAGE_AND_INVESTIGATE;
	m_enemy = NULL;
	m_isWaitingToTossGrenade = false;
	m_wasSafe = true;

	m_nearbyEnemyCount = 0;
	m_enemyPlace = 0;
	m_nearbyFriendCount = 0;
	m_closestVisibleFriend = NULL;
	m_closestVisibleHumanFriend = NULL;
	for ( int w = 0; w < (int)ARRAYSIZE( m_watchInfo ); ++w )
	{
		m_watchInfo[w].timestamp = 0;
		m_watchInfo[w].isEnemy = false;
	}

	m_isEnemyVisible = false;
	m_visibleEnemyParts = 0;
	m_lastSawEnemyTimestamp = 0;
	m_firstSawEnemyTimestamp = 0;
	m_currentEnemyAcquireTimestamp = 0;
	m_isLastEnemyDead = true;
	m_attacker = NULL;
	m_attackedTimestamp = 0;
	m_enemyDeathTimestamp = 0;
	m_lastVictimID = 0;
	m_isAimingAtEnemy = false;
	m_fireWeaponTimestamp = 0;
	m_equipTimer.Invalidate();

	m_isFollowing = false;
	m_leader = NULL;
	m_followTimestamp = 0;
	m_allowAutoFollowTime = 0;
	m_enemyQueueIndex = 0;
	m_enemyQueueCount = 0;
	m_enemyQueueAttendIndex = 0;
	m_bomber = NULL;

	m_lookAroundStateTimestamp = 0;
	m_inhibitLookAroundTimestamp = 0;
	m_lookPitch = 0;
	m_lookPitchVel = 0;
	m_lookYaw = 0;
	m_lookYawVel = 0;
	m_aimOffsetTimestamp = 0;
	m_aimSpreadTimestamp = 0;
	m_lookAtSpotState = NOT_LOOKING_AT_SPOT;
	m_spotEncounter = NULL;
	m_spotCheckTimestamp = 0;
	m_peripheralTimestamp = 0;

	m_avgVelIndex = 0;
	m_avgVelCount = 0;
	if ( pev )
		m_lastOrigin = pev->origin;
	else
		m_lastOrigin = Vector( 0, 0, 0 );

	m_lastRadioCommand = EVENT_INVALID;
	m_lastRadioRecievedTimestamp = 0;
	m_lastRadioSentTimestamp = 0;
	m_radioSubject = NULL;
	m_voiceFeedbackEndTimestamp = 0;

	m_hostageEscortCount = 0;
	m_hostageEscortCountTimestamp = 0;
	m_noisePosition = Vector( 0, 0, 0 );
	m_noiseTimestamp = 0;
	m_noiseCheckTimestamp = 0;
	m_isNoiseTravelRangeChecked = false;

	m_stateTimestamp = 0;
	m_task = SEEK_AND_DESTROY;
	m_taskEntity = NULL;

	m_approachPointCount = 0;
	m_approachPointViewPosition = Vector( 0, 0, 0 );
	m_checkedHidingSpotCount = 0;
	m_isJumpCrouching = false;
	StandUp();
	Run();
	m_mustRunTimer.Invalidate();
	m_pathLadder = NULL;
	m_repathTimer.Invalidate();
	m_huntState.ClearHuntArea();

	if ( m_diedLastRound )
		DecreaseMorale();
	m_diedLastRound = false;
	m_isRogue = false;
	m_surpriseDelay = 0;
	m_surpriseTimestamp = 0;
	m_goalEntity = NULL;
	m_avoid = NULL;
	m_enemy = NULL;

	StopAttacking();
	Idle();
}

void CCSBot::SpawnBot( void )
{
	CCSBotManager *ctrl = TheCSBots();
	ctrl->ValidateMapData();
	ResetValues();

	strcpy( m_name, STRING( pev->netname ) );
	SetState( &m_buyState );

	SetTouch( &CCSBot::BotTouch );

	if ( TheNavAreaList.empty() && !ctrl->IsLearningMap() )
	{
		ctrl->SetLearningMapFlag();
		StartLearnProcess();
	}
}

void CCSBot::RoundRespawn( void )
{
	CBasePlayer::RoundRespawn();
	EndVoiceFeedback( true );
}

void CCSBot::Disconnect( void )
{
	EndVoiceFeedback( true );
	if ( m_processMode != PROCESS_NORMAL )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgBotProgress );
			WRITE_BYTE( 2 );
		MESSAGE_END();
	}
}
