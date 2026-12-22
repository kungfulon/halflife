#include <tier0/testthread.h>
#include <pthread.h>

typedef pthread_t threadid_t;
typedef pthread_t THREAD_HANDLE;
class CTestHarness
{
	THREAD_HANDLE m_hThreadTestDriver;
	pthread_mutex_t m_hRunTestThreadMutex;
	pthread_cond_t m_hRunTestThread;
	pthread_mutex_t m_hRunMainThreadMutex;
	pthread_cond_t m_hRunMainThread;
	bool m_bTestActive;
	bool m_bTestThreadRunning;
	bool m_bStopTestThread;
	bool m_bLetTestThreadRun;
	bool m_bTestFailed;
	threadid_t m_ulTestThreadID;
	threadid_t m_ulMainThreadID;
	void *m_pvTestThreadArg;
	TestFunc m_pTestFunc;

public:
	CTestHarness( void )
	{
		m_bTestThreadRunning = false;
		m_bStopTestThread = false;
		m_bLetTestThreadRun = false;
		m_bTestFailed = false;
		m_ulMainThreadID = pthread_self();
		m_ulTestThreadID = 0;
		m_bTestActive = false;
		m_hThreadTestDriver = 0;
	}
	~CTestHarness( void )
	{
		if ( m_bTestThreadRunning )
		{
			m_bStopTestThread = true;
			m_bTestActive = false;
			pthread_mutex_lock( &m_hRunTestThreadMutex );
			pthread_cond_wait( &m_hRunTestThread, &m_hRunTestThreadMutex );
			pthread_mutex_unlock( &m_hRunTestThreadMutex );
			int status;
			int *pStatus = &status;
			pthread_join( m_hThreadTestDriver, (void **)&pStatus );
			pthread_cond_destroy( &m_hRunTestThread );
			pthread_cond_destroy( &m_hRunMainThread );
			pthread_mutex_destroy( &m_hRunTestThreadMutex );
			pthread_mutex_destroy( &m_hRunMainThreadMutex );
		}
	}
	void Init( void )
	{
		m_bTestThreadRunning = true;
		pthread_mutex_init( &m_hRunTestThreadMutex, NULL );
		pthread_cond_init( &m_hRunTestThread, NULL );
		pthread_mutex_init( &m_hRunMainThreadMutex, NULL );
		pthread_cond_init( &m_hRunMainThread, NULL );
		// The Linux test driver passes the ID member to a proxy expecting the
		// whole harness. Keep the observed argument, and do not run this driver.
		pthread_create( &m_hThreadTestDriver, NULL, (void *(*)(void *))TestThreadProxy, &m_ulTestThreadID );
	}
	void RunTest( TestFunc pFunc, void *pvArg )
	{
		m_ulMainThreadID = pthread_self();
		m_pvTestThreadArg = pvArg;
		m_pTestFunc = pFunc;
		if ( !m_bTestThreadRunning )
			Init();
	}
	void YieldToTestThread( void )
	{
		if ( !m_bTestThreadRunning )
			return;
		if ( m_bLetTestThreadRun )
		{
			m_bLetTestThreadRun = false;
			pthread_mutex_lock( &m_hRunTestThreadMutex );
			pthread_cond_signal( &m_hRunTestThread );
			pthread_mutex_unlock( &m_hRunTestThreadMutex );
			m_bTestActive = true;
			pthread_mutex_lock( &m_hRunMainThreadMutex );
			pthread_cond_wait( &m_hRunMainThread, &m_hRunMainThreadMutex );
			pthread_mutex_unlock( &m_hRunMainThreadMutex );
		}
	}
	void YieldToMainThread( void )
	{
		pthread_mutex_lock( &m_hRunMainThreadMutex );
		pthread_cond_signal( &m_hRunMainThread );
		pthread_mutex_unlock( &m_hRunMainThreadMutex );
		m_bTestActive = false;
		if ( m_bStopTestThread )
			pthread_exit( NULL );
		m_bLetTestThreadRun = true;
		pthread_mutex_lock( &m_hRunTestThreadMutex );
		pthread_cond_wait( &m_hRunTestThread, &m_hRunTestThreadMutex );
		pthread_mutex_unlock( &m_hRunTestThreadMutex );
	}
	void SetTestFailed( void )
	{
		m_bTestFailed = true;
	}
	bool HasTestFailed( void )
	{
		return m_bTestFailed;
	}
	bool HasTestFinished( void )
	{
		return m_bTestThreadRunning == false && IsTestActive();
	}
	bool IsTestActive( void )
	{
		return m_bTestActive;
	}
	void TerminateThread( void )
	{
		if ( m_hThreadTestDriver )
		{
			pthread_cancel( m_hThreadTestDriver );
			m_hThreadTestDriver = 0;
			m_bTestThreadRunning = false;
			m_bStopTestThread = false;
		}
	}

private:
	void TestThread( void )
	{
		YieldToMainThread();
		m_pTestFunc( m_pvTestThreadArg );
		m_hThreadTestDriver = 0;
		m_bTestThreadRunning = false;
		m_bStopTestThread = false;
		pthread_mutex_lock( &m_hRunMainThreadMutex );
		pthread_cond_signal( &m_hRunMainThread );
		pthread_mutex_unlock( &m_hRunMainThreadMutex );
		m_bTestActive = false;
	}
	static int TestThreadProxy( void *pvArg )
	{
		( (CTestHarness *)pvArg )->TestThread();
		return 0;
	}
};

CTestHarness g_TestHarness;
void Test_RunTest( TestFunc func, void *pvArg )
{
	g_TestHarness.RunTest( func, pvArg );
}

void Test_RunFrame()
{
	g_TestHarness.YieldToTestThread();
}

void TestThread_Yield()
{
	g_TestHarness.YieldToMainThread();
}

void Test_SetFailed()
{
	g_TestHarness.SetTestFailed();
}

bool Test_HasFailed()
{
	return g_TestHarness.HasTestFailed();
}

bool Test_HasFinished()
{
	return g_TestHarness.HasTestFinished();
}

bool Test_IsActive()
{
	return g_TestHarness.IsTestActive();
}

void Test_TerminateThread()
{
	g_TestHarness.TerminateThread();
}
