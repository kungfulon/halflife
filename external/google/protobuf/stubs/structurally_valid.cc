#include <google/protobuf/stubs/structurally_valid.h>

namespace google {
namespace protobuf {
namespace internal {

enum UTF8State
{
	START, ONE_LEFT, AFTER_E0, TWO_LEFT, AFTER_F0, THREE_LEFT, AFTER_F4, AFTER_ED, SURROGATE,
	INVALID = 0xf0, COMPLETE, INVALID_SURROGATE,
	RESTART = 0xfd
};

static bool InStateZero( const UTF8StateMachineObj *obj, const uint8 *state )
{
	const uint8 *base = obj->table + obj->state0;
	return static_cast<uint32>( state - base ) < obj->state0_size;
}

int UTF8GenericScan( const UTF8StateMachineObj *obj, const char *data, int size, int *consumed )
{
	*consumed = 0;
	if ( size == 0 )
		return COMPLETE;
	const int shift = obj->shift;
	const uint8 *const begin = reinterpret_cast<const uint8 *>( data );
	const uint8 *p = begin;
	const uint8 *const end = begin + size;
	const uint8 *const lastBlock = end - 7;
	const uint8 *const base = obj->table + obj->state0;

restart:
	int code = 0;
	const uint8 *const fast = obj->fast;
	const uint32 low = obj->losub;
	const uint32 high = obj->hiadd;
	while ( ( reinterpret_cast<uintptr_t>( p ) & 7 ) && p < end && !fast[*p] )
		++p;
	if ( !( reinterpret_cast<uintptr_t>( p ) & 7 ) )
	{
		while ( p < lastBlock )
		{
			const uint32 a = *reinterpret_cast<const uint32 *>( p );
			const uint32 b = *reinterpret_cast<const uint32 *>( p + 4 );
			p += 8;
			const uint32 mask = ( a - low ) | ( a + high ) | ( b - low ) | ( b + high );
			if ( mask & 0x80808080U )
			{
				int flags = ( fast[p[-8]] | fast[p[-7]] ) | ( fast[p[-6]] | fast[p[-5]] );
				if ( flags )
				{
					p -= 8;
					break;
				}
				flags = ( fast[p[-4]] | fast[p[-3]] ) | ( fast[p[-2]] | fast[p[-1]] );
				if ( flags )
				{
					p -= 4;
					break;
				}
			}
		}
	}
	const uint8 *state = base;
	while ( p < end )
	{
		uint8 c = *p;
		code = state[c];
		++p;
		if ( code >= INVALID )
			break;
		state = base + ( code << shift );
	}
	if ( code >= INVALID )
	{
		--p;
		if ( !InStateZero( obj, state ) )
		{
			while ( --p > begin && ( *p & 0xc0 ) == 0x80 )
				;
		}
	}
	else if ( !InStateZero( obj, state ) )
	{
		code = INVALID;
		while ( --p > begin && ( *p & 0xc0 ) == 0x80 )
			;
	}
	else
	{
		code = COMPLETE;
	}
	if ( code == RESTART )
		goto restart;
	*consumed = p - begin;
	return code;
}

int UTF8GenericScanFastAscii( const UTF8StateMachineObj *obj, const char *data, int size, int *consumed )
{
	*consumed = 0;
	if ( size == 0 )
		return COMPLETE;
	const uint8 *const begin = reinterpret_cast<const uint8 *>( data );
	const uint8 *p = begin;
	const uint8 *const end = begin + size;
	const uint8 *const lastBlock = end - 7;
	int code;
	do
	{
		while ( ( reinterpret_cast<uintptr_t>( p ) & 7 ) && p < end && *p < 128 )
			++p;
		if ( !( reinterpret_cast<uintptr_t>( p ) & 7 ) )
		{
			while ( p < lastBlock && !( ( *reinterpret_cast<const uint32 *>( p ) |
				*reinterpret_cast<const uint32 *>( p + 4 ) ) & 0x80808080U ) )
				p += 8;
		}
		while ( p < end && *p < 128 )
			++p;
		int offset = p - begin;
		int count;
		code = UTF8GenericScan( obj, data + offset, size - offset, &count );
		p += count;
	} while ( code == RESTART );
	*consumed = p - begin;
	return code;
}

namespace {
bool module_initialized_;
struct InitDetector
{
	InitDetector() { module_initialized_ = true; }
} init_detector;
}

const int utf8acceptnonsurrogates_STATE0 = 0;
const int utf8acceptnonsurrogates_STATE0_SIZE = 256;
const int utf8acceptnonsurrogates_TOTAL_SIZE = 9 * 256;
const int utf8acceptnonsurrogates_MAX_EXPAND_X4 = 0;
const int utf8acceptnonsurrogates_SHIFT = 8;
const int utf8acceptnonsurrogates_BYTES = 1;
const uint32 utf8acceptnonsurrogates_LOSUB = 0x20202020;
const uint32 utf8acceptnonsurrogates_HIADD = 0;

// Each state has a row indexed by the next unsigned byte.
#define RUN4(c) c, c, c, c
#define RUN8(c) RUN4(c), RUN4(c)
#define RUN16(c) RUN8(c), RUN8(c)
#define RUN32(c) RUN16(c), RUN16(c)
#define RUN64(c) RUN32(c), RUN32(c)
#define RUN128(c) RUN64(c), RUN64(c)
#define CONTINUATIONS(c) RUN128(INVALID), RUN64(c), RUN64(INVALID)

const uint8 utf8acceptnonsurrogates[utf8acceptnonsurrogates_TOTAL_SIZE] =
{
	// Leading bytes 00..7f, 80..c1, c2..df, e0..ef and f0..ff.
	RUN128(START), RUN64(INVALID), INVALID, INVALID,
	RUN4(ONE_LEFT), RUN8(ONE_LEFT), RUN16(ONE_LEFT), ONE_LEFT, ONE_LEFT,
	AFTER_E0, RUN8(TWO_LEFT), RUN4(TWO_LEFT), AFTER_ED, TWO_LEFT, TWO_LEFT,
	AFTER_F0, THREE_LEFT, THREE_LEFT, THREE_LEFT, AFTER_F4, RUN8(INVALID), INVALID, INVALID, INVALID,

	CONTINUATIONS(START),
	RUN128(INVALID), RUN32(INVALID), RUN32(ONE_LEFT), RUN64(INVALID),  // E0 A0..BF
	CONTINUATIONS(ONE_LEFT),
	RUN128(INVALID), RUN16(INVALID), RUN16(TWO_LEFT), RUN32(TWO_LEFT), RUN64(INVALID),  // F0 90..BF
	CONTINUATIONS(TWO_LEFT),
	RUN128(INVALID), RUN16(TWO_LEFT), RUN16(INVALID), RUN32(INVALID), RUN64(INVALID),   // F4 80..8F
	RUN128(INVALID), RUN32(ONE_LEFT), RUN32(SURROGATE), RUN64(INVALID),  // ED A0..BF
	CONTINUATIONS(INVALID_SURROGATE)
};

const uint32 utf8acceptnonsurrogates_remap_base[] = { 0 };
const uint8 utf8acceptnonsurrogates_remap_string[] = { 0 };
const uint8 utf8acceptnonsurrogates_fast[] = { RUN128(0), RUN128(1) };

#undef CONTINUATIONS
#undef RUN128
#undef RUN64
#undef RUN32
#undef RUN16
#undef RUN8
#undef RUN4

const UTF8StateMachineObj utf8acceptnonsurrogates_obj =
{
	utf8acceptnonsurrogates_STATE0, utf8acceptnonsurrogates_STATE0_SIZE,
	utf8acceptnonsurrogates_TOTAL_SIZE, utf8acceptnonsurrogates_MAX_EXPAND_X4,
	utf8acceptnonsurrogates_SHIFT, utf8acceptnonsurrogates_BYTES,
	utf8acceptnonsurrogates_LOSUB, utf8acceptnonsurrogates_HIADD,
	utf8acceptnonsurrogates, utf8acceptnonsurrogates_remap_base,
	utf8acceptnonsurrogates_remap_string, utf8acceptnonsurrogates_fast
};

bool IsStructurallyValidUTF8( const char *data, int size )
{
	if ( !module_initialized_ )
		return true;
	int count = 0;
	UTF8GenericScanFastAscii( &utf8acceptnonsurrogates_obj, data, size, &count );
	return count == size;
}

}
}
}
