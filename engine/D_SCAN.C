#include "engine_common.h"
#include "model.h"
#include "client.h"
#include "r_local.h"
#include "render.h"
#include "d_iface.h"
#include "d_local.h"
#include "vid.h"
#include "engine_color.h"
#include "water.h"
#include "host.h"
#include "cvar.h"
#include "cmd.h"
#include "server.h"
#include "pmove.h"

int32 RandomLong( int32 lLow, int32 lHigh );
void D_SetFlash( void );

int d_fadelevel;
int d_fader;
int d_fadeg;
int d_fadeb;
int d_depth;
float d_fadetime;
float d_fadestart;
short gWaterPalette[512];
word *gWaterLastPalette = NULL;
colorVec d_fogtable[64][64];
struct
{
	int sMask;
	int tMask;
	int tShift;
} gTilemap;

void D_BuildFogTable( qboolean blend )
{
	int i, level, fade, levelCount, minFog, startFog, blendFog;
	float time;
	colorVec *color;

	if ( !d_fadelevel )
		return;

	if ( d_fadetime <= 0 )
		time = 1;
	else
		time = 1.0 - (cl.time - d_fadestart) / d_fadetime;

	if ( time < 0 )
		time = 0;
	level = d_fadelevel * time;

	if ( !level )
		d_fadelevel = 0;

	if ( d_depth )
	{
		levelCount = 64;
		minFog = 32;
		startFog = (d_depth * 128) >> 8;
		blendFog = (d_depth * (512 - startFog)) >> 8;
	}
	else
	{
		levelCount = 1;
		minFog = 0;
		startFog = level;
		blendFog = 0;
	}

	for ( fade = 0; fade < levelCount; fade++ )
	{
		color = d_fogtable[fade];
		if ( d_depth )
		{
			level = startFog + ((blendFog * (64 - fade)) >> 6);
			if ( level > 255 )
				level = 255;
			else if ( level < minFog )
				level = minFog;
		}

		if ( blend )
		{
			if ( is15bit )
			{
				for ( i = 0; i < 256; i += 8 )
				{
					color[i >> 3].r = ((i + (((d_fader - i) * level) >> 8)) >> 3) << 10;
					color[i >> 3].g = ((i + (((d_fadeg - i) * level) >> 8)) >> 3) << 5;
					color[i >> 3].b = (i + (((d_fadeb - i) * level) >> 8)) >> 3;
				}
			}
			else
			{
				for ( i = 0; i < 256; i += 8 )
				{
					color[i >> 3].r = ((i + (((d_fader - i) * level) >> 8)) >> 3) << 11;
					color[i >> 3].b = (i + (((d_fadeb - i) * level) >> 8)) >> 3;
				}
				for ( i = 0; i < 256; i += 4 )
					color[i >> 2].g = ((i + (((d_fadeg - i) * level) >> 8)) >> 2) << 5;
			}
		}
		else
		{
			d_fader = (255 * (255 - level) + d_fader * level) >> 8;
			d_fadeg = (255 * (255 - level) + d_fadeg * level) >> 8;
			d_fadeb = (255 * (255 - level) + d_fadeb * level) >> 8;

			if ( is15bit )
			{
				for ( i = 0; i < 256; i += 8 )
				{
					color[i >> 3].r = ((i * d_fader) >> 11) << 10;
					color[i >> 3].g = ((i * d_fadeg) >> 11) << 5;
					color[i >> 3].b = (i * d_fadeb) >> 11;
				}
			}
			else
			{
				for ( i = 0; i < 256; i += 8 )
				{
					color[i >> 3].r = ((i * d_fader) >> 11) << 11;
					color[i >> 3].b = (i * d_fadeb) >> 11;
				}
				for ( i = 0; i < 256; i += 4 )
					color[i >> 2].g = ((i * d_fadeg) >> 10) << 5;
			}
		}
	}

	if ( d_fadetime <= 0 )
		d_fadelevel = 0;
}

void D_SetFlash( void )
{
	d_fadelevel = 255;
	d_fader = 255;
	d_fadeg = 255;
	d_fadeb = 255;
	d_fadestart = cl.time;
	d_fadetime = 0.5;
	D_BuildFogTable( true );
}

void D_SetHurt( void )
{
	d_fadelevel = 255;
	d_fader = 255;
	d_fadeg = 32;
	d_fadeb = 32;
	d_fadestart = cl.time;
	d_fadetime = 0.5;
	D_BuildFogTable( true );
}

void D_SetFadeColor( int r, int g, int b, int fog )
{
	if ( cl.sf.fadeEnd > cl.time )
		return;

	if ( d_fader == r && d_fadeg == g && d_fadeb == b && d_depth == fog )
		return;

	d_fadestart = cl.time;
	d_fadetime = 0;
	d_fadelevel = 128;

	d_fader = r;
	d_fadeg = g;
	d_fadeb = b;
	d_depth = fog;
	D_BuildFogTable( true );
}

void D_SetScreenFade( int r, int g, int b, int alpha, int type )
{
	d_fadestart = cl.time;
	d_fadetime = 0;
	d_fadelevel = alpha;
	d_fader = r;
	d_fadeg = g;
	d_fadeb = b;
	d_depth = 0;
	D_BuildFogTable( type );
}

void D_InitFade( void )
{
	d_fadetime = 0;
	d_fadestart = 0;
	d_fadelevel = 128;
	d_fader = 32;
	d_fadeg = 32;
	d_fadeb = 128;
	D_BuildFogTable( true );
}

void D_WarpScreen( void )
{
	int w, h;
	unsigned int z;
	int u, v;
	byte *dest;
	int *col;
	unsigned short *zbuf;
	colorVec *color;
	float wratio, hratio;
	unsigned short pix, *row;

	static unsigned short *rowptr[1600];
	static unsigned short *zrowptr[1600];
	static int column[5120], cached_width = -1, cached_height = -1, cache;
	static byte *cached_buffer;

	w = r_refdef.vrect.width;
	h = r_refdef.vrect.height;

	wratio = (float)w / scr_vrect.width;
	hratio = (float)h / scr_vrect.height;

	if ( scr_vrect.width != cached_width || scr_vrect.height != cached_height || cached_buffer != d_viewbuffer )
	{
		int xx, yy;

		if ( cache )
		{
			cache = 0;
			return;
		}
		cache = 1;
		cached_width = scr_vrect.width;
		cached_height = scr_vrect.height;
		cached_buffer = d_viewbuffer;
		for ( v = 0; v < scr_vrect.height; ++v )
		{
			yy = v * hratio + 0.5;
			if ( yy >= h )
				yy = h - 1;
			rowptr[v] = (unsigned short *)(d_viewbuffer + (r_refdef.vrect.y + yy) * WARP_WIDTH);
			zrowptr[v] = (unsigned short *)zspantable[r_refdef.vrect.y + yy];
		}

		for ( u = 0; u < scr_vrect.width; ++u )
		{
			xx = u * wratio + 0.5;
			if ( xx >= w )
				xx = w - 1;
			column[u] = r_refdef.vrect.x + xx;
		}
	}

	col = column;
	dest = vid.buffer + scr_vrect.y * vid.rowbytes + scr_vrect.x * 2;

	if ( !d_depth )
	{
		color = d_fogtable[0];
		if ( is15bit )
		{
			for ( v = 0; v < scr_vrect.height; v++, dest += vid.rowbytes )
			{
				row = rowptr[v];
				for ( u = 0; u < scr_vrect.width; u += 4 )
				{
					pix = row[col[u]];
					pix = color[pix >> 10].r | color[(pix >> 5) & 31].g | color[pix & 31].b;
					((unsigned short *)dest)[u] = pix;
					pix = row[col[u + 1]];
					pix = color[pix >> 10].r | color[(pix >> 5) & 31].g | color[pix & 31].b;
					((unsigned short *)dest)[u + 1] = pix;
					pix = row[col[u + 2]];
					pix = color[pix >> 10].r | color[(pix >> 5) & 31].g | color[pix & 31].b;
					((unsigned short *)dest)[u + 2] = pix;
					pix = row[col[u + 3]];
					pix = color[pix >> 10].r | color[(pix >> 5) & 31].g | color[pix & 31].b;
					((unsigned short *)dest)[u + 3] = pix;
				}
			}
		}
		else
		{
			for ( v = 0; v < scr_vrect.height; v++, dest += vid.rowbytes )
			{
				row = rowptr[v];
				for ( u = 0; u < scr_vrect.width; u += 4 )
				{
					pix = row[col[u]];
					pix = color[pix >> 11].r | color[(pix >> 5) & 63].g | color[pix & 31].b;
					((unsigned short *)dest)[u] = pix;
					pix = row[col[u + 1]];
					pix = color[pix >> 11].r | color[(pix >> 5) & 63].g | color[pix & 31].b;
					((unsigned short *)dest)[u + 1] = pix;
					pix = row[col[u + 2]];
					pix = color[pix >> 11].r | color[(pix >> 5) & 63].g | color[pix & 31].b;
					((unsigned short *)dest)[u + 2] = pix;
					pix = row[col[u + 3]];
					pix = color[pix >> 11].r | color[(pix >> 5) & 63].g | color[pix & 31].b;
					((unsigned short *)dest)[u + 3] = pix;
				}
			}
		}
	}
	else
	{
		if ( is15bit )
		{
			for ( v = 0; v < scr_vrect.height; v++, dest += vid.rowbytes )
			{
				row = rowptr[v];
				zbuf = zrowptr[v];
				for ( u = 0; u < scr_vrect.width; u++ )
				{
					z = zbuf[col[u]];
					if ( z > 63 )
						z = 63;
					color = d_fogtable[z];
					pix = row[col[u]];
					pix = color[pix >> 10].r | color[(pix >> 5) & 31].g | color[pix & 31].b;
					((unsigned short *)dest)[u] = pix;
				}
			}
		}
		else
		{
			for ( v = 0; v < scr_vrect.height; v++, dest += vid.rowbytes )
			{
				row = rowptr[v];
				zbuf = zrowptr[v];
				for ( u = 0; u < scr_vrect.width; u++ )
				{
					z = zbuf[col[u]];
					if ( z > 63 )
						z = 63;
					color = d_fogtable[z];
					pix = row[col[u]];
					pix = color[pix >> 11].r | color[(pix >> 5) & 63].g | color[pix & 31].b;
					((unsigned short *)dest)[u] = pix;
				}
			}
		}
	}
}

short watertex[16384];
short watertex2[16384];
short gWaterTextureBuffer[16384];
short *gWaterTex = watertex;
short *gWaterTexOld = watertex2;
float gWaterFrame = 0;
float gDropFrame;

void WaterTextureDrop( int x, int y, int amount )
{
	gWaterTexOld[(x & 127) + ((y & 127) << 7)] += amount;
	amount >>= 2;
	gWaterTexOld[((x + 1) & 127) + ((y & 127) << 7)] += amount;
	gWaterTexOld[((x - 1) & 127) + ((y & 127) << 7)] += amount;
	gWaterTexOld[(x & 127) + (((y + 1) & 127) << 7)] += amount;
	gWaterTexOld[(x & 127) + (((y - 1) & 127) << 7)] += amount;
}

void WaterTexturePalette( short *pPalette, word *pSourcePalette )
{
	int i;
	for ( i = 0; i < 512; i++ )
	{
		int r, g, b, pix;

		if ( i < 256 )
		{
			int blend = i;
			r = pSourcePalette[10] + (((pSourcePalette[6] - pSourcePalette[10]) * blend) >> 8);
			g = pSourcePalette[9] + (((pSourcePalette[5] - pSourcePalette[9]) * blend) >> 8);
			b = pSourcePalette[8] + (((pSourcePalette[4] - pSourcePalette[8]) * blend) >> 8);
		}
		else
		{
			int blend = i - 256;
			r = pSourcePalette[6] + (((pSourcePalette[2] - pSourcePalette[6]) * blend) >> 8);
			g = pSourcePalette[5] + (((pSourcePalette[1] - pSourcePalette[5]) * blend) >> 8);
			b = pSourcePalette[4] + (((pSourcePalette[0] - pSourcePalette[4]) * blend) >> 8);
		}
		if ( is15bit )
			pix = ((r << 7) & 0x7c00) | ((g << 2) & 0x03e0) | (b >> 3);
		else
			pix = ((r << 8) & 0xf800) | ((g << 3) & 0x07e0) | (b >> 3);
		pPalette[i] = pix;
	}

	D_SetFadeColor( pSourcePalette[14], pSourcePalette[13], pSourcePalette[12], pSourcePalette[18] );
}

void WaterTextureSmooth( short *pOldBuffer, short *pNewBuffer )
{
	int i, p;
	for ( i = 0; i < 16384; ++i )
	{
		p = pOldBuffer[(i - 128) & 16383] + pOldBuffer[(i + 128) & 16383] +
			pOldBuffer[(i + 1) & 16383] + pOldBuffer[(i - 1) & 16383];
		p = (p >> 1) - pNewBuffer[i];
		pNewBuffer[i] = p - (p >> 6);
	}
}

void WaterTextureSwap( void )
{
	short *tmp = gWaterTex;
	gWaterTex = gWaterTexOld;
	gWaterTexOld = tmp;
}

float WaterTextureClear( void )
{
	float time = 0.1f;
	gDropFrame = gWaterFrame = cl.time - time;
	return time;
}

void WaterTextureUpdate( word *pPalette, float dropTime, texture_t *texture )
{
	int i, data, newPalette, shift;
	float time;
	byte *samples;

	time = cl.time - gWaterFrame;
	if ( time < 0 )
		time = WaterTextureClear();
	else if ( time < 0.05 )
		time = 0;

	gWaterFrame += time;
	if ( time > 0 )
	{
		WaterTextureSwap();
		if ( gWaterFrame - gDropFrame > dropTime )
		{
			gDropFrame = gWaterFrame;
			WaterTextureDrop( RandomLong( 0, 32767 ), RandomLong( 0, 32767 ), RandomLong( 0, 1023 ) );
		}
		WaterTextureSmooth( gWaterTexOld, gWaterTex );
	}

	if ( cl.waterlevel > 2 )
		D_SetFadeColor( pPalette[14], pPalette[13], pPalette[12], pPalette[18] );

	newPalette = 0;
	if ( pPalette != gWaterLastPalette )
	{
		for ( i = 0; i < 256; ++i )
			gWaterPalette[i] = hlRGB( pPalette, i );
		gWaterLastPalette = pPalette;
		newPalette = 1;
	}
	shift = Q_log2( texture->width );
	if ( time > 0 || newPalette )
	{
		samples = (byte *)texture + texture->offsets[0];
		for ( i = 0; i < 16384; i++ )
		{
			int x, y;
			data = gWaterTex[i];
			x = i;
			x = (x + (data >> 4)) & (texture->width - 1);
			y = i >> 7;
			y = (texture->height - 1) & (y - (data >> 4));
			gWaterTextureBuffer[i] = gWaterPalette[samples[x + (y << shift)]];
		}
	}

	cacheblock = (byte *)gWaterTextureBuffer;
	cachewidth = 128;
	TilingSetup( 127, 127, 7 );
}

void TilingSetup( int sMask, int tMask, int tShift )
{
	gTilemap.sMask = sMask;
	gTilemap.tMask = tMask;
	gTilemap.tShift = tShift;
}

void D_DrawTiled8( espan_t *pspan )
{
	int count, pix, spancount;
	fixed16_t snext, tnext, s, t, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv;
	float sdivz16stepu, tdivz16stepu, zi16stepu;
	short *pdest, *psource;

	psource = (short *)cacheblock;
	sdivz16stepu = d_sdivzstepu * 16;
	tdivz16stepu = d_tdivzstepu * 16;
	zi16stepu = d_zistepu * 16;

	do
	{
		pdest = (short *)(d_viewbuffer + screenwidth * pspan->v) + pspan->u;
		count = pspan->count;

		du = pspan->u;
		dv = pspan->v;
		sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
		tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;
		zi = d_ziorigin + dv * d_zistepv + du * d_zistepu;
		z = 65536.0 / zi;
		s = (int)(sdivz * z) + sadjust;
		t = (int)(tdivz * z) + tadjust;

		do
		{
			if ( count >= 16 )
				spancount = 16;
			else
				spancount = count;
			count -= spancount;

			sdivz += sdivz16stepu;
			tdivz += tdivz16stepu;
			zi += zi16stepu;
			z = 65536.0 / zi;
			snext = (int)(sdivz * z) + sadjust;
			tnext = (int)(tdivz * z) + tadjust;
			sstep = (snext - s) >> 4;
			tstep = (tnext - t) >> 4;

			do
			{
				pix = psource[((s >> 16) & gTilemap.sMask) + (((t >> 16) & gTilemap.tMask) << gTilemap.tShift)];
				*pdest = pix;
				pdest++;
				s += sstep;
				t += tstep;
			}
			while ( --spancount > 0 );
			s = snext;
			t = tnext;
		}
		while ( count > 0 );
	}
	while ( (pspan = pspan->pnext) != NULL );
}

void D_DrawTiled8Trans( espan_t *pspan )
{
	int count, pix, spancount;
	fixed16_t snext, tnext, s, t, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv;
	float sdivz16stepu, tdivz16stepu, zi16stepu;
	short *pdest, *psource;
	short *pzbuff;
	int izi, izistep;

	sdivz16stepu = d_sdivzstepu * 16;
	tdivz16stepu = d_tdivzstepu * 16;
	zi16stepu = d_zistepu * 16;
	izistep = d_zistepu * 0x8000 * 0x10000;

	psource = (short *)cacheblock;
	do
	{
		pdest = (short *)(d_viewbuffer + screenwidth * pspan->v) + pspan->u;
		count = pspan->count;

		du = pspan->u;
		dv = pspan->v;
		pzbuff = zspantable[pspan->v] + pspan->u;
		sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
		tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;
		zi = d_ziorigin + dv * d_zistepv + du * d_zistepu;
		z = 65536.0 / zi;
		s = (int)(sdivz * z) + sadjust;
		t = (int)(tdivz * z) + tadjust;

		if ( zi > 0.9 )
		{
			izi = 0x7f000000;
			izistep = 0;
		}
		else
			izi = (int)(zi * 0x8000 * 0x10000);

		do
		{
			if ( count >= 16 )
				spancount = 16;
			else
				spancount = count;
			count -= spancount;

			sdivz += sdivz16stepu;
			tdivz += tdivz16stepu;
			zi += zi16stepu;
			z = 65536.0 / zi;
			snext = (int)(sdivz * z) + sadjust;
			tnext = (int)(tdivz * z) + tadjust;
			sstep = (snext - s) >> 4;
			tstep = (tnext - t) >> 4;

			do
			{
				if ( *pzbuff < (izi >> 16) )
				{
					unsigned short r, g, b, oldcolor;
					oldcolor = *pdest;
					pix = psource[((s >> 16) & gTilemap.sMask) + (((t >> 16) & gTilemap.tMask) << gTilemap.tShift)];

					if ( is15bit )
					{
						r = BLEND_CHANNEL( oldcolor, pix, 0x7c00, r_blend );
						g = BLEND_CHANNEL( oldcolor, pix, 0x03e0, r_blend );
						b = BLEND_CHANNEL( oldcolor, pix, 0x001f, r_blend );

						oldcolor = (r & 0x7c00) | (g & 0x03e0) | (b & 0x001f);
					}
					else
					{
						r = BLEND_CHANNEL( oldcolor, pix, 0xf800, r_blend );
						g = BLEND_CHANNEL( oldcolor, pix, 0x07e0, r_blend );
						b = BLEND_CHANNEL( oldcolor, pix, 0x001f, r_blend );

						oldcolor = (r & 0xf800) | (g & 0x07e0) | (b & 0x001f);
					}
					*pdest = oldcolor;
				}
				pdest++;
				pzbuff++;
				izi += izistep;
				s += sstep;
				t += tstep;
			}
			while ( --spancount > 0 );
			s = snext;
			t = tnext;
		}
		while ( count > 0 );
	}
	while ( (pspan = pspan->pnext) != NULL );
}

void D_DrawSpans8( espan_t *pspan )
{
	int count, spancount;
	unsigned short *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	float sdivz8stepu, tdivz8stepu, zi8stepu;

	sstep = 0;
	tstep = 0;

	pbase = (unsigned short *)cacheblock;
	sdivz8stepu = d_sdivzstepu * 8;
	tdivz8stepu = d_tdivzstepu * 8;
	zi8stepu = d_zistepu * 8;

	do
	{
		pdest = (unsigned short *)(d_viewbuffer + screenwidth * pspan->v) + pspan->u;
		count = pspan->count;

		du = pspan->u;
		dv = pspan->v;

		sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
		tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;
		zi = d_ziorigin + dv * d_zistepv + du * d_zistepu;
		z = 65536.0 / zi;

		s = (int)(sdivz * z) + sadjust;
		if ( s > bbextents )
			s = bbextents;
		else if ( s < 0 )
			s = 0;

		t = (int)(tdivz * z) + tadjust;
		if ( t > bbextentt )
			t = bbextentt;
		else if ( t < 0 )
			t = 0;

		do
		{
			if ( count >= 8 )
				spancount = 8;
			else
				spancount = count;
			count -= spancount;

			if ( count )
			{
				sdivz += sdivz8stepu;
				tdivz += tdivz8stepu;
				zi += zi8stepu;
				z = 65536.0 / zi;

				snext = (int)(sdivz * z) + sadjust;
				if ( snext > bbextents )
					snext = bbextents;
				else if ( snext < 8 )
					snext = 8;

				tnext = (int)(tdivz * z) + tadjust;
				if ( tnext > bbextentt )
					tnext = bbextentt;
				else if ( tnext < 8 )
					tnext = 8;

				sstep = (snext - s) >> 3;
				tstep = (tnext - t) >> 3;
			}
			else
			{
				spancountminus1 = spancount - 1;
				sdivz += d_sdivzstepu * spancountminus1;
				tdivz += d_tdivzstepu * spancountminus1;
				zi += d_zistepu * spancountminus1;
				z = 65536.0 / zi;

				snext = (int)(sdivz * z) + sadjust;
				if ( snext > bbextents )
					snext = bbextents;
				else if ( snext < 8 )
					snext = 8;

				tnext = (int)(tdivz * z) + tadjust;
				if ( tnext > bbextentt )
					tnext = bbextentt;
				else if ( tnext < 8 )
					tnext = 8;

				if ( spancount > 1 )
				{
					sstep = (snext - s) / (spancount - 1);
					tstep = (tnext - t) / (spancount - 1);
				}
			}

			do
			{
				*pdest++ = pbase[(s >> 16) + (t >> 16) * cachewidth];
				s += sstep;
				t += tstep;
			}
			while ( --spancount > 0 );

			s = snext;
			t = tnext;
		}
		while ( count > 0 );
	}
	while ( (pspan = pspan->pnext) != NULL );
}

void D_DrawZSpans( espan_t *pspan )
{
	int count, doublecount, izistep;
	int izi;
	short *pdest;
	unsigned int ltemp;
	double zi;
	float du, dv;

	izistep = (int)(d_zistepu * 0x8000 * 0x10000);
	do
	{
		pdest = zspantable[pspan->v] + pspan->u;
		count = pspan->count;
		du = pspan->u;
		dv = pspan->v;
		zi = d_ziorigin + dv * d_zistepv + du * d_zistepu;
		izi = (int)(zi * 0x8000 * 0x10000);

		if ( (unsigned int)pdest & 2 )
		{
			*pdest++ = izi >> 16;
			izi += izistep;
			count--;
		}
		doublecount = count >> 1;
		if ( doublecount > 0 )
		{
			do
			{
				// The signed shift also fills the high half for negative background depths.
				ltemp = izi >> 16;
				izi += izistep;
				ltemp |= izi & 0xffff0000;
				izi += izistep;
				*(unsigned int *)pdest = ltemp;
				pdest += 2;
			} while ( --doublecount );
		}
		if ( count & 1 )
			*pdest = izi >> 16;
	}
	while ( (pspan = pspan->pnext) != NULL );
}
