#ifndef TIER0_FASTTIMER_H
#define TIER0_FASTTIMER_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"

extern PLATFORM_CLASS int64 g_ClockSpeed;
extern PLATFORM_CLASS unsigned long g_dwClockSpeed;

extern PLATFORM_CLASS double g_ClockSpeedMicrosecondsMultiplier;
extern PLATFORM_CLASS double g_ClockSpeedMillisecondsMultiplier;
extern PLATFORM_CLASS double g_ClockSpeedSecondsMultiplier;

extern PLATFORM_CLASS int64 g_ulLastCycleSample;
extern PLATFORM_CLASS int g_cBadCycleCountReceived;

class CCycleCount
{
public:
	int64 m_Int64;

	CCycleCount( void );
	CCycleCount( int64 );
	void Sample( void );
	void Init( void );
	void Init( float );
	void Init( double );
	void Init( int64 );
	bool IsLessThan( const CCycleCount & ) const;
	unsigned long GetCycles( void ) const;
	int64 GetLongCycles( void ) const;
	unsigned long GetMicroseconds( void ) const;
	uint64 GetUlMicroseconds( void ) const;
	double GetMicrosecondsF( void ) const;
	void SetMicroseconds( unsigned long );
	unsigned long GetMilliseconds( void ) const;
	double GetMillisecondsF( void ) const;
	double GetSeconds( void ) const;
	CCycleCount &operator+=( const CCycleCount & );
	static void Add( const CCycleCount &, const CCycleCount &, CCycleCount & );
	static void Sub( const CCycleCount &, const CCycleCount &, CCycleCount & );
	static int64 GetTimestamp( void );
};
class CClockSpeedInit
{
public:
	CClockSpeedInit( void );
	static void Init( void );
};

inline CClockSpeedInit::CClockSpeedInit()
{
	Init();
}
inline void CClockSpeedInit::Init()
{
	const CPUInformation &pi = GetCPUInformation();
	g_ClockSpeed = pi.m_Speed;
	g_dwClockSpeed = (unsigned long)g_ClockSpeed;
	g_ClockSpeedMicrosecondsMultiplier = 1000000.0 / g_ClockSpeed;
	g_ClockSpeedMillisecondsMultiplier = 1000.0 / g_ClockSpeed;
	g_ClockSpeedSecondsMultiplier = 1.0 / g_ClockSpeed;
}
class CFastTimer
{
	CCycleCount m_Duration;

public:
	void Start( void );
	void End( void );
	const CCycleCount &GetDuration( void ) const;
	CCycleCount GetDurationInProgress( void ) const;
	static unsigned long GetClockSpeed( void );
};

inline CCycleCount::CCycleCount() : m_Int64( 0 ) {}
inline void CCycleCount::Init()
{
	m_Int64 = 0;
}
inline void CCycleCount::Init( float initTimeMsec )
{
	if ( g_ClockSpeedMillisecondsMultiplier > 0.0 )
		m_Int64 = (int64)( initTimeMsec / g_ClockSpeedMillisecondsMultiplier );
	else
		m_Int64 = 0;
}
inline void CCycleCount::Sample()
{
	__asm__ __volatile__( "rdtsc" : "=A"( m_Int64 ) );
	if ( m_Int64 < g_ulLastCycleSample && ++g_cBadCycleCountReceived < 1000 )
	{
		m_Int64 = g_ulLastCycleSample;
	}
	else
	{
		g_ulLastCycleSample = m_Int64;
		g_cBadCycleCountReceived = 0;
	}
}
inline int64 CCycleCount::GetTimestamp()
{
	CCycleCount cycle;
	cycle.Sample();
	return cycle.m_Int64;
}
inline CCycleCount &CCycleCount::operator+=( const CCycleCount &other )
{
	m_Int64 += other.m_Int64;
	return *this;
}
inline bool CCycleCount::IsLessThan( const CCycleCount &other ) const
{
	return m_Int64 < other.m_Int64;
}
inline double CCycleCount::GetMillisecondsF() const
{
	return m_Int64 * g_ClockSpeedMillisecondsMultiplier;
}

inline void CFastTimer::Start()
{
	m_Duration.Sample();
}
inline void CFastTimer::End()
{
	CCycleCount cnt;
	cnt.Sample();
	m_Duration.m_Int64 = cnt.m_Int64 - m_Duration.m_Int64;
}
inline const CCycleCount &CFastTimer::GetDuration() const
{
	return m_Duration;
}

inline int64 CCycleCount::GetLongCycles() const
{
	return m_Int64;
}

class CLimitTimer
{
public:
	CLimitTimer() {}
	CLimitTimer( uint64 cMicroSec ) { SetLimit( cMicroSec ); }
	void SetLimit( uint64 cMicroSec )
	{
		int64 dlCycles = cMicroSec * g_dwClockSpeed / 1000000;
		CCycleCount cycleCount;
		cycleCount.Sample();
		m_lCycleLimit = cycleCount.GetLongCycles() + dlCycles;
	}
	bool BLimitReached()
	{
		CCycleCount cycleCount;
		cycleCount.Sample();
		return cycleCount.GetLongCycles() >= m_lCycleLimit;
	}
	int CMicroSecOverage();
	uint64 CMicroSecLeft()
	{
		CCycleCount cycleCount;
		cycleCount.Sample();
		int64 lcCycles = cycleCount.GetLongCycles();
		if ( lcCycles >= m_lCycleLimit )
			return 0;
		return ( m_lCycleLimit - lcCycles ) * 1000000 / g_dwClockSpeed;
	}

private:
	int64 m_lCycleLimit;
};

#endif // TIER0_FASTTIMER_H
