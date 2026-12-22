#include <tier1/mempool.h>
#include <tier0/dbg.h>
#include <vstdlib/strtools.h>
#include <stddef.h>
#include <stdlib.h>
#include <algorithm>
#include <tier1/utlbuffer.h>

MemoryPoolReportFunc_t CMemoryPool::g_ReportFunc;
static const int k_nUnrequestedBlockFill = 0xef;

void CMemoryPool::SetErrorReportFunc( MemoryPoolReportFunc_t func )
{
	g_ReportFunc = func;
}

CMemoryPool::CMemoryPool( int blockSize, int numElements, int growMode )
{
	m_BlockSize = blockSize < sizeof( void * ) ? sizeof( void * ) : blockSize;
	m_BlocksPerBlob = numElements;
	m_PeakAlloc = 0;
	m_GrowMode = growMode;
	Init();
	AddNewBlob();
}

CMemoryPool::~CMemoryPool()
{
	if ( m_BlocksAllocated > 0 )
		ReportLeaks();
	Clear();
}

void CMemoryPool::Init()
{
	m_NumBlobs = 0;
	m_BlocksAllocated = 0;
	m_pHeadOfFreeList = NULL;
	m_BlobHead.m_pNext = m_BlobHead.m_pPrev = &m_BlobHead;
	m_BlocksTotal = 0;
}

void CMemoryPool::Clear()
{
	CBlob *pNext;
	for ( CBlob *pCur = m_BlobHead.m_pNext; pCur != &m_BlobHead; pCur = pNext )
	{
		pNext = pCur->m_pNext;
		free( pCur );
	}
	Init();
}

void CMemoryPool::ReportLeaks()
{
	if ( g_ReportFunc )
		g_ReportFunc( "Memory leak: mempool blocks left in memory: %d\n", m_BlocksAllocated );
}

void CMemoryPool::EnumAllBlocks( BlockEnumFunc_t enumfunc, void *pvContext )
{
	CBlob *pBlobNext;
	int nBlockAlloc = m_BlockSize + k_cbDbgMemPoolHdr;
	int cBlock = 0;
	for ( CBlob *pBlobCur = m_BlobHead.m_pNext; pBlobCur != &m_BlobHead; pBlobCur = pBlobNext )
	{
		int cBytes = pBlobCur->m_NumBytes;
		uint8 *pubData = pBlobCur->m_Data;
		for ( ; cBytes > 0; cBytes -= nBlockAlloc, pubData += nBlockAlloc )
		{
			void *pubActual = pubData + k_cbDbgMemPoolHdr;
			bool bFoundInFreeList = false;
			for ( void *pvFree = m_pHeadOfFreeList; pvFree; pvFree = *(void **)pvFree )
			{
				if ( pvFree == pubActual )
				{
					bFoundInFreeList = true;
					break;
				}
			}
			if ( !bFoundInFreeList )
			{
				enumfunc( pubActual, pvContext );
				++cBlock;
				if ( cBlock == m_BlocksAllocated )
					return;
			}
		}
		pBlobNext = pBlobCur->m_pNext;
	}
}

void CMemoryPool::PrintStats()
{
	_DMsg( "console", 2, "Block size: %s\tAlloc'd: %d (peak: %d)\tNum blobs: %d (%s)\n",
	    Q_pretifymem( m_BlockSize, 2, true ), m_BlocksAllocated, m_PeakAlloc, m_NumBlobs,
	    Q_pretifymem( m_BlocksTotal * m_BlockSize, 2, true ) );
}

void CMemoryPool::AddNewBlob()
{
	int sizeMultiplier = m_NumBlobs + 1;
	if ( m_GrowMode == GROW_SLOW )
		sizeMultiplier = 1;
	else if ( m_GrowMode == GROW_NONE && m_NumBlobs )
		return;

	int nBlockAlloc = m_BlockSize + k_cbDbgMemPoolHdr;
	int nElements = m_BlocksPerBlob * sizeMultiplier;
	int blobSize = nElements * nBlockAlloc;
	CBlob *pBlob = (CBlob *)malloc( blobSize + offsetof( CBlob, m_Data ) );
	// Preserve the file and line passed to the fatal assertion handler.
	if ( !pBlob && !IsInAssert() )
	{
		SetInAssert( true );
		_SpewInfo( SPEW_ASSERT, __FILE__, 237 );
		SpewRetval_t ret = _SpewMessage( "%s", "Assertion Failed: pBlob" );
		CallFlushLogFunc();
		CallAssertFailedNotifyFunc();
		if ( ret == SPEW_DEBUGGER )
		{
			if ( ShouldUseNewAssertDialog() && DoNewAssertDialog( __FILE__, 237, "Assertion Failed: pBlob" ) )
				__asm__ __volatile__( "int3" );
			_ExitOnFatalAssert( __FILE__, 237 );
		}
		SetInAssert( false );
	}
	pBlob->m_NumBytes = blobSize;
	pBlob->m_pNext = &m_BlobHead;
	pBlob->m_pPrev = m_BlobHead.m_pPrev;
	m_BlobHead.m_pPrev = m_BlobHead.m_pPrev->m_pNext = pBlob;
	m_pHeadOfFreeList = pBlob->m_Data + k_cbDbgMemPoolHdr;
	void **newBlob = (void **)m_pHeadOfFreeList;
	for ( int j = 0; j < nElements - 1; ++j )
	{
		( (int *)newBlob )[-1] = k_nMemPoolMagic_Free;
		*newBlob = (uint8 *)newBlob + nBlockAlloc;
		newBlob = (void **)*newBlob;
	}
	( (int *)newBlob )[-1] = k_nMemPoolMagic_Free;
	*newBlob = NULL;
	m_BlocksTotal += nElements;
	++m_NumBlobs;
}

void *CMemoryPool::Alloc()
{
	return Alloc( m_BlockSize );
}

void *CMemoryPool::Alloc( unsigned int cubAlloc )
{
	void *returnBlock;
	if ( cubAlloc > (unsigned)m_BlockSize )
		return NULL;
	if ( !m_pHeadOfFreeList )
	{
		if ( m_GrowMode == GROW_NONE )
			return NULL;
		AddNewBlob();
		if ( !m_pHeadOfFreeList )
			return NULL;
	}
	m_BlocksAllocated++;
	m_PeakAlloc = std::max( m_PeakAlloc, m_BlocksAllocated );
	returnBlock = m_pHeadOfFreeList;
	( (int *)returnBlock )[-1] = k_nMemPoolMagic_InUse;
	m_pHeadOfFreeList = *(void **)m_pHeadOfFreeList;
	return returnBlock;
}

void CMemoryPool::Free( void *pMem )
{
	if ( !pMem )
		return;
	( (int *)pMem )[-1] = k_nMemPoolMagic_Free;
	--m_BlocksAllocated;
	*(void **)pMem = m_pHeadOfFreeList;
	m_pHeadOfFreeList = pMem;
}

void CMemoryPool::Free( void *pMem, int cubAlloc )
{
	Free( pMem );
}
