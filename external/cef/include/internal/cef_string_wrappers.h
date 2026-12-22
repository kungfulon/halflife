#ifndef CEF_INCLUDE_INTERNAL_CEF_STRING_WRAPPERS_H
#define CEF_INCLUDE_INTERNAL_CEF_STRING_WRAPPERS_H

#include "include/internal/cef_string_types.h"
#include <string>
#include <string.h>

struct CefStringTraitsUTF8
{
	typedef char char_type;
	typedef cef_string_utf8_t struct_type;
	typedef cef_string_userfree_utf8_t userfree_struct_type;

	static void clear( struct_type *s ) { cef_string_utf8_clear( s ); }
	static int set( const char_type *str, size_t len, struct_type *s, int copy )
	{
		return cef_string_utf8_set( str, len, s, copy );
	}
	static int compare( const struct_type *s1, const struct_type *s2 ) { return cef_string_utf8_cmp( s1, s2 ); }
	static void userfree_free( userfree_struct_type s ) { cef_string_userfree_utf8_free( s ); }
	static std::string to_string( const struct_type *s ) { return std::string( s->str, s->length ); }
	static bool from_string( const std::string &str, struct_type *s )
	{
		return cef_string_utf8_set( str.c_str(), str.length(), s, true ) != 0;
	}
	static std::wstring to_wstring( const struct_type *s )
	{
		cef_string_wide_t cstr;
		memset( &cstr, 0, sizeof( cstr ) );
		cef_string_utf8_to_wide( s->str, s->length, &cstr );
		std::wstring str;
		if ( cstr.length )
			str = std::wstring( cstr.str, cstr.length );
		cef_string_wide_clear( &cstr );
		return str;
	}
	static bool from_wstring( const std::wstring &str, struct_type *s )
	{
		return cef_string_wide_to_utf8( str.c_str(), str.length(), s ) != 0;
	}
};

template <class T> class CefStringBase
{
public:
	typedef typename T::struct_type struct_type;
	typedef typename T::char_type char_type;
	typedef typename T::userfree_struct_type userfree_struct_type;

	CefStringBase() : string_( NULL ), owner_( false ) {}
	CefStringBase( const CefStringBase &src ) : string_( NULL ), owner_( false )
	{
		FromString( src.c_str(), src.length(), true );
	}
	CefStringBase( const std::string &src ) : string_( NULL ), owner_( false ) { FromString( src ); }
	CefStringBase( const char *src ) : string_( NULL ), owner_( false ) { FromString( src ); }
	CefStringBase( const std::wstring &src ) : string_( NULL ), owner_( false ) { FromWString( src ); }
	CefStringBase( const wchar_t *src ) : string_( NULL ), owner_( false ) { FromWString( src ); }
	CefStringBase( const char_type *src, size_t len, bool copy ) : string_( NULL ), owner_( false )
	{
		FromString( src, len, copy );
	}
	CefStringBase( const struct_type *src ) : string_( NULL ), owner_( false )
	{
		if ( src )
			Attach( const_cast<struct_type *>( src ), false );
	}
	virtual ~CefStringBase() { ClearAndFree(); }

	const char_type *c_str() const { return string_ ? string_->str : NULL; }
	size_t length() const { return string_ ? string_->length : 0; }
	size_t size() const { return length(); }
	bool empty() const { return !string_ || !string_->length; }
	int compare( const CefStringBase &other ) const
	{
		if ( empty() && other.empty() )
			return 0;
		if ( empty() )
			return -1;
		if ( other.empty() )
			return 1;
		return T::compare( string_, other.GetStruct() );
	}
	void clear()
	{
		if ( !empty() )
			T::clear( string_ );
	}

	bool IsOwner() const { return owner_; }
	const struct_type *GetStruct() const { return string_; }
	struct_type *GetWritableStruct()
	{
		AllocIfNeeded();
		return string_;
	}
	void ClearAndFree()
	{
		if ( string_ )
		{
			if ( owner_ )
			{
				clear();
				delete string_;
			}
			string_ = NULL;
			owner_ = false;
		}
	}
	void Attach( struct_type *str, bool owner )
	{
		ClearAndFree();
		string_ = str;
		owner_ = owner;
	}
	void AttachToUserFree( userfree_struct_type str )
	{
		ClearAndFree();
		if ( str )
		{
			AllocIfNeeded();
			memcpy( string_, str, sizeof( struct_type ) );
			memset( str, 0, sizeof( struct_type ) );
			T::userfree_free( str );
		}
	}
	void Detach()
	{
		string_ = NULL;
		owner_ = false;
	}
	bool FromString( const char_type *src, size_t len, bool copy )
	{
		if ( !src || !len )
		{
			clear();
			return true;
		}
		AllocIfNeeded();
		return T::set( src, len, string_, copy ) != 0;
	}
	std::string ToString() const
	{
		if ( empty() )
			return std::string();
		return T::to_string( string_ );
	}
	bool FromString( const std::string &src )
	{
		if ( src.empty() )
		{
			clear();
			return true;
		}
		AllocIfNeeded();
		return T::from_string( src, string_ );
	}
	std::wstring ToWString() const
	{
		if ( empty() )
			return std::wstring();
		return T::to_wstring( string_ );
	}
	bool FromWString( const std::wstring &src )
	{
		if ( src.empty() )
		{
			clear();
			return true;
		}
		AllocIfNeeded();
		return T::from_wstring( src, string_ );
	}

	bool operator<( const CefStringBase &other ) const { return compare( other ) < 0; }
	bool operator<=( const CefStringBase &other ) const { return compare( other ) <= 0; }
	bool operator>( const CefStringBase &other ) const { return compare( other ) > 0; }
	bool operator>=( const CefStringBase &other ) const { return compare( other ) >= 0; }
	bool operator==( const CefStringBase &other ) const { return compare( other ) == 0; }
	bool operator!=( const CefStringBase &other ) const { return compare( other ) != 0; }

	CefStringBase &operator=( const CefStringBase &src )
	{
		FromString( src.c_str(), src.length(), true );
		return *this;
	}
	operator std::string() const { return ToString(); }
	CefStringBase &operator=( const std::string &src )
	{
		FromString( src );
		return *this;
	}
	CefStringBase &operator=( const char *src )
	{
		FromString( src );
		return *this;
	}
	operator std::wstring() const { return ToWString(); }
	CefStringBase &operator=( const std::wstring &src )
	{
		FromWString( src );
		return *this;
	}
	CefStringBase &operator=( const wchar_t *src )
	{
		FromWString( src );
		return *this;
	}

private:
	void AllocIfNeeded()
	{
		if ( !string_ )
		{
			string_ = new struct_type;
			memset( string_, 0, sizeof( struct_type ) );
			owner_ = true;
		}
	}

	struct_type *string_;
	bool owner_;
};

typedef CefStringBase<CefStringTraitsUTF8> CefStringUTF8;

#endif // CEF_INCLUDE_INTERNAL_CEF_STRING_WRAPPERS_H
