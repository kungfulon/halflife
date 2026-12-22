#ifndef CHECKSUM_CRC_H
#define CHECKSUM_CRC_H

typedef unsigned int CRC32_t;

extern const CRC32_t pulCRCTable[256];

void CRC32_Init( CRC32_t *pulCRC );
void CRC32_Final( CRC32_t *pulCRC );
void CRC32_ProcessByte( CRC32_t *pulCRC, unsigned char ch );
void CRC32_ProcessBuffer( CRC32_t *pulCRC, void *pBuffer, int nBuffer );

#endif // CHECKSUM_CRC_H
