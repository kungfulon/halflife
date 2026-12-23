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

void CTriangleWallPuff::Think( float flTime )
{
	if ( m_iFrame < 8 )
		Animate( flTime );
	Contract( flTime );
	Expand( flTime );
	Fade( flTime );
	Spin( flTime );
	CheckCollision( flTime );
	CalculateVelocity( flTime );

	if ( m_flActivateTime && flTime >= m_flActivateTime )
	{
		m_flActivateTime = 0;
		m_flGravity = -0.02;
		m_vAVelocity = Vector( 0.0f, 0.0f, 0.4f );
		VectorScale( m_vVelocity, 0.1, m_vVelocity );
	}
}

void CreateDebrisWallPuff( Vector origin, Vector vVelocity, Vector vColor, int iPuff, bool bBlood )
{
	model_s *pSprite;
	if ( bBlood )
		pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/large_smoke_01_ind.spr" ) ) );
	else
	{
		if ( !iPuff )
			pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/large_smoke_01_ind.spr" ) ) );
		else
			pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/puff.spr" ) ) );
	}

	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: sprites/large_smoke_01_ind.spr\n" );
		return;
	}

	float scale = gEngfuncs.pfnRandomFloat( 15, 20 );
	if ( iPuff > 0 )
		scale = gEngfuncs.pfnRandomFloat( 5 * iPuff, 10 * iPuff );

	float brightness;
	if ( bBlood )
		brightness = 215;
	else if ( !iPuff )
		brightness = 255;
	else
		brightness = 100;

	CTriangleWallPuff *pSmoke = CZ_NEW_PARTICLE( CTriangleWallPuff );
	if ( !pSmoke )
		return;

	pSmoke->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, scale, brightness );
	pSmoke->m_flGravity = -0.1;
	pSmoke->m_iRendermode = kRenderTransAlpha;
	pSmoke->SetCollisionFlags( TRI_COLLIDEWORLD );
	pSmoke->SetLightFlag( LIGHT_NONE );
	pSmoke->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
	pSmoke->m_flSize = scale;
	pSmoke->m_vAVelocity = Vector( 0.0f, 0.0f, gEngfuncs.pfnRandomFloat( -1.5, 1.5 ) );
	pSmoke->m_flActivateTime = gEngfuncs.GetClientTime() + 0.1;
	pSmoke->m_flFadeSpeed = 7.5;
	pSmoke->m_flMass = gEngfuncs.pfnRandomFloat( 2, 3 );

	if ( iPuff > 0 )
		pSmoke->m_vVelocity = vVelocity * (30 * iPuff);
	else
		pSmoke->m_vVelocity = vVelocity * 95;

	if ( iPuff > 0 && !bBlood )
	{
		pSmoke->m_iNumFrames = 9;
		pSmoke->m_iFramerate = 15;
		pSmoke->m_flScaleSpeed = 0.5;
		pSmoke->m_flDieTime = gEngfuncs.GetClientTime() + 0.7f;
	}
	else
	{
		pSmoke->m_flScaleSpeed = 0.9;
		pSmoke->m_flDieTime = gEngfuncs.GetClientTime() + 3;
	}

	if ( bBlood )
		pSmoke->m_vColor = Vector( 80, 15, 0 );
	else
		pSmoke->m_vColor = vColor;
}
