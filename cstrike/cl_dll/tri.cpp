//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

// Triangle rendering, if any

#include "hud.h"
#include "cl_util.h"

// Triangle rendering apis are in gEngfuncs.pTriAPI

#include "const.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "triangleapi.h"
#include "Exports.h"

#include "particleman.h"
#include "tri.h"
#include "r_studioint.h"
#include "fog.h"
#include "pm_shared.h"
#include "z_weather.h"

extern engine_studio_api_t IEngineStudio;
extern IParticleMan *g_pParticleMan;
extern float g_flGravity;
extern Vector v_angles;
extern int g_iWaterLevel;

FogParameters g_FogParameters;

void RenderFog()
{
	FogParameters fog = g_FogParameters;
	if ( cl_fog_density )
		fog.density = cl_fog_density->value;
	if ( cl_fog_r )
		fog.color[0] = cl_fog_r->value;
	if ( cl_fog_g )
		fog.color[1] = cl_fog_g->value;
	if ( cl_fog_b )
		fog.color[2] = cl_fog_b->value;

	bool bFog = g_iWaterLevel < 2 && fog.density > 0;
	gEngfuncs.pTriAPI->FogParams( fog.density, fog.affectsSkyBox );
	gEngfuncs.pTriAPI->Fog( fog.color, 100, 2000, bFog );
}

void CL_DLLEXPORT HUD_DrawNormalTriangles( void )
{
	gHUD.m_Spectator.DrawOverview();
}

void CL_DLLEXPORT HUD_DrawTransparentTriangles( void )
{
	RenderFog();

	if ( g_pParticleMan )
	{
		if ( !g_iUser1 || g_iUser1 == OBS_ROAMING )
			g_pParticleMan->SetVariables( g_flGravity, gHUD.m_vecAngles );
		else
			g_pParticleMan->SetVariables( g_flGravity, v_angles );

		g_pParticleMan->Update();
		g_Environment.Update();
	}
}

void CreateGasInside( Vector origin );

void CPartSmokeGrenade::Think( float flTime )
{
	if ( m_flBrightness >= 255 && m_flDieTime - flTime < 3 )
	{
		m_flScaleSpeed = 0;
		m_vAVelocity = Vector( 0, 0, 0 );
		m_flTimeCreated = flTime;
	}

	if ( m_flDieTime - flTime > 5 )
	{
		if ( m_bInsideSmoke )
		{
			if ( m_flBrightness < 255 && m_flFadeSpeed == 0 )
				m_flBrightness += (flTime - m_flTimeCreated) * 5 + 8;
		}
		else
		{
			if ( m_flBrightness < 255 && m_flFadeSpeed == 0 )
				m_flBrightness += (flTime - m_flTimeCreated) * 5 + 10;
		}

		if ( m_flBrightness > 255 )
			m_flBrightness = 255;
	}
	else
	{
		if ( m_flBrightness > 0 )
			m_flBrightness -= (flTime - m_flTimeCreated) * 0.1f;

		if ( m_flBrightness < 0 )
		{
			m_flBrightness = 0;
			m_flDieTime = gEngfuncs.GetClientTime();
		}
	}

	CBaseParticle::Think( flTime );

	if ( m_flDampingTime && flTime >= m_flDampingTime && !m_bDampMod )
	{
		m_flDampingTime = gEngfuncs.GetClientTime() + 0.2;
		m_bDampMod = true;

		if ( m_bSpawnInside )
			CreateGasInside( m_vRingOrigin );
	}

	if ( m_flDampingTime && flTime >= m_flDampingTime && m_bDampMod )
	{
		m_flDampingTime = 0;
		VectorScale( m_vVelocity, 0.035f, m_vVelocity );
	}
}

CPartSmokeGrenade *CPartSmokeGrenade::Create( Vector org, Vector normal, model_s *sprite, float size, float brightness, const char *classname )
{
	CPartSmokeGrenade *pEffect = new CPartSmokeGrenade;
	if ( pEffect )
	{
		if ( !sprite )
			return NULL;

		pEffect->InitializeSprite( org, normal, sprite, size, brightness );
		return pEffect;
	}
	return NULL;
}

void CreateGasSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke, bool bSpawnInside, bool bBlowable )
{
	if ( !g_pParticleMan )
		return;

	model_s *pSprite;
	if ( IEngineStudio.IsHardware() )
		pSprite = (model_s *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/gas_puff_01.spr" ) );
	else
		pSprite = (model_s *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/black_smoke4.spr" ) );

	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: sprites/gas_puff_01.spr\n" );
		return;
	}

	float scale = gEngfuncs.pfnRandomFloat( 175, 225 );
	CPartSmokeGrenade *pSmoke = CPartSmokeGrenade::Create( origin, Vector( 0, 0, 1 ), pSprite, scale, 190, NULL );
	if ( !pSmoke )
		return;

	pSmoke->m_flGravity = 0;
	pSmoke->m_iRendermode = kRenderTransAlpha;
	pSmoke->SetCollisionFlags( TRI_COLLIDEWORLD );
	pSmoke->m_vRingOrigin = origin;
	pSmoke->m_vVelocity = vVelocity;
	pSmoke->m_flSize = scale;
	pSmoke->m_flScaleSpeed = 0.1f;

	if ( IEngineStudio.IsHardware() )
		pSmoke->m_iFrame = gEngfuncs.pfnRandomLong( 0, 1 );
	else
		pSmoke->m_iFrame = gEngfuncs.pfnRandomLong( 15, 25 );

	if ( !bInsideSmoke )
	{
		pSmoke->m_vAVelocity = Vector( 0.0f, 0.0f, gEngfuncs.pfnRandomFloat( -1, 1 ) );
		pSmoke->m_flDampingTime = gEngfuncs.GetClientTime() + 0.001;
		pSmoke->m_flDieTime = gEngfuncs.GetClientTime() + 20;
		pSmoke->m_bInsideSmoke = false;
		pSmoke->m_bSpawnInside = bSpawnInside;
		pSmoke->m_bDampMod = false;
	}
	else
	{
		pSmoke->m_vAVelocity = Vector( 0.0f, 0.0f, gEngfuncs.pfnRandomFloat( -0.8f, 0.8f ) );
		pSmoke->m_flDampingTime = 0;
		pSmoke->m_flDieTime = gEngfuncs.GetClientTime() + 30;
		pSmoke->m_bInsideSmoke = true;
		pSmoke->m_flScaleSpeed = 0.05f;
		pSmoke->m_bSpawnInside = bSpawnInside;
	}

	pSmoke->m_flMass = gEngfuncs.pfnRandomFloat( 1.0f, 1.5f );
	float flRandomColor = gEngfuncs.pfnRandomFloat( 155, 175 );
	pSmoke->m_vColor = Vector( flRandomColor, flRandomColor, flRandomColor );
	pSmoke->SetLightFlag( LIGHT_NONE );
	pSmoke->SetCullFlag( CULL_PVS | CULL_FRUSTUM_PLANE );
	pSmoke->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
	pSmoke->m_bAffectedByForce = false;
	pSmoke->m_flFadeSpeed = -1;

	if ( !bBlowable )
		pSmoke->m_bAffectedByForce = true;
}

void CPartSmokeGrenade::Force( void )
{
	if ( !m_bAffectedByForce )
	{
		CreateGasSmoke( m_vOrigin, Vector( 0, 0, 0 ), false, false, false );
		m_bAffectedByForce = true;
	}
}

void CreateGasInside( Vector origin )
{
	Vector vOrigin;
	Vector vAngles, vforward, vright, vup;
	int i;

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		gEngfuncs.pfnAngleVectors( vAngles, vforward, vright, vup );
		vOrigin = origin;
		VectorNormalize( vforward );
		vOrigin = vOrigin + vforward * gEngfuncs.pfnRandomFloat( 90, 110 ) + vup * 45;
		CreateGasSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );
	}

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		gEngfuncs.pfnAngleVectors( vAngles, vforward, vright, vup );
		vOrigin = origin;
		VectorNormalize( vforward );
		vOrigin = vOrigin + vforward * 90 + vup * 60;
		CreateGasSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );
	}

	vAngles = Vector( 0, 45, 0 );
	gEngfuncs.pfnAngleVectors( vAngles, vforward, vright, vup );
	vOrigin = origin;
	VectorNormalize( vforward );
	vOrigin = vOrigin + vforward * 45 + vup * 55;
	CreateGasSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );

	vAngles = Vector( 0, 270, 0 );
	gEngfuncs.pfnAngleVectors( vAngles, vforward, vright, vup );
	vOrigin = origin;
	VectorNormalize( vforward );
	vOrigin = vOrigin + vforward * 45 + vup * 55;
	CreateGasSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );

	CreateGasSmoke( origin, Vector( 0, 0, 0 ), true, false, true );
}
