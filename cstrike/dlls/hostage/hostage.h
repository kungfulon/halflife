#ifndef HOSTAGE_H
#define HOSTAGE_H

#include "GameEvent.h"
#include "hostage_improv.h"

class CLocalNav;

enum state
{
	FOLLOW = 0,
	STAND = 1,
	DUCK = 2,
	SCARED = 3,
	IDLE = 4,
	FOLLOWPATH = 5,
};

class CHostage : public CBaseMonster
{
public:
	enum ModelType
	{
		REGULAR_GUY = 0,
		OLD_GUY = 1,
		BLACK_GUY = 2,
		GOOFY_GUY = 3,
	};

	int m_Activity;
	BOOL m_bTouched;
	BOOL m_bRescueMe;
	float m_flFlinchTime;
	float m_flNextChange;
	float m_flMarkPosition;
	int m_iModel;
	int m_iSkin;
	float m_flNextRadarTime;
	state m_State;
	Vector m_vStart;
	Vector m_vStartAngles;
	Vector m_vPathToFollow[20];
	int m_iWaypoint;
	CBasePlayer *m_target;
	CLocalNav *m_LocalNav;
	int nTargetNode;
	Vector vecNodes[100];
	EHANDLE m_hStoppedTargetEnt;
	float m_flNextFullThink;
	float m_flPathCheckInterval;
	float m_flLastPathCheck;
	int m_nPathNodes;
	BOOL m_fHasPath;
	float m_flPathAcquired;
	Vector m_vOldPos;
	int m_iHostageIndex;
	BOOL m_bStuck;
	float m_flStuckTime;
	CHostageImprov *m_improv;
	ModelType m_whichModel;

	virtual void Spawn( void );
	virtual void Precache( void );
	void EXPORT IdleThink( void );
	void EXPORT Remove( void );
	void RePosition( void );
	void SetActivity(int);
	virtual int ObjectCaps( void );
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual int TakeDamage(entvars_t *, entvars_t *, float, int);
	virtual void Touch(CBaseEntity *);
	virtual int Classify( void ) { return CLASS_HUMAN_PASSIVE; }
	int GetActivity( void ) { return m_Activity; }
	virtual int BloodColor( void ) { return BLOOD_COLOR_RED; }
	float GetModifiedDamage(float, int);
	void SetFlinchActivity( void );
	void SetDeathActivity( void );
	void PlayPainSound( void );
	void PlayFollowRescueSound( void );
	void AnnounceDeath(CBasePlayer *);
	void ApplyHostagePenalty(CBasePlayer *);
	void GiveCTTouchBonus(CBasePlayer *);
	void SendHostagePositionMsg( void );
	void SendHostageEventMsg( void );
	void DoFollow( void );
	BOOL IsOnLadder( void );
	void PointAt(const Vector &);
	void MoveToward(const Vector &);
	void NavReady( void );
	void Wiggle( void );
	void PreThink( void );
	bool IsFollowingSomeone( void )
	{
		if ( !IsValid() )
			return false;
		if ( m_improv )
			return m_improv->IsFollowing();
		return m_hTargetEnt && m_State == FOLLOW;
	}

	CBaseEntity *GetLeader( void )
	{
		if ( !IsValid() )
			return NULL;
		if ( m_improv )
			return m_improv->GetFollowLeader();
		if ( IsFollowingSomeone() )
			return m_hTargetEnt;
		return NULL;
	}

	bool IsFollowing( const CBaseEntity *leader )
	{
		if ( !IsValid() )
			return false;
		if ( m_improv )
			return m_improv->IsFollowing( leader );
		return (CBaseEntity *)m_hTargetEnt == leader && m_State == FOLLOW;
	}

	bool IsValid( void ) { return pev->takedamage == DAMAGE_YES; }
	bool IsDead( void ) { return pev->deadflag == DEAD_DEAD; }
	bool IsAtHome( void ) const { return (pev->origin - m_vStart).IsLengthLessThan( 20 ); }
	const Vector *GetHomePosition( void ) const { return &m_vStart; }
};


class SimpleChatter
{
	struct SoundFile
	{
		char *filename;
		float duration;
	};


	struct ChatterSet
	{
		SoundFile file[32];
		int count;
		int index;
		bool needsShuffle;
	};


	ChatterSet m_chatter[21];

public:
	SimpleChatter( void );
	~SimpleChatter( void );
	void AddSound(HostageChatterType, char *);
	float PlaySound(CBaseEntity *, HostageChatterType);

private:
	char *GetSound(HostageChatterType, float *);
	void Shuffle(ChatterSet *);
};


class CHostageManager
{
	CHostage *m_hostage[12];
	int m_hostageCount;
	SimpleChatter m_chatter;

public:
	template <typename Functor> bool ForEachHostage( Functor &func ) const
	{
		for ( int i = 0; i < m_hostageCount; ++i )
		{
			if ( m_hostage[i]->pev->deadflag == DEAD_DEAD )
				continue;
			if ( !func( m_hostage[i] ) )
				return false;
		}
		return true;
	}
	CHostageManager( void );
	void ServerActivate( void );
	void ServerDeactivate( void );
	void RestartRound( void );
	void AddHostage(CHostage *);
	SimpleChatter *GetChatter( void ) { return &m_chatter; }
	bool IsNearbyHostageTalking(CHostageImprov *) const;
	bool IsNearbyHostageJumping(CHostageImprov *) const;
	void OnEvent(GameEventType, CBaseEntity *, CBaseEntity *);
	CHostage *GetClosestHostage( const Vector &pos, float *resultRange = NULL )
	{
		float closeRange = 100000000.0f, range;
		CHostage *close = NULL;

		for ( int i = 0; i < m_hostageCount; ++i )
		{
			range = (m_hostage[i]->pev->origin - pos).Length();
			if ( range < closeRange )
			{
				closeRange = range;
				close = m_hostage[i];
			}
		}

		if ( resultRange )
			*resultRange = closeRange;

		return close;
	}
};


extern CHostageManager *g_pHostages;

extern cvar_t cv_hostage_debug;
extern cvar_t cv_hostage_stop;

#endif // HOSTAGE_H
