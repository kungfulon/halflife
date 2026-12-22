/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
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
// hud.cpp
//
// implementation of CHud class
//

#include <algorithm>
#include "hud.h"
#include "cl_util.h"
#include <string.h>
#include <stdio.h>
#include "parsemsg.h"
#include "demo.h"
#include "demo_api.h"
#include "cl_entity.h"
#include "particleman.h"
#include "voice_status.h"
#include "vgui/IScheme.h"
#include "vgui_controls/Controls.h"
#include "game_controls/iviewport.h"
#include "game_controls/iviewportmsgs.h"
#include "VGUI/icstrikeviewport.h"
#include "VGUI/icstrikeviewportmsgs.h"
#include "VGUI/careermenus.h"
#include "buy_presets.h"
#include "fog.h"

extern vgui2::HFont _font;
extern IParticleMan *g_pParticleMan;

hud_player_info_t g_PlayerInfoList[MAX_PLAYERS+1];
extra_player_info_t g_PlayerExtraInfo[MAX_PLAYERS+1];

bool IsBombPlanted( void )
{
	return !gHUD.m_bShowTimer;
}

const char *GetStringTeamColor( int iTeam );

class CCStrikeVoiceStatusHelper : public IVoiceStatusHelper
{
public:
	virtual void GetPlayerTextColor( int entindex, int color[3] )
	{
		color[0] = color[1] = color[2] = 255;

		if ( entindex >= 0 && entindex < sizeof(g_PlayerExtraInfo) / sizeof(g_PlayerExtraInfo[0]) )
		{
			int iTeam = g_PlayerExtraInfo[entindex].teamnumber;
			Color c;
			vgui2::IScheme *pScheme = vgui2::scheme()->GetIScheme( gViewPortInterface->GetViewPortScheme() );
			c = pScheme->GetColor( GetStringTeamColor( iTeam ), Color( 255, 255, 255, 0 ) );
			color[0] = c[0];
			color[1] = c[1];
			color[2] = c[2];
		}
	}

	virtual const char *GetPlayerLocation( int entindex )
	{
		if ( entindex >= 0 && entindex < sizeof(g_PlayerExtraInfo) / sizeof(g_PlayerExtraInfo[0]) )
			return g_PlayerExtraInfo[entindex].location;

		return "";
	}

	virtual int GetAckIconHeight( void )
	{
		return gHUD.m_iFontHeight * 3 + 6;
	}

	virtual bool CanShowSpeakerLabels( void )
	{
		if ( gViewPortInterface )
			return !gViewPortInterface->IsScoreBoardVisible();

		return false;
	}
};

static CCStrikeVoiceStatusHelper g_VoiceStatusHelper;

extern cvar_t *sensitivity;
cvar_t *cl_lw;
extern cvar_t *cl_righthand;
extern cvar_t *cl_minmodels;
extern cvar_t *cl_dynamiccrosshair;
extern cvar_t *cl_weather;
extern cvar_t *cl_shadows;
extern cvar_t *cl_radartype;
extern cvar_t *cl_min_ct;
extern cvar_t *cl_min_t;

cvar_t *cl_tutor;
cvar_t *cl_career_difficulty;
cvar_t *cl_fog_density;
cvar_t *cl_fog_r;
cvar_t *cl_fog_g;
cvar_t *cl_fog_b;

void __CmdFunc_ToggleGunSmoke( void )
{
	gHUD.m_bRenderGunSmoke = !gHUD.m_bRenderGunSmoke;
}

int __MsgFunc_Logo( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_Logo( pszName, iSize, pbuf );
}

int __MsgFunc_ResetHUD( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_ResetHUD( pszName, iSize, pbuf );
}

int __MsgFunc_ViewMode( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_ViewMode( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_BombDrop( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_BombDrop( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_BombPickup( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_BombPickup( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_ShowTimer( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_ShowTimer( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_ADStop( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_ADStop( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_HostagePos( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_HostagePos( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_HostageK( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_HostageK( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_InitHUD( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_InitHUD( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_Fog( const char *pszName, int iSize, void *pbuf )
{
	gHUD.MsgFunc_Fog( pszName, iSize, pbuf );
	return 1;
}

int __MsgFunc_SetFOV( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_SetFOV( pszName, iSize, pbuf );
}

int __MsgFunc_HLTV( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_HLTV( pszName, iSize, pbuf );
}

int __MsgFunc_SpecHealth( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_SpecHealth( pszName, iSize, pbuf );
}

int __MsgFunc_SpecHealth2( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_SpecHealth2( pszName, iSize, pbuf );
}

int __MsgFunc_Concuss( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_Concuss( pszName, iSize, pbuf );
}

int __MsgFunc_GameMode( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_GameMode( pszName, iSize, pbuf );
}

int __MsgFunc_ReloadSound( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_ReloadSound( pszName, iSize, pbuf );
}

int __MsgFunc_Brass( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_Brass( pszName, iSize, pbuf );
}

void __CmdFunc_InputPlayerSpecial( void )
{
	if ( gViewPortInterface )
		gViewPortInterface->InputPlayerSpecial();
}

void __CmdFunc_ShowCommandMenu( void )
{
	if ( gViewPortInterface )
		gViewPortInterface->ShowCommandMenu();
}

void __CmdFunc_HideCommandMenu( void )
{
	if ( gViewPortInterface )
		gViewPortInterface->HideCommandMenu();
}

void __CmdFunc_AutoBuy( void )
{
	gHUD.AutoBuy();
}

void __CmdFunc_Rebuy( void )
{
	gHUD.Rebuy();
}

void __CmdFunc_RunCredits( void )
{
	gHUD.RunCredits();
}

void __CmdFunc_ClientBuy( void )
{
	if ( gViewPortInterface && gHUD.m_StatusIcons.InBuyZone() && !g_PlayerExtraInfo[gEngfuncs.GetLocalPlayer()->index].dead )
	{
		const char *val = gEngfuncs.LocalPlayerInfo_ValueForKey( "_vgui_menus" );
		if ( val && *val && !atoi( val ) )
			gEngfuncs.pfnServerCmd( "buy\n" );
		else
		{
			gViewPortInterface->ShowVGUIMenu( 28 );
			gEngfuncs.pfnServerCmd( "client_buy_open\n" );
		}
	}
}

int __MsgFunc_BuyClose( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortInterface )
		gViewPortInterface->HideVGUIMenu( 28 );
	return 0;
}

int __MsgFunc_TeamNames( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_TeamNames( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_Feign( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_Feign( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_Detpack( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_Detpack( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_VGUIMenu( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_VGUIMenu( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_TutorText( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_TutorText( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_TutorLine( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_TutorLine( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_TutorState( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_TutorState( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_TutorClose( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_TutorClose( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_MOTD( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_MOTD( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_BuildSt( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_BuildSt( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_RandomPC( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_RandomPC( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_ServerName( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_ServerName( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_ScoreInfo( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gCSViewPortMsgs->MsgFunc_ScoreInfo( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_TeamScore( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_TeamScore( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_TeamInfo( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_TeamInfo( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_Location( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gCSViewPortMsgs->MsgFunc_Location( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_Spectator( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_Spectator( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_AllowSpec( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortMsgs )
		return gViewPortMsgs->MsgFunc_AllowSpec( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_ForceCam( const char *pszName, int iSize, void *pbuf )
{
	if ( gCSViewPortMsgs )
		return gCSViewPortMsgs->MsgFunc_ForceCam( pszName, iSize, pbuf );

	return 0;
}

int __MsgFunc_CZCareerHUD( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	char *pString = READ_STRING();

	if ( !strcmp( pString, "MATCH" ) )
	{
		int ctWins = READ_LONG();
		int tWins = READ_LONG();
		int neededWins = READ_BYTE();
		int winBy = READ_BYTE();
		int roundResult = READ_BYTE();
		ShowCareerMatchEndMenu( ctWins, tWins, neededWins, winBy, roundResult );
	}
	else if ( !strcmp( pString, "ROUND" ) )
	{
		int ctWins = READ_LONG();
		int tWins = READ_LONG();
		int neededWins = READ_BYTE();
		int winBy = READ_BYTE();
		int roundResult = READ_BYTE();
		ShowCareerRoundEndMenu( ctWins, tWins, neededWins, winBy, roundResult );
	}

	return 0;
}

int __MsgFunc_BotVoice( const char *pszName, int iSize, void *pbuf )
{
	return gHUD.MsgFunc_BotVoice( pszName, iSize, pbuf );
}

void StudioSetShadowSprite( int iSprite );

int __MsgFunc_ShadowIdx( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	StudioSetShadowSprite( READ_LONG() );
	return 0;
}

int __MsgFunc_BotProgress( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	unsigned char command = READ_BYTE();
	char *progressType;
	int progress = 0;
	switch ( command )
	{
	case 0:
		progress = READ_BYTE();
		progressType = READ_STRING();
		if ( !gCSViewPortInterface->IsProgressBarVisible() )
			gCSViewPortInterface->StartProgressBar( progressType, 100, 0, false );
		gCSViewPortInterface->UpdateProgressBar( progressType, progress );
		break;
	case 1:
		progressType = READ_STRING();
		gCSViewPortInterface->StartProgressBar( progressType, 100, 0, false );
		break;
	case 2:
		gCSViewPortInterface->StopProgressBar();
		break;
	}
	return 0;
}

void CHud :: Init( void )
{
	HOOK_MESSAGE( Logo );
	HOOK_MESSAGE( ResetHUD );
	HOOK_MESSAGE( GameMode );
	HOOK_MESSAGE( InitHUD );
	HOOK_MESSAGE( ViewMode );
	HOOK_MESSAGE( SetFOV );
	HOOK_MESSAGE( HLTV );
	HOOK_MESSAGE( SpecHealth );
	HOOK_MESSAGE( Concuss );
	HOOK_MESSAGE( ReloadSound );
	HOOK_MESSAGE( BombDrop );
	HOOK_MESSAGE( BombPickup );
	HOOK_MESSAGE( ADStop );
	HOOK_MESSAGE( HostagePos );
	HOOK_MESSAGE( HostageK );
	HOOK_MESSAGE( CZCareerHUD );
	HOOK_MESSAGE( ShadowIdx );
	HOOK_MESSAGE( BotVoice );
	HOOK_MESSAGE( Brass );
	HOOK_MESSAGE( Fog );
	HOOK_MESSAGE( ShowTimer );
	HOOK_COMMAND( "+commandmenu", ShowCommandMenu );
	HOOK_COMMAND( "-commandmenu", HideCommandMenu );
	HOOK_COMMAND( "gunsmoke", ToggleGunSmoke );
	HOOK_COMMAND( "autobuy", AutoBuy );
	HOOK_COMMAND( "rebuy", Rebuy );
	HOOK_COMMAND( "buy", ClientBuy );

	if ( IsGame( "czero" ) )
		HOOK_COMMAND( "credits", RunCredits );
	HOOK_MESSAGE( TeamNames );
	HOOK_MESSAGE( Feign );
	HOOK_MESSAGE( Detpack );
	HOOK_MESSAGE( MOTD );
	HOOK_MESSAGE( BuildSt );
	HOOK_MESSAGE( RandomPC );
	HOOK_MESSAGE( ServerName );
	HOOK_MESSAGE( ScoreInfo );
	HOOK_MESSAGE( TeamScore );
	HOOK_MESSAGE( TeamInfo );
	HOOK_MESSAGE( Location );
	HOOK_MESSAGE( Spectator );
	HOOK_MESSAGE( AllowSpec );
	HOOK_MESSAGE( ForceCam );
	HOOK_MESSAGE( VGUIMenu );
	HOOK_MESSAGE( TutorText );
	HOOK_MESSAGE( TutorLine );
	HOOK_MESSAGE( TutorState );
	HOOK_MESSAGE( TutorClose );
	HOOK_MESSAGE( BuyClose );
	HOOK_MESSAGE( SpecHealth2 );
	HOOK_MESSAGE( BotProgress );

	if ( !TheBuyPresets )
		TheBuyPresets = new BuyPresetManager;
	TheBuyPresets->ResetItems();

	CVAR_CREATE( "hud_takesshots", "0", FCVAR_ARCHIVE );
	m_iLogo = 0;
	m_iFOV = 0;
	m_bShowTimer = true;
	m_autoBuyStringSent = true;
	m_rebuyStringSent = true;

	CVAR_CREATE( "zoom_sensitivity_ratio", "1.2", FCVAR_ARCHIVE );
	CVAR_CREATE( "max_shells", "120", FCVAR_ARCHIVE );
	CVAR_CREATE( "max_smokepuffs", "120", FCVAR_ARCHIVE );
	CVAR_CREATE( "fastsprites", "0", FCVAR_ARCHIVE );
	CVAR_CREATE( "cl_corpsestay", "600", FCVAR_ARCHIVE );
	CVAR_CREATE( "_cl_autowepswitch", "1", FCVAR_ARCHIVE | FCVAR_USERINFO );
	CVAR_CREATE( "scoreboard_showhealth", "1", FCVAR_ARCHIVE );
	CVAR_CREATE( "scoreboard_showmoney", "1", FCVAR_ARCHIVE );
	CVAR_CREATE( "scoreboard_shortheaders", "0", FCVAR_ARCHIVE );
	CVAR_CREATE( "scoreboard_showavatars", "1", FCVAR_ARCHIVE );
	default_fov = CVAR_CREATE( "default_fov", "90", FCVAR_ARCHIVE );
	cl_lw = gEngfuncs.pfnGetCvarPointer( "cl_lw" );
	m_pCvarStealMouse = CVAR_CREATE( "hud_capturemouse", "1", FCVAR_ARCHIVE );
	m_pCvarDraw = CVAR_CREATE( "hud_draw", "1", FCVAR_ARCHIVE );

	m_fGLTEXSORT = CVAR_GET_FLOAT( "gl_texsort" );
	if ( !CVAR_GET_FLOAT( "gl_alphamin" ) )
		m_bSoftwaremode = true;

	m_flGLZMAX = CVAR_GET_FLOAT( "gl_zmax" );

	cl_righthand = CVAR_CREATE( "cl_righthand", "1", FCVAR_ARCHIVE );
	cl_minmodels = CVAR_CREATE( "cl_minmodels", "0", FCVAR_ARCHIVE );
	cl_dynamiccrosshair = CVAR_CREATE( "cl_dynamiccrosshair", "1", FCVAR_ARCHIVE );
	cl_min_ct = CVAR_CREATE( "cl_min_ct", "2", FCVAR_ARCHIVE );
	cl_min_t = CVAR_CREATE( "cl_min_t", "1", FCVAR_ARCHIVE );
	cl_weather = CVAR_CREATE( "cl_weather", "1", FCVAR_ARCHIVE );

	if ( CVAR_GET_FLOAT( "developer" ) > 0 )
	{
		cl_fog_density = CVAR_CREATE( "cl_fog_density", "0", 0 );
		cl_fog_r = CVAR_CREATE( "cl_fog_r", "0", 0 );
		cl_fog_g = CVAR_CREATE( "cl_fog_g", "0", 0 );
		cl_fog_b = CVAR_CREATE( "cl_fog_b", "0", 0 );
	}
	cl_shadows = CVAR_CREATE( "cl_shadows", "1", FCVAR_ARCHIVE );
	cl_radartype = CVAR_CREATE( "cl_radartype", "0", FCVAR_ARCHIVE );

	if ( IsGame( "czero" ) )
	{
		cl_tutor = CVAR_CREATE( "tutor_enable", "1", FCVAR_ARCHIVE );
		cl_career_difficulty = CVAR_CREATE( "cl_career_difficulty", "0", FCVAR_ARCHIVE );
	}

	m_pSpriteList = NULL;

	// Clear any old HUD list
	if ( m_pHudList )
	{
		HUDLIST *pList;
		while ( m_pHudList )
		{
			pList = m_pHudList;
			m_pHudList = m_pHudList->pNext;
			free( pList );
		}
		m_pHudList = NULL;
	}

	// In case we get messages before the first update -- time will be valid
	m_flTime = 1.0;

	m_NightVision.Init();
	m_sniperScope.Init();
	m_Ammo.Init();
	m_Health.Init();
	m_SayText.Init();
	m_Spectator.Init();
	m_Geiger.Init();
	m_Train.Init();
	m_Battery.Init();
	m_Flash.Init();
	m_Message.Init();
	m_StatusBar.Init();
	m_DeathNotice.Init();
	m_AmmoSecondary.Init();
	m_TextMessage.Init();
	m_StatusIcons.Init();
	m_accountBalance.Init();
	m_roundTimer.Init();
	m_progressBar.Init();
	m_careerTaskTimer.Init();
	m_scenarioStatus.Init();
	m_Menu.Init();
	m_VGUI2Print.Init();

	GetClientVoice()->Init( &g_VoiceStatusHelper );
	MsgFunc_ResetHUD( 0, 0, NULL );

	m_bRenderGunSmoke = false;
	m_Teamplay = 1;
	g_ShellQueue.m_flDuration = 2;
	g_SmokePuffQueue.m_flDuration = 1;
}

CHud :: CHud() : m_pHudList( NULL ), m_iSpriteCount( 0 )
{
}

// CHud destructor
// cleans up memory allocated for m_rg* arrays
CHud :: ~CHud()
{
	delete [] m_rghSprites;
	delete [] m_rgrcRects;
	delete [] m_rgszSpriteNames;

	if ( m_pHudList )
	{
		HUDLIST *pList;
		while ( m_pHudList )
		{
			pList = m_pHudList;
			m_pHudList = m_pHudList->pNext;
			free( pList );
		}
		m_pHudList = NULL;
	}

	g_ShellQueue.Update( 99999 );
}

// GetSpriteIndex()
// searches through the sprite list loaded from hud.txt for a name matching SpriteName
// returns an index into the gHUD.m_rghSprites[] array
// returns 0 if sprite not found
int CHud :: GetSpriteIndex( const char *SpriteName )
{
	// look through the loaded sprite name list for SpriteName
	for ( int i = 0; i < m_iSpriteCount; i++ )
	{
		if ( strncmp( SpriteName, m_rgszSpriteNames + (i * MAX_SPRITE_NAME_LENGTH), MAX_SPRITE_NAME_LENGTH ) == 0 )
			return i;
	}

	return -1; // invalid sprite
}

void CHud :: VidInit( void )
{
	m_scrinfo.iSize = sizeof(m_scrinfo);
	GetScreenInfo(&m_scrinfo);

	if ( g_pParticleMan )
		g_pParticleMan->ResetParticles();

	// ----------
	// Load Sprites
	// ---------
//	m_hsprFont = LoadSprite("sprites/%d_font.spr");
	
	m_hsprLogo = 0;	
	m_hsprCursor = 0;

	if (ScreenWidth < 640)
		m_iRes = 320;
	else
		m_iRes = 640;
	

	// Only load this once
	if ( !m_pSpriteList )
	{
		// we need to load the hud.txt, and all sprites within
		m_pSpriteList = SPR_GetList("sprites/hud.txt", &m_iSpriteCountAllRes);

		if (m_pSpriteList)
		{
			// count the number of sprites of the appropriate res
			m_iSpriteCount = 0;
			client_sprite_t *p = m_pSpriteList;
			int j;
			for ( j = 0; j < m_iSpriteCountAllRes; j++ )
			{
				if ( p->iRes == m_iRes )
					m_iSpriteCount++;
				p++;
			}

			// allocated memory for sprite handle arrays
 			m_rghSprites = new HSPRITE[m_iSpriteCount];
			m_rgrcRects = new wrect_t[m_iSpriteCount];
			m_rgszSpriteNames = new char[m_iSpriteCount * MAX_SPRITE_NAME_LENGTH];

			p = m_pSpriteList;
			int index = 0;
			for ( j = 0; j < m_iSpriteCountAllRes; j++ )
			{
				if ( p->iRes == m_iRes )
				{
					char sz[256];
					sprintf(sz, "sprites/%s.spr", p->szSprite);
					m_rghSprites[index] = SPR_Load(sz);
					m_rgrcRects[index] = p->rc;
					strncpy( &m_rgszSpriteNames[index * MAX_SPRITE_NAME_LENGTH], p->szName, MAX_SPRITE_NAME_LENGTH );

					index++;
				}

				p++;
			}
		}
	}
	else
	{
		// we have already have loaded the sprite reference from hud.txt, but
		// we need to make sure all the sprites have been loaded (we've gone through a transition, or loaded a save game)
		client_sprite_t *p = m_pSpriteList;
		int index = 0;
		for ( int j = 0; j < m_iSpriteCountAllRes; j++ )
		{
			if ( p->iRes == m_iRes )
			{
				char sz[256];
				sprintf( sz, "sprites/%s.spr", p->szSprite );
				m_rghSprites[index] = SPR_Load(sz);
				index++;
			}

			p++;
		}
	}

	// assumption: number_1, number_2, etc, are all listed and loaded sequentially
	m_HUD_number_0 = GetSpriteIndex( "number_0" );

	m_NightVision.VidInit();
	m_sniperScope.VidInit();
	m_Ammo.VidInit();
	m_Health.VidInit();
	m_Spectator.VidInit();
	m_Geiger.VidInit();
	m_Train.VidInit();
	m_Battery.VidInit();
	m_Flash.VidInit();
	m_Message.VidInit();
	m_StatusBar.VidInit();
	m_DeathNotice.VidInit();
	m_SayText.VidInit();
	m_Menu.VidInit();
	m_AmmoSecondary.VidInit();
	m_StatusIcons.VidInit();
	m_accountBalance.VidInit();
	m_roundTimer.VidInit();
	m_progressBar.VidInit();
	m_careerTaskTimer.VidInit();
	m_scenarioStatus.VidInit();

	m_flCheatCheckTime = -1;
	m_flExpensiveCheckTime = -1;

	m_iFontHeight = m_rgrcRects[m_HUD_number_0].bottom - m_rgrcRects[m_HUD_number_0].top;
	m_iFontEngineHeight = vgui2::surface()->GetFontTall( _font );

	GetClientVoiceHud()->VidInit();
	m_VGUI2Print.VidInit();
}

int CHud::MsgFunc_Logo(const char *pszName,  int iSize, void *pbuf)
{
	BEGIN_READ( pbuf, iSize );

	// update Train data
	m_iLogo = READ_BYTE();

	return 1;
}

float g_lastFOV = 0.0;

/*
============
COM_FileBase
============
*/
// Extracts the base name of a file (no path, no extension, assumes '/' as path separator)
void COM_FileBase ( const char *in, char *out)
{
	int len, start, end;

	len = 0;
	if ( in )
		len = strlen( in );
	
	// scan backward for '.'
	end = len - 1;
	while ( end && in[end] != '.' && in[end] != '/' && in[end] != '\\' )
		end--;
	
	if ( in[end] != '.' )		// no '.', copy to end
		end = len-1;
	else 
		end--;					// Found ',', copy to left of '.'


	// Scan backward for '/'
	start = len-1;
	while ( start >= 0 && in[start] != '/' && in[start] != '\\' )
		start--;

	if ( in[start] != '/' && in[start] != '\\' )
		start = 0;
	else 
		start++;

	// Length of new sting
	len = end - start + 1;

	// Copy partial string
	strncpy( out, &in[start], len );
	// Terminate it
	out[len] = 0;
}

/*
=================
CHud::IsGame

=================
*/
int CHud::IsGame( const char *game )
{
	const char *gamedir;
	char gd[ 1024 ];

	gamedir = gEngfuncs.pfnGetGameDirectory();
	if ( gamedir && gamedir[0] )
	{
		COM_FileBase( gamedir, gd );
		if ( !stricmp( gd, game ) )
			return 1;
	}
	return 0;
}

/*
=====================
HUD_GetFOV

Returns last FOV
=====================
*/
float HUD_GetFOV( void )
{
	if ( gEngfuncs.pDemoAPI->IsRecording() )
	{
		// Write it
		int i = 0;
		unsigned char buf[ 100 ];

		// Active
		*( float * )&buf[ i ] = g_lastFOV;
		i += sizeof( float );

		Demo_WriteBuffer( TYPE_ZOOM, i, buf );
	}

	if ( gEngfuncs.pDemoAPI->IsPlayingback() )
	{
		g_lastFOV = g_demozoom;
	}
	return g_lastFOV;
}

int CHud::MsgFunc_SetFOV(const char *pszName,  int iSize, void *pbuf)
{
	BEGIN_READ( pbuf, iSize );

	int newfov = READ_BYTE();
	int def_fov = default_fov->value;

	int tfc = IsGame( "tfc" );

	//Weapon prediction already takes care of changing the fog. ( g_lastFOV ).
	if ( tfc && cl_lw && cl_lw->value )
		return 1;

	g_lastFOV = newfov;

	if ( newfov == 0 )
	{
		m_iFOV = def_fov;
	}
	else
	{
		m_iFOV = newfov;
	}

	// the clients fov is actually set in the client data update section of the hud

	// Set a new sensitivity
	if ( m_iFOV == def_fov )
	{  
		// reset to saved sensitivity
		m_flMouseSensitivity = 0;
	}
	else
	{  
		// set a new sensitivity that is proportional to the change from the FOV default
		m_flMouseSensitivity = sensitivity->value * ((float)newfov / (float)def_fov) * CVAR_GET_FLOAT("zoom_sensitivity_ratio");
	}

	return 1;
}


int CHud::MsgFunc_SpecHealth( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int health = READ_BYTE();
	gHUD.m_Health.m_iPlayerLastPointedAt = g_iUser2;
	g_PlayerExtraInfo[g_iUser2].health = health;
	gViewPortInterface->UpdateSpectatorPanel();
	return 1;
}

int CHud::MsgFunc_SpecHealth2( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int health = READ_BYTE();
	int entindex = READ_BYTE();
	gHUD.m_Health.m_iPlayerLastPointedAt = g_iUser2;
	g_PlayerExtraInfo[entindex].health = health;
	gViewPortInterface->UpdateSpectatorPanel();
	return 1;
}

int CHud::MsgFunc_HLTV( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	int player = READ_BYTE();
	int data = READ_BYTE();

	if ( !gEngfuncs.IsSpectateOnly() )
	{
		gEngfuncs.Con_DPrintf( "Warning! Received unexpected HLTV user message.\n" );
		return 1;
	}

	if ( data & 0x80 )
	{
		data &= 0x7f;
		if ( player )
			g_PlayerExtraInfo[player].health = data;
		else
		{
			for ( player = 0; player < MAX_PLAYERS; player++ )
				g_PlayerExtraInfo[player].health = data;
		}
	}
	else
	{
		if ( !data )
			data = std::max<int>( default_fov->value, 90 );

		if ( player )
			m_PlayerFOV[player] = data;
		else
		{
			for ( player = 0; player < MAX_PLAYERS; player++ )
				m_PlayerFOV[player] = data;
		}
	}
	return 1;
}

void CHud::AddHudElem(CHudBase *phudelem)
{
	HUDLIST *pdl, *ptemp;

//phudelem->Think();

	if (!phudelem)
		return;

	pdl = (HUDLIST *)malloc(sizeof(HUDLIST));
	if (!pdl)
		return;

	memset(pdl, 0, sizeof(HUDLIST));
	pdl->p = phudelem;

	if (!m_pHudList)
	{
		m_pHudList = pdl;
		return;
	}

	ptemp = m_pHudList;

	while (ptemp->pNext)
		ptemp = ptemp->pNext;

	ptemp->pNext = pdl;
}

float CHud::GetSensitivity( void )
{
	return m_flMouseSensitivity;
}

void CHud::VGUI2HudPrint( char *charMsg, int x, int y, int r, int g, int b )
{
	m_VGUI2Print.VGUI2HudPrint( charMsg, x, y, r, g, b );
}
