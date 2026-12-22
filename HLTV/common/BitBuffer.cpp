#include "Bitbuffer.h"
#include "mem.h"
#include "byteorder.h"
#include <stdlib.h>
#include <string.h>

static const unsigned int BITTABLE[33] =
{
	0x00000001, 0x00000002, 0x00000004, 0x00000008, 0x00000010, 0x00000020,
	0x00000040, 0x00000080, 0x00000100, 0x00000200, 0x00000400, 0x00000800,
	0x00001000, 0x00002000, 0x00004000, 0x00008000, 0x00010000, 0x00020000,
	0x00040000, 0x00080000, 0x00100000, 0x00200000, 0x00400000, 0x00800000,
	0x01000000, 0x02000000, 0x04000000, 0x08000000, 0x10000000, 0x20000000,
	0x40000000, 0x80000000, 0x00000000
};

static const unsigned int ROWBITTABLE[33] =
{
	0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095,
	8191, 16383, 32767, 65535, 131071, 262143, 524287, 1048575,
	2097151, 4194303, 8388607, 16777215, 33554431, 67108863,
	134217727, 268435455, 536870911, 1073741823, 2147483647, 0xffffffff
};

static const unsigned int INVBITTABLE[33] =
{
	0xfffffffe, 0xfffffffd, 0xfffffffb, 0xfffffff7, 0xffffffef, 0xffffffdf,
	0xffffffbf, 0xffffff7f, 0xfffffeff, 0xfffffdff, 0xfffffbff, 0xfffff7ff,
	0xffffefff, 0xffffdfff, 0xffffbfff, 0xffff7fff, 0xfffeffff, 0xfffdffff,
	0xfffbffff, 0xfff7ffff, 0xffefffff, 0xffdfffff, 0xffbfffff, 0xff7fffff,
	0xfeffffff, 0xfdffffff, 0xfbffffff, 0xf7ffffff, 0xefffffff, 0xdfffffff,
	0xbfffffff, 0x7fffffff, 0xffffffff
};

BitBuffer::BitBuffer()
{
	memset( this, 0, sizeof( *this ) );
}

BitBuffer::BitBuffer( void *newData, unsigned int size )
{
	memset( this, 0, sizeof( *this ) );
	data = (unsigned char *)newData;
	maxSize = size;
	currentByte = (unsigned char *)newData;
	littleEndian = true;
}

BitBuffer::~BitBuffer()
{
	if ( data && ownData )
		free( data );
}

BitBuffer::BitBuffer( unsigned int size )
{
	memset( this, 0, sizeof( *this ) );
	Resize( size );
}

bool BitBuffer::Resize( unsigned int size )
{
	Free();
	data = (unsigned char *)Mem_ZeroMalloc( size + 4 );
	if ( !data )
	{
		maxSize = 0;
		currentByte = NULL;
		currentBit = 0;
		sizeError = false;
		ownData = false;
		return false;
	}
	maxSize = size;
	currentByte = data;
	currentBit = 0;
	sizeError = false;
	ownData = true;
	littleEndian = true;
	return true;
}

void BitBuffer::Clear()
{
	memset( data, 0, maxSize );
	Reset();
}

int BitBuffer::CurrentBit() { return (currentByte - data) * 8 + currentBit; }

void BitBuffer::Reset()
{
	currentByte = data;
	currentBit = 0;
	sizeError = false;
	littleEndian = true;
}

void BitBuffer::Free()
{
	if ( data && ownData )
		free( data );
	maxSize = 0;
	data = NULL;
	currentByte = NULL;
	currentBit = 0;
	ownData = false;
	sizeError = false;
	littleEndian = true;
}

unsigned int BitBuffer::ReadBits( int n )
{
	unsigned int bits, post;

	if ( littleEndian )
	{
		if ( currentByte - data >= maxSize )
		{
			sizeError = true;
			return -1;
		}
		int d = n + currentBit;
		if ( d > 32 )
		{
			bits = *(unsigned int *)currentByte >> currentBit;
			currentByte += 4;
			post = *(unsigned int *)currentByte;
			bits |= (post & ROWBITTABLE[d & 7]) << (32 - currentBit);
			currentBit = d & 7;
		}
		else
		{
			bits = (*(unsigned int *)currentByte >> currentBit) & ROWBITTABLE[n];
			currentByte += n >> 3;
			currentBit += n & 7;
			if ( currentBit > 7 )
			{
				currentBit &= 7;
				++currentByte;
			}
		}
	}
	else
	{
		bits = 0;
		while ( n-- > 0 )
			if ( ReadBit() )
				bits |= 1U << n;
	}
	return bits;
}

int BitBuffer::ReadBit()
{
	if ( currentByte - data >= maxSize )
	{
		sizeError = true;
		return -1;
	}
	if ( littleEndian )
	{
		if ( currentBit == 7 )
		{
			currentBit = 0;
			return (*currentByte++ >> 7) & 1;
		}
		return (*currentByte >> currentBit++) & 1;
	}
	else
	{
		if ( currentBit == 7 )
		{
			currentBit = 0;
			return *currentByte++ & 1;
		}
		return (*currentByte >> (7 - currentBit++)) & 1;
	}
}

unsigned int BitBuffer::PeekBits( int numbits )
{
	int oldcurrentBit = currentBit;
	unsigned char *oldcurrentByte = currentByte;
	unsigned int bits = ReadBits( numbits );
	currentByte = oldcurrentByte;
	currentBit = oldcurrentBit;
	return bits;
}

int BitBuffer::ReadChar() { return (int)ReadBits( 8 ); }

int BitBuffer::ReadByte() { return (int)ReadBits( 8 ); }

int BitBuffer::ReadShort() { return (int)ReadBits( 16 ); }

int BitBuffer::ReadWord() { return (int)ReadBits( 16 ); }

unsigned int BitBuffer::ReadLong() { return ReadBits( 32 ); }

float BitBuffer::ReadFloat()
{
	union { unsigned int i; float f; } value;
	value.i = LittleLong( ReadBits( 32 ) );
	return value.f;
}

bool BitBuffer::ReadBuf( int iSize, void *pbuf )
{
	if ( currentByte - data + iSize > maxSize )
	{
		sizeError = true;
		return false;
	}
	if ( !currentBit )
	{
		memcpy( pbuf, currentByte, iSize );
		currentByte += iSize;
	}
	else
	{
		int i;
		unsigned int *p = (unsigned int *)pbuf;
		for ( i = 4; i < iSize; i += 4 )
		{
			*p = ReadBits( 32 );
			p++;
		}
		iSize = iSize + 4 - i;
		for ( i = 0; i < iSize; i++ )
		{
			((unsigned char *)p)[i] = ReadBits( 8 );
		}
	}
	return true;
}

void BitBuffer::WriteBuf( BitBuffer *buf, int length )
{
	WriteBuf( buf->currentByte, length );
	buf->SkipBytes( length );
}

char *BitBuffer::ReadString()
{
	static char string[8192];
	int l = 0, c;
	do
	{
		c = ReadBits( 8 );
		if ( c == -1 || c == 0 ) break;
		string[l] = c;
		++l;
	} while ( l < sizeof( string ) - 1 );
	string[l] = 0;
	return string;
}

char *BitBuffer::ReadStringLine()
{
	static char string[2048];
	int l = 0, c;
	do
	{
		c = ReadBits( 8 );
		if ( c == -1 || c == 0 || c == '\n' ) break;
		string[l] = c;
		++l;
	} while ( l < sizeof( string ) - 1 );
	string[l] = 0;
	return string;
}

float BitBuffer::ReadAngle() { return ReadChar() * (360.0 / 256); }

float BitBuffer::ReadHiresAngle() { return ReadShort() * (360.0 / 65536); }

void BitBuffer::WriteBit( int c )
{
	static const unsigned char masks[8] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };
	static const unsigned char inv_masks[8] = { 0x7f, 0xbf, 0xdf, 0xef, 0xf7, 0xfb, 0xfd, 0xfe };
	if ( currentByte - data >= maxSize )
	{
		sizeError = true;
		return;
	}
	if ( littleEndian )
	{
		if ( currentBit == 7 )
		{
			if ( c ) *currentByte |= 0x80;
			else *currentByte &= 0x7f;
			++currentByte;
			currentBit = 0;
		}
		else
		{
			if ( c ) *currentByte |= BITTABLE[currentBit++];
			else *currentByte &= INVBITTABLE[currentBit++];
		}
	}
	else
	{
		if ( c ) *currentByte |= masks[currentBit++];
		else *currentByte &= inv_masks[currentBit++];
		if ( currentBit == 8 )
		{
			currentBit = 0;
			++currentByte;
		}
	}
}

void BitBuffer::WriteBits( unsigned int bits, int n )
{
	if ( !sizeError )
	{
		if ( littleEndian )
		{
			if ( currentByte - data + (n >> 8) > maxSize )
			{
				sizeError = true;
			}
			else
			{
				int d = n + currentBit;
				if ( d > 32 )
				{
					bits &= ROWBITTABLE[n];
					*(unsigned int *)currentByte |= bits << currentBit;
					bits >>= 32 - currentBit;
					currentBit = d & 7;
					currentByte += 4;
					*(unsigned int *)currentByte |= bits;
				}
				else
				{
					bits &= ROWBITTABLE[n];
					*(unsigned int *)currentByte |= bits << currentBit;
					currentByte += n >> 3;
					currentBit += n & 7;
					if ( currentBit > 7 ) { currentBit &= 7; ++currentByte; }
				}
			}
		}
		else
		{
			int nBitValue;
			if ( n <= 31 && bits >= (1 << n) && bits != 0xffffffff )
				bits = (1U << n) - 1;
			while ( n-- > 0 )
			{
				nBitValue = bits & (1U << n);
				WriteBit( nBitValue );
			}
		}
	}
}

void BitBuffer::WriteSBits( int bits, int numbits )
{
	unsigned int uidata;
	if ( numbits <= 31 )
	{
		int sigbits = numbits - 1;
		int maxnum = (1 << sigbits) - 1;
		if ( bits > maxnum ) bits = maxnum;
		else if ( bits < -maxnum ) bits = -maxnum;
	}
	if ( bits < 0 )
	{
		WriteBit( 1 );
	}
	else
	{
		WriteBit( 0 );
	}
	uidata = abs( bits );
	WriteBits( uidata, numbits - 1 );
}

void BitBuffer::WriteChar( int c ) { WriteBits( c, 8 ); }

void BitBuffer::WriteByte( int c ) { WriteBits( c, 8 ); }

void BitBuffer::WriteShort( int c ) { WriteBits( c, 16 ); }

void BitBuffer::WriteWord( int c ) { WriteBits( c, 16 ); }

void BitBuffer::WriteLong( unsigned int c ) { WriteBits( c, 32 ); }

void BitBuffer::WriteFloat( float f )
{
	union { float f; int l; } dat;
	dat.f = f;
	WriteBits( LittleLong( dat.l ), 32 );
}

void BitBuffer::WriteString( const char *s )
{
	if ( !s )
	{
		WriteChar( 0 );
		return;
	}
	WriteBuf( s, strlen( s ) + 1 );
}

void BitBuffer::WriteBuf( const void *buf, int iSize )
{
	if ( !buf || sizeError || !iSize ) return;
	if ( currentByte - data + iSize > maxSize ) { sizeError = true; return; }
	if ( !currentBit )
	{
		memcpy( currentByte, buf, iSize );
		currentByte += iSize;
	}
	else
	{
		int i;
		unsigned int *p = (unsigned int *)buf;
		for ( i = 4; i < iSize; i += 4 )
		{
			WriteBits( *p, 32 );
			p++;
		}
		iSize = iSize + 4 - i;
		for ( i = 0; i < iSize; i++ )
		{
			WriteBits( ((unsigned char *)p)[i], 8 );
		}
	}
}

void BitBuffer::WriteBitData( void *src, int length )
{
	int i;
	unsigned char *p = (unsigned char *)src;
	for ( i = 0; i < length; i++ )
	{
		WriteBits( *p, 8 );
		p++;
	}
}

void BitBuffer::WriteAngle( float f )
{
	WriteByte( (int)( f * 256.0f / 360.0f ) & 255 );
}

void BitBuffer::WriteHiresAngle( float f )
{
	WriteShort( (int)( f * 65536.0f / 360.0f ) & 65535 );
}

int BitBuffer::CurrentSize()
{
	return currentByte - data + ( currentBit ? 1U : 0U );
}

int BitBuffer::SpaceLeft() { return maxSize - (currentByte - data); }

void BitBuffer::AlignByte()
{
	if ( currentBit )
	{
		++currentByte;
		currentBit = 0;
	}
}

int BitBuffer::ReadSBits( int numbits )
{
	int sign = ReadBit();
	int bits = ReadBits( numbits - 1 );
	return sign ? -bits : bits;
}

float BitBuffer::ReadBitAngle( int numbits )
{
	float fReturn;
	unsigned int ui;
	float shift;

	shift = 1 << numbits;
	ui = ReadBits( numbits );
	fReturn = ui * (360.0f / shift);
	return fReturn;
}

void BitBuffer::WriteBitAngle( float fAngle, int numbits )
{
	int d;
	unsigned int mask;
	unsigned int shift;
	if ( numbits <= 31 )
	{
		shift = 1 << numbits;
		mask = shift - 1;
		d = ( (int)( shift * fAngle ) / 360 ) & mask;
		WriteBits( d, numbits );
	}
	else
	{
		sizeError = true;
	}
}

char *BitBuffer::ReadBitString()
{
	static char buf[8192];
	char *p = buf;
	unsigned int c;
	buf[0] = 0;
	do { c = ReadBits( 8 ); *p++ = c; } while ( c );
	return buf;
}

void BitBuffer::WriteBitString( const char *s )
{
	char *pch = (char *)s;
	while ( *pch )
	{
		WriteBits( *pch, 8 );
		++pch;
	}
	WriteBits( 0, 8 );
}

void BitBuffer::StartBitMode()
{
	if ( currentBit )
		sizeError = true;
}

void BitBuffer::EndBitMode() { AlignByte(); }

int BitBuffer::ReadBitData( void *dest, int length )
{
	int i;
	int readlen = length;
	unsigned char *p = (unsigned char *)dest;
	for ( i = 0; i < length; i++ )
		*p++ = ReadBits( 8 );
	return readlen;
}

void BitBuffer::SetBuffer( void *buffer, int size )
{
	Free();
	data = (unsigned char *)buffer;
	maxSize = size;
	currentByte = (unsigned char *)buffer;
}

void BitBuffer::ReadBitVec3Coord( float *fa )
{
	int xflag = ReadBit();
	int yflag = ReadBit();
	int zflag = ReadBit();
	if ( xflag ) fa[0] = ReadBitCoord();
	if ( yflag ) fa[1] = ReadBitCoord();
	if ( zflag ) fa[2] = ReadBitCoord();
}

float BitBuffer::ReadBitCoord()
{
	int intval = 0, fractval = 0, signbit = 0;
	float value = 0.0f;
	intval = ReadBit();
	fractval = ReadBit();
	if ( intval || fractval )
	{
		signbit = ReadBit();
		if ( intval )
			intval = ReadBits( 12 );
		if ( fractval )
			fractval = ReadBits( 3 );
		value = intval + ( fractval * (1.0f / 8) );
		if ( signbit )
			value = -value;
	}
	return value;
}

float BitBuffer::ReadCoord()
{
	float f = ReadShort();
	f = f * (1.0f / 8);
	return f;
}

void BitBuffer::SkipBytes( int n )
{
	if ( currentByte - data + n > maxSize )
		sizeError = true;
	currentByte += n;
}

void BitBuffer::SkipBits( int n )
{
	if ( littleEndian )
	{
		if ( currentByte - data >= maxSize )
		{
			sizeError = true;
			return;
		}
		int d = n + currentBit;
		if ( d > 32 )
		{
			currentByte += 4;
			currentBit = d & 7;
			return;
		}
		currentByte += n >> 3;
		currentBit += n & 7;
		if ( currentBit > 7 ) { currentBit &= 7; ++currentByte; }
	}
	else while ( n-- > 0 )
	{
		if ( currentBit == 7 )
		{
			currentBit = 0;
			++currentByte;
		}
		else
		{
			++currentBit;
		}
	}
}

int BitBuffer::SkipString()
{
	int l = 1;
	while ( l < 8192 )
	{
		int c = ReadBits( 8 );
		if ( c == -1 || !c ) break;
		++l;
	}
	return l;
}

void BitBuffer::FastClear()
{
	memset( data, 0, (int)( CurrentSize() + sizeof( int ) ) > maxSize ? maxSize : (int)( CurrentSize() + sizeof( int ) ) );
	currentByte = data;
	currentBit = 0;
	sizeError = false;
	littleEndian = true;
}

void BitBuffer::ConcatBuffer( BitBuffer *buffer ) { WriteBuf( buffer->data, buffer->CurrentSize() ); }

void BitBuffer::WriteCoord( float f )
{
	WriteShort( (int)( f * 8.0f ) );
}
