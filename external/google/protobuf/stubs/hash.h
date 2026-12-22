#ifndef GOOGLE_PROTOBUF_STUBS_HASH_H
#define GOOGLE_PROTOBUF_STUBS_HASH_H

#include <google/protobuf/stubs/common.h>
#include <cstring>
#include <tr1/unordered_map>
#include <tr1/unordered_set>

namespace google {
namespace protobuf {

template<class T>
struct hash : std::tr1::hash<T> {};

template<class T>
struct hash<T *>
{
	size_t operator()( T *p ) const { return reinterpret_cast<size_t>( p ); }
};

template<>
struct hash<const char *>
{
	size_t operator()( const char *s ) const
	{
		size_t result = 0;
		while ( *s )
			result = 5 * result + *s++;
		return result;
	}
};

template<>
struct hash<string>
{
	size_t operator()( const string &s ) const { return hash<const char *>()( s.c_str() ); }
	bool operator()( const string &a, const string &b ) const { return a < b; }
};

template<class A, class B>
struct hash<std::pair<A, B> >
{
	size_t operator()( const std::pair<A, B> &key ) const
	{
		size_t first = hash<A>()( key.first );
		size_t second = hash<B>()( key.second );
		return first * 65535 + second;
	}
};

struct streq
{
	bool operator()( const char *a, const char *b ) const { return strcmp( a, b ) == 0; }
};

template<class K, class V, class H = hash<K>, class E = std::equal_to<K> >
class hash_map : public std::tr1::unordered_map<K, V, H, E>
{};

template<class K, class H = hash<K>, class E = std::equal_to<K> >
class hash_set : public std::tr1::unordered_set<K, H, E>
{};

}
}
#endif
