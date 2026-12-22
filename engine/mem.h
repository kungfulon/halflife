#ifndef ENGINE_MEM_H
#define ENGINE_MEM_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Engine heap entry points.
void *Mem_Malloc( size_t size );
void *Mem_ZeroMalloc( size_t size );
void *Mem_Calloc( int num, size_t size );
void *Mem_Realloc( void *memblock, size_t size );
char *Mem_Strdup( const char *strSource );
void Mem_Free( void *p );

#ifdef __cplusplus
}
#endif

#endif // ENGINE_MEM_H
