#ifndef GOOGLE_PROTOBUF_STUBS_MAP_UTIL_H
#define GOOGLE_PROTOBUF_STUBS_MAP_UTIL_H

#include <google/protobuf/stubs/common.h>

namespace google {
namespace protobuf {

template<class Collection, class Key, class Value>
bool InsertIfNotPresent( Collection *map, const Key &key, const Value &value )
{
	std::pair<typename Collection::iterator, bool> result = map->insert( typename Collection::value_type( key, value ) );
	return result.second;
}

template<class Collection>
const typename Collection::value_type::second_type *FindOrNull(
	const Collection &map, const typename Collection::value_type::first_type &key )
{
	typename Collection::const_iterator it = map.find( key );
	if ( it == map.end() )
		return NULL;
	return &it->second;
}

template<class Collection>
const typename Collection::value_type::second_type &FindWithDefault(
	const Collection &map, const typename Collection::value_type::first_type &key,
	const typename Collection::value_type::second_type &fallback )
{
	typename Collection::const_iterator it = map.find( key );
	if ( it == map.end() )
		return fallback;
	return it->second;
}

template<class Collection>
const typename Collection::value_type::second_type FindPtrOrNull(
	const Collection &map, const typename Collection::value_type::first_type &key )
{
	typename Collection::const_iterator it = map.find( key );
	if ( it == map.end() )
		return NULL;
	return it->second;
}

}
}
#endif
