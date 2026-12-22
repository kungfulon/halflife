#ifndef GOOGLE_PROTOBUF_STUBS_STRUCTURALLY_VALID_H
#define GOOGLE_PROTOBUF_STUBS_STRUCTURALLY_VALID_H

#include <google/protobuf/stubs/common.h>

namespace google {
namespace protobuf {
namespace internal {

struct UTF8StateMachineObj
{
	int state0;
	uint32 state0_size;
	int total_size;
	int max_expand_x4;
	int shift;
	int bytes;
	uint32 losub;
	uint32 hiadd;
	const uint8 *table;
	const uint32 *remap_base;
	const uint8 *remap_string;
	const uint8 *fast;
};

int UTF8GenericScan( const UTF8StateMachineObj *obj, const char *data, int size, int *consumed );
int UTF8GenericScanFastAscii( const UTF8StateMachineObj *obj, const char *data, int size, int *consumed );
bool IsStructurallyValidUTF8( const char *data, int size );

}
}
}
#endif
