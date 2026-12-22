#include "checksum_md5.h"
#include <string.h>
#include <stdio.h>

#define F1( x, y, z ) ( (z) ^ ( (x) & ( (y) ^ (z) ) ) )
#define F2( x, y, z ) F1( z, x, y )
#define F3( x, y, z ) ( (x) ^ (y) ^ (z) )
#define F4( x, y, z ) ( (y) ^ ( (x) | ~(z) ) )
#define MD5STEP( f, w, x, y, z, data, s ) \
	( (w) += f( (x), (y), (z) ) + (data), \
	  (w) = ( (w) << (s) ) | ( (w) >> ( 32 - (s) ) ), (w) += (x) )

void MD5Init( MD5Context_t *ctx )
{
	ctx->buf[0] = 0x67452301;
	ctx->buf[1] = 0xEFCDAB89;
	ctx->buf[2] = 0x98BADCFE;
	ctx->buf[3] = 0x10325476;
	ctx->bits[0] = 0;
	ctx->bits[1] = 0;
}

void MD5Transform( unsigned int *buf, const unsigned int *in )
{
	unsigned int a = buf[0], b = buf[1], c = buf[2], d = buf[3];
	MD5STEP( F1, a, b, c, d, in[0] + 0xD76AA478u, 7 );
	MD5STEP( F1, d, a, b, c, in[1] + 0xE8C7B756u, 12 );
	MD5STEP( F1, c, d, a, b, in[2] + 0x242070DBu, 17 );
	MD5STEP( F1, b, c, d, a, in[3] + 0xC1BDCEEEu, 22 );
	MD5STEP( F1, a, b, c, d, in[4] + 0xF57C0FAFu, 7 );
	MD5STEP( F1, d, a, b, c, in[5] + 0x4787C62Au, 12 );
	MD5STEP( F1, c, d, a, b, in[6] + 0xA8304613u, 17 );
	MD5STEP( F1, b, c, d, a, in[7] + 0xFD469501u, 22 );
	MD5STEP( F1, a, b, c, d, in[8] + 0x698098D8u, 7 );
	MD5STEP( F1, d, a, b, c, in[9] + 0x8B44F7AFu, 12 );
	MD5STEP( F1, c, d, a, b, in[10] + 0xFFFF5BB1u, 17 );
	MD5STEP( F1, b, c, d, a, in[11] + 0x895CD7BEu, 22 );
	MD5STEP( F1, a, b, c, d, in[12] + 0x6B901122u, 7 );
	MD5STEP( F1, d, a, b, c, in[13] + 0xFD987193u, 12 );
	MD5STEP( F1, c, d, a, b, in[14] + 0xA679438Eu, 17 );
	MD5STEP( F1, b, c, d, a, in[15] + 0x49B40821u, 22 );

	MD5STEP( F2, a, b, c, d, in[1] + 0xF61E2562u, 5 );
	MD5STEP( F2, d, a, b, c, in[6] + 0xC040B340u, 9 );
	MD5STEP( F2, c, d, a, b, in[11] + 0x265E5A51u, 14 );
	MD5STEP( F2, b, c, d, a, in[0] + 0xE9B6C7AAu, 20 );
	MD5STEP( F2, a, b, c, d, in[5] + 0xD62F105Du, 5 );
	MD5STEP( F2, d, a, b, c, in[10] + 0x02441453u, 9 );
	MD5STEP( F2, c, d, a, b, in[15] + 0xD8A1E681u, 14 );
	MD5STEP( F2, b, c, d, a, in[4] + 0xE7D3FBC8u, 20 );
	MD5STEP( F2, a, b, c, d, in[9] + 0x21E1CDE6u, 5 );
	MD5STEP( F2, d, a, b, c, in[14] + 0xC33707D6u, 9 );
	MD5STEP( F2, c, d, a, b, in[3] + 0xF4D50D87u, 14 );
	MD5STEP( F2, b, c, d, a, in[8] + 0x455A14EDu, 20 );
	MD5STEP( F2, a, b, c, d, in[13] + 0xA9E3E905u, 5 );
	MD5STEP( F2, d, a, b, c, in[2] + 0xFCEFA3F8u, 9 );
	MD5STEP( F2, c, d, a, b, in[7] + 0x676F02D9u, 14 );
	MD5STEP( F2, b, c, d, a, in[12] + 0x8D2A4C8Au, 20 );

	MD5STEP( F3, a, b, c, d, in[5] + 0xFFFA3942u, 4 );
	MD5STEP( F3, d, a, b, c, in[8] + 0x8771F681u, 11 );
	MD5STEP( F3, c, d, a, b, in[11] + 0x6D9D6122u, 16 );
	MD5STEP( F3, b, c, d, a, in[14] + 0xFDE5380Cu, 23 );
	MD5STEP( F3, a, b, c, d, in[1] + 0xA4BEEA44u, 4 );
	MD5STEP( F3, d, a, b, c, in[4] + 0x4BDECFA9u, 11 );
	MD5STEP( F3, c, d, a, b, in[7] + 0xF6BB4B60u, 16 );
	MD5STEP( F3, b, c, d, a, in[10] + 0xBEBFBC70u, 23 );
	MD5STEP( F3, a, b, c, d, in[13] + 0x289B7EC6u, 4 );
	MD5STEP( F3, d, a, b, c, in[0] + 0xEAA127FAu, 11 );
	MD5STEP( F3, c, d, a, b, in[3] + 0xD4EF3085u, 16 );
	MD5STEP( F3, b, c, d, a, in[6] + 0x04881D05u, 23 );
	MD5STEP( F3, a, b, c, d, in[9] + 0xD9D4D039u, 4 );
	MD5STEP( F3, d, a, b, c, in[12] + 0xE6DB99E5u, 11 );
	MD5STEP( F3, c, d, a, b, in[15] + 0x1FA27CF8u, 16 );
	MD5STEP( F3, b, c, d, a, in[2] + 0xC4AC5665u, 23 );

	MD5STEP( F4, a, b, c, d, in[0] + 0xF4292244u, 6 );
	MD5STEP( F4, d, a, b, c, in[7] + 0x432AFF97u, 10 );
	MD5STEP( F4, c, d, a, b, in[14] + 0xAB9423A7u, 15 );
	MD5STEP( F4, b, c, d, a, in[5] + 0xFC93A039u, 21 );
	MD5STEP( F4, a, b, c, d, in[12] + 0x655B59C3u, 6 );
	MD5STEP( F4, d, a, b, c, in[3] + 0x8F0CCC92u, 10 );
	MD5STEP( F4, c, d, a, b, in[10] + 0xFFEFF47Du, 15 );
	MD5STEP( F4, b, c, d, a, in[1] + 0x85845DD1u, 21 );
	MD5STEP( F4, a, b, c, d, in[8] + 0x6FA87E4Fu, 6 );
	MD5STEP( F4, d, a, b, c, in[15] + 0xFE2CE6E0u, 10 );
	MD5STEP( F4, c, d, a, b, in[6] + 0xA3014314u, 15 );
	MD5STEP( F4, b, c, d, a, in[13] + 0x4E0811A1u, 21 );
	MD5STEP( F4, a, b, c, d, in[4] + 0xF7537E82u, 6 );
	MD5STEP( F4, d, a, b, c, in[11] + 0xBD3AF235u, 10 );
	MD5STEP( F4, c, d, a, b, in[2] + 0x2AD7D2BBu, 15 );
	MD5STEP( F4, b, c, d, a, in[9] + 0xEB86D391u, 21 );
	buf[0] += a;
	buf[1] += b;
	buf[2] += c;
	buf[3] += d;
}

void MD5Update( MD5Context_t *ctx, const unsigned char *buf, unsigned int len )
{
	unsigned int t = ctx->bits[0];
	ctx->bits[0] = t + ( len << 3 );
	if ( ctx->bits[0] < t ) ++ctx->bits[1];
	ctx->bits[1] += len >> 29;
	t = ( t >> 3 ) & 0x3F;
	if ( t )
	{
		unsigned char *p = ctx->in + t;
		t = 64 - t;
		if ( len < t )
		{
			memcpy( p, buf, len );
			return;
		}
		memcpy( p, buf, t );
		MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
		buf += t;
		len -= t;
	}
	while ( len >= 64 )
	{
		memcpy( ctx->in, buf, 64 );
		MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
		buf += 64;
		len -= 64;
	}
	memcpy( ctx->in, buf, len );
}

void MD5Final( unsigned char *digest, MD5Context_t *ctx )
{
	unsigned int count = ( ctx->bits[0] >> 3 ) & 0x3F;
	unsigned char *p = ctx->in + count;
	*p++ = 0x80;
	count = 64 - 1 - count;
	if ( count < 8 )
	{
		memset( p, 0, count );
		MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
		memset( ctx->in, 0, 56 );
	}
	else memset( p, 0, count - 8 );
	((unsigned int *)ctx->in)[14] = ctx->bits[0];
	((unsigned int *)ctx->in)[15] = ctx->bits[1];
	MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
	memcpy( digest, ctx->buf, 16 );
	memset( ctx, 0, sizeof( ctx ) );
}

char *MD5_Print( unsigned char *hash )
{
	static char szReturn[64];
	unsigned char c;
	char szChunk[10];
	int i;
	memset( szReturn, 0, sizeof( szReturn ) );
	for ( i = 0; i < 16; ++i )
	{
		c = hash[i];
		sprintf( szChunk, "%02x", c );
		strcat( szReturn, szChunk );
	}
	return szReturn;
}
