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
#include "extdll.h"
#include <stdint.h>
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"

#include "in_buttons.h"
#include "event_flags.h"
#include "usercmd.h"
#include "entity_state.h"
#include "demo_api.h"
#include "pm_defs.h"
#include "event_api.h"
#include "r_efx.h"

#include "hud_iface.h"
#include "../com_weapons.h"
#include "../ammo.h"
#include "../ammohistory.h"

extern cl_entity_t *GetViewEntity( void );
extern globalvars_t *gpGlobals;

static entvars_t ev[MAX_WEAPONS];
static int num_ents;

bool g_bInBombZone;
int g_iFreezeTimeOver;
extern int g_iPlayerFlags;
extern int CountAmmo( int iAmmoType );
Vector g_vPlayerVelocity;

static CBasePlayer player;
CBasePlayer *g_pLocalPlayer = &player;
static globalvars_t Globals;
static CBasePlayerWeapon *g_pWpns[MAX_WEAPONS];

float g_flApplyVel;
int g_irunninggausspred;
Vector previousorigin;

static int g_rseq, g_gaitseq;
static Vector g_clorg, g_clang;
bool g_bHoldingShield;
bool g_bHoldingKnife;
extern int g_iWaterLevel;

CUSP g_USP;
CELITE g_ELITE;
CUMP45 g_UMP45;
CFiveSeven g_FIVESEVEN;
CMP5N g_MP5N;
CSG552 g_SG552;
CAK47 g_AK47;
CLaws g_Laws;
CAUG g_AUG;
CAWP g_AWP;
CC4 g_C4;
CRadioControlledBomb g_RadioControlledBomb;
CDEAGLE g_DEAGLE;
CFlashbang g_Flashbang;
CSmokeGrenade g_SmokeGrenade;
CG3SG1 g_G3SG1;
CSG550 g_SG550;
CGLOCK18 g_GLOCK18;
CSyringe g_Syringe;
CMedkit g_Medkit;
CHEGrenade g_HEGrenade;
CHolster g_Holster;
CCamera g_Camera;
CBriefcase g_Briefcase;
CRadio g_Radio;
CFiberOpticCamera g_FiberOpticCamera;
CBlowtorch g_Blowtorch;
CKnife g_Knife;
CM249 g_M249;
CM60 g_M60;
CM3 g_M3;
CM4A1 g_M4A1;
CMAC10 g_MAC10;
CP228 g_P228;
CP90 g_P90;
CSCOUT g_SCOUT;
CTMP g_TMP;
CXM1014 g_XM1014;
CGalil g_Galil;
CFamas g_Famas;
CShieldGun g_ShieldGun;
CZipline g_Zipline;

void AlertMessage( ALERT_TYPE atype, char *szFmt, ... )
{
	va_list		argptr;
	static char	string[1024];

	va_start (argptr, szFmt);
	vsprintf (string, szFmt,argptr);
	va_end (argptr);

	gEngfuncs.Con_Printf( "cl:  " );
	gEngfuncs.Con_Printf( string );
}

void HUD_PrepEntity( CBaseEntity *pEntity, CBasePlayer *pWeaponOwner )
{
	memset( &ev[ num_ents ], 0, sizeof( entvars_t ) );
	pEntity->pev = &ev[ num_ents++ ];

	pEntity->Precache();
	pEntity->Spawn();

	if ( pWeaponOwner )
	{
		ItemInfo info;
		memset( &info, 0, sizeof( info ) );

		((CBasePlayerWeapon *)pEntity)->m_pPlayer = pWeaponOwner;

		((CBasePlayerWeapon *)pEntity)->GetItemInfo( &info );
		((CBasePlayerWeapon *)pEntity)->m_bIsAccessory = info.bIsAccessory;
		if ( !info.bIsAccessory )
			g_pWpns[info.iId] = (CBasePlayerWeapon *)pEntity;
		else
			g_pWpns[info.iId + 32] = (CBasePlayerWeapon *)pEntity;
	}
}

void CBaseEntity::Killed( entvars_t *pevAttacker, int iGib )
{
	pev->effects |= EF_NODRAW;
}

BOOL CBasePlayerWeapon::DefaultReload( int iClipSize, int iAnim, float fDelay )
{
	if ( !player.m_pActiveItem )
		return FALSE;

	int iPrimaryAmmo = g_pWpns[player.m_pActiveItem->m_iId]->m_iPrimaryAmmoType;
	if ( player.m_rgAmmo[iPrimaryAmmo] <= 0 )
		return FALSE;

	int j = min( iClipSize - g_pWpns[player.m_pActiveItem->m_iId]->m_iClip, player.m_rgAmmo[iPrimaryAmmo] );
	if ( !j )
		return FALSE;

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + fDelay;
	SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0 );
	m_fInReload = TRUE;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + fDelay + 0.5;
	return TRUE;
}

BOOL CBasePlayerWeapon::CanDeploy( void )
{
	return TRUE;
}

BOOL CBasePlayerWeapon::DefaultDeploy( char *szViewModel, char *szWeaponModel, int iAnim, char *szAnimExt, int skiplocal )
{
	if ( !CanDeploy() )
		return FALSE;

	gEngfuncs.CL_LoadModel( szViewModel, &m_pPlayer->pev->viewmodel );
	SendWeaponAnim( iAnim, skiplocal );
	m_pPlayer->m_flNextAttack = 0.5;
	m_flTimeWeaponIdle = 1.0;
	return TRUE;
}

BOOL CBasePlayerWeapon::PlayEmptySound( void )
{
	return FALSE;
}

void CBasePlayerWeapon::ResetEmptySound( void )
{
	m_iPlayEmptySound = 1;
}

void CBasePlayerWeapon::Holster( int skiplocal )
{
	m_fInReload = FALSE;
	m_pPlayer->pev->viewmodel = 0;
}

Vector CBaseEntity::FireBullets3( Vector vecSrc, Vector vecDirShooting, float vecSpread, float flDistance,
	int iPenetration, int iBulletType, int iDamage, float flRangeModifier, entvars_t *pevAttacker,
	bool bPistol, int shared_rand )
{
	float x, y, z;
	if ( !pevAttacker )
	{
		do
		{
			x = RANDOM_FLOAT( -0.5, 0.5 ) + RANDOM_FLOAT( -0.5, 0.5 );
			y = RANDOM_FLOAT( -0.5, 0.5 ) + RANDOM_FLOAT( -0.5, 0.5 );
			z = x * x + y * y;
		}
		while ( z > 1 );
	}
	else
	{
		x = UTIL_SharedRandomFloat( shared_rand, -0.5, 0.5 ) + UTIL_SharedRandomFloat( shared_rand + 1, -0.5, 0.5 );
		y = UTIL_SharedRandomFloat( shared_rand + 2, -0.5, 0.5 ) + UTIL_SharedRandomFloat( shared_rand + 3, -0.5, 0.5 );
	}

	return Vector( x * vecSpread, y * vecSpread, 0 );
}

void CBasePlayerWeapon::SendWeaponAnim( int iAnim, int skiplocal )
{
	if ( !skiplocal )
		return;

	m_pPlayer->pev->weaponanim = iAnim;

	int body = 0;

	HUD_SendWeaponAnim( iAnim, body, 0 );
}

void CBasePlayerWeapon::FireRemaining( int &shotsFired, float &shootTime, BOOL bIsGlock )
{
	float nexttime = 0.1;

	m_iClip--;
	if ( m_iClip < 0 )
	{
		m_iClip = 0;
		shotsFired = 3;
		shootTime = 0;
		return;
	}

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAiming;
	vecAiming = gpGlobals->v_forward;
	Vector vecDir;

	if ( bIsGlock )
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, 0.05, 8192, 1, BULLET_PLAYER_9MM, 18, 0.9, m_pPlayer->pev, true, m_pPlayer->random_seed );
	else
		vecDir = m_pPlayer->FireBullets3( vecSrc, vecAiming, m_fBurstSpread, 8192, 2, BULLET_PLAYER_556MM, 34, 0.96, m_pPlayer->pev, false, m_pPlayer->random_seed );

	int flag = 0;

	if ( bIsGlock )
	{
		PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireGlock18, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 10000000 ), (int)( m_pPlayer->pev->punchangle.y * 10000000 ), m_iClip == 0, FALSE );
	}
	else
	{
		PLAYBACK_EVENT_FULL( flag, m_pPlayer->edict(), m_usFireFamas, 0.0, (float *)&g_vecZero, (float *)&g_vecZero,
			vecDir.x, vecDir.y, (int)( m_pPlayer->pev->punchangle.x * 10000000 ), (int)( m_pPlayer->pev->punchangle.y * 10000000 ), FALSE, FALSE );
	}

	m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	if ( ++shotsFired == 3 )
		shootTime = 0;
	else
		shootTime = gpGlobals->time + nexttime;
}

void CBasePlayerWeapon::ItemPostFrame( void )
{
	if ( m_fInReload && m_pPlayer->m_flNextAttack <= 0 )
	{
		m_iClip += 10;
		m_fInReload = FALSE;
	}

	if ( m_flGlock18Shoot )
		FireRemaining( m_iGlock18ShotsFired, m_flGlock18Shoot, TRUE );
	else if ( gpGlobals->time > m_flFamasShoot && m_flFamasShoot )
		FireRemaining( m_iFamasShotsFired, m_flFamasShoot, FALSE );

	if ( m_flNextPrimaryAttack <= UTIL_WeaponTimeBase() && m_pPlayer->m_bResumeZoom == TRUE )
	{
		m_pPlayer->m_iFOV = m_pPlayer->m_iLastZoom;
		if ( m_pPlayer->m_iFOV == m_pPlayer->m_iLastZoom )
		{
			cl_entity_t *ent = GetViewEntity();
			ent->baseline.effects |= EF_NODRAW;
			ent->curstate.effects |= EF_NODRAW;
			m_pPlayer->m_bResumeZoom = FALSE;
		}
	}

	if ( ( m_pPlayer->pev->button & IN_ATTACK2 ) && m_flNextSecondaryAttack <= 0 )
	{
		if ( pszAmmo2() && !m_pPlayer->m_rgAmmo[SecondaryAmmoIndex()] )
			m_fFireOnEmpty = TRUE;
		SecondaryAttack();
		m_pPlayer->pev->button &= ~IN_ATTACK2;
	}
	else if ( ( m_pPlayer->pev->button & IN_ATTACK ) && m_flNextPrimaryAttack <= 0 )
	{
		if ( ( m_iClip == 0 && pszAmmo1() ) || ( iMaxClip() == WEAPON_NOCLIP && !m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] ) )
			m_fFireOnEmpty = TRUE;
		if ( m_pPlayer->m_bCanShoot == TRUE )
		{
			if ( m_pPlayer->pev->waterlevel == 3 )
				m_flAccuracy *= 0.5;
			PrimaryAttack();
		}
	}
	else if ( ( m_pPlayer->pev->button & IN_RELOAD ) && iMaxClip() != WEAPON_NOCLIP && !m_fInReload &&
		m_flNextPrimaryAttack < 0 && !m_flFamasShoot && !m_flGlock18Shoot )
	{
		Reload();
	}
	else if ( !( m_pPlayer->pev->button & ( IN_ATTACK | IN_ATTACK2 ) ) )
	{
		if ( m_bDelayFire )
		{
			m_bDelayFire = false;
			if ( m_iShotsFired < 16 )
				m_iShotsFired += 4;
		}

		// Both paths reset the counter here. The discarded pistol test and
		// delay adjustment above are inferred from the other client.
		if ( m_iId == WEAPON_P228 || m_iId == WEAPON_ELITE || m_iId == WEAPON_FIVESEVEN ||
			m_iId == WEAPON_USP || m_iId == WEAPON_GLOCK18 || m_iId == WEAPON_DEAGLE )
			m_iShotsFired = 0;
		else
			m_iShotsFired = 0;
		m_fFireOnEmpty = FALSE;
		if ( !m_iClip && !( iFlags() & ITEM_FLAG_NOAUTORELOAD ) && m_flNextPrimaryAttack < 0 &&
			!m_flFamasShoot && !m_flGlock18Shoot )
		{
			Reload();
			return;
		}

		WeaponIdle();
		return;
	}

	if ( ShouldWeaponIdle() )
		WeaponIdle();
}

void CBasePlayer::SelectItem( const char *pstr )
{
}

BOOL CBasePlayer::SelectLastItem( void )
{
	if (!m_pLastItem)
	{
		return FALSE;
	}

	if ( m_pActiveItem && !m_pActiveItem->CanHolster() )
	{
		return FALSE;
	}

	if (m_pActiveItem)
		m_pActiveItem->Holster( );

	CBasePlayerItem *pTemp = m_pActiveItem;
	m_pActiveItem = m_pLastItem;
	m_pLastItem = pTemp;
	m_pActiveItem->Deploy( );
	return TRUE;
}

void CBasePlayer::Killed( entvars_t *pevAttacker, int iGib )
{
	// Holster weapon immediately, to allow it to cleanup
	if ( m_pActiveItem )
		 m_pActiveItem->Holster( );
}

/*
=====================
CBasePlayer::Spawn

=====================
*/
void CBasePlayer::Spawn( void )
{
	if (m_pActiveItem)
		m_pActiveItem->Deploy( );

}

void UTIL_MakeVectors( const Vector &vecAngles )
{
	gEngfuncs.pfnAngleVectors( vecAngles, gpGlobals->v_forward, gpGlobals->v_right, gpGlobals->v_up );
}

Vector PGetGunPosition( Vector vOrigin )
{
	Vector view_ofs( 0, 0, 17 );
	Vector pos;

	gEngfuncs.pEventAPI->EV_LocalPlayerViewheight( view_ofs );
	pos = vOrigin + view_ofs;

	return pos;
}

void UTIL_TraceLine( const Vector &vecStart, const Vector &vecEnd, IGNORE_MONSTERS igmon, edict_t *pentIgnore, TraceResult *ptr )
{
	static float flLastFraction = 1.0f;
	memset( ptr, 0, sizeof( TraceResult ) );

	if ( !g_runfuncs )
	{
		ptr->flFraction = flLastFraction;
		return;
	}

	pmtrace_t pmtrace;
	Vector vStart = vecStart;
	Vector vEnd = vecEnd;
	gEngfuncs.pEventAPI->EV_SetTraceHull( 0 );
	gEngfuncs.pEventAPI->EV_PlayerTrace( vStart, vEnd, 0, -1, &pmtrace );
	ptr->vecEndPos = pmtrace.endpos;
	ptr->flFraction = pmtrace.fraction;
	flLastFraction = ptr->flFraction;
}

void UTIL_ParticleBox( CBasePlayer *player, float *mins, float *maxs, float life, unsigned char r, unsigned char g, unsigned char b )
{
	int i;
	vec3_t mmin, mmax;

	for ( i = 0; i < 3; i++ )
	{
		mmin[ i ] = player->pev->origin[ i ] + mins[ i ];
		mmax[ i ] = player->pev->origin[ i ] + maxs[ i ];
	}

	gEngfuncs.pEfxAPI->R_ParticleBox( (float *)&mmin, (float *)&mmax, 5.0, 0, 255, 0 );
}

/*
=====================
UTIL_ParticleBoxes

For debugging, draw boxes for other collidable players
=====================
*/
void UTIL_ParticleBoxes( void )
{
	int idx;
	physent_t *pe;
	cl_entity_t *player;
	vec3_t mins, maxs;

	gEngfuncs.pEventAPI->EV_SetUpPlayerPrediction( false, true );

	// Store off the old count
	gEngfuncs.pEventAPI->EV_PushPMStates();

	player = gEngfuncs.GetLocalPlayer();
	// Now add in all of the players.
	gEngfuncs.pEventAPI->EV_SetSolidPlayers ( player->index - 1 );

	for ( idx = 1; idx < 100; idx++ )
	{
		pe = gEngfuncs.pEventAPI->EV_GetPhysent( idx );
		if ( !pe )
			break;

		if ( pe->info >= 1 && pe->info <= gEngfuncs.GetMaxClients() )
		{
			mins = pe->origin + pe->mins;
			maxs = pe->origin + pe->maxs;

			gEngfuncs.pEfxAPI->R_ParticleBox( (float *)&mins, (float *)&maxs, 0, 0, 255, 2.0 );
		}
	}

	gEngfuncs.pEventAPI->EV_PopPMStates();
}

/*
=====================
UTIL_ParticleLine

For debugging, draw a line made out of particles
=====================
*/
void UTIL_ParticleLine( CBasePlayer *player, float *start, float *end, float life, unsigned char r, unsigned char g, unsigned char b )
{
	gEngfuncs.pEfxAPI->R_ParticleLine( start, end, r, g, b, life );
}

void HUD_InitClientWeapons( void )
{
	static int initialized = 0;
	if ( initialized )
		return;

	initialized = 1;
	gpGlobals = &Globals;
	gpGlobals->time = gEngfuncs.GetClientTime();

	g_engfuncs.pfnPrecacheModel = stub_PrecacheModel;
	g_engfuncs.pfnPrecacheSound = stub_PrecacheSound;
	g_engfuncs.pfnNameForFunction = stub_NameForFunction;
	g_engfuncs.pfnSetModel = stub_SetModel;
	g_engfuncs.pfnSetClientMaxspeed = HUD_SetMaxSpeed;
	g_engfuncs.pfnPlaybackEvent = HUD_PlaybackEvent;
	g_engfuncs.pfnAlertMessage = AlertMessage;
	g_engfuncs.pfnPrecacheEvent = gEngfuncs.pfnPrecacheEvent;
	g_engfuncs.pfnRandomFloat = gEngfuncs.pfnRandomFloat;
	g_engfuncs.pfnRandomLong = gEngfuncs.pfnRandomLong;

	HUD_PrepEntity( &player, NULL );
	HUD_PrepEntity( &g_USP, &player );
	HUD_PrepEntity( &g_ELITE, &player );
	HUD_PrepEntity( &g_UMP45, &player );
	HUD_PrepEntity( &g_FIVESEVEN, &player );
	HUD_PrepEntity( &g_MP5N, &player );
	HUD_PrepEntity( &g_SG552, &player );
	HUD_PrepEntity( &g_AK47, &player );
	HUD_PrepEntity( &g_Laws, &player );
	HUD_PrepEntity( &g_AUG, &player );
	HUD_PrepEntity( &g_AWP, &player );
	HUD_PrepEntity( &g_C4, &player );
	HUD_PrepEntity( &g_RadioControlledBomb, &player );
	HUD_PrepEntity( &g_DEAGLE, &player );
	HUD_PrepEntity( &g_Flashbang, &player );
	HUD_PrepEntity( &g_SmokeGrenade, &player );
	HUD_PrepEntity( &g_G3SG1, &player );
	HUD_PrepEntity( &g_SG550, &player );
	HUD_PrepEntity( &g_GLOCK18, &player );
	HUD_PrepEntity( &g_HEGrenade, &player );
	HUD_PrepEntity( &g_Medkit, &player );
	HUD_PrepEntity( &g_Syringe, &player );
	HUD_PrepEntity( &g_Holster, &player );
	HUD_PrepEntity( &g_Camera, &player );
	HUD_PrepEntity( &g_Briefcase, &player );
	HUD_PrepEntity( &g_Radio, &player );
	HUD_PrepEntity( &g_FiberOpticCamera, &player );
	HUD_PrepEntity( &g_Blowtorch, &player );
	HUD_PrepEntity( &g_Knife, &player );
	HUD_PrepEntity( &g_M249, &player );
	HUD_PrepEntity( &g_M60, &player );
	HUD_PrepEntity( &g_M3, &player );
	HUD_PrepEntity( &g_M4A1, &player );
	HUD_PrepEntity( &g_MAC10, &player );
	HUD_PrepEntity( &g_P228, &player );
	HUD_PrepEntity( &g_P90, &player );
	HUD_PrepEntity( &g_SCOUT, &player );
	HUD_PrepEntity( &g_TMP, &player );
	HUD_PrepEntity( &g_XM1014, &player );
	HUD_PrepEntity( &g_Galil, &player );
	HUD_PrepEntity( &g_Famas, &player );
	HUD_PrepEntity( &g_ShieldGun, &player );
	HUD_PrepEntity( &g_Zipline, &player );
}

void HUD_GetLastOrg( float *org )
{
	int i;

	// Return last origin
	for ( i = 0; i < 3; i++ )
	{
		org[i] = previousorigin[i];
	}
}

/*
=====================
HUD_SetLastOrg

Remember our exact predicted origin so we can draw the egon to the right position.
=====================
*/
void HUD_SetLastOrg( void )
{
	int i;

	// Offset final origin by view_offset
	for ( i = 0; i < 3; i++ )
	{
		previousorigin[i] = g_finalstate->playerstate.origin[i] + g_finalstate->client.view_ofs[ i ];
	}
}

void HUD_WeaponsPostThink( struct local_state_s *from, struct local_state_s *to, usercmd_t *cmd, double time, unsigned int random_seed )
{
	int i;
	int buttonsChanged;
	CBasePlayerWeapon *pWeapon = NULL;
	CBasePlayerWeapon *pCurrent;
	weapon_data_t nulldata, *pfrom, *pto;
	static int lasthealth;

	memset( &nulldata, 0, sizeof( nulldata ) );
	HUD_InitClientWeapons();
	gpGlobals->time = time;

	if ( !from->client.tfstate )
	{
		switch ( from->client.m_iId )
		{
		case WEAPON_P228: pWeapon = &g_P228; break;
		case WEAPON_SCOUT: pWeapon = &g_SCOUT; break;
		case WEAPON_XM1014: pWeapon = &g_XM1014; break;
		case WEAPON_MAC10: pWeapon = &g_MAC10; break;
		case WEAPON_AUG: pWeapon = &g_AUG; break;
		case WEAPON_ELITE: pWeapon = &g_ELITE; break;
		case WEAPON_FIVESEVEN: pWeapon = &g_FIVESEVEN; break;
		case WEAPON_UMP45: pWeapon = &g_UMP45; break;
		case WEAPON_SG550: pWeapon = &g_SG550; break;
		case WEAPON_USP: pWeapon = &g_USP; break;
		case WEAPON_GLOCK18: pWeapon = &g_GLOCK18; break;
		case WEAPON_MP5NAVY: pWeapon = &g_MP5N; break;
		case WEAPON_AWP: pWeapon = &g_AWP; break;
		case WEAPON_M249: pWeapon = &g_M249; break;
		case WEAPON_M3: pWeapon = &g_M3; break;
		case WEAPON_M4A1: pWeapon = &g_M4A1; break;
		case WEAPON_TMP: pWeapon = &g_TMP; break;
		case WEAPON_G3SG1: pWeapon = &g_G3SG1; break;
		case WEAPON_DEAGLE: pWeapon = &g_DEAGLE; break;
		case WEAPON_SG552: pWeapon = &g_SG552; break;
		case WEAPON_AK47: pWeapon = &g_AK47; break;
		case WEAPON_P90: pWeapon = &g_P90; break;
		case WEAPON_M60: pWeapon = &g_M60; break;
		case WEAPON_FAMAS: pWeapon = &g_Famas; break;
		case WEAPON_GALIL: pWeapon = &g_Galil; break;
		case WEAPON_SHIELDGUN: pWeapon = &g_ShieldGun; break;
		}
	}
	else
	{
		switch ( from->client.m_iId )
		{
		case ACCESSORY_FLASHBANG: pWeapon = &g_Flashbang; break;
		case ACCESSORY_HEGRENADE: pWeapon = &g_HEGrenade; break;
		case ACCESSORY_C4: pWeapon = &g_C4; break;
		case ACCESSORY_SMOKEGRENADE: pWeapon = &g_SmokeGrenade; break;
		case ACCESSORY_KNIFE: pWeapon = &g_Knife; break;
		case ACCESSORY_RADIO: pWeapon = &g_Radio; break;
		case ACCESSORY_HOLSTER: pWeapon = &g_Holster; break;
		case ACCESSORY_CAMERA: pWeapon = &g_Camera; break;
		case ACCESSORY_RADIOCONTROLLEDBOMB: pWeapon = &g_RadioControlledBomb; break;
		case ACCESSORY_LAWS: pWeapon = &g_Laws; break;
		case ACCESSORY_BRIEFCASE: pWeapon = &g_Briefcase; break;
		case ACCESSORY_MEDKIT: pWeapon = &g_Medkit; break;
		case ACCESSORY_SYRINGE: pWeapon = &g_Syringe; break;
		case ACCESSORY_ZIPLINE: pWeapon = &g_Zipline; break;
		case ACCESSORY_FIBEROPTICCAMERA: pWeapon = &g_FiberOpticCamera; break;
		case ACCESSORY_BLOWTORCH: pWeapon = &g_Blowtorch; break;
		}
	}

	if ( !pWeapon )
		return;

	// Restore the predicted state of each item before processing this command.
	for ( i = 0; i < MAX_WEAPONS; i++ )
	{
		pCurrent = g_pWpns[i];
		pfrom = &from->weapondata[i];
		if ( !pCurrent )
			continue;

		pCurrent->m_fInReload = pfrom->m_fInReload;
		pCurrent->m_fInSpecialReload = pfrom->m_fInSpecialReload;
		pCurrent->m_iClip = pfrom->m_iClip;
		pCurrent->m_flNextPrimaryAttack = pfrom->m_flNextPrimaryAttack;
		pCurrent->m_flNextSecondaryAttack = pfrom->m_flNextSecondaryAttack;
		pCurrent->m_flNextReload = pfrom->m_flNextReload;
		pCurrent->m_flTimeWeaponIdle = pfrom->m_flTimeWeaponIdle;

		pCurrent->m_iShotsFired = pfrom->m_fInZoom;
		pCurrent->m_iWeaponState = pfrom->m_iWeaponState;
		pCurrent->m_flLastFire = pfrom->m_fAimedDamage;
		pCurrent->m_iPrimaryAmmoType = (int)from->client.vuser4[0];
		player.m_rgAmmo[pCurrent->m_iPrimaryAmmoType] = (int)from->client.vuser4[1];
	}

	g_bHoldingKnife = false;
	player.random_seed = random_seed;
	player.m_afButtonLast = from->playerstate.oldbuttons;
	buttonsChanged = player.m_afButtonLast ^ cmd->buttons;
	player.m_afButtonPressed = buttonsChanged & cmd->buttons;
	player.m_afButtonReleased = buttonsChanged & ( ~cmd->buttons );

	player.pev->button = cmd->buttons;
	player.pev->velocity = from->client.velocity;
	player.pev->flags = from->client.flags;
	player.pev->deadflag = from->client.deadflag;
	player.pev->waterlevel = from->client.waterlevel;
	g_iWaterLevel = player.pev->waterlevel;
	player.pev->maxspeed = from->client.maxspeed;
	player.pev->punchangle = from->client.punchangle;
	g_iPlayerFlags = player.pev->flags;
	player.pev->fov = from->client.fov;
	player.pev->weaponanim = from->client.weaponanim;
	player.pev->viewmodel = from->client.viewmodel;
	player.m_flNextAttack = from->client.m_flNextAttack;
	int iUser3 = from->client.iuser3;
	player.m_bCanShoot = ( iUser3 & 1 ) != 0;
	g_iFreezeTimeOver = iUser3 & 1;
	g_vPlayerVelocity = player.pev->velocity;

	player.ammo_buckshot = from->client.ammo_shells;
	player.ammo_9mm = from->client.ammo_nails;
	player.ammo_556nato = from->client.ammo_cells;
	player.ammo_556natobox = from->client.ammo_rockets;
	player.ammo_762nato = (int)from->client.vuser2[0];
	player.ammo_45acp = (int)from->client.vuser2[1];
	player.ammo_50ae = (int)from->client.vuser2[2];
	player.ammo_338mag = (int)from->client.vuser3[0];
	player.ammo_57mm = (int)from->client.vuser3[1];
	player.ammo_357sig = (int)from->client.vuser3[2];
	player.ammo_66mm = (int)from->client.vuser4[1];
	player.ammo_762natobox = (int)from->client.vuser4[2];

	if ( from->client.m_iId )
	{
		if ( !from->client.tfstate )
			player.m_pActiveItem = g_pWpns[from->client.m_iId];
		else
			player.m_pActiveItem = g_pWpns[from->client.m_iId + 32];
	}

	g_finalstate = to;
	if ( player.pev->deadflag != ( DEAD_DISCARDBODY + 1 ) && !CL_IsDead() && player.pev->viewmodel )
	{
		if ( player.m_flNextAttack <= 0 )
			pWeapon->ItemPostFrame();
	}

	if ( pWeapon->m_iId == ACCESSORY_KNIFE )
		g_bHoldingKnife = true;

	if ( g_runfuncs )
	{
		if ( to->client.health <= 0 && lasthealth > 0 )
			player.Killed( NULL, 0 );
		else if ( to->client.health > 0 && lasthealth <= 0 )
			player.Spawn();
		lasthealth = to->client.health;
	}

	to->client.m_iId = from->client.m_iId;
	to->client.tfstate = from->client.tfstate;
	if ( cmd->weaponselect && player.pev->deadflag != ( DEAD_DISCARDBODY + 1 ) )
	{
		// The original suppresses a selection when the two IDs already agree.
		BOOL bSwitch = from->weapondata[cmd->weaponselect].m_iId != cmd->weaponselect;
		if ( bSwitch && pWeapon->m_iId != WEAPON_SHIELDGUN )
		{
			CBasePlayerWeapon *pNew = g_pWpns[cmd->weaponselect];
			if ( pNew && pNew != pWeapon )
			{
				if ( player.m_pActiveItem )
					player.m_pActiveItem->Holster();
				player.m_pLastItem = player.m_pActiveItem;
				player.m_pActiveItem = pNew;
				pNew->Deploy();
				to->client.m_iId = cmd->weaponselect;
				to->client.tfstate = pNew->m_bIsAccessory;
			}
		}
	}

	to->client.viewmodel = player.pev->viewmodel;
	to->client.fov = player.pev->fov;
	to->client.weaponanim = player.pev->weaponanim;
	to->client.m_flNextAttack = player.m_flNextAttack;
	to->client.maxspeed = player.pev->maxspeed;
	to->client.punchangle = player.pev->punchangle;

	to->client.ammo_shells = player.ammo_buckshot;
	to->client.ammo_nails = player.ammo_9mm;
	to->client.ammo_cells = player.ammo_556nato;
	to->client.ammo_rockets = player.ammo_556natobox;
	to->client.vuser2[0] = player.ammo_762nato;
	to->client.vuser2[1] = player.ammo_45acp;
	to->client.vuser2[2] = player.ammo_50ae;
	to->client.vuser3[0] = player.ammo_338mag;
	to->client.vuser3[1] = player.ammo_57mm;
	to->client.vuser3[2] = player.ammo_357sig;
	to->client.vuser4[2] = player.ammo_762natobox;
	to->client.vuser4[1] = player.ammo_66mm;
	to->client.iuser3 = iUser3;

	if ( g_runfuncs && HUD_GetWeaponAnim() != to->client.weaponanim )
	{
		int body = 2;
		HUD_SendWeaponAnim( to->client.weaponanim, body, 1 );
	}

	for ( i = 0; i < MAX_WEAPONS; i++ )
	{
		pCurrent = g_pWpns[i];
		pto = &to->weapondata[i];
		if ( !pCurrent )
		{
			memset( pto, 0, sizeof( weapon_data_t ) );
			continue;
		}

		pto->m_fInReload = pCurrent->m_fInReload;
		pto->m_fInSpecialReload = pCurrent->m_fInSpecialReload;
		pto->m_iClip = pCurrent->m_iClip;
		pto->m_flNextPrimaryAttack = pCurrent->m_flNextPrimaryAttack;
		pto->m_flNextSecondaryAttack = pCurrent->m_flNextSecondaryAttack;
		pto->m_flNextReload = pCurrent->m_flNextReload;
		pto->m_flTimeWeaponIdle = pCurrent->m_flTimeWeaponIdle;
		pto->m_iWeaponState = pCurrent->m_iWeaponState;
		pto->m_fInZoom = pCurrent->m_iShotsFired;
		pto->m_fAimedDamage = pCurrent->m_flLastFire;
		to->client.vuser4[0] = pCurrent->m_iPrimaryAmmoType;
		to->client.vuser4[1] = player.m_rgAmmo[pCurrent->m_iPrimaryAmmoType];
		to->client.vuser4[2] = player.ammo_762natobox;

		pto->m_flNextReload -= cmd->msec / 1000.0;
		pto->m_fNextAimBonus -= cmd->msec / 1000.0;
		pto->m_flNextPrimaryAttack -= cmd->msec / 1000.0;
		pto->m_flNextSecondaryAttack -= cmd->msec / 1000.0;
		pto->m_flTimeWeaponIdle -= cmd->msec / 1000.0;

		if ( pto->m_flPumpTime != -9999 )
		{
			pto->m_flPumpTime -= cmd->msec / 1000.0;
			if ( pto->m_flPumpTime < -0.001 )
				pto->m_flPumpTime = -0.001;
		}

		if ( pto->m_fNextAimBonus < -1.0 )
			pto->m_fNextAimBonus = -1.0;
		if ( pto->m_flNextPrimaryAttack < -1.0 )
			pto->m_flNextPrimaryAttack = -1.0;
		if ( pto->m_flNextSecondaryAttack < -0.001 )
			pto->m_flNextSecondaryAttack = -0.001;
		if ( pto->m_flTimeWeaponIdle < -0.001 )
			pto->m_flTimeWeaponIdle = -0.001;
		if ( pto->m_flNextReload < -0.001 )
			pto->m_flNextReload = -0.001;
	}

	// The repeated pointer check is inferred. Scout folds it into the earlier return.
	if ( pWeapon && pWeapon->m_bIsAccessory )
	{
		WEAPON *pAccessory = gWR.GetItem( from->client.m_iId, true );
		pWeapon->m_iClip = pAccessory->iClip;
		pWeapon->m_flNextReload -= cmd->msec / 1000.0;
		pWeapon->m_flNextPrimaryAttack -= cmd->msec / 1000.0;
		pWeapon->m_flNextSecondaryAttack -= cmd->msec / 1000.0;
		pWeapon->m_flTimeWeaponIdle -= cmd->msec / 1000.0;
		player.m_rgAmmo[pAccessory->iAmmoType] = CountAmmo( pAccessory->iAmmoType );
		pWeapon->m_iPrimaryAmmoType = pAccessory->iAmmoType;
		if ( pWeapon->m_flNextPrimaryAttack < -1.0 )
			pWeapon->m_flNextPrimaryAttack = -1.0;
		if ( pWeapon->m_flNextSecondaryAttack < -0.001 )
			pWeapon->m_flNextSecondaryAttack = -0.001;
		if ( pWeapon->m_flTimeWeaponIdle < -0.001 )
			pWeapon->m_flTimeWeaponIdle = -0.001;
		if ( pWeapon->m_flNextReload < -0.001 )
			pWeapon->m_flNextReload = -0.001;
	}

	HUD_SetLastOrg();

	to->client.m_flNextAttack -= cmd->msec / 1000.0;
	if ( to->client.m_flNextAttack < -0.001 )
		to->client.m_flNextAttack = -0.001;

	g_finalstate = NULL;
}

void CounterStrike_GetSequence( int *seq, int *gaitseq )
{
	*seq = g_rseq;
	*gaitseq = g_gaitseq;
}

void CounterStrike_SetSequence( int seq, int gaitseq )
{
	g_rseq = seq;
	g_gaitseq = gaitseq;
}

void CounterStrike_SetOrientation( Vector o, Vector a )
{
	g_clorg = o;
	g_clang = a;
}

void CounterStrike_GetOrientation( float *o, float *a )
{
	for ( int i = 0; i < 3; ++i )
	{
		o[i] = g_clorg[i];
		a[i] = g_clang[i];
	}
}

void HUD_PostRunCmd( struct local_state_s *from, struct local_state_s *to, struct usercmd_s *cmd, int runfuncs, double time, unsigned int random_seed )
{
	g_runfuncs = runfuncs;
	HUD_WeaponsPostThink( from, to, cmd, time, random_seed );
	to->client.fov = g_lastFOV;

	if ( g_runfuncs )
	{
		CounterStrike_SetSequence( to->playerstate.sequence, to->playerstate.gaitsequence );
		CounterStrike_SetOrientation( to->playerstate.origin, cmd->viewangles );
	}
}

BOOL UTIL_SwitchWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon )
{
	if ( !pPlayer || !pWeapon )
		return FALSE;

	if ( !pWeapon->CanDeploy() )
		return FALSE;

	if ( pPlayer->m_pActiveItem )
		pPlayer->m_pActiveItem->Holster();

	pPlayer->m_pActiveItem = pWeapon;
	pWeapon->Deploy();
	return TRUE;
}

BOOL UTIL_GetNextBestWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pCurrentWeapon )
{
	WEAPON *pBest = NULL;
	int iBestWeight = -1;
	int i;

	if ( !pCurrentWeapon->CanHolster() )
		return FALSE;

	for ( i = 0; i < MAX_WEAPON_SLOTS; ++i )
	{
		for ( WEAPON *pWeapon = gWR.GetFirstPos( i ); pWeapon; pWeapon = gWR.GetNextActivePos( i, pWeapon->iSlotPos ) )
		{
			int id = pWeapon->iId;
			ItemInfo info;
			if ( !g_pWpns[id] )
				continue;

			g_pWpns[id]->GetItemInfo( &info );
			int weight = info.iWeight;
			if ( weight > iBestWeight && id != pCurrentWeapon->m_iId )
			{
				iBestWeight = weight;
				pBest = pWeapon;
			}
		}
	}
	if ( !pBest )
		return FALSE;

	UTIL_SwitchWeapon( pPlayer, g_pWpns[pBest->iId] );
	return TRUE;
}

int UTIL_GetMaxClip( WEAPON *inWeapon )
{
	if ( !inWeapon )
		return 0;

	// Prediction expects this ID to have a prepared weapon.
	int id = inWeapon->iId;
	ItemInfo info;
	if ( g_pWpns[id] )
		g_pWpns[id]->GetItemInfo( &info );
	return info.iMaxClip;
}
