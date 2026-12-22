#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "cs_bot.h"
#include "hostage.h"

void CCSBot::Upkeep( void )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsLearningMap() || !IsAlive() )
		return;

	if ( IsRapidFiring() )
		TogglePrimaryAttack();

	if ( IsAimingAtEnemy() )
	{
		UpdateAimOffset();
		if ( m_enemy )
		{
			float feetOffset = pev->origin.z - GetFeetZ();
			if ( IsEnemyVisible() )
			{
				if ( GetProfile()->GetSkill() > 0.5f )
				{
					const float k = 3.0f;
					m_aimSpot = m_enemy->pev->origin + k * g_flBotCommandInterval * (m_enemy->pev->velocity - pev->velocity);
				}
				else
				{
					m_aimSpot = m_enemy->pev->origin;
				}

				const float sharpshooter = 0.8f;
				bool aimBlocked = false;
				if ( IsUsingAWP() || IsUsingShotgun() || IsUsingMachinegun() ||
					 GetProfile()->GetSkill() < sharpshooter ||
					 (IsActiveWeaponRecoilHigh() && !IsUsingPistol() && !IsUsingSniperRifle()) )
				{
					if ( IsEnemyPartVisible( CHEST ) )
						m_aimSpot.z -= 0.25f * feetOffset;
					else
						aimBlocked = true;
				}
				else
				{
					if ( !IsEnemyPartVisible( HEAD ) )
						aimBlocked = true;
				}

				if ( aimBlocked )
				{
					if ( IsEnemyPartVisible( CHEST ) )
						m_aimSpot.z -= 0.5f * feetOffset;
					else if ( IsEnemyPartVisible( HEAD ) )
					{
						// The aim point is already at head height.
					}
					else if ( IsEnemyPartVisible( LEFT_SIDE ) )
					{
						Vector2D to = (m_enemy->pev->origin - pev->origin).Make2D();
						to.NormalizeInPlace();

						Vector2D perp( -to.y, to.x );
						m_aimSpot.x += HalfHumanWidth * perp.x;
						m_aimSpot.y += HalfHumanWidth * perp.y;
						m_aimSpot.z -= 0.5f * feetOffset;
					}
					else if ( IsEnemyPartVisible( RIGHT_SIDE ) )
					{
						Vector2D to = (m_enemy->pev->origin - pev->origin).Make2D();
						to.NormalizeInPlace();

						Vector2D perp( -to.y, to.x );
						m_aimSpot.x -= HalfHumanWidth * perp.x;
						m_aimSpot.y -= HalfHumanWidth * perp.y;
						m_aimSpot.z -= 0.5f * feetOffset;
					}
					else
						m_aimSpot.z -= 2.0f * feetOffset;
				}
			}
			else
			{
				m_aimSpot = m_lastEnemyPosition;
			}

			m_aimSpot.x += m_aimOffset.x;
			m_aimSpot.y += m_aimOffset.y;
			m_aimSpot.z += m_aimOffset.z;
			Vector toEnemy = m_aimSpot - pev->origin;
			Vector idealAngle = UTIL_VecToAngles( toEnemy );
			SetLookAngles( idealAngle.y, 360.0f - idealAngle.x );
		}
	}
	else
	{
		if ( m_lookAtSpotClearIfClose )
		{
			const float tooCloseRange = 100.0f;
			if ( (m_lookAtSpot - pev->origin).IsLengthLessThan( tooCloseRange ) )
				m_lookAtSpotState = NOT_LOOKING_AT_SPOT;
		}

		switch ( m_lookAtSpotState )
		{
		case NOT_LOOKING_AT_SPOT:
			SetLookAngles( m_lookAheadAngle, 0.0f );
			break;

		case LOOK_TOWARDS_SPOT:
			UpdateLookAt();
			if ( IsLookingAtPosition( &m_lookAtSpot, m_lookAtSpotAngleTolerance ) )
			{
				m_lookAtSpotState = LOOK_AT_SPOT;
				m_lookAtSpotTimestamp = gpGlobals->time;
			}
			break;

		case LOOK_AT_SPOT:
			UpdateLookAt();
			if ( m_lookAtSpotDuration >= 0.0f && gpGlobals->time - m_lookAtSpotTimestamp > m_lookAtSpotDuration )
				m_lookAtSpotState = NOT_LOOKING_AT_SPOT;
			break;
		}

		float driftAmplitude = (IsUsingSniperRifle() && IsUsingScope()) ? 0.5f : 2.0f;
		m_lookYaw += driftAmplitude * BotCOS( 33.0f * gpGlobals->time );
		m_lookPitch += driftAmplitude * BotSIN( 13.0f * gpGlobals->time );
	}

	UpdateLookAngles();
}

void CCSBot::Update( void )
{
	CCSBotManager *ctrl = TheCSBots();

	if ( ctrl->IsAnalysisRequested() && m_processMode == PROCESS_NORMAL )
	{
		ctrl->AckAnalysisRequest();
		StartAnalyzeAlphaProcess();
	}

	switch ( m_processMode )
	{
	case PROCESS_LEARN:
		UpdateLearnProcess();
		return;

	case PROCESS_ANALYZE_ALPHA:
		UpdateAnalyzeAlphaProcess();
		return;

	case PROCESS_ANALYZE_BETA:
		UpdateAnalyzeBetaProcess();
		return;

	case PROCESS_SAVE:
		UpdateSaveProcess();
		return;
	}

	GetChatter()->Update();

	if ( m_voiceFeedbackEndTimestamp != 0.0f &&
		 (gpGlobals->time >= m_voiceFeedbackEndTimestamp || gpGlobals->time < m_voiceFeedbackStartTimestamp) )
		EndVoiceFeedback( false );

	if ( !IsAlive() )
	{
		m_diedLastRound = true;
		BotDeathThink();
		return;
	}

	if ( (cv_bot_traceview.value == 100 && IsLocalPlayerWatchingMe()) || cv_bot_traceview.value == 101 )
	{
		UTIL_MakeVectors( pev->v_angle + pev->punchangle );
		Vector vecAiming;
		vecAiming = gpGlobals->v_forward;
		Vector vecSrc = GetGunPosition();

		if ( !IsFriendInLineOfFire() )
		{
			if ( m_iTeam == TERRORIST )
				UTIL_DrawBeamPoints( vecSrc, vecSrc + 2000.0f * vecAiming, 1, 255, 0, 0 );
			else
				UTIL_DrawBeamPoints( vecSrc, vecSrc + 2000.0f * vecAiming, 1, 0, 50, 255 );
		}
	}

	if ( (cv_bot_traceview.value == 2 && IsLocalPlayerWatchingMe()) || cv_bot_traceview.value == 3 )
		DrawApproachPoints();

	if ( (cv_bot_traceview.value == 4 && IsLocalPlayerWatchingMe()) || cv_bot_traceview.value == 5 )
	{
		if ( m_spotEncounter )
		{
			UTIL_DrawBeamPoints( m_spotEncounter->path.from, m_spotEncounter->path.to, 3, 0, 0, 255 );

			Vector dir = m_spotEncounter->path.to - m_spotEncounter->path.from;
			float length = dir.NormalizeInPlace();

			const SpotOrder *order;
			Vector along;
			for ( SpotOrderList::const_iterator iter = m_spotEncounter->spotList.begin(); iter != m_spotEncounter->spotList.end(); ++iter )
			{
				order = &(*iter);
				along = m_spotEncounter->path.from + (order->t * length) * dir;
				UTIL_DrawBeamPoints( along, *order->spot->GetPosition(), 3, 0, 255, 255 );
			}
		}
	}

	if ( cv_bot_traceview.value == 1 && IsLocalPlayerWatchingMe() )
	{
		Vector from = *GetEyePosition();
		const float size = 50.0f;
		Vector arrow( size * cos( M_PI * m_lookAheadAngle / 180.0 ), size * sin( M_PI * m_lookAheadAngle / 180.0 ), 0.0f );
		UTIL_DrawBeamPoints( from, from + arrow, 1, 0, 255, 255 );
	}

	if ( cv_bot_stop.value )
		return;

	StuckCheck();

	const float rememberNoiseDuration = 20.0f;
	if ( m_noiseTimestamp > 0 && gpGlobals->time - m_noiseTimestamp > rememberNoiseDuration )
		ForgetNoise();

	if ( !m_currentArea || !m_currentArea->Contains( &pev->origin ) )
		m_currentArea = TheNavAreaGrid.GetNavArea( &pev->origin );

	if ( m_currentArea && m_currentArea != m_lastKnownArea )
	{
		m_lastKnownArea = m_currentArea;
		m_lastKnownArea->SetClearedTimestamp( m_iTeam - 1 );
	}

	const float recomputeApproachPointTolerance = 50.0f;
	if ( (m_approachPointViewPosition - pev->origin).IsLengthGreaterThan( recomputeApproachPointTolerance ) )
	{
		ComputeApproachPoints();
		m_approachPointViewPosition = pev->origin;
	}

	if ( cv_bot_show_nav.value > 0 && m_lastKnownArea )
		m_lastKnownArea->DrawConnectedAreas();

	if ( IsBlind() )
	{
		if ( !IsAtHidingSpot() )
		{
			switch ( m_blindMoveDir )
			{
			case FORWARD: MoveForward(); break;
			case BACKWARD: MoveBackward(); break;
			case LEFT: StrafeLeft(); break;
			case RIGHT: StrafeRight(); break;
			default: Crouch(); break;
			}
		}

		if ( m_blindFire )
			PrimaryAttack();
		return;
	}

	UpdateReactionQueue();
	CBasePlayer *threat = GetRecognizedEnemy();
	if ( threat )
	{
		AdjustSafeTime();

		const float selfDefenseRange = 750.0f;
		if ( IsUsingGrenade() )
		{
			ThrowGrenade( &threat->pev->origin );
		}
		else if ( GetDisposition() == IGNORE_ENEMIES )
		{
			SetEnemy( threat );
			m_isEnemyVisible = true;
		}
		else if ( GetDisposition() == ENGAGE_AND_INVESTIGATE ||
				  GetDisposition() == OPPORTUNITY_FIRE ||
				  IsPlayerLookingAtMe( threat ) ||
				  (pev->origin - threat->pev->origin).IsLengthLessThan( selfDefenseRange ) )
		{
			if ( !m_enemy || GetEnemy() != threat || !IsAttacking() )
			{
				if ( IsUsingKnife() && IsHiding() )
				{
					const float knifeAttackRange = 250.0f;
					if ( (pev->origin - threat->pev->origin).IsLengthLessThan( knifeAttackRange ) )
						Attack( threat );
				}
				else
				{
					Attack( threat );
				}
			}
		}
		else
		{
			SetEnemy( threat );
			m_isEnemyVisible = true;
		}

		if ( GetDisposition() != IGNORE_ENEMIES )
		{
			const float recentAttackDuration = 1.0f;
			if ( !IsAttacking() && GetTimeSinceAttacked() < recentAttackDuration )
			{
				Attack( threat );
				PrintIfWatched( "Ouch! Retaliating!\n" );
			}
		}

		ctrl->SetLastSeenEnemyTimestamp();
	}

	if ( m_enemy )
	{
		if ( IsAwareOfEnemyDeath() )
		{
			m_enemy = NULL;
			m_isEnemyVisible = false;
		}
		else
		{
			if ( IsVisible( GetEnemy(), false, &m_visibleEnemyParts ) )
			{
				m_isEnemyVisible = true;
				m_lastSawEnemyTimestamp = gpGlobals->time;
				m_lastEnemyPosition = m_enemy->pev->origin;
			}
			else
				m_isEnemyVisible = false;

			if ( m_enemy->IsAlive() )
			{
				m_enemyDeathTimestamp = 0.0f;
				m_isLastEnemyDead = false;
			}
			else if ( GetEnemyDeathTimestamp() == 0.0f )
			{
				m_enemyDeathTimestamp = gpGlobals->time;
				m_isLastEnemyDead = true;
			}
		}
	}
	else
		m_isEnemyVisible = false;

	const float seenRecentTime = 3.0f;
	if ( m_enemy && GetTimeSinceLastSawEnemy() < seenRecentTime )
		AimAtEnemy();
	else
		StopAiming();

	if ( GetDisposition() == IGNORE_ENEMIES )
		FireWeaponAtEnemy();

	if ( IsEndOfSafeTime() && IsUsingGrenade() && (IsWellPastSafe() || !IsUsingHEGrenade()) && !IsThrowingGrenade() )
	{
		Vector target;
		if ( FindGrenadeTossPathTarget( &target ) )
			ThrowGrenade( &target );
	}

	if ( IsUsingGrenade() )
	{
		bool doToss = false;
		if ( m_isWaitingToTossGrenade )
		{
			if ( m_tossGrenadeTimer.IsElapsed() )
				doToss = true;
			else if ( m_lookAtSpotState == LOOK_AT_SPOT )
				doToss = true;
		}

		if ( doToss )
		{
			ClearPrimaryAttack();
			m_isWaitingToTossGrenade = false;
		}
		else
			PrimaryAttack();
	}
	else
		m_isWaitingToTossGrenade = false;

	if ( IsHunting() && IsWellPastSafe() && IsUsingGrenade() )
		EquipBestWeapon( true );

	if ( !IsSafe() && !IsUsingGrenade() && IsActiveWeaponOutOfAmmo() )
		EquipBestWeapon();

	if ( !IsSafe() && !IsUsingGrenade() && IsUsingKnife() && !IsEscapingFromBomb() )
		EquipBestWeapon();

	const float safeRearmTime = 5.0f;
	if ( !IsActiveWeaponReloading() && IsUsingPistol() && !IsPrimaryWeaponEmpty() && GetTimeSinceLastSawEnemy() > safeRearmTime )
		EquipBestWeapon();

	ReloadCheck();
	SilencerCheck();
	RespondToRadioCommands();

	const float avoidTime = 0.33f;
	if ( gpGlobals->time - m_avoidTimestamp < avoidTime && m_avoid )
		StrafeAwayFromPosition( &m_avoid->pev->origin );
	else
		m_avoid = NULL;

	if ( m_isJumpCrouching )
	{
		const float duration = 0.75f;
		float crouchDelayTime = 0.05f;
		float standUpTime = 0.6f;

		float elapsed = gpGlobals->time - m_jumpCrouchTimestamp;
		if ( elapsed > crouchDelayTime && elapsed < standUpTime )
			Crouch();
		if ( elapsed >= standUpTime )
			StandUp();
		if ( elapsed > duration )
			m_isJumpCrouching = false;
	}

	if ( !IsAtHidingSpot() && !IsAttacking() && IsUsingSniperRifle() && IsUsingScope() )
		SecondaryAttack();

	UpdatePeripheralVision();

	if ( m_bomber )
		GetChatter()->SpottedBomber( GetBomber() );

	if ( CanSeeLooseBomb() )
		GetChatter()->SpottedLooseBomb( ctrl->GetLooseBomb() );

	switch ( ctrl->GetScenario() )
	{
	case CCSBotManager::SCENARIO_DEFUSE_BOMB:
	{
		float gonnaBlowTime = 8.0f - 2.0f * GetProfile()->GetAggression();
		if ( m_bHasDefuser )
			gonnaBlowTime *= 0.66f;

		if ( !IsEscapingFromBomb() && ctrl->IsBombPlanted() && GetGameState()->IsPlantedBombLocationKnown() &&
			 ctrl->GetBombTimeLeft() < gonnaBlowTime && !IsDefusingBomb() && !IsAttacking() )
		{
			EscapeFromBomb();
		}
		break;
	}

	case CCSBotManager::SCENARIO_RESCUE_HOSTAGES:
	{
		if ( m_iTeam == CT )
			UpdateHostageEscortCount();
		else
		{
			unsigned char status = GetGameState()->ValidateHostagePositions();
			if ( status & CSGameState::HOSTAGES_ALL_GONE )
			{
				GetChatter()->HostagesTaken();
				Idle();
			}
			else if ( status & CSGameState::HOSTAGE_GONE )
			{
				GetGameState()->HostageWasTaken();
				Idle();
			}
		}
		break;
	}
	}

	const float earliestAutoFollowTime = 5.0f;
	const float minAutoFollowTeamwork = 0.4f;
	if ( ctrl->GetElapsedRoundTime() > earliestAutoFollowTime && GetProfile()->GetTeamwork() > minAutoFollowTeamwork &&
		 CanAutoFollow() && !IsBusy() && !IsFollowing() && !GetGameState()->IsAtPlantedBombsite() )
	{
		if ( GetProfile()->GetTeamwork() > RANDOM_FLOAT( 0, 1 ) )
		{
			CBasePlayer *leader = GetClosestVisibleHumanFriend();
			if ( leader && leader->IsAutoFollowAllowed() )
			{
				const float maxFollowCount = 2;
				if ( GetBotFollowCount( leader ) < maxFollowCount )
				{
					const float autoFollowRange = 300.0f;
					if ( (leader->pev->origin - pev->origin).IsLengthLessThan( autoFollowRange ) )
					{
						CNavArea *leaderArea = TheNavAreaGrid.GetNavArea( &leader->pev->origin );
						if ( leaderArea )
						{
							PathCost pc( this, FASTEST_ROUTE );
							float travelRange = NavAreaTravelDistance( GetLastKnownArea(), leaderArea, pc );
							if ( travelRange < autoFollowRange )
							{
								Follow( leader );
								PrintIfWatched( "Auto-Following %s\n", STRING( leader->pev->netname ) );
								if ( static_cast<CHalfLifeMultiplay *>( g_pGameRules )->IsCareer() )
									GetChatter()->Say( "FollowingCommander", 10.0f );
								else
									GetChatter()->Say( "FollowingSir", 10.0f );
							}
						}
					}
				}
			}
		}
		else
			m_allowAutoFollowTime = gpGlobals->time + 15.0f + 30.0f * (1.0f - GetProfile()->GetTeamwork());
	}

	if ( IsFollowing() )
	{
		CBaseEntity *leader = m_leader;
		if ( !leader || !leader->IsAlive() )
			StopFollowing();

		const float highTeamwork = 0.85f;
		if ( GetProfile()->GetTeamwork() < highTeamwork )
		{
			float minFollowDuration = 15.0f + 40.0f * GetProfile()->GetTeamwork();
			if ( GetFollowDuration() > minFollowDuration )
			{
				StopFollowing();
				PrintIfWatched( "Stopping following - bored\n" );
			}
		}
	}

	if ( !IsFollowing() && GetMorale() < NEUTRAL )
	{
		if ( IsSafe() && GetSafeTimeRemaining() < 2.0f && IsHunting() )
		{
			const float campChance = -40.0f * GetMorale();
			if ( campChance > RANDOM_FLOAT( 0, 100 ) )
			{
				if ( ctrl->IsOnOffense( this ) || !ctrl->IsDefenseRushing() )
				{
					SetDisposition( OPPORTUNITY_FIRE );
					Hide( GetLastKnownArea(), RANDOM_FLOAT( 3.0f, 15.0f ) );
					GetChatter()->Say( "WaitingHere" );
				}
			}
		}
	}

	if ( m_isAttacking )
		m_attackState.OnUpdate( this );
	else
		m_state->OnUpdate( this );

	if ( IsThrowingGrenade() )
	{
		ResetStuckMonitor();
		ClearMovement();
	}

	if ( IsReloading() && !IsEnemyVisible() )
	{
		ResetStuckMonitor();
		ClearMovement();
	}

	if ( !IsAttacking() && m_inhibitWaitingForHostageTimer.IsElapsed() )
	{
		const float waitForHostageRange = 500.0f;
		if ( GetTask() == RESCUE_HOSTAGES && GetRangeToFarthestEscortedHostage() > waitForHostageRange )
		{
			if ( !m_isWaitingForHostage )
			{
				m_isWaitingForHostage = true;
				m_waitForHostageTimer.Start( 10.0f );
			}
			else if ( m_waitForHostageTimer.IsElapsed() )
			{
				m_isWaitingForHostage = false;
				m_inhibitWaitingForHostageTimer.Start( 3.0f );
			}
			else
			{
				ResetStuckMonitor();
				ClearMovement();
			}
		}
	}

	m_wasSafe = IsSafe();
}
