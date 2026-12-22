#include <stdio.h>
#include <steam/steamtypes.h>
#include "CircularBuffer.h"
#include <algorithm>
#include <string.h>

CCircularBuffer::CCircularBuffer( int size )
{
	SetSize( size );
}

void CCircularBuffer::AssertValid( void )
{
}

void CCircularBuffer::SetSize( int size )
{
	m_nSize = size;
	m_nRead = 0;
	m_nWrite = 0;
	m_nCount = 0;
}

void CCircularBuffer::Flush( void )
{
	m_nRead = 0;
	m_nWrite = 0;
	m_nCount = 0;
}

int CCircularBuffer::GetWriteAvailable( void )
{
	return m_nSize - m_nCount;
}

int CCircularBuffer::GetSize( void )
{
	return m_nSize;
}

int CCircularBuffer::GetReadAvailable( void )
{
	return m_nCount;
}

int CCircularBuffer::Peek( char *pchDest, int nCount )
{
	if ( !m_nCount )
		return 0;
	nCount = std::min( m_nCount, nCount );
	if ( m_nRead + nCount > m_nSize )
	{
		int nCount1 = m_nSize - m_nRead;
		memcpy( pchDest, &m_chData[m_nRead], nCount1 );
		int nCount2 = nCount - nCount1;
		memcpy( pchDest + nCount1, m_chData, nCount2 );
	}
	else
		memcpy( pchDest, &m_chData[m_nRead], nCount );
	return nCount;
}

int CCircularBuffer::Advance( int nCount )
{
	if ( !m_nCount )
		return 0;
	nCount = std::min( m_nCount, nCount );
	m_nRead = (m_nRead + nCount) % m_nSize;
	m_nCount -= nCount;
	if ( !m_nCount )
	{
		m_nRead = 0;
		m_nWrite = 0;
	}
	return nCount;
}

int CCircularBuffer::Read( void *pchDestIn, int m_nCount )
{
	int nPeeked;
	int m_nRead;
	char *pchDest = (char *)pchDestIn;
	nPeeked = Peek( pchDest, m_nCount );
	if ( nPeeked )
		m_nRead = Advance( nPeeked );
	else
		m_nRead = 0;
	return m_nRead;
}

int CCircularBuffer::Write( void *pData, int nBytesRequested )
{
	int nBytesToWrite = nBytesRequested;
	char *pDataToWrite = (char *)pData;

	while ( nBytesToWrite )
	{
		int from = m_nWrite;
		int to = from + nBytesToWrite;
		if ( to > m_nSize )
			to = m_nSize;
		memcpy( &m_chData[from], pDataToWrite, to - from );
		pDataToWrite += to - from;
		nBytesToWrite -= to - from;
		m_nWrite = to % m_nSize;
	}
	if ( nBytesRequested > m_nSize - m_nCount )
	{
		m_nCount = m_nSize;
		m_nRead = m_nWrite;
	}
	else
		m_nCount += nBytesRequested;
	return nBytesRequested;
}
