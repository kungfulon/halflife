#include "quakedef.h"
#include "../common/compiler.h"
#include "d_iface.h"
#include "vid.h"
#include "engine_color.h"
#include <x86intrin.h>
#include "render.h"

static int sprite_height;
static int minindex;
static int maxindex;
static sspan_t *sprite_spans;
void (*spritedraw)(sspan_t *) = D_SpriteDrawSpans;
extern cvar_t d_spriteskip;

void D_SpriteDrawSpans( sspan_t *pspan )
{
	int count, spancount;
	int izi;
	byte *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	byte btemp;
	short *pz;

	sstep = 0;
	tstep = 0;
	pbase = cacheblock;
	zi = d_ziorigin;
	z = 65536.0 / zi;
	izi = zi * 0x8000;

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pz = zspantable[pspan->v] + pspan->u;
		count = pspan->count;

		if ( count > 0 )
		{
			du = pspan->u;
			dv = pspan->v;
			sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
			tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;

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

			spancount = count;
			spancountminus1 = spancount - 1;
			sdivz += d_sdivzstepu * spancountminus1;
			tdivz += d_tdivzstepu * spancountminus1;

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

			do
			{
				btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
				if ( btemp != 255 && *pz <= izi )
				{
					*pz = izi;
					*(short *)pdest = r_palette[btemp];
				}
				pdest += 2;
				pz++;
				s += sstep;
				t += tstep;
			}
			while ( --spancount > 0 );
		}
		pspan++;
	}
	while ( pspan->count != -128 );
}

void D_SpriteDrawSpansTrans( sspan_t *pspan )
{
	int count, spancount;
	int izi;
	byte *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	byte btemp;
	short *pz;

	sstep = 0;
	tstep = 0;
	pbase = cacheblock;
	zi = d_ziorigin;
	z = 65536.0 / zi;
	izi = zi * 0x8000;

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pz = zspantable[pspan->v] + pspan->u;
		count = pspan->count;

		if ( count > 0 )
		{
			du = pspan->u;
			dv = pspan->v;
			sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
			tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;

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

			spancount = count;
			spancountminus1 = spancount - 1;
			sdivz += d_sdivzstepu * spancountminus1;
			tdivz += d_tdivzstepu * spancountminus1;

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

			do
			{
				btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
				if ( btemp != 255 && *pz <= izi )
				{
					unsigned short r, g, b, oldcolor = *(unsigned short *)pdest, newcolor = r_palette[btemp];

					if ( is15bit )
					{
						r = BLEND_CHANNEL( oldcolor, newcolor, 0x7c00, r_blend );
						g = BLEND_CHANNEL( oldcolor, newcolor, 0x03e0, r_blend );
						b = BLEND_CHANNEL( oldcolor, newcolor, 0x001f, r_blend );

						*(short *)pdest = (r & 0x7c00) | (g & 0x03e0) | (b & 0x001f);
					}
					else
					{
						r = BLEND_CHANNEL( oldcolor, newcolor, 0xf800, r_blend );
						g = BLEND_CHANNEL( oldcolor, newcolor, 0x07e0, r_blend );
						b = BLEND_CHANNEL( oldcolor, newcolor, 0x001f, r_blend );

						*(short *)pdest = (r & 0xf800) | (g & 0x07e0) | (b & 0x001f);
					}
				}
				pdest += 2;
				pz++;
				s += sstep;
				t += tstep;
			}
			while ( --spancount > 0 );
		}
		pspan++;
	}
	while ( pspan->count != -128 );
}

void D_SpriteDrawSpansAdd( sspan_t *pspan )
{
	int count, spancount;
	int izi;
	byte *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	byte btemp;
	short *pz;

	sstep = 0;
	tstep = 0;
	pbase = cacheblock;
	zi = d_ziorigin;
	z = 65536.0 / zi;
	izi = zi * 0x8000;

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pz = zspantable[pspan->v] + pspan->u;
		count = pspan->count;

		if ( count > 0 )
		{
			du = pspan->u;
			dv = pspan->v;
			sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
			tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;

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

			spancount = count;
			spancountminus1 = spancount - 1;
			sdivz += d_sdivzstepu * spancountminus1;
			tdivz += d_tdivzstepu * spancountminus1;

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

			if ( is15bit )
			{
				do
				{
					unsigned int newcolor;

					btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
					newcolor = r_palette[btemp];
					if ( newcolor && *pz <= izi )
					{
						unsigned int oldcolor = *(short *)pdest;
						unsigned int carrybits;

						const unsigned int highbits = 0x40100200;
						const unsigned int lowbits = 0x80200400;
						const unsigned int redblue = 0x7c1f;
						const unsigned int green = 0x03e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						oldcolor += newcolor;
						carrybits = oldcolor & lowbits;

						if ( carrybits )
						{
							oldcolor |= lowbits - (carrybits >> 5);
						}
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					pz++;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
			else
			{
				do
				{
					unsigned int newcolor;

					btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
					newcolor = r_palette[btemp];
					if ( newcolor && *pz <= izi )
					{
						unsigned int oldcolor = *(short *)pdest, prevcolor;
						unsigned int carrybits;

						const unsigned int highbits = 0x80100400;
						const unsigned int lowbits = 0x00200800;
						const unsigned int redblue = 0xf81f;
						const unsigned int green = 0x07e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						prevcolor = oldcolor;
						oldcolor += newcolor;
						carrybits = oldcolor & lowbits;
						if ( oldcolor < prevcolor )
							carrybits |= 1;

						if ( carrybits )
						{
							carrybits = __rord( carrybits, 1 );
							oldcolor |= ((carrybits | (lowbits >> 1)) - (carrybits >> 5)) << 1;
						}
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					pz++;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
		}
		pspan++;
	}
	while ( pspan->count != -128 );
}

void D_SpriteDrawSpansGlow( sspan_t *pspan )
{
	int count, spancount;
	int izi;
	byte *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	byte btemp;

	sstep = 0;
	tstep = 0;
	pbase = cacheblock;
	zi = d_ziorigin;
	z = 65536.0 / zi;
	izi = zi * 0x8000;

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		count = pspan->count;

		if ( count > 0 )
		{
			du = pspan->u;
			dv = pspan->v;
			sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
			tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;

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

			spancount = count;
			spancountminus1 = spancount - 1;
			sdivz += d_sdivzstepu * spancountminus1;
			tdivz += d_tdivzstepu * spancountminus1;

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

			if ( is15bit )
			{
				do
				{
					unsigned int newcolor;

					btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
					newcolor = r_palette[btemp];
					if ( newcolor )
					{
						unsigned int oldcolor = *(short *)pdest;
						unsigned int carrybits;

						const unsigned int highbits = 0x40100200;
						const unsigned int lowbits = 0x80200400;
						const unsigned int redblue = 0x7c1f;
						const unsigned int green = 0x03e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						oldcolor += newcolor;
						carrybits = oldcolor & lowbits;

						if ( carrybits )
						{
							oldcolor |= lowbits - (carrybits >> 5);
						}
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
			else
			{
				do
				{
					unsigned int newcolor;

					btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
					newcolor = r_palette[btemp];
					if ( newcolor )
					{
						unsigned int oldcolor = *(short *)pdest, prevcolor;
						unsigned int carrybits;

						const unsigned int highbits = 0x80100400;
						const unsigned int lowbits = 0x00200800;
						const unsigned int redblue = 0xf81f;
						const unsigned int green = 0x07e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						prevcolor = oldcolor;
						oldcolor += newcolor;
						carrybits = oldcolor & lowbits;
						if ( oldcolor < prevcolor )
							carrybits |= 1;

						if ( carrybits )
						{
							carrybits = __rord( carrybits, 1 );
							oldcolor |= ((carrybits | (lowbits >> 1)) - (carrybits >> 5)) << 1;
						}
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
		}
		pspan++;
	}
	while ( pspan->count != -128 );
}

void D_SpriteDrawSpansAlpha( sspan_t *pspan )
{
	int count, spancount;
	int izi;
	byte *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	byte btemp;
	short *pz;
	unsigned int spritecolor = r_palette[255];

	const unsigned int redblue = is15bit ? 0x7c1f : 0xf81f;
	const unsigned int green = is15bit ? 0x03e0 : 0x07e0;
	unsigned int newcolor = ((spritecolor & redblue) << 16) | (spritecolor & green);

	sstep = 0;
	tstep = 0;
	pbase = cacheblock;
	zi = d_ziorigin;
	z = 65536.0 / zi;
	izi = zi * 0x8000;

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pz = zspantable[pspan->v] + pspan->u;
		count = pspan->count;

		if ( count > 0 )
		{
			du = pspan->u;
			dv = pspan->v;
			sdivz = d_sdivzorigin + dv * d_sdivzstepv + du * d_sdivzstepu;
			tdivz = d_tdivzorigin + dv * d_tdivzstepv + du * d_tdivzstepu;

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

			spancount = count;
			spancountminus1 = spancount - 1;
			sdivz += d_sdivzstepu * spancountminus1;
			tdivz += d_tdivzstepu * spancountminus1;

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

			if ( is15bit )
			{
				do
				{
					btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
					if ( btemp && *pz <= izi )
					{
						unsigned int oldcolor = *(short *)pdest;
						unsigned int deltacolor, signbits, blendbits, mask;

						const unsigned int highbits = 0x40100200;
						const unsigned int lowbits = 0x80200400;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);

						deltacolor = (newcolor | lowbits) - oldcolor;
						deltacolor >>= 1;

						mask = 256;
						blendbits = btemp & 0xf0;
						signbits = ~deltacolor & highbits;
						do
						{
							oldcolor &= ~lowbits;
							mask >>= 1;
							deltacolor = (deltacolor & ~highbits) | signbits;
							if ( blendbits & mask )
							{
								blendbits ^= mask;
								oldcolor += deltacolor;
							}
							deltacolor >>= 1;
						}
						while ( blendbits );
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					pz++;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
			else
			{
				do
				{
					btemp = pbase[(s >> 16) + (t >> 16) * cachewidth];
					if ( btemp && *pz <= izi )
					{
						unsigned int oldcolor = *(short *)pdest;
						unsigned int deltacolor, signbits, blendbits, mask;

						const unsigned int highbits = 0x80100400;
						const unsigned int lowbits = 0x00200800;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);

						deltacolor = (newcolor | lowbits) - oldcolor;
						deltacolor >>= 1;
						if ( (newcolor & 0xf8000000) >= (oldcolor & 0xf8000000) )
							deltacolor |= 0x80000000;

						mask = 256;
						blendbits = btemp & 0xf0;
						signbits = ~deltacolor & highbits;
						do
						{
							oldcolor &= ~lowbits;
							mask >>= 1;
							deltacolor = (deltacolor & ~highbits) | signbits;
							if ( blendbits & mask )
							{
								blendbits ^= mask;
								oldcolor += deltacolor;
							}
							deltacolor >>= 1;
						}
						while ( blendbits );
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					pz++;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
		}
		pspan++;
	}
	while ( pspan->count != -128 );
}

void D_SpriteScanLeftEdge( void )
{
	int i, v, itop, ibottom, lmaxindex;
	emitpoint_t *pvert, *pnext;
	sspan_t *pspan;
	float du, dv, vtop, vbottom, slope;
	fixed16_t u, u_step;

	pspan = sprite_spans;
	i = minindex;
	if ( i == 0 )
		i = r_spritedesc.nump;
	lmaxindex = maxindex;
	if ( lmaxindex == 0 )
		lmaxindex = r_spritedesc.nump;

	pvert = &r_spritedesc.pverts[i];
	vtop = ceil(pvert->v);
	do
	{
		pvert = &r_spritedesc.pverts[i];
		pnext = pvert - 1;
		vbottom = ceil(pnext->v);
		if ( vbottom > vtop )
		{
			du = pnext->u - pvert->u;
			dv = pnext->v - pvert->v;
			slope = du / dv;
			u_step = (int)(slope * 65536);
			u = (int)((pvert->u + slope * (vtop - pvert->v)) * 65536) + 65535;
			itop = (int)vtop;
			ibottom = (int)vbottom;
			for ( v = itop; v < ibottom; v++ )
			{
				pspan->u = u >> 16;
				pspan->v = v;
				u += u_step;
				pspan++;
			}
		}
		vtop = vbottom;
		if ( --i == 0 )
			i = r_spritedesc.nump;
	}
	while ( i != lmaxindex );
}

void D_SpriteScanRightEdge( void )
{
	int i, v, itop, ibottom;
	emitpoint_t *pvert, *pnext;
	sspan_t *pspan;
	float du, dv, vtop, vbottom, slope, uvert, unext, vvert, vnext;
	fixed16_t u, u_step;

	pspan = sprite_spans;
	i = minindex;
	pvert = &r_spritedesc.pverts[i];
	vvert = pvert->v;
	if ( vvert < r_refdef.fvrecty_adj )
		vvert = r_refdef.fvrecty_adj;
	if ( vvert > r_refdef.fvrectbottom_adj )
		vvert = r_refdef.fvrectbottom_adj;
	vtop = ceil(vvert);

	do
	{
		pvert = &r_spritedesc.pverts[i];
		pnext = pvert + 1;
		vnext = pnext->v;
		if ( vnext < r_refdef.fvrecty_adj )
			vnext = r_refdef.fvrecty_adj;
		if ( vnext > r_refdef.fvrectbottom_adj )
			vnext = r_refdef.fvrectbottom_adj;

		vbottom = ceil(vnext);
		if ( vbottom > vtop )
		{
			uvert = pvert->u;
			if ( uvert < r_refdef.fvrectx_adj )
				uvert = r_refdef.fvrectx_adj;
			if ( uvert > r_refdef.fvrectright_adj )
				uvert = r_refdef.fvrectright_adj;
			unext = pnext->u;
			if ( unext < r_refdef.fvrectx_adj )
				unext = r_refdef.fvrectx_adj;
			if ( unext > r_refdef.fvrectright_adj )
				unext = r_refdef.fvrectright_adj;
			du = unext - uvert;
			dv = vnext - vvert;
			slope = du / dv;
			u_step = (int)(slope * 65536);
			u = (int)((uvert + slope * (vtop - vvert)) * 65536) + 65535;
			itop = (int)vtop;
			ibottom = (int)vbottom;
			for ( v = itop; v < ibottom; v++ )
			{
				pspan->count = (u >> 16) - pspan->u;
				u += u_step;
				pspan++;
			}
		}
		vtop = vbottom;
		vvert = vnext;
		if ( ++i == r_spritedesc.nump )
			i = 0;
	}
	while ( i != maxindex );
	pspan->count = -128;
}

// Inferred Scout i386 settings. Preserve the separate vertical intermediates
// until register allocation and the final horizontal extent store.
#if defined(__i386__) && defined(__GNUC__) && __GNUC__ == 5 && __GNUC_MINOR__ == 4
HLSDK_GCC_OPTIMIZE("no-guess-branch-probability", "no-tree-ter")
#endif
void D_SpriteCalculateGradients( void )
{
	vec3_t p_saxis, p_taxis, p_temp1;
	float distinv, scale, sx;
	fixed16_t t, tmax;

	TransformVector(r_spritedesc.vright, p_saxis);
	TransformVector(r_spritedesc.vup, p_taxis);

	scale = 1.0 / r_spritedesc.scale;
	VectorScale(p_saxis, scale, p_saxis);
	VectorScale(p_taxis, -scale, p_taxis);

	distinv = 1.0 / -DotProduct(modelorg, r_spritedesc.vpn);
	sx = xscaleinv;
	d_sdivzstepu = p_saxis[0] * sx;
	d_tdivzstepu = p_taxis[0] * sx;
	d_sdivzstepv = -p_saxis[1] * yscaleinv;
	d_tdivzstepv = -p_taxis[1] * yscaleinv;
	d_zistepu = 0;
	d_zistepv = 0;
	d_sdivzorigin = p_saxis[2] - xcenter * d_sdivzstepu - ycenter * d_sdivzstepv;
	d_tdivzorigin = p_taxis[2] - xcenter * d_tdivzstepu - ycenter * d_tdivzstepv;
	d_ziorigin = distinv;

	TransformVector(modelorg, p_temp1);
	sadjust = (int)(DotProduct(p_temp1, p_saxis) * 65536 + 0.5) + ((cachewidth >> 1) << 16);
	t = (int)(DotProduct(p_temp1, p_taxis) * 65536 + 0.5) + ((sprite_height >> 1) << 16);
	tmax = (sprite_height << 16) - 1;
	tadjust = t;

	bbextents = (cachewidth << 16) - 1;
	bbextentt = tmax;
}

void D_SpriteSpanSkip( sspan_t *pspan, int skipCount )
{
	int i;

	i = skipCount / 2;
	while ( pspan->count != -128 )
	{
		if ( i >= skipCount )
		{
			pspan->count = 0;
			i = 0;
		}
		else
			i++;
		pspan++;
	}
}

void D_DrawSprite( void )
{
	int i, nump;
	float ymin, ymax;
	emitpoint_t *pverts;
	sspan_t spans[1601];

	sprite_spans = spans;
	ymin = 999999.9;
	ymax = -999999.9;
	pverts = r_spritedesc.pverts;
	for ( i = 0; i < r_spritedesc.nump; i++ )
	{
		if ( pverts->v < ymin )
		{
			ymin = pverts->v;
			minindex = i;
		}
		if ( pverts->v > ymax )
		{
			ymax = pverts->v;
			maxindex = i;
		}
		pverts++;
	}

	ymin = ceil( ymin );
	ymax = ceil( ymax );

	if ( ymin >= ymax )
		return;

	cachewidth = r_spritedesc.pspriteframe->width;
	sprite_height = r_spritedesc.pspriteframe->height;
	cacheblock = r_spritedesc.pspriteframe->pixels;

	nump = r_spritedesc.nump;
	pverts = r_spritedesc.pverts;
	pverts[nump] = pverts[0];
	D_SpriteCalculateGradients();
	D_SpriteScanLeftEdge();
	D_SpriteScanRightEdge();

	if ( d_spriteskip.value && spritedraw != D_SpriteDrawSpans )
		D_SpriteSpanSkip(sprite_spans, d_spriteskip.value);

	if ( sprite_spans && sprite_spans->count != -128 )
		spritedraw(sprite_spans);
}
