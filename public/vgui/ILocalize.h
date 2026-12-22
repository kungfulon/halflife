#ifndef VGUI_ILOCALIZE_H
#define VGUI_ILOCALIZE_H
#ifdef _WIN32
#pragma once
#endif

#include "interface.h"
class IFileSystem;
class KeyValues;

namespace vgui2
{
	typedef unsigned long StringIndex_t;
	const unsigned long INVALID_STRING_INDEX = (unsigned long)-1;

	class ILocalize : public IBaseInterface
	{
	public:
		virtual bool AddFile( IFileSystem *, const char * ) = 0;
		virtual void RemoveAll(  ) = 0;
		virtual wchar_t * Find( const char * ) = 0;
		virtual int ConvertANSIToUnicode( const char *, wchar_t *, int ) = 0;
		virtual int ConvertUnicodeToANSI( const wchar_t *, char *, int ) = 0;
		virtual StringIndex_t FindIndex( const char * ) = 0;
		virtual void ConstructString( wchar_t *, int, wchar_t *, int, ... ) = 0;
		virtual const char * GetNameByIndex( StringIndex_t ) = 0;
		virtual wchar_t * GetValueByIndex( StringIndex_t ) = 0;
		virtual StringIndex_t GetFirstStringIndex(  ) = 0;
		virtual StringIndex_t GetNextStringIndex( StringIndex_t ) = 0;
		virtual void AddString( const char *, wchar_t *, const char * ) = 0;
		virtual void SetValueByIndex( StringIndex_t, wchar_t * ) = 0;
		virtual bool SaveToFile( IFileSystem *, const char * ) = 0;
		virtual int GetLocalizationFileCount(  ) = 0;
		virtual const char * GetLocalizationFileName( int ) = 0;
		virtual const char * GetFileNameByIndex( StringIndex_t ) = 0;
		virtual void ReloadLocalizationFiles( IFileSystem * ) = 0;
		virtual void ConstructString( wchar_t *, int, const char *, KeyValues * ) = 0;
		virtual void ConstructString( wchar_t *, int, StringIndex_t, KeyValues * ) = 0;
		virtual ~ILocalize() {}
	};

}

#define VGUI_LOCALIZE_INTERFACE_VERSION "VGUI_Localize003"

#endif // VGUI_ILOCALIZE_H
