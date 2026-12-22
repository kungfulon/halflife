#ifndef GOOGLE_PROTOBUF_REFLECTION_OPS_H
#define GOOGLE_PROTOBUF_REFLECTION_OPS_H

#include <google/protobuf/message.h>

namespace google {
namespace protobuf {
namespace internal {

class ReflectionOps
{
public:
	static void Copy( const Message &from, Message *to );
	static void Merge( const Message &from, Message *to );
	static void Clear( Message *message );
	static bool IsInitialized( const Message &message );
	static void DiscardUnknownFields( Message *message );
	static void FindInitializationErrors( const Message &message, const string &prefix, std::vector<string> *errors );

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ReflectionOps );
};

}
}
}
#endif
