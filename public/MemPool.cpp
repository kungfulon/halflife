#include <stdio.h>
#include "MemPool.h"
#include <stdlib.h>
#include <math.h>

CMemoryPool::CMemoryPool( int blockSize, int numElements )
{
	_numBlobs = 0;
	_blockSize = blockSize;
	_blocksPerBlob = numElements;
	_numElements = 0;
	AddNewBlob();
	_peakAlloc = 0;
	_blocksAllocated = 0;
}

CMemoryPool::~CMemoryPool()
{
	for ( int i = 0; i < _numBlobs; i++ )
	{
		free( _memBlob[i] );
	}
}

void CMemoryPool::AddNewBlob()
{
	void **newBlob;
	int i = _numBlobs;
	int sizeMultiplier = (int)pow( 2.0, (double)i );
	_memBlob[i] = malloc( _blockSize * ( _blocksPerBlob * sizeMultiplier ) );
	_headOfFreeList = _memBlob[i];
	newBlob = (void **)_memBlob[i];
	for ( int j = 0; j < _blocksPerBlob * sizeMultiplier - 1; ++j )
	{
		*newBlob = (char *)newBlob + _blockSize;
		newBlob = (void **)( (char *)newBlob + _blockSize );
	}
	*newBlob = NULL;
	_numBlobs++;
	_numElements += _blocksPerBlob * sizeMultiplier;
}

void *CMemoryPool::Alloc( unsigned int amount )
{
	if ( amount > (unsigned int)_blockSize )
	{
		return NULL;
	}
	_blocksAllocated++;
	_peakAlloc = _blocksAllocated > _peakAlloc ? _blocksAllocated : _peakAlloc;
	if ( _blocksAllocated >= _numElements )
	{
		AddNewBlob();
	}
	void *returnBlock = _headOfFreeList;
	_headOfFreeList = *(void **)returnBlock;
	return returnBlock;
}

void CMemoryPool::Free( void *memBlock )
{
	if ( memBlock )
	{
		_blocksAllocated--;
		*(void **)memBlock = _headOfFreeList;
		_headOfFreeList = memBlock;
	}
}
