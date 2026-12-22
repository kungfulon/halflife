#ifndef HL_ENGINE_ZONE_H
#define HL_ENGINE_ZONE_H

#include "engine_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CACHE_USER
#define CACHE_USER
struct cache_user_s
{
	void *data;
};
#endif

void Z_CheckHeap( void );
void *Z_TagMalloc( int size, int tag );
void Hunk_Check( void );
int Hunk_HighMark( void );
void Hunk_FreeToHighMark( int mark );
void *Hunk_HighAllocName( int size, char *name );
void Cache_Force_Flush( void );
void Cache_Flush( void );
int Cache_TotalUsed( void );
char *CommatizeNumber( int num, char *pout );
void Memory_Init( void *buf, int size );
void Z_Free( void *ptr );
void *Z_Malloc( int size );
void *Hunk_Alloc( int size );
void *Hunk_AllocName( int size, char *name );
int Hunk_LowMark( void );
void Hunk_FreeToLowMark( int mark );
void *Hunk_TempAlloc( int size );
void *Cache_Check( cache_user_t *c );
void Cache_Free( cache_user_t *c );
void *Cache_Alloc( cache_user_t *c, int size, char *name );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_ZONE_H
