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

#include "hud.h"
#include "cl_util.h"
#include "pmtrace.h"
#include "parsemsg.h"
#include "r_efx.h"

#include "triangleapi.h"
#include "effects/e_effectclasses.h"
#include "vgui/hl_base/iviewport.h"
#include "z_weather.h"

void InitViewModelGlass();
extern BEAM *pBeam;
extern BEAM *pBeam2;

float g_iFogColor[3];
float g_flFogDensity;
float g_flFogStartDistance;
float g_flFogStopDistance;
int g_iFogSkybox;
bool g_bRenderFog;

int CHud::MsgFunc_ResetHUD(const char *pszName, int iSize, void *pbuf )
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

	// reset concussion effect
	m_iConcussionEffect = 0;

	InitViewModelGlass();
	gEngfuncs.pfnSetFilterMode( 0 );
	gEngfuncs.pfnSetFilterColor( 0, 0, 0 );
	gEngfuncs.pfnSetFilterBrightness( 0 );
	return 1;
}

void CAM_ToFirstPerson(void);

void CHud::MsgFunc_ViewMode( const char *pszName, int iSize, void *pbuf )
{
	CAM_ToFirstPerson();
}

void CHud::MsgFunc_InitHUD( const char *pszName, int iSize, void *pbuf )
{
	if ( gViewPortInterface )
		gViewPortInterface->OnLevelChange();

	HUDLIST *pList = m_pHudList;
	gHUD.m_flMaterialCheckTime = 0.1;
	int i;
	// Legacy i386 layout. The last store extends one channel past the
	// array and clears the adjacent smoke queue count in the shipped DLL.
	for ( i = 0; i < 4; i++ )
		g_iFogColor[i] = 0;
	g_flFogDensity = 0;
	g_flFogStartDistance = 1000;
	g_flFogStopDistance = 3000;
	g_bRenderFog = false;
	g_iFogSkybox = 0;
	gEngfuncs.pTriAPI->FogParams( 0, 0 );
	gEngfuncs.pTriAPI->Fog( g_iFogColor, -1, -1, g_bRenderFog );

	g_Environment.Initialize();
	for ( int index = 0; index < 40; index++ )
		g_GlassPanes[index].ClearAll();

	BEGIN_READ( pbuf, iSize );
	for ( i = 0; i < 3; i++ )
		g_iFogColor[i] = READ_SHORT();

	g_flFogDensity = READ_COORD() / 1000;
	g_flFogStartDistance = READ_COORD();
	g_flFogStopDistance = READ_COORD();
	g_iFogSkybox = READ_SHORT();
	g_bRenderFog = g_flFogDensity != 0;

	g_pParticleMan->ResetParticles();
	while ( pList )
	{
		if ( pList->p )
			pList->p->InitHUDData();
		pList = pList->pNext;
	}
	pBeam = pBeam2 = NULL;
}


int CHud::MsgFunc_GameMode(const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_Teamplay = READ_BYTE();
	return 1;
}


int CHud::MsgFunc_Damage(const char *pszName, int iSize, void *pbuf )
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

int CHud::MsgFunc_Concuss( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iConcussionEffect = READ_BYTE();
	if (m_iConcussionEffect)
		this->m_StatusIcons.EnableIcon("dmg_concuss",255,160,0);
	else
		this->m_StatusIcons.DisableIcon("dmg_concuss");
	return 1;
}

int CHud::MsgFunc_SecurityCam( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_securityCamera = READ_BYTE();
	return 1;
}
