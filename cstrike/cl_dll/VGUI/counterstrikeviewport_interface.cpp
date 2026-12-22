#include <algorithm>
#include "hud.h"
#include "cl_util.h"
#include "demo_api.h"
#include "cl_entity.h"
#include "voice_status.h"
#include "cl_dll/IVGuiClientDll.h"

hostage_info_t g_HostageInfo[25];
bool g_bUnassigned = true;

int g_iPlayerClass;
int g_iTeamNumber;
int g_iUser1;
int g_iUser2;
int g_iUser3;

void *COM_LoadFile( char *path, int usehunk, int *pLength )
{
	return gEngfuncs.COM_LoadFile( path, usehunk, pLength );
}

char *COM_ParseFile( char *data, char *token )
{
	return gEngfuncs.COM_ParseFile( data, token );
}

void COM_FreeFile( void *buffer )
{
	gEngfuncs.COM_FreeFile( buffer );
}

extern void COM_FileBase( const char *in, char *out );
void COM_FileBase( char *in, char *out )
{
	COM_FileBase( (const char *)in, out );
}

int InIntermission() { return gHUD.m_iIntermission; }
int PipInsetOff() { return gHUD.m_Spectator.m_pip->value == 0; }
void InsetValues( int &x, int &y, int &wide, int &tall )
{
	x = gHUD.m_Spectator.m_OverviewData.insetWindowX;
	y = gHUD.m_Spectator.m_OverviewData.insetWindowY;
	wide = gHUD.m_Spectator.m_OverviewData.insetWindowWidth;
	tall = gHUD.m_Spectator.m_OverviewData.insetWindowHeight;
}

int SpectatorNumber() { return gHUD.m_Spectator.m_iSpectatorNumber; }
float HudTime() { return gHUD.m_flTime; }
int TeamPlay() { return gHUD.m_Teamplay; }
void FindNextPlayer( bool reverse ) { gHUD.m_Spectator.FindNextPlayer( reverse ); }
void FindPlayer( const char *name ) { gHUD.m_Spectator.FindPlayer( name ); }
void CheckSettings() { gHUD.m_Spectator.CheckSettings(); }
void MessageAdd( void *msg ) { gHUD.m_Message.MessageAdd( (client_textmessage_t *)msg ); }
void MessageHud( const char *pszName, int iSize, void *pbuf ) { gHUD.m_TextMessage.MsgFunc_TextMsg( pszName, iSize, pbuf ); }
void ClientCmdFunc( const char *cmd ) { gEngfuncs.pfnClientCmd( (char *)cmd ); }
int TeamNumber() { return g_iTeamNumber; }
const char *GetLevelName() { return gEngfuncs.pfnGetLevelName(); }
int GetMaxPlayers() { return MAX_PLAYERS; }
int GetMaxTeams() { return MAX_PLAYERS; }
bool IsSpectator() { return gEngfuncs.IsSpectateOnly() != 0; }
int SpectatorModeVGUI() { return g_iUser1; }
int SpectatorTarget() { return g_iUser2; }
int GetLocalPlayerIndex() { return gEngfuncs.GetLocalPlayer()->index; }
bool IsSpectateOnly() { return gEngfuncs.IsSpectateOnly() != 0; }
void StopSquelch() { GetClientVoice()->StopSquelchMode(); }
bool IsDemoPlayingBack() { return gEngfuncs.pDemoAPI->IsPlayingback() != 0; }
float Cvar_GetFloat( const char *cvar ) { return gEngfuncs.pfnGetCvarFloat( (char *)cvar ); }

VGuiLibraryPlayer_t GetPlayerInfoFunc( int index )
{
	VGuiLibraryPlayer_t player = {};
	if ( index >= 0 && index <= MAX_PLAYERS )
	{
		gEngfuncs.pfnGetPlayerInfo( index, &g_PlayerInfoList[index] );

		player.name = g_PlayerInfoList[index].name;
		player.ping = g_PlayerInfoList[index].ping;
		player.packetloss = g_PlayerInfoList[index].packetloss;
		player.thisplayer = g_PlayerInfoList[index].thisplayer != 0;
		player.dead = g_PlayerExtraInfo[index].dead;

		player.teamname = g_PlayerExtraInfo[index].teamname;
		player.teamnumber = g_PlayerExtraInfo[index].teamnumber;
		player.frags = g_PlayerExtraInfo[index].frags;
		player.deaths = g_PlayerExtraInfo[index].deaths;
		player.playerclass = g_PlayerExtraInfo[index].playerclass;
		player.health = g_PlayerExtraInfo[index].health;
		player.m_nSteamID = g_PlayerInfoList[index].m_nSteamID;
	}

	return player;
}

VGuiLibraryInterface_t clientInterface =
{
	InIntermission,
	FindNextPlayer,
	FindPlayer,
	PipInsetOff,
	InsetValues,
	CheckSettings,
	SpectatorNumber,
	IsSpectator,
	SpectatorModeVGUI,
	SpectatorTarget,
	IsSpectateOnly,
	HudTime,
	MessageAdd,
	MessageHud,
	TeamPlay,
	ClientCmdFunc,
	TeamNumber,
	GetLevelName,
	GetLocalPlayerIndex,
	COM_ParseFile,
	COM_LoadFile,
	COM_FreeFile,
	COM_FileBase,
	gEngfuncs.Con_DPrintf,
	GetPlayerInfoFunc,
	GetMaxPlayers,
	StopSquelch,
	IsDemoPlayingBack,
	Cvar_GetFloat
};
