#ifndef TIER0_THREADTOOLS_H
#define TIER0_THREADTOOLS_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"
#include <pthread.h>
#include <sys/types.h>
const unsigned TT_INFINITE = 0xffffffff;
typedef void *HANDLE;
struct ThreadHandle_t__;
typedef ThreadHandle_t__ *ThreadHandle_t;
typedef unsigned int ( *ThreadFunc_t )( void * );
PLATFORM_INTERFACE ThreadHandle_t CreateSimpleThread( ThreadFunc_t pfnThread, void *pParam, unsigned int stackSize );
PLATFORM_INTERFACE void ThreadSleep( unsigned int duration );
PLATFORM_INTERFACE uint ThreadGetCurrentId();
PLATFORM_INTERFACE uint ThreadGetCurrentProcessId();
PLATFORM_INTERFACE bool ThreadIsProcessActive( uint dwProcessId );
PLATFORM_INTERFACE int ThreadGetPriority( ThreadHandle_t hThread );
PLATFORM_INTERFACE bool ThreadInMainThread();
PLATFORM_INTERFACE void DeclareCurrentThreadIsMainThread();
PLATFORM_INTERFACE long int ThreadInterlockedIncrement( volatile long int *pDest );
PLATFORM_INTERFACE long int ThreadInterlockedDecrement( volatile long int *pDest );
PLATFORM_INTERFACE long int ThreadInterlockedExchange( volatile long int *pDest, long int value );
PLATFORM_INTERFACE void *ThreadInterlockedExchangePointer( void *volatile *pDest, void *value );
PLATFORM_INTERFACE long int ThreadInterlockedExchangeAdd( volatile long int *pDest, long int value );
PLATFORM_INTERFACE long int ThreadInterlockedCompareExchange(
    volatile long int *pDest, long int value, long int comperand );
PLATFORM_INTERFACE void *ThreadInterlockedCompareExchangePointer(
    void *volatile *pDest, void *value, void *comperand );

template <class T> class CInterlockedIntT
{
public:
	CInterlockedIntT() : m_value( 0 ) {}
	CInterlockedIntT( T value ) : m_value( value ) {}
	operator T() const { return m_value; }
	bool operator!() const { return !m_value; }
	bool operator==( T other ) const { return m_value == other; }
	bool operator!=( T other ) const { return m_value != other; }
	T operator++() { return ThreadInterlockedIncrement( (volatile long *)&m_value ); }
	T operator++( int ) { return operator++() - 1; }
	T operator--() { return ThreadInterlockedDecrement( (volatile long *)&m_value ); }
	T operator--( int ) { return operator--() + 1; }
	bool AssignIf( T value, T compare ) { return ThreadInterlockedCompareExchange( (volatile long *)&m_value, value, compare ) == compare; }
	T operator=( T value ) { ThreadInterlockedExchange( (volatile long *)&m_value, value ); return m_value; }

private:
	volatile T m_value;
};
typedef CInterlockedIntT<int> CInterlockedInt;

class PLATFORM_CLASS CThreadMutex
{
	pthread_mutex_t m_Mutex;
	pthread_mutexattr_t m_Attr;
	uint m_currentOwnerID;
	uint16 m_lockCount;
	bool m_bTrace;

public:
	CThreadMutex( void );
	~CThreadMutex( void );
	void Lock( void );
	void Lock( void ) const;
	void Unlock( void );
	void Unlock( void ) const;
	bool TryLock( void );
	bool TryLock( void ) const;
	bool AssertOwnedByCurrentThread( void );
	void SetTrace( bool );

private:
	CThreadMutex( const CThreadMutex & );
	CThreadMutex &operator=( const CThreadMutex & );
};

typedef CThreadMutex CThreadFastMutex;

template <class T> class CAutoLockT
{
	T &m_lock;

public:
	CAutoLockT( T &lock ) : m_lock( lock )
	{
		m_lock.Lock();
	}
	CAutoLockT( const T &lock ) : m_lock( const_cast<T &>( lock ) )
	{
		m_lock.Lock();
	}
	~CAutoLockT()
	{
		m_lock.Unlock();
	}

private:
	CAutoLockT( const CAutoLockT<T> & );
	CAutoLockT &operator=( const CAutoLockT<T> & );
};
typedef CAutoLockT<CThreadMutex> CAutoLock;

class PLATFORM_CLASS CThreadSyncObject
{
protected:
	pthread_mutex_t m_Mutex;
	pthread_cond_t m_Condition;
	bool m_bInitalized;
	int m_cSet;
	bool m_bManualReset;
	bool m_bWakeForEvent;

public:
	~CThreadSyncObject( void );
	bool operator!( void ) const;
	bool Wait( uint32 );

protected:
	CThreadSyncObject( void );
	void AssertUseable( void );

private:
	CThreadSyncObject( const CThreadSyncObject & );
	CThreadSyncObject &operator=( const CThreadSyncObject & );
};
class PLATFORM_CLASS CThreadLocalBase
{
	pthread_key_t m_index;

public:
	CThreadLocalBase( void );
	~CThreadLocalBase( void );
	void *Get( void ) const;
	void Set( void * );
};
template <class T> class CThreadLocal : public CThreadLocalBase
{
public:
	CThreadLocal() {}
	T Get() const
	{
		return (T)CThreadLocalBase::Get();
	}
	void Set( T value )
	{
		CThreadLocalBase::Set( (void *)value );
	}
};
template <class T> class CThreadLocalPtr : public CThreadLocalBase
{
public:
	CThreadLocalPtr() {}
	operator void const *( void ) const;
	operator void *( void );
	operator const T *( void ) const;
	operator const T *( void );
	operator T *()
	{
		return (T *)Get();
	}
	int operator=( int i )
	{
		Set( (void *)i );
		return i;
	}
	T *operator=( T *p )
	{
		Set( p );
		return p;
	}
	bool operator!( void ) const;
	bool operator!=( int ) const;
	bool operator==( const void * ) const;
	bool operator!=( const void * ) const;
	bool operator==( T * ) const;
	bool operator!=( T * ) const;
	T *operator->( void );
	T &operator*( void );
	const T *operator->( void ) const;
	const T &operator*( void ) const;

private:
	CThreadLocalPtr( T * );
	CThreadLocalPtr( const CThreadLocalPtr<T> & );
	T **operator&( void );
	T *const *operator&( void ) const;
	void operator=( const CThreadLocalPtr<T> & );
	bool operator==( const CThreadLocalPtr<T> & ) const;
	bool operator!=( const CThreadLocalPtr<T> & ) const;
};
class PLATFORM_CLASS CThreadEvent : public CThreadSyncObject
{
public:
	CThreadEvent( bool );
	bool Set( void );
	bool Reset( void );
	bool Pulse( void );
	bool Check( void );
	bool Wait( uint32 );

private:
	CThreadEvent( const CThreadEvent & );
	CThreadEvent &operator=( const CThreadEvent & );
};
class PLATFORM_CLASS CThread
{
protected:
	CThreadMutex m_Lock;

private:
	pthread_t m_threadId;
	int m_result;
	char m_szName[32];

public:
	CThread( void );
	virtual ~CThread( void );
	const char *GetName( void );
	void SetName( const char * );
	virtual bool Start( unsigned int );
	bool IsAlive( void );
	bool Join( unsigned int );
	int GetResult( void );
	void Stop( int );
	int GetPriority( void ) const;
	bool SetPriority( int );
	unsigned int Suspend( void );
	unsigned int Resume( void );
	bool Terminate( int );
	static CThread *GetCurrentCThread( void );
	static void Yield( void );
	static void Sleep( unsigned int );

protected:
	virtual bool Init( void );
	virtual int Run( void ) = 0;
	virtual void OnExit( void );
	virtual bool WaitForCreateComplete( CThreadEvent * );
	typedef unsigned int ( *ThreadProc_t )( void * );
	virtual ThreadProc_t GetThreadProc();

private:
	struct ThreadInit_t
	{
		CThread *pThread;
		CThreadEvent *pInitCompleteEvent;
		bool *pfInitSuccess;
	};
	static unsigned int ThreadProc( void * );
	CThread( const CThread & );
	CThread &operator=( const CThread & );
};
inline CThreadMutex::CThreadMutex()
{
	pthread_mutexattr_init( &m_Attr );
	pthread_mutexattr_settype( &m_Attr, PTHREAD_MUTEX_RECURSIVE );
	pthread_mutex_init( &m_Mutex, &m_Attr );
}
inline CThreadMutex::~CThreadMutex()
{
	pthread_mutex_destroy( &m_Mutex );
}
inline void CThreadMutex::Lock()
{
	pthread_mutex_lock( &m_Mutex );
}
inline void CThreadMutex::Unlock()
{
	pthread_mutex_unlock( &m_Mutex );
}

#endif // TIER0_THREADTOOLS_H
