#include "engine_common.h"
#include "../common/compiler.h"
#include "server_internal.h"
#define HL_ENGINE_SOUND_NO_MIXER
#include "sound.h"
#undef HL_ENGINE_SOUND_NO_MIXER
#include "client_api.h"
#include "cmd.h"
#include "cl_tent.h"
#include "vgui_intwrap2.h"
#include "decal.h"
#include "cl_parsefn.h"
#include "cd_wrapper.h"
#include "cl_spectator.h"
#include "vid.h"
#include "event_api.h"
#include "ivoicetweak.h"
#include "steamloginfailure.h"
#ifdef SW_ENGINE
#include "d_local.h"
#include "cl_draw.h"
#include "cl_parse.h"
#include "keys.h"
#endif

void Host_EndGame( char *message, ... );

#define clc_cvarvalue 10
#define clc_cvarvalue2 11

void Draw_DecalSetName( int decal, char *name );
extern cvar_t cl_showevents;
void Con_NPrintf( int idx, char *fmt, ... );
void CL_ParseHLTV( void );
qboolean Voice_Init( const char *pCodecName, int quality );
// The C header declares () and this caller passes true. The C++ implementation takes no parameters.
void Voice_LocalPlayerTalkingAck();
int Voice_GetChannel( int nEntity );
int Voice_AssignChannel( int nEntity );
int Voice_AddIncomingData( int nChannel, const char *pchData, int nCount, int iSequenceNumber );
void CL_ProcessFile( qboolean successfully_received, const char *filename );
extern cvar_t cl_fixtimerate;
extern cvar_t cl_clockreset;
void SCR_EndLoadingPlaque( void );
void ValidateCDKey( int force, int inConnect );
void SCR_CenterPrint( char *str );
extern cvar_t sv_allow_shaders;
extern cvar_t sys_timescale;
void CL_ParseServerInfo( void );
void CL_ParseBaseline( void );
void CL_ParseStatic( void );
void CL_ParseStaticSound( void );
void CL_Restore( const char *fileName );
void AddNewUserMsg( void );
void CL_UpdateUserinfo( void );
void CL_ParseMovevars( void );
void CL_SendResourceListBlock( void );
void CL_ParseCustomization( void );
void CL_ParseSoundFade( void );
extern cvar_t cl_filterstuffcmd;
extern int g_bIsTFC;
const char *Q_stristr( const char *pStr, const char *pSearch );
void CL_ParseResourceList( void );
void CL_ParseResourceLocation( void );
void R_ParseParticleEffect( void );

typedef struct event_hook_s
{
	struct event_hook_s *next;
	char *name;
	void (*pfnEvent)(struct event_args_s *);
} event_hook_t;

static double g_clockdelta;
static event_hook_t *g_pEventHooks;

void CL_AdjustClock( void )
{
	double msec, adjust, sign;

	if ( !g_clockdelta || !cl_fixtimerate.value || fabs( g_clockdelta ) < 0.001 )
		return;

	if ( cl_fixtimerate.value < 0 )
		cl_fixtimerate.value = 7.5;

	int i = (int)(g_clockdelta * 1000.0);
	msec = i;
	sign = msec >= 0 ? -1 : 1;
	msec = fabs( msec );
	adjust = cl_fixtimerate.value;
	if ( adjust > msec )
		adjust = msec;
	adjust = sign * (adjust / 1000.0);
	if ( fabs( adjust ) < fabs( g_clockdelta ) )
	{
		g_clockdelta += adjust;
		cl.time += adjust;
	}
	if ( cl.oldtime > cl.time )
		cl.oldtime = cl.time;
}

void CL_Parse_Time( void )
{
	cl.mtime[1] = cl.mtime[0];
	cl.mtime[0] = MSG_ReadFloat();
	if ( cl.maxclients == 1 )
		cl.time = cl.mtime[0];

	double dt = cl.time - cl.mtime[0];
	if ( fabs( dt ) > cl_clockreset.value )
	{
		cl.time = cl.mtime[0];
		g_clockdelta = 0;
	}
	else if ( dt != 0 )
		g_clockdelta = dt;
	if ( cl.oldtime > cl.time )
		cl.oldtime = cl.time;
}

void CL_Parse_ClientData( void )
{
	CL_ParseClientdata();
}

void CL_Parse_Disconnect( void )
{
	char *msg = MSG_ReadString();
	SCR_EndLoadingPlaque();

	if ( msg && msg[0] )
	{
		COM_ExplainDisconnection( true, "#GameUI_DisconnectedFromServerExtended" );
		COM_ExtendedExplainDisconnection( true, msg );
		if ( !strnicmp( msg, "Invalid VALVE CD Key\n", 21 ) )
			ValidateCDKey( 1, 1 );
		else if ( !strnicmp( msg, "Invalid STEAM UserID Ticket\n", 28 ) )
			VGUI2_OnDisconnectFromServer( STEAMLOGINFAILURE_BADTICKET );
		else if ( !Q_stricmp( msg, "No Steam logon\n" ) )
			VGUI2_OnDisconnectFromServer( STEAMLOGINFAILURE_NOSTEAMLOGIN );
		else if ( !Q_stricmp( msg, "Steam connection lost\n" ) )
			VGUI2_OnDisconnectFromServer( STEAMLOGINFAILURE_CONNECTIONLOST );
		else if ( !Q_stricmp( msg, "Unable to connect to Steam\n" ) )
			VGUI2_OnDisconnectFromServer( STEAMLOGINFAILURE_NOCONNECTION );
		else if ( !Q_stricmp( msg, "This Steam account is being used in another location\n" ) )
			VGUI2_OnDisconnectFromServer( STEAMLOGINFAILURE_LOGGED_IN_ELSEWHERE );
		else if ( !Q_stricmp( msg, "VAC banned from secure server\n" ) )
			VGUI2_OnDisconnectFromServer( STEAMLOGINFAILURE_VACBANNED );
		else
			VGUI2_OnDisconnectFromServer( STEAMLOGINFAILURE_NONE );
	}
	else
		COM_ExplainDisconnection( true, "#GameUI_DisconnectedFromServer" );

	Host_EndGame( "Server disconnected\n" );
}

void CL_Parse_Version( void )
{
	int i = MSG_ReadLong();
	if ( i != PROTOCOL_VERSION )
		Host_Error( "CL_Parse_Version: Server is protocol %i instead of %i\n", i, PROTOCOL_VERSION );
}

void CL_Set_ServerExtraInfo( void )
{
	char val[32];
	char *dir = MSG_ReadString();
	int cheats_enabled = MSG_ReadByte();
	snprintf( val, sizeof( val ), "%d", cheats_enabled != 0 );
	Cvar_DirectSet( &sv_cheats, val );
	COM_AddDefaultDir( dir );
}

void CL_Parse_SetView( void )
{
	cl.viewentity = MSG_ReadShort();
}

void CL_Parse_Print( void )
{
	Con_Printf( "%s", MSG_ReadString() );
}

void CL_Parse_CenterPrint( void )
{
	SCR_CenterPrint( MSG_ReadString() );
}

qboolean AllowedCommand( const char *pCmdString, const char *pBannedString )
{
	const char *pFound = Q_stristr( pCmdString, pBannedString );
	if ( pFound )
	{
		if ( pFound == pCmdString )
			return false;
		if ( pFound[-1] == ';' || pFound[-1] == ' ' || pFound[-1] == '\n' || pFound[-1] == '\r' )
			return false;
	}
	return true;
}

qboolean ValidStuffText( const char *cmd )
{
	int i, strLen;
	const char *pos, *pos1, *pchTokCmd;
	qboolean bGoodCommand = true;

	if ( Host_IsSinglePlayerGame() && !cls.demoplayback )
		return true;

	Cmd_TokenizeString( (char *)cmd );
	pchTokCmd = Cmd_Argv( 0 );
	if ( pchTokCmd )
	{
		bGoodCommand &= Q_stristr( pchTokCmd, "connect" ) != pchTokCmd;
		bGoodCommand &= Q_stristr( pchTokCmd, "bind" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "_set" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "unbind" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "retry" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "quit" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "_restart" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "motd_write" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "motdfile" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "kill" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "exit" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "writecfg" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "cl_filterstuffcmd" ) == NULL;
		bGoodCommand &= Q_stristr( pchTokCmd, "unbindall" ) == NULL;

		if ( !bGoodCommand )
			return bGoodCommand;
	}

	bGoodCommand &= strnicmp( cmd, "alias ", 6 ) != 0;
	pos = Q_stristr( cmd, "reconnect" );
	pos1 = Q_stristr( cmd, "connect " );
	// Inferred Scout hints keep the original rescan and branch order.
	if ( HLSDK_LIKELY( pos1 && pos ) && pos1 == pos + 2 )
		pos1 = Q_stristr( pos1 + 1, "connect " );

	if ( (pos1 && pos && HLSDK_LIKELY( pos1 != pos + 2 )) || !pos )
		bGoodCommand &= AllowedCommand( pos1, "connect " );

	bGoodCommand &= AllowedCommand( cmd, "motd_write" );
	bGoodCommand &= AllowedCommand( cmd, "motdfile" );
	bGoodCommand &= AllowedCommand( cmd, "retry" );
	bGoodCommand &= AllowedCommand( cmd, "_set" );
	bGoodCommand &= Q_stristr( cmd, "bind " ) == NULL;
	bGoodCommand &= Q_stristr( cmd, "unbind " ) == NULL;
	bGoodCommand &= AllowedCommand( cmd, "quit" );
	bGoodCommand &= Q_stristr( cmd, "_restart" ) == NULL;
	bGoodCommand &= AllowedCommand( cmd, "kill" );
	bGoodCommand &= Q_stristr( cmd, "exit" ) == NULL;
	if ( !g_bIsTFC )
		bGoodCommand &= Q_stristr( cmd, "exec" ) == NULL;
	bGoodCommand &= Q_stristr( cmd, "writecfg" ) == NULL;
	bGoodCommand &= Q_stristr( cmd, "cl_filterstuffcmd" ) == NULL;
	bGoodCommand &= Q_stristr( cmd, "unbindall" ) == NULL;

	if ( cl_filterstuffcmd.value > 0 )
	{
		bGoodCommand &= Q_stristr( cmd, "ex_interp " ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "say " ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "developer" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "timerefresh" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "rate" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "cd " ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "fps_max" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "speak_enabled" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "voice_enable" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "sensitivity" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "sys_ticrate" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "setinfo" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "removedemo" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "volume" ) == NULL;
		bGoodCommand &= Q_stristr( cmd, "mp3volume" ) == NULL;

		pos = Q_stristr( cmd, "cl_" );
		if ( pos )
		{
			if ( pos == cmd || pos[-1] == ';' || pos[-1] == ' ' )
				bGoodCommand = false;
		}

		pos = Q_stristr( cmd, "gl_" );
		if ( pos )
		{
			if ( pos == cmd || pos[-1] == ';' || pos[-1] == ' ' )
				bGoodCommand = false;
		}

		pos = Q_stristr( cmd, "m_" );
		if ( pos )
		{
			if ( pos == cmd || pos[-1] == ';' || pos[-1] == ' ' )
				bGoodCommand = false;
		}

		pos = Q_stristr( cmd, "r_" );
		if ( pos )
		{
			if ( pos == cmd || pos[-1] == ' ' || pos[-1] == ';' )
				bGoodCommand = false;
		}

		pos = Q_stristr( cmd, "hud_" );
		if ( pos )
		{
			if ( pos == cmd || pos[-1] == ';' || pos[-1] == ' ' )
				bGoodCommand = false;
		}

		strLen = strlen( cmd );
		for ( i = 0; i < strLen; ++i )
		{
			if ( cmd[i] < 32 && cmd[i] != '\n' )
				bGoodCommand = false;
		}
	}
	return bGoodCommand;
}

void CL_Parse_StuffText( void )
{
	char *s = MSG_ReadString();
	Cmd_TokenizeString( s );
	const char *pchTokCmd = Cmd_Argv( 0 );
	if ( pchTokCmd && !stricmp( pchTokCmd, "allow_autoaim" ) )
	{
		if ( Cmd_Argv( 1 ) )
			Cvar_DirectSet( &sv_allow_autoaim, Cmd_Argv( 1 )[0] != '0' ? "1" : "0" );
		return;
	}
	if ( pchTokCmd && !stricmp( pchTokCmd, "allow_shaders" ) )
	{
		if ( Cmd_Argv( 1 ) )
			Cvar_DirectSet( &sv_allow_shaders, Cmd_Argv( 1 )[0] != '0' ? "1" : "0" );
		return;
	}
	if ( !ValidStuffText( s ) )
	{
		Con_Printf( "Server tried to send invalid command:\"%s\"\n", s );
		return;
	}
	Cbuf_AddFilteredText( s );
}

void CL_Parse_ServerInfo( void )
{
	CL_ParseServerInfo();
	vid.recalc_refdef = 1;
	sys_timescale.value = 1;
}

void CL_Parse_SetAngle( void )
{
	int i;

	for ( i = 0; i < 3; ++i )
		cl.viewangles[i] = MSG_ReadHiresAngle();
}

void CL_Parse_AddAngle( void )
{
	float ang = MSG_ReadHiresAngle();
	cl.viewangles[1] += ang;
}

void CL_Parse_CrosshairAngle( void )
{
	cl.crosshairangle[0] = MSG_ReadChar() * 0.2;
	cl.crosshairangle[1] = MSG_ReadChar() * 0.2;
}

void CL_Parse_LightStyle( void )
{
	int i = MSG_ReadByte();
	if ( i >= MAX_LIGHTSTYLES )
		Sys_Error( "svc_lightstyle > MAX_LIGHTSTYLES" );
	Q_strncpy( cl_lightstyle[i].map, MSG_ReadString(), sizeof( cl_lightstyle[i].map ) - 1 );
	cl_lightstyle[i].map[sizeof( cl_lightstyle[i].map ) - 1] = 0;
	cl_lightstyle[i].length = Q_strlen( cl_lightstyle[i].map );
}

void CL_Parse_StopSound( void )
{
	int i = MSG_ReadShort();
	S_StopSound( i >> 3, i & 7 );
}

void CL_Parse_Particle( void )
{
	R_ParseParticleEffect();
}

void CL_Parse_SpawnBaseline( void )
{
	CL_ParseBaseline();
}

void CL_Parse_SpawnStatic( void )
{
	CL_ParseStatic();
}

void CL_Parse_TempEntity( void )
{
	CL_ParseTEnt();
}

void CL_Parse_SetPause( void )
{
	cl.paused = MSG_ReadByte();
	if ( !VGuiWrap2_IsInCareerMatch() )
	{
		if ( cl.paused )
			CDAudio_Pause();
		else
			CDAudio_Resume();
	}
}

void CL_Parse_SignonNum( void )
{
	int i = MSG_ReadByte();
	if ( i <= cls.signon )
	{
		Con_Printf( "Received signon %i when at %i\n", i, cls.signon );
		CL_Disconnect_f();
		return;
	}
	cls.signon = i;
	CL_SignonReply();
}

void CL_Parse_SpawnStaticSound( void )
{
	CL_ParseStaticSound();
}

void CL_Parse_CDTrack( void )
{
	cl.cdtrack = MSG_ReadByte();
	cl.looptrack = MSG_ReadByte();
	if ( COM_CheckParm( "-nocdaudio" ) )
		return;
	if ( (cls.demoplayback || cls.demorecording) && cls.forcetrack != -1 )
		CDAudio_Play( cls.forcetrack, true );
	else
		CDAudio_Play( cl.cdtrack, true );
}

void CL_Parse_Restore( void )
{
	CL_Restore( MSG_ReadString() );
}

void CL_Parse_WeaponAnim( void )
{
	cl.weaponstarttime = 0;
	cl.weaponsequence = MSG_ReadByte();
	cl.viewent.curstate.body = MSG_ReadByte();
}

void CL_Parse_DecalName( void )
{
	int i = MSG_ReadByte();
	Draw_DecalSetName( i, MSG_ReadString() );
}

void CL_Parse_RoomType( void )
{
	Cvar_SetValue( "room_type", MSG_ReadShort() );
}

void CL_Parse_NewUserMsg( void )
{
	AddNewUserMsg();
}

void CL_Parse_UpdateUserInfo( void )
{
	CL_UpdateUserinfo();
}

void CL_Parse_Damage( void )
{
}

void CL_Parse_KilledMonster( void )
{
}

void CL_Parse_FoundSecret( void )
{
}

void CL_Parse_Intermission( void )
{
	cl.intermission = 1;
	vid.recalc_refdef = 1;
}

void CL_Parse_Finale( void )
{
	cl.intermission = 2;
	vid.recalc_refdef = 1;
	SCR_CenterPrint( MSG_ReadString() );
}

void CL_Parse_CutScene( void )
{
	cl.intermission = 3;
	vid.recalc_refdef = 1;
	SCR_CenterPrint( MSG_ReadString() );
}

void CL_Parse_PacketEntities( void )
{
	cls.playerbits = 0;
	CL_ParsePacketEntities( false, &cls.playerbits );
	CL_SetSolidEntities();
}

void CL_Parse_DeltaPacketEntities( void )
{
	cls.playerbits = 0;
	CL_ParsePacketEntities( true, &cls.playerbits );
	CL_SetSolidEntities();
}

void CL_Parse_Choke( void )
{
	cl.frames[cls.netchan.incoming_sequence & CL_UPDATE_MASK].choked = true;
}

void CL_Parse_ResourceList( void )
{
	CL_ParseResourceList();
}

void CL_Parse_ResourceLocation( void )
{
	CL_ParseResourceLocation();
}

void CL_Parse_NewMoveVars( void )
{
	CL_ParseMovevars();
}

void CL_Parse_ResourceRequest( void )
{
	CL_SendResourceListBlock();
}

void CL_Parse_Customization( void )
{
	CL_ParseCustomization();
}

void CL_Parse_SoundFade( void )
{
	CL_ParseSoundFade();
}

void CL_ResetEvent( event_info_t *ei )
{
	ei->index = 0;
	Q_memset( &ei->args, 0, sizeof( ei->args ) );
	ei->fire_time = 0;
	ei->flags = 0;
}

void CL_CalcPlayerVelocity( int idx, vec_t *velocity )
{
	clientdata_t *pcd;

	velocity[0] = 0;
	velocity[1] = 0;
	velocity[2] = 0;
	if ( idx <= 0 || idx > cl.maxclients )
		return;
	if ( idx - 1 == cl.playernum )
	{
		pcd = &cl.frames[cl.parsecountmod].clientdata;
		VectorCopy( pcd->velocity, velocity );
	}
	else
	{
		vec3_t delta;
		VectorSubtract( cl_entities[idx].curstate.velocity, cl_entities[idx].prevstate.velocity, delta );
		float dt = cl_entities[idx].curstate.animtime - cl_entities[idx].prevstate.animtime;
		if ( dt )
			VectorScale( delta, 1.0 / dt, velocity );
		else
		{
			VectorCopy( cl_entities[idx].curstate.velocity, velocity );
		}
	}
}

void CL_DescribeEvent( int slot, char *eventname )
{
	if ( !cl_showevents.value || !eventname )
		return;
	int idx = slot & 31;
	Con_NPrintf( idx, "%i %f %s", slot, cl.time, eventname );
}

void CL_FireEvents( void )
{
	int i;
	event_state_t *es = &cl.events;
	event_info_t *ei;
	event_hook_t *hook;

	for ( i = 0; i < MAX_EVENT_QUEUE; ++i )
	{
		ei = &es->ei[i];
		if ( !ei->index )
			continue;
		if ( ei->fire_time && ei->fire_time > cl.time )
			continue;
		hook = CL_FindEventHook( (char *)cl.event_precache[ei->index].filename );
		if ( hook )
		{
			CL_DescribeEvent( i, (char *)cl.event_precache[ei->index].filename );
			hook->pfnEvent( &ei->args );
		}
		else
			Con_DPrintf( "CL_FireEvents:  Unknown event %i:%s\n", ei->index, cl.event_precache[ei->index].filename );
		CL_ResetEvent( ei );
	}
}

event_info_t *CL_FindEmptyEvent( void )
{
	int i;
	event_state_t *es = &cl.events;
	event_info_t *ei;

	for ( i = 0; i < MAX_EVENT_QUEUE; ++i )
	{
		ei = &es->ei[i];
		if ( ei->index )
			continue;
		return ei;
	}
	return NULL;
}

event_info_t *CL_FindUnreliableEvent( void )
{
	int i;
	event_state_t *es = &cl.events;
	event_info_t *ei;

	for ( i = 0; i < MAX_EVENT_QUEUE; ++i )
	{
		ei = &es->ei[i];
		if ( !ei->index )
			return ei;
		if ( ei->flags & FEV_RELIABLE )
			continue;
		return ei;
	}
	return NULL;
}

void CL_ClientQueueEvent( int flags, int index, int client_index, float delay, event_args_t *pargs )
{
	event_info_t *ei = CL_FindEmptyEvent();
	if ( !ei )
	{
		if ( !(flags & FEV_RELIABLE) )
			return;
		ei = CL_FindUnreliableEvent();
		if ( !ei )
			return;
	}

	ei->index = index;
	ei->packet_index = 0;
	ei->args = *pargs;
	if ( delay == 0.0 )
		ei->fire_time = 0;
	else
		ei->fire_time = cl.time + delay;
	ei->flags = flags;
}

void CL_QueueEvent( int flags, int index, float delay, event_args_t *pargs )
{
	event_info_t *ei = CL_FindEmptyEvent();
	if ( !ei && !(flags & FEV_RELIABLE) )
		return;

	if ( !ei )
	{
		ei = CL_FindUnreliableEvent();
		if ( !ei )
			return;
	}

	ei->index = index;
	ei->packet_index = 0;
	ei->args = *pargs;
	if ( !delay )
		ei->fire_time = 0.0f;
	else
		ei->fire_time = cl.time + delay;
	ei->flags = flags;
}

void CL_ParseEvent( void )
{
	int i, num_events, event_index, referenced, packet_index;
	qboolean hasargs, hasdelay;
	float delay = 0;
	event_args_t nullargs, newargs;
	event_args_t *from = &nullargs, *to = &newargs;
	packet_entities_t *pack;
	entity_state_t *state;
	delta_t **ppevent = DELTA_LookupRegistration( "event_t" );

	Q_memset( &nullargs, 0, sizeof( nullargs ) );
	Q_memset( &newargs, 0, sizeof( newargs ) );
	MSG_StartBitReading( &net_message );
	num_events = MSG_ReadBits( 5 );
	for ( i = 0; i < num_events; ++i )
	{
		event_index = MSG_ReadBits( 10 );
		referenced = MSG_ReadBits( 1 );
		packet_index = -1;
		if ( referenced )
			packet_index = MSG_ReadBits( 11 );

		hasargs = MSG_ReadBits( 1 );
		if ( hasargs )
			DELTA_ParseDelta( (byte *)from, (byte *)to, *ppevent, sizeof( *to ) );

		hasdelay = MSG_ReadBits( 1 );
		if ( hasdelay )
			delay = MSG_ReadBits( 16 ) / 100.0;

		if ( packet_index == -1 )
			continue;

		pack = &cl.frames[cl.parsecountmod].packet_entities;
		if ( packet_index < pack->num_entities )
		{
			state = &pack->entities[packet_index];
			to->entindex = state->number;
			if ( VectorCompare( to->origin, vec3_origin ) )
			{
				VectorCopy( state->origin, to->origin );
			}
			if ( VectorCompare( to->angles, vec3_origin ) )
			{
				VectorCopy( state->angles, to->angles );
			}
			COM_NormalizeAngles( to->angles );
			if ( state->number > 0 && state->number <= cl.maxclients )
			{
				to->angles[0] *= -3;
				CL_CalcPlayerVelocity( state->number, to->velocity );
				to->ducking = state->usehull == 1;
			}
		}
		else if ( !to->entindex )
			Con_DPrintf( "CL_ParseEvent:  Received non-packet entity index 0 for event\n" );
		else if ( to->entindex > 0 && to->entindex <= cl.maxclients )
			to->angles[0] *= -3;

		CL_QueueEvent( 0, event_index, delay, to );
	}
	MSG_EndBitReading( &net_message );
}

void CL_Parse_ReliableEvent( void )
{
	int event_index;
	qboolean hasdelay;
	float delay = 0;
	event_args_t nullargs, newargs;
	event_args_t *from, *to;
	delta_t **ppevent = NULL;

	ppevent = DELTA_LookupRegistration( "event_t" );

	Q_memset( &nullargs, 0, sizeof( nullargs ) );
	Q_memset( &newargs, 0, sizeof( newargs ) );
	MSG_StartBitReading( &net_message );
	event_index = MSG_ReadBits( 10 );
	from = &nullargs;
	to = &newargs;
	DELTA_ParseDelta( (byte *)from, (byte *)to, *ppevent, sizeof( *to ) );
	hasdelay = MSG_ReadBits( 1 ) != 0;
	if ( hasdelay )
		delay = MSG_ReadBits( 16 ) / 100.0f;

	if ( to->entindex > 0 && to->entindex <= cl.maxclients )
		to->angles[0] *= -3;

	CL_QueueEvent( FEV_RELIABLE, event_index, delay, to );
	MSG_EndBitReading( &net_message );
}

void CL_Parse_Pings( void )
{
	int i;
	qboolean hasping;
	int ping, packet_loss;

	MSG_StartBitReading( &net_message );
	while ( (hasping = MSG_ReadBits( 1 )) )
	{
		i = MSG_ReadBits( 5 );
		ping = MSG_ReadBits( 12 );
		packet_loss = MSG_ReadBits( 7 );
		cl.players[i].ping = ping;
		cl.players[i].packet_loss = packet_loss;
	}
	MSG_EndBitReading( &net_message );
}

void CL_Parse_HLTV( void )
{
	CL_ParseHLTV();
}

void CL_Parse_Director( void )
{
	int length = MSG_ReadByte();
	ClientDLL_DirectorMessage( length, net_message.data + msg_readcount );
	msg_readcount += length;
}

void CL_Parse_Timescale( void )
{
	sys_timescale.value = MSG_ReadFloat();
	if ( (!cls.spectator && !cls.demoplayback) || sys_timescale.value < 0.1 )
		sys_timescale.value = 1;
}

void CL_Parse_VoiceInit( void )
{
	char *pCodec = MSG_ReadString();
	int quality = MSG_ReadByte();
	Voice_Init( "", quality );
}

void CL_Parse_VoiceData( void )
{
	char chReceived[8192];
	int startReadCount = msg_readcount;
	int iEntity = MSG_ReadByte() + 1;
	int nDataLength = MSG_ReadShort();
	nDataLength = nDataLength < sizeof( chReceived ) ? nDataLength : sizeof( chReceived );
	MSG_ReadBuf( nDataLength, chReceived );
	cl.frames[cl.parsecountmod].voicebytes += msg_readcount - startReadCount;

	if ( iEntity < 0 || iEntity >= cl.num_entities )
		return;
	if ( iEntity == cl.playernum + 1 )
		Voice_LocalPlayerTalkingAck( true );
	if ( !nDataLength )
		return;

	int nChannel = Voice_GetChannel( iEntity );
	if ( nChannel == -1 )
		nChannel = Voice_AssignChannel( iEntity );
	if ( nChannel == -1 )
	{
		Con_DPrintf( "CL_ParseVoiceData: Voice_AssignChannel failed for client %d!\n", iEntity - 1 );
		return;
	}
	Voice_AddIncomingData( nChannel, chReceived, nDataLength, cls.netchan.incoming_sequence );
}

struct event_hook_s *CL_FindEventHook( char *name )
{
	event_hook_t *hook = g_pEventHooks;
	if ( !name )
		return NULL;
	while ( hook )
	{
		if ( hook->name && !Q_stricmp( name, hook->name ) )
			return hook;
		hook = hook->next;
	}
	return NULL;
}

void CL_HookEvent(char *name, void (*pfnEvent)(struct event_args_s *))
{
	RecEngCL_HookEvent( name, pfnEvent );
	if ( !name || !name[0] )
	{
		Con_Printf( "CL_HookEvent:  Must provide a valid event name\n" );
		return;
	}
	if ( !pfnEvent )
	{
		Con_Printf( "CL_HookEvent:  Must provide an event hook callback\n" );
		return;
	}
	event_hook_t *hook = CL_FindEventHook( name );
	if ( hook )
	{
		Con_DPrintf( "CL_HookEvent:  Called on existing hook, updating event hook\n" );
		hook->pfnEvent = pfnEvent;
		return;
	}
	hook = Mem_ZeroMalloc( sizeof( event_hook_t ) );
	hook->name = Mem_Strdup( name );
	hook->pfnEvent = pfnEvent;
	hook->next = g_pEventHooks;
	g_pEventHooks = hook;
}

void CL_InitEventSystem( void )
{
	g_pEventHooks = NULL;
}

void CL_FlushEventSystem( void )
{
	event_hook_t *ev, *next;
	for ( ev = g_pEventHooks; ev; ev = next )
	{
		next = ev->next;
		Mem_Free( ev->name );
		Mem_Free( ev );
	}
	g_pEventHooks = NULL;
}

void CL_ParseFileTxferFailed( void )
{
	char *name = MSG_ReadString();
	if ( !name || !name[0] )
	{
		Host_Error( "CL_ParseFileTxferFailed:  empty filename\n" );
		return;
	}
	if ( !cls.demoplayback )
		CL_ProcessFile( false, name );
}

void CL_Send_CvarValue( void )
{
	char *name = MSG_ReadString();
	MSG_WriteByte( &cls.netchan.message, clc_cvarvalue );

	cvar_t *cvar;
	if ( strlen( name ) < 255 )
	{
		cvar = Cvar_FindVar( name );
		if ( cvar )
		{
			const char *strFailureMessage = NULL;
			if ( cvar->flags & FCVAR_PRIVILEGED )
				strFailureMessage = "CVAR is privileged";
			else if ( cvar->flags & FCVAR_SERVER )
				strFailureMessage = "CVAR is server-only";
			else if ( cvar->flags & FCVAR_PROTECTED )
				strFailureMessage = "CVAR is protected";
			MSG_WriteString( &cls.netchan.message, strFailureMessage ? strFailureMessage : cvar->string );
			return;
		}
	}
	MSG_WriteString( &cls.netchan.message, "Bad CVAR request" );
}

void CL_Send_CvarValue2( void )
{
	int requestID = MSG_ReadLong();
	char *name = MSG_ReadString();
	MSG_WriteByte( &cls.netchan.message, clc_cvarvalue2 );
	MSG_WriteLong( &cls.netchan.message, requestID );
	MSG_WriteString( &cls.netchan.message, name );

	cvar_t *cvar;
	if ( strlen( name ) < 255 )
	{
		cvar = Cvar_FindVar( name );
		if ( cvar )
		{
			const char *strFailureMessage = NULL;
			if ( cvar->flags & FCVAR_PRIVILEGED )
				strFailureMessage = "CVAR is privileged";
			else if ( cvar->flags & FCVAR_SERVER )
				strFailureMessage = "CVAR is server-only";
			else if ( cvar->flags & FCVAR_PROTECTED )
				strFailureMessage = "CVAR is protected";
			MSG_WriteString( &cls.netchan.message, strFailureMessage ? strFailureMessage : cvar->string );
			return;
		}
	}
	MSG_WriteString( &cls.netchan.message, "Bad CVAR request" );
}

void CL_Exec( void )
{
	char pchExecBuf[1024];
	int nExecType = MSG_ReadByte();
	if ( nExecType == 0 )
	{
		if ( g_bIsTFC )
		{
			char pchMapName[4096];
			Cbuf_AddText( "exec mapdefault.cfg\n" );
			if ( Q_strlen( cl.levelname ) < sizeof( pchMapName ) - 1 )
			{
				COM_FileBase( cl.levelname, pchMapName );
				if ( pchMapName[0] )
				{
					snprintf( pchExecBuf, sizeof( pchExecBuf ), "exec %s.cfg\n", pchMapName );
					Cbuf_AddText( pchExecBuf );
				}
			}
		}
	}
	else if ( nExecType == 1 )
	{
		static const char *sClassCfgs[] =
		{
			"",
			"exec scout.cfg\n",
			"exec sniper.cfg\n",
			"exec soldier.cfg\n",
			"exec demoman.cfg\n",
			"exec medic.cfg\n",
			"exec hwguy.cfg\n",
			"exec pyro.cfg\n",
			"exec spy.cfg\n",
			"exec engineer.cfg\n",
			"",
			"exec civilian.cfg\n"
		};
		int nClassNum = MSG_ReadByte();
		if ( !g_bIsTFC || nClassNum >= sizeof( sClassCfgs ) / sizeof( sClassCfgs[0] ) )
			return;
		Cbuf_AddText( (char *)sClassCfgs[nClassNum] );
	}
}
