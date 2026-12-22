/***
*
*	Copyright (c) 1999, Valve LLC. All rights reserved.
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
//
//  cdll_int.c
//
// this implementation handles the linking of the engine to the DLL
//

#include "hud.h"
#include "cl_util.h"
#include "netadr.h"
#include "interface.h"
#include "Exports.h"
#include "tri.h"
#include "voice_status.h"
#include "game_controls/iviewport.h"

extern "C"
{
#include "pm_shared.h"
}

class IFileSystem;
class ICareerUI;
class IGameUI;
class IGameConsole;
class IMusicManager;
class IBaseUI;
class IFriendsUser;

CSysModule *g_hFileSystemModule;
IFileSystem *g_pFileSystem;

CSysModule *g_hGameUIModule;
ICareerUI *g_pCareerUI;
IGameUI *g_pGameUI;
IGameConsole *g_pGameConsole;
IMusicManager *g_pMusicManager;
IBaseUI *g_pBaseUI;

cl_enginefunc_t gEngfuncs;
CHud gHUD;

CSysModule *g_hTrackerModule;
IFriendsUser *g_pFriendsUser;

CSysModule *g_hParticleManModule;
IParticleMan *g_pParticleMan;

void InitInput( void );
void ShutdownInput( void );
void EV_HookEvents( void );
void IN_Commands( void );

/*
================================
HUD_GetHullBounds

  Engine calls this to enumerate player collision hulls, for prediction.  Return 0 if the hullnumber doesn't exist.
================================
*/
int CL_DLLEXPORT HUD_GetHullBounds( int hullnumber, float *mins, float *maxs )
{
//	RecClGetHullBounds(hullnumber, mins, maxs);

	int iret = 0;

	switch ( hullnumber )
	{
	case 0:				// Normal player
		mins = Vector(-16, -16, -36);
		maxs = Vector(16, 16, 36);
		iret = 1;
		break;
	case 1:				// Crouched player
		mins = Vector(-16, -16, -18 );
		maxs = Vector(16, 16, 18 );
		iret = 1;
		break;
	case 2:				// Point based hull
		mins = Vector( 0, 0, 0 );
		maxs = Vector( 0, 0, 0 );
		iret = 1;
		break;
	}

	return iret;
}

/*
================================
HUD_ConnectionlessPacket

 Return 1 if the packet is valid.  Set response_buffer_size if you want to send a response packet.  Incoming, it holds the max
  size of the response_buffer, so you must zero it out if you choose not to respond.
================================
*/
int	CL_DLLEXPORT HUD_ConnectionlessPacket( const struct netadr_s *net_from, const char *args, char *response_buffer, int *response_buffer_size )
{
//	RecClConnectionlessPacket(net_from, args, response_buffer, response_buffer_size);

	// Parse stuff from args
	int max_buffer_size = *response_buffer_size;

	// Zero it out since we aren't going to respond.
	// If we wanted to response, we'd write data into response_buffer
	*response_buffer_size = 0;

	// Since we don't listen for anything here, just respond that it's a bogus message
	// If we didn't reject the message, we'd return 1 for success instead.
	return 0;
}

void CL_DLLEXPORT HUD_PlayerMoveInit( struct playermove_s *ppmove )
{
//	RecClClientMoveInit(ppmove);

	PM_Init( ppmove );
}

char CL_DLLEXPORT HUD_PlayerMoveTexture( char *name )
{
//	RecClClientTextureType(name);

	return PM_FindTextureType( name );
}

void CL_DLLEXPORT HUD_PlayerMove( struct playermove_s *ppmove, int server )
{
//	RecClClientMove(ppmove, server);

	PM_Move( ppmove, server );
}

void CL_UnloadParticleMan( void )
{
	Sys_UnloadModule( g_hParticleManModule );

	g_pParticleMan = NULL;
	g_hParticleManModule = NULL;
}

void CL_LoadParticleMan( void )
{
	char szPDir[4096];
	szPDir[0] = 0;

	if ( gEngfuncs.COM_ExpandFilename( PARTICLEMAN_DLLNAME, szPDir, sizeof( szPDir ) ) == FALSE )
	{
		g_pParticleMan = NULL;
		g_hParticleManModule = NULL;
		return;
	}

	g_hParticleManModule = Sys_LoadModule( szPDir );
	CreateInterfaceFn particleManFactory = Sys_GetFactory( g_hParticleManModule );

	if ( particleManFactory == NULL )
	{
		g_pParticleMan = NULL;
		g_hParticleManModule = NULL;
		return;
	}

	g_pParticleMan = (IParticleMan *)particleManFactory( PARTICLEMAN_INTERFACE, NULL);

	if ( g_pParticleMan )
	{
		g_pParticleMan->SetUp( &gEngfuncs );

		// Reserve room for both client particle classes before creating particles.
		g_pParticleMan->AddCustomParticleClassSize( sizeof( CBaseParticle ) );
		g_pParticleMan->AddCustomParticleClassSize( sizeof( CPartSmokeGrenade ) );
	}
}

int CL_DLLEXPORT Initialize( cl_enginefunc_t *pEnginefuncs, int iVersion )
{
	gEngfuncs = *pEnginefuncs;

//	RecClInitialize(pEnginefuncs, iVersion);

	if (iVersion != CLDLL_INTERFACE_VERSION)
		return 0;

	EV_HookEvents();
	CL_LoadParticleMan();

	const char *szFsModule = "filesystem_stdio.so";
	char szFSDir[4096];
	szFSDir[0] = 0;
	if ( !gEngfuncs.COM_ExpandFilename( szFsModule, szFSDir, sizeof( szFSDir ) ) )
		return 0;

	g_hFileSystemModule = Sys_LoadModule( szFSDir );
	if ( !g_hFileSystemModule )
		return 0;

	CreateInterfaceFn fileSystemFactory = Sys_GetFactory( g_hFileSystemModule );
	if ( !fileSystemFactory )
		return 0;

	g_pFileSystem = (IFileSystem *)fileSystemFactory( "VFileSystem009", NULL );
	if ( !g_pFileSystem )
		return 0;

	char szDir[512];
	if ( gEngfuncs.COM_ExpandFilename( "cl_dlls/gameui.so", szDir, sizeof( szDir ) ) )
	{
		g_hGameUIModule = Sys_LoadModule( szDir );
		if ( !g_hGameUIModule )
			return 0;

		CreateInterfaceFn gameUIFactory = Sys_GetFactory( g_hGameUIModule );
		if ( !gameUIFactory )
			return 0;

		g_pGameConsole = (IGameConsole *)gameUIFactory( "GameConsole003", NULL );
		g_pGameUI = (IGameUI *)gameUIFactory( "GameUI007", NULL );
		g_pCareerUI = (ICareerUI *)gameUIFactory( "CareerUI001", NULL );
		g_pMusicManager = (IMusicManager *)gameUIFactory( "MusicManager001", NULL );
	}

	g_pFriendsUser = NULL;
	g_hTrackerModule = NULL;
	return 1;
}

int CL_DLLEXPORT HUD_VidInit( void )
{
	gHUD.VidInit();
	return 1;
}

char *sPlayerModelFiles[] =
{
	"models/player.mdl",
	"models/player/leet/leet.mdl",
	"models/player/gign/gign.mdl",
	"models/player/vip/vip.mdl",
	"models/player/gsg9/gsg9.mdl",
	"models/player/guerilla/guerilla.mdl",
	"models/player/arctic/arctic.mdl",
	"models/player/sas/sas.mdl",
	"models/player/terror/terror.mdl",
	"models/player/urban/urban.mdl",
	"models/player/spetsnaz/spetsnaz.mdl",
	"models/player/militia/militia.mdl"
};

void CL_DLLEXPORT HUD_Init( void )
{
	InitInput();
	gHUD.Init();
}

void CL_DLLEXPORT HUD_Shutdown( void )
{
	ShutdownInput();
	CL_UnloadParticleMan();

	if ( g_hTrackerModule )
		Sys_UnloadModule( g_hTrackerModule );
	if ( g_hFileSystemModule )
		Sys_UnloadModule( g_hFileSystemModule );
	if ( g_hGameUIModule )
		Sys_UnloadModule( g_hGameUIModule );

	g_pGameConsole = NULL;
	g_pGameUI = NULL;
	g_pCareerUI = NULL;
	g_pMusicManager = NULL;
	g_pBaseUI = NULL;
}

int CL_DLLEXPORT HUD_Redraw( float time, int intermission )
{
	gHUD.Redraw( time, intermission );
	return 1;
}

int CL_DLLEXPORT HUD_UpdateClientData( client_data_t *pcldata, float flTime )
{
	IN_Commands();
	return gHUD.UpdateClientData( pcldata, flTime );
}

void CL_DLLEXPORT HUD_Reset( void )
{
	gHUD.VidInit();
}

void CL_DLLEXPORT HUD_Frame( double time )
{
	GetClientVoice()->Frame( time );
}

void CL_DLLEXPORT HUD_VoiceStatus( int entindex, qboolean bTalking )
{
	if ( entindex >= 0 && entindex < gEngfuncs.GetMaxClients() )
	{
		if ( bTalking )
		{
			g_PlayerExtraInfo[entindex].radarflash = gHUD.m_flTime;
			g_PlayerExtraInfo[entindex].radarflashon = 1;
			g_PlayerExtraInfo[entindex].radarflashes = 99999;
		}
		else
		{
			g_PlayerExtraInfo[entindex].radarflash = -1;
			g_PlayerExtraInfo[entindex].radarflashon = 0;
			g_PlayerExtraInfo[entindex].radarflashes = 0;
		}
	}
	GetClientVoice()->UpdateSpeakerStatus( entindex, bTalking != 0 );
}

void CL_DLLEXPORT HUD_DirectorMessage( int iSize, void *pbuf )
{
	gHUD.m_Spectator.DirectorMessage( iSize, pbuf );
}

extern "C" int CL_DLLEXPORT HUD_GetPlayerTeam( int iplayer )
{
	if ( iplayer < 0 || iplayer > MAX_PLAYERS )
		return 0;

	return g_PlayerExtraInfo[iplayer].team_id;
}

extern "C" CL_DLLEXPORT void *ClientFactory( void )
{
	return (void *)Sys_GetFactoryThis();
}

modfuncs_t g_modfuncs;
cldll_func_dst_t *g_pcldstAddrs;

extern "C" void CL_DLLEXPORT F(void *pv)
{
	cldll_func_t *pcldll_func = (cldll_func_t *)pv;

	g_modfuncs = *(modfuncs_t *)pcldll_func->pInitFunc;
	g_pcldstAddrs = ((cldll_func_dst_t *)pcldll_func->pHudVidInitFunc);

	cldll_func_t cldll_func =
	{
	Initialize,
	HUD_Init,
	HUD_VidInit,
	HUD_Redraw,
	HUD_UpdateClientData,
	HUD_Reset,
	HUD_PlayerMove,
	HUD_PlayerMoveInit,
	HUD_PlayerMoveTexture,
	IN_ActivateMouse,
	IN_DeactivateMouse,
	IN_MouseEvent,
	IN_ClearStates,
	IN_Accumulate,
	CL_CreateMove,
	CL_IsThirdPerson,
	CL_CameraOffset,
	KB_Find,
	CAM_Think,
	V_CalcRefdef,
	HUD_AddEntity,
	HUD_CreateEntities,
	HUD_DrawNormalTriangles,
	HUD_DrawTransparentTriangles,
	HUD_StudioEvent,
	HUD_PostRunCmd,
	HUD_Shutdown,
	HUD_TxferLocalOverrides,
	HUD_ProcessPlayerState,
	HUD_TxferPredictionData,
	Demo_ReadBuffer,
	HUD_ConnectionlessPacket,
	HUD_GetHullBounds,
	HUD_Frame,
	HUD_Key_Event,
	HUD_TempEntUpdate,
	HUD_GetUserEntity,
	HUD_VoiceStatus,
	HUD_DirectorMessage,
	HUD_GetStudioModelInterface,
	HUD_ChatInputPosition,
	HUD_GetPlayerTeam,
	ClientFactory,
	};

	*pcldll_func = cldll_func;
}

#include "cl_dll/IGameClientExports.h"

//-----------------------------------------------------------------------------
// Purpose: Exports functions that are used by the gameUI for UI dialogs
//-----------------------------------------------------------------------------
class CClientExports : public IGameClientExports
{
public:
	// returns the name of the server the user is connected to, if any
	virtual const char *GetServerHostName()
	{
		if ( gViewPortInterface )
			return gViewPortInterface->GetServerName();
		return "";
	}

	// ingame voice manipulation
	virtual bool IsPlayerGameVoiceMuted(int playerIndex)
	{
		if (GetClientVoice())
			return GetClientVoice()->IsPlayerBlocked(playerIndex);
		return false;
	}

	virtual void MutePlayerGameVoice(int playerIndex)
	{
		if (GetClientVoice())
		{
			GetClientVoice()->SetPlayerBlockedState(playerIndex, true);
		}
	}

	virtual void UnmutePlayerGameVoice(int playerIndex)
	{
		if (GetClientVoice())
		{
			GetClientVoice()->SetPlayerBlockedState(playerIndex, false);
		}
	}
};

EXPOSE_SINGLE_INTERFACE(CClientExports, IGameClientExports, GAMECLIENTEXPORTS_INTERFACE_VERSION);
