#ifndef HL_ENGINE_HASHPAK_H
#define HL_ENGINE_HASHPAK_H

#include "custom.h"
#include "filesystem_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean HPAK_ResourceForHash( char *pakname, unsigned char *hash, struct resource_s *pResourceEntry );
qboolean HPAK_GetDataPointer( char *pakname, struct resource_s *pResource, unsigned char **pbuffer, int *bufsize );
void HPAK_AddLump( qboolean bUseQueue, char *pakname, struct resource_s *pResource, void *pData, FileHandle_t fpSource );
void HPAK_Init( void );
void HPAK_FlushHostQueue( void );
void HPAK_CheckIntegrity( char *pakname );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_HASHPAK_H
