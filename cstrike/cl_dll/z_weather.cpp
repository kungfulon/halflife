#include <math.h>
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "event_api.h"
#include "triangleapi.h"
#include "pm_defs.h"
#include "pmtrace.h"
#include "r_studioint.h"
#include "parsemsg.h"
#include "tri.h"
#include "z_weather.h"

extern "C"
{
#include "pm_shared.h"
	int PM_IsThereGrassTexture( void );
}

extern engine_studio_api_t IEngineStudio;

CEnvironment g_Environment;
extern Vector g_vPlayerVelocity;

#define CHAR_TEX_GRASS 'X'
#define WEATHER_RAIN 1
#define WEATHER_SNOW 2

cvar_t *cl_weather;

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
	m_vGrassOrigin = Vector( 0, 0, 0 );
	m_bGrassActive = false;

	SetupGrass();

	SetWindSpeed( Vector( gEngfuncs.pfnRandomFloat( -80, 80 ), gEngfuncs.pfnRandomFloat( -80, 80 ), 0.0f ) );
	m_vDesiredWindDirection = Vector( gEngfuncs.pfnRandomFloat( -80, 80 ), gEngfuncs.pfnRandomFloat( -80, 80 ), 0.0f );
	m_flNextWindChangeTime = gEngfuncs.GetClientTime();

	SetRainSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/effects/rain.spr" ) ) );
	SetSnowSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/effects/snowflake.spr" ) ) );
	SetRippleSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/effects/ripple.spr" ) ) );
	SetSplashSprite( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/wsplash3.spr" ) ) );
	m_flWeatherValue = cl_weather->value;
}

void CEnvironment::Update( void )
{
	Vector vOrigin = gHUD.m_vecOrigin + Vector( 0, 0, 36 );
	if ( g_iUser1 != OBS_ROAMING && g_iUser1 > 0 )
	{
		cl_entity_t *ent = gEngfuncs.GetEntityByIndex( g_iUser2 );
		if ( ent )
			vOrigin = ent->origin + Vector( 0, 0, 36 );
	}

	if ( cl_weather->value > 3 )
		gEngfuncs.Cvar_SetValue( "cl_weather", 3 );
	m_flWeatherValue = cl_weather->value;
	if ( !IEngineStudio.IsHardware() )
		m_flWeatherValue = 0;

	SetWeatherOrigin( vOrigin );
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

void CEnvironment::SetupGrass( void )
{
	SetGrassSprites( (model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/grass_01.spr" ) ),
		(model_t *)gEngfuncs.GetSpritePointer( SPR_Load( "sprites/grass_03.spr" ) ) );

	m_bGrassActive = PM_IsThereGrassTexture() != 0;
}

void CEnvironment::UpdateGrass( void )
{
	if ( m_flGrassTime > gEngfuncs.GetClientTime() )
		return;
	if ( (GetWeatherOrigin() - GetGrassOrigin()).Length() < 100 )
		return;

	Vector traceNormal;
	pmtrace_t pmtrace;
	Vector origin;

	SetGrassOrigin( GetWeatherOrigin() );
	m_flGrassTime = gEngfuncs.GetClientTime() + 0.3f;

	for ( int k = 0; k < 35 * m_flWeatherValue; k++ )
	{
		float f = gEngfuncs.pfnRandomFloat( 800, 850 );
		if ( gEngfuncs.pfnRandomLong( 0, 5 ) <= 2 )
			f = -f;

		origin = GetGrassOrigin();
		origin.x += f;
		origin.y += gEngfuncs.pfnRandomFloat( -800, 800 );
		origin.z += 36;
		Vector vEndPos = origin;
		vEndPos.z = -8000;
		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( origin, vEndPos, PM_WORLD_ONLY, -1, &pmtrace );

		traceNormal = Vector( 0.0f, gEngfuncs.pfnRandomFloat( 0, 359 ), 0.0f );
		char chTextureType;
		char *pTextureName;
		char texname[64];
		char szbuffer[64];

		pTextureName = (char *)gEngfuncs.pEventAPI->EV_TraceTexture( pmtrace.ent, pmtrace.endpos, vEndPos );
		if ( pTextureName )
		{
			strcpy( texname, pTextureName );
			pTextureName = texname;
			if ( *pTextureName == '-' || *pTextureName == '+' )
				pTextureName += 2;
			if ( *pTextureName == '{' || *pTextureName == '~' || *pTextureName == '!' || *pTextureName == ' ' )
				pTextureName++;

			strcpy( szbuffer, pTextureName );
			szbuffer[12] = 0;
			chTextureType = PM_FindTextureType( szbuffer );
		}
		else
			chTextureType = 0;

		if ( chTextureType != CHAR_TEX_GRASS )
			continue;

		CreateGrassPiece( pmtrace.endpos, traceNormal );
	}
}

void CEnvironment::UpdateRain( void )
{
	SetWeatherTime( gEngfuncs.GetClientTime() + 0.3 );

	Vector angles, forward, right, up;
	pmtrace_t pmtrace;
	Vector origin;
	int j;
	int iWindParticle = 0;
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
		m_vDesiredWindDirection = Vector( gEngfuncs.pfnRandomFloat( -80, 80 ), gEngfuncs.pfnRandomFloat( -80, 80 ), 0.0f );
		m_flNextWindChangeTime = gEngfuncs.GetClientTime() + gEngfuncs.pfnRandomFloat( 15, 30 );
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

void CPartGrassPiece::Think( float flTime )
{
	Vector vOrigin = gEngfuncs.GetLocalPlayer()->origin;
	float flLength = Length( m_vOrigin - vOrigin );

	if ( flLength > 855 )
		m_flDieTime = flTime;

	if ( flLength > 500 )
	{
		float flBrightness = 500 - flLength;
		if ( flBrightness < 0 )
			flBrightness = -flBrightness;
		float flFinalBright = 255 - flBrightness;
		if ( flFinalBright <= 0 )
			flFinalBright = 1;
		m_flBrightness = flFinalBright;
	}

	CBaseParticle::Think( flTime );
}

void CEnvironment::CreateGrassPiece( float *origin, Vector vNormal )
{
	if ( !g_pParticleMan )
		return;

	model_s *pSprite = GetGrassSprites();
	if ( !pSprite )
		return;

	float scale = gEngfuncs.pfnRandomFloat( 60, 75 ) * 0.5f;
	CPartGrassPiece *pGrass = new CPartGrassPiece;
	if ( !pGrass )
		return;

	origin[2] += 10;
	pGrass->InitializeSprite( origin, vNormal, pSprite, scale, 1 );
	pGrass->m_flGravity = 0;
	pGrass->m_iRendermode = kRenderTransAlpha;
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

void CPartRainDrop::Touch( Vector pos, Vector normal, int index )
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
		CBaseParticle *pParticle = new CBaseParticle;
		if ( !pParticle )
			return;

		pParticle->InitializeSprite( pt, vRippleAngles, g_Environment.GetRippleSprite(), 15, 110 );
		pParticle->m_iRendermode = kRenderTransAdd;
		pParticle->SetLightFlag( LIGHT_INTENSITY );
		pParticle->SetCullFlag( CULL_PVS | CULL_FRUSTUM_SPHERE );
		pParticle->m_flFadeSpeed = 2;
		pParticle->m_flScaleSpeed = 1;
		pParticle->m_vColor = Vector( 255, 255, 255 );
		pParticle->m_flDieTime = gEngfuncs.GetClientTime() + 2;
	}
	else
	{
		float fTime = gEngfuncs.GetClientTime();

		CBaseParticle *pParticleSplash = new CBaseParticle;
		if ( !pParticleSplash )
			return;

		pParticleSplash->InitializeSprite( m_vOrigin + normal, Vector( 90, 0, 0 ), g_Environment.GetSplashSprite(), gEngfuncs.pfnRandomLong( 20, 25 ), 125 );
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

void CPartRainDrop::Think( float time )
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

	CPartRainDrop *pParticle = new CPartRainDrop;
	if ( !pParticle )
		return;

	float flTime = gEngfuncs.GetClientTime();
	pParticle->InitializeSprite( origin, Vector( 0, 0, 0 ), g_Environment.GetRainSprite(), 2, 1 );
	pParticle->m_flStretchY = 40;
	strcpy( pParticle->m_szClassname, "particle_rain" );

	pParticle->m_vVelocity.x = GetWindSpeed().x * gEngfuncs.pfnRandomFloat( 1, 2 );
	pParticle->m_vVelocity.y = GetWindSpeed().y * gEngfuncs.pfnRandomFloat( 1, 2 );
	pParticle->m_vVelocity.z = gEngfuncs.pfnRandomFloat( -500, -1800 );
	pParticle->m_flGravity = 0;
	pParticle->SetLightFlag( LIGHT_NONE );
	pParticle->SetCullFlag( CULL_PVS | CULL_FRUSTUM_PLANE );
	pParticle->SetCollisionFlags( TRI_COLLIDEWORLD | TRI_COLLIDEKILL | TRI_WATERTRACE );
	pParticle->m_iRendermode = kRenderTransAlpha;
	pParticle->m_vColor = Vector( 255, 255, 255 );
	pParticle->m_bTouched = false;
	pParticle->m_flDieTime = flTime + 1;
}

void CPartSnowFlake::Think( float time )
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

void CPartSnowFlake::Touch( Vector pos, Vector normal, int index )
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

	CPartSnowFlake *pParticle = new CPartSnowFlake;
	if ( !pParticle )
		return;

	pParticle->InitializeSprite( origin, Vector( 0, 0, 0 ), g_Environment.GetSnowSprite(), gEngfuncs.pfnRandomFloat( 2, 2.5f ), 1 );
	pParticle->m_iNumFrames = g_Environment.GetSnowSprite()->numframes;
	strcpy( pParticle->m_szClassname, "snow_particle" );
	pParticle->m_vVelocity.x = GetWindSpeed().x / gEngfuncs.pfnRandomFloat( 1, 2 );
	pParticle->m_vVelocity.y = GetWindSpeed().y / gEngfuncs.pfnRandomFloat( 1, 2 );
	pParticle->m_vVelocity.z = gEngfuncs.pfnRandomFloat( -100, -200 );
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

void CPartWind::Think( float flTime )
{
	float flFrametime = flTime - g_Environment.GetOldTime();
	if ( m_flDieTime - flTime > 3 )
	{
		if ( m_flBrightness < 105 )
			m_flBrightness += (flTime - m_flTimeCreated) * 5 + 4;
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

	CPartWind *pParticle = new CPartWind;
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
