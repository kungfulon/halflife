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

#include "parsemsg.h"
#include "particle.h"
#include "triangleeffect.h"
#include <map>

std::map<int, ParticleEmitter> g_ParticleEmitList;

DECLARE_MESSAGE( m_Particles, Particles )
DECLARE_MESSAGE( m_Particles, PartState )
DECLARE_MESSAGE( m_Particles, TmpSprite )

bool IsInLocalVisSet( const int iIndex );

ParticleEmitter::ParticleEmitter()
{
	state = 0;
	m_flNextEmitTime = 0;
}

int CHudParticles::Init()
{
	gHUD.AddHudElem( this );
	m_iFlags = HUD_ACTIVE;
	HOOK_MESSAGE( Particles );
	HOOK_MESSAGE( PartState );
	HOOK_MESSAGE( TmpSprite );
	return 1;
}

void CHudParticles::Reset()
{
	m_iFlags = HUD_ACTIVE;
}

int CHudParticles::VidInit()
{
	m_iFlags = HUD_ACTIVE;
	g_ParticleEmitList.clear();
	return 1;
}

int CHudParticles::MsgFunc_TmpSprite( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	Vector origin;
	origin.x = READ_COORD();
	origin.y = READ_COORD();
	origin.z = READ_COORD();

	int index = READ_SHORT();
	float size = READ_SHORT();
	float life = READ_SHORT() / 10.0f;
	float brightness = READ_BYTE();
	int rendermode = READ_BYTE();

	if ( !size )
		return 1;

	model_s *pModel = gEngfuncs.hudGetModelByIndex( index );
	if ( !pModel )
		return 1;

	CBaseParticle *pSprite = g_pParticleMan->CreateParticle( origin, Vector( 0, 0, 0 ), pModel, size, brightness, "particle_sprite" );
	if ( !pSprite )
		return 1;

	pSprite->SetRenderFlag( RENDER_FACEPLAYER );
	pSprite->m_iRendermode = rendermode;
	pSprite->m_flDieTime = gEngfuncs.GetClientTime() + life;
	return 1;
}

int CHudParticles::MsgFunc_BeamPts( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	Vector origin, end, color;
	origin.x = READ_COORD();
	origin.y = READ_COORD();
	origin.z = READ_COORD();
	end.x = READ_COORD();
	end.y = READ_COORD();
	end.z = READ_COORD();

	int modelindex = READ_SHORT();
	float life = READ_SHORT() / 10.0f;
	float width = READ_SHORT() / 10.0f;
	float amplitude = READ_SHORT() / 10.0f;
	float brightness = READ_BYTE();
	float speed = READ_SHORT() / 10.0f;
	color.x = READ_BYTE();
	color.y = READ_BYTE();
	color.z = READ_BYTE();

	// The unused beam message consumes all fields but passes fixed dimensions.
	gEngfuncs.pEfxAPI->R_BeamPoints( origin, end, modelindex, 100, 100, 5, 255, speed, 0, 15, color.x, color.y, color.z );
	return 1;
}

int CHudParticles::MsgFunc_PartState( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int index = READ_SHORT();
	int state = READ_BYTE();
	g_ParticleEmitList[index].state = state;
	return 1;
}

int CHudParticles::MsgFunc_Particles( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	int texture = READ_SHORT();
	int count = READ_BYTE();
	float speed = READ_SHORT();
	int noise = READ_BYTE();
	int rendermode = READ_BYTE();
	float gravity = READ_SHORT();
	float scale = READ_SHORT();
	float scaleSpeed = READ_BYTE();
	int brightness = READ_BYTE();
	float fadeSpeed = READ_BYTE();
	float life = READ_SHORT();
	int type = READ_BYTE();
	int flags = READ_BYTE();

	Vector angles;
	angles.x = READ_COORD();
	angles.y = READ_COORD();
	angles.z = READ_COORD();

	Vector avelocity;
	avelocity.x = READ_COORD();
	avelocity.y = READ_COORD();
	avelocity.z = READ_COORD();

	Vector color;
	color.x = READ_BYTE();
	color.y = READ_BYTE();
	color.z = READ_BYTE();

	int state = READ_BYTE();
	float frequency = READ_SHORT() / 10.0f;
	int countRand = READ_BYTE();
	int targetEnt = READ_SHORT();
	int sourceEnt = READ_SHORT();
	int id = READ_SHORT();
	int visEnt = READ_SHORT();
	int iAttachment = READ_BYTE();

	g_ParticleEmitList[id].texture = texture;
	g_ParticleEmitList[id].count = count;
	g_ParticleEmitList[id].speed = speed;
	g_ParticleEmitList[id].noise = noise / 10;
	g_ParticleEmitList[id].rendermode = rendermode;
	g_ParticleEmitList[id].gravity = gravity / 10;
	g_ParticleEmitList[id].scale = scale;
	g_ParticleEmitList[id].scalespeed = scaleSpeed;
	g_ParticleEmitList[id].brightness = brightness;
	g_ParticleEmitList[id].fadespeed = fadeSpeed;
	g_ParticleEmitList[id].life = life / 10;
	g_ParticleEmitList[id].type = type;
	g_ParticleEmitList[id].flags = flags;
	g_ParticleEmitList[id].angles = angles;
	g_ParticleEmitList[id].avelocity = avelocity;
	g_ParticleEmitList[id].color = color;
	g_ParticleEmitList[id].state = state;
	g_ParticleEmitList[id].frequency = frequency;
	g_ParticleEmitList[id].countRand = countRand;
	g_ParticleEmitList[id].targetEnt = targetEnt;
	g_ParticleEmitList[id].sourceEnt = sourceEnt;
	g_ParticleEmitList[id].visEnt = visEnt;
	g_ParticleEmitList[id].iAttachment = iAttachment;
	// The original always activates the emitter after reading its initial state.
	g_ParticleEmitList[id].state = 1;
	return 1;
}

int CHudParticles::Draw( float flTime )
{
	for ( std::map<int, ParticleEmitter>::iterator it = g_ParticleEmitList.begin(); it != g_ParticleEmitList.end(); ++it )
	{
		if ( !it->second.state )
			continue;
		if ( it->second.m_flNextEmitTime > flTime )
			continue;

		if ( it->second.visEnt && !IsInLocalVisSet( it->second.visEnt ) )
			continue;

		it->second.m_flNextEmitTime = flTime + it->second.frequency;
		if ( it->second.frequency < 0.01f )
			it->second.state = 0;

		Vector origin;
		Vector direction;
		cl_entity_t *pSrcEnt = gEngfuncs.GetEntityByIndex( it->second.sourceEnt );
		cl_entity_t *pDstEnt = NULL;
		if ( it->second.targetEnt )
		{
			pDstEnt = gEngfuncs.GetEntityByIndex( it->second.targetEnt );
			if ( it->second.targetEnt == 1 )
				pDstEnt = gEngfuncs.GetLocalPlayer();
		}
		if ( it->second.sourceEnt == 1 )
			pSrcEnt = gEngfuncs.GetLocalPlayer();

		if ( !pSrcEnt )
			continue;

		origin = pSrcEnt->curstate.origin;
		if ( it->second.iAttachment )
			origin = pSrcEnt->attachment[it->second.iAttachment - 1];

		if ( !pDstEnt )
			AngleVectors( it->second.angles, direction, NULL, NULL );
		else
			direction = (pDstEnt->curstate.origin - origin).Normalize();

		CreateParticles( origin, direction, it->second.count + gEngfuncs.pfnRandomLong( -it->second.countRand, it->second.countRand ),
			it->second.speed, it->second.noise, it->second.rendermode, it->second.gravity, it->second.scale,
			it->second.scalespeed, it->second.brightness, it->second.fadespeed, it->second.life, it->second.type,
			it->second.texture, it->second.flags, it->second.angles, it->second.avelocity, it->second.color );
	}
	return 0;
}

bool IsInLocalVisSet( const int iIndex )
{
	cl_entity_t *pPlayer = gEngfuncs.GetLocalPlayer();
	cl_entity_t *pEntity = gEngfuncs.GetEntityByIndex( iIndex );
	if ( !pEntity )
		return false;

	if ( pEntity->curstate.messagenum >= pPlayer->curstate.messagenum )
		return true;
	return false;
}
