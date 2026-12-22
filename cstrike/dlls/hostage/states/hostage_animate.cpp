#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "cs_bot.h"
#include "hostage.h"
#include "hostage_improv.h"
#include "animation.h"
#include "nav_area.h"

void HostageAnimateState::Reset( void )
{
	m_sequenceCount = 0;
	m_performance = None;
}

void HostageAnimateState::StartSequence( CHostageImprov *improv, const SeqInfo *seqInfo )
{
	if ( seqInfo->seqID >= 0 )
	{
		CHostage *hostage = improv->GetEntity();
		hostage->pev->sequence = seqInfo->seqID;
		hostage->ResetSequenceInfo();
		hostage->m_fSequenceLoops = seqInfo->holdTime > 0;
		hostage->pev->frame = seqInfo->rate >= 0 ? 0 : 255;
		hostage->pev->framerate *= seqInfo->rate;
	}

	m_isHolding = false;
}

void HostageAnimateState::AddSequence( CHostageImprov *improv, const char *seqName, float holdTime, float rate )
{
	if ( m_sequenceCount >= MAX_SEQUENCES )
		return;

	CHostage *hostage = improv->GetEntity();
	m_sequence[m_sequenceCount].seqID = seqName ? hostage->LookupSequence( seqName ) : -1;
	m_sequence[m_sequenceCount].holdTime = holdTime;
	m_sequence[m_sequenceCount].rate = rate;
	++m_sequenceCount;

	m_currentSequence = 0;
	StartSequence( improv, &m_sequence[m_currentSequence] );
}

void HostageAnimateState::AddSequence( CHostageImprov *improv, int activity, float holdTime, float rate )
{
	CHostage *hostage = improv->GetEntity();
	void *model = GET_MODEL_PTR( hostage->edict() );
	if ( !model )
		return;

	m_sequence[m_sequenceCount].seqID = LookupActivity( model, hostage->pev, activity );
	m_sequence[m_sequenceCount].holdTime = holdTime;
	m_sequence[m_sequenceCount].rate = rate;
	++m_sequenceCount;

	m_currentSequence = 0;
	StartSequence( improv, &m_sequence[m_currentSequence] );
}

bool HostageAnimateState::IsDoneHolding( void )
{
	if ( m_sequence[m_currentSequence].holdTime < 0 )
		return true;

	if ( !m_isHolding )
	{
		m_isHolding = true;
		m_holdTimer.Start( m_sequence[m_currentSequence].holdTime );
		return false;
	}
	return m_holdTimer.IsElapsed();
}

void HostageAnimateState::OnEnter( CHostageImprov *improv )
{
}

void HostageAnimateState::OnUpdate( CHostageImprov *improv )
{
	if ( m_sequenceCount == 0 )
		return;

	CHostage *hostage = improv->GetEntity();
	if ( hostage->m_fSequenceFinished || m_sequence[m_currentSequence].seqID < 0 )
	{
		if ( IsDoneHolding() )
		{
			++m_currentSequence;
			if ( m_currentSequence == m_sequenceCount )
				Reset();
			else
				StartSequence( improv, &m_sequence[m_currentSequence] );
		}
	}
}

void HostageAnimateState::OnExit( CHostageImprov *improv )
{
}

bool HostageAnimateState::IsPlaying( CHostageImprov *improv, const char *seqName ) const
{
	if ( m_sequenceCount == 0 )
		return false;

	CHostage *hostage = improv->GetEntity();
	int id = hostage->LookupSequence( seqName );
	return id == m_sequence[m_currentSequence].seqID;
}
