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

void VectorAngles( const float *forward, float *angles );

GlassHandle g_GlassPanes[40];
extern int count;

void CreateTriangle( Vector pos, Vector normal, float width, float height, int index )
{
	int scale = 10;
	float time = gEngfuncs.GetClientTime();
	Vector forward, right, up, origin;
	Vector rgflVecOut;
	VectorAngles( normal, rgflVecOut );
	Vector angles = rgflVecOut;
	AngleVectors( angles, forward, right, up );

	int x = 0, y = 0;
	int x2 = gEngfuncs.pfnRandomLong( 0, width );
	int y2 = gEngfuncs.pfnRandomLong( 0, height );
	g_GlassPanes[index].ClearAll();

	// The event supplies a pane index and dimensions that must fit the 40 by 40 grid.
	for ( int i = 0; i < height; i += scale )
	{
		for ( int j = 0; j < width; j += scale )
		{
			origin = pos + up * i + right * j;
			float nextTime = 0;
			model_t *pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/glass_01.spr" ) ) );
			CTriGlass *pEffect = CZ_NEW_PARTICLE( CTriGlass );
			if ( !pEffect )
				return;

			pEffect->InitializeSprite( origin, normal, pSprite, 20, 225 );
			pEffect->m_iRendermode = kRenderTransAdd;
			pEffect->m_flActivatePhysicsTime = nextTime;
			pEffect->m_iXpos = j;
			pEffect->m_iYpos = i;
			pEffect->m_iXDecay = x;
			pEffect->m_iYDecay = y;
			pEffect->m_iGlassWidth = width;
			pEffect->m_iGlassHeight = height;
			pEffect->m_flDieTime = gEngfuncs.GetClientTime() + 3;
			pEffect->m_vColor = Vector( 255, 255, 255 );
			pEffect->m_vAngles = angles;
			pEffect->m_vAngles.z = gEngfuncs.pfnRandomFloat( 0, 360 );
			pEffect->m_flGravity = 0;
			pEffect->m_iFrame = gEngfuncs.pfnRandomLong( 0, 2 );
			pEffect->SetCollisionFlags( TRI_COLLIDEWORLD );
			pEffect->m_flFadeSpeed = 0;
			pEffect->m_vVelocity = Vector( 0, 0, 0 );
			pEffect->m_flBounceFactor = 0.2;
			pEffect->SetLightFlag( LIGHT_INTENSITY );
			pEffect->SetCullFlag( CULL_PVS | CULL_FRUSTUM_PLANE );
			pEffect->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
			pEffect->m_iUser1 = 0;
			pEffect->m_iUser2 = 0;
			g_GlassPanes[index].particles[j / scale][i / scale] = pEffect;
		}
	}
}

void CTriGlass::Think( float flTime )
{
	CBaseParticle::Think( flTime );

	if ( m_flActivatePhysicsTime && flTime > m_flActivatePhysicsTime )
	{
		Vector forward, right, up;
		Vector rgflVecOut;
		VectorAngles( m_vAngles, rgflVecOut );
		AngleVectors( m_vAngles, forward, right, up );
		m_vVelocity = forward * gEngfuncs.pfnRandomFloat( -50, 50 );
		SetCollisionFlags( TRI_COLLIDEWORLD );
		m_flActivatePhysicsTime = 0;
		m_flGravity = gEngfuncs.pfnRandomFloat( 0.8, 0.85 );
		m_flDieTime = gEngfuncs.GetClientTime() + gEngfuncs.pfnRandomFloat( 3, 6 );
		m_flSize = gEngfuncs.pfnRandomFloat( m_flSize * 0.25, m_flSize );
		m_vAVelocity = Vector( gEngfuncs.pfnRandomFloat( -1.5, 1.5 ),
			gEngfuncs.pfnRandomFloat( -1.5, 1.5 ), gEngfuncs.pfnRandomFloat( -1.5, 1.5 ) );
	}
}

void CTriGlass::Touch( Vector pos, Vector normal, int z )
{
	if ( m_iUser1 != 1 )
	{
		m_iUser1 = 1;
		m_flDieTime = gEngfuncs.GetClientTime() + gEngfuncs.pfnRandomFloat( 0.1, 0.5 );
	}
}

void DecayGlass( float xDecay, float yDecay, int size, int index, float xDecay2, float yDecay2, Vector vDir )
{
	int scale = 10;
	float time = gEngfuncs.GetClientTime();

	for ( int i = 0; i < 40; i++ )
	{
		for ( int j = 0; j < 40; j++ )
		{
			if ( !g_GlassPanes[index].particles[j][i] )
				break;
			float nextTime = (20 - i) / 100.0f;
			float distance = sqrtf( (j * scale - xDecay) * (j * scale - xDecay)
				+ (i * scale - yDecay) * (i * scale - yDecay) );

			if ( distance < size )
			{
				float distance2 = sqrtf( (j * scale - xDecay2) * (j * scale - xDecay2)
					+ (i * scale - yDecay2) * (i * scale - yDecay2) );
				g_GlassPanes[index].particles[j][i]->m_vVelocity = vDir * -gEngfuncs.pfnRandomFloat( 150, 250 );
				g_GlassPanes[index].particles[j][i]->m_flGravity = 0.3;
				g_GlassPanes[index].particles[j][i]->m_flSize = gEngfuncs.pfnRandomFloat( 5, 10 );
			}
			else
				g_GlassPanes[index].particles[j][i]->m_flActivatePhysicsTime = time + nextTime;
		}
	}
}
