#ifndef BASEMONSTER_H
#define BASEMONSTER_H

class CBaseMonster : public CBaseToggle
{
public:
	Activity m_Activity;
	Activity m_IdealActivity;
	int m_LastHitGroup;
	int m_bitsDamageType;
	BYTE m_rgbTimeBasedDamage[8];
	MONSTERSTATE m_MonsterState;
	MONSTERSTATE m_IdealMonsterState;
	int m_afConditions;
	int m_afMemory;
	float m_flNextAttack;
	EHANDLE m_hEnemy;
	EHANDLE m_hTargetEnt;
	float m_flFieldOfView;
	int m_bloodColor;
	Vector m_HackedGunPos;
	Vector m_vecEnemyLKP;

	virtual void KeyValue( KeyValueData * );
	void MakeIdealYaw( Vector );
	virtual float ChangeYaw( int );
	virtual BOOL HasHumanGibs( void );
	virtual BOOL HasAlienGibs( void );
	virtual void FadeMonster( void );
	virtual void GibMonster( void );
	virtual Activity GetDeathActivity( void );
	Activity GetSmallFlinchActivity( void );
	virtual void BecomeDead( void );
	BOOL ShouldGibMonster( int );
	void CallGibMonster( void );
	virtual BOOL ShouldFadeOnDeath( void );
	BOOL FCheckAITrigger( void );
	virtual int IRelationship( CBaseEntity * );
	virtual int TakeHealth( float, int );
	virtual int TakeDamage( entvars_t *, entvars_t *, float, int );
	int DeadTakeDamage( entvars_t *, entvars_t *, float, int );
	float DamageForce( float );
	virtual void Killed( entvars_t *, int );
	virtual void PainSound( void ) { }
	virtual void ResetMaxSpeed( void ) { }
	void RadiusDamage( entvars_t *, entvars_t *, float, int, int );
	void RadiusDamage( Vector, entvars_t *, entvars_t *, float, int, int );
	void RadiusDamage2( Vector, entvars_t *, entvars_t *, float, int, int );
	inline void	SetConditions( int iConditions ) { m_afConditions |= iConditions; }
	inline void	ClearConditions( int iConditions ) { m_afConditions &= ~iConditions; }
	inline BOOL HasConditions( int iConditions ) { if ( m_afConditions & iConditions ) return TRUE; return FALSE; }
	inline BOOL HasAllConditions( int iConditions ) { if ( (m_afConditions & iConditions) == iConditions ) return TRUE; return FALSE; }
	void Remember( int iMemory ) { m_afMemory |= iMemory; }
	void Forget( int iMemory ) { m_afMemory &= ~iMemory; }
	BOOL HasMemory( int iMemory ) { return (m_afMemory & iMemory) ? TRUE : FALSE; }
	BOOL HasAllMemories( int );
	void StopAnimation( void ) { pev->framerate = 0; }
	virtual void ReportAIState( void );
	virtual void MonsterInitDead( void );
	void EXPORT CorpseFallThink( void );
	virtual void Look( int );
	virtual CBaseEntity *BestVisibleEnemy( void );
	CBaseEntity *CheckTraceHullAttack( float, int, int );
	virtual BOOL FInViewCone( CBaseEntity * );
	virtual BOOL FInViewCone( Vector * );
	virtual void TraceAttack( entvars_t *, float, Vector, TraceResult *, int );
	void MakeDamageBloodDecal( int, float, TraceResult *, const Vector & );
	virtual BOOL IsAlive( void ) { return pev->deadflag != DEAD_DEAD; }
	virtual int BloodColor( void ) { return m_bloodColor; }
	void MonsterUse( CBaseEntity *, CBaseEntity *, USE_TYPE, float );
	void BloodSplat( Vector &, Vector &, int, int );
};

#endif // BASEMONSTER_H
