#include <google/protobuf/stubs/common.h>
#include <google/protobuf/stubs/once.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace google {
namespace protobuf {
namespace internal {

void VerifyVersion( int headerVersion, int minLibraryVersion, const char *filename )
{
	if ( GOOGLE_PROTOBUF_VERSION < minLibraryVersion )
	{
#line 61 "google/protobuf/stubs/common.cc"
		GOOGLE_LOG( FATAL ) << "This program requires version " << VersionString( minLibraryVersion )
			<< " of the Protocol Buffer runtime library, but the installed version is " << VersionString( GOOGLE_PROTOBUF_VERSION )
			<< ".  Please update your library.  If you compiled the program yourself, make sure that your headers are from the same version of Protocol Buffers as your link-time library.  (Version verification failed in \""
			<< filename << "\".)";
	}
	if ( headerVersion < kMinHeaderVersionForLibrary )
	{
#line 72
		GOOGLE_LOG( FATAL ) << "This program was compiled against version " << VersionString( headerVersion )
			<< " of the Protocol Buffer runtime library, which is not compatible with the installed version (" << VersionString( GOOGLE_PROTOBUF_VERSION )
			<< ").  Contact the program author for an update.  If you compiled the program yourself, make sure that your headers are from the same version of Protocol Buffers as your link-time library.  (Version verification failed in \""
			<< filename << "\".)";
	}
}

string VersionString( int version )
{
	int major = version / 1000000;
	int minor = version / 1000 % 1000;
	int micro = version % 1000;
	char buf[128];
	snprintf( buf, sizeof( buf ), "%d.%d.%d", major, minor, micro );
	buf[sizeof( buf ) - 1] = '\0';
	return buf;
}

void DefaultLogHandler( LogLevel level, const char *filename, int line, const string &message )
{
	static const char *level_names[] = { "INFO", "WARNING", "ERROR", "FATAL" };
	fprintf( stderr, "libprotobuf %s %s:%d] %s\n", level_names[level], filename, line, message.c_str() );
	fflush( stderr );
}

void NullLogHandler( LogLevel, const char *, int, const string & ) {}

static LogHandler *log_handler_ = &DefaultLogHandler;
static int log_silencer_count_;
static Mutex *log_silencer_count_mutex_;
ProtobufOnceType log_silencer_count_init_ = PTHREAD_ONCE_INIT;

void DeleteLogSilencerCount()
{
	delete log_silencer_count_mutex_;
	log_silencer_count_mutex_ = NULL;
}

void InitLogSilencerCount()
{
	log_silencer_count_mutex_ = new Mutex;
	OnShutdown( DeleteLogSilencerCount );
}

void InitLogSilencerCountOnce()
{
	GoogleOnceInit( &log_silencer_count_init_, InitLogSilencerCount );
}

LogMessage &LogMessage::operator<<( const string &value )
{
	message_ += value;
	return *this;
}

LogMessage &LogMessage::operator<<( const char *value )
{
	message_ += value;
	return *this;
}

#define LOG_NUMBER( T, format )                         \
	LogMessage &LogMessage::operator<<( T value )     \
	{                                                  \
		char buf[128];                                \
		snprintf( buf, sizeof( buf ), format, value ); \
		buf[sizeof( buf ) - 1] = '\0';                \
		message_ += buf;                              \
		return *this;                                 \
	}
LOG_NUMBER( char, "%c" )
LOG_NUMBER( int, "%d" )
LOG_NUMBER( uint, "%u" )
LOG_NUMBER( long, "%ld" )
LOG_NUMBER( unsigned long, "%lu" )
LOG_NUMBER( double, "%g" )
#undef LOG_NUMBER

LogMessage::LogMessage( LogLevel level, const char *filename, int line ) :
	level_( level ), filename_( filename ), line_( line ) {}

LogMessage::~LogMessage() {}

void LogMessage::Finish()
{
	bool suppress = false;
	if ( level_ != LOGLEVEL_FATAL )
	{
		InitLogSilencerCountOnce();
		MutexLock lock( log_silencer_count_mutex_ );
		suppress = log_silencer_count_ > 0;
	}
	if ( !suppress )
		log_handler_( level_, filename_, line_, message_ );
	if ( level_ == LOGLEVEL_FATAL )
		abort();
}

void LogFinisher::operator=( LogMessage &message )
{
	message.Finish();
}

}

LogHandler *SetLogHandler( LogHandler *handler )
{
	LogHandler *old = internal::log_handler_;
	if ( old == internal::NullLogHandler )
		old = NULL;
	if ( !handler )
		internal::log_handler_ = &internal::NullLogHandler;
	else
		internal::log_handler_ = handler;
	return old;
}

LogSilencer::LogSilencer()
{
	internal::InitLogSilencerCountOnce();
	internal::MutexLock lock( internal::log_silencer_count_mutex_ );
	++internal::log_silencer_count_;
}

LogSilencer::~LogSilencer()
{
	internal::InitLogSilencerCountOnce();
	internal::MutexLock lock( internal::log_silencer_count_mutex_ );
	--internal::log_silencer_count_;
}

Closure::~Closure() {}
internal::FunctionClosure0::~FunctionClosure0() {}
void DoNothing() {}

namespace internal {

struct Mutex::Internal
{
	pthread_mutex_t mutex;
};

Mutex::Mutex()
{
	mInternal = new Internal;
	pthread_mutex_init( &mInternal->mutex, NULL );
}

Mutex::~Mutex()
{
	pthread_mutex_destroy( &mInternal->mutex );
	delete mInternal;
}

void Mutex::Lock()
{
	int err = pthread_mutex_lock( &mInternal->mutex );
	if ( err )
#line 300
		GOOGLE_LOG( FATAL ) << "pthread_mutex_lock: " << strerror( err );
}

void Mutex::Unlock()
{
	int err = pthread_mutex_unlock( &mInternal->mutex );
	if ( err )
#line 307
		GOOGLE_LOG( FATAL ) << "pthread_mutex_unlock: " << strerror( err );
}

void Mutex::AssertHeld() {}

typedef std::vector<void (*)()> ShutdownFunctions;
ShutdownFunctions *shutdown_functions;
Mutex *shutdown_functions_mutex;
ProtobufOnceType shutdown_functions_init = PTHREAD_ONCE_INIT;

void InitShutdownFunctions()
{
	shutdown_functions = new ShutdownFunctions;
	shutdown_functions_mutex = new Mutex;
}

inline void InitShutdownFunctionsOnce()
{
	GoogleOnceInit( &shutdown_functions_init, InitShutdownFunctions );
}

void OnShutdown( void (*function)() )
{
	InitShutdownFunctionsOnce();
	MutexLock lock( shutdown_functions_mutex );
	shutdown_functions->push_back( function );
}

}

void ShutdownProtobufLibrary()
{
	using namespace internal;
	InitShutdownFunctionsOnce();
	if ( !shutdown_functions )
		return;
	for ( int i = 0; i < shutdown_functions->size(); ++i )
		shutdown_functions->at( i )();
	delete shutdown_functions;
	shutdown_functions = NULL;
	delete shutdown_functions_mutex;
	shutdown_functions_mutex = NULL;
}

}
}
