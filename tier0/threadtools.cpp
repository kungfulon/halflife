#include <tier0/threadtools.h>
#include <tier0/dbg.h>
#include <unistd.h>
#include <sys/time.h>
#include <signal.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <memory>
#include <algorithm>

typedef void *LPVOID;
struct ThreadProcInfo_t
{
	ThreadFunc_t pfnThread;
	void *pParam;
	ThreadProcInfo_t( ThreadFunc_t fn, void *param ) : pfnThread( fn ), pParam( param ) {}
};
static unsigned int ThreadProcConvert( void *pParam )
{
	ThreadProcInfo_t info = *(ThreadProcInfo_t *)pParam;
	delete (ThreadProcInfo_t *)pParam;
	return info.pfnThread( info.pParam );
}

ThreadHandle_t CreateSimpleThread( ThreadFunc_t pfnThread, void *pParam, unsigned int stackSize )
{
	pthread_t tid;
	pthread_create( &tid, NULL, (void *(*)(void *))ThreadProcConvert, new ThreadProcInfo_t( pfnThread, pParam ) );
	return (ThreadHandle_t)tid;
}

void ThreadSleep( unsigned int duration )
{
	usleep( duration * 1000 );
}

uint ThreadGetCurrentId()
{
	return pthread_self();
}

uint ThreadGetCurrentProcessId()
{
	return 0;
}

bool ThreadIsProcessActive( uint dwProcessId )
{
	return true;
}

int ThreadGetPriority( ThreadHandle_t hThread )
{
	return 0;
}

uint g_ThreadMainThreadID = ThreadGetCurrentId();
CThreadMutex g_InterlockedMutex;
CThreadLocalPtr<CThread> g_pCurThread;

bool ThreadInMainThread()
{
	return ThreadGetCurrentId() == g_ThreadMainThreadID;
}

void DeclareCurrentThreadIsMainThread()
{
	g_ThreadMainThreadID = ThreadGetCurrentId();
}

CThreadSyncObject::CThreadSyncObject()
{
	m_bInitalized = false;
	m_cSet = 0;
	m_bManualReset = false;
	m_bWakeForEvent = false;
}

CThreadSyncObject::~CThreadSyncObject()
{
	if ( m_bInitalized )
	{
		pthread_cond_destroy( &m_Condition );
		pthread_mutex_destroy( &m_Mutex );
	}
}

bool CThreadSyncObject::operator!() const
{
	return !m_bInitalized;
}
void CThreadSyncObject::AssertUseable() {}

bool CThreadSyncObject::Wait( uint32 dwTimeout )
{
	bool bRet = false;
	pthread_mutex_lock( &m_Mutex );
	if ( m_cSet > 0 )
	{
		bRet = true;
		m_bWakeForEvent = false;
	}
	else if ( dwTimeout )
	{
		volatile int ret = 0;
		while ( !m_bWakeForEvent && ret != ETIMEDOUT )
		{
			timeval tv;
			gettimeofday( &tv, NULL );
			volatile timespec tm;
			uint64 actualTimeout = dwTimeout;
			if ( dwTimeout == TT_INFINITE && m_bManualReset )
				actualTimeout = 10;
			volatile uint64 nNanoSec = tv.tv_usec * 1000LL + actualTimeout * 1000000LL;
			tm.tv_sec = tv.tv_sec + nNanoSec / 1000000000;
			tm.tv_nsec = nNanoSec % 1000000000;
			do
			{
				ret = pthread_cond_timedwait( &m_Condition, &m_Mutex, (const timespec *)&tm );
			} while ( ret == EINTR );
			bRet = ret == 0;
			if ( m_bManualReset )
			{
				if ( m_cSet )
					break;
				if ( dwTimeout == TT_INFINITE && ret == ETIMEDOUT )
					ret = 0;
			}
		}
		if ( bRet )
			m_bWakeForEvent = false;
	}
	if ( !m_bManualReset && bRet )
		m_cSet = 0;
	pthread_mutex_unlock( &m_Mutex );
	return bRet;
}

CThreadEvent::CThreadEvent( bool bManualReset )
{
	pthread_mutexattr_t Attr;
	pthread_mutexattr_init( &Attr );
	pthread_mutexattr_settype( &Attr, PTHREAD_MUTEX_RECURSIVE );
	pthread_mutex_init( &m_Mutex, &Attr );
	pthread_mutexattr_destroy( &Attr );
	pthread_cond_init( &m_Condition, NULL );
	m_bManualReset = bManualReset;
	m_cSet = 0;
	m_bInitalized = true;
}

bool CThreadEvent::Set()
{
	pthread_mutex_lock( &m_Mutex );
	m_cSet = 1;
	m_bWakeForEvent = true;
	int ret = pthread_cond_signal( &m_Condition );
	pthread_mutex_unlock( &m_Mutex );
	return ret == 0;
}

bool CThreadEvent::Reset()
{
	pthread_mutex_lock( &m_Mutex );
	m_cSet = 0;
	m_bWakeForEvent = false;
	pthread_mutex_unlock( &m_Mutex );
	return true;
}

bool CThreadEvent::Pulse()
{
	return false;
}

bool CThreadEvent::Check()
{
	if ( m_cSet > 0 )
		return true;
	return Wait( 0 );
}

bool CThreadEvent::Wait( uint32 dwTimeout )
{
	return CThreadSyncObject::Wait( dwTimeout );
}

CThreadLocalBase::CThreadLocalBase()
{
	if ( pthread_key_create( &m_index, NULL ) )
		Error( "Out of thread local storage!\n" );
}

CThreadLocalBase::~CThreadLocalBase()
{
	pthread_key_delete( m_index );
}

void *CThreadLocalBase::Get() const
{
	void *value = pthread_getspecific( m_index );
	return value;
}

void CThreadLocalBase::Set( void *value )
{
	pthread_setspecific( m_index, value );
}

long int ThreadInterlockedIncrement( volatile long int *pDest )
{
	CAutoLock autoLock_g_InterlockedMutex( g_InterlockedMutex );
	return ++*pDest;
}

long int ThreadInterlockedDecrement( volatile long int *pDest )
{
	CAutoLock autoLock_g_InterlockedMutex( g_InterlockedMutex );
	return --*pDest;
}

long int ThreadInterlockedExchange( volatile long int *pDest, long int value )
{
	CAutoLock autoLock_g_InterlockedMutex( g_InterlockedMutex );
	long retVal = *pDest;
	*pDest = value;
	return retVal;
}

void *ThreadInterlockedExchangePointer( void *volatile *pDest, void *value )
{
	CAutoLock autoLock_g_InterlockedMutex( g_InterlockedMutex );
	void *retVal = *pDest;
	*pDest = value;
	return retVal;
}

long int ThreadInterlockedExchangeAdd( volatile long int *pDest, long int value )
{
	CAutoLock autoLock_g_InterlockedMutex( g_InterlockedMutex );
	long retVal = *pDest;
	*pDest += value;
	return retVal;
}

long int ThreadInterlockedCompareExchange( volatile long int *pDest, long int value, long int comperand )
{
	CAutoLock autoLock_g_InterlockedMutex( g_InterlockedMutex );
	long retVal = *pDest;
	if ( *pDest == comperand )
		*pDest = value;
	return retVal;
}

void *ThreadInterlockedCompareExchangePointer( void *volatile *pDest, void *value, void *comperand )
{
	CAutoLock autoLock_g_InterlockedMutex( g_InterlockedMutex );
	void *retVal = *pDest;
	if ( *pDest == comperand )
		*pDest = value;
	return retVal;
}

CThread::CThread()
{
	m_threadId = 0;
	m_result = 0;
	m_szName[0] = 0;
}

CThread::~CThread()
{
	if ( IsAlive() )
	{
		Stop( 0 );
		if ( IsAlive() && GetCurrentCThread() != this )
			Join( TT_INFINITE );
	}
}

const char *CThread::GetName()
{
	CAutoLock autoLock_m_Lock( m_Lock );
	if ( !m_szName[0] )
	{
		// The original format has three conversions but supplies only two words.
		snprintf(
		    m_szName, sizeof( m_szName ) - 1, "Thread(%0x%x/0x%x)", (unsigned int)this, (unsigned int)m_threadId );
		m_szName[sizeof( m_szName ) - 1] = 0;
	}
	return m_szName;
}

void CThread::SetName( const char *pszName )
{
	CAutoLock autoLock_m_Lock( m_Lock );
	strncpy( m_szName, pszName, sizeof( m_szName ) - 1 );
	m_szName[sizeof( m_szName ) - 1] = 0;
}

bool CThread::Start( unsigned int nBytesStack )
{
	CAutoLock autoLock_m_Lock( m_Lock );
	if ( IsAlive() )
		return false;
	HANDLE hThread = NULL;
	bool bInitSuccess = false;
	CThreadEvent createComplete( false );
	ThreadInit_t init;
	init.pThread = this;
	init.pInitCompleteEvent = &createComplete;
	init.pfInitSuccess = &bInitSuccess;
	pthread_attr_t attr;
	pthread_attr_init( &attr );
	pthread_attr_setstacksize( &attr, std::max( nBytesStack, 1024u * 1024 ) );
	// Linux prepares the attributes but supplies a null attribute pointer.
	if ( pthread_create( &m_threadId, NULL, (void *(*)(void *))GetThreadProc(), new ThreadInit_t( init ) ) )
		return false;
	if ( !WaitForCreateComplete( &createComplete ) )
	{
		Msg( "Thread failed to initialize\n" );
		m_threadId = 0;
		return false;
	}
	if ( !bInitSuccess )
	{
		Msg( "Thread failed to initialize (2)\n" );
		m_threadId = 0;
		return false;
	}
	return m_threadId != 0;
}

bool CThread::IsAlive()
{
	DWORD dwExitCode;
	return m_threadId != 0;
}

bool CThread::Join( unsigned int timeout )
{
	if ( m_threadId )
	{
		if ( pthread_join( m_threadId, NULL ) )
			return false;
		m_threadId = 0;
	}
	return true;
}

int CThread::GetResult()
{
	return m_result;
}

void CThread::Stop( int exitCode )
{
	if ( !IsAlive() )
		return;
	CAutoLock autoLock_m_Lock( m_Lock );
}

int CThread::GetPriority() const
{
	sched_param thread_param;
	int policy;
	pthread_getschedparam( m_threadId, &policy, &thread_param );
	return thread_param.sched_priority;
}

bool CThread::SetPriority( int priority )
{
	sched_param thread_param;
	thread_param.sched_priority = priority;
	return pthread_setschedparam( m_threadId, SCHED_RR, &thread_param ) == 0;
}

unsigned int CThread::Suspend()
{
	return 0;
}
unsigned int CThread::Resume()
{
	return 0;
}

bool CThread::Terminate( int exitCode )
{
	pthread_kill( m_threadId, SIGKILL );
	m_threadId = 0;
	return true;
}

CThread *CThread::GetCurrentCThread()
{
	return g_pCurThread;
}

void CThread::Yield()
{
	sched_yield();
}

void CThread::Sleep( unsigned int duration )
{
	ThreadSleep( duration );
}

bool CThread::Init()
{
	return true;
}

void CThread::OnExit() {}

bool CThread::WaitForCreateComplete( CThreadEvent *pEvent )
{
	return pEvent->Wait( 60000 );
}

CThread::ThreadProc_t CThread::GetThreadProc()
{
	return ThreadProc;
}

unsigned int CThread::ThreadProc( LPVOID pv )
{
	std::auto_ptr<ThreadInit_t> pInit( (ThreadInit_t *)pv );
	CThread *pThread = pInit->pThread;
	g_pCurThread = pThread;
	bool bInitSuccess;
	if ( pInit->pfInitSuccess )
		*pInit->pfInitSuccess = false;
	try
	{
		bInitSuccess = pInit->pThread->Init();
	}
	catch ( ... )
	{
		pInit->pInitCompleteEvent->Set();
		throw;
	}
	if ( pInit->pfInitSuccess )
		*pInit->pfInitSuccess = bInitSuccess;
	pInit->pInitCompleteEvent->Set();
	if ( !bInitSuccess )
		return 0;
	pInit->pThread->m_result = -1;
	try
	{
		pInit->pThread->m_result = pInit->pThread->Run();
	}
	catch ( ... )
	{
		pInit->pThread->m_result = -1;
		pInit->pThread->OnExit();
		g_pCurThread = 0;
		pThread->m_threadId = 0;
	}
	pInit->pThread->OnExit();
	g_pCurThread = 0;
	pThread->m_threadId = 0;
	return pInit->pThread->m_result;
}
