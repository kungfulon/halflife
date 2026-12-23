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
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "vgui/iczeroviewport.h"

DECLARE_COMMAND(m_WorldMap, ShowMap);
DECLARE_COMMAND(m_WorldMap, HideMap);
DECLARE_MESSAGE(m_WorldMap, MapInfo);

int CHudWorldMap::Init()
{
	gHUD.AddHudElem(this);

	HOOK_COMMAND("+showmap", ShowMap);
	HOOK_COMMAND("-showmap", HideMap);
	HOOK_MESSAGE(MapInfo);

	InitHUDData();
	return 1;
}

int CHudWorldMap::VidInit()
{
	return 1;
}

int CHudWorldMap::Draw(float fTime)
{
	return 1;
}

void CHudWorldMap::Think()
{
}

int CHudWorldMap::MsgFunc_MapInfo(const char *pszName, int iSize, void *pbuf)
{
	m_iFlags |= HUD_ACTIVE;
	BEGIN_READ(pbuf, iSize);

	gCzeroViewPortInterface->ShowWorldMap();
	return 1;
}

void CHudWorldMap::UserCmd_ShowMap()
{
	gCzeroViewPortInterface->ShowWorldMap();
}

void CHudWorldMap::UserCmd_HideMap()
{
	gCzeroViewPortInterface->HideWorldMap();
}
