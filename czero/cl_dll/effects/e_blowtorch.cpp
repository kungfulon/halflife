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

#include "dlight.h"

extern Vector g_vBlowTorchAttachment;
extern int blowTorchFiring;

void CreatePilotFlame( Vector origin );
void CreateBlowTorchGlow();

void SetBlowTorchAttachment( cl_entity_t *pEntity )
{
	if ( blowTorchFiring > 0 && gEngfuncs.GetViewModel() == pEntity )
		g_vBlowTorchAttachment = pEntity->attachment[0];
}

void UpdateBlowTorchEffect()
{
	static float flOldTime;
	float flFrametime = gEngfuncs.GetClientTime() - flOldTime;

	if ( gEngfuncs.GetClientTime() == flOldTime )
		return;

	if ( blowTorchFiring <= 0 )
		return;

	CreateBlowTorchGlow();

	dlight_t *dl = gEngfuncs.pEfxAPI->CL_AllocDlight( 0 );
	VectorCopy( g_vBlowTorchAttachment, dl->origin );
	if ( blowTorchFiring == 2 )
	{
		dl->radius = 75;
		dl->decay = 300;
		dl->color.r = 255;
		dl->color.g = 190;
		dl->color.b = 40;
	}
	else
	{
		dl->radius = 50;
		dl->decay = 25;
		dl->color.r = 225;
		dl->color.g = 190;
		dl->color.b = 40;
	}
	dl->die = gEngfuncs.GetClientTime() + flFrametime * 2;
	// Both original branches issue a separate call at the same attachment.
	if ( blowTorchFiring == 2 )
		CreatePilotFlame( g_vBlowTorchAttachment );
	else
		CreatePilotFlame( g_vBlowTorchAttachment );
	flOldTime = gEngfuncs.GetClientTime();
}

void CPartBlowTorchPilot::Think( float flTime )
{
	Vector forward, right, up;
	AngleVectors( gHUD.m_vecAngles, forward, right, up );

	if ( blowTorchFiring == 2 )
		m_vOrigin = forward * m_flForward - right * gEngfuncs.pfnRandomFloat( -0.08, 0.08 )
			- up * gEngfuncs.pfnRandomFloat( -0.065, 0.065 ) + g_vBlowTorchAttachment;
	else
		m_vOrigin = forward * m_flForward / 1.5 - right * gEngfuncs.pfnRandomFloat( -0.05, 0.05 )
			+ up * gEngfuncs.pfnRandomFloat( -0.05, 0.05 ) + g_vBlowTorchAttachment;

	m_flForward += 0.8;
	CBaseParticle::Think( flTime );
	if ( !blowTorchFiring )
		m_flDieTime = flTime;
}

void CreatePilotFlame( Vector origin )
{
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/flare1.spr" ) ) );
	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: sprites/adrian/flare1.spr\n" );
		return;
	}

	CPartBlowTorchPilot *pPilot = CZ_NEW_PARTICLE( CPartBlowTorchPilot );
	if ( !pPilot )
		return;

	float flScale = 1;
	if ( blowTorchFiring == 2 )
		flScale = 1.1;
	pPilot->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, flScale, 255 );
	pPilot->m_flGravity = -0.2;
	pPilot->m_iRendermode = kRenderTransAdd;
	pPilot->m_flFadeSpeed = 0;
	pPilot->SetLightFlag( LIGHT_NONE );
	pPilot->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
	pPilot->m_flScaleSpeed = -0.4;
	pPilot->m_vColor = Vector( 150, 150, 255 );
	pPilot->m_flDieTime = gEngfuncs.GetClientTime() + 0.06f;

	if ( blowTorchFiring == 2 )
	{
		pPilot->m_flScaleSpeed = -0.1;
		pPilot->m_flDieTime = gEngfuncs.GetClientTime() + 0.12f;
		pPilot->m_vColor = Vector( 255, 175, 175 );
	}
	pPilot->m_flForward = 0;
}

void CPartBlowTorchGlow::Think( float flTime )
{
	m_vOrigin = g_vBlowTorchAttachment;
	CBaseParticle::Think( flTime );
}

void CreateBlowTorchGlow()
{
	model_s *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/flare1.spr" ) ) );
	if ( !pSprite )
	{
		gEngfuncs.Con_DPrintf( "Couldn't load Sprite: sprites/adrian/flare1.spr\n" );
		return;
	}

	CPartBlowTorchGlow *pPilot = CZ_NEW_PARTICLE( CPartBlowTorchGlow );
	if ( !pPilot )
		return;

	float flScale = gEngfuncs.pfnRandomFloat( 4, 5 );
	if ( blowTorchFiring == 2 )
		flScale = gEngfuncs.pfnRandomFloat( 11, 12 );
	pPilot->InitializeSprite( g_vBlowTorchAttachment, Vector( 0, 0, 1 ), pSprite, flScale, 225 );
	pPilot->m_flGravity = -0.2;
	pPilot->m_iRendermode = kRenderTransAdd;
	pPilot->m_flFadeSpeed = 0;
	pPilot->SetLightFlag( LIGHT_NONE );
	pPilot->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
	pPilot->m_flMass = gEngfuncs.pfnRandomFloat( 2, 3 );
	pPilot->m_flScaleSpeed = 0.05;
	pPilot->m_flDieTime = gEngfuncs.GetClientTime() + 0.08f;
	pPilot->m_vColor = Vector( 25, 15, 15 );
}
