#ifndef TIER0_MEMALLOC_H
#define TIER0_MEMALLOC_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"
#include "tier0/commonmacros.h"
#include <stdlib.h>
#include <assert.h>

inline void *MemAlloc_AllocAligned( size_t size, size_t align )
{
	assert( IsPowerOfTwo( align ) );

	unsigned char *pAlloc = (unsigned char *)malloc( size + align - 1 + sizeof( void * ) );
	if ( !pAlloc )
		return NULL;

	unsigned char *pResult = (unsigned char *)( ( (uintp)pAlloc + align - 1 + sizeof( void * ) ) & ~( align - 1 ) );
	( (void **)pResult )[-1] = pAlloc;
	return pResult;
}

inline void *MemAlloc_AllocAligned( size_t size, size_t align, const char *pszFile, int nLine, bool bOperatorNew )
{
	assert( IsPowerOfTwo( align ) );

	unsigned char *pAlloc = (unsigned char *)malloc( size + align - 1 + sizeof( void * ) );
	if ( !pAlloc )
		return NULL;

	unsigned char *pResult = (unsigned char *)( ( (uintp)pAlloc + align - 1 + sizeof( void * ) ) & ~( align - 1 ) );
	( (void **)pResult )[-1] = pAlloc;
	return pResult;
}

inline void MemAlloc_FreeAligned( void *pMemBlock, bool bOperatorNew = false )
{
	if ( pMemBlock )
	{
		unsigned int *pAlloc = (unsigned int *)( (uintp)pMemBlock & ~( sizeof( void * ) - 1 ) );
		free( (void *)pAlloc[-1] );
	}
}

#endif // TIER0_MEMALLOC_H
