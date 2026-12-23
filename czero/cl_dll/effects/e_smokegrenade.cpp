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

extern engine_studio_api_t IEngineStudio;

void CreatePoisonInside( Vector origin );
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

void CPoisonSmoke::Think( float flTime )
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
			CreatePoisonInside( m_vRingOrigin );
	}

	if ( m_flDampingTime && flTime >= m_flDampingTime && m_bDampMod )
	{
		m_flDampingTime = 0;
		VectorScale( m_vVelocity, 0.035f, m_vVelocity );
	}
}

void CreatePoisonSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke, bool bSpawnInside, bool bBlowable )
{
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/gas_puff_01.spr" ) ) );

	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: sprites/gas_puff_01.spr\n" );
		return;
	}

	float scale = gEngfuncs.pfnRandomFloat( 175, 225 );
	CPoisonSmoke *pSmoke = CZ_NEW_PARTICLE( CPoisonSmoke );
	if ( !pSmoke )
		return;

	pSmoke->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, scale, 190 );
	pSmoke->m_flGravity = 0;
	pSmoke->m_iRendermode = kRenderTransAlpha;
	pSmoke->SetCollisionFlags( TRI_COLLIDEWORLD );
	pSmoke->m_vRingOrigin = origin;
	pSmoke->m_vVelocity = vVelocity;
	pSmoke->m_flSize = scale;
	pSmoke->m_flFadeSpeed = -1;

	pSmoke->m_iFrame = gEngfuncs.pfnRandomLong( 0, 1 );

	pSmoke->m_flScaleSpeed = 0.1f;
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
	pSmoke->m_vColor = Vector( 209, 203, 118 );
	pSmoke->SetLightFlag( LIGHT_NONE );
	pSmoke->SetCullFlag( CULL_PVS | CULL_FRUSTUM_PLANE );
	pSmoke->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
	pSmoke->m_bAffectedByForce = false;

	if ( !bBlowable )
		pSmoke->m_bAffectedByForce = true;
}

void CreatePoisonInside( Vector origin )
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
		CreatePoisonSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );
	}

	for ( i = 0; i < 360; i += 45 )
	{
		vAngles = Vector( 0, i, 0 );
		gEngfuncs.pfnAngleVectors( vAngles, vforward, vright, vup );
		vOrigin = origin;
		VectorNormalize( vforward );
		vOrigin = vOrigin + vforward * 90 + vup * 60;
		CreatePoisonSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );
	}

	vAngles = Vector( 0, 45, 0 );
	gEngfuncs.pfnAngleVectors( vAngles, vforward, vright, vup );
	vOrigin = origin;
	VectorNormalize( vforward );
	vOrigin = vOrigin + vforward * 45 + vup * 55;
	CreatePoisonSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );

	vAngles = Vector( 0, 270, 0 );
	gEngfuncs.pfnAngleVectors( vAngles, vforward, vright, vup );
	vOrigin = origin;
	VectorNormalize( vforward );
	vOrigin = vOrigin + vforward * 45 + vup * 55;
	CreatePoisonSmoke( vOrigin, Vector( 0, 0, 0 ), true, false, true );

	CreatePoisonSmoke( origin, Vector( 0, 0, 0 ), true, false, true );
}

void CreateGasSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke, bool bSpawnInside, bool bBlowable )
{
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
	CPartSmokeGrenade *pSmoke = CZ_NEW_PARTICLE( CPartSmokeGrenade );
	if ( !pSmoke )
		return;

	pSmoke->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, scale, 190 );
	pSmoke->m_flGravity = 0;
	pSmoke->m_iRendermode = kRenderTransAlpha;
	pSmoke->SetCollisionFlags( TRI_COLLIDEWORLD );
	pSmoke->m_vRingOrigin = origin;
	pSmoke->m_vVelocity = vVelocity;
	pSmoke->m_flSize = scale;
	pSmoke->m_flFadeSpeed = -1;

	if ( IEngineStudio.IsHardware() )
		pSmoke->m_iFrame = gEngfuncs.pfnRandomLong( 0, 1 );
	else
		pSmoke->m_iFrame = gEngfuncs.pfnRandomLong( 15, 25 );

	pSmoke->m_flScaleSpeed = 0.1f;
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

	if ( !bBlowable )
		pSmoke->m_bAffectedByForce = true;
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
