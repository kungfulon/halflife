#ifndef GOOGLE_PROTOBUF_STUBS_STRUTIL_H
#define GOOGLE_PROTOBUF_STUBS_STRUTIL_H

#include <google/protobuf/stubs/common.h>
#include <vector>
#include <cstdlib>
#include <cstring>

namespace google {
namespace protobuf {

const int kFastToBufferSize = 32;
const int kDoubleToBufferSize = 32;
const int kFloatToBufferSize = 24;

inline bool ascii_isdigit( char c ) { return c >= '0' && c <= '9'; }

void StripString( string *s, const char *remove, char replacement );
void StringReplace( const string &s, const string &from, const string &to, bool all, string *result );
string StringReplace( const string &s, const string &from, const string &to, bool all );
void SplitStringUsing( const string &s, const char *delim, std::vector<string> *result );
inline bool HasPrefixString( const string &s, const string &prefix )
{
	return s.size() >= prefix.size() && s.compare( 0, prefix.size(), prefix ) == 0;
}

inline void LowerString( string *s )
{
	string::iterator end = s->end();
	for ( string::iterator it = s->begin(); it != end; ++it )
	{
		if ( *it >= 'A' && *it <= 'Z' )
			*it += 'a' - 'A';
	}
}

void JoinStrings( const std::vector<string> &v, const char *delim, string *result );
inline string JoinStrings( const std::vector<string> &v, const char *delim )
{
	string result;
	JoinStrings( v, delim, &result );
	return result;
}


int UnescapeCEscapeSequences( const char *source, char *dest );
int UnescapeCEscapeSequences( const char *source, char *dest, std::vector<string> *errors );
int UnescapeCEscapeString( const string &source, string *dest );
int UnescapeCEscapeString( const string &source, string *dest, std::vector<string> *errors );
string UnescapeCEscapeString( const string &source );
int CEscapeString( const char *source, int size, char *dest, int capacity );
string CEscape( const string &source );
namespace strings {
string Utf8SafeCEscape( const string &source );
string CHexEscape( const string &source );
}

int32 strto32_adaptor( const char *s, char **end, int base );
uint32 strtou32_adaptor( const char *s, char **end, int base );
inline int64 strto64( const char *s, char **end, int base ) { return strtoll( s, end, base ); }
inline uint64 strtou64( const char *s, char **end, int base ) { return strtoull( s, end, base ); }
char *FastInt64ToBuffer( int64 value, char *buffer );
char *FastInt32ToBuffer( int32 value, char *buffer );
char *FastHexToBuffer( int value, char *buffer );
char *FastHex64ToBuffer( uint64 value, char *buffer );
char *FastHex32ToBuffer( uint32 value, char *buffer );
char *FastUInt32ToBufferLeft( uint32 value, char *buffer );
char *FastInt32ToBufferLeft( int32 value, char *buffer );
char *FastUInt64ToBufferLeft( uint64 value, char *buffer );
char *FastInt64ToBufferLeft( int64 value, char *buffer );

string SimpleItoa( int value );
string SimpleItoa( unsigned int value );
string SimpleItoa( long value );
string SimpleItoa( unsigned long value );
string SimpleItoa( long long value );
string SimpleItoa( unsigned long long value );
string SimpleDtoa( double value );
string SimpleFtoa( float value );
char *DoubleToBuffer( double value, char *buffer );
char *FloatToBuffer( float value, char *buffer );
double NoLocaleStrtod( const char *s, char **end );

}
}
#endif
