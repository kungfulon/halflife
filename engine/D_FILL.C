#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "engine_color.h"

void D_FillRect( vrect_t *rect, unsigned char *color )
{
	int rx, ry, rwidth, rheight;
	byte *dest;
	unsigned short colorVal;

	if ( is15bit )
		colorVal = ((color[0] << 7) & 0x7c00) | ((color[1] << 2) & 0x03e0) | (color[2] >> 3);
	else
		colorVal = ((color[0] << 8) & 0xf800) | ((color[1] << 3) & 0x07e0) | (color[2] >> 3);

	rx = rect->x;
	ry = rect->y;
	rwidth = rect->width;
	rheight = rect->height;

	if ( rx < 0 )
	{
		rwidth += rx;
		rx = 0;
	}
	if ( ry < 0 )
	{
		rheight += ry;
		ry = 0;
	}
	if ( rx + rwidth > (int)vid.width )
		rwidth = vid.width - rx;
	if ( ry + rheight > (int)vid.height )
		rheight = vid.height - rx; // Original uses x here. Callers must clip the bottom edge.

	if ( rwidth <= 0 || rheight <= 0 )
		return;

	dest = vid.buffer + ry * vid.rowbytes + rx * 2;

	for ( ry = 0; ry < rheight; ry++ )
	{
		for ( rx = 0; rx < rwidth * 2; rx += 2 )
			*(unsigned short *)(dest + rx) = colorVal;
		dest += vid.rowbytes;
	}
}
