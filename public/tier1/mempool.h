
#ifndef TIER1_MEMPOOL_H
#define TIER1_MEMPOOL_H
#ifdef _WIN32
#pragma once
#endif
#include "tier0/platform.h"
class CValidator;
typedef void ( *MemoryPoolReportFunc_t )( const char *, ... );
typedef void ( *BlockEnumFunc_t )( void *, void * );
class CMemoryPool
{
	int m_BlockSize;
	int m_BlocksPerBlob;
	int m_GrowMode;
	class CBlob
	{
	public:
		CMemoryPool::CBlob *m_pPrev;
		CMemoryPool::CBlob *m_pNext;
		int m_NumBytes;
		uint8 m_Data[1];
	};
	CBlob m_BlobHead;
	void *m_pHeadOfFreeList;
	int m_BlocksAllocated;
	int m_PeakAlloc;
	unsigned short m_NumBlobs;
	int m_BlocksTotal;
	static MemoryPoolReportFunc_t g_ReportFunc;

public:
	enum
	{
		GROW_NONE = 0,
		GROW_FAST,
		GROW_SLOW
	};
	CMemoryPool( int blockSize, int numElements, int growMode = GROW_FAST );
	~CMemoryPool( void );
	void *Alloc( void );
	void *Alloc( unsigned int );
	void Free( void * );
	void Free( void *, int );
	void Clear( void );
	static void SetErrorReportFunc( MemoryPoolReportFunc_t );
	int Count()
	{
		return m_BlocksAllocated;
	}
	int CubBlockSize()
	{
		return m_BlockSize;
	}
	void Validate( CValidator &, char * );
	void LeakCheck( int );
	void EnumAllBlocks( BlockEnumFunc_t, void * );
	void PrintStats( void );

private:
	void Init( void );
	void AddNewBlob( void );
	void ReportLeaks( void );
};

const int k_cbDbgMemPoolHdr = sizeof( int );
const int k_nMemPoolMagic_Free = 0xeeeeeeee;
const int k_nMemPoolMagic_InUse = 0xaaaaaaaa;
#endif // TIER1_MEMPOOL_H
