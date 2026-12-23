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
#include "z_weather.h"
#include "materials/z_materials.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

extern engine_studio_api_t IEngineStudio;
extern Vector g_vPlayerVelocity, v_origin, v_angles;
void VectorAngles( const float *forward, float *angles );

CEnvironment g_Environment;
cvar_t *cl_weather;

#define WEATHER_RAIN 1
#define WEATHER_SNOW 2

float VecToYaw( Vector vDir )
{
	float flIdealYaw;
	if ( vDir[1] == 0 && vDir[0] == 0 )
		flIdealYaw = 0;
	else
	{
		flIdealYaw = (int)(atan2( vDir[1], vDir[0] ) * 180 / 3.1415);
		if ( flIdealYaw < 0 )
			flIdealYaw += 360;
	}

	return flIdealYaw;
}

float AngleMod( float a )
{
	if ( a < 0 )
		a += 360 * (1 + (int)(a / 360));
	else if ( a >= 360 )
		a -= 360 * (int)(a / 360);

	return a;
}

void CEnvironment::Initialize( void )
{
	SetWeatherType( 0 );
	m_vWeatherOrigin = Vector( 0, 0, 0 );
	m_flWeatherTime = 0;
	m_bGrassActive = false;
	m_bPlaceInitialGrass = true;
	m_vGrassOrigin = Vector( 0, 0, 0 );
	m_flGrassTime = 0;
	m_grassCount = 0;
	SetWindDirectionConstraints( -80, -80, 80, 80 );
	SetWindChangeTimeConstraints( 15, 30 );
	m_flWeatherValue = cl_weather->value;

	SetupGrass();

	SetWindSpeed( Vector( gEngfuncs.pfnRandomFloat( m_fWindDirectionMinX, m_fWindDirectionMaxX ),
		gEngfuncs.pfnRandomFloat( m_fWindDirectionMinY, m_fWindDirectionMaxY ), 0.0f ) );
	m_vDesiredWindDirection = Vector( gEngfuncs.pfnRandomFloat( m_fWindDirectionMinX, m_fWindDirectionMaxX ),
		gEngfuncs.pfnRandomFloat( m_fWindDirectionMinY, m_fWindDirectionMaxY ), 0.0f );
	m_flNextWindChangeTime = gEngfuncs.GetClientTime();

	SetRainSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/rain.spr" ) ) );
	SetSnowSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/snowflake.spr" ) ) );
	SetRippleSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/ripple.spr" ) ) );
	SetSplashSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/wsplash3.spr" ) ) );
}

void CEnvironment::Update( void )
{
	SetWeatherOrigin( gHUD.m_vecOrigin );
	AngleVectors( v_angles, m_cameraForward, NULL, NULL );
	m_cameraForward = m_cameraForward.Normalize();

	if ( cl_weather->value > 3 )
		gEngfuncs.Cvar_SetValue( "cl_weather", 3 );
	m_flWeatherValue = cl_weather->value;
	if ( !IEngineStudio.IsHardware() )
		m_flWeatherValue = 0;

	UpdateWind();

	if ( m_bGrassActive )
		UpdateGrass();

	if ( GetWeatherTime() > gEngfuncs.GetClientTime() )
	{
		m_flOldTime = gEngfuncs.GetClientTime();
		return;
	}

	if ( GetWeatherType() == WEATHER_SNOW )
		UpdateSnow();
	if ( GetWeatherType() == WEATHER_RAIN )
		UpdateRain();

	m_flOldTime = gEngfuncs.GetClientTime();
}

void CEnvironment::SetWindChangeTimeConstraints( float minTime, float maxTime )
{
	m_fWindChangeTimeMin = minTime;
	m_fWindChangeTimeMax = maxTime;
}

void CEnvironment::SetWindDirectionConstraints( float minX, float minY, float maxX, float maxY )
{
	m_fWindDirectionMinX = minX;
	m_fWindDirectionMinY = minY;
	m_fWindDirectionMaxX = maxX;
	m_fWindDirectionMaxY = maxY;
}

void CEnvironment::SetGrassConstraints( const char *spriteName, float fadeDist, float minHeight, float maxHeight, int density )
{
	strncpy( m_szGrassSpriteName, spriteName, sizeof( m_szGrassSpriteName ) );
	m_fGrassFadeDist = fadeDist;
	m_fGrassMinHeight = minHeight;
	m_fGrassMaxHeight = maxHeight;
	m_iGrassDensity = density;

	if ( m_szGrassSpriteName[0] )
		SetGrassSprites( const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( m_szGrassSpriteName ) ) ),
			const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( m_szGrassSpriteName ) ) ) );
	else
		SetGrassSprites( const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/grass_01.spr" ) ) ),
			const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/grass_03.spr" ) ) ) );

	if ( m_fGrassMinHeight > m_fGrassMaxHeight )
		m_fGrassMaxHeight = m_fGrassMinHeight;
}

void CEnvironment::SetupGrass( void )
{
	for ( int j = 0; j < 512; j++ )
	{
		materials_t *pMaterial = g_pMaterialSystem.GetMaterialByIndex( j );
		if ( pMaterial && pMaterial->m_chMaterialType == 'A' )
		{
			m_bGrassActive = true;
			m_bPlaceInitialGrass = true;
			break;
		}
	}
}

void CEnvironment::PlaceGrassSquare( float radius, int quantity )
{
	Vector origin;
	Vector traceNormal;
	pmtrace_t pmtrace;

	for ( int k = 0; k < quantity; k++ )
	{
		origin = GetGrassOrigin();
		origin.x += gEngfuncs.pfnRandomFloat( -radius, radius );
		origin.y += gEngfuncs.pfnRandomFloat( -radius, radius );
		origin.z += 36;

		Vector vEndPos = origin;
		vEndPos.z = -800;
		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( origin, vEndPos, PM_WORLD_ONLY, -1, &pmtrace );

		traceNormal = Vector( 0.0f, gEngfuncs.pfnRandomFloat( 0, 359 ), 0.0f );
		materials_t *pMat = g_pMaterialSystem.GetMaterialByIndex(
			g_pMaterialSystem.GetMaterialIndexAtPos( &pmtrace, pmtrace.endpos, vEndPos ) );

		if ( pMat && pMat->m_chMaterialType == 'A' )
		{
			float scale = gEngfuncs.pfnRandomFloat( m_fGrassMinHeight, m_fGrassMaxHeight );
			CreateGrassPiece( pmtrace.endpos, traceNormal, scale );
		}
	}
}

void CEnvironment::PlaceGrass( float innerRadius, float outerRadius, int quantity, const Vector &oldOrigin )
{
	Vector origin;
	Vector traceNormal;
	pmtrace_t pmtrace;

	for ( int k = 0; k < quantity; k++ )
	{
		float radius = gEngfuncs.pfnRandomFloat( innerRadius, outerRadius );
		float degrees = gEngfuncs.pfnRandomFloat( 0, 359 );
		origin = GetGrassOrigin();
		origin.x += radius * cos( (double)(degrees * (float)M_PI / 180) );
		origin.y += radius * sin( (double)(degrees * (float)M_PI / 180) );
		origin.z += 36;

		if ( !m_bPlaceInitialGrass && (oldOrigin - origin).Length() < m_fGrassFadeDist + 50 )
			continue;

		Vector vEndPos = origin;
		vEndPos.z = -800;
		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( origin, vEndPos, PM_WORLD_ONLY, -1, &pmtrace );
		if ( pmtrace.startsolid || pmtrace.allsolid )
			continue;

		traceNormal = Vector( 0.0f, gEngfuncs.pfnRandomFloat( 0, 359 ), 0.0f );
		materials_t *pMat = g_pMaterialSystem.GetMaterialByIndex(
			g_pMaterialSystem.GetMaterialIndexAtPos( &pmtrace, pmtrace.endpos, vEndPos ) );
		if ( pMat && pMat->m_chMaterialType == 'A' )
		{
			float scale = gEngfuncs.pfnRandomFloat( m_fGrassMinHeight, m_fGrassMaxHeight );
			CreateGrassPiece( pmtrace.endpos, traceNormal, scale );
		}
	}
}

void CEnvironment::UpdateGrass()
{
	if ( m_flGrassTime > gEngfuncs.GetClientTime() )
		return;
	if ( (gEngfuncs.GetLocalPlayer()->origin - GetGrassOrigin()).Length() < 50 )
		return;

	Vector playerOrigin = gEngfuncs.GetLocalPlayer()->origin;
	Vector oldOrigin = GetGrassOrigin();
	SetGrassOrigin( playerOrigin );
	m_flGrassTime = gEngfuncs.GetClientTime() + 0.3f;

	if ( !m_bPlaceInitialGrass )
		PlaceGrass( m_fGrassFadeDist, m_fGrassFadeDist + 50, m_iGrassDensity, oldOrigin );
	else
	{
		int density = m_iGrassDensity * (float)(4 / M_PI);
		PlaceGrassSquare( m_fGrassFadeDist + 50, density );
		float a = m_fGrassFadeDist * 100 + 2500;
		float b = m_fGrassFadeDist * m_fGrassFadeDist;
		m_iGrassDensity = a / b * m_iGrassDensity;
		m_bPlaceInitialGrass = false;
	}
}

void CGrassPiece::Think( float flTime )
{
	Vector vecLOS = (m_vOrigin - v_origin).Normalize();
	float flDot = DotProduct( g_Environment.GetCameraForward(), vecLOS );
	float flLength = Length( m_vOrigin - v_origin );

	if ( flLength > g_Environment.GetGrassFadeDist() + 50 )
		m_flDieTime = flTime;
	else if ( flDot < 0.5 )
		m_flBrightness = 0;
	else
	{
		float startFadeDist = g_Environment.GetGrassFadeDist() - 255;
		if ( flLength > startFadeDist )
		{
			float flFinalBright = 255 - (flLength - startFadeDist);
			m_flBrightness = flFinalBright <= 0 ? 1 : flFinalBright;
		}
		else
			m_flBrightness = 255;
	}

	if ( flTime >= m_flDieTime )
		--g_Environment.m_grassCount;
	CBaseParticle::Think( flTime );
}

void CEnvironment::CreateGrassPiece( float *origin, Vector vNormal, float scale )
{
	if ( !g_pParticleMan )
		return;

	model_s *pSprite = GetGrassSprites();
	if ( !pSprite )
	{
		pSprite = const_cast<model_s *>( gEngfuncs.GetSpritePointer( SPR_Load( "sprites/grass_03.spr" ) ) );
		if ( !pSprite )
			return;
	}

	CGrassPiece *pGrass = CZ_NEW_PARTICLE( CGrassPiece );
	if ( !pGrass )
		return;

	origin[2] += 10;
	pGrass->InitializeSprite( origin, vNormal, pSprite, scale, 1 );
	pGrass->m_flGravity = 0;
	pGrass->m_iRendermode = kRenderTransAlpha;
	pGrass->SetCollisionFlags( TRI_COLLIDEWORLD );
	pGrass->m_iAfterDampFlags = TRI_COLLIDEWORLD;
	pGrass->SetLightFlag( LIGHT_COLOR );
	pGrass->SetCullFlag( CULL_PVS | CULL_FRUSTUM_PLANE );
	pGrass->m_vVelocity = Vector( 0, 0, 0 );
	pGrass->m_vAVelocity = Vector( 0, 0, 0 );
	pGrass->m_vAngles = vNormal;
	pGrass->m_flSize = scale;
	pGrass->m_flFadeSpeed = 0;
	pGrass->m_flDieTime = gEngfuncs.GetClientTime() + 99999;
	pGrass->m_vColor = Vector( 125, 125, 125 );
	pGrass->m_flFadeSpeed = -1;
}

void CEnvironment::UpdateRain( void )
{
	SetWeatherTime( gEngfuncs.GetClientTime() + 0.3 + gEngfuncs.pfnRandomFloat( -0.1, 0.1 ) );

	Vector angles, forward, right, up;
	pmtrace_t pmtrace;
	Vector origin;
	int iWindParticle = 0;
	int j;
	float flVel;

	Vector vDir = g_vPlayerVelocity;
	vDir = vDir.Normalize();
	flVel = g_vPlayerVelocity.Length();

	for ( j = 0; j < 150 * m_flWeatherValue; j++ )
	{
		float f = gEngfuncs.pfnRandomFloat( 0, 400 );
		if ( gEngfuncs.pfnRandomLong( 0, 5 ) <= 2 )
			f = -f;

		origin = GetWeatherOrigin();
		origin.x += f;
		origin.y += gEngfuncs.pfnRandomFloat( -400, 400 );
		origin.z += gEngfuncs.pfnRandomFloat( 100, 300 );
		origin = origin + vDir * flVel;

		Vector vEndPos = origin;
		vEndPos.z = 8000;

		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( origin, vEndPos, PM_WORLD_ONLY, -1, &pmtrace );
		char *pTextureName = (char *)gEngfuncs.pEventAPI->EV_TraceTexture( pmtrace.ent, pmtrace.endpos, vEndPos );

		if ( pTextureName && pTextureName[0] == 's' && pTextureName[1] == 'k' && pTextureName[2] == 'y' )
		{
			CreateRaindrop( origin );

			if ( iWindParticle == 15 )
			{
				Vector vOrigin = origin;
				vOrigin.z = gHUD.m_vecOrigin.z;

				if ( gEngfuncs.pTriAPI->BoxInPVS( vOrigin, vOrigin ) )
				{
					vEndPos.z = 8000;
					gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
					gEngfuncs.pEventAPI->EV_PlayerTrace( vOrigin, vEndPos, PM_WORLD_ONLY, -1, &pmtrace );
					pTextureName = (char *)gEngfuncs.pEventAPI->EV_TraceTexture( pmtrace.ent, pmtrace.endpos, vEndPos );
					if ( pTextureName && pTextureName[0] == 's' && pTextureName[1] == 'k' && pTextureName[2] == 'y' )
					{
						vEndPos.z = -8000;
						gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
						gEngfuncs.pEventAPI->EV_PlayerTrace( vOrigin, vEndPos, PM_WORLD_ONLY, -1, &pmtrace );
						CreateWindParticle( pmtrace.endpos );
					}
				}

				iWindParticle = 0;
			}
			iWindParticle++;
		}
	}
}

void CEnvironment::UpdateWind( void )
{
	float flFrameTime = (gEngfuncs.GetClientTime() - m_flOldTime) * 0.5f;
	if ( m_flNextWindChangeTime <= gEngfuncs.GetClientTime() )
	{
		m_vDesiredWindDirection = Vector( gEngfuncs.pfnRandomFloat( m_fWindDirectionMinX, m_fWindDirectionMaxX ),
		gEngfuncs.pfnRandomFloat( m_fWindDirectionMinY, m_fWindDirectionMaxY ), 0.0f );
		m_flNextWindChangeTime = gEngfuncs.GetClientTime() + gEngfuncs.pfnRandomFloat( m_fWindChangeTimeMin, m_fWindChangeTimeMax );
		m_flDesiredWindSpeed = m_vDesiredWindDirection.Length();
		Vector vDir = m_vDesiredWindDirection.Normalize();
		m_flIdealYaw = VecToYaw( vDir );
	}

	Vector vAngles;
	Vector vNewWind;
	VectorAngles( GetWindSpeed().Normalize(), vAngles );

	float ideal, current, move, speed;
	current = AngleMod( vAngles.y );
	ideal = m_flIdealYaw;

	if ( ideal != current )
	{
		speed = flFrameTime * 10;
		move = ideal - current;
		if ( current < ideal )
		{
			if ( move >= 180 )
				move -= 360;
		}
		else
		{
			if ( move <= -180 )
				move += 360;
		}

		if ( move > 0 )
		{
			if ( move > speed )
				move = speed;
		}
		else
		{
			if ( move < -speed )
				move = -speed;
		}

		vAngles.y = AngleMod( current + move );
	}

	gEngfuncs.pfnAngleVectors( vAngles, vNewWind, NULL, NULL );
	vNewWind = vNewWind * m_flDesiredWindSpeed;
	SetWindSpeed( vNewWind );
}

void CEnvironment::UpdateSnow( void )
{
	SetWeatherTime( gEngfuncs.GetClientTime() + 0.7 );

	pmtrace_t pmtrace;
	Vector origin, vDir;
	cl_entity_t *pPlayer = gEngfuncs.GetLocalPlayer();
	float flVel;

	vDir = g_vPlayerVelocity;
	vDir = vDir.Normalize();
	flVel = g_vPlayerVelocity.Length();

	for ( int j = 0; j < 150 * m_flWeatherValue; j++ )
	{
		float f = gEngfuncs.pfnRandomFloat( 0, 300 );
		if ( gEngfuncs.pfnRandomLong( 0, 5 ) <= 2 )
			f = -f;

		origin = GetWeatherOrigin();
		origin.x += f;
		origin.y += gEngfuncs.pfnRandomFloat( -300, 300 );
		origin.z += gEngfuncs.pfnRandomFloat( 100, 300 );
		origin = origin + vDir * flVel;

		Vector vEndPos = origin;
		vEndPos.z = 8000;

		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( origin, vEndPos, PM_WORLD_ONLY, -1, &pmtrace );
		char *pTextureName = (char *)gEngfuncs.pEventAPI->EV_TraceTexture( pmtrace.ent, pmtrace.endpos, vEndPos );

		if ( pTextureName && pTextureName[0] == 's' && pTextureName[1] == 'k' && pTextureName[2] == 'y' )
			CreateSnowFlake( origin );
	}
}

int WaterEntryPoint( pmtrace_t *pTrace, float *vecSrc, float *vecResult )
{
	Vector result;
	int endlevel, midlevel, startlevel;
	endlevel = gEngfuncs.PM_PointContents( pTrace->endpos, NULL );
	startlevel = gEngfuncs.PM_PointContents( vecSrc, NULL );

	if ( startlevel == endlevel )
		return 0;

	Vector a, b, c;
	Vector vecDir;
	float fTolerance = 4;
	VectorCopy( vecSrc, a );
	VectorCopy( pTrace->endpos, b );
	VectorSubtract( b, a, vecDir );

	while ( Length( vecDir ) > fTolerance )
	{
		VectorScale( vecDir, 0.5f, vecDir );
		VectorAdd( a, vecDir, c );
		startlevel = gEngfuncs.PM_PointContents( a, NULL );
		midlevel = gEngfuncs.PM_PointContents( c, NULL );

		if ( startlevel == midlevel )
		{
			VectorCopy( c, a );
		}
		else
		{
			VectorCopy( c, b );
		}

		VectorSubtract( b, a, vecDir );
	}

	VectorCopy( a, vecResult );
	return 1;
}

void CRainDrop::Touch( Vector pos, Vector normal, int index )
{
	if ( m_bTouched )
		return;
	m_bTouched = true;

	Vector start, end, pt;
	VectorCopy( m_vOrigin, start );
	VectorCopy( m_vOrigin, end );
	start.z += 32;
	end.z -= 16;

	pmtrace_t tr;
	gEngfuncs.pEventAPI->EV_PlayerTrace( start, end, PM_WORLD_ONLY, -1, &tr );
	Vector vRippleAngles;
	Vector vNormal = normal;
	vNormal.z = -vNormal.z;
	VectorAngles( vNormal, vRippleAngles );

	if ( WaterEntryPoint( &tr, start, pt ) )
	{
		CBaseParticle *pParticle = CZ_NEW_PARTICLE( CBaseParticle );
		if ( pParticle )
		{
			pParticle->InitializeSprite( pt, vRippleAngles, g_Environment.GetRippleSprite(), 15, 110 );
			pParticle->m_iRendermode = kRenderTransAdd;
			pParticle->SetLightFlag( LIGHT_INTENSITY );
			pParticle->SetCullFlag( CULL_PVS | CULL_FRUSTUM_SPHERE );
			pParticle->m_flFadeSpeed = 2;
			pParticle->m_flScaleSpeed = 1;
			pParticle->m_vColor = Vector( 255, 255, 255 );
			pParticle->m_flDieTime = gEngfuncs.GetClientTime() + 2;
		}
	}

	// The splash is independent of water entry and ripple allocation.
	{
		float fTime = gEngfuncs.GetClientTime();

		CBaseParticle *pParticleSplash = CZ_NEW_PARTICLE( CBaseParticle );
		if ( !pParticleSplash )
			return;

		pParticleSplash->InitializeSprite( m_vOrigin + normal * 5, Vector( 90, 0, 0 ), g_Environment.GetSplashSprite(), gEngfuncs.pfnRandomLong( 20, 25 ), 125 );
		pParticleSplash->m_iRendermode = kRenderTransAdd;
		pParticleSplash->SetLightFlag( LIGHT_INTENSITY );
		pParticleSplash->SetCullFlag( CULL_PVS | CULL_FRUSTUM_SPHERE );
		pParticleSplash->m_flMass = 1;
		pParticleSplash->m_flGravity = 0.1f;
		pParticleSplash->m_vColor = Vector( 255, 255, 255 );
		pParticleSplash->m_iNumFrames = g_Environment.GetSplashSprite()->numframes - 1;
		pParticleSplash->m_iFramerate = gEngfuncs.pfnRandomLong( 30, 45 );
		pParticleSplash->m_flDieTime = fTime + 0.3;
		pParticleSplash->SetCollisionFlags( TRI_ANIMATEDIE );
		pParticleSplash->SetRenderFlag( RENDER_FACEPLAYER );
	}
}

void CRainDrop::Think( float time )
{
	Vector right, forward, up;
	Vector vViewAngles;
	gEngfuncs.GetViewAngles( vViewAngles );
	AngleVectors( vViewAngles, forward, right, up );
	m_vAngles.y = vViewAngles.y;
	float dotLength = DotProduct( m_vVelocity, right );
	m_vAngles.z = atan( dotLength / m_vVelocity.z ) * (180.0 / 3.1415);

	if ( m_flBrightness < 155 )
		m_flBrightness += 6.5f;

	CBaseParticle::Think( time );
}

void CEnvironment::CreateRaindrop( float *origin )
{
	if ( !g_Environment.GetRainSprite() )
		return;

	CRainDrop *pParticle = CZ_NEW_PARTICLE( CRainDrop );
	if ( !pParticle )
		return;

	float flTime = gEngfuncs.GetClientTime();
	pParticle->InitializeSprite( origin, Vector( 0, 0, 0 ), g_Environment.GetRainSprite(), 2, 1 );
	pParticle->m_flDieTime = flTime + 1;
	pParticle->m_flStretchY = 40;
	strcpy( pParticle->m_szClassname, "particle_rain" );

	pParticle->m_vVelocity.x = GetWindSpeed().x;
	pParticle->m_vVelocity.y = GetWindSpeed().y;
	pParticle->m_vVelocity.z = gEngfuncs.pfnRandomFloat( -500, -800 );
	pParticle->m_flGravity = 0;
	pParticle->SetLightFlag( LIGHT_NONE );
	pParticle->SetCullFlag( CULL_PVS | CULL_FRUSTUM_PLANE );
	pParticle->SetCollisionFlags( TRI_COLLIDEWORLD | TRI_COLLIDEKILL | TRI_WATERTRACE );
	pParticle->m_iRendermode = kRenderTransAlpha;
	pParticle->m_vColor = Vector( 255, 255, 255 );
	pParticle->m_bTouched = false;
}

void CSnowFlake::Think( float time )
{
	float flFrametime = time - g_Environment.GetOldTime();

	if ( m_flBrightness < 130 && !m_bTouched )
		m_flBrightness += 4.5f;

	CBaseParticle::Fade( time );
	CBaseParticle::Spin( time );

	if ( m_flSpiralTime <= gEngfuncs.GetClientTime() )
	{
		m_flSpiralTime = gEngfuncs.GetClientTime() + gEngfuncs.pfnRandomLong( 2, 4 );
		m_bSpiral = !m_bSpiral;
	}

	if ( m_bSpiral && !m_bTouched )
	{
		float fastFreq = 5;

		m_vOrigin.x += m_vVelocity.x * flFrametime + 2 * sin( time * fastFreq + (int)this ) * 0.3;
		m_vOrigin.y += m_vVelocity.y * flFrametime;
		m_vOrigin.z += m_vVelocity.z * flFrametime;
	}
	else
		CBaseParticle::CalculateVelocity( time );

	CBaseParticle::CheckCollision( time );
}

void CSnowFlake::Touch( Vector pos, Vector normal, int index )
{
	if ( m_bTouched )
		return;

	m_bTouched = true;
	m_flOriginalBrightness = m_flBrightness;
	m_vVelocity = Vector( 0, 0, 0 );
	m_iRendermode = kRenderTransAdd;
	SetRenderFlag( RENDER_FACEPLAYER );
	m_flFadeSpeed = 0;
	m_flScaleSpeed = 0;
	m_flDampingTime = 0;
	m_iFrame = 0;
	m_flMass = 1;
	m_flGravity = 0;
	m_vColor = Vector( 128, 128, 128 );

	m_flDieTime = gEngfuncs.GetClientTime() + 0.5f;
	m_flTimeCreated = gEngfuncs.GetClientTime();
}

void CEnvironment::CreateSnowFlake( float *origin )
{
	if ( !g_Environment.GetSnowSprite() )
		return;

	CSnowFlake *pParticle = CZ_NEW_PARTICLE( CSnowFlake );
	if ( !pParticle )
		return;

	pParticle->InitializeSprite( origin, Vector( 0, 0, 0 ), g_Environment.GetSnowSprite(), gEngfuncs.pfnRandomFloat( 2, 2.5f ), 1 );
	pParticle->m_iNumFrames = g_Environment.GetSnowSprite()->numframes;
	strcpy( pParticle->m_szClassname, "snow_particle" );
	pParticle->m_vVelocity.x = GetWindSpeed().x * 0.5f;
	pParticle->m_vVelocity.y = GetWindSpeed().y * 0.5f;
	pParticle->m_vVelocity.z = -100;
	pParticle->SetCollisionFlags( TRI_COLLIDEWORLD );

	float r = gEngfuncs.pfnRandomFloat( 0, 1 );
	if ( r < 0.1 )
	{
		pParticle->m_vVelocity.x *= 0.5f;
		pParticle->m_vVelocity.y *= 0.5f;
	}
	else if ( r < 0.2 )
		pParticle->m_vVelocity.z = -65;
	else if ( r < 0.3 )
		pParticle->m_vVelocity.z = -75;

	pParticle->m_iRendermode = kRenderTransAdd;
	pParticle->SetLightFlag( LIGHT_NONE );
	pParticle->SetCullFlag( CULL_PVS | CULL_FRUSTUM_SPHERE );
	pParticle->SetRenderFlag( RENDER_FACEPLAYER );
	pParticle->m_flScaleSpeed = 0;
	pParticle->m_flDampingTime = 0;
	pParticle->m_iFrame = 0;
	pParticle->m_flMass = 1;
	pParticle->m_flGravity = 0;
	pParticle->m_flBounceFactor = 0;
	pParticle->m_vColor = Vector( 128, 128, 128 );
	pParticle->m_flDieTime = gEngfuncs.GetClientTime() + 3;
	pParticle->m_bTouched = false;
	pParticle->m_bSpiral = gEngfuncs.pfnRandomLong( 0, 1 ) != 0;
	pParticle->m_flSpiralTime = gEngfuncs.GetClientTime() + gEngfuncs.pfnRandomLong( 2, 4 );
}

void CPartWind::Touch( Vector pos, Vector normal, int index )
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

void CPartWind::Think( float flTime )
{
	float flFrametime = flTime - g_Environment.GetOldTime();
	if ( m_flDieTime - flTime > 3 )
	{
		if ( m_flBrightness < 100 )
			m_flBrightness += (flTime - m_flTimeCreated) * 5 + 3;
	}
	else
	{
		if ( m_flBrightness > 0 )
			m_flBrightness -= (flTime - m_flTimeCreated) * 0.4;
		if ( m_flBrightness < 0 )
		{
			m_flBrightness = 0;
			m_flDieTime = gEngfuncs.GetClientTime();
		}
	}

	CBaseParticle::Think( flTime );
}

void CEnvironment::CreateWindParticle( float *origin )
{
	model_t *pSprite = (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/gas_puff_01.spr" ) );
	if ( !pSprite )
		return;

	CPartWind *pParticle = CZ_NEW_PARTICLE( CPartWind );
	if ( !pParticle )
		return;

	origin[2] += 10;
	pParticle->InitializeSprite( origin, Vector( 0, 0, 0 ), pSprite, gEngfuncs.pfnRandomFloat( 50, 75 ), 1 );
	pParticle->m_iNumFrames = pSprite->numframes;
	strcpy( pParticle->m_szClassname, "wind_particle" );
	pParticle->m_iFrame = gEngfuncs.pfnRandomLong( pParticle->m_iNumFrames / 2, pParticle->m_iNumFrames );
	pParticle->m_vVelocity.x = GetWindSpeed().x / gEngfuncs.pfnRandomFloat( 1, 2 );
	pParticle->m_vVelocity.y = GetWindSpeed().y / gEngfuncs.pfnRandomFloat( 1, 2 );
	pParticle->m_flGravity = 0;
	pParticle->SetCollisionFlags( TRI_COLLIDEWORLD );

	float r = gEngfuncs.pfnRandomFloat( 0, 1 );
	if ( r < 0.1 )
	{
		pParticle->m_vVelocity.x *= 0.5f;
		pParticle->m_vVelocity.y *= 0.5f;
	}

	pParticle->m_iRendermode = kRenderTransAlpha;
	pParticle->SetCollisionFlags( TRI_COLLIDEWORLD );
	pParticle->SetLightFlag( LIGHT_NONE );
	pParticle->SetCullFlag( CULL_PVS | CULL_FRUSTUM_SPHERE );
	pParticle->SetRenderFlag( RENDER_FACEPLAYER_ROTATEZ );
	pParticle->m_vAVelocity.z = gEngfuncs.pfnRandomFloat( -1, 1 );
	pParticle->m_flScaleSpeed = 0.4f;
	pParticle->m_flDampingTime = 0;
	pParticle->m_iFrame = 0;
	pParticle->m_flMass = 1;
	pParticle->m_flBounceFactor = 0;
	pParticle->m_vColor = Vector( 128, 128, 128 );
	pParticle->m_flFadeSpeed = -1;
	pParticle->m_flDieTime = gEngfuncs.GetClientTime() + 6;
}

int CHudHealth::MsgFunc_ReceiveW( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	g_Environment.SetWeatherType( READ_BYTE() );
	return 1;
}

int CHudHealth::MsgFunc_WindInfo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	float windDirectionMinX = READ_COORD();
	float windDirectionMaxX = READ_COORD();
	float windDirectionMinY = READ_COORD();
	float windDirectionMaxY = READ_COORD();
	float windChangeTimeMin = READ_COORD();
	float windChangeTimeMax = READ_COORD();

	g_Environment.SetWindDirectionConstraints( windDirectionMinX, windDirectionMinY, windDirectionMaxX, windDirectionMaxY );
	g_Environment.SetWindChangeTimeConstraints( windChangeTimeMin, windChangeTimeMax );
	return 1;
}

int CHudHealth::MsgFunc_GrassInfo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const char *spriteName = READ_STRING();
	float grassFadeDist = READ_COORD();
	float grassMin = READ_COORD();
	float grassMax = READ_COORD();
	int grassDensity = READ_LONG();

	g_Environment.SetGrassConstraints( spriteName, grassFadeDist, grassMin, grassMax, grassDensity );
	return 1;
}
