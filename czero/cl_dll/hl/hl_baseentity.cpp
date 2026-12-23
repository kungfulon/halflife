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

// Client-side entity definitions for prediction. Server-only callbacks are inert here.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "nodes.h"
#include "soundent.h"
#include "skill.h"
#include "triggers.h"

const Vector g_vecZero = Vector( 0, 0, 0 );
int gmsgWeapPickup = 0;
int gmsgBarTime = 0;
enginefuncs_t g_engfuncs;
globalvars_t *gpGlobals;
ItemInfo CBasePlayerItem::ItemInfoArray[MAX_WEAPONS];

extern Vector PGetGunPosition( Vector vOrigin );

void EMIT_SOUND_DYN( edict_t *entity, int channel, const char *sample, float volume, float attenuation, int flags, int pitch ) { }

int CBaseEntity::TakeHealth( float flHealth, int bitsDamageType ) { return 1; }
int CBaseEntity::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) { return 1; }
CBaseEntity *CBaseEntity::GetNextTarget( void ) { return NULL; }
int CBaseEntity::Save( CSave & ) { return 1; }
int CBaseEntity::Restore( CRestore & ) { return 1; }
void CBaseEntity::SetObjectCollisionBox( void ) { }
int CBaseEntity::Intersects( CBaseEntity * ) { return 0; }
void CBaseEntity::MakeDormant( void ) { }
int CBaseEntity::IsDormant( void ) { return 0; }
BOOL CBaseEntity::IsInWorld( void ) { return TRUE; }
int CBaseEntity::ShouldToggle( USE_TYPE useType, BOOL currentState ) { return 0; }
int CBaseEntity::DamageDecal( int ) { return -1; }
CBaseEntity *CBaseEntity::Create( char *, const Vector &, const Vector &, edict_t * ) { return NULL; }
void CBaseEntity::SUB_Remove( void ) { }
void CBasePlayer::UpdateShieldCrosshair( bool draw ) { }

void CBaseDelay::KeyValue( KeyValueData_s * ) { }
int CBaseDelay::Restore( CRestore & ) { return 1; }
int CBaseDelay::Save( CSave & ) { return 1; }

int CBaseAnimating::Restore( CRestore & ) { return 1; }
int CBaseAnimating::Save( CSave & ) { return 1; }

edict_t *DBG_EntOfVars( const entvars_t *pev ) { return NULL; }
void DBG_AssertFunction( BOOL fExpr, const char *szExpr, const char *szFile, int szLine, const char *szMessage ) { }

void UTIL_PrecacheOther( const char *szClassname ) { }
void UTIL_BloodDrips( const Vector &origin, const Vector &direction, int color, int amount ) { }
void UTIL_DecalTrace( TraceResult *pTrace, int decalNumber ) { }
void UTIL_GunshotDecalTrace( TraceResult *pTrace, int decalNumber ) { }
BOOL UTIL_IsValidEntity( edict_t *pent ) { return TRUE; }
void UTIL_SetOrigin( entvars_t *, const Vector &org ) { }
void UTIL_LogPrintf( char *, ... ) { }
void UTIL_ClientPrintAll( int, const char *, const char *, const char *, const char *, const char * ) { }
void ClientPrint( entvars_t *client, int msg_dest, const char *msg_name, const char *param1, const char *param2, const char *param3, const char *param4 ) { }
float TEXTURETYPE_PlaySound( TraceResult *ptr, Vector vecSrc, Vector vecEnd, int iBulletType ) { return 0; }
void UTIL_TraceHull( const Vector &vecStart, const Vector &vecEnd, IGNORE_MONSTERS igmon, int hullNumber, edict_t *pentIgnore, TraceResult *ptr ) { }
void UTIL_HudMessageAll( const hudtextparms_t &textparms, const char *pMessage ) { }

int CBaseToggle::Restore( CRestore & ) { return 1; }
int CBaseToggle::Save( CSave & ) { return 1; }
void CBaseToggle::KeyValue( KeyValueData_s * ) { }
CBaseToggle::CBaseToggle() { }

void CTriggerUseTool::FireUseTarget( CBaseEntity *, CBaseEntity *, USE_TYPE, float ) { }
BOOL CTriggerUseTool::IsPlayerInPosition( void ) { return TRUE; }
BOOL CTriggerUseTool::IsPlayerInPositionUsingProperTool( void ) { return TRUE; }

void CGrenade::BounceSound( void ) { }
void CGrenade::Explode( Vector, Vector ) { }
void CGrenade::Explode( TraceResult *, int ) { }
void CGrenade::Killed( entvars_t *, int ) { }
void CGrenade::Spawn( void ) { }
CGrenade *CGrenade::ShootTimed( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, float damage, int throwerClasstype ) { return NULL; }
CGrenade *CGrenade::ShootContact( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity ) { return NULL; }
void CGrenade::DetonateUse( CBaseEntity *, CBaseEntity *, USE_TYPE, float ) { }
CGrenade *CGrenade::ShootTimed2( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, int iTeam, unsigned short usEvent ) { return NULL; }
CGrenade *CGrenade::ShootSmokeGrenade( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, unsigned short usEvent ) { return NULL; }

void CGrenade::Use( CBaseEntity *, CBaseEntity *, USE_TYPE, float ) { }
int CGrenade::Restore( CRestore & ) { return 1; }
int CGrenade::Save( CSave & ) { return 1; }

skilldata_t gSkillData;

void UTIL_Remove( CBaseEntity *pEntity ) { }
void UTIL_SetSize( entvars_t *, const Vector &min, const Vector &max ) { }
CBaseEntity *UTIL_FindEntityInSphere( CBaseEntity *pStartEntity, const Vector &vecCenter, float flRadius ) { return NULL; }

// Legacy prediction stub. The null pointer converts to Vector and is unsafe to call.
Vector UTIL_VecToAngles( const Vector &vec ) { return 0; }
CSprite *CSprite::SpriteCreate( const char *pSpriteName, const Vector &origin, BOOL animate ) { return NULL; }

CBeam *CBeam::BeamCreate( const char *pSpriteName, int width ) { return NULL; }
void CBeam::PointsInit( const Vector &start, const Vector &end ) { }
void CBeam::PointEntInit( const Vector &start, int endIndex ) { }
void CSprite::Expand( float scaleSpeed, float fadeSpeed ) { }

CBaseMonster::CBaseMonster() { }
CBaseEntity *CBaseMonster::CheckTraceHullAttack( float flDist, int iDamage, int iDmgType ) { return NULL; }
void CBaseMonster::Eat( float ) { }
BOOL CBaseMonster::FShouldEat( void ) { return TRUE; }
void CBaseMonster::BarnacleVictimBitten( entvars_t * ) { }
void CBaseMonster::BarnacleVictimReleased( void ) { }
void CBaseMonster::Listen( void ) { }
float CBaseMonster::FLSoundVolume( CSound * ) { return 0; }
BOOL CBaseMonster::FValidateHintType( short sHint ) { return FALSE; }
void CBaseMonster::Look( int ) { }
int CBaseMonster::ISoundMask( void ) { return 0; }
CSound *CBaseMonster::PBestSound( void ) { return NULL; }
CSound *CBaseMonster::PBestScent( void ) { return NULL; }
float CBaseAnimating::StudioFrameAdvance( float flInterval ) { return 0; }
void CBaseMonster::MonsterThink( void ) { }
void CBaseMonster::MonsterUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) { }
int CBaseMonster::IgnoreConditions( void ) { return 0; }
void CBaseMonster::RouteClear( void ) { }
void CBaseMonster::RouteNew( void ) { }
BOOL CBaseMonster::FRouteClear( void ) { return FALSE; }
BOOL CBaseMonster::FRefreshRoute( void ) { return FALSE; }
BOOL CBaseMonster::MoveToEnemy( Activity, float ) { return FALSE; }
BOOL CBaseMonster::MoveToLocation( Activity, float, const Vector & ) { return FALSE; }
BOOL CBaseMonster::MoveToTarget( Activity movementAct, float waitTime ) { return FALSE; }
BOOL CBaseMonster::MoveToNode( Activity movementAct, float waitTime, const Vector &goal ) { return FALSE; }
int ShouldSimplify( int routeType ) { return 1; }
void CBaseMonster::RouteSimplify( CBaseEntity * ) { }
BOOL CBaseMonster::FBecomeProne( void ) { return TRUE; }
BOOL CBaseMonster::CheckRangeAttack1( float, float ) { return FALSE; }
BOOL CBaseMonster::CheckRangeAttack2( float, float ) { return FALSE; }
BOOL CBaseMonster::CheckMeleeAttack1( float, float ) { return FALSE; }
BOOL CBaseMonster::CheckMeleeAttack2( float flDot, float flDist ) { return FALSE; }
void CBaseMonster::CheckAttacks( CBaseEntity *pTarget, float flDist ) { }
BOOL CBaseMonster::FCanCheckAttacks( void ) { return FALSE; }
int CBaseMonster::CheckEnemy( CBaseEntity * ) { return 0; }
void CBaseMonster::PushEnemy( CBaseEntity *pEnemy, Vector &vecLastKnownPos ) { }
BOOL CBaseMonster::PopEnemy( void ) { return FALSE; }
void CBaseMonster::SetActivity( Activity ) { }
void CBaseMonster::SetSequenceByName( char * ) { }
int CBaseMonster::CheckLocalMove( const Vector &vecStart, const Vector &vecEnd, CBaseEntity *pTarget, float *pflDist ) { return 0; }
float CBaseMonster::OpenDoorAndWait( entvars_t *pevDoor ) { return 0; }
void CBaseMonster::AdvanceRoute( float ) { }
int CBaseMonster::RouteClassify( int ) { return 0; }
BOOL CBaseMonster::BuildRoute( const Vector &vecGoal, int iMoveFlag, CBaseEntity *pTarget ) { return FALSE; }
void CBaseMonster::InsertWaypoint( Vector vecLocation, int afMoveFlags ) { }
BOOL CBaseMonster::FTriangulate( const Vector &vecStart, const Vector &vecEnd, float flDist, CBaseEntity *pTargetEnt, Vector *pApex ) { return FALSE; }
void CBaseMonster::Move( float ) { }
BOOL CBaseMonster::ShouldAdvanceRoute( float flWaypointDist ) { return FALSE; }
void CBaseMonster::MoveExecute( CBaseEntity *, const Vector &, float ) { }
void CBaseMonster::MonsterInit( void ) { }
void CBaseMonster::MonsterInitThink( void ) { }
void CBaseMonster::StartMonster( void ) { }
void CBaseMonster::MovementComplete( void ) { }
int CBaseMonster::TaskIsRunning( void ) { return 0; }
int CBaseMonster::IRelationship( CBaseEntity * ) { return 0; }
BOOL CBaseMonster::FindCover( Vector, Vector, float, float ) { return FALSE; }
BOOL CBaseMonster::BuildNearestRoute( Vector vecThreat, Vector vecViewOffset, float flMinDist, float flMaxDist ) { return FALSE; }
CBaseEntity *CBaseMonster::BestVisibleEnemy( void ) { return NULL; }
BOOL CBaseMonster::FInViewCone( CBaseEntity *pEntity, float fov ) { return FALSE; }
BOOL CBaseMonster::FInViewCone( Vector * ) { return FALSE; }
BOOL CBaseEntity::FVisible( CBaseEntity * ) { return FALSE; }
BOOL CBaseEntity::FVisible( const Vector & ) { return FALSE; }
void CBaseMonster::MakeIdealYaw( Vector vecTarget ) { }
float CBaseMonster::FlYawDiff( void ) { return 0; }
float CBaseMonster::ChangeYaw( int yawSpeed ) { return 0; }
float CBaseMonster::VecToYaw( Vector vecDir ) { return 0; }
int CBaseAnimating::LookupActivity( int ) { return 0; }
int CBaseAnimating::LookupActivityHeaviest( int ) { return 0; }
void CBaseMonster::SetEyePosition( void ) { }
int CBaseAnimating::LookupSequence( const char * ) { return 0; }
void CBaseAnimating::ResetSequenceInfo( void ) { }
BOOL CBaseAnimating::GetSequenceFlags( void ) { return FALSE; }
void CBaseAnimating::DispatchAnimEvents( float ) { }
void CBaseMonster::HandleAnimEvent( MonsterEvent_t * ) { }
float CBaseAnimating::SetBoneController( int, float ) { return 0; }
void CBaseAnimating::InitBoneControllers( void ) { }
float CBaseAnimating::SetBlending( int iBlender, float flValue ) { return 0; }
void CBaseAnimating::GetBonePosition( int, Vector &, Vector & ) { }
void CBaseAnimating::GetAttachment( int iAttachment, Vector &origin, Vector &angles ) { }
int CBaseAnimating::FindTransition( int iEndingSequence, int iGoalSequence, int *piDir ) { return -1; }
void CBaseAnimating::GetAutomovement( Vector &origin, Vector &angles, float flInterval ) { }
void CBaseAnimating::SetBodygroup( int, int ) { }
int CBaseAnimating::GetBodygroup( int ) { return 0; }
Vector CBaseMonster::GetGunPosition( void ) { return g_vecZero; }
void CBaseEntity::TraceAttack( entvars_t *, float, Vector, TraceResult *, int ) { }
void CBaseEntity::FireBullets( ULONG cShots, Vector vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, int iBulletType, int iTracerFreq, int iDamage, entvars_t *pevAttacker ) { }
void CBaseEntity::TraceBleed( float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) { }
void CBaseMonster::MakeDamageBloodDecal( int cCount, float flNoise, TraceResult *ptr, const Vector &vecDir ) { }
BOOL CBaseMonster::FGetNodeRoute( Vector vecDest ) { return TRUE; }
int CBaseMonster::FindHintNode( void ) { return -1; }
void CBaseMonster::ReportAIState( void ) { }
void CBaseMonster::KeyValue( KeyValueData * ) { }
BOOL CBaseMonster::FCheckAITrigger( void ) { return FALSE; }
int CBaseMonster::CanPlaySequence( BOOL fDisregardMonsterState, int interruptLevel ) { return 0; }
BOOL CBaseMonster::FindLateralCover( const Vector &vecThreat, const Vector &vecViewOffset ) { return FALSE; }
Vector CBaseMonster::ShootAtEnemy( const Vector &shootOrigin ) { return g_vecZero; }
BOOL CBaseMonster::FacingIdeal( void ) { return FALSE; }
BOOL CBaseMonster::FCanActiveIdle( void ) { return FALSE; }
void CBaseMonster::PlaySentence( const char *pszSentence, float duration, float volume, float attenuation ) { }
void CBaseMonster::PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, BOOL bConcurrent, CBaseEntity *pListener ) { }
void CBaseMonster::SentenceStop( void ) { }
void CBaseMonster::CorpseFallThink( void ) { }
void CBaseMonster::MonsterInitDead( void ) { }
BOOL CBaseMonster::BBoxFlat( void ) { return TRUE; }
BOOL CBaseMonster::GetEnemy( void ) { return FALSE; }
void CBaseMonster::TraceAttack( entvars_t *, float, Vector, TraceResult *, int ) { }
CBaseEntity *CBaseMonster::DropItem( char *pszItemName, const Vector &vecPos, const Vector &vecAng ) { return NULL; }
BOOL CBaseMonster::ShouldFadeOnDeath( void ) { return FALSE; }
void CBaseMonster::RadiusDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType ) { }
void CBaseMonster::RadiusDamage( Vector vecSrc, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType ) { }
void CBaseMonster::FadeMonster( void ) { }
void CBaseMonster::GibMonster( void ) { }
BOOL CBaseMonster::HasHumanGibs( void ) { return FALSE; }
BOOL CBaseMonster::HasAlienGibs( void ) { return FALSE; }
Activity CBaseMonster::GetDeathActivity( void ) { return ACT_DIE_HEADSHOT; }
MONSTERSTATE CBaseMonster::GetIdealState( void ) { return MONSTERSTATE_ALERT; }
Schedule_t *CBaseMonster::GetScheduleOfType( int Type ) { return NULL; }
Schedule_t *CBaseMonster::GetSchedule( void ) { return NULL; }
void CBaseMonster::RunTask( Task_t * ) { }
void CBaseMonster::StartTask( Task_t * ) { }
Schedule_t *CBaseMonster::ScheduleFromName( const char *pName ) { return NULL; }
void CBaseMonster::BecomeDead( void ) { }
void CBaseMonster::RunAI( void ) { }
void CBaseMonster::Killed( entvars_t *pevAttacker, int iGib ) { }
int CBaseMonster::TakeHealth( float, int ) { return 0; }
int CBaseMonster::TakeDamage( entvars_t *, entvars_t *, float, int ) { return 0; }
int CBaseMonster::Restore( CRestore & ) { return 1; }
int CBaseMonster::Save( CSave & ) { return 1; }
void CBaseMonster::SetWeaponEffect( int, BOOL ) { }
BOOL CBaseMonster::IsPlayerHidden( void ) { return FALSE; }
int CBaseMonster::SayIndexedSentence( int index, float volume, float attenuation, int flags, int pitch ) { return 0; }
int CBaseMonster::SaySequentialSentence( const char *name, float volume, float attenuation, int flags, int pitch, int ipick, int freset ) { return 0; }
int CBaseMonster::SayNamedSentence( const char *name, float volume, float attenuation, int flags, int pitch ) { return 0; }
bool CBaseMonster::HealthUpdate( void ) { return false; }
bool CBaseMonster::HasHealthModifier( void ) { return false; }
bool CBaseMonster::CheckForHealthModifierTool( CBaseEntity *pActivator ) { return false; }

int TrainSpeed( int iSpeed, int iMax ) { return 0; }
void CBasePlayer::ResetMaxSpeed( void ) { }
void CBasePlayer::SetMaxSpeed( const float speed ) { }

void CBasePlayer::DeathSound( void ) { }
int CBasePlayer::TakeHealth( float flHealth, int bitsDamageType ) { return 0; }
void CBasePlayer::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) { }
int CBasePlayer::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) { return 0; }

void CBasePlayer::PackDeadPlayerItems( void ) { }
void CBasePlayer::RemoveAllItems( BOOL ) { }
void CBasePlayer::SetAnimation( PLAYER_ANIM playerAnim ) { }

void CBasePlayer::WaterMove( void ) { }
BOOL CBasePlayer::IsOnLadder( void ) { return FALSE; }
void CBasePlayer::PlayerDeathThink( void ) { }
void CBasePlayer::StartDeathCam( void ) { }
void CBasePlayer::StartObserver( Vector vecPosition, Vector vecViewAngle ) { }

void CBasePlayer::PlayerUse( void ) { }
void CBasePlayer::Jump( void ) { }
void CBasePlayer::Duck( void ) { }
int CBasePlayer::Classify( void ) { return 0; }
void CBasePlayer::PreThink( void ) { }
void CBasePlayer::CheckTimeBasedDamage( void ) { }
void CBasePlayer::UpdateGeigerCounter( void ) { }
void CBasePlayer::CheckSuitUpdate( void ) { }
void CBasePlayer::SetSuitUpdate( char *name, int fgroup, int iNoRepeatTime ) { }

void CBasePlayer::UpdatePlayerSound( void ) { }
void CBasePlayer::PostThink( void ) { }
void CBasePlayer::Activate( void ) { }
void CBasePlayer::Precache( void ) { }
int CBasePlayer::Save( CSave & ) { return 0; }
void CBasePlayer::RenewItems( void ) { }
int CBasePlayer::Restore( CRestore & ) { return 0; }
void CBasePlayer::SelectNextItem( int ) { }
BOOL CBasePlayer::HasWeapons( void ) { return FALSE; }
void CBasePlayer::SelectPrevItem( int ) { }
CBaseEntity *FindEntityForward( CBaseEntity *pMe ) { return NULL; }
BOOL CBasePlayer::FlashlightIsOn( void ) { return FALSE; }
void CBasePlayer::FlashlightTurnOn( void ) { }
void CBasePlayer::FlashlightTurnOff( void ) { }
void CBasePlayer::ForceClientDllUpdate( void ) { }
void CBasePlayer::ImpulseCommands( void ) { }
void CBasePlayer::CheatImpulseCommands( int ) { }
BOOL CBasePlayer::AddPlayerItem( CBasePlayerItem * ) { return FALSE; }
BOOL CBasePlayer::RemovePlayerItem( CBasePlayerItem * ) { return FALSE; }
void CBasePlayer::ItemPreFrame( void ) { }
void CBasePlayer::ItemPostFrame( void ) { }
int CBasePlayer::AmmoInventory( int iAmmoIndex ) { return -1; }

int CBasePlayer::GetAmmoIndex( const char * ) { return -1; }
void CBasePlayer::SendAmmoUpdate( void ) { }
void CBasePlayer::UpdateClientData( void ) { }
BOOL CBasePlayer::FBecomeProne( void ) { return TRUE; }
void CBasePlayer::BarnacleVictimBitten( entvars_t * ) { }
void CBasePlayer::BarnacleVictimReleased( void ) { }
int CBasePlayer::Illumination( void ) { return 0; }
void CBasePlayer::EnableControl( BOOL ) { }
Vector CBasePlayer::GetAutoaimVector( float flDelta ) { return g_vecZero; }
Vector CBasePlayer::AutoaimDeflection( Vector &vecSrc, float flDist, float flDelta ) { return g_vecZero; }

void CBasePlayer::ResetAutoaim( void ) { }
void CBasePlayer::SetCustomDecalFrames( int ) { }
int CBasePlayer::GetCustomDecalFrames( void ) { return -1; }
void CBasePlayer::DropPlayerItem( const char * ) { }
BOOL CBasePlayer::HasPlayerItem( CBasePlayerItem * ) { return FALSE; }
BOOL CBasePlayer::SwitchWeapon( CBasePlayerItem * ) { return FALSE; }
Vector CBasePlayer::GetGunPosition( void ) { return PGetGunPosition( pev->origin ); }

const char *CBasePlayer::TeamID( void ) { return ""; }
int CBasePlayer::GiveAmmo( int iCount, char *szName, int iMax ) { return 0; }

void CBasePlayer::AddPoints( int, BOOL ) { }
void CBasePlayer::AddPointsToTeam( int score, BOOL bAllowNegativeScore ) { }
void CBasePlayerWeapon::KickBack( float up_base, float lateral_base, float up_modifier, float lateral_modifier, float up_max, float lateral_max, int direction_change ) { }
void CBasePlayerWeapon::Spawn( void ) { }

void ClearMultiDamage( void ) { }

void ApplyMultiDamage( entvars_t *pevInflictor, entvars_t *pevAttacker ) { }
void AddMultiDamage( entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType ) { }
void SpawnBlood( Vector vecSpot, int bloodColor, float flDamage ) { }
int DamageDecal( CBaseEntity *pEntity, int bitsDamageType ) { return 0; }
void EjectBrass( const Vector &vecOrigin, const Vector &vecVelocity, float rotation, int model, int soundtype ) { }

void AddAmmoNameToAmmoRegistry( const char *szAmmoname ) { }
int CBasePlayerItem::Restore( CRestore & ) { return 1; }
int CBasePlayerItem::Save( CSave & ) { return 1; }
int CBasePlayerWeapon::Restore( CRestore & ) { return 1; }
int CBasePlayerWeapon::Save( CSave & ) { return 1; }
void CBasePlayerItem::SetObjectCollisionBox( void ) { }
void CBasePlayerItem::FallInit( void ) { }
void CBasePlayerItem::FallThink( void ) { }
void CBasePlayerItem::Materialize( void ) { }
void CBasePlayerItem::AttemptToMaterialize( void ) { }
void CBasePlayerItem::CheckRespawn( void ) { }
BOOL CBasePlayerItem::Deploy( void ) { return FALSE; }
CBaseEntity *CBasePlayerItem::Respawn( void ) { return NULL; }
void CBasePlayerItem::DefaultTouch( CBaseEntity * ) { }
void CBasePlayerItem::DestroyItem( void ) { }
int CBasePlayerItem::AddToPlayer( CBasePlayer * ) { return 1; }
void CBasePlayerItem::Drop( void ) { }
void CBasePlayerItem::Kill( void ) { }
void CBasePlayerItem::Holster( int skiplocal ) { }
void CBasePlayerItem::AttachToPlayer( CBasePlayer * ) { }
int CBasePlayerWeapon::AddDuplicate( CBasePlayerItem * ) { return 0; }
int CBasePlayerWeapon::AddToPlayer( CBasePlayer * ) { return 0; }
int CBasePlayerWeapon::UpdateClientData( CBasePlayer * ) { return 0; }
BOOL CBasePlayerWeapon::AddPrimaryAmmo( int iCount, char *szName, int iMaxClip, int iMaxCarry ) { return TRUE; }
BOOL CBasePlayerWeapon::AddSecondaryAmmo( int iCount, char *szName, int iMax ) { return TRUE; }
BOOL CBasePlayerWeapon::IsUseable( void ) { return TRUE; }
int CBasePlayerWeapon::PrimaryAmmoIndex( void ) { return -1; }
int CBasePlayerWeapon::SecondaryAmmoIndex( void ) { return -1; }
void CBasePlayerAmmo::Spawn( void ) { }
CBaseEntity *CBasePlayerAmmo::Respawn( void ) { return this; }
void CBasePlayerAmmo::Materialize( void ) { }
void CBasePlayerAmmo::DefaultTouch( CBaseEntity *pOther ) { }
void CBasePlayerAmmo::KeyValue( KeyValueData_s * ) { }
int CBasePlayerAmmo::Restore( CRestore & ) { return 1; }
int CBasePlayerAmmo::Save( CSave & ) { return 1; }

int CBasePlayerWeapon::ExtractAmmo( CBasePlayerWeapon * ) { return 0; }
int CBasePlayerWeapon::ExtractClipAmmo( CBasePlayerWeapon *pWeapon ) { return 0; }
void CBasePlayerWeapon::RetireWeapon( void ) { }
void CSoundEnt::InsertSound( int iType, const Vector &vecOrigin, int iVolume, float flDuration ) { }
void RadiusDamage( Vector vecSrc, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, float flRadius, int iClassIgnore, int bitsDamageType ) { }
void DrawLine( Vector start, Vector end, int r, int g, int b, int brightness, int width ) { }
