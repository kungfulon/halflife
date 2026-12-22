#ifndef CHECKSUM_MD5_H
#define CHECKSUM_MD5_H
#ifdef _WIN32
#pragma once
#endif

typedef struct
{
	unsigned int buf[4];
	unsigned int bits[2];
	unsigned char in[64];
} MD5Context_t;

void MD5Init( MD5Context_t *ctx );
void MD5Transform( unsigned int *buf, const unsigned int *in );
void MD5Update( MD5Context_t *ctx, const unsigned char *buf, unsigned int len );
void MD5Final( unsigned char *digest, MD5Context_t *ctx );
char *MD5_Print( unsigned char *hash );

#endif // CHECKSUM_MD5_H
