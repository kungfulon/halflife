#include "engine_common.h"
#include "engine_files.h"
#include "conprint.h"
#include "mem.h"
#include "sys.h"
#include "bspfile.h"
#include "crc.h"

// Reflected CRC-32 polynomial 0xedb88320.
const CRC32_t pulCRCTable[256] =
{
	0x00000000, 0x77073096, 0xee0e612c, 0x990951ba,
	0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
	0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
	0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
	0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de,
	0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
	0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec,
	0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
	0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
	0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
	0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940,
	0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
	0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116,
	0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
	0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
	0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
	0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a,
	0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
	0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818,
	0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
	0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
	0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
	0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c,
	0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
	0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2,
	0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
	0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
	0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
	0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086,
	0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
	0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4,
	0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
	0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
	0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
	0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8,
	0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
	0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe,
	0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
	0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
	0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
	0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252,
	0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
	0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60,
	0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
	0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
	0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
	0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04,
	0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
	0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a,
	0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
	0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
	0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
	0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e,
	0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
	0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c,
	0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
	0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
	0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
	0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0,
	0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
	0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6,
	0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
	0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
	0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d,

};

void CRC32_Init( CRC32_t *pulCRC )
{
	*pulCRC = 0xffffffff;
}

CRC32_t CRC32_Final( CRC32_t pulCRC )
{
	return pulCRC ^ 0xffffffff;
}

void CRC32_ProcessByte( CRC32_t *pulCRC, unsigned char ch )
{
	CRC32_t ulCrc = *pulCRC ^ ch;
	*pulCRC = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
}

void CRC32_ProcessBuffer( CRC32_t *pulCRC, void *pBuffer, int nBuffer )
{
	CRC32_t ulCrc = *pulCRC;
	unsigned char *pb = (unsigned char *)pBuffer;
	unsigned int nFront;
	int nMain;

JustALittle:
	switch ( nBuffer )
	{
	case 7:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 6:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 5:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 4:
		ulCrc ^= *(CRC32_t *)pb;
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		*pulCRC = ulCrc;
		return;

	case 3:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 2:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 1:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 0:
		*pulCRC = ulCrc;
		return;
	}

	nFront = (unsigned int)pb & 3;
	nBuffer -= nFront;
	switch ( nFront )
	{
	case 3:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 2:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	case 1:
		ulCrc = pulCRCTable[(unsigned char)ulCrc ^ *pb++] ^ (ulCrc >> 8);
	}

	nMain = nBuffer >> 3;
	while ( nMain-- )
	{
		ulCrc ^= *(CRC32_t *)pb;
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc ^= *(CRC32_t *)(pb + 4);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		ulCrc = pulCRCTable[(unsigned char)ulCrc] ^ (ulCrc >> 8);
		pb += 8;
	}

	nBuffer &= 7;
	goto JustALittle;
}

byte COM_BlockSequenceCRCByte( byte *base, int length, int sequence )
{
	CRC32_t crc;
	byte *p;
	byte chkb[64];

	if ( sequence < 0 )
		Sys_Error( "sequence < 0, in COM_BlockSequenceCRCByte\n" );
	p = (byte *)pulCRCTable + sequence % (sizeof(pulCRCTable) - 4);
	if ( length > 60 )
		length = 60;
	Q_memcpy( chkb, base, length );
	chkb[length] = p[0];
	chkb[length+1] = p[1];
	chkb[length+2] = p[2];
	chkb[length+3] = p[3];
	length += 4;
	CRC32_Init( &crc );
	CRC32_ProcessBuffer( &crc, chkb, length );
	crc = CRC32_Final( crc );
	return crc & 0xff;
}

BOOL CRC_File( CRC32_t *crcvalue, char *pszFileName )
{
	FileHandle_t fp;
	byte chunk[1024];
	int nBytesRead;
	int nSize;

	fp = FS_Open( pszFileName, "rb" );
	if ( !fp )
		return false;

	nSize = FS_Size( fp );
	while ( nSize > 0 )
	{
		if ( nSize > 1024 )
			nBytesRead = FS_Read( chunk, 1024, 1, fp );
		else
			nBytesRead = FS_Read( chunk, nSize, 1, fp );
		if ( nBytesRead > 0 )
		{
			nSize -= nBytesRead;
			CRC32_ProcessBuffer( crcvalue, chunk, nBytesRead );
		}
		if ( FS_EndOfFile( fp ) )
			break;

		if ( !FS_IsOk( fp ) )
		{
			if ( fp )
				FS_Close( fp );
			return false;
		}
	}

	if ( fp )
		FS_Close( fp );
	return true;
}

int CRC_MapFile( CRC32_t *crcvalue, char *pszFileName )
{
	FileHandle_t fp;
	byte chunk[1024];
	int i, l, nBytesRead;
	dheader_t header;
	int nSize;
	lump_t *curLump;
	int32 startOfs;
	int nLumpID = !stricmp( com_gamedir, "bshift" ) ? 1 : 0;

	fp = FS_Open( pszFileName, "rb" );
	if ( !fp )
		return 0;
	nSize = FS_Size( fp );
	startOfs = FS_Tell( fp );
	if ( FS_Read( &header, sizeof(header), 1, fp ) != sizeof(header) )
	{
		Con_Printf( "Could not read BSP header for map [%s].\n", pszFileName );
		FS_Close( fp );
		return 0;
	}

	l = LittleLong( header.version );
	if ( l != BSPVERSION && l != 29 )
	{
		FS_Close( fp );
		Con_Printf( "Map [%s] has incorrect BSP version (%i should be %i).\n", pszFileName, l, BSPVERSION );
		return 0;
	}

	// Skip the entity lump. Blue Shift swaps it with the planes.
	for ( i = 0; i < 15; i++ )
	{
		if ( i == nLumpID )
			continue;
		curLump = &header.lumps[i];
		nSize = curLump->filelen;
		FS_Seek( fp, startOfs + curLump->fileofs, FILESYSTEM_SEEK_HEAD );
		while ( nSize > 0 )
		{
			if ( nSize > 1024 )
				nBytesRead = FS_Read( chunk, 1024, 1, fp );
			else
				nBytesRead = FS_Read( chunk, nSize, 1, fp );
			if ( nBytesRead > 0 )
			{
				nSize -= nBytesRead;
				CRC32_ProcessBuffer( crcvalue, chunk, nBytesRead );
			}
			if ( !FS_IsOk( fp ) )
			{
				FS_Close( fp );
				return 0;
			}
		}
	}
	FS_Close( fp );
	return 1;
}

void MD5Transform( unsigned int *buf, const unsigned int *in );

void MD5Init( MD5Context_t *ctx )
{
	ctx->buf[0] = 0x67452301;
	ctx->buf[1] = 0xEFCDAB89;
	ctx->buf[2] = 0x98BADCFE;
	ctx->buf[3] = 0x10325476;
	ctx->bits[0] = 0;
	ctx->bits[1] = 0;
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
			Q_memcpy( p, buf, len );
			return;
		}
		Q_memcpy( p, buf, t );
		MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
		buf += t;
		len -= t;
	}
	while ( len >= 64 )
	{
		Q_memcpy( ctx->in, buf, 64 );
		MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
		buf += 64;
		len -= 64;
	}
	Q_memcpy( ctx->in, buf, len );
}

void MD5Final( unsigned char *digest, MD5Context_t *ctx )
{
	unsigned int count = ( ctx->bits[0] >> 3 ) & 0x3F;
	unsigned char *p = ctx->in + count;
	*p++ = 0x80;
	count = 64 - 1 - count;
	if ( count < 8 )
	{
		Q_memset( p, 0, count );
		MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
		Q_memset( ctx->in, 0, 56 );
	}
	else Q_memset( p, 0, count - 8 );
	((unsigned int *)ctx->in)[14] = ctx->bits[0];
	((unsigned int *)ctx->in)[15] = ctx->bits[1];
	MD5Transform( ctx->buf, (const unsigned int *)ctx->in );
	Q_memcpy( digest, ctx->buf, 16 );
	// The engine clears one pointer-sized word here, not the entire context.
	Q_memset( ctx, 0, sizeof(ctx) );
}

#define F1( x, y, z ) ( (z) ^ ( (x) & ( (y) ^ (z) ) ) )
#define F2( x, y, z ) F1( z, x, y )
#define F3( x, y, z ) ( (x) ^ (y) ^ (z) )
#define F4( x, y, z ) ( (y) ^ ( (x) | ~(z) ) )
#define MD5STEP( f, w, x, y, z, data, s ) \
	( (w) += f( (x), (y), (z) ) + (data), \
	  (w) = ( (w) << (s) ) | ( (w) >> ( 32 - (s) ) ), (w) += (x) )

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

BOOL MD5_Hash_File( unsigned char *digest, char *pszFileName, BOOL bUsefopen, BOOL bSeed, unsigned int *seed )
{
	FileHandle_t fp;
	byte chunk[1024];
	int nBytesRead;
	MD5Context_t ctx;
	int nSize;

	fp = FS_OpenPathID( pszFileName, "rb", "GAMECONFIG" );
	if ( !fp )
	{
		fp = FS_Open( pszFileName, "rb" );
		if ( !fp )
			return false;
	}

	nSize = FS_Size( fp );
	if ( nSize <= 0 )
	{
		FS_Close( fp );
		return false;
	}

	Q_memset( &ctx, 0, sizeof( ctx ) );
	MD5Init( &ctx );
	if ( bSeed )
		MD5Update( &ctx, (const unsigned char *)seed, 16 );

	while ( nSize > 0 )
	{
		if ( nSize > 1024 )
			nBytesRead = FS_Read( chunk, 1024, 1, fp );
		else
			nBytesRead = FS_Read( chunk, nSize, 1, fp );
		if ( nBytesRead > 0 )
		{
			nSize -= nBytesRead;
			MD5Update( &ctx, chunk, nBytesRead );
		}
		if ( FS_EndOfFile( fp ) )
		{
			FS_Close( fp );
			fp = NULL;
			break;
		}

		if ( !FS_IsOk( fp ) )
		{
			if ( fp )
				FS_Close( fp );
			return false;
		}
	}

	if ( fp )
		FS_Close( fp );
	MD5Final( digest, &ctx );
	return true;
}

char *MD5_Print( unsigned char *hash )
{
	static char szReturn[64];
	unsigned char c;
	char szChunk[10];
	int i;
	Q_memset( szReturn, 0, sizeof( szReturn ) );
	for ( i = 0; i < 16; ++i )
	{
		c = hash[i];
		snprintf( szChunk, sizeof(szChunk), "%02x", c );
		strncat( szReturn, szChunk, sizeof(szReturn) - strlen(szReturn) - 1 );
	}
	return szReturn;
}
