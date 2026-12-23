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

#include "ev_hldm.h"

void VectorAngles( const float *forward, float *angles );

void CTriangleCustomGib::Think( float flTime )
{
	CBaseParticle::Think( flTime );

	if ( m_flActivateTime && flTime > m_flActivateTime )
	{
		m_vVelocity = m_vVelocity * m_flDampingVelocity;
		m_flGravity = m_flAfterDampGrav;
		SetCollisionFlags( m_iAfterDampFlags );
		m_flActivateTime = 0;
	}
}

void CTriangleCustomGib::Touch( Vector pos, Vector normal, int index )
{
	if ( !GetCollisionFlags() )
	{
		if ( normal.z > 0.5 )
		{
			m_vAVelocity = Vector( 0, 0, 0 );
			m_vVelocity = Vector( 0, 0, 0 );
			m_flGravity = 0;
			m_flDieTime = gEngfuncs.GetClientTime() + 20;
		}
		else
			m_flFadeSpeed = 6;
	}
}

void CreateCustomGib( Vector origin, Vector vNormal, const char *szSpriteName, float flVelMod, materials_t *pGib )
{
	if ( !pGib )
		return;

	model_s *pSprite;
	if ( !szSpriteName[0] )
	{
		char szSprite[64];
		sprintf( szSprite, "%s%d.spr", pGib->m_szTextName, gEngfuncs.pfnRandomLong( 1, pGib->m_iDebriSpriteNum ) );
		pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( szSprite ) ) );

		if ( !pSprite )
		{
			gEngfuncs.Con_DPrintf( "Couldn't load Sprite: %s\n", szSpriteName );
			return;
		}
	}
	else
	{
		pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( szSpriteName ) ) );

		if ( !pSprite )
		{
			gEngfuncs.Con_DPrintf( "Couldn't load Sprite: %s\n", szSpriteName );
			return;
		}
	}

	Vector angles, forward, right, up, velocity;
	VectorAngles( vNormal, angles );
	AngleVectors( angles, forward, right, up );

	float scale = gEngfuncs.pfnRandomFloat( 0.5, 5 );
	float flSpeed = gEngfuncs.pfnRandomFloat( 50, 200 ) * flVelMod * pGib->m_flVelMod;
	float flDampMod = 1;
	if ( pGib->m_chMaterialType == 'X' )
		flDampMod = vNormal.z > 0 ? 5 : 1.5;
	velocity = forward * gEngfuncs.pfnRandomFloat( flSpeed * 0.5, flSpeed ) * flDampMod
		+ right * gEngfuncs.pfnRandomFloat( -flSpeed, flSpeed )
		+ up * gEngfuncs.pfnRandomFloat( -flSpeed, flSpeed );
	velocity.z = gEngfuncs.pfnRandomFloat( -flSpeed / 5, flSpeed * 1.25 );

	CTriangleCustomGib *pCustom = CZ_NEW_PARTICLE( CTriangleCustomGib );
	if ( !pCustom )
		return;

	pCustom->InitializeSprite( origin, Vector( 0, 0, 1 ), pSprite, scale, 255 );

	Vector avelocity( gEngfuncs.pfnRandomFloat( -5, 5 ), gEngfuncs.pfnRandomFloat( -5, 5 ), gEngfuncs.pfnRandomFloat( -5, 5 ) );
	pCustom->m_flGravity = pGib->m_flGravity;
	pCustom->m_flDampingVelocity = pGib->m_flDampingVelocity;
	pCustom->m_flAfterDampGrav = pGib->m_flAfterDampGravity;
	pCustom->m_iRendermode = pGib->m_iRendermode;
	pCustom->SetCollisionFlags( pGib->m_iCollisionFlags );
	pCustom->SetLightFlag( LIGHT_INTENSITY );
	pCustom->SetCullFlag( CULL_FRUSTUM_SPHERE | CULL_PVS );
	pCustom->m_iAfterDampFlags = pGib->m_iAfterDampFlags;
	pCustom->m_flBrightness = pGib->m_flBrightness;
	pCustom->m_vVelocity = velocity;
	pCustom->m_vAVelocity = avelocity;
	pCustom->m_vColor = pGib->m_vColor;
	pCustom->m_iFrame = pGib->m_iFrame;
	pCustom->m_flDieTime = gEngfuncs.GetClientTime() + pGib->m_flLife;
	pCustom->m_flFadeSpeed = pGib->m_flFadeSpeed;
	if ( pGib->m_flDampingTime )
		pCustom->m_flActivateTime = gEngfuncs.GetClientTime() + pGib->m_flDampingTime;
	if ( !pGib->m_flSize )
		pCustom->m_flSize = scale;
	else
		pCustom->m_flSize = pGib->m_flSize;
}
