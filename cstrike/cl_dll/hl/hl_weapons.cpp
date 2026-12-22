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
extern int g_iUser1;

static entvars_t ev[MAX_WEAPONS];
static int num_ents;

bool g_bInBombZone;
int g_iWaterLevel;
int g_iFreezeTimeOver;
extern int g_iPlayerFlags;
extern int g_iWeaponFlags;
extern float g_flPlayerSpeed;
Vector g_vPlayerVelocity;

static CBasePlayer player;
CBasePlayer *g_pLocalPlayer = &player;

static globalvars_t Globals;
static CBasePlayerWeapon *g_pWpns[MAX_WEAPONS];
static int g_rseq, g_gaitseq;
static Vector g_clorg, g_clang;

bool g_bHoldingShield;
bool g_bHoldingKnife;

CUSP g_USP;
CELITE g_ELITE;
CUMP45 g_UMP45;
CFiveSeven g_FIVESEVEN;
CMP5N g_MP5N;
CSG552 g_SG552;
CAK47 g_AK47;
CAUG g_AUG;
CAWP g_AWP;
CC4 g_C4;
CDEAGLE g_DEAGLE;
CFlashbang g_Flashbang;
CSmokeGrenade g_SmokeGrenade;
CG3SG1 g_G3SG1;
CSG550 g_SG550;
CGLOCK18 g_GLOCK18;
CHEGrenade g_HEGrenade;
CKnife g_Knife;
CM249 g_M249;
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

		if ( ((CBasePlayerWeapon *)pEntity)->GetItemInfo( &info ) )
			CBasePlayerItem::ItemInfoArray[info.iId] = info;

		g_pWpns[ info.iId ] = (CBasePlayerWeapon *)pEntity;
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
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.75;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.5;
	return TRUE;
}

bool CBasePlayer::HasShield( void )
{
	return g_bHoldingShield;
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

	HUD_SendWeaponAnim( iAnim, m_iId, body, 0 );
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

	int flag = FEV_NOTHOST;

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

void CBasePlayerWeapon::SetPlayerShieldAnim( void )
{
	if ( m_pPlayer->HasShield() )
	{
		if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
			strcpy( m_pPlayer->m_szAnimExtention, "shield" );
		else
			strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
	}
}

void CBasePlayerWeapon::ResetPlayerShieldAnim( void )
{
	if ( !m_pPlayer->HasShield() )
		return;

	if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
}

bool CBasePlayerWeapon::ShieldSecondaryFire( int iUpAnim, int iDownAnim )
{
	if ( !m_pPlayer->HasShield() )
		return false;

	if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) )
	{
		m_iWeaponState |= WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iUpAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shield" );
		m_fMaxSpeed = 180;
		m_pPlayer->m_bShieldDrawn = true;
	}
	else
	{
		m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
		SendWeaponAnim( iDownAnim, UseDecrement() ? 1 : 0 );
		strcpy( m_pPlayer->m_szAnimExtention, "shieldgun" );
		m_fMaxSpeed = 250;
		m_pPlayer->m_bShieldDrawn = false;
	}

	m_pPlayer->UpdateShieldCrosshair( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) );
	m_pPlayer->ResetMaxSpeed();
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.4;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.6;
	return true;
}

bool CBasePlayerWeapon::HasSecondaryAttack( void )
{
	if ( m_iId == WEAPON_P228 ||
		m_iId == WEAPON_XM1014 ||
		m_iId == WEAPON_MAC10 ||
		m_iId == WEAPON_ELITE ||
		m_iId == WEAPON_FIVESEVEN ||
		m_iId == WEAPON_UMP45 ||
		m_iId == WEAPON_GALIL ||
		m_iId == WEAPON_MP5N ||
		m_iId == WEAPON_M249 ||
		m_iId == WEAPON_M3 ||
		m_iId == WEAPON_TMP ||
		m_iId == WEAPON_DEAGLE ||
		m_iId == WEAPON_AK47 ||
		m_iId == WEAPON_P90 )
		return false;

	return true;
}

void CBasePlayerWeapon::ItemPostFrame( void )
{
	int usableButtons = m_pPlayer->pev->button;
	if ( !HasSecondaryAttack() )
		usableButtons &= ~IN_ATTACK2;

	if ( m_pPlayer->HasShield() )
	{
		if ( m_fInReload && ( m_pPlayer->pev->button & IN_ATTACK2 ) )
		{
			SecondaryAttack();
			m_pPlayer->pev->button &= ~IN_ATTACK2;
			m_fInReload = FALSE;
			m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase();
		}
	}

	if ( m_fInReload && m_pPlayer->m_flNextAttack <= UTIL_WeaponTimeBase() )
	{
		int j = min( iMaxClip() - m_iClip, player.m_rgAmmo[m_iPrimaryAmmoType] );
		m_iClip += j;
		player.m_rgAmmo[g_pWpns[player.m_pActiveItem->m_iId]->m_iPrimaryAmmoType] -= j;
		m_fInReload = FALSE;
	}

	if ( m_flGlock18Shoot )
		FireRemaining( m_iGlock18ShotsFired, m_flGlock18Shoot, TRUE );
	else if ( gpGlobals->time > m_flFamasShoot && m_flFamasShoot )
		FireRemaining( m_iFamasShotsFired, m_flFamasShoot, FALSE );

	if ( m_flNextPrimaryAttack <= UTIL_WeaponTimeBase() && m_pPlayer->m_bResumeZoom )
	{
		m_pPlayer->m_iFOV = m_pPlayer->m_iLastZoom;
		if ( m_pPlayer->m_iFOV == m_pPlayer->m_iLastZoom )
		{
			cl_entity_t *ent = GetViewEntity();
			ent->baseline.effects |= EF_NODRAW;
			ent->curstate.effects |= EF_NODRAW;
			m_pPlayer->m_bResumeZoom = false;
		}
	}

	if ( ( usableButtons & IN_ATTACK2 ) && m_flNextSecondaryAttack <= UTIL_WeaponTimeBase() )
	{
		if ( pszAmmo2() && !player.m_rgAmmo[m_iSecondaryAmmoType] )
			m_fFireOnEmpty = TRUE;

		SecondaryAttack();
		m_pPlayer->pev->button &= ~IN_ATTACK2;
	}
	else if ( ( m_pPlayer->pev->button & IN_ATTACK ) && m_flNextPrimaryAttack <= UTIL_WeaponTimeBase() )
	{
		if ( ( m_iClip == 0 && pszAmmo1() ) || ( iMaxClip() == WEAPON_NOCLIP && !player.m_rgAmmo[m_iPrimaryAmmoType] ) )
			m_fFireOnEmpty = TRUE;

		if ( m_iWeaponState & WPNSTATE_SHIELD_DRAWN )
			return;

		if ( m_pPlayer->m_bCanShoot )
			PrimaryAttack();
	}
	else if ( ( m_pPlayer->pev->button & IN_RELOAD ) && iMaxClip() != WEAPON_NOCLIP && !m_fInReload &&
		m_flNextPrimaryAttack < UTIL_WeaponTimeBase() && !m_flFamasShoot && !m_flGlock18Shoot )
	{
		if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) )
			Reload();
	}
	else if ( !( usableButtons & ( IN_ATTACK | IN_ATTACK2 ) ) )
	{
		if ( m_bDelayFire )
		{
			m_bDelayFire = false;
			if ( m_iShotsFired < 16 )
				m_iShotsFired += 4;
		}

		if ( m_iId == WEAPON_P228 || m_iId == WEAPON_ELITE || m_iId == WEAPON_FIVESEVEN ||
			m_iId == WEAPON_USP || m_iId == WEAPON_GLOCK18 || m_iId == WEAPON_DEAGLE )
			m_iShotsFired = 0;

		m_fFireOnEmpty = FALSE;
		if ( !m_iClip && !( iFlags() & ITEM_FLAG_NOAUTORELOAD ) && m_flNextPrimaryAttack < UTIL_WeaponTimeBase() &&
			!m_flFamasShoot && !m_flGlock18Shoot )
		{
			if ( !( m_iWeaponState & WPNSTATE_SHIELD_DRAWN ) )
				Reload();
			return;
		}

		WeaponIdle();
		return;
	}

	if ( ShouldWeaponIdle() )
		WeaponIdle();
}

void CBasePlayer::ResetMaxSpeed( void )
{
}

// The supplied SDK leaves the client item lookup inactive.
void CBasePlayer::SelectItem(const char *pstr)
{
	if (!pstr)
		return;

	CBasePlayerItem *pItem = NULL;

	if (!pItem)
		return;

	if (pItem == m_pActiveItem)
		return;

	if (m_pActiveItem)
		m_pActiveItem->Holster( );

	m_pLastItem = m_pActiveItem;
	m_pActiveItem = pItem;

	if (m_pActiveItem)
	{
		m_pActiveItem->Deploy( );
	}
}

void CBasePlayer::SelectLastItem(void)
{
	if (!m_pLastItem)
	{
		return;
	}

	if ( m_pActiveItem && !m_pActiveItem->CanHolster() )
	{
		return;
	}

	if (m_pActiveItem)
		m_pActiveItem->Holster( );

	CBasePlayerItem *pTemp = m_pActiveItem;
	m_pActiveItem = m_pLastItem;
	m_pLastItem = pTemp;
	m_pActiveItem->Deploy( );
}

/*
=====================
CBasePlayer::Killed

=====================
*/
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
	HUD_PrepEntity( &g_AUG, &player );
	HUD_PrepEntity( &g_AWP, &player );
	HUD_PrepEntity( &g_C4, &player );
	HUD_PrepEntity( &g_DEAGLE, &player );
	HUD_PrepEntity( &g_Flashbang, &player );
	HUD_PrepEntity( &g_SmokeGrenade, &player );
	HUD_PrepEntity( &g_G3SG1, &player );
	HUD_PrepEntity( &g_SG550, &player );
	HUD_PrepEntity( &g_GLOCK18, &player );
	HUD_PrepEntity( &g_HEGrenade, &player );
	HUD_PrepEntity( &g_Knife, &player );
	HUD_PrepEntity( &g_M249, &player );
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

}

CBasePlayerWeapon *GetWEAPONFromID( int id )
{
	switch ( id )
	{
	case WEAPON_USP: return &g_USP;
	case WEAPON_ELITE: return &g_ELITE;
	case WEAPON_UMP45: return &g_UMP45;
	case WEAPON_FIVESEVEN: return &g_FIVESEVEN;
	case WEAPON_MP5N: return &g_MP5N;
	case WEAPON_SG552: return &g_SG552;
	case WEAPON_AK47: return &g_AK47;
	case WEAPON_AUG: return &g_AUG;
	case WEAPON_AWP: return &g_AWP;
	case WEAPON_C4: return &g_C4;
	case WEAPON_DEAGLE: return &g_DEAGLE;
	case WEAPON_FLASHBANG: return &g_Flashbang;
	case WEAPON_SMOKEGRENADE: return &g_SmokeGrenade;
	case WEAPON_G3SG1: return &g_G3SG1;
	case WEAPON_SG550: return &g_SG550;
	case WEAPON_GLOCK18: return &g_GLOCK18;
	case WEAPON_HEGRENADE: return &g_HEGrenade;
	case WEAPON_KNIFE: return &g_Knife;
	case WEAPON_M249: return &g_M249;
	case WEAPON_M3: return &g_M3;
	case WEAPON_M4A1: return &g_M4A1;
	case WEAPON_MAC10: return &g_MAC10;
	case WEAPON_P228: return &g_P228;
	case WEAPON_P90: return &g_P90;
	case WEAPON_SCOUT: return &g_SCOUT;
	case WEAPON_TMP: return &g_TMP;
	case WEAPON_XM1014: return &g_XM1014;
	case WEAPON_GALIL: return &g_Galil;
	case WEAPON_FAMAS: return &g_Famas;

	}
	return NULL;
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

	pWeapon = GetWEAPONFromID( from->client.m_iId );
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
		pCurrent->m_flStartThrow = pfrom->fuser2;
		pCurrent->m_flReleaseThrow = pfrom->fuser3;
		pCurrent->m_iSwing = pfrom->iuser1;
		pCurrent->m_iWeaponState = pfrom->m_iWeaponState;
		pCurrent->m_flLastFire = pfrom->m_fAimedDamage;
	}

	if ( (int)from->client.vuser4[0] >= 0 )
	{
		pWeapon->m_iPrimaryAmmoType = (int)from->client.vuser4[0];
		if ( pWeapon->m_iPrimaryAmmoType < MAX_AMMO_TYPES )
			player.m_rgAmmo[pWeapon->m_iPrimaryAmmoType] = (int)from->client.vuser4[1];
		else
			pWeapon->m_iPrimaryAmmoType = 0;
	}
	else
		pWeapon->m_iPrimaryAmmoType = 0;

	g_iWeaponFlags = pWeapon->m_iWeaponState;
	player.random_seed = random_seed;
	player.m_afButtonLast = from->playerstate.oldbuttons;
	buttonsChanged = player.m_afButtonLast ^ cmd->buttons;
	player.m_afButtonPressed = buttonsChanged & cmd->buttons;
	player.m_afButtonReleased = buttonsChanged & ( ~cmd->buttons );

	player.pev->button = cmd->buttons;
	player.pev->velocity = from->client.velocity;
	player.pev->flags = from->client.flags;
	g_iPlayerFlags = player.pev->flags;
	player.pev->deadflag = from->client.deadflag;
	player.pev->waterlevel = from->client.waterlevel;
	g_iWaterLevel = player.pev->waterlevel;
	player.pev->maxspeed = from->client.maxspeed;
	player.pev->punchangle = from->client.punchangle;
	player.pev->fov = from->client.fov;
	player.pev->weaponanim = from->client.weaponanim;
	player.pev->viewmodel = from->client.viewmodel;
	player.m_flNextAttack = from->client.m_flNextAttack;

	g_flPlayerSpeed = player.pev->velocity.Length();
	g_vPlayerVelocity = player.pev->velocity;

	if ( gEngfuncs.GetLocalPlayer() )
	{
		player.pev->origin = from->client.origin;
		player.pev->v_angle = v_angles;
		player.pev->angles = gEngfuncs.GetLocalPlayer()->angles;
	}

	g_bHoldingKnife = false;
	int iUser3 = from->client.iuser3;
	player.m_bCanShoot = ( iUser3 & 1 ) != 0;
	g_iFreezeTimeOver = !( iUser3 & 2 );
	g_bInBombZone = ( iUser3 & 4 ) != 0;
	g_bHoldingShield = ( iUser3 & 8 ) != 0;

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

	if ( from->client.m_iId )
		player.m_pActiveItem = g_pWpns[from->client.m_iId];

	g_finalstate = to;
	if ( pWeapon->m_iId == WEAPON_KNIFE )
		g_bHoldingKnife = true;

	if ( player.pev->deadflag != ( DEAD_DISCARDBODY + 1 ) &&
		!CL_IsDead() && player.pev->viewmodel && !g_iUser1 )
	{
		if ( g_bHoldingShield && pWeapon->m_fInReload && ( player.pev->button & IN_ATTACK2 ) )
			player.m_flNextAttack = 0;

		if ( player.m_flNextAttack <= 0 )
			pWeapon->ItemPostFrame();
	}

	if ( g_runfuncs )
	{
		if ( to->client.health <= 0 && lasthealth > 0 )
			player.Killed( NULL, 0 );
		else if ( to->client.health > 0 && lasthealth <= 0 )
			player.Spawn();

		lasthealth = to->client.health;
	}

	to->client.m_iId = from->client.m_iId;
	if ( cmd->weaponselect && player.pev->deadflag != ( DEAD_DISCARDBODY + 1 ) )
	{
		if ( from->weapondata[cmd->weaponselect].m_iId == cmd->weaponselect )
		{
			CBasePlayerWeapon *pNew = g_pWpns[cmd->weaponselect];
			// Compare item addresses explicitly to retain the i386 operand order.
			if ( pNew && reinterpret_cast<uintptr_t>( pNew ) != reinterpret_cast<uintptr_t>( pWeapon ) )
			{
				if ( player.m_pActiveItem )
					player.m_pActiveItem->Holster();

				player.m_pLastItem = player.m_pActiveItem;
				player.m_pActiveItem = pNew;
				if ( player.m_pActiveItem )
					player.m_pActiveItem->Deploy();
				to->client.m_iId = cmd->weaponselect;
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
	to->client.iuser3 = iUser3;

	if ( g_runfuncs && ( HUD_GetWeaponAnim() != to->client.weaponanim || HUD_GetWeapon() != pWeapon->m_iId ) )
	{
		int body = 2;
		HUD_SendWeaponAnim( to->client.weaponanim, pWeapon->m_iId, body, 1 );
	}

	if ( pWeapon->m_iPrimaryAmmoType >= 0 && pWeapon->m_iPrimaryAmmoType < MAX_AMMO_TYPES )
	{
		to->client.vuser4[0] = pWeapon->m_iPrimaryAmmoType;
		to->client.vuser4[1] = player.m_rgAmmo[pWeapon->m_iPrimaryAmmoType];
	}
	else
	{
		to->client.vuser4[0] = -1;
		to->client.vuser4[1] = 0;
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
		pto->fuser2 = pCurrent->m_flStartThrow;
		pto->fuser3 = pCurrent->m_flReleaseThrow;
		pto->iuser1 = pCurrent->m_iSwing;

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
