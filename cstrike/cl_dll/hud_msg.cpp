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
//  hud_msg.cpp
//

#include <algorithm>
#include <math.h>
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "event_args.h"
#include "eventscripts.h"
#include "game_controls/iviewport.h"
#include "buy_presets.h"
#include "fog.h"
#include "z_weather.h"
#include "Exports.h"

extern int g_iFreezeTimeOver;
extern bool g_bUnassigned;

void ShowCreditsMenu( bool );
void CAM_ToFirstPerson( void );

/// USER-DEFINED SERVER MESSAGE HANDLERS

int CHud :: MsgFunc_ResetHUD(const char *pszName, int iSize, void *pbuf )
{
	ASSERT( iSize == 0 );

	// clear all hud data
	HUDLIST *pList = m_pHudList;

	while ( pList )
	{
		if ( pList->p )
			pList->p->Reset();
		pList = pList->pNext;
	}

	// reset sensitivity
	m_flMouseSensitivity = 0;

	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		m_PlayerFOV[i] = std::max<float>( default_fov->value, 90 );
	}

	// reset concussion effect
	m_iConcussionEffect = 0;

	for ( std::vector<int>::iterator it = m_botVoiceEntities.begin(); it != m_botVoiceEntities.end(); it++ )
	{
		int entIndex = *it;
		HUD_VoiceStatus( entIndex, 0 );
	}
	m_botVoiceEntities.clear();

	return 1;
}

int CHud::MsgFunc_BotVoice( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int status = READ_BYTE();
	int entIndex = READ_BYTE();
	HUD_VoiceStatus( entIndex, status );

	if ( status )
	{
		m_botVoiceEntities.push_back( entIndex );
	}
	else
	{
		std::vector<int>::iterator it = std::find( m_botVoiceEntities.begin(), m_botVoiceEntities.end(), entIndex );
		if ( it != m_botVoiceEntities.end() )
			m_botVoiceEntities.erase( it );
	}

	return 0;
}

void CHud::MsgFunc_ViewMode( const char *pszName, int iSize, void *pbuf )
{
	CAM_ToFirstPerson();
}

void CHud::MsgFunc_BombDrop( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].origin[0] = READ_COORD();
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].origin[1] = READ_COORD();
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].origin[2] = READ_COORD();

	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].playerclass = READ_BYTE();

	if ( g_PlayerExtraInfo[BOMB_PLANTED_INDEX].playerclass == 1 )
		m_bShowTimer = false;

	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].radarflash = gHUD.m_flTime;
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].radarflashon = 1;
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].radarflashes = 99999;
	strcpy( g_PlayerExtraInfo[BOMB_PLANTED_INDEX].teamname, "TERRORIST" );
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].dead = false;
}

void CHud::MsgFunc_BombPickup( const char *pszName, int iSize, void *pbuf )
{
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].radarflash = -1;
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].radarflashon = 0;
	g_PlayerExtraInfo[BOMB_PLANTED_INDEX].radarflashes = 0;
}

void CHud::MsgFunc_ShowTimer( const char *pszName, int iSize, void *pbuf )
{
	m_bShowTimer = true;
}

void CHud::MsgFunc_ADStop( const char *pszName, int iSize, void *pbuf )
{
	gHUD.m_Spectator.m_autoDirector->value = 0;
}

void CHud::MsgFunc_HostagePos( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	int bInit = READ_BYTE();
	int iIndex = READ_BYTE();

	if ( iIndex > MAX_HOSTAGES )
		return;

	g_HostageInfo[iIndex].origin.x = READ_COORD();
	g_HostageInfo[iIndex].origin.y = READ_COORD();
	g_HostageInfo[iIndex].origin.z = READ_COORD();

	if ( bInit == 1 )
	{
		g_HostageInfo[iIndex].radarflash = gHUD.m_flTime;
		g_HostageInfo[iIndex].radarflashon = 1;
		g_HostageInfo[iIndex].radarflashes = 99999;
	}

	strcpy( g_HostageInfo[iIndex].teamname, "CT" );
	g_HostageInfo[iIndex].dead = false;
}

void CHud::MsgFunc_HostageK( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	int iIndex = READ_BYTE();
	if ( iIndex > MAX_HOSTAGES )
		return;

	g_HostageInfo[iIndex].radarflash = gHUD.m_flTime;
	g_HostageInfo[iIndex].radarflashes = 15;
	g_HostageInfo[iIndex].dead = true;
}

void CHud::MsgFunc_InitHUD( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortInterface )
		gViewPortInterface->OnLevelChange();

	HUDLIST *pList = m_pHudList;

	while ( pList )
	{
		if ( pList->p )
			pList->p->InitHUDData();
		pList = pList->pNext;
	}

	g_Environment.Initialize();

	g_iFreezeTimeOver = 0;
	g_bUnassigned = true;
	m_autoBuyStringSent = false;
	m_rebuyStringSent = false;

	if ( !TheBuyPresets )
		TheBuyPresets = new BuyPresetManager;
	TheBuyPresets->ResetItems();

	memset( &g_FogParameters, 0, sizeof( g_FogParameters ) );
	if ( cl_fog_density )
		gEngfuncs.Cvar_SetValue( cl_fog_density->name, g_FogParameters.density );
	if ( cl_fog_r )
		gEngfuncs.Cvar_SetValue( cl_fog_r->name, g_FogParameters.color[0] );
	if ( cl_fog_g )
		gEngfuncs.Cvar_SetValue( cl_fog_g->name, g_FogParameters.color[1] );
	if ( cl_fog_b )
		gEngfuncs.Cvar_SetValue( cl_fog_b->name, g_FogParameters.color[2] );

	for ( int i = 0; i <= MAX_PLAYERS; i++ )
		g_PlayerExtraInfo[i].location[0] = 0;
}

void CHud::MsgFunc_Fog( const char *pszName, int iSize, void *pbuf )
{
	memset( &g_FogParameters, 0, sizeof( g_FogParameters ) );

	BEGIN_READ( pbuf, iSize );
	for ( int i = 0; i < 3; i++ )
		g_FogParameters.color[i] = READ_BYTE();

	union
	{
		float f;
		char b[4];
	} density;
	density.b[0] = READ_BYTE();
	density.b[1] = READ_BYTE();
	density.b[2] = READ_BYTE();
	density.b[3] = READ_BYTE();
	
	if ( READ_OK() )
		g_FogParameters.density = density.f;
	else
		memset( &g_FogParameters, 0, sizeof( g_FogParameters ) );

	g_FogParameters.affectsSkyBox = false;

	if ( cl_fog_density )
		gEngfuncs.Cvar_SetValue( cl_fog_density->name, g_FogParameters.density );
	if ( cl_fog_r )
		gEngfuncs.Cvar_SetValue( cl_fog_r->name, g_FogParameters.color[0] );
	if ( cl_fog_g )
		gEngfuncs.Cvar_SetValue( cl_fog_g->name, g_FogParameters.color[1] );
	if ( cl_fog_b )
		gEngfuncs.Cvar_SetValue( cl_fog_b->name, g_FogParameters.color[2] );
}

void CHud::AutoBuy( void )
{
	if ( !m_autoBuyStringSent )
	{
		SendAutoBuyString();
		m_autoBuyStringSent = true;
	}
	else
	{
		gEngfuncs.pfnClientCmd( "cl_autobuy" );
	}
}

void CHud::SendAutoBuyString( void )
{
	char *pfile = (char *)gEngfuncs.COM_LoadFile( "autobuy.txt", 5, NULL );
	char token[1024];
	if ( !pfile )
		return;

	char autobuystring[BUY_PRESET_COMMAND_LEN];
	snprintf( autobuystring, sizeof( autobuystring ), "cl_setautobuy \"" );
	pfile = gEngfuncs.COM_ParseFile( pfile, token );

	bool first = true;
	while ( pfile )
	{
		if ( !first )
			strncat( autobuystring, " ", sizeof( autobuystring ) - strlen( autobuystring ) - 1 );

		strncat( autobuystring, token, sizeof( autobuystring ) - strlen( autobuystring ) - 1 );
		first = false;

		pfile = gEngfuncs.COM_ParseFile( pfile, token );
	}

	gEngfuncs.COM_FreeFile( pfile );
	strncat( autobuystring, "\"", sizeof( autobuystring ) - strlen( autobuystring ) - 1 );
	autobuystring[sizeof( autobuystring ) - 1] = 0;

	gEngfuncs.pfnClientCmd( autobuystring );
}

void CHud::Rebuy( void )
{
	if ( !m_rebuyStringSent )
	{
		SendRebuyString();
		m_rebuyStringSent = true;
	}
	else
	{
		gEngfuncs.pfnClientCmd( "cl_rebuy" );
	}
}

void CHud::SendRebuyString( void )
{
	char *pfile = (char *)gEngfuncs.COM_LoadFile( "rebuy.txt", 5, NULL );
	char token[1024];
	if ( !pfile )
		return;

	char rebuystring[BUY_PRESET_COMMAND_LEN];
	snprintf( rebuystring, sizeof( rebuystring ), "cl_setrebuy \"" );
	pfile = gEngfuncs.COM_ParseFile( pfile, token );

	bool first = true;
	while ( pfile )
	{
		if ( stricmp( "ExtraCash", token ) )
		{
			if ( !first )
				strncat( rebuystring, " ", sizeof( rebuystring ) - strlen( rebuystring ) - 1 );

			strncat( rebuystring, token, sizeof( rebuystring ) - strlen( rebuystring ) - 1 );
			first = false;
		}

		pfile = gEngfuncs.COM_ParseFile( pfile, token );
	}

	gEngfuncs.COM_FreeFile( pfile );
	strncat( rebuystring, "\"", sizeof( rebuystring ) - strlen( rebuystring ) - 1 );
	rebuystring[sizeof( rebuystring ) - 1] = 0;

	gEngfuncs.pfnClientCmd( rebuystring );
}

void CHud::RunCredits( void )
{
	ShowCreditsMenu( false );
}

int CHud::MsgFunc_GameMode( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_Teamplay = READ_BYTE();

	return 1;
}

int CHud :: MsgFunc_Damage(const char *pszName, int iSize, void *pbuf )
{
	int		armor, blood;
	Vector	from;
	int		i;
	float	count;
	
	BEGIN_READ( pbuf, iSize );
	armor = READ_BYTE();
	blood = READ_BYTE();

	for (i=0 ; i<3 ; i++)
		from[i] = READ_COORD();

	count = (blood * 0.5) + (armor * 0.5);

	if (count < 10)
		count = 10;

	// TODO: kick viewangles,  show damage visually

	return 1;
}

int CHud :: MsgFunc_Concuss( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iConcussionEffect = READ_BYTE();
	if (m_iConcussionEffect)
		this->m_StatusIcons.EnableIcon("dmg_concuss",255,160,0,false);
	else
		this->m_StatusIcons.DisableIcon("dmg_concuss");
	return 1;
}

int CHud::MsgFunc_ReloadSound( const char *pszName, int iSize, void *pbuf )
{
	short Volume, Weapon;
	BEGIN_READ( pbuf, iSize );
	Volume = READ_BYTE();
	Weapon = READ_BYTE();

	switch ( Weapon )
	{
	case 0:
		PlaySound( "weapons/generic_shot_reload.wav", Volume / 255.0f );
		break;
	case 1:
		PlaySound( "weapons/generic_reload.wav", Volume / 255.0f );
		break;
	default:
		PlaySound( "weapons/generic_reload.wav", Volume / 255.0f );
		break;
	}

	return 1;
}

int CHud::MsgFunc_Brass( const char *pszName, int iSize, void *pbuf )
{
	bool useNewBehavior = IsGame( "czero" );

	BEGIN_READ( pbuf, iSize );
	if ( !useNewBehavior )
	{
		int enttype = READ_BYTE();
	}

	Vector origin, velocity, left;
	origin[0] = READ_COORD();
	origin[1] = READ_COORD();
	origin[2] = READ_COORD();
	if ( !useNewBehavior )
	{
		READ_COORD();
		READ_COORD();
		READ_COORD();
	}
	velocity[0] = READ_COORD();
	velocity[1] = READ_COORD();
	velocity[2] = READ_COORD();
	float rotation = READ_ANGLE();
	int model = READ_SHORT();
	int soundType = READ_BYTE();
	if ( !useNewBehavior )
	{
		int duration = READ_BYTE();
	}
	int entityIndex = READ_BYTE();

	rotation = rotation * 3.1416 / 180.0;
	float cosRotation = cos( rotation );
	float sinRotation = sin( rotation );

	left[0] = -9 * sinRotation;
	left[1] = 9 * cosRotation;
	left[2] = 0;

	int righthand = CVAR_GET_FLOAT( "cl_righthand" );
	bool isLocal = EV_IsLocal( entityIndex );

	if ( righthand || !isLocal )
	{
		float defaultShellSpeed = 120;
		velocity[0] += -defaultShellSpeed * sinRotation;
		velocity[1] += defaultShellSpeed * cosRotation;

		left = left * -1;
	}

	origin = origin + left;

	EV_EjectBrass( origin, velocity, rotation, model, soundType, 0, 1 );
	return 1;
}
