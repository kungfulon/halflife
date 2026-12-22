// Reconstructed from chromehtml.so, with the i386 Protobuf 2.3.0 ABI.
#ifndef GOOGLE_PROTOBUF_STUBS_COMMON_H
#define GOOGLE_PROTOBUF_STUBS_COMMON_H

#include <cassert>
#include <stdint.h>
#include <stddef.h>
#include <string>

#define GOOGLE_PROTOBUF_MIN_PROTOC_VERSION 2003000
#define GOOGLE_LONGLONG( value ) value##LL
#define GOOGLE_ULONGLONG( value ) value##ULL
#define GOOGLE_SAFE_CONCURRENT_WRITES_BEGIN()
#define GOOGLE_SAFE_CONCURRENT_WRITES_END()
#define GOOGLE_PROTOBUF_VERSION 2003000
#define GOOGLE_PROTOBUF_MIN_LIBRARY_VERSION 2003000
#define GOOGLE_PROTOBUF_VERIFY_VERSION \
	::google::protobuf::internal::VerifyVersion( GOOGLE_PROTOBUF_VERSION, \
		GOOGLE_PROTOBUF_MIN_LIBRARY_VERSION, __FILE__ )
#define GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( type ) \
	type( const type & ); void operator=( const type & )

namespace google {
namespace protobuf {

using std::string;
typedef unsigned int uint;
typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;
typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;

const int32 kint32max = 0x7fffffff;
const int32 kint32min = -kint32max - 1;
const int64 kint64max = 0x7fffffffffffffffLL;
const int64 kint64min = -kint64max - 1;
const uint32 kuint32max = 0xffffffffu;
const uint64 kuint64max = 0xffffffffffffffffULL;

namespace internal {
const int kMinHeaderVersionForLibrary = 2003000;
const int kMinHeaderVersionForProtoc = 2003000;
void VerifyVersion( int headerVersion, int minLibraryVersion, const char *filename );
string VersionString( int version );
void OnShutdown( void (*function)() );
}

class Closure
{
public:
	virtual ~Closure();
	virtual void Run() = 0;
};

namespace internal {
class FunctionClosure0 : public Closure
{
public:
	FunctionClosure0( void (*func)(), bool selfDeleting ) : function_( func ), self_deleting_( selfDeleting ) {}
	virtual ~FunctionClosure0();
	virtual void Run()
	{
		function_();
		if ( self_deleting_ )
			delete this;
	}

private:
	void (*function_)();
	bool self_deleting_;
};
}

void DoNothing();
void ShutdownProtobufLibrary();

enum LogLevel
{
	LOGLEVEL_INFO,
	LOGLEVEL_WARNING,
	LOGLEVEL_ERROR,
	LOGLEVEL_FATAL,
#ifdef NDEBUG
	LOGLEVEL_DFATAL = LOGLEVEL_ERROR
#else
	LOGLEVEL_DFATAL = LOGLEVEL_FATAL
#endif
};

typedef void LogHandler( LogLevel level, const char *filename, int line, const string &message );
LogHandler *SetLogHandler( LogHandler *handler );

class LogSilencer
{
public:
	LogSilencer();
	~LogSilencer();
private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( LogSilencer );
};

namespace internal {
class LogMessage
{
public:
	LogMessage( LogLevel level, const char *filename, int line );
	~LogMessage();
	LogMessage &operator<<( const string &value );
	LogMessage &operator<<( const char *value );
	LogMessage &operator<<( char value );
	LogMessage &operator<<( int value );
	LogMessage &operator<<( uint value );
	LogMessage &operator<<( long value );
	LogMessage &operator<<( unsigned long value );
	LogMessage &operator<<( double value );

private:
	friend class LogFinisher;
	void Finish();
	LogLevel level_;
	const char *filename_;
	int line_;
	string message_;
};

class LogFinisher
{
public:
	void operator=( LogMessage &message );
};

#define GOOGLE_LOG( level ) \
	::google::protobuf::internal::LogFinisher() = ::google::protobuf::internal::LogMessage( \
		::google::protobuf::LOGLEVEL_##level, __FILE__, __LINE__ )

#define GOOGLE_LOG_IF( level, expr ) !(expr) ? (void)0 : GOOGLE_LOG( level )
#define GOOGLE_CHECK( expr ) GOOGLE_LOG_IF( FATAL, !(expr) ) << "CHECK failed: " #expr ": "
#define GOOGLE_CHECK_EQ( a, b ) GOOGLE_CHECK( (a) == (b) )
#define GOOGLE_CHECK_NE( a, b ) GOOGLE_CHECK( (a) != (b) )
#define GOOGLE_CHECK_LT( a, b ) GOOGLE_CHECK( (a) < (b) )
#define GOOGLE_CHECK_LE( a, b ) GOOGLE_CHECK( (a) <= (b) )
#define GOOGLE_CHECK_GT( a, b ) GOOGLE_CHECK( (a) > (b) )
#define GOOGLE_CHECK_GE( a, b ) GOOGLE_CHECK( (a) >= (b) )

#ifdef NDEBUG
#define GOOGLE_DCHECK( ... ) GOOGLE_LOG_IF( FATAL, false ) << ""
#define GOOGLE_DCHECK_EQ( ... ) GOOGLE_LOG_IF( FATAL, false ) << ""
#define GOOGLE_DCHECK_NE( ... ) GOOGLE_LOG_IF( FATAL, false ) << ""
#define GOOGLE_DCHECK_LT( ... ) GOOGLE_LOG_IF( FATAL, false ) << ""
#define GOOGLE_DCHECK_GT( ... ) GOOGLE_LOG_IF( FATAL, false ) << ""
#define GOOGLE_DCHECK_LE( ... ) GOOGLE_LOG_IF( FATAL, false ) << ""
#define GOOGLE_DCHECK_GE( ... ) GOOGLE_LOG_IF( FATAL, false ) << ""
#else
#define GOOGLE_DCHECK GOOGLE_CHECK
#define GOOGLE_DCHECK_EQ GOOGLE_CHECK_EQ
#define GOOGLE_DCHECK_NE GOOGLE_CHECK_NE
#define GOOGLE_DCHECK_LT GOOGLE_CHECK_LT
#define GOOGLE_DCHECK_GT GOOGLE_CHECK_GT
#define GOOGLE_DCHECK_LE GOOGLE_CHECK_LE
#define GOOGLE_DCHECK_GE GOOGLE_CHECK_GE
#endif

template<class To, class From>
inline To implicit_cast( const From &value )
{
	return value;
}

template<class C> class scoped_ptr
{
public:
	explicit scoped_ptr( C *p = NULL ) : ptr_( p ) {}
	~scoped_ptr() { delete ptr_; }
	void reset( C *p = NULL )
	{
		if ( ptr_ != p )
		{
			delete ptr_;
			ptr_ = p;
		}
	}
	C &operator*() const
	{
#line 450
		assert( ptr_ != NULL );
		return *ptr_;
	}
	C *operator->() const
	{
#line 454
		assert( ptr_ != NULL );
		return ptr_;
	}
	C *get() const { return ptr_; }
	bool operator==( C *p ) const { return ptr_ == p; }
	bool operator!=( C *p ) const { return ptr_ != p; }
	void swap( scoped_ptr &other ) { std::swap( ptr_, other.ptr_ ); }
	C *release()
	{
		C *p = ptr_;
		ptr_ = NULL;
		return p;
	}

private:
	C *ptr_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( scoped_ptr );
};

template<class T> class scoped_array
{
public:
	explicit scoped_array( T *p = NULL ) : ptr_( p ) {}
	~scoped_array() { delete[] ptr_; }
	T *get() const { return ptr_; }
	void reset( T *p = NULL )
	{
		if ( ptr_ != p )
		{
			delete[] ptr_;
			ptr_ = p;
		}
	}
	bool operator==( T *p ) const { return ptr_ == p; }

private:
	T *ptr_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( scoped_array );
};

template<class To, class From>
inline To down_cast( From *f )
{
	// Check the reverse implicit conversion at compile time.
	if ( false )
		implicit_cast<From *, To>( NULL );
#ifdef __GXX_RTTI
#line 317
	assert( f == NULL || dynamic_cast<To>(f) != NULL );
#endif
	return static_cast<To>( f );
}

class Mutex
{
public:
	Mutex();
	~Mutex();
	void Lock();
	void Unlock();
	void AssertHeld();

private:
	struct Internal;
	Internal *mInternal;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Mutex );
};

class MutexLock
{
public:
	explicit MutexLock( Mutex *mu ) : mu_( mu ) { mu_->Lock(); }
	~MutexLock() { mu_->Unlock(); }

private:
	Mutex *const mu_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( MutexLock );
};
typedef MutexLock ReaderMutexLock;
typedef MutexLock WriterMutexLock;

class MutexLockMaybe
{
public:
	explicit MutexLockMaybe( Mutex *mu ) : mu_( mu ) { if ( mu_ ) mu_->Lock(); }
	~MutexLockMaybe() { if ( mu_ ) mu_->Unlock(); }

private:
	Mutex *const mu_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( MutexLockMaybe );
};

}
using internal::Mutex;
using internal::MutexLock;
using internal::ReaderMutexLock;
using internal::WriterMutexLock;
using internal::MutexLockMaybe;
}
}
#endif
