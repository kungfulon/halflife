#ifdef SW_ENGINE
#define HL_ENGINE_CORE_ONLY
#elif defined( HW_ENGINE )
#define HL_ENGINE_BRUSH_ONLY
#endif

#include "engine_common.h"
#include <ctype.h>
#include "server_internal.h"
#include "cvar_internal.h"
#include "host_cmd.h"
#include "sv_proto.h"
#include "client_api.h"
#include "unicode_strtools_c.h"
#include "info.h"
#include "ifilesystem.h"
#include "../common/stricmp.h"

delta_t *SV_LookupDelta( char *name );

char *gpszAppName = "Half-Life";
char gpszVersionString[32];
char gpszProductString[32];

static char *largv[58];
static char *const argvdummy = " ";
static char *safeargvs[] =
{
	"-stdvid", "-nolan", "-nosound", "-nocdaudio", "-nojoy", "-nomouse", "-dibonly"
};

qboolean com_ignorecolons = false;
static qboolean s_com_token_unget;
char com_token[2048];
int com_argc;
char **com_argv;
char com_cmdline[256];
char serverinfo[256];

char *Info_Serverinfo( void )
{
	return serverinfo;
}

void Q_memset( void *dest, int fill, int count )
{
	memset( dest, fill, count );
}

void Q_memcpy( void *dest, const void *src, int count )
{
	memcpy( dest, src, count );
}

int Q_memcmp( void *m1, void *m2, int count )
{
	int byteLoops = count & 3;
	int numLoops = count >> 2;
	int i;

	for ( i = 0; i < numLoops; i++ )
		if ( ((int *)m1)[i] != ((int *)m2)[i] )
			return -1;

	// The server's remainder loop starts at the base of each buffer.
	for ( i = 0; i < byteLoops; i++ )
		if ( ((byte *)m1)[i] != ((byte *)m2)[i] )
			return -1;
	return 0;
}

void Q_strcpy( char *dest, const char *src )
{
	while ( dest && src && *src )
		*dest++ = *src++;
	*dest = 0;
}

void Q_strncpy( char *dest, const char *src, int count )
{
	strncpy( dest, src, count );
}

void Q_strncpy_s( char *dest, const char *src, int count )
{
	Q_strncpy( dest, src, count );
	dest[count - 1] = 0;
}

int Q_strlen( const char *str )
{
	int count = 0;
	if ( str )
	{
		while ( str[count] )
			count++;
	}
	return count;
}

char *Q_strrchr( char *s, char c )
{
	int len = Q_strlen( s );
	s += len;
	while ( len-- )
		if ( *--s == c )
			return s;
	return NULL;
}

void Q_strcat( char *dest, char *src )
{
	dest += Q_strlen( dest );
	Q_strcpy( dest, src );
}

int Q_strcmp( const char *s1, const char *s2 )
{
	if ( !s1 || !s2 )
		return -1;
	while ( 1 )
	{
		if ( *s1 != *s2 )
			return -1;
		if ( !*s1 )
			break;
		s1++;
		s2++;
	}
	return 0;
}

int Q_strncmp( const char *s1, const char *s2, int count )
{
	if ( !s1 || !s2 )
		return -1;
	while ( 1 )
	{
		if ( !count-- )
			return 0;
		if ( *s1 != *s2 )
			return -1;
		if ( !*s1 )
			break;
		s1++;
		s2++;
	}
	return 0;
}

int Q_strncasecmp( const char *s1, const char *s2, int n )
{
	int c1, c2;

	if ( !s1 )
		return -1;
	if ( !s2 )
		return 1;
	return strnicmp( s1, s2, n );
}

int Q_strcasecmp( const char *s1, const char *s2 )
{
	return Q_strncasecmp( s1, s2, 99999 );
}

int Q_stricmp( const char *s1, const char *s2 )
{
	return Q_strcasecmp( s1, s2 );
}

int Q_strnicmp( const char *s1, const char *s2, int n )
{
	return Q_strncasecmp( s1, s2, n );
}

int Q_atoi( const char *str )
{
	int val = 0, sign = 1, c;

	if ( *str == '-' )
	{
		sign = -1;
		str++;
	}

	if ( str[0] == '0' && ( str[1] == 'x' || str[1] == 'X' ) )
	{
		str += 2;
		while ( 1 )
		{
			c = *str++;
			if ( c >= '0' && c <= '9' )
				val = ( val << 4 ) + c - '0';
			else if ( c >= 'a' && c <= 'f' )
				val = ( val << 4 ) + c - 'a' + 10;
			else if ( c >= 'A' && c <= 'F' )
				val = ( val << 4 ) + c - 'A' + 10;
			else
				return val * sign;
		}
	}

	if ( *str == '\'' )
		return sign * str[1];

	while ( 1 )
	{
		c = *str++;
		if ( c < '0' || c > '9' )
			return val * sign;
		val = val * 10 + c - '0';
	}
}

float Q_atof( const char *str )
{
	double val;
	int sign;
	int c;
	int decimal, total;

	if ( *str == '-' )
	{
		sign = -1;
		str++;
	}
	else
		sign = 1;

	val = 0;
	if ( str[0] == '0' && ( str[1] == 'x' || str[1] == 'X' ) )
	{
		str += 2;
		while ( 1 )
		{
			c = *str++;
			if ( c >= '0' && c <= '9' )
				val = val * 16 + c - '0';
			else if ( c >= 'a' && c <= 'f' )
				val = val * 16 + c - 'a' + 10;
			else if ( c >= 'A' && c <= 'F' )
				val = val * 16 + c - 'A' + 10;
			else
				return val * sign;
		}
	}

	if ( *str == '\'' )
		return sign * str[1];

	decimal = -1;
	total = 0;
	while ( 1 )
	{
		c = *str++;
		if ( c == '.' || c == ',' )
		{
			decimal = total;
			continue;
		}
		if ( c < '0' || c > '9' )
			break;
		val = val * 10 + c - '0';
		total++;
	}

	if ( decimal == -1 )
		return val * sign;

	while ( total > decimal )
	{
		val /= 10;
		total--;
	}
	return val * sign;
}

char *Q_strlwr( char *src )
{
	char *p;
	for ( p = src; *p; p++ )
		*p = tolower( *p );
	return p;
}

int Q_FileNameCmp( char *file1, char *file2 )
{
	while ( 1 )
	{
		if ( !( *file1 == '/' && *file2 == '\\' ) &&
			!( *file2 == '/' && *file1 == '\\' ) &&
			tolower( *file1 ) != tolower( *file2 ) )
			return -1;
		if ( !*file1 )
			return 0;
		file1++;
		if ( !*file2++ )
			return 0;
	}
}

char *Q_strstr( const char *s1, const char *search )
{
	return strstr( s1, search );
}

uint64 Q_strtoull( char *str )
{
	uint64 iResult = 0;
	int isNegative = 0;

	while ( *str == ' ' || *str == '\t' )
		str++;

	if ( *str == '+' )
		str++;
	else if ( *str == '-' )
	{
		isNegative = 1;
		str++;
	}

	while ( *str >= '0' && *str <= '9' )
	{
		if ( !isNegative )
			iResult = iResult * 10 + ( *str - '0' );
		else
			iResult = iResult * 10 - ( *str - '0' );
		str++;
	}
	return iResult;
}

qboolean Q_striprefix( const char *str, const char *prefix )
{
	if ( !str || !prefix )
		return false;
	while ( *str && *prefix && tolower( *str ) == tolower( *prefix ) )
	{
		str++;
		prefix++;
	}
	return !*prefix;
}

unsigned char COM_Nibble( char c )
{
	if ( c >= '0' && c <= '9' )
		return c - '0';
	if ( c >= 'A' && c <= 'F' )
		return c - 'A' + 10;
	if ( c >= 'a' && c <= 'f' )
		return c - 'a' + 10;
	return '0';
}

void COM_HexConvert( const char *pszInput, int nInputLength, unsigned char *pOutput )
{
	unsigned char *p = pOutput;
	int i;
	const char *pIn;
	for ( i = 0; i < nInputLength; i += 2 )
	{
		pIn = &pszInput[i];
		*p = ( COM_Nibble( pIn[0] ) << 4 ) | COM_Nibble( pIn[1] );
		p++;
	}
}

char *COM_BinPrintf( unsigned char *buf, int nLen )
{
	static char szReturn[4096];
	unsigned char c;
	char szChunk[10];
	int i;

	Q_memset( szReturn, 0, sizeof( szReturn ) );
	for ( i = 0; i < nLen; i++ )
	{
		c = buf[i];
		snprintf( szChunk, sizeof( szChunk ), "%02x", c );
		strncat( szReturn, szChunk, sizeof( szReturn ) - strlen( szReturn ) - 1 );
	}
	return szReturn;
}

void COM_ExplainDisconnection( qboolean bPrint, char *fmt, ... )
{
	va_list argptr;
	static char string[1024];
	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );

	Q_strncpy( gszDisconnectReason, string, sizeof( gszDisconnectReason ) - 1 );
	gszDisconnectReason[sizeof( gszDisconnectReason ) - 1] = 0;
	gfExtendedError = true;
	if ( bPrint && gszDisconnectReason[0] != '#' )
		Con_Printf( "%s\n", gszDisconnectReason );
}

void COM_ExtendedExplainDisconnection( qboolean bPrint, char *fmt, ... )
{
	va_list argptr;
	static char string[1024];
	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );

	Q_strncpy( gszExtendedDisconnectReason, string, sizeof( gszExtendedDisconnectReason ) - 1 );
	gszExtendedDisconnectReason[sizeof( gszExtendedDisconnectReason ) - 1] = 0;
	if ( bPrint && gszExtendedDisconnectReason[0] != '#' )
		Con_Printf( "%s\n", gszExtendedDisconnectReason );
}

qboolean bigendien;
short (*BigShort)(short);
short (*LittleShort)(short);
int32 (*BigLong)(int32);
int32 (*LittleLong)(int32);
float (*BigFloat)(float);
float (*LittleFloat)(float);

short ShortSwap( short l )
{
	byte b1 = l & 255, b2 = ( l >> 8 ) & 255;
	return ( b1 << 8 ) + b2;
}

short ShortNoSwap( short l )
{
	return l;
}

int32 LongSwap( int32 l )
{
	byte b1, b2, b3, b4;
	b1 = l & 255;
	b2 = ( l >> 8 ) & 255;
	b3 = ( l >> 16 ) & 255;
	b4 = ( l >> 24 ) & 255;
	return ( b1 << 24 ) + ( b2 << 16 ) + ( b3 << 8 ) + b4;
}

int32 LongNoSwap( int32 l )
{
	return l;
}

float FloatSwap( float f )
{
	union
	{
		float f;
		byte b[4];
	} dat1, dat2;
	dat1.f = f;
	dat2.b[0] = dat1.b[3];
	dat2.b[1] = dat1.b[2];
	dat2.b[2] = dat1.b[1];
	dat2.b[3] = dat1.b[0];
	return dat2.f;
}

float FloatNoSwap( float f )
{
	return f;
}

void MSG_WriteChar( sizebuf_t *sb, int c )
{
	byte *buf = SZ_GetSpace( sb, 1 );
	buf[0] = c;
}

void MSG_WriteByte( sizebuf_t *sb, int c )
{
	byte *buf = SZ_GetSpace( sb, 1 );
	buf[0] = c;
}

void MSG_WriteShort( sizebuf_t *sb, int c )
{
	byte *buf = SZ_GetSpace( sb, 2 );
	buf[0] = c;
	buf[1] = c >> 8;
}

void MSG_WriteWord( sizebuf_t *sb, int c )
{
	byte *buf = SZ_GetSpace( sb, 2 );
	buf[0] = c;
	buf[1] = c >> 8;
}

void MSG_WriteLong( sizebuf_t *sb, int c )
{
	byte *buf = SZ_GetSpace( sb, 4 );
	buf[0] = c;
	buf[1] = c >> 8;
	buf[2] = c >> 16;
	buf[3] = c >> 24;
}

void MSG_WriteFloat( sizebuf_t *sb, float f )
{
	union { float f; int l; } dat;
	dat.f = f;
	dat.l = LittleLong( dat.l );
	SZ_Write( sb, &dat.l, 4 );
}

void MSG_WriteString( sizebuf_t *sb, const char *s )
{
	if ( !s )
		SZ_Write( sb, "", 1 );
	else
		SZ_Write( sb, s, Q_strlen( s ) + 1 );
}

void MSG_WriteBuf( sizebuf_t *sb, int iSize, void *buf )
{
	if ( buf )
		SZ_Write( sb, buf, iSize );
}

void MSG_WriteAngle( sizebuf_t *sb, float f )
{
	f = fmod( f, 360.0 );
	MSG_WriteByte( sb, (int)( f * 256 / 360 ) & 255 );
}

void MSG_WriteHiresAngle( sizebuf_t *sb, float f )
{
	f = fmod( f, 360.0 );
	MSG_WriteShort( sb, (int)( f * 65536 / 360 ) & 65535 );
}

void MSG_WriteUsercmd( sizebuf_t *buf, usercmd_t *to, usercmd_t *from )
{
	delta_t **ppdesc = DELTA_LookupRegistration( "usercmd_t" );
	MSG_StartBitWriting( buf );
	DELTA_WriteDelta( (byte *)from, (byte *)to, true, *ppdesc, NULL );
	MSG_EndBitWriting( buf );
}

typedef struct
{
	int nCurOutputBit;
	unsigned char *pOutByte;
	sizebuf_t *pbuf;
} bf_write_t;

typedef struct
{
	int msg_readcount;
	sizebuf_t *pbuf;
	int nBitFieldReadStartByte;
	int nBytesRead;
	int nCurInputBit;
	unsigned char *pInByte;
} bf_read_t;

static bf_write_t bfwrite;
static bf_read_t bfread;

void COM_BitOpsInit( void )
{
	Q_memset( &bfwrite, 0, sizeof( bfwrite ) );
	Q_memset( &bfread, 0, sizeof( bfread ) );
}

const uint32 BITTABLE[33] =
{
	0x00000001, 0x00000002, 0x00000004, 0x00000008,
	0x00000010, 0x00000020, 0x00000040, 0x00000080,
	0x00000100, 0x00000200, 0x00000400, 0x00000800,
	0x00001000, 0x00002000, 0x00004000, 0x00008000,
	0x00010000, 0x00020000, 0x00040000, 0x00080000,
	0x00100000, 0x00200000, 0x00400000, 0x00800000,
	0x01000000, 0x02000000, 0x04000000, 0x08000000,
	0x10000000, 0x20000000, 0x40000000, 0x80000000,
	0x00000000
};

const uint32 ROWBITTABLE[33] =
{
	0x00000000, 0x00000001, 0x00000003, 0x00000007,
	0x0000000f, 0x0000001f, 0x0000003f, 0x0000007f,
	0x000000ff, 0x000001ff, 0x000003ff, 0x000007ff,
	0x00000fff, 0x00001fff, 0x00003fff, 0x00007fff,
	0x0000ffff, 0x0001ffff, 0x0003ffff, 0x0007ffff,
	0x000fffff, 0x001fffff, 0x003fffff, 0x007fffff,
	0x00ffffff, 0x01ffffff, 0x03ffffff, 0x07ffffff,
	0x0fffffff, 0x1fffffff, 0x3fffffff, 0x7fffffff,
	0xffffffff
};

const uint32 INVBITTABLE[33] =
{
	0xfffffffe, 0xfffffffd, 0xfffffffb, 0xfffffff7,
	0xffffffef, 0xffffffdf, 0xffffffbf, 0xffffff7f,
	0xfffffeff, 0xfffffdff, 0xfffffbff, 0xfffff7ff,
	0xffffefff, 0xffffdfff, 0xffffbfff, 0xffff7fff,
	0xfffeffff, 0xfffdffff, 0xfffbffff, 0xfff7ffff,
	0xffefffff, 0xffdfffff, 0xffbfffff, 0xff7fffff,
	0xfeffffff, 0xfdffffff, 0xfbffffff, 0xf7ffffff,
	0xefffffff, 0xdfffffff, 0xbfffffff, 0x7fffffff,
	0xffffffff
};

void MSG_WriteOneBit( int nValue )
{
	if ( bfwrite.nCurOutputBit >= 8 )
	{
		SZ_GetSpace( bfwrite.pbuf, 1 );
		bfwrite.nCurOutputBit = 0;
		bfwrite.pOutByte++;
	}

	if ( bfwrite.pbuf->flags & FSB_OVERFLOWED )
		return;

	if ( nValue )
		*bfwrite.pOutByte |= BITTABLE[bfwrite.nCurOutputBit++];
	else
		*bfwrite.pOutByte &= INVBITTABLE[bfwrite.nCurOutputBit++];
}

void MSG_StartBitWriting( sizebuf_t *buf )
{
	bfwrite.nCurOutputBit = 0;
	bfwrite.pOutByte = &buf->data[buf->cursize];
	bfwrite.pbuf = buf;
}

qboolean MSG_IsBitWriting()
{
	return bfwrite.pbuf != NULL;
}

void MSG_EndBitWriting( sizebuf_t *buf )
{
	int nPadBitsNeeded;
	unsigned char cmask;
	int nBytesAdded;

	if ( bfwrite.pbuf->flags & FSB_OVERFLOWED )
		return;

	nPadBitsNeeded = 8 - bfwrite.nCurOutputBit;
	cmask = 0xff >> nPadBitsNeeded;
	*bfwrite.pOutByte &= cmask;
	SZ_GetSpace( bfwrite.pbuf, 1 );

	bfwrite.nCurOutputBit = 0;
	bfwrite.pOutByte = NULL;
	bfwrite.pbuf = NULL;
}

// The bit stream uses unaligned 32-bit accesses. Its backing store needs
// padding, and an exact byte boundary is represented by bit 8 until advanced.
void MSG_WriteBits( uint32 data, int numbits )
{
	uint32 d;
	uint32 reserveBytes = 0;

	if ( numbits < 32 )
	{
		if ( data >= ( 1u << numbits ) )
			data = ROWBITTABLE[numbits];
	}

	if ( bfwrite.nCurOutputBit >= 8 )
	{
		reserveBytes++;
		bfwrite.nCurOutputBit = 0;
		bfwrite.pOutByte++;
	}

	d = bfwrite.nCurOutputBit + numbits;
	if ( d > 32 )
	{
		SZ_GetSpace( bfwrite.pbuf, reserveBytes + 4 );
		if ( bfwrite.pbuf->flags & FSB_OVERFLOWED )
			return;

		*(uint32 *)bfwrite.pOutByte &= ROWBITTABLE[bfwrite.nCurOutputBit];
		*(uint32 *)bfwrite.pOutByte |= data << bfwrite.nCurOutputBit;

		data >>= 32 - bfwrite.nCurOutputBit;
		bfwrite.nCurOutputBit = d & 7;

		bfwrite.pOutByte += 4;
		*(uint32 *)bfwrite.pOutByte = 0;
		*(uint32 *)bfwrite.pOutByte |= data;
	}
	else
	{
		int length = d >> 3;
		d &= 7;
		if ( !d )
			length--;

		SZ_GetSpace( bfwrite.pbuf, reserveBytes + length );
		if ( bfwrite.pbuf->flags & FSB_OVERFLOWED )
			return;

		*(uint32 *)bfwrite.pOutByte &= ROWBITTABLE[bfwrite.nCurOutputBit];
		*(uint32 *)bfwrite.pOutByte |= data << bfwrite.nCurOutputBit;

		bfwrite.nCurOutputBit = d ? d : 8;
		bfwrite.pOutByte += length;
	}
}

void MSG_WriteSBits( int data, int numbits )
{
	uint32 uidata;
	if ( numbits < 32 )
	{
		int sigbits = numbits - 1;
		int maxnum = ( 1 << sigbits ) - 1;
		if ( data > maxnum )
			data = maxnum;
		else if ( data < -maxnum )
			data = -maxnum;
	}

	if ( data < 0 )
		MSG_WriteOneBit( 1 );
	else
		MSG_WriteOneBit( 0 );

	uidata = abs( data );
	MSG_WriteBits( uidata, numbits - 1 );
}

void MSG_WriteBitString( const char *p )
{
	unsigned char *pch = (unsigned char *)p;
	while ( *pch )
	{
		MSG_WriteBits( *pch, 8 );
		pch++;
	}
	MSG_WriteBits( (char)*pch, 8 );
}

void MSG_WriteBitData( void *src, int length )
{
	int i;
	unsigned char *p = src;
	for ( i = 0; i < length; i++ )
	{
		MSG_WriteBits( *p, 8 );
		p++;
	}
}

void MSG_WriteBitAngle( float fAngle, int numbits )
{
	int d;
	uint32 mask, shift;

	if ( numbits < 32 )
	{
		shift = 1u << numbits;
		mask = shift - 1;
	}
	else
	{
		Sys_Error( "Can't write bit angle with 32 bits precision\n" );
		return;
	}

	fAngle = fmod( fAngle, 360.0 );
	d = (int)( fAngle * shift ) / 360;
	MSG_WriteBits( d & mask, numbits );
}

float MSG_ReadBitAngle( int numbits )
{
	float fReturn;
	uint32 ui;
	float shift = 1 << numbits;
	ui = MSG_ReadBits( numbits );
	fReturn = ui * ( 360.0 / shift );
	return fReturn;
}

int MSG_CurrentBit( void )
{
	int nbits;

	if ( !bfread.pbuf )
		return msg_readcount * 8;

	nbits = bfread.nBytesRead * 8 + bfread.nCurInputBit;
	return nbits;
}

qboolean MSG_IsBitReading()
{
	return bfread.pbuf != NULL;
}

void MSG_StartBitReading( sizebuf_t *buf )
{
	bfread.msg_readcount = msg_readcount;
	bfread.nBitFieldReadStartByte = bfread.msg_readcount;
	bfread.nCurInputBit = 0;
	bfread.nBytesRead = 0;
	bfread.pInByte = &buf->data[bfread.msg_readcount];
	bfread.pbuf = buf;

	bfread.msg_readcount++;
	if ( bfread.msg_readcount > buf->cursize )
		msg_badread = true;
}

void MSG_EndBitReading( sizebuf_t *buf )
{
	if ( bfread.msg_readcount > buf->cursize )
		msg_badread = true;
	msg_readcount = bfread.msg_readcount;
	bfread.nBitFieldReadStartByte = 0;
	bfread.nCurInputBit = 0;
	bfread.nBytesRead = 0;
	bfread.pInByte = NULL;
	bfread.pbuf = NULL;
}

int MSG_ReadOneBit( void )
{
	int nValue;
	if ( msg_badread )
		return 1;

	if ( bfread.nCurInputBit >= 8 )
	{
		bfread.msg_readcount++;
		bfread.nCurInputBit = 0;
		bfread.nBytesRead++;
		bfread.pInByte++;
	}

	if ( bfread.msg_readcount > bfread.pbuf->cursize )
	{
		msg_badread = true;
		return 1;
	}

	nValue = *bfread.pInByte & BITTABLE[bfread.nCurInputBit++];
	return nValue != 0;
}

uint32 MSG_ReadBits( int numbits )
{
	uint32 r, post, d;
	if ( msg_badread )
		return 1;

	if ( bfread.nCurInputBit >= 8 )
	{
		bfread.msg_readcount++;
		bfread.nCurInputBit = 0;
		bfread.nBytesRead++;
		bfread.pInByte++;
	}

	d = bfread.nCurInputBit + numbits;
	if ( d > 32 )
	{
		r = *(uint32 *)bfread.pInByte >> bfread.nCurInputBit;
		bfread.pInByte += 4;
		r |= ( *(uint32 *)bfread.pInByte & ROWBITTABLE[(int)d & 7] ) << ( 32 - bfread.nCurInputBit );

		bfread.msg_readcount += 4;
		bfread.nBytesRead += 4;
		bfread.nCurInputBit = (int)d & 7;
	}
	else
	{
		r = ( *(uint32 *)bfread.pInByte >> bfread.nCurInputBit ) & ROWBITTABLE[numbits];
		if ( !( d & 7 ) )
		{
			bfread.nCurInputBit = 8;
			post = ( d >> 3 ) - 1;
		}
		else
		{
			bfread.nCurInputBit = d & 7;
			post = d >> 3;
		}

		bfread.pInByte += post;
		bfread.msg_readcount += post;
		bfread.nBytesRead += post;
	}

	if ( bfread.msg_readcount > bfread.pbuf->cursize )
	{
		msg_badread = true;
		return 1;
	}
	return r;
}

uint32 MSG_PeekBits( int numbits )
{
	uint32 r;
	bf_read_t savebf = bfread;
	r = MSG_ReadBits( numbits );
	bfread = savebf;
	return r;
}

int MSG_ReadSBits( int numbits )
{
	int r, nSignBit = MSG_ReadOneBit();
	r = MSG_ReadBits( numbits - 1 );
	if ( nSignBit )
		r = -r;
	return r;
}

char *MSG_ReadBitString( void )
{
	static char buf[8192];
	char c, *p = buf;

	buf[0] = 0;
	while ( !msg_badread && ( c = MSG_ReadBits( 8 ) ) )
		*p++ = c;
	*p = 0;
	return buf;
}

int MSG_ReadBitData( void *dest, int length )
{
	int i, readlen = length;
	unsigned char *p = dest;

	for ( i = 0; i < readlen; i++ )
		*p++ = MSG_ReadBits( 8 );
	return readlen;
}

float MSG_ReadBitCoord( void )
{
	int intval, fractval, signbit;
	float value = 0;

	intval = MSG_ReadOneBit();
	fractval = MSG_ReadOneBit();
	if ( intval || fractval )
	{
		signbit = MSG_ReadOneBit();
		if ( intval )
			intval = MSG_ReadBits( 12 );
		if ( fractval )
			fractval = MSG_ReadBits( 3 );
		value = intval + fractval * ( 1.0 / 8 );
		if ( signbit )
			value = -value;
	}
	return value;
}

void MSG_WriteBitCoord( const float f )
{
	int signbit = f <= -0.125;
	int intval = abs( (int)f );
	// The dedicated engine truncates before scaling the fractional field.
	int fractval = abs( (int)f * 8 ) & 7;

	MSG_WriteOneBit( intval );
	MSG_WriteOneBit( fractval );
	if ( intval || fractval )
	{
		MSG_WriteOneBit( signbit );
		if ( intval )
			MSG_WriteBits( intval, 12 );
		if ( fractval )
			MSG_WriteBits( fractval, 3 );
	}
}

void MSG_ReadBitVec3Coord( vec_t *fa )
{
	int xflag = MSG_ReadOneBit();
	int yflag = MSG_ReadOneBit();
	int zflag = MSG_ReadOneBit();
	if ( xflag )
		fa[0] = MSG_ReadBitCoord();
	if ( yflag )
		fa[1] = MSG_ReadBitCoord();
	if ( zflag )
		fa[2] = MSG_ReadBitCoord();
}

void MSG_WriteBitVec3Coord( const vec_t *fa )
{
	int xflag = fa[0] >= 0.125 || fa[0] <= -0.125;
	int yflag = fa[1] >= 0.125 || fa[1] <= -0.125;
	int zflag = fa[2] >= 0.125 || fa[2] <= -0.125;

	MSG_WriteOneBit( xflag );
	MSG_WriteOneBit( yflag );
	MSG_WriteOneBit( zflag );
	if ( xflag )
		MSG_WriteBitCoord( fa[0] );
	if ( yflag )
		MSG_WriteBitCoord( fa[1] );
	if ( zflag )
		MSG_WriteBitCoord( fa[2] );
}

float MSG_ReadCoord( sizebuf_t *sb )
{
	short coord = MSG_ReadShort();
	if ( msg_badread )
		return 0;
	return coord * ( 1.0f / 8 );
}

void MSG_WriteCoord( sizebuf_t *sb, const float f )
{
	MSG_WriteShort( sb, (int)( f * 8 ) );
}

void MSG_ReadVec3Coord( sizebuf_t *sb, float *fa )
{
	if ( MSG_IsBitReading() )
		MSG_ReadBitVec3Coord( fa );
	else
	{
		MSG_StartBitReading( sb );
		MSG_ReadBitVec3Coord( fa );
		MSG_EndBitReading( sb );
	}
}

void MSG_WriteVec3Coord( sizebuf_t *sb, const float *fa )
{
	if ( MSG_IsBitWriting() )
		MSG_WriteBitVec3Coord( fa );
	else
	{
		MSG_StartBitWriting( sb );
		MSG_WriteBitVec3Coord( fa );
		MSG_EndBitWriting( sb );
	}
}

int msg_readcount;
qboolean msg_badread;

void MSG_BeginReading( void )
{
	msg_readcount = 0;
	msg_badread = false;
}

int MSG_ReadChar( void )
{
	int c;
	if ( msg_readcount + 1 > net_message.cursize )
	{
		msg_badread = true;
		return -1;
	}
	c = (signed char)net_message.data[msg_readcount];
	msg_readcount += 1;
	return c;
}

int MSG_ReadByte( void )
{
	int c;
	if ( msg_readcount + 1 > net_message.cursize )
	{
		msg_badread = true;
		return -1;
	}
	c = net_message.data[msg_readcount];
	msg_readcount += 1;
	return c;
}

int MSG_ReadShort( void )
{
	int c;
	if ( msg_readcount + 2 > net_message.cursize )
	{
		msg_badread = true;
		return -1;
	}
	c = (short)( net_message.data[msg_readcount]
		+ ( net_message.data[msg_readcount + 1] << 8 ) );
	msg_readcount += 2;
	return c;
}

int MSG_ReadWord( void )
{
	int c;
	if ( msg_readcount + 2 > net_message.cursize )
	{
		msg_badread = true;
		return -1;
	}
	c = net_message.data[msg_readcount]
		+ ( net_message.data[msg_readcount + 1] << 8 );
	msg_readcount += 2;
	return c;
}

int MSG_ReadLong( void )
{
	int c;
	if ( msg_readcount + 4 > net_message.cursize )
	{
		msg_badread = true;
		return -1;
	}
	c = net_message.data[msg_readcount]
		+ ( net_message.data[msg_readcount + 1] << 8 )
		+ ( net_message.data[msg_readcount + 2] << 16 )
		+ ( net_message.data[msg_readcount + 3] << 24 );
	msg_readcount += 4;
	return c;
}

float MSG_ReadFloat( void )
{
	union { byte b[4]; float f; int l; } dat;
	dat.b[0] = net_message.data[msg_readcount];
	dat.b[1] = net_message.data[msg_readcount + 1];
	dat.b[2] = net_message.data[msg_readcount + 2];
	dat.b[3] = net_message.data[msg_readcount + 3];
	msg_readcount += 4;
	dat.l = LittleLong( dat.l );
	return dat.f;
}

int MSG_ReadBuf( int iSize, void *pbuf )
{
	if ( msg_readcount + iSize > net_message.cursize )
	{
		msg_badread = true;
		return -1;
	}
	Q_memcpy( pbuf, &net_message.data[msg_readcount], iSize );
	msg_readcount += iSize;
	return 1;
}

char *MSG_ReadString( void )
{
	static char string[8192];
	int l = 0, c;
	do
	{
		c = MSG_ReadChar();
		if ( c == -1 || !c )
			break;
		string[l] = c;
		l++;
	} while ( l < sizeof( string ) - 1 );

	string[l] = 0;
	return string;
}

char *MSG_ReadStringLine( void )
{
	static char string[2048];
	int l = 0, c;
	do
	{
		c = MSG_ReadChar();
		if ( c == -1 || !c || c == '\n' )
			break;
		string[l] = c;
		l++;
	} while ( l < sizeof( string ) - 1 );

	string[l] = 0;
	return string;
}

void MSG_SkipString( void )
{
	int c;
	do
	{
		c = MSG_ReadChar();
	} while ( c != -1 && c );
}

float MSG_ReadAngle( void )
{
	int angle = MSG_ReadChar();
	if ( msg_badread )
		return 0;
	return angle * ( 360.0 / 256 );
}

float MSG_ReadHiresAngle( void )
{
	int angle = MSG_ReadShort();
	if ( msg_badread )
		return 0;
	return angle * ( 360.0 / 65536 );
}

void MSG_ReadUsercmd( usercmd_t *to, usercmd_t *from )
{
	delta_t *pdesc = SV_LookupDelta( "usercmd_t" );
	MSG_StartBitReading( &net_message );
	DELTA_ParseDelta( (byte *)from, (byte *)to, pdesc, sizeof( *to ) );
	MSG_EndBitReading( &net_message );
	COM_NormalizeAngles( to->viewangles );
}

void SZ_Alloc( const char *name, sizebuf_t *buf, int startsize )
{
	if ( startsize < 256 )
		startsize = 256;
	buf->buffername = name;
	buf->data = Hunk_AllocName( startsize, (char *)name );
	buf->maxsize = startsize;
	buf->cursize = 0;
	buf->flags = 0;
}

void SZ_Clear( sizebuf_t *buf )
{
	buf->cursize = 0;
	buf->flags &= ~FSB_OVERFLOWED;
}

qboolean SZ_HasSpace( sizebuf_t *buf, int length )
{
	return buf->cursize + length <= buf->maxsize;
}

void *SZ_GetSpace( sizebuf_t *buf, int length )
{
	void *data;
	if ( buf->cursize + length > buf->maxsize )
	{
		if ( !( buf->flags & FSB_ALLOWOVERFLOW ) )
		{
			if ( !buf->maxsize )
				Sys_Error( "SZ_GetSpace:  Tried to write to an uninitialized sizebuf_t: %s", buf->buffername ? buf->buffername : "???" );
			else
				Sys_Error( "SZ_GetSpace: overflow without FSB_ALLOWOVERFLOW set on %s", buf->buffername ? buf->buffername : "???" );
		}

		if ( length > buf->maxsize )
		{
			if ( !( buf->flags & FSB_ALLOWOVERFLOW ) )
				Sys_Error( "SZ_GetSpace: %i is > full buffer size on %s", length, buf->buffername ? buf->buffername : "???" );
			else
				Con_DPrintf( "SZ_GetSpace: %i is > full buffer size on %s, ignoring", length, buf->buffername ? buf->buffername : "???" );
		}

		Con_Printf( "SZ_GetSpace: overflow on %s\n", buf->buffername ? buf->buffername : "???" );
		SZ_Clear( buf );
		buf->flags |= FSB_OVERFLOWED;
	}

	data = buf->data + buf->cursize;
	buf->cursize += length;
	return data;
}

void SZ_Write( sizebuf_t *buf, const void *data, int length )
{
	byte *pData = SZ_GetSpace( buf, length );
	if ( !( buf->flags & FSB_OVERFLOWED ) )
		Q_memcpy( pData, data, length );
}

void SZ_Print( sizebuf_t *buf, const char *data )
{
	int len = Q_strlen( data ) + 1;
	byte *pData;
	if ( buf->data[buf->cursize - 1] )
		pData = SZ_GetSpace( buf, len );
	else
		pData = (byte *)SZ_GetSpace( buf, len - 1 ) - 1;

	if ( !( buf->flags & FSB_OVERFLOWED ) )
		Q_memcpy( pData, data, len );
}

char *COM_SkipPath( char *pathname )
{
	char *last = pathname;
	while ( *pathname )
	{
		if ( *pathname == '/' || *pathname == '\\' )
			last = pathname + 1;
		pathname++;
	}
	return last;
}

void COM_StripExtension( char *in, char *out )
{
	char *in_current = in + Q_strlen( in );
	char *out_current = out + Q_strlen( in );
	int found_extension = 0;

	while ( in_current >= in )
	{
		if ( !found_extension && *in_current == '.' )
		{
			*out_current = 0;
			found_extension = 1;
		}
		else
		{
			if ( *in_current == '/' || *in_current == '\\' )
				found_extension = 1;
			*out_current = *in_current;
		}
		in_current--;
		out_current--;
	}
}

char *COM_FileExtension( char *in )
{
	static char exten[8];
	int i;
	while ( *in && *in != '.' )
		in++;
	if ( !*in )
		return "";

	in++;
	for ( i = 0; i < 7 && *in; i++, in++ )
		exten[i] = *in;
	exten[i] = 0;
	return exten;
}

char *COM_LastFileExtension( char *in )
{
	char *cur;
	int i = -1;
	if ( !in )
		return "";
	for ( cur = in; *cur; cur++ )
		if ( *cur == '.' )
			i = cur - in;

	if ( i < 0 )
		return "";
	return COM_FileExtension( in + i );
}

qboolean COM_HasFileExtension( char *in, char *ext )
{
	if ( !in || !ext )
		return false;
	if ( *ext == '.' )
		ext++;
	return !Q_strcmp( COM_LastFileExtension( in ), ext );
}

void COM_FileBase( char *in, char *out )
{
	COM_FileBase_s( in, out, -1 );
}

char *COM_FileBase_s( char *in, char *out, int size )
{
	int len, start, end;

	len = Q_strlen( in );
	if ( !len )
		return NULL;

	for ( end = len - 1; end > 0 && in[end] != '.' && in[end] != '/' && in[end] != '\\'; end-- )
		;
	if ( in[end] != '.' )
		end = len - 1;
	else
		end--;

	start = len - 1;
	while ( start >= 0 && in[start] != '/' && in[start] != '\\' )
		start--;
	if ( start < 0 )
		start = 0;
	else
		start++;
	len = end - start + 1;
	if ( size >= 0 && len >= size )
		return NULL;

	Q_strncpy( out, in + start, len );
	out[len] = 0;
	return out;
}

void COM_AddExtension( char *path, char *extension, int size )
{
	if ( !path || !extension || size <= 0 )
		return;
	if ( COM_HasFileExtension( path, extension ) )
		return;
	if ( *extension != '.' )
		strncat( path, ".", size - 1 );
	strncat( path, extension, size - 1 );
}

void COM_DefaultExtension( char *path, char *extension )
{
	char *src;
	src = path + Q_strlen( path ) - 1;

	while ( *src != '/' && src != path )
	{
		if ( *src == '.' )
			return;
		src--;
	}
	strncat( path, extension, 260 - strlen( src ) );
}

void COM_UngetToken( void )
{
	s_com_token_unget = true;
}

char *COM_Parse( char *data )
{
	int c, wchar, len = 0;
	qboolean bError;

	if ( s_com_token_unget )
	{
		s_com_token_unget = false;
		return data;
	}

	com_token[0] = 0;
	if ( !data )
		return NULL;

skipwhite:
	bError = V_UTF8ToUChar32( data, (uchar32 *)&wchar );
	while ( wchar <= ' ' && !bError )
	{
		if ( !wchar )
			return NULL;
		data = Q_UnicodeAdvance( data, 1 );
		bError = V_UTF8ToUChar32( data, (uchar32 *)&wchar );
	}

	c = *data;
	if ( c == '/' && data[1] == '/' )
	{
		while ( *data && *data != '\n' )
			data++;
		goto skipwhite;
	}

	if ( c == '"' )
	{
		data++;
		while ( 1 )
		{
			c = *data++;
			if ( c == '"' || !c || len >= sizeof( com_token ) - 1 )
			{
				com_token[len] = 0;
				return data;
			}
			com_token[len] = c;
			len++;
		}
	}

	if ( c == '{' || c == '}' || c == '(' || c == ')' || c == '\'' ||
		( !com_ignorecolons && c == ':' ) || c == ',' )
	{
		com_token[len] = c;
		len++;
		com_token[len] = 0;
		return data + 1;
	}

	do
	{
		com_token[len] = c;
		data++;
		len++;
		c = *data;
		if ( c == '{' || c == '}' || c == '(' || c == ')' || c == '\'' ||
			( !com_ignorecolons && c == ':' ) || c == ',' || len >= (int)sizeof( com_token ) - 1 )
			break;
	} while ( (unsigned)c > 32 );
	com_token[len] = 0;
	return data;
}

char *COM_ParseLine( char *data )
{
	int c, len = 0;
	if ( s_com_token_unget )
	{
		s_com_token_unget = false;
		return data;
	}

	com_token[0] = 0;
	if ( !data )
		return NULL;

	c = *data;
	do
	{
		com_token[len] = c;
		data++;
		len++;
		c = *data;
	} while ( c >= ' ' && len < (int)sizeof( com_token ) - 1 );
	com_token[len] = 0;
	if ( !c )
		return NULL;

	while ( ( c = *data ) < ' ' )
	{
		if ( !c )
			return NULL;
		data++;
	}
	return data;
}

int COM_TokenWaiting( char *buffer )
{
	char *p;
	for ( p = buffer; *p && *p != '\n'; p++ )
		if ( !isspace( *p ) || isalnum( *p ) )
			return 1;
	return 0;
}

int COM_CheckParm( char *parm )
{
	int i;
	for ( i = 1; i < com_argc; i++ )
	{
		if ( !com_argv[i] )
			continue;
		if ( !Q_strcmp( parm, com_argv[i] ) )
			return i;
	}
	return 0;
}

void COM_InitArgv( int argc, char **argv )
{
	qboolean safe = false;
	int i, j, n = 0;

	for ( i = 0; i < 50 && i < argc; i++ )
	{
		j = 0;
		while ( n < sizeof( com_cmdline ) - 1 && argv[i][j] )
			com_cmdline[n++] = argv[i][j++];
		if ( n < sizeof( com_cmdline ) - 1 )
			com_cmdline[n++] = ' ';
		else
			break;
	}
	com_cmdline[n] = 0;

	for ( com_argc = 0; com_argc < 50 && com_argc < argc; com_argc++ )
	{
		largv[com_argc] = argv[com_argc];
		if ( !Q_strcmp( "-safe", argv[com_argc] ) )
			safe = true;
	}

	if ( safe )
	{
		for ( i = 0; i < sizeof( safeargvs ) / sizeof( safeargvs[0] ); i++ )
			largv[com_argc++] = safeargvs[i];
	}
	largv[com_argc] = argvdummy;
	com_argv = largv;
}

static byte swaptest[2] = { 1, 0 };

void COM_Init( char *basedir )
{
	if ( *(short *)swaptest == 1 )
	{
		bigendien = false;
		BigShort = ShortSwap;
		LittleShort = ShortNoSwap;
		BigLong = LongSwap;
		LittleLong = LongNoSwap;
		BigFloat = FloatSwap;
		LittleFloat = FloatNoSwap;
	}
	else
	{
		bigendien = true;
		BigShort = ShortNoSwap;
		LittleShort = ShortSwap;
		BigLong = LongNoSwap;
		LittleLong = LongSwap;
		BigFloat = FloatNoSwap;
		LittleFloat = FloatSwap;
	}
	COM_BitOpsInit();
}

char *va( char *format, ... )
{
	va_list argptr;
	static int current;
	// The dedicated build advances by 16 bytes between calls.
	static char string[1024][16];

	current = ( current + 1 ) & 15;
	va_start( argptr, format );
	vsnprintf( string[current], 1024, format, argptr );
	va_end( argptr );
	return string[current];
}

char *vstr( vec_t *v )
{
	static int idx;
	static char string[16][1024];

	idx = ( idx + 1 ) & 15;
	snprintf( string[idx], 1024, "%.4f %.4f %.4f", v[0], v[1], v[2] );
	return string[idx];
}

int memsearch( byte *start, int count, int search )
{
	int i;
	for ( i = 0; i < count; i++ )
		if ( start[i] == search )
			return i;
	return -1;
}

char com_gamedir[260];
char com_clientfallback[260];

void COM_WriteFile( char *filename, void *data, int len )
{
	FileHandle_t handle;
	char name[260];

	snprintf( name, sizeof( name ), "%s", filename );
	COM_FixSlashes( name );
	COM_CreatePath( name );

	handle = FS_Open( name, "wb" );
	if ( !handle )
	{
		Sys_Printf( "COM_WriteFile: failed on %s\n", name );
		return;
	}
	Sys_Printf( "COM_WriteFile: %s\n", name );
	FS_Write( data, len, 1, handle );
	FS_Close( handle );
}

void COM_FixSlashes( char *pname )
{
	while ( *pname )
	{
		if ( *pname == '\\' )
			*pname = '/';
		pname++;
	}
}

void COM_CreatePath( char *path )
{
	char *ofs, old;
	for ( ofs = path + 1; *ofs; ofs++ )
	{
		if ( *ofs == '/' || *ofs == '\\' )
		{
			old = *ofs;
			*ofs = 0;
			FS_CreateDirHierarchy( path, NULL );
			*ofs = old;
		}
	}
}

void COM_CopyFile( char *netpath, char *cachepath )
{
	FileHandle_t in, out;
	int remaining, count;
	char buf[4096];

	in = FS_Open( netpath, "rb" );
	if ( !in )
		return;
	remaining = FS_Size( in );
	COM_CreatePath( cachepath );
	out = FS_Open( cachepath, "wb" );

	while ( remaining )
	{
		if ( remaining < sizeof( buf ) )
			count = remaining;
		else
			count = sizeof( buf );
		FS_Read( buf, count, 1, in );
		FS_Write( buf, count, 1, out );
		remaining -= count;
	}
	FS_Close( in );
	FS_Close( out );
}

int COM_ExpandFilename( char *filename )
{
	char netpath[260];
	FS_GetLocalPath( filename, netpath, sizeof( netpath ) );
	strcpy( filename, netpath );
	return filename[0] != 0;
}

int COM_FileSize( char *filename )
{
	FileHandle_t fp;
	int iSize = -1;
	fp = FS_Open( filename, "rb" );
	if ( fp )
	{
		iSize = FS_Size( fp );
		FS_Close( fp );
	}
	return iSize;
}

cache_user_t *loadcache;
byte *loadbuf;
int loadsize;

byte *COM_LoadFile( char *path, int usehunk, int *pLength )
{
	FileHandle_t hFile;
	byte *buf = NULL;
	char base[4096];
	int len;

	g_engdstAddrs.COM_LoadFile( &path, &usehunk, &pLength );
	if ( pLength )
		*pLength = 0;

	hFile = FS_Open( path, "rb" );
	if ( !hFile )
		return NULL;
	len = FS_Size( hFile );

	if ( !COM_FileBase_s( path, base, sizeof( base ) ) )
	{
		Sys_Error( "COM_LoadFile: bad path name for %s", path );
		FS_Close( hFile );
		return NULL;
	}
	base[32] = 0;

	if ( usehunk == 1 )
		buf = Hunk_AllocName( len + 1, base );
	else if ( usehunk == 2 )
		buf = Hunk_TempAlloc( len + 1 );
	else if ( usehunk == 0 )
		buf = Z_Malloc( len + 1 );
	else if ( usehunk == 3 )
		buf = Cache_Alloc( loadcache, len + 1, base );
	else if ( usehunk == 4 )
	{
		if ( len >= loadsize )
			buf = Hunk_TempAlloc( len + 1 );
		else
			buf = loadbuf;
	}
	else if ( usehunk == 5 )
		buf = Mem_Malloc( len + 1 );
	else
		Sys_Error( "COM_LoadFile: bad usehunk" );

	if ( !buf )
	{
		Sys_Error( "COM_LoadFile: not enough space for %s", path );
		FS_Close( hFile );
		return NULL;
	}

	buf[len] = 0;
	FS_Read( buf, len, 1, hFile );
	FS_Close( hFile );
	if ( pLength )
		*pLength = len;
	return buf;
}

void COM_FreeFile( void *buffer )
{
	g_engdstAddrs.COM_FreeFile( &buffer );
	if ( buffer )
		Mem_Free( buffer );
}

void COM_CopyFileChunk( FileHandle_t dst, FileHandle_t src, int nSize )
{
	int copysize;
	char copybuf[1024];

	while ( nSize > (int)sizeof( copybuf ) )
	{
		copysize = sizeof( copybuf );
		FS_Read( copybuf, copysize, 1, src );
		FS_Write( copybuf, copysize, 1, dst );
		nSize -= copysize;
	}

	FS_Read( copybuf, nSize, 1, src );
	FS_Write( copybuf, nSize, 1, dst );
	FS_Flush( src );
	FS_Flush( dst );
}

byte *COM_LoadFileLimit( char *path, int pos, int cbmax, int *pcbread, FileHandle_t *phFile )
{
	FileHandle_t hFile;
	byte *buf;
	int len, cbload;

	hFile = *phFile;
	if ( !hFile )
		hFile = FS_Open( path, "rb" );
	if ( !hFile )
		return NULL;

	len = FS_Size( hFile );
	if ( pos > len )
		Sys_Error( "COM_LoadFileLimit: invalid seek position for %s", path );
	FS_Seek( hFile, pos, FILESYSTEM_SEEK_HEAD );
	cbload = len > cbmax ? cbmax : len;
	*pcbread = cbload;
	buf = Hunk_TempAlloc( cbload + 1 );
	if ( !buf )
	{
		if ( path )
			Sys_Error( "COM_LoadFileLimit: not enough space for %s", path );
		FS_Close( hFile );
		return NULL;
	}

	buf[cbload] = 0;
	FS_Read( buf, cbload, 1, hFile );
	*phFile = hFile;
	return buf;
}

byte *COM_LoadHunkFile( char *path )
{
	return COM_LoadFile( path, 1, NULL );
}

byte *COM_LoadTempFile( char *path, int *pLength )
{
	return COM_LoadFile( path, 2, pLength );
}

void COM_LoadCacheFile( char *path, struct cache_user_s *cu )
{
	loadcache = cu;
	COM_LoadFile( path, 3, NULL );
}

byte *COM_LoadStackFile( char *path, void *buffer, int bufsize, int *length )
{
	byte *buf;
	loadbuf = buffer;
	loadsize = bufsize;
	buf = COM_LoadFile( path, 4, length );
	return buf;
}

void COM_Shutdown( void )
{
}

void COM_AddAppDirectory( char *pszBaseDir, const char *appName )
{
	FS_AddSearchPath( pszBaseDir, "PLATFORM" );
}

void COM_AddDefaultDir( char *pszDir )
{
	if ( pszDir && *pszDir )
		FileSystem_AddFallbackGameDir( pszDir );
}

void COM_StripTrailingSlash( char *ppath )
{
	int len = strlen( ppath );
	if ( len > 0 && ( ppath[len - 1] == '\\' || ppath[len - 1] == '/' ) )
		ppath[len - 1] = 0;
}

void COM_ParseDirectoryFromCmd( const char *pCmdName, char *pDirName, int nLen, const char *pDefault )
{
	const char *pParameter = NULL;
	int cmdParameterIndex = COM_CheckParm( (char *)pCmdName );

	if ( cmdParameterIndex && cmdParameterIndex < com_argc - 1 )
	{
		pParameter = com_argv[cmdParameterIndex + 1];
		if ( *pParameter == '+' || *pParameter == '-' )
			pParameter = NULL;
	}

	if ( pParameter )
		Q_strncpy_s( pDirName, pParameter, nLen );
	else if ( pDefault )
		Q_strncpy_s( pDirName, pDefault, nLen );
	else
		pDirName[0] = 0;

	COM_StripTrailingSlash( pDirName );
}

qboolean COM_SetupDirectories( void )
{
	char basedir[512];
	com_clientfallback[0] = 0;
	com_gamedir[0] = 0;

	COM_ParseDirectoryFromCmd( "-basedir", basedir, sizeof( basedir ), "valve" );
	COM_ParseDirectoryFromCmd( "-game", com_gamedir, sizeof( com_gamedir ), basedir );
	if ( !FileSystem_SetGameDirectory( basedir, com_gamedir[0] ? com_gamedir : NULL ) )
		return false;

	Info_SetValueForStarKey( serverinfo, "*gamedir", com_gamedir, 512 );
	return true;
}

static void COM_CheckPrintMap( dheader_t *header, const char *mapname, qboolean bShowOutdated )
{
	qboolean valid = header->version == BSPVERSION;
	if ( valid )
	{
		if ( !bShowOutdated )
			Con_Printf( "%s\n", mapname );
	}
	else if ( bShowOutdated )
		Con_Printf( "OUTDATED:  %s\n", mapname );
}

void COM_ListMaps( char *pszSubString )
{
	int nSubStringLen = 0, showOutdated;
	const char *findfn;

	if ( pszSubString && *pszSubString )
		nSubStringLen = strlen( pszSubString );

	Con_Printf( "-------------\n" );
	for ( showOutdated = 1; showOutdated >= 0; showOutdated-- )
	{
		char mapwild[64];
		strcpy( mapwild, "maps/*.bsp" );
		for ( findfn = Sys_FindFirst( mapwild, NULL ); findfn; findfn = Sys_FindNext( NULL ) )
		{
			char curDir[4096];

			if ( snprintf( curDir, sizeof( curDir ), "maps/%s", findfn ) < sizeof( curDir ) )
			{
				FileHandle_t fp;
				dheader_t header;
				char sz[64];
				FS_GetLocalPath( curDir, curDir, sizeof( curDir ) );
				if ( !strstr( curDir, com_gamedir ) )
					continue;

				if ( nSubStringLen && strnicmp( findfn, pszSubString, nSubStringLen ) )
					continue;

				memset( &header, 0, sizeof( header ) );
				if ( snprintf( sz, sizeof( sz ), "maps/%s", findfn ) < sizeof( sz ) )
				{
					fp = FS_Open( sz, "rb" );
					if ( fp )
					{
						FS_Read( &header, sizeof( header ), 1, fp );
						FS_Close( fp );
					}
					else
						Con_Printf( "Could not open map %s\n", sz );

					COM_CheckPrintMap( &header, findfn, showOutdated != 0 );
				}
				else
					Con_Printf( "Map name too long: %s\n", findfn );
			}
			else
				Con_Printf( "Map name too long: %s\n", findfn );
		}
		Sys_FindClose();
	}
}

void COM_Log( char *pszFile, char *fmt, ... )
{
	va_list argptr;
	char string[1024];
	FileHandle_t fp;
	char *pfilename = pszFile ? pszFile : "c:\\hllog.txt";

	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );

	fp = FS_Open( pfilename, "a+t" );
	if ( fp )
	{
		FS_FPrintf( fp, "%s", string );
		FS_Close( fp );
	}
}

byte *COM_LoadFileForMe( char *filename, int *pLength )
{
	return COM_LoadFile( filename, 5, pLength );
}

int COM_CompareFileTime( char *filename1, char *filename2, int *iCompare )
{
	int bRet = 0;

	*iCompare = 0;
	if ( filename1 && filename2 )
	{
		int32 ft1, ft2;
		ft1 = FS_GetFileTime( filename1 );
		ft2 = FS_GetFileTime( filename2 );
		if ( ft1 < ft2 )
			*iCompare = -1;
		else if ( ft1 > ft2 )
			*iCompare = 1;
		bRet = 1;
	}
	return bRet;
}

void COM_GetGameDir( char *szGameDir )
{
	if ( szGameDir )
		snprintf( szGameDir, sizeof( com_gamedir ) - 1, "%s", com_gamedir );
}

extern modinfo_t gmodinfo;

int COM_EntsForPlayerSlots( int nPlayers )
{
	int nMax = gmodinfo.num_edicts;
	int nWeaponSlots = 15;
	int i = COM_CheckParm( "-num_edicts" );

	if ( i && atoi( com_argv[i + 1] ) >= nMax )
		nMax = atoi( com_argv[i + 1] );
	return nMax + ( nPlayers - 1 ) * nWeaponSlots;
}

void COM_NormalizeAngles( vec_t *angles )
{
	int i;

	for ( i = 0; i < 3; i++ )
	{
		if ( angles[i] > 180.0 )
		{
			angles[i] = fmod( angles[i], 360.0 );
			angles[i] -= 360.0;
		}
		else if ( angles[i] < -180.0 )
		{
			angles[i] = fmod( angles[i], 360.0 );
			angles[i] += 360.0;
		}
	}
}

static unsigned char mungify_table[16] =
{
	0x7a, 0x64, 0x05, 0xf1, 0x1b, 0x9b, 0xa0, 0xb5, 0xca, 0xed, 0x61, 0x0d, 0x4a, 0xdf, 0x8e, 0xc7
};

static unsigned char mungify_table2[16] =
{
	0x05, 0x61, 0x7a, 0xed, 0x1b, 0xca, 0x0d, 0x9b, 0x4a, 0xf1, 0x64, 0xc7, 0xb5, 0x8e, 0xdf, 0xa0
};

static unsigned char mungify_table3[16] =
{
	0x20, 0x07, 0x13, 0x61, 0x03, 0x45, 0x17, 0x72, 0x0a, 0x2d, 0x48, 0x0c, 0x4a, 0x12, 0xa9, 0xb5
};

void COM_Munge( unsigned char *data, int len, int seq )
{
	int i, mungelen;
	int32 c, *pc;
	unsigned char *p;
	int j;

	mungelen = len & ~3;
	mungelen /= 4;
	for ( i = 0; i < mungelen; i++ )
	{
		pc = (int32 *)&data[i * 4];
		c = *pc;
		c ^= ~seq;
		c = LongSwap( c );

		p = (unsigned char *)&c;
		for ( j = 0; j < 4; j++ )
			*p++ ^= 0xa5 | ( j << j ) | j | mungify_table[( i + j ) & 15];

		c ^= seq;
		*pc = c;
	}
}

void COM_UnMunge( unsigned char *data, int len, int seq )
{
	int i, mungelen;
	int32 c, *pc;
	unsigned char *p;
	int j;

	mungelen = len & ~3;
	mungelen /= 4;
	for ( i = 0; i < mungelen; i++ )
	{
		pc = (int32 *)&data[i * 4];
		c = *pc;
		c ^= seq;

		p = (unsigned char *)&c;
		for ( j = 0; j < 4; j++ )
			*p++ ^= 0xa5 | ( j << j ) | j | mungify_table[( i + j ) & 15];

		c = LongSwap( c );
		c ^= ~seq;
		*pc = c;
	}
}

void COM_Munge2( unsigned char *data, int len, int seq )
{
	int i, mungelen;
	int32 c, *pc;
	unsigned char *p;
	int j;

	mungelen = len & ~3;
	mungelen /= 4;
	for ( i = 0; i < mungelen; i++ )
	{
		pc = (int32 *)&data[i * 4];
		c = *pc;
		c ^= ~seq;
		c = LongSwap( c );

		p = (unsigned char *)&c;
		for ( j = 0; j < 4; j++ )
			*p++ ^= 0xa5 | ( j << j ) | j | mungify_table2[( i + j ) & 15];

		c ^= seq;
		*pc = c;
	}
}

void COM_UnMunge2( unsigned char *data, int len, int seq )
{
	int i, mungelen;
	int32 c, *pc;
	unsigned char *p;
	int j;

	mungelen = len & ~3;
	mungelen /= 4;
	for ( i = 0; i < mungelen; i++ )
	{
		pc = (int32 *)&data[i * 4];
		c = *pc;
		c ^= seq;

		p = (unsigned char *)&c;
		for ( j = 0; j < 4; j++ )
			*p++ ^= 0xa5 | ( j << j ) | j | mungify_table2[( i + j ) & 15];

		c = LongSwap( c );
		c ^= ~seq;
		*pc = c;
	}
}

void COM_Munge3( unsigned char *data, int len, int seq )
{
	int i, mungelen;
	int32 c, *pc;
	unsigned char *p;
	int j;

	mungelen = len & ~3;
	mungelen /= 4;
	for ( i = 0; i < mungelen; i++ )
	{
		pc = (int32 *)&data[i * 4];
		c = *pc;
		c ^= ~seq;
		c = LongSwap( c );

		p = (unsigned char *)&c;
		for ( j = 0; j < 4; j++ )
			*p++ ^= 0xa5 | ( j << j ) | j | mungify_table3[( i + j ) & 15];

		c ^= seq;
		*pc = c;
	}
}

void COM_UnMunge3( unsigned char *data, int len, int seq )
{
	int i, mungelen;
	int32 c, *pc;
	unsigned char *p;
	int j;

	mungelen = len & ~3;
	mungelen /= 4;
	for ( i = 0; i < mungelen; i++ )
	{
		pc = (int32 *)&data[i * 4];
		c = *pc;
		c ^= seq;

		p = (unsigned char *)&c;
		for ( j = 0; j < 4; j++ )
			*p++ ^= 0xa5 | ( j << j ) | j | mungify_table3[( i + j ) & 15];

		c = LongSwap( c );
		c ^= ~seq;
		*pc = c;
	}
}

typedef struct
{
	unsigned char chunkID[4];
	long chunkSize;
	short wFormatTag;
	unsigned short wChannels;
	unsigned long dwSamplesPerSec;
	unsigned long dwAvgBytesPerSec;
	unsigned short wBlockAlign;
	unsigned short wBitsPerSample;
} FormatChunk;

unsigned int COM_GetApproxWavePlayLength( const char *filepath )
{
	FileHandle_t hFile;
	unsigned int filelength;
	int found;
	FormatChunk format, *tempFormat;
	unsigned int numMilliseconds;
	char buf[129];

	hFile = FS_Open( filepath, "rb" );
	if ( !hFile )
		return 0;
	filelength = FS_Size( hFile );
	FS_Read( buf, 128, 1, hFile );
	FS_Close( hFile );
	buf[128] = 0;

	if ( strnicmp( buf, "RIFF", 4 ) || strnicmp( buf + 8, "WAVE", 4 ) )
		return 0;
	tempFormat = (FormatChunk *)( buf + 12 );
	format = *tempFormat;
	found = !strnicmp( (char *)format.chunkID, "fmt ", 4 );
	if ( !found )
		return 0;

	if ( !format.dwAvgBytesPerSec )
	{
		Con_Printf( "COM_GetApproxWavePlayLength: bad AvgBytesPerSec\n" );
		return 0;
	}

	filelength -= 128;
	if ( format.dwAvgBytesPerSec < 1000 )
		numMilliseconds = ( filelength / format.dwAvgBytesPerSec ) * 1000;
	else
		numMilliseconds = filelength / ( format.dwAvgBytesPerSec / 1000 );
	return numMilliseconds;
}
