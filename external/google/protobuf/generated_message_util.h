#ifndef GOOGLE_PROTOBUF_GENERATED_MESSAGE_UTIL_H
#define GOOGLE_PROTOBUF_GENERATED_MESSAGE_UTIL_H

#include <google/protobuf/stubs/common.h>
#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/message_lite.h>

#define GOOGLE_PROTOBUF_GENERATED_MESSAGE_FIELD_OFFSET( type, member ) \
	static_cast<int>( reinterpret_cast<const char *>( &reinterpret_cast<const type *>( 16 )->member ) - \
		reinterpret_cast<const char *>( 16 ) )

namespace google {
namespace protobuf {

class EnumDescriptor;
template<class T> const EnumDescriptor *GetEnumDescriptor();

namespace internal {
int StringSpaceUsedExcludingSelf( const string &value );
bool ParseNamedEnum( const EnumDescriptor *descriptor, const string &name, int *value );
const string &NameOfEnum( const EnumDescriptor *descriptor, int value );

template<class T> inline bool ParseNamedEnum( const EnumDescriptor *descriptor, const string &name, T *value )
{
	int number;
	if ( !ParseNamedEnum( descriptor, name, &number ) )
		return false;
	*value = static_cast<T>( number );
	return true;
}
}

}
}
#endif
