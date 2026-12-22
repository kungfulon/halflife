#include <stdio.h>
#include "minmax.h"
#include <steam/steamtypes.h>
#include <stdint.h>

// Table sums hold three color channels at bits 0, 11 and 22. Correct
// overflows in parallel before unpacking the components.
enum { FLAGS = 0x40080100 };
#define FIXUP(y) do { \
	int tmp = (y) & FLAGS; \
	if ( tmp ) \
	{ \
		tmp -= tmp >> 8; \
		(y) |= tmp; \
		tmp = FLAGS & ~((y) >> 1); \
		(y) += tmp >> 8; \
	} \
} while ( 0 )

#define PACK(y) (((y) & 0xff) | (((y) >> 14) & 0xff00) | (((y) << 5) & 0xff0000))
#define STORE(y) do { \
	*dst_ptr++ = (y); \
	*dst_ptr++ = (y) >> 22; \
	*dst_ptr++ = (y) >> 11; \
	*dst_ptr++ = 0; \
} while ( 0 )

// The high half of height counts remaining columns. The low half
// retains the row count while each pair of columns is expanded.
void yuv420_2_rgb8888( uint8_t *dst_ptr_, const uint8_t *y_ptr, const uint8_t *u_ptr, const uint8_t *v_ptr, int32_t width, int32_t height, int32_t y_span, int32_t uv_span, int32_t dst_span, const uint32_t *tables, int32_t dither )
{
	uint32_t *dst_ptr = (uint32_t *)dst_ptr_;
	dst_span >>= 2;
	height--;
	while ( height > 0 )
	{
		height -= width << 16;
		for ( height += 1 << 16; height < 0; height += 2 << 16 )
		{
			uint32_t uv, y0, y1;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[y_ptr[y_span]];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			FIXUP( y1 );
			dst_ptr[dst_span] = PACK( y0 );
			*dst_ptr++ = PACK( y1 );
			y0 = uv + tables[y_ptr[y_span]];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			FIXUP( y1 );
			dst_ptr[dst_span] = PACK( y0 );
			*dst_ptr++ = PACK( y1 );
		}

		if ( !(height >> 16) )
		{
			// The single-column tail writes the two luminance rows in reverse order.
			uint32_t uv, y0, y1;
			uv = tables[256 + *u_ptr] + tables[512 + *v_ptr];
			y0 = uv + tables[y_ptr[y_span]];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			FIXUP( y1 );
			dst_ptr[dst_span] = PACK( y1 );
			*dst_ptr++ = PACK( y0 );
		}

		dst_ptr += 2 * dst_span - width;
		y_ptr += 2 * y_span - width;
		u_ptr += uv_span - (width >> 1);
		v_ptr += uv_span - (width >> 1);
		height = (int16_t)height;
		height -= 2;
	}

	if ( !height )
	{
		height -= width << 16;
		for ( height += 1 << 16; height < 0; height += 2 << 16 )
		{
			uint32_t uv, y0, y1;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[*y_ptr++];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			FIXUP( y1 );
			*dst_ptr++ = PACK( y0 );
			*dst_ptr++ = PACK( y1 );
		}
		if ( !(height >> 16) )
		{
			uint32_t uv, y0;
			uv = tables[256 + *u_ptr] + tables[512 + *v_ptr];
			y0 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			*dst_ptr++ = PACK( y0 );
		}
	}
}

void yuv422_2_rgb8888( uint8_t *dst_ptr, const uint8_t *y_ptr, const uint8_t *u_ptr, const uint8_t *v_ptr, int32_t width, int32_t height, int32_t y_span, int32_t uv_span, int32_t dst_span, const uint32_t *tables, int32_t dither )
{
	height--;
	while ( height > 0 )
	{
		height -= width << 16;
		for ( height += 1 << 16; height < 0; height += 2 << 16 )
		{
			uint32_t uv, y0, y1;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[*y_ptr++];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			FIXUP( y1 );
			STORE( y0 );
			STORE( y1 );
		}
		if ( !(height >> 16) )
		{
			uint32_t uv, y0;
			uv = tables[256 + *u_ptr] + tables[512 + *v_ptr];
			y0 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			STORE( y0 );
		}
		dst_ptr += dst_span - width * 4;
		y_ptr += y_span - width;
		u_ptr += uv_span - (width >> 1);
		v_ptr += uv_span - (width >> 1);
		height = (int16_t)height;
		if ( !--height )
			break;

		height -= width << 16;
		for ( height += 1 << 16; height < 0; height += 2 << 16 )
		{
			uint32_t uv, y0, y1;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[*y_ptr++];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			FIXUP( y1 );
			STORE( y0 );
			STORE( y1 );
		}
		if ( !(height >> 16) )
		{
			uint32_t uv, y0;
			uv = tables[256 + *u_ptr] + tables[512 + *v_ptr];
			y0 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			STORE( y0 );
		}
		dst_ptr += dst_span - width * 4;
		y_ptr += y_span - width;
		u_ptr += uv_span - (width >> 1);
		v_ptr += uv_span - (width >> 1);
		height = (int16_t)height;
		height--;
	}
}

void yuv444_2_rgb8888( uint8_t *dst_ptr, const uint8_t *y_ptr, const uint8_t *u_ptr, const uint8_t *v_ptr, int32_t width, int32_t height, int32_t y_span, int32_t uv_span, int32_t dst_span, const uint32_t *tables, int32_t dither )
{
	height--;
	while ( height > 0 )
	{
		height -= width << 16;
		for ( height += 1 << 16; height < 0; height += 2 << 16 )
		{
			uint32_t uv, y0, y1;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			STORE( y0 );
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y1 );
			STORE( y1 );
		}
		if ( !(height >> 16) )
		{
			uint32_t uv, y0;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			STORE( y0 );
		}
		dst_ptr += dst_span - width * 4;
		y_ptr += y_span - width;
		u_ptr += uv_span - width;
		v_ptr += uv_span - width;
		height = (int16_t)height;
		if ( !--height )
			break;

		height -= width << 16;
		for ( height += 1 << 16; height < 0; height += 2 << 16 )
		{
			uint32_t uv, y0, y1;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			STORE( y0 );
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y1 = uv + tables[*y_ptr++];
			FIXUP( y1 );
			STORE( y1 );
		}
		if ( !(height >> 16) )
		{
			uint32_t uv, y0;
			uv = tables[256 + *u_ptr++] + tables[512 + *v_ptr++];
			y0 = uv + tables[*y_ptr++];
			FIXUP( y0 );
			STORE( y0 );
		}
		dst_ptr += dst_span - width * 4;
		y_ptr += y_span - width;
		u_ptr += uv_span - width;
		v_ptr += uv_span - width;
		height = (int16_t)height;
		height--;
	}
}
