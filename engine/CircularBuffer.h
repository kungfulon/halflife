#ifndef HL_ENGINE_CIRCULARBUFFER_H
#define HL_ENGINE_CIRCULARBUFFER_H


class CCircularBuffer
{
public:
	int m_nCount;
	int m_nRead;
	int m_nWrite;
	int m_nSize;
	char m_chData[1];

protected:
	CCircularBuffer( int size );
	void SetSize( int size );
	void AssertValid( void );

public:
	void Flush( void );
	int GetSize( void );
	int GetWriteAvailable( void );
	int GetReadAvailable( void );
	int GetMaxUsed( void );
	int Peek( char *pchDest, int nCount );
	int Advance( int nCount );
	int Read( void *pchDestIn, int m_nCount );
	int Write( void *pData, int nBytesRequested );
};

template <int Size>
class CSizedCircularBuffer : public CCircularBuffer
{
	char myData[Size - 1];

public:
	CSizedCircularBuffer( void ) : CCircularBuffer( Size ) {}
};

#endif // HL_ENGINE_CIRCULARBUFFER_H
