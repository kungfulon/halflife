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

void CTriangleDust::Think( float flTime )
{
	if ( m_flActivateTime && flTime >= m_flActivateTime )
	{
		m_flActivateTime = 0;
		m_flGravity = -0.035;
		VectorScale( m_vVelocity, 0.05, m_vVelocity );
	}

	if ( m_vAVelocity.z )
	{
		m_vAVelocity.z -= 0.01;
		if ( m_vAVelocity.z < 0 )
			m_vAVelocity.z = 0;
	}

	CBaseParticle::Think( flTime );
}

void CreateDustRing( Vector origin, Vector vVelocity, float flScale )
{
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/gas_puff_01.spr" ) ) );
	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: sprites/gas_puff_01.spr\n" );
		return;
	}

	float brightness = 235;
	CTriangleDust *pSmoke = CZ_NEW_PARTICLE( CTriangleDust );
	if ( !pSmoke )
		return;

	pSmoke->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, flScale, brightness );
	pSmoke->m_flGravity = 0;
	pSmoke->m_iRendermode = kRenderTransAlpha;
	pSmoke->m_vVelocity = vVelocity;
	pSmoke->m_flSize = flScale;
	pSmoke->m_vAVelocity = Vector( 0.f, 0.f, gEngfuncs.pfnRandomFloat( 1, -3 ) );
	pSmoke->m_flActivateTime = gEngfuncs.GetClientTime() + 0.15;
	pSmoke->m_flScaleSpeed = 0.2;
	pSmoke->m_flFadeSpeed = 0;
	pSmoke->m_flDieTime = gEngfuncs.GetClientTime() + 2;
	pSmoke->m_flMass = gEngfuncs.pfnRandomFloat( 2, 3 );
	pSmoke->m_vColor = Vector( 150, 150, 120 );
	pSmoke->m_iFrame = gEngfuncs.pfnRandomLong( 0, 1 );
	pSmoke->SetCollisionFlags( TRI_COLLIDEWORLD );
	pSmoke->SetLightFlag( LIGHT_NONE );
	pSmoke->SetCullFlag( CULL_FRUSTUM_SPHERE | CULL_PVS );
	pSmoke->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
}

void CHEGrenadeSmoke::Touch( Vector pos, Vector normal, int index )
{
	Vector wall_normal, smoke_velocity, new_velocity;
	float flLength;

	smoke_velocity = m_vVelocity;
	wall_normal = normal;
	flLength = sqrt( smoke_velocity.y * smoke_velocity.y + smoke_velocity.x * smoke_velocity.x
		+ smoke_velocity.z * smoke_velocity.z );

	if ( flLength == 0 )
	{
		smoke_velocity.x = 0;
		smoke_velocity.y = 0;
		smoke_velocity.z = 0;
	}
	else
		smoke_velocity = smoke_velocity.Normalize();

	new_velocity = CrossProduct( smoke_velocity, wall_normal );
	new_velocity = CrossProduct( new_velocity, wall_normal );

	if ( flLength > 300 )
		flLength = 300;

	new_velocity = new_velocity.Normalize();
	new_velocity = new_velocity * (flLength * 1.5);
	m_vVelocity = new_velocity;
}

void CHEGrenadeSmoke::Think( float flTime )
{
	if ( m_flBrightness >= 105 && m_flDieTime - flTime < 3 )
	{
		m_flScaleSpeed = 0;
		m_vAVelocity = Vector( 0, 0, 0 );
	}

	CBaseParticle::Think( flTime );

	if ( m_flActivateTime && flTime >= m_flActivateTime && !m_bInsideSmoke )
	{
		m_flActivateTime = 0;
		VectorScale( m_vVelocity, 0.2, m_vVelocity );
	}
}

void CreateGrenadeSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke )
{
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/gas_puff_01.spr" ) ) );
	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: sprites/gas_puff_01.spr\n" );
		return;
	}

	float scale = gEngfuncs.pfnRandomFloat( 140, 180 );
	CHEGrenadeSmoke *pSmoke = CZ_NEW_PARTICLE( CHEGrenadeSmoke );
	if ( !pSmoke )
		return;

	pSmoke->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, scale, 255 );
	pSmoke->m_flGravity = 0;
	pSmoke->m_iRendermode = kRenderTransAlpha;
	pSmoke->m_vVelocity = vVelocity * 0.5;
	pSmoke->m_flSize = scale;
	pSmoke->m_flFadeSpeed = 0;
	pSmoke->m_flScaleSpeed = 0.2;
	pSmoke->m_iFrame = gEngfuncs.pfnRandomLong( 0, 1 );
	pSmoke->m_flDieTime = gEngfuncs.GetClientTime() + 6.5;

	if ( bInsideSmoke )
	{
		pSmoke->m_vAVelocity = Vector( 0.f, 0.f, gEngfuncs.pfnRandomFloat( -1.5, 1.5 ) );
		pSmoke->m_flActivateTime = gEngfuncs.GetClientTime() + 0.2;
		pSmoke->m_bInsideSmoke = true;
		pSmoke->m_vColor = Vector( 75, 75, 75 );
	}
	else
	{
		pSmoke->m_vAVelocity = Vector( 0.f, 0.f, gEngfuncs.pfnRandomFloat( -1.7, 1.7 ) );
		pSmoke->m_flActivateTime = gEngfuncs.GetClientTime() + 0.05;
		pSmoke->m_bInsideSmoke = false;
		float flColor = gEngfuncs.pfnRandomFloat( 75.5, 100.5 );
		pSmoke->m_vColor = Vector( flColor, flColor, flColor );
		pSmoke->m_flDieTime = gEngfuncs.GetClientTime() + 6;
	}

	pSmoke->m_flMass = gEngfuncs.pfnRandomFloat( 5, 10 );
	pSmoke->SetCollisionFlags( TRI_COLLIDEWORLD );
	pSmoke->SetLightFlag( LIGHT_NONE );
	pSmoke->SetCullFlag( CULL_FRUSTUM_SPHERE | CULL_PVS );
	pSmoke->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
}

void CreateHEGrenadeFlashGlow( Vector vOrigin, int iFlare )
{
	char sprname[64];
	sprintf( sprname, "sprites/flare%d.spr", iFlare );
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( sprname ) ) );
	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: %s\n", sprname );
		return;
	}

	cl_entity_t *ent = gEngfuncs.GetLocalPlayer();
	CBaseParticle *pParticle = CZ_NEW_PARTICLE( CBaseParticle );
	if ( !pParticle )
		return;

	float flSize = iFlare == 1 ? 75 : 135;
	pParticle->InitializeSprite( vOrigin, Vector( 0, 0, 0 ), pSprite, flSize, 255 );
	pParticle->m_iRendermode = kRenderTransAdd;
	pParticle->SetLightFlag( LIGHT_NONE );
	pParticle->SetCullFlag( CULL_FRUSTUM_SPHERE | CULL_PVS );
	if ( iFlare == 1 )
		pParticle->m_flScaleSpeed = 35;
	else
	{
		pParticle->m_vAngles.z = 90;
		pParticle->m_flScaleSpeed = 55;
	}
	pParticle->m_flFadeSpeed = 0;
	pParticle->m_iFrame = 0;
	pParticle->m_vColor = Vector( 255, 225, 175 );
	pParticle->m_flDieTime = gEngfuncs.GetClientTime() + 0.15;
	pParticle->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
}

void CreateHEGrenadeFlash( Vector vOrigin )
{
	char *sprname = "sprites/zerog-frag1.spr";
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( sprname ) ) );
	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: %s\n", sprname );
		return;
	}

	CreateHEGrenadeFlashGlow( vOrigin, 1 );
	CreateHEGrenadeFlashGlow( vOrigin, 1 );
	CreateHEGrenadeFlashGlow( vOrigin, 3 );

	cl_entity_t *ent = gEngfuncs.GetLocalPlayer();
	CBaseParticle *pParticle = CZ_NEW_PARTICLE( CBaseParticle );
	if ( !pParticle )
		return;

	pParticle->InitializeSprite( vOrigin, Vector( 0, 0, 0 ), pSprite, 175, 234 );
	pParticle->m_iRendermode = kRenderTransAdd;
	pParticle->SetCollisionFlags( TRI_ANIMATEDIE );
	pParticle->SetLightFlag( LIGHT_NONE );
	pParticle->SetCullFlag( CULL_FRUSTUM_SPHERE | CULL_PVS );
	pParticle->m_vAngles.z = 55;
	pParticle->m_flFadeSpeed = 0;
	pParticle->m_iFrame = 0;
	pParticle->m_vColor = Vector( 255, 225, 225 );
	pParticle->m_flDieTime = gEngfuncs.GetClientTime() + 10.1;
	pParticle->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
	pParticle->m_iNumFrames = pSprite->numframes;
	pParticle->m_iFramerate = 90;
}
