#include <tier0/mem.h>
#include <tier0/threadtools.h>
#include <stdlib.h>
#include <string.h>

enum
{
	MIN_SCRATCH_SIZE = 1024 * 1024
};
static uint8 *s_pBuf;
static int s_pBufStackDepth[32];
static int s_nBufDepth = -1;
static int s_nBufCurSize;
static int s_nBufAllocSize;
static CThreadFastMutex s_MutexAllocScratch;

void *MemAllocScratch( int nMemSize )
{
	CAutoLockT<CThreadFastMutex> autoLock_s_MutexAllocScratch( s_MutexAllocScratch );
	if ( s_nBufCurSize + nMemSize > s_nBufAllocSize )
	{
		s_nBufAllocSize = s_nBufCurSize + nMemSize;
		if ( s_nBufAllocSize < MIN_SCRATCH_SIZE )
			s_nBufAllocSize = MIN_SCRATCH_SIZE;
		if ( s_pBuf )
			s_pBuf = (uint8 *)realloc( s_pBuf, s_nBufAllocSize );
		else
			s_pBuf = (uint8 *)malloc( s_nBufAllocSize );
	}
	int nBase = s_nBufCurSize;
	s_nBufCurSize += nMemSize;
	++s_nBufDepth;
	s_pBufStackDepth[s_nBufDepth] = nMemSize;
	return s_pBuf + nBase;
}

void MemFreeScratch()
{
	CAutoLockT<CThreadFastMutex> autoLock_s_MutexAllocScratch( s_MutexAllocScratch );
	s_nBufCurSize -= s_pBufStackDepth[s_nBufDepth];
	--s_nBufDepth;
}

void ZeroMemory( void *mem, size_t length )
{
	memset( mem, 0, length );
}
