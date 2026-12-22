#ifndef TIER1_UTLBUFFER_H
#define TIER1_UTLBUFFER_H
#ifdef _WIN32
#pragma once
#endif

#include "utlmemory.h"
#include "tier0/platform.h"
#include <stdarg.h>
typedef short int16;
class CUtlCharConversion;
// This tier1 layout is only declared in libvstdlib. Its separate legacy
// UtlBuffer.cpp object uses the older public/UtlBuffer.h interface.
class CUtlBuffer
{
public:
	enum SeekType_t
	{
		SEEK_HEAD,
		SEEK_CURRENT,
		SEEK_TAIL
	};
	typedef bool ( CUtlBuffer::*UtlBufferOverflowFunc_t )( int );

protected:
	enum
	{
		PUT_OVERFLOW = 1,
		GET_OVERFLOW = 2,
		MAX_ERROR_FLAG = 2
	};
	CUtlMemory<unsigned char> m_Memory;
	int m_Get;
	int m_Put;
	bool m_bLittleEndian;
	unsigned char m_Reserved;
	int m_nTab;
	int m_nMaxPut;
	uint8 m_Error;
	uint8 m_Flags;
	UtlBufferOverflowFunc_t m_GetOverflowFunc;
	UtlBufferOverflowFunc_t m_PutOverflowFunc;

public:
	CUtlBuffer( int, int, int );
	CUtlBuffer( const void *, int, int );
	unsigned char GetFlags( void ) const;
	void SetBufferType( bool, bool );
	void EnsureCapacity( int );
	void SetExternalBuffer( void *, int, int, int );
	void Clear( void );
	void Purge( void );
	void Swap( CUtlBuffer & );
	void SetLittleEndian( bool );
	char GetChar( void );
	uint8 GetUint8( void );
	short GetShort( void );
	unsigned short GetUnsignedShort( void );
	int GetInt( void );
	int GetIntHex( void );
	unsigned int GetUnsignedInt( void );
	int16 GetInt16( void );
	uint64 GetUint64( void );
	float GetFloat( void );
	double GetDouble( void );
	void GetString( char *, int );
	void Get( void *, int );
	int GetUpTo( void *, int );
	void GetDelimitedString( CUtlCharConversion *, char *, int );
	char GetDelimitedChar( CUtlCharConversion * );
	int PeekStringLength( void );
	int PeekDelimitedStringLength( CUtlCharConversion *, bool );
	int Scanf( const char *, ... );
	int VaScanf( const char *, va_list );
	void EatWhiteSpace( void );
	bool EatCPPComment( void );
	bool ParseToken( const char *, const char *, char *, int );
	bool GetToken( const char * );
	void PutChar( char );
	void PutUint8( uint8 );
	void PutShort( short );
	void PutUnsignedShort( unsigned short );
	void PutInt( int );
	void PutUnsignedInt( unsigned int );
	void PutInt16( int16 );
	void PutUint64( uint64 );
	void PutFloat( float );
	void PutDouble( double );
	void PutString( const char * );
	void Put( const void *, int );
	void PutDelimitedString( CUtlCharConversion *, const char * );
	void PutDelimitedChar( CUtlCharConversion *, char );
	void Printf( const char *, ... );
	void VaPrintf( const char *, va_list );
	void *PeekPut( int );
	const void *PeekGet( int ) const;
	const void *PeekGet( int, int );
	int TellMaxPut( void ) const;
	int GetBytesRemaining( void ) const;
	int TellPut( void ) const;
	int TellGet( void ) const;
	void SeekPut( SeekType_t, int );
	void SeekGet( SeekType_t, int );
	const void *Base( void ) const;
	void *Base( void );
	int Size( void ) const;
	bool IsText( void ) const;
	bool IsGrowable( void ) const;
	bool IsValid( void ) const;
	bool ContainsCRLF( void ) const;
	bool IsReadOnly( void ) const;
	bool ConvertCRLF( CUtlBuffer & );
	void PushTab( void );
	void PopTab( void );
	void EnableTabs( bool );

protected:
	void SetOverflowFuncs( UtlBufferOverflowFunc_t, UtlBufferOverflowFunc_t );
	bool OnPutOverflow( int );
	bool OnGetOverflow( int );
	bool CheckPut( int );
	bool CheckGet( int );
	void AddNullTermination( void );
	void PutLittleEndianData( int, void * );
	bool WasLastCharacterCR( void );
	void PutTabs( void );
	char GetDelimitedCharInternal( CUtlCharConversion * );
	void PutDelimitedCharInternal( CUtlCharConversion *, char );
	bool PutOverflow( int );
	bool GetOverflow( int );
	bool PeekStringMatch( int, const char *, int );
	int PeekWhiteSpace( int );
	bool CheckPeekGet( int, int );
	bool CheckArbitraryPeekGet( int, int & );
};

// Keep the i386 callback representation and buffer layout visible in the
// ABI checks even when a translation unit only includes this declaration.
#if defined( __i386__ )
static constexpr CUtlBuffer::UtlBufferOverflowFunc_t kUtlBufferNullOverflow = nullptr;
static_assert( sizeof( kUtlBufferNullOverflow ) == 8 && sizeof( CUtlBuffer ) == 52, "tier1 CUtlBuffer ABI" );
#endif

#endif // TIER1_UTLBUFFER_H
