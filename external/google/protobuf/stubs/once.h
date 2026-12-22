#ifndef GOOGLE_PROTOBUF_STUBS_ONCE_H
#define GOOGLE_PROTOBUF_STUBS_ONCE_H

#include <pthread.h>
#define GOOGLE_PROTOBUF_DECLARE_ONCE( name ) ::google::protobuf::ProtobufOnceType name = PTHREAD_ONCE_INIT

namespace google {
namespace protobuf {

typedef pthread_once_t ProtobufOnceType;
inline void GoogleOnceInit( ProtobufOnceType *state, void (*init)() )
{
	pthread_once( state, init );
}

}
}
#endif
