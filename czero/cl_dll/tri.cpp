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
#include "entity_state.h"
#include "cl_entity.h"
#include "com_model.h"
#include "triangleapi.h"
#include "pm_defs.h"
#include "event_api.h"
#include "r_efx.h"
#include "r_studioint.h"
#include "effects/e_effectclasses.h"

#include "Exports.h"
#include "z_weather.h"

extern float g_iFogColor[3];
extern float g_flFogDensity;
extern float g_flFogStartDistance;
extern float g_flFogStopDistance;
extern bool g_bRenderFog;
int g_iWaterLevel;
extern int g_iFogSkybox;

void RenderFog()
{
	if ( g_iWaterLevel < 2 && g_flFogDensity >= 0 )
	{
		gEngfuncs.pTriAPI->FogParams( g_flFogDensity, g_iFogSkybox );
		gEngfuncs.pTriAPI->Fog( g_iFogColor, g_flFogStartDistance, g_flFogStopDistance, g_bRenderFog );
	}
}

void CL_DLLEXPORT HUD_DrawNormalTriangles()
{
	gHUD.m_Spectator.DrawOverview();
}

void CL_DLLEXPORT HUD_DrawTransparentTriangles()
{
	if ( g_pParticleMan )
		g_pParticleMan->Update();
	RenderFog();
	g_Environment.Update();
	UpdateBlowTorchEffect();
}
