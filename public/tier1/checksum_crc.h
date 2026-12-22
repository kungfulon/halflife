#ifndef TIER1_CHECKSUM_CRC_H
#define TIER1_CHECKSUM_CRC_H
#ifdef _WIN32
#pragma once
#endif

typedef unsigned long CRC32_t;
void CRC32_Init( CRC32_t *pulCRC );
void CRC32_Final( CRC32_t *pulCRC );
CRC32_t CRC32_GetTableEntry( unsigned int slot );
void CRC32_ProcessBuffer( CRC32_t *pulCRC, const void *pBuffer, int nBuffer );
#endif // TIER1_CHECKSUM_CRC_H
