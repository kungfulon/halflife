#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>

class CPerformanceCounter
{
public:
	CPerformanceCounter();
	void InitializePerformanceCounter();
	double GetCurTime();

private:
	int m_iLowShift;
	double m_flPerfCounterFreq;
	double m_flCurrentTime;
	double m_flLastCurrentTime;
};

CPerformanceCounter g_PerfCounter;

char g_LogEntries[64][256];
int g_iCurrentEntry;

extern "C" void Error( const char *pMsg, ... );

void _LogFunctionTrace( const char *pFunctionName, const char *param )
{
	char *entry = g_LogEntries[g_iCurrentEntry];
	strncpy( entry, pFunctionName, 255 );
	if ( param )
	{
		strcat( entry, param );
	}
	if ( ++g_iCurrentEntry >= 64 )
		g_iCurrentEntry = 0;
}

double _StartFunctionTimer()
{
	return g_PerfCounter.GetCurTime();
}

void _LogFunctionTraceMaxTime( const char *pFunctionName, double startTime, double maxTime )
{
	double timeDiff = g_PerfCounter.GetCurTime() - startTime;
	if ( timeDiff > maxTime )
	{
		Error( "Function (%s) took too long, %.3f (max %.3f)\n", pFunctionName, (float)timeDiff, (float)maxTime );
	}
	else
	{
		_LogFunctionTrace( pFunctionName, NULL );
	}
}

static int g_iLogNumber;

void ClearErrorLogs()
{
}

void Error( const char *pMsg, ... )
{
	// The original supplies the literal 0x477 as the directory mode.
	mkdir( "errorlogs", 0x477 );

	char logName[PATH_MAX];
	FILE *f;
	if ( g_iLogNumber <= 0 )
	{
		while ( 1 )
		{
			sprintf( logName, "errorlogs/errorlog%.5d.txt", ++g_iLogNumber );
			f = fopen( logName, "rb" );
			if ( !f )
				break;
			fclose( f );
		}
	}
	else
	{
		sprintf( logName, "errorlogs/errorlog%.5d.txt", ++g_iLogNumber );
	}

	f = fopen( logName, "wt" );
	if ( !f )
		return;

	fprintf( f, "Error:" );
	va_list args;
	va_start( args, pMsg );
	vfprintf( f, pMsg, args );
	va_end( args );
	fprintf( f, "\n\nFunction trace:\n" );

	if ( g_iCurrentEntry > 0 )
	{
		for ( int i = g_iCurrentEntry - 1; g_LogEntries[i][0]; --i )
		{
			g_LogEntries[i][255] = 0;
			fprintf( f, "%s\n", g_LogEntries[i] );

			g_LogEntries[i][0] = 0;
			if ( i == 0 )
				i = 64;
		}
	}
	fclose( f );
}

CPerformanceCounter::CPerformanceCounter()
{
}

void CPerformanceCounter::InitializePerformanceCounter()
{
}

double CPerformanceCounter::GetCurTime()
{
	struct timeval tp;
	static int secbase;
	gettimeofday( &tp, NULL );
	if ( !secbase )
	{
		secbase = tp.tv_sec;
		return tp.tv_usec / 1000000.0;
	}
	return ( tp.tv_sec - secbase ) + tp.tv_usec / 1000000.0;
}
