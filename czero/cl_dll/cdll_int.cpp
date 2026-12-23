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
#include "com_model.h"
#include "netadr.h"
#include "interface.h"
#include "Exports.h"
#include "effects/e_effectclasses.h"
#include "voice_status.h"
#include "vgui/hl_base/iviewport.h"

extern "C"
{
#include "pm_shared.h"
}

CSysModule *g_hParticleManModule;
IParticleMan *g_pParticleMan;

cl_enginefunc_t gEngfuncs;
CHud gHUD;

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
	char szPDir[512];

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

		g_pParticleMan->SetVariables( gEngfuncs.hudGetServerGravityValue(), gHUD.m_vecAngles );
		g_pParticleMan->AddCustomParticleClassSize( sizeof( CTriGlass ) );
		g_pParticleMan->AddCustomParticleClassSize( sizeof( CTriangleDust ) );
	}
}

int CL_DLLEXPORT Initialize( cl_enginefunc_t *pEnginefuncs, int iVersion )
{
	gEngfuncs = *pEnginefuncs;
	if ( iVersion != CLDLL_INTERFACE_VERSION )
		return 0;

	memcpy( &gEngfuncs, pEnginefuncs, sizeof( gEngfuncs ) );
	EV_HookEvents();
	CL_LoadParticleMan();
	return 1;
}

int CL_DLLEXPORT HUD_VidInit( void )
{
	gHUD.VidInit();
	return 1;
}

void CL_DLLEXPORT HUD_Init( void )
{
	InitInput();
	gHUD.Init();
}

void CL_DLLEXPORT HUD_Shutdown( void )
{
	ShutdownInput();
	CL_UnloadParticleMan();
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
	GetClientVoice()->UpdateSpeakerStatus( entindex, bTalking != 0 );
	gViewPortInterface->UpdateScoreBoard();
}

void CL_DLLEXPORT HUD_DirectorMessage( int iSize, void *pbuf )
{
	gHUD.m_Spectator.DirectorMessage( iSize, pbuf );
}

extern "C" CL_DLLEXPORT void *ClientFactory( void )
{
	return (void *)Sys_GetFactoryThis();
}
