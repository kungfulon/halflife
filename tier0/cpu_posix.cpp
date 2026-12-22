#include <tier0/platform.h>
#include <sys/time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

class TimeVal
{
public:
	timeval m_TimeVal;
	TimeVal() {}
	TimeVal operator=( const TimeVal & );
	double operator-( const TimeVal &left )
	{
		uint64 left_us = (uint64)left.m_TimeVal.tv_sec * 1000000 + left.m_TimeVal.tv_usec;
		uint64 right_us = (uint64)m_TimeVal.tv_sec * 1000000 + m_TimeVal.tv_usec;
		int64 diff_us = left_us - right_us;
		// Linux i386 divides in whole seconds here, even for a 5 ms sample.
		return diff_us / 1000000;
	}
};
static inline int64 diff( uint64 v1, uint64 v2 )
{
	int64 d = v1 - v2;
	return d < 0 ? -d : d;
}

uint64 GetCPUFreqFromPROC()
{
	double mhz = 0;
	char line[1024], *s, search_str[] = "cpu MHz";
	FILE *fp;
	if ( !( fp = fopen( "/proc/cpuinfo", "r" ) ) )
		return 0;
	while ( fgets( line, sizeof( line ), fp ) )
	{
		if ( strstr( line, search_str ) )
		{
			for ( s = line; *s && *s != ':'; s++ )
			{
			}
			if ( *s && sscanf( s + 1, "%lf", &mhz ) == 1 )
				break;
		}
	}
	fclose( fp );
	return mhz * 1000000;
}

uint64 CalculateCPUFreq()
{
	const int64 error = 40000;
	const int max_iterations = 600;
	int count;
	uint64 period, period1 = 2 * error, period2 = 0, period3 = 0;
	for ( count = 0; count < max_iterations; count++ )
	{
		TimeVal start_time, end_time;
		uint64 start_tsc, end_tsc;
		gettimeofday( &start_time.m_TimeVal, NULL );
		__asm__ __volatile__( "rdtsc" : "=A"( start_tsc ) );
		usleep( 5000 );
		gettimeofday( &end_time.m_TimeVal, NULL );
		__asm__ __volatile__( "rdtsc" : "=A"( end_tsc ) );
		period3 = (uint64)( (double)( end_tsc - start_tsc ) / ( end_time - start_time ) );
		if ( diff( period1, period2 ) <= error && diff( period2, period3 ) <= error &&
		     diff( period1, period3 ) <= error )
			break;
		period1 = period2;
		period2 = period3;
	}
	if ( count == max_iterations )
		return GetCPUFreqFromPROC();
	period = ( period1 + period2 + period3 ) / 3;
	if ( period < 10000000 )
		return GetCPUFreqFromPROC();
	return period;
}
