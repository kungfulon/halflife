#include "libcef_dll/transfer_util.h"

void transfer_string_list_contents( const std::vector<CefString> &source, cef_string_list_t dest )
{
	const size_t count = source.size();
	for ( size_t i = 0; i < count; ++i )
		cef_string_list_append( dest, source[i].GetStruct() );
}

void transfer_string_list_contents( cef_string_list_t source, std::vector<CefString> &dest )
{
	int count = cef_string_list_size( source );
	CefString value;
	for ( int i = 0; i < count; ++i )
	{
		cef_string_list_value( source, i, value.GetWritableStruct() );
		dest.push_back( value );
	}
}

void transfer_string_map_contents( const std::map<CefString, CefString> &source, cef_string_map_t dest )
{
	for ( std::map<CefString, CefString>::const_iterator it = source.begin(); it != source.end(); ++it )
		cef_string_map_append( dest, it->first.GetStruct(), it->second.GetStruct() );
}

void transfer_string_map_contents( cef_string_map_t source, std::map<CefString, CefString> &dest )
{
	int count = cef_string_map_size( source );
	CefString key, value;
	for ( int i = 0; i < count; ++i )
	{
		cef_string_map_key( source, i, key.GetWritableStruct() );
		cef_string_map_value( source, i, value.GetWritableStruct() );
		dest.insert( std::make_pair( key, value ) );
	}
}

void transfer_string_multimap_contents( const std::multimap<CefString, CefString> &source, cef_string_multimap_t dest )
{
	for ( std::multimap<CefString, CefString>::const_iterator it = source.begin(); it != source.end(); ++it )
		cef_string_multimap_append( dest, it->first.GetStruct(), it->second.GetStruct() );
}

void transfer_string_multimap_contents( cef_string_multimap_t source, std::multimap<CefString, CefString> &dest )
{
	int count = cef_string_multimap_size( source );
	CefString key, value;
	for ( int i = 0; i < count; ++i )
	{
		cef_string_multimap_key( source, i, key.GetWritableStruct() );
		cef_string_multimap_value( source, i, value.GetWritableStruct() );
		dest.insert( std::make_pair( key, value ) );
	}
}
