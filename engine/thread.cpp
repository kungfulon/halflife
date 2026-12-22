#include "ithread.h"
#include "cd_internal.h"
#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

class CThread : public IThread
{
public:
	enum { MAX_COMMANDS = 10 };
	typedef struct
	{
		vfunc pfn;
		int param1;
		int param2;
	} threadcmds;

	CThread( void );
	virtual ~CThread( void );
	virtual bool Init( void );
	virtual bool Shutdown( void );
	virtual bool AddThreadItem( vfunc pfn, int param1, int param2 );

	pthread_mutex_t m_mutex;
	pthread_cond_t m_Condition;
	int m_cSet;
	volatile bool m_bThreadRunning;
	volatile bool m_bThreadStopped;
	int m_nCmds, _m_nCmds;
	threadcmds m_rgCmds[MAX_COMMANDS + 1];
	threadcmds _m_rgCmds[MAX_COMMANDS + 1];

private:
	pthread_t m_dwThreadID;
};

static CThread g_Thread;
IThread *thread = &g_Thread;

CThread::CThread( void )
{
	m_dwThreadID = 0;
	m_cSet = 0;
	m_bThreadRunning = false;
	m_bThreadStopped = false;
}

CThread::~CThread( void )
{
}

static int ThreadFunc( void *pv )
{
	CThread *thread = (CThread *)pv;
	while ( thread->m_bThreadRunning )
	{
		pthread_mutex_lock( &thread->m_mutex );
		if ( !thread->m_cSet )
		{
			int ret;
			do
			{
				ret = pthread_cond_wait( &thread->m_Condition, &thread->m_mutex );
			} while ( ret == EINTR );
		}
		thread->m_cSet = 0;
		memcpy( thread->_m_rgCmds, thread->m_rgCmds, thread->m_nCmds * sizeof( CThread::threadcmds ) );
		thread->_m_nCmds = thread->m_nCmds;
		thread->m_nCmds = 0;
		pthread_mutex_unlock( &thread->m_mutex );

		for ( int i = 0; i < thread->_m_nCmds; ++i )
		{
			CThread::threadcmds *pt = &thread->_m_rgCmds[i];
			if ( pt->pfn )
				(GetInteralCDAudio()->*pt->pfn)( pt->param1, pt->param2 );
		}
	}
	thread->m_bThreadStopped = true;
	return 1;
}

bool CThread::Shutdown( void )
{
	m_bThreadStopped = false;
	m_bThreadRunning = false;
	pthread_mutex_lock( &m_mutex );
	m_cSet = 1;
	pthread_cond_signal( &m_Condition );
	pthread_mutex_unlock( &m_mutex );

	int safeCount = 100;
	while ( !m_bThreadStopped && --safeCount )
		usleep( 1000 );
	pthread_cond_destroy( &m_Condition );
	pthread_mutex_destroy( &m_mutex );
	cdaudio->Shutdown();
	return true;
}

bool CThread::Init( void )
{
	pthread_mutexattr_t Attr;
	pthread_mutexattr_init( &Attr );
	pthread_mutexattr_settype( &Attr, PTHREAD_MUTEX_RECURSIVE );
	pthread_mutex_init( &m_mutex, &Attr );
	pthread_mutexattr_destroy( &Attr );
	pthread_cond_init( &m_Condition, NULL );
	m_cSet = 0;
	m_bThreadRunning = true;
	cdaudio->Init();

	pthread_t tid;
	int ret = pthread_create( &tid, NULL, (void *(*)(void *))ThreadFunc, this );
	m_dwThreadID = tid;
	return ret == 0;
}

bool CThread::AddThreadItem( vfunc pfn, int param1, int param2 )
{
	bool fret = false;
	bool bFound = false;
	pthread_mutex_lock( &m_mutex );
	for ( int i = 0; i < m_nCmds; i++ )
	{
		if ( m_rgCmds[i].pfn == pfn )
		{
			bFound = true;
			break;
		}
	}
	if ( !bFound && m_nCmds < MAX_COMMANDS )
	{
		m_rgCmds[m_nCmds].pfn = pfn;
		m_rgCmds[m_nCmds].param1 = param1;
		m_rgCmds[m_nCmds].param2 = param2;
		m_nCmds++;
		fret = true;
	}
	pthread_mutex_unlock( &m_mutex );
	if ( fret )
	{
		pthread_mutex_lock( &m_mutex );
		m_cSet = 1;
		pthread_cond_signal( &m_Condition );
		pthread_mutex_unlock( &m_mutex );
	}
	return fret;
}
