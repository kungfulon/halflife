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

#include "triangleeffect.h"

void VectorAngles( const float *forward, float *angles );

const Vector g_vecZero( 0, 0, 0 );

double g_dFrameRate;
float g_flOldFPSTime;

void CreateSpark( Vector origin, Vector vNormal, const char *szSpriteName )
{
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( szSpriteName ) ) );
	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: %s\n", szSpriteName );
		return;
	}

	Vector angles, forward, right, up, velocity;
	VectorAngles( vNormal, angles );
	AngleVectors( angles, forward, right, up );

	float flSpeed = gEngfuncs.pfnRandomFloat( 20, 80 );
	velocity = forward * gEngfuncs.pfnRandomFloat( flSpeed * 0.5, flSpeed )
		+ right * gEngfuncs.pfnRandomFloat( -flSpeed, flSpeed )
		+ up * gEngfuncs.pfnRandomFloat( -flSpeed, flSpeed );

	CBaseParticle *pCustom = CZ_NEW_PARTICLE( CBaseParticle );
	if ( !pCustom )
		return;

	pCustom->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, 0.25, 255 );
	pCustom->m_flGravity = 0.4;
	pCustom->m_flDampingVelocity = 0.5;
	pCustom->m_flAfterDampGrav = 0.7;
	pCustom->m_iRendermode = kRenderTransAdd;
	pCustom->SetCollisionFlags( TRI_COLLIDEWORLD );
	pCustom->m_iAfterDampFlags = TRI_COLLIDEWORLD;
	pCustom->m_vVelocity = velocity;
	pCustom->m_flBrightness = 255;
	pCustom->m_vAVelocity = Vector( 0, 0, 0 );
	pCustom->m_vColor = Vector( 255, 255, 255 );
	pCustom->m_iFrame = 0;
	pCustom->m_vAngles = angles;
	pCustom->m_flDieTime = gEngfuncs.GetClientTime() + 0.2f;
	pCustom->m_flFadeSpeed = 5;
	pCustom->m_flSize = 1.5;
}

void CreateParticles( Vector origin, Vector direction, int count, float speed, int iRand, int rendermode,
	float gravity, float scale, float scaleSpeed, float brightness, float fadeSpeed,
	float life, int type, int texture, int flags, Vector angles, Vector avelocity, Vector color )
{
	Vector velocity;
	float noise, znoise;
	int collisionFlags = 0;

	if ( flags & 1 )
		collisionFlags |= TRI_COLLIDEKILL;
	if ( flags & 2 )
		collisionFlags |= TRI_COLLIDEWORLD;
	if ( flags & 4 )
		collisionFlags |= TRI_COLLIDEALL;
	if ( flags & 64 )
		collisionFlags |= TRI_SPIRAL;
	if ( flags & 8 )
		collisionFlags |= TRI_ANIMATEDIE;
	if ( flags & 128 )
		collisionFlags |= 0x128000;	// Composite mask in the Deleted Scenes message handler.

	noise = iRand / 10.0f;
	znoise = noise * 1.5f;
	if ( znoise > 1 )
		znoise = 1;

	model_s *pSprite = gEngfuncs.hudGetModelByIndex( texture );
	float particleSpeed = speed * 2;
	float time = gEngfuncs.GetClientTime();
	float particleScale = scale / 10;
	float particleScaleSpeed = scaleSpeed / 10;

	for ( int i = 0; i < count; i++ )
	{
		velocity.x = direction.x + gEngfuncs.pfnRandomFloat( -noise, noise );
		velocity.y = direction.y + gEngfuncs.pfnRandomFloat( -noise, noise );
		velocity.z = direction.z + gEngfuncs.pfnRandomFloat( 0, znoise );
		velocity = velocity * gEngfuncs.pfnRandomFloat( particleSpeed * 0.8, particleSpeed * 1.2 );

		CBaseParticle *pParticle = NULL;
		switch ( type )
		{
		case 0:
			pParticle = g_pParticleMan->CreateParticle( origin, Vector( 0, 0, 0 ), pSprite, particleScale, brightness, "CreateParticles" );
			// The face-player path assumes the allocation succeeded.
			pParticle->SetRenderFlag( RENDER_FACEPLAYER );
			break;

		case 1:
			pParticle = g_pParticleMan->CreateParticle( origin, angles, pSprite, particleScale, brightness, "CreateParticles" );
			break;

		case 2:
			pParticle = g_pParticleMan->CreateParticle( origin, Vector( 0, 0, 0 ), pSprite, particleScale, brightness, "CreateParticles" );
			break;

		case 3:
			pParticle = g_pParticleMan->CreateParticle( origin, angles, pSprite, particleScale, brightness, "CreateParticles" );
			break;

		case 4:
			pParticle = g_pParticleMan->CreateParticle( origin, angles, pSprite, particleScale, brightness, "CreateParticles" );
			break;

		case 5:
			pParticle = g_pParticleMan->CreateParticle( origin, angles, pSprite, particleScale, brightness, "CreateParticles" );
			break;

		case 6:
			pParticle = g_pParticleMan->CreateParticle( origin, Vector( 0, 0, 0 ), pSprite, particleScale, brightness, "CreateParticles" );
			break;

		}

		if ( !pParticle )
			return;

		pParticle->m_iRendermode = rendermode;
		pParticle->m_flGravity = gravity;
		pParticle->m_flSize = particleScale;
		pParticle->m_flScaleSpeed = particleScaleSpeed;
		pParticle->m_flBrightness = brightness;
		pParticle->m_flFadeSpeed = fadeSpeed;
		pParticle->m_flDieTime = time + life;
		pParticle->m_vVelocity = velocity;
		pParticle->SetCollisionFlags( collisionFlags );
		pParticle->m_vAngles = angles;
		pParticle->m_vAVelocity = avelocity;
		pParticle->m_vColor = color;

		if ( flags & 16 )
			pParticle->m_iFrame = gEngfuncs.pfnRandomLong( 0, pSprite->numframes - 1 );
		else if ( pSprite->numframes > 1 )
		{
			pParticle->m_iFramerate = 15;
			pParticle->m_iNumFrames = pSprite->numframes;
		}
	}
}
