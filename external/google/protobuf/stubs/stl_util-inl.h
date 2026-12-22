#ifndef GOOGLE_PROTOBUF_STUBS_STL_UTIL_INL_H
#define GOOGLE_PROTOBUF_STUBS_STL_UTIL_INL_H

#include <google/protobuf/stubs/common.h>

namespace google {
namespace protobuf {

template<class Iterator>
void STLDeleteContainerPointers( Iterator begin, Iterator end )
{
	while ( begin != end )
	{
		Iterator current = begin;
		++begin;
		delete *current;
	}
}

template<class Container>
void STLDeleteElements( Container *container )
{
	if ( container == NULL )
		return;
	STLDeleteContainerPointers( container->begin(), container->end() );
	container->clear();
}

inline void STLStringResizeUninitialized( string *s, size_t size )
{
	s->resize( size );
}

inline char *string_as_array( string *s )
{
	return s->empty() ? NULL : &*s->begin();
}

}
}
#endif
