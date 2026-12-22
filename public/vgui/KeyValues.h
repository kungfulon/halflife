#ifndef KEYVALUES_H
#define KEYVALUES_H
#ifdef _WIN32
#pragma once
#endif

#include <stddef.h>
#include "VGUI.h"

class IFileSystem;
class CUtlBuffer;
class Color;

class KeyValues
{
public:
	KeyValues( const char *SetName );
	KeyValues( const char *SetName, const char *firstKey, const char *firstValue );
	KeyValues( const char *SetName, const char *firstKey, const wchar_t *firstValue );
	KeyValues( const char *SetName, const char *firstKey, int firstValue );
	KeyValues( const char *SetName, const char *firstKey, const char *firstValue, const char *secondKey, const char *secondValue );
	KeyValues( const char *SetName, const char *firstKey, int firstValue, const char *secondKey, int secondValue );

	virtual const char *GetName() const;
	virtual int GetNameSymbol() const;
	virtual bool LoadFromFile( IFileSystem *filesystem, const char *resourceName, const char *pathID = NULL );
	virtual bool SaveToFile( IFileSystem *filesystem, const char *resourceName, const char *pathID = NULL );
	virtual KeyValues *FindKey( const char *keyName, bool bCreate = false );
	virtual KeyValues *FindKey( int keySymbol ) const;
	virtual KeyValues *CreateNewKey();
	void AddSubKey( KeyValues *pSubkey );
	virtual void RemoveSubKey( KeyValues *subKey );
	virtual KeyValues *GetFirstSubKey();
	virtual KeyValues *GetNextKey();
	void SetNextKey( KeyValues *pDat );
	virtual int GetInt( const char *keyName = NULL, int defaultValue = 0 );
	uint64 GetUint64( const char *keyName = NULL, uint64 defaultValue = 0 );
	virtual float GetFloat( const char *keyName = NULL, float defaultValue = 0.0f );
	virtual const char *GetString( const char *keyName = NULL, const char *defaultValue = "" );
	virtual const wchar_t *GetWString( const char *keyName = NULL, const wchar_t *defaultValue = L"" );
	virtual void *GetPtr( const char *keyName = NULL, void *defaultValue = NULL );
	Color GetColor( const char *keyName = NULL );
	virtual bool IsEmpty( const char *keyName = NULL );
	virtual void SetWString( const char *keyName, const wchar_t *value );
	virtual void SetString( const char *keyName, const char *value );
	virtual void SetInt( const char *keyName, int value );
	void SetUint64( const char *keyName, uint64 value );
	virtual void SetFloat( const char *keyName, float value );
	virtual void SetPtr( const char *keyName, void *value );
	void SetColor( const char *keyName, Color value );

	void *operator new( size_t iAllocSize );
	void *operator new( size_t iAllocSize, int nBlockUse, const char *pFileName, int nLine );
	void operator delete( void *pMem );
	void operator delete( void *pMem, int nBlockUse, const char *pFileName, int nLine );

	virtual KeyValues *MakeCopy() const;
	virtual void Clear();
	enum types_t
	{
		TYPE_NONE = 0,
		TYPE_STRING,
		TYPE_INT,
		TYPE_FLOAT,
		TYPE_PTR,
		TYPE_WSTRING,
		TYPE_COLOR,
		TYPE_UINT64
	};
	virtual types_t GetDataType( const char *keyName = NULL );
	virtual void deleteThis();
	void LoadFromBuffer( const char *pBuffer );

private:
	KeyValues( KeyValues & );
	~KeyValues();
	void RecursiveSaveToFile( IFileSystem *filesystem, CUtlBuffer &buffer, int indentLevel );
	void WriteConvertedString( CUtlBuffer &buffer, const char *pszString );
	void RecursiveLoadFromBuffer( char **pBuffer );
	void Init( const char *setName );
	void FreeAllocatedValue();
	void AllocateValueBlock( int iNewSize );

	int m_iKeyName;
	union
	{
		int m_iValue;
		float m_flValue;
		void *m_pValue;
		char *m_sValue;
		unsigned char m_Color[4];
	};
	unsigned short m_iDataType;
	short m_iAllocationSize;
	KeyValues *m_pPeer;
	KeyValues *m_pSub;
};

#endif // KEYVALUES_H
