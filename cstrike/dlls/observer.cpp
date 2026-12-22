//=========== (C) Copyright 1999 Valve, L.L.C. All rights reserved. ===========
//
// The copyright to the contents herein is the property of Valve, L.L.C.
// The contents may be used and/or copied only with the written permission of
// Valve, L.L.C., or in accordance with the terms and conditions stipulated in
// the agreement/contract under which the contents have been supplied.
//
// Purpose: Functionality for the observer chase camera
//
// $Workfile:     $
// $Date:         $
//
//-----------------------------------------------------------------------------
// $Log: $
//
// $NoKeywords: $

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "game.h"
#include "pm_shared.h"

extern int gmsgCrosshair;
extern int gmsgCurWeapon;
extern int gmsgSetFOV;
extern int gmsgStatusIcon;
extern int gmsgSpecHealth2;
extern int gmsgNVGToggle;

int GetForceCamera( void )
{
	if ( fadetoblack.value )
		return 2;

	int retVal = (int)CVAR_GET_FLOAT( "mp_forcechasecam" );
	if ( !retVal )
		retVal = (int)CVAR_GET_FLOAT( "mp_forcecamera" );

	return retVal;
}

CBaseEntity *CBasePlayer::Observer_IsValidTarget( int iPlayerIndex, bool bSameTeam )
{
	if ( iPlayerIndex > gpGlobals->maxClients )
		return NULL;
	if ( iPlayerIndex < 1 )
		return NULL;

	CBaseEntity *pEnt = UTIL_PlayerByIndex( iPlayerIndex );
	if ( !pEnt )
		return NULL;
	if ( pEnt == this )
		return NULL;
	if ( pEnt->has_disconnected )
		return NULL;
	if ( ((CBasePlayer *)pEnt)->IsObserver() || (pEnt->pev->effects & EF_NODRAW) )
		return NULL;
	if ( ((CBasePlayer *)pEnt)->m_iTeam == UNASSIGNED )
		return NULL;
	if ( bSameTeam && ((CBasePlayer *)pEnt)->m_iTeam != m_iTeam )
		return NULL;

	return pEnt;
}

// Transfer effects that belong to the player whose view we are following.
static void UpdateClientEffects( CBasePlayer *pObserver, int oldMode )
{
	bool clearProgress = false;
	bool clearBlindness = false;
	bool blindnessOk = !fadetoblack.value;
	bool clearNightvision = false;

	if ( oldMode == OBS_IN_EYE && pObserver->pev->iuser1 != OBS_IN_EYE )
	{
		clearProgress = true;
		clearBlindness = true;
		clearNightvision = true;
	}

	if ( pObserver->pev->iuser1 == OBS_IN_EYE )
	{
		clearProgress = true;
		clearBlindness = true;
		clearNightvision = true;

		if ( pObserver->m_hObserverTarget->IsPlayer() )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( ENTINDEX( pObserver->m_hObserverTarget->edict() ) );

			if ( pPlayer && pPlayer->m_progressStart && pPlayer->m_progressEnd > pPlayer->m_progressStart &&
				pPlayer->m_progressEnd > gpGlobals->time )
			{
				pObserver->SetProgressBarTime2( (int)(pPlayer->m_progressEnd - pPlayer->m_progressStart),
					gpGlobals->time - pPlayer->m_progressStart );
				clearProgress = false;
			}

			if ( blindnessOk && pPlayer && pPlayer->m_blindStartTime && pPlayer->m_blindFadeTime &&
				pPlayer->m_blindStartTime + pPlayer->m_blindHoldTime + pPlayer->m_blindFadeTime > gpGlobals->time )
			{
				clearBlindness = false;
				float fadeTime = pPlayer->m_blindFadeTime;
				float holdTime = pPlayer->m_blindStartTime + pPlayer->m_blindHoldTime - gpGlobals->time;
				int alpha = pPlayer->m_blindAlpha;
				if ( !(holdTime > 0) )
				{
					holdTime = 0;
					float percentRemaining = (pPlayer->m_blindStartTime + pPlayer->m_blindHoldTime + pPlayer->m_blindFadeTime - gpGlobals->time) / pPlayer->m_blindFadeTime;
					alpha *= percentRemaining;
					fadeTime *= percentRemaining;
				}
				UTIL_ScreenFade( pObserver, Vector( 255, 255, 255 ), fadeTime, holdTime, alpha, 0 );
			}

			clearNightvision = false;
			if ( pObserver->m_bNightVisionOn != pPlayer->m_bNightVisionOn )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pObserver->pev );
					WRITE_BYTE( pPlayer->m_bNightVisionOn );
				MESSAGE_END();
				pObserver->m_bNightVisionOn = pPlayer->m_bNightVisionOn;
			}
		}
	}

	if ( clearProgress )
		pObserver->SetProgressBarTime( 0 );
	if ( clearBlindness && blindnessOk )
		UTIL_ScreenFade( pObserver, Vector( 0, 0, 0 ), 0.001, 0, 0, 0 );
	if ( clearNightvision )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgNVGToggle, NULL, pObserver->pev );
			WRITE_BYTE( 0 );
		MESSAGE_END();
		pObserver->m_bNightVisionOn = false;
	}
}

void CBasePlayer::Observer_FindNextPlayer( bool bReverse, const char *name )
{
	if ( m_flNextFollowTime && m_flNextFollowTime > gpGlobals->time )
		return;
	m_flNextFollowTime = gpGlobals->time + 0.25;

	int iStart;
	if ( m_hObserverTarget )
		iStart = ENTINDEX( m_hObserverTarget->edict() );
	else
		iStart = ENTINDEX( edict() );
	int iCurrent = iStart;
	m_hObserverTarget = NULL;
	int iDir = bReverse ? -1 : 1;

	bool bForceSameTeam = GetForceCamera() != 0 && m_iTeam != SPECTATOR;
	do
	{
		iCurrent += iDir;
		if ( iCurrent > gpGlobals->maxClients )
			iCurrent = 1;
		else if ( iCurrent < 1 )
			iCurrent = gpGlobals->maxClients;

		m_hObserverTarget = Observer_IsValidTarget( iCurrent, bForceSameTeam );
		if ( m_hObserverTarget )
		{
			if ( !name )
				break;

			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( ENTINDEX( m_hObserverTarget->edict() ) );
			if ( !strcmp( name, STRING( pPlayer->pev->netname ) ) )
				break;
		}
	}
	while ( iCurrent != iStart );

	if ( m_hObserverTarget )
	{
		UTIL_SetOrigin( pev, m_hObserverTarget->pev->origin );
		MESSAGE_BEGIN( MSG_ONE, gmsgSpecHealth2, NULL, pev );
			WRITE_BYTE( m_hObserverTarget->pev->health > 0 ? (int)m_hObserverTarget->pev->health : 0 );
			WRITE_BYTE( ENTINDEX( m_hObserverTarget->edict() ) );
		MESSAGE_END();

		if ( pev->iuser1 != OBS_ROAMING )
			pev->iuser2 = ENTINDEX( m_hObserverTarget->edict() );

		UpdateClientEffects( this, pev->iuser1 );
	}
}

void CBasePlayer::Observer_HandleButtons( void )
{
	if ( m_flNextObserverInput > gpGlobals->time )
		return;

	if ( m_afButtonPressed & IN_JUMP )
	{
		if ( pev->iuser1 == OBS_CHASE_LOCKED )
			Observer_SetMode( OBS_IN_EYE );
		else if ( pev->iuser1 == OBS_CHASE_FREE )
			Observer_SetMode( OBS_IN_EYE );
		else if ( pev->iuser1 == OBS_IN_EYE )
			Observer_SetMode( OBS_ROAMING );
		else if ( pev->iuser1 == OBS_ROAMING )
			Observer_SetMode( OBS_MAP_FREE );
		else if ( pev->iuser1 == OBS_MAP_FREE )
			Observer_SetMode( OBS_MAP_CHASE );
		else if ( m_bObserverAutoDirector )
			Observer_SetMode( OBS_CHASE_LOCKED );
		else
			Observer_SetMode( OBS_CHASE_FREE );

		m_flNextObserverInput = gpGlobals->time + 0.2;
	}

	if ( m_afButtonPressed & IN_ATTACK )
	{
		Observer_FindNextPlayer( false, NULL );
		m_flNextObserverInput = gpGlobals->time + 0.2;
	}

	if ( m_afButtonPressed & IN_ATTACK2 )
	{
		Observer_FindNextPlayer( true, NULL );
		m_flNextObserverInput = gpGlobals->time + 0.2;
	}
}

void CBasePlayer::Observer_CheckTarget( void )
{
	if ( pev->iuser1 == OBS_ROAMING && !m_bWasFollowing )
		return;

	if ( m_bWasFollowing )
	{
		Observer_FindNextPlayer( false, NULL );
		if ( m_hObserverTarget )
			Observer_SetMode( m_iObserverLastMode );

		return;
	}

	if ( !m_hObserverTarget )
	{
		Observer_FindNextPlayer( false, NULL );
		if ( !m_hObserverTarget )
		{
			int lastMode = pev->iuser1;
			Observer_SetMode( OBS_ROAMING );
			m_iObserverLastMode = lastMode;
			return;
		}
	}

	CBasePlayer *target = (CBasePlayer *)UTIL_PlayerByIndex( ENTINDEX( m_hObserverTarget->edict() ) );
	if ( !target )
	{
		Observer_FindNextPlayer( false, NULL );
		return;
	}

	if ( target->pev->deadflag == DEAD_RESPAWNABLE || target->pev->effects & EF_NODRAW )
	{
		Observer_FindNextPlayer( false, NULL );
		return;
	}

	if ( target->pev->deadflag == DEAD_DEAD && gpGlobals->time > target->m_fDeadTime + 2 )
	{
		Observer_FindNextPlayer( false, NULL );
		if ( !m_hObserverTarget )
		{
			int lastMode = pev->iuser1;
			Observer_SetMode( OBS_ROAMING );
			m_iObserverLastMode = lastMode;
			m_bWasFollowing = true;
		}
	}
}

void CBasePlayer::Observer_CheckProperties( void )
{
	if ( pev->iuser1 == OBS_IN_EYE && m_hObserverTarget )
	{
		CBasePlayer *target = (CBasePlayer *)UTIL_PlayerByIndex( ENTINDEX( m_hObserverTarget->edict() ) );
		if ( !target )
			return;

		int weapon = target->m_pActiveItem ? target->m_pActiveItem->m_iId : 0;
		if ( m_iFOV != target->m_iFOV || m_iObserverWeapon != weapon )
		{
			m_iFOV = target->m_iFOV;
			m_iClientFOV = m_iFOV;

			MESSAGE_BEGIN( MSG_ONE, gmsgSetFOV, NULL, pev );
				WRITE_BYTE( m_iFOV );
			MESSAGE_END();

			m_iObserverWeapon = weapon;
			MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
				WRITE_BYTE( 1 );
				WRITE_BYTE( m_iObserverWeapon );
				WRITE_BYTE( 0 );
			MESSAGE_END();
		}

		int targetBombState = 0;
		if ( target->m_bHasC4 )
		{
			if ( target->m_signals.GetState() & SIGNAL_BOMB )
				targetBombState = 2;
			else
				targetBombState = 1;
		}
		if ( m_iObserverC4State != targetBombState )
		{
			m_iObserverC4State = targetBombState;
			if ( m_iObserverC4State )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
					WRITE_BYTE( m_iObserverC4State );
					WRITE_STRING( "c4" );
					WRITE_BYTE( 0 );
					WRITE_BYTE( 160 );
					WRITE_BYTE( 0 );
				MESSAGE_END();
			}
			else
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
					WRITE_BYTE( 0 );
					WRITE_STRING( "c4" );
				MESSAGE_END();
			}
		}

		if ( m_bObserverHasDefuser != target->m_bHasDefuser )
		{
			m_bObserverHasDefuser = target->m_bHasDefuser;
			if ( m_bObserverHasDefuser )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
					WRITE_BYTE( 1 );
					WRITE_STRING( "defuser" );
					WRITE_BYTE( 0 );
					WRITE_BYTE( 160 );
					WRITE_BYTE( 0 );
				MESSAGE_END();
			}
			else
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
					WRITE_BYTE( 0 );
					WRITE_STRING( "defuser" );
				MESSAGE_END();
			}
		}
	}
	else
	{
		m_iFOV = 90;
		if ( m_iObserverWeapon )
		{
			m_iObserverWeapon = 0;
			MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
				WRITE_BYTE( 1 );
				WRITE_BYTE( m_iObserverWeapon );
				WRITE_BYTE( 0 );
			MESSAGE_END();
		}
		if ( m_iObserverC4State )
		{
			m_iObserverC4State = 0;
			MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
				WRITE_BYTE( 0 );
				WRITE_STRING( "c4" );
			MESSAGE_END();
		}
		if ( m_bObserverHasDefuser )
		{
			m_bObserverHasDefuser = false;
			MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pev );
				WRITE_BYTE( 0 );
				WRITE_STRING( "defuser" );
			MESSAGE_END();
		}
	}
}

void CBasePlayer::Observer_SetMode( int iMode )
{
	if ( iMode == pev->iuser1 )
		return;

	int forcecamera = GetForceCamera();
	if ( iMode < OBS_CHASE_LOCKED || iMode > OBS_MAP_CHASE )
		iMode = OBS_IN_EYE;

	int oldMode = pev->iuser1;
	if ( m_iTeam != SPECTATOR )
	{
		if ( forcecamera == 1 && iMode == OBS_ROAMING )
			iMode = OBS_MAP_FREE;
		else if ( forcecamera == 2 )
			iMode = OBS_IN_EYE;
	}

	if ( m_hObserverTarget )
	{
		CBaseEntity *pEnt = m_hObserverTarget;
		if ( pEnt == this || pEnt == NULL )
			m_hObserverTarget = NULL;
		else if ( pEnt->has_disconnected )
			m_hObserverTarget = NULL;
		else if ( ((CBasePlayer *)pEnt)->IsObserver() || (pEnt->pev->effects & EF_NODRAW) )
			m_hObserverTarget = NULL;
		else if ( forcecamera && ((CBasePlayer *)pEnt)->m_iTeam != m_iTeam )
			m_hObserverTarget = NULL;
	}

	pev->iuser1 = iMode;
	if ( iMode != OBS_ROAMING && !m_hObserverTarget )
	{
		Observer_FindNextPlayer( false, NULL );
		if ( !m_hObserverTarget )
		{
			ClientPrint( pev, HUD_PRINTCENTER, "#Spec_NoTarget" );
			pev->iuser1 = OBS_ROAMING;
		}
	}

	if ( pev->iuser1 == OBS_ROAMING )
		pev->iuser2 = 0;
	else
		pev->iuser2 = ENTINDEX( m_hObserverTarget->edict() );
	pev->iuser3 = 0;

	if ( m_hObserverTarget )
		UTIL_SetOrigin( pev, m_hObserverTarget->pev->origin );

	MESSAGE_BEGIN( MSG_ONE, gmsgCrosshair, NULL, pev );
		if ( iMode == OBS_ROAMING )
			WRITE_BYTE( 1 );
		else
			WRITE_BYTE( 0 );
	MESSAGE_END();

	UpdateClientEffects( this, oldMode );
	char modemsg[16];
	sprintf( modemsg, "#Spec_Mode%i", pev->iuser1 );
	ClientPrint( pev, HUD_PRINTCENTER, modemsg );

	m_iObserverLastMode = iMode;
	m_bWasFollowing = false;
}
