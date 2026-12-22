#ifndef BITBUFFER_H
#define BITBUFFER_H
#ifdef _WIN32
#pragma once
#endif

class BitBuffer
{
public:
	BitBuffer(  );
	BitBuffer( unsigned int );
	BitBuffer( void *, unsigned int );
	virtual ~BitBuffer(  );
	unsigned int PeekBits( int );
	int CurrentBit(  );
	int CurrentSize(  );
	void SetBuffer( void *, int );
	void Free(  );
	void Reset(  );
	void Clear(  );
	void FastClear(  );
	int SpaceLeft(  );
	void EndBitMode(  );
	void StartBitMode(  );
	bool Resize( unsigned int );
	void ConcatBuffer( BitBuffer * );
	int SkipString(  );
	void SkipBits( int );
	void SkipBytes( int );
	void AlignByte(  );
	unsigned int ReadBits( int );
	int ReadBit(  );
	int ReadChar(  );
	int ReadByte(  );
	int ReadShort(  );
	int ReadWord(  );
	unsigned int ReadLong(  );
	float ReadFloat(  );
	char * ReadString(  );
	char * ReadStringLine(  );
	char * ReadBitString(  );
	int ReadSBits( int );
	float ReadBitAngle( int );
	int ReadBitData( void *, int );
	bool ReadBuf( int, void * );
	float ReadAngle(  );
	float ReadHiresAngle(  );
	float ReadCoord(  );
	float ReadBitCoord(  );
	void ReadBitVec3Coord( float * );
	void WriteBits( unsigned int, int );
	void WriteBit( int );
	void WriteChar( int );
	void WriteByte( int );
	void WriteShort( int );
	void WriteWord( int );
	void WriteLong( unsigned int );
	void WriteFloat( float );
	void WriteString( const char * );
	void WriteBitString( const char * );
	void WriteSBits( int, int );
	void WriteBitAngle( float, int );
	void WriteBitData( void *, int );
	void WriteBuf( const void *, int );
	void WriteBuf( BitBuffer *, int );
	void WriteAngle( float );
	void WriteHiresAngle( float );
	void WriteCoord( float );

public:
	bool sizeError;
	unsigned char *data;
	unsigned char *currentByte;
	int currentBit;
	int maxSize;

protected:
	bool littleEndian;
	bool ownData;
};

#endif // BITBUFFER_H
