#ifndef FROG_UTF_H
#define FROG_UTF_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t frog_uchar8_t;
typedef uint32_t frog_uchar32_t;

static inline uint32_t frog_utf_lzcnt( uint32_t n )
{
	// A lead byte of 0xFF produces a zero after the shift.
	// In that case the decoder uses the full 32-bit width.
#if defined( __GNUC__ ) || defined( __clang__ )
	return n != 0 ? __builtin_clz( n ) : 32;
#else
	if ( n == 0 )
		return 32;

	uint32_t count = 0;
	for ( ; ( n & UINT32_C( 0x80000000 ) ) == 0; n <<= 1 )
		++count;
	return count;
#endif
}

static inline const frog_uchar8_t *frog_decode_utf8(
	const frog_uchar8_t *begin,
	const frog_uchar8_t *end,
	frog_uchar32_t *out_char )
{
	frog_uchar32_t first = *begin;

	if ( first <= 0x7F )
	{
		*out_char = first;

		return begin + 1;
	}
	else if ( first <= 0xBF )
	{
		*out_char = 0xFFFD;

		while ( begin < end && ( *begin & 0xC0 ) == 0x80 )
			++begin;

		return begin;
	}
	else
	{
		// Count leading ones before checking the width. The decoder
		// skips even a five-, six- or seven-byte sequence as a unit
		// and reports one replacement character for it.
		size_t length = frog_utf_lzcnt( ~first << 24 );

		if ( begin + length > end )
		{
			*out_char = 0xFFFD;
			return end;
		}

		if ( first <= 0xDF )
		{
			*out_char = ( ( first & 0x1Fu ) << 6 )
				| ( begin[1] & 0x3Fu );
		}
		else if ( first <= 0xEF )
		{
			*out_char = ( ( first & 0x0Fu ) << 12 )
				| ( ( begin[1] & 0x3Fu ) << 6 )
				| ( begin[2] & 0x3Fu );
		}
		else if ( first <= 0xF7 )
		{
			*out_char = ( ( first & 7u ) << 18 )
				| ( ( begin[1] & 0x3Fu ) << 12 )
				| ( ( begin[2] & 0x3Fu ) << 6 )
				| ( begin[3] & 0x3Fu );
		}
		else
		{
			*out_char = 0xFFFD;
		}

		return begin + length;
	}
}

#endif // FROG_UTF_H
