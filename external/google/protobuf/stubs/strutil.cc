#include <google/protobuf/stubs/strutil.h>
#include <google/protobuf/stubs/stl_util-inl.h>
#include <cassert>
#include <cstdio>
#include <cerrno>
#include <cstdlib>
#include <cfloat>
#include <climits>
#include <iterator>
#include <limits>

namespace google {
namespace protobuf {

using std::vector;
using internal::scoped_array;

inline bool IsNaN( double value )
{
	return value != value;
}

inline bool isxdigit( char c )
{
	return ( c >= '0' && c <= '9' ) || ( c >= 'a' && c <= 'f' ) || ( c >= 'A' && c <= 'F' );
}

inline bool isprint( char c )
{
	return c >= ' ' && c <= '~';
}

void StripString( string *s, const char *remove, char replacement )
{
	const char *const base = s->c_str();
	const char *p = base;
	for ( p = strpbrk( p, remove ); p; p = strpbrk( p + 1, remove ) )
		(*s)[p - base] = replacement;
}

void StringReplace( const string &s, const string &from, const string &to, bool all, string *result )
{
	if ( from.empty() )
	{
		result->append( s );
		return;
	}
	string::size_type pos = 0;
	do
	{
		string::size_type match = s.find( from, pos );
		if ( match == string::npos )
			break;
		result->append( s, pos, match - pos );
		result->append( to );
		pos = match + from.size();
	} while ( all );
	result->append( s, pos, s.length() - pos );
}

string StringReplace( const string &s, const string &from, const string &to, bool all )
{
	string result;
	StringReplace( s, from, to, all, &result );
	return result;
}

template<class Iterator>
static void SplitStringToIteratorUsing( const string &s, const char *delim, Iterator &out )
{
	if ( delim[0] && !delim[1] )
	{
		const char separator = delim[0];
		const char *p = s.data();
		const char *const end = p + s.size();
		while ( p != end )
		{
			if ( *p == separator )
			{
				++p;
			}
			else
			{
				const char *const begin = p;
				while ( ++p != end && *p != separator )
					;
				*out++ = string( begin, p - begin );
			}
		}
		return;
	}
	string::size_type pos = s.find_first_not_of( delim );
	while ( pos != string::npos )
	{
		string::size_type end = s.find_first_of( delim, pos );
		if ( end == string::npos )
		{
			*out++ = s.substr( pos );
			return;
		}
		*out++ = s.substr( pos, end - pos );
		pos = s.find_first_not_of( delim, end );
	}
}

void SplitStringUsing( const string &s, const char *delim, vector<string> *result )
{
	std::back_insert_iterator<vector<string> > out( *result );
	SplitStringToIteratorUsing( s, delim, out );
}

template<class Iterator>
static void JoinStringsIterator( const Iterator &begin, const Iterator &end, const char *delim, string *result )
{
#line 203
	GOOGLE_CHECK( result != NULL );
	result->clear();
	const int length = strlen( delim );
	int size = 0;
	for ( Iterator i = begin; i != end; ++i )
	{
		if ( i != begin )
			size += length;
		size += i->size();
	}
	result->reserve( size );
	for ( Iterator i = begin; i != end; ++i )
	{
		if ( i != begin )
			result->append( delim, length );
		result->append( i->data(), i->size() );
	}
}

void JoinStrings( const vector<string> &v, const char *delim, string *result )
{
	JoinStringsIterator( v.begin(), v.end(), delim, result );
}

inline int hex_digit_to_int( char c )
{
#line 249
	assert( isxdigit(c) );
	int n = static_cast<uint8>( c );
	if ( n > '9' )
		n += 9;
	return n & 15;
}

int UnescapeCEscapeSequences( const char *source, char *dest )
{
	return UnescapeCEscapeSequences( source, dest, NULL );
}

int UnescapeCEscapeSequences( const char *source, char *dest, vector<string> *errors )
{
#line 267
	GOOGLE_CHECK( errors == NULL ) << "Error reporting not implemented.";
	char *out = dest;
	const char *p = source;
	while ( p == out && *p && *p != '\\' )
	{
		++p;
		++out;
	}
	while ( *p )
	{
		if ( *p != '\\' )
		{
			*out++ = *p++;
			continue;
		}
		switch ( *++p )
		{
		case '\0':
			*out = 0;
			return out - dest;
		case 'a': *out++ = '\a'; break;
		case 'b': *out++ = '\b'; break;
		case 'f': *out++ = '\f'; break;
		case 'n': *out++ = '\n'; break;
		case 'r': *out++ = '\r'; break;
		case 't': *out++ = '\t'; break;
		case 'v': *out++ = '\v'; break;
		case '\\': *out++ = '\\'; break;
		case '?': *out++ = '?'; break;
		case '\'': *out++ = '\''; break;
		case '"': *out++ = '"'; break;
		case '0': case '1': case '2': case '3':
		case '4': case '5': case '6': case '7':
		{
			char n = *p - '0';
			if ( p[1] >= '0' && p[1] <= '7' )
				n = 8 * n + *++p - '0';
			if ( p[1] >= '0' && p[1] <= '7' )
				n = 8 * n + *++p - '0';
			*out++ = n;
			break;
		}
		case 'x':
		case 'X':
		{
			if ( !isxdigit( p[1] ) )
				break;
			unsigned int n = 0;
			const char *start = p;
			while ( isxdigit( p[1] ) )
				n = n * 16 + hex_digit_to_int( *++p );
			*out++ = n;
			break;
		}
		}
		++p;
	}
	*out = 0;
	return out - dest;
}

int UnescapeCEscapeString( const string &source, string *dest )
{
	return UnescapeCEscapeString( source, dest, NULL );
}

int UnescapeCEscapeString( const string &source, string *dest, vector<string> *errors )
{
	scoped_array<char> buffer( new char[source.size() + 1] );
	int len = UnescapeCEscapeSequences( source.c_str(), buffer.get(), errors );
#line 405
	GOOGLE_CHECK( dest );
	dest->assign( buffer.get(), len );
	return len;
}

string UnescapeCEscapeString( const string &source )
{
	scoped_array<char> buffer( new char[source.size() + 1] );
	int len = UnescapeCEscapeSequences( source.c_str(), buffer.get(), NULL );
	return string( buffer.get(), len );
}

int CEscapeInternal( const char *source, int size, char *dest, int capacity, bool hex, bool utf8 )
{
	const char *const end = source + size;
	int pos = 0;
	bool lastHex = false;
	for ( ; source < end; ++source )
	{
		if ( capacity - pos < 2 )
			return -1;
		bool isHex = false;
		switch ( *source )
		{
		case '\n': dest[pos++] = '\\'; dest[pos++] = 'n'; break;
		case '\r': dest[pos++] = '\\'; dest[pos++] = 'r'; break;
		case '\t': dest[pos++] = '\\'; dest[pos++] = 't'; break;
		case '"': dest[pos++] = '\\'; dest[pos++] = '"'; break;
		case '\'': dest[pos++] = '\\'; dest[pos++] = '\''; break;
		case '\\': dest[pos++] = '\\'; dest[pos++] = '\\'; break;
		default:
			if ( ( !utf8 || !( *source & 0x80 ) ) && ( !isprint( *source ) || ( lastHex && isxdigit( *source ) ) ) )
			{
				if ( capacity - pos < 4 )
					return -1;
				sprintf( dest + pos, hex ? "\\x%02x" : "\\%03o", static_cast<uint8>( *source ) );
				isHex = hex;
				pos += 4;
			}
			else
			{
				dest[pos++] = *source;
			}
			break;
		}
		lastHex = isHex;
	}
	if ( capacity - pos < 1 )
		return -1;
	dest[pos] = 0;
	return pos;
}

int CEscapeString( const char *source, int size, char *dest, int capacity )
{
	return CEscapeInternal( source, size, dest, capacity, false, false );
}

string CEscape( const string &source )
{
	const int size = source.size() * 4 + 1;
	scoped_array<char> buffer( new char[size] );
	int len = CEscapeInternal( source.data(), source.size(), buffer.get(), size, false, false );
#line 492
	GOOGLE_DCHECK_GE( len, 0 );
	return string( buffer.get(), len );
}

namespace strings {
string Utf8SafeCEscape( const string &source )
{
	const int size = source.size() * 4 + 1;
	scoped_array<char> buffer( new char[size] );
	int len = CEscapeInternal( source.data(), source.size(), buffer.get(), size, false, true );
#line 503
	GOOGLE_DCHECK_GE( len, 0 );
	return string( buffer.get(), len );
}

string CHexEscape( const string &source )
{
	const int size = source.size() * 4 + 1;
	scoped_array<char> buffer( new char[size] );
	int len = CEscapeInternal( source.data(), source.size(), buffer.get(), size, true, false );
#line 512
	GOOGLE_DCHECK_GE( len, 0 );
	return string( buffer.get(), len );
}

}

int32 strto32_adaptor( const char *s, char **end, int base )
{
	int saved = errno;
	errno = 0;
	long result = strtol( s, end, base );
	if ( errno == ERANGE && result == LONG_MIN )
		return kint32min;
	if ( errno == ERANGE && result == LONG_MAX )
		return kint32max;
	if ( errno == 0 )
		errno = saved;
	return result;
}

uint32 strtou32_adaptor( const char *s, char **end, int base )
{
	int saved = errno;
	errno = 0;
	unsigned long result = strtoul( s, end, base );
	if ( errno == ERANGE && result == ULONG_MAX )
		return kuint32max;
	if ( errno == 0 )
		errno = saved;
	return result;
}

const int kFastInt64ToBufferOffset = 21;
const int kFastInt32ToBufferOffset = 11;

char *FastInt64ToBuffer( int64 value, char *buffer )
{
	char *p = buffer + kFastInt64ToBufferOffset;
	*p-- = 0;
	if ( value >= 0 )
	{
		do
		{
			*p-- = '0' + value % 10;
			value /= 10;
		} while ( value > 0 );
		return p + 1;
	}
	if ( value > -10 )
	{
		value = -value;
		*p-- = '0' + value;
		*p = '-';
		return p;
	}
	// Add ten before negation so the signed minimum is representable.
	value += 10;
	value = -value;
	*p-- = '0' + value % 10;
	value = value / 10 + 1;
	do
	{
		*p-- = '0' + value % 10;
		value /= 10;
	} while ( value > 0 );
	*p = '-';
	return p;
}

char *FastInt32ToBuffer( int32 value, char *buffer )
{
	char *p = buffer + kFastInt32ToBufferOffset;
	*p-- = 0;
	if ( value >= 0 )
	{
		do
		{
			*p-- = '0' + value % 10;
			value /= 10;
		} while ( value > 0 );
		return p + 1;
	}
	if ( value > -10 )
	{
		value = -value;
		*p-- = '0' + value;
		*p = '-';
		return p;
	}
	// Add ten before negation so the signed minimum is representable.
	value += 10;
	value = -value;
	*p-- = '0' + value % 10;
	value = value / 10 + 1;
	do
	{
		*p-- = '0' + value % 10;
		value /= 10;
	} while ( value > 0 );
	*p = '-';
	return p;
}

char *FastHexToBuffer( int i, char *buffer )
{
	static const char *hexdigits = "0123456789abcdef";
#line 657
	GOOGLE_CHECK( i >= 0 ) << "FastHexToBuffer() wants non-negative integers, not " << i;
	char *p = buffer + kFastInt64ToBufferOffset;
	*p-- = 0;
	do
	{
		*p-- = hexdigits[i & 15];
		i >>= 4;
	} while ( i > 0 );
	return p + 1;
}

char *InternalFastHexToBuffer( uint64 value, char *buffer, int count )
{
	static const char *hexdigits = "0123456789abcdef";
	buffer[count] = 0;
	for ( int i = count - 1; i >= 0; --i )
	{
		buffer[i] = hexdigits[value & 15];
		value >>= 4;
	}
	return buffer;
}

char *FastHex64ToBuffer( uint64 value, char *buffer )
{
	return InternalFastHexToBuffer( value, buffer, 16 );
}

char *FastHex32ToBuffer( uint32 value, char *buffer )
{
	return InternalFastHexToBuffer( value, buffer, 8 );
}

#define DECIMAL_PAIRS(d) { d,'0' }, { d,'1' }, { d,'2' }, { d,'3' }, { d,'4' }, \
	{ d,'5' }, { d,'6' }, { d,'7' }, { d,'8' }, { d,'9' }
const char two_ASCII_digits[100][2] =
{
	DECIMAL_PAIRS('0'), DECIMAL_PAIRS('1'), DECIMAL_PAIRS('2'), DECIMAL_PAIRS('3'), DECIMAL_PAIRS('4'),
	DECIMAL_PAIRS('5'), DECIMAL_PAIRS('6'), DECIMAL_PAIRS('7'), DECIMAL_PAIRS('8'), DECIMAL_PAIRS('9')
};
#undef DECIMAL_PAIRS

char *FastUInt32ToBufferLeft( uint32 value, char *buffer )
{
	int digits;
	const char *pair = NULL;
	if ( value >= 1000000000 )
	{
		digits = value / 100000000;
		pair = two_ASCII_digits[digits];
		buffer[0] = pair[0];
		buffer[1] = pair[1];
		buffer += 2;
remaining8:
		value -= digits * 100000000;
write8:
		digits = value / 1000000;
		pair = two_ASCII_digits[digits];
		buffer[0] = pair[0];
		buffer[1] = pair[1];
		buffer += 2;
remaining6:
		value -= digits * 1000000;
write6:
		digits = value / 10000;
		pair = two_ASCII_digits[digits];
		buffer[0] = pair[0];
		buffer[1] = pair[1];
		buffer += 2;
remaining4:
		value -= digits * 10000;
write4:
		digits = value / 100;
		pair = two_ASCII_digits[digits];
		buffer[0] = pair[0];
		buffer[1] = pair[1];
		buffer += 2;
remaining2:
		value -= digits * 100;
write2:
		digits = value;
		pair = two_ASCII_digits[digits];
		buffer[0] = pair[0];
		buffer[1] = pair[1];
		buffer += 2;
finish:
		*buffer = 0;
		return buffer;
	}

	if ( value < 100 )
	{
		digits = value;
		if ( value >= 10 )
			goto write2;
		*buffer++ = '0' + digits;
		goto finish;
	}
	if ( value < 10000 )
	{
		if ( value >= 1000 )
			goto write4;
		digits = value / 100;
		*buffer++ = '0' + digits;
		goto remaining2;
	}
	if ( value < 1000000 )
	{
		if ( value >= 100000 )
			goto write6;
		digits = value / 10000;
		*buffer++ = '0' + digits;
		goto remaining4;
	}
	if ( value < 100000000 )
	{
		if ( value >= 10000000 )
			goto write8;
		digits = value / 1000000;
		*buffer++ = '0' + digits;
		goto remaining6;
	}
	digits = value / 100000000;
	*buffer++ = '0' + digits;
	goto remaining8;
}

char *FastInt32ToBufferLeft( int32 value, char *buffer )
{
	uint32 magnitude = value;
	if ( value < 0 )
	{
		*buffer++ = '-';
		magnitude = -static_cast<uint32>( value );
	}
	return FastUInt32ToBufferLeft( magnitude, buffer );
}

char *FastUInt64ToBufferLeft( uint64 value, char *buffer )
{
	const char *pair = NULL;
	uint32 low = value;
	if ( low == value )
		return FastUInt32ToBufferLeft( low, buffer );
	uint64 high = value / 1000000000;
	buffer = FastUInt64ToBufferLeft( high, buffer );
	low = value - high * 1000000000;
	int digits;
	digits = low / 10000000;
#line 836
	GOOGLE_DCHECK_LT( digits, 100 );
	pair = two_ASCII_digits[digits];
	buffer[0] = pair[0];
	buffer[1] = pair[1];
	buffer += 2;
	low -= digits * 10000000;
	digits = low / 100000;
	pair = two_ASCII_digits[digits];
	buffer[0] = pair[0];
	buffer[1] = pair[1];
	buffer += 2;
	low -= digits * 100000;
	digits = low / 1000;
	pair = two_ASCII_digits[digits];
	buffer[0] = pair[0];
	buffer[1] = pair[1];
	buffer += 2;
	low -= digits * 1000;
	digits = low / 10;
	pair = two_ASCII_digits[digits];
	buffer[0] = pair[0];
	buffer[1] = pair[1];
	buffer += 2;
	low -= digits * 10;
	digits = low;
	*buffer++ = '0' + digits;
	*buffer = 0;
	return buffer;
}

char *FastInt64ToBufferLeft( int64 value, char *buffer )
{
	uint64 magnitude = value;
	if ( value < 0 )
	{
		*buffer++ = '-';
		magnitude = -static_cast<uint64>( value );
	}
	return FastUInt64ToBufferLeft( magnitude, buffer );
}

string SimpleItoa( int value )
{
	char buffer[kFastToBufferSize];
	return string( FastInt32ToBuffer( value, buffer ) );
}

string SimpleItoa( unsigned int value )
{
	char buffer[kFastToBufferSize];
	return string( buffer, FastUInt32ToBufferLeft( value, buffer ) );
}

string SimpleItoa( long value )
{
	char buffer[kFastToBufferSize];
	return string( FastInt32ToBuffer( value, buffer ) );
}

string SimpleItoa( unsigned long value )
{
	char buffer[kFastToBufferSize];
	return string( buffer, FastUInt32ToBufferLeft( value, buffer ) );
}

string SimpleItoa( long long value )
{
	char buffer[kFastToBufferSize];
	return string( FastInt64ToBuffer( value, buffer ) );
}

string SimpleItoa( unsigned long long value )
{
	char buffer[kFastToBufferSize];
	return string( buffer, FastUInt64ToBufferLeft( value, buffer ) );
}

string SimpleDtoa( double value )
{
	char buffer[kDoubleToBufferSize];
	return string( DoubleToBuffer( value, buffer ) );
}

string SimpleFtoa( float value )
{
	char buffer[kFloatToBufferSize];
	return string( FloatToBuffer( value, buffer ) );
}

static bool IsValidFloatChar( char c )
{
	return ( c >= '0' && c <= '9' ) || c == 'e' || c == 'E' || c == '+' || c == '-';
}

void DelocalizeRadix( char *p )
{
	if ( strchr( p, '.' ) )
		return;
	while ( IsValidFloatChar( *p ) )
		++p;
	if ( !*p )
		return;
	*p++ = '.';
	if ( !IsValidFloatChar( *p ) && *p )
	{
		char *dest = p;
		do
		{
			++p;
		} while ( !IsValidFloatChar( *p ) && *p );
		memmove( dest, p, strlen( p ) + 1 );
	}
}

char *DoubleToBuffer( double value, char *buffer )
{
	if ( value == std::numeric_limits<double>::infinity() )
	{
		strcpy( buffer, "inf" );
		return buffer;
	}
	if ( value == -std::numeric_limits<double>::infinity() )
	{
		strcpy( buffer, "-inf" );
		return buffer;
	}
	if ( IsNaN( value ) )
	{
		strcpy( buffer, "nan" );
		return buffer;
	}

	int snprintf_result = snprintf( buffer, kDoubleToBufferSize, "%.*g", DBL_DIG, value );
#line 1031
	GOOGLE_DCHECK( snprintf_result > 0 && snprintf_result < kDoubleToBufferSize );
	volatile double parsed = strtod( buffer, NULL );
	if ( value != parsed )
	{
		int snprintf_result = snprintf( buffer, kDoubleToBufferSize, "%.*g", DBL_DIG + 2, value );
#line 1045
		GOOGLE_DCHECK( snprintf_result > 0 && snprintf_result < kDoubleToBufferSize );
	}
	DelocalizeRadix( buffer );
	return buffer;
}

bool safe_strtof( const char *s, float *value )
{
	char *end;
	errno = 0;
	*value = strtof( s, &end );
	return *s && !*end && !errno;
}

char *FloatToBuffer( float value, char *buffer )
{
	if ( value == std::numeric_limits<double>::infinity() )
	{
		strcpy( buffer, "inf" );
		return buffer;
	}
	if ( value == -std::numeric_limits<double>::infinity() )
	{
		strcpy( buffer, "-inf" );
		return buffer;
	}
	if ( IsNaN( value ) )
	{
		strcpy( buffer, "nan" );
		return buffer;
	}

	int snprintf_result = snprintf( buffer, kFloatToBufferSize, "%.*g", FLT_DIG, value );
#line 1086
	GOOGLE_DCHECK( snprintf_result > 0 && snprintf_result < kFloatToBufferSize );
	float parsed;
	if ( !safe_strtof( buffer, &parsed ) || value != parsed )
	{
		int snprintf_result = snprintf( buffer, kFloatToBufferSize, "%.*g", FLT_DIG + 2, value );
#line 1094
		GOOGLE_DCHECK( snprintf_result > 0 && snprintf_result < kFloatToBufferSize );
	}
	DelocalizeRadix( buffer );
	return buffer;
}

string LocalizeRadix( const char *s, const char *dot )
{
	char temp[16];
	int size = sprintf( temp, "%.1f", 1.5 );
#line 1117
	GOOGLE_DCHECK_EQ( temp[0], '1' );
	GOOGLE_DCHECK_EQ( temp[size-1], '5' );
	GOOGLE_DCHECK_LE( size, 6 );
	string result;
	result.reserve( strlen( s ) + size - 3 );
	result.append( s, dot );
	result.append( temp + 1, size - 2 );
	result.append( dot + 1 );
	return result;
}

double NoLocaleStrtod( const char *s, char **end )
{
	char *stop;
	double value = strtod( s, &stop );
	if ( end )
		*end = stop;
	if ( *stop != '.' )
		return value;
	string localized = LocalizeRadix( s, stop );
	const char *start = localized.c_str();
	char *finish;
	value = strtod( start, &finish );
	if ( finish - start > stop - s && end )
	{
		size_t extra = localized.size() - strlen( s );
		*end = const_cast<char *>( s ) + ( finish - start ) - extra;
	}
	return value;
}

}
}
