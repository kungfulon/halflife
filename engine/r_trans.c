#include "quakedef.h"
#ifdef SW_ENGINE
#include "d_iface.h"
#include "engine_color.h"
#include <x86intrin.h>
#include "conprint.h"
#include "mem.h"
#else
#include "GLQUAKE.H"
#include "gl_cvars.h"
#endif
#include "r_triangle.h"
#include "r_trans.h"
#include "cl_tent.h"
#include "r_studio.h"

void ClientDLL_DrawTransparentTriangles( void );

typedef struct
{
	cl_entity_t *pEnt;
	float distance;
} transObjRef;


qboolean r_intentities;
int max_translucent_objects = 0;
static int numTransObjs;
static int maxTransObjs;
static transObjRef *transObjects;
#ifdef SW_ENGINE
int r_blend;
#else
float r_blend;
#endif

void R_AllocObjects( int nMax )
{
	if ( transObjects )
		Con_Printf( "Transparent objects reallocate\n" );
	transObjects = Mem_Malloc( nMax * sizeof( transObjRef ) );
	Q_memset( transObjects, 0, nMax * sizeof( transObjRef ) );
	maxTransObjs = nMax;
}

void R_DestroyObjects( void )
{
	if ( transObjects )
	{
		Mem_Free( transObjects );
		transObjects = NULL;
	}
	maxTransObjs = 0;
}

float GlowBlend( cl_entity_t *pEntity )
{
	vec3_t tmp;
	float dist, brightness;
	pmtrace_t trace;

	VectorSubtract( r_entorigin, r_origin, tmp );
	dist = Length( tmp );

	pmove->usehull = 2;
	if ( r_traceglow.value )
		trace = PM_PlayerTrace( r_origin, r_entorigin, PM_GLASS_IGNORE, -1 );
	else
		trace = PM_PlayerTrace( r_origin, r_entorigin, PM_GLASS_IGNORE | PM_STUDIO_IGNORE, -1 );

	if ( (1.0 - trace.fraction) * dist > 8 )
		return 0;

	if ( pEntity->curstate.renderfx == kRenderFxNoDissipation )
		return pEntity->curstate.renderamt * (1.0 / 255.0);

	brightness = 19000 / (dist * dist);
	if ( brightness < 0.05 )
		brightness = 0.05;
	if ( brightness > 1 )
		brightness = 1;

	pEntity->curstate.scale = dist * 0.005;
	return brightness;
}

void RotatedBBox( vec_t *mins, vec_t *maxs, vec_t *angles, vec_t *tmins, vec_t *tmaxs )
{
	int i;
	float v, max;

	if ( !angles[0] && !angles[1] && !angles[2] )
	{
		VectorCopy( mins, tmins );
		VectorCopy( maxs, tmaxs );
		return;
	}

	max = 0;
	for ( i = 0; i < 3; i++ )
	{
		v = fabs( mins[i] );
		if ( v > max )
			max = v;
		v = fabs( maxs[i] );
		if ( v > max )
			max = v;
	}
	for ( i = 0; i < 3; i++ )
	{
		tmins[i] = -max;
		tmaxs[i] = max;
	}
}

void AddTEntity( cl_entity_t *pEnt )
{
	int i;
	float dist;
	vec3_t v;

	if ( numTransObjs >= maxTransObjs )
		Sys_Error( "AddTentity: Too many objects" );

	if ( pEnt->model && pEnt->model->type == mod_brush && pEnt->curstate.rendermode == kRenderTransAlpha )
	{
		dist = 1000000000;
	}
	else
	{
		VectorAdd( pEnt->model->mins, pEnt->model->maxs, v );
		VectorScale( v, 0.5, v );
		VectorAdd( v, pEnt->origin, v );
		VectorSubtract( r_origin, v, v );
		dist = DotProduct( v, v );
	}

	for ( i = numTransObjs; i > 0; i-- )
	{
		if ( !(dist > transObjects[i-1].distance) )
			break;
		transObjects[i].pEnt = transObjects[i-1].pEnt;
		transObjects[i].distance = transObjects[i-1].distance;
	}
	transObjects[i].pEnt = pEnt;
	transObjects[i].distance = dist;
	numTransObjs++;
}

void AppendTEntity( cl_entity_t *pEnt )
{
	float dist;
	vec3_t v;

	if ( numTransObjs >= maxTransObjs )
		Sys_Error( "AddTentity: Too many objects" );

	VectorAdd( pEnt->model->mins, pEnt->model->maxs, v );
	VectorScale( v, 0.5, v );
	VectorAdd( v, pEnt->origin, v );
	VectorSubtract( r_origin, v, v );
	dist = DotProduct( v, v );

	transObjects[numTransObjs].pEnt = pEnt;
	transObjects[numTransObjs].distance = dist;
	numTransObjs++;
}

#ifdef SW_ENGINE
void D_DrawTranslucentTexture( espan_t *pspan )
{
	int count, spancount;
	byte *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	float sdivz8stepu, tdivz8stepu, zi8stepu;
	int izi, izistep;
	short *pzbuff;

	sstep = 0;
	tstep = 0;

	pbase = cacheblock;
	sdivz8stepu = d_sdivzstepu * 8;
	tdivz8stepu = d_tdivzstepu * 8;
	zi8stepu = d_zistepu * 8;
	izistep = (int)(d_zistepu * 0x8000 * 0x10000);

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pzbuff = zspantable[pspan->v] + pspan->u;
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

		if ( zi > 0.9 )
		{
			izi = 0x7f000000;
			izistep = 0;
		}
		else
			izi = (int)(zi * 0x8000 * 0x10000);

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

			if ( is15bit )
			{
				do
				{
					if ( *pzbuff < (izi >> 16) )
					{
						unsigned int newcolor = *(short *)(pbase + ((t >> 16) * cachewidth + (s >> 16)) * 2);
						unsigned int oldcolor = *(short *)pdest;
						unsigned int deltacolor, signbits, blendbits, mask;

						const unsigned int highbits = 0x40100200;
						const unsigned int lowbits = 0x80200400;
						const unsigned int redblue = 0x7c1f;
						const unsigned int green = 0x03e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						deltacolor = (newcolor | lowbits) - oldcolor;
						deltacolor >>= 1;

						mask = 256;
						blendbits = r_blend & ~7;
						signbits = ~deltacolor & highbits;
						do
						{
							mask >>= 1;
							deltacolor &= ~highbits;
							oldcolor &= ~lowbits;
							deltacolor |= signbits;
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
					pzbuff++;
					izi += izistep;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
			else
			{
				do
				{
					if ( *pzbuff < (izi >> 16) )
					{
						unsigned int newcolor = *(short *)(pbase + ((t >> 16) * cachewidth + (s >> 16)) * 2);
						unsigned int oldcolor = *(short *)pdest;
						unsigned int deltacolor, signbits, blendbits, mask;

						const unsigned int highbits = 0x80100400;
						const unsigned int lowbits = 0x00200800;
						const unsigned int redblue = 0xf81f;
						const unsigned int green = 0x07e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						deltacolor = (newcolor | lowbits) - oldcolor;
						deltacolor >>= 1;
						if ( (newcolor & 0xf8000000) >= (oldcolor & 0xf8000000) )
							deltacolor |= 0x80000000;

						mask = 256;
						blendbits = r_blend & ~7;
						signbits = ~deltacolor & highbits;
						do
						{
							mask >>= 1;
							deltacolor &= ~highbits;
							oldcolor &= ~lowbits;
							deltacolor |= signbits;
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
					pzbuff++;
					izi += izistep;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}

			s = snext;
			t = tnext;
		}
		while ( count > 0 );
	}
	while ( (pspan = pspan->pnext) != NULL );
}

void D_DrawTranslucentColor( espan_t *pspan )
{
	int count, spancount;
	byte *pdest;

	float zi, du, dv, spancountminus1;
	float zi8stepu;
	unsigned int packedColor;
	int r, g, b, a, oneMinusAlpha;
	int izi, izistep;
	short *pzbuff;

	zi8stepu = d_zistepu * 8;
	izistep = (int)(d_zistepu * 0x8000 * 0x10000);

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pzbuff = zspantable[pspan->v] + pspan->u;
		count = pspan->count;

		du = pspan->u;
		dv = pspan->v;

		zi = d_ziorigin + dv * d_zistepv + du * d_zistepu;
		if ( zi > 0.9 )
		{
			izi = 0x7f000000;
			izistep = 0;
		}
		else
			izi = (int)(zi * 0x8000 * 0x10000);

		do
		{
			if ( count >= 8 )
				spancount = 8;
			else
				spancount = count;
			count -= spancount;

			if ( count )
			{

				zi += zi8stepu;
			}
			else
			{
				spancountminus1 = spancount - 1;

				zi += d_zistepu * spancountminus1;
			}

			r = currententity->curstate.rendercolor.r;
			g = currententity->curstate.rendercolor.g;
			b = currententity->curstate.rendercolor.b;
			a = currententity->curstate.renderamt;
			oneMinusAlpha = 255 - a;

			a = (a * 192) & 0xff00;
			packedColor = red_64klut[r + a] | green_64klut[g + a] | blue_64klut[b + a];

			if ( is15bit )
			{
				do
				{
					if ( *pzbuff < (izi >> 16) )
					{
						unsigned int s = *(short *)pdest;
						s = ((unsigned short)(((s & 0x7c00) * oneMinusAlpha) >> 8) & 0x7c00) |
							((unsigned short)(((s & 0x3e0) * oneMinusAlpha) >> 8) & 0x3e0) |
							((unsigned short)(((s & 0x1f) * oneMinusAlpha) >> 8) & 0x1f);
						*(short *)pdest = packedColor + s;
					}
					pdest += 2;
					pzbuff++;
					izi += izistep;
				}
				while ( --spancount > 0 );
			}
			else
			{
				do
				{
					if ( *pzbuff < (izi >> 16) )
					{
						unsigned int s = *(short *)pdest;
						s = ((unsigned short)(((s & 0xf800) * oneMinusAlpha) >> 8) & 0xf800) |
							((unsigned short)(((s & 0x7e0) * oneMinusAlpha) >> 8) & 0x7e0) |
							((unsigned short)(((s & 0x1f) * oneMinusAlpha) >> 8) & 0x1f);
						*(short *)pdest = packedColor + s;
					}
					pdest += 2;
					pzbuff++;
					izi += izistep;
				}
				while ( --spancount > 0 );
			}
		}
		while ( count > 0 );
	}
	while ( (pspan = pspan->pnext) != NULL );
}

void D_DrawTranslucentAdd( espan_t *pspan )
{
	int count, spancount;
	byte *pbase, *pdest;
	fixed16_t s, t, snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	float sdivz8stepu, tdivz8stepu, zi8stepu;
	int izi, izistep;
	short *pzbuff;

	sstep = 0;
	tstep = 0;

	pbase = cacheblock;
	sdivz8stepu = d_sdivzstepu * 8;
	tdivz8stepu = d_tdivzstepu * 8;
	zi8stepu = d_zistepu * 8;
	izistep = (int)(d_zistepu * 0x8000 * 0x10000);

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pzbuff = zspantable[pspan->v] + pspan->u;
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

		if ( zi > 0.9 )
		{
			izi = 0x7f000000;
			izistep = 0;
		}
		else
			izi = (int)(zi * 0x8000 * 0x10000);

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

			if ( is15bit )
			{
				do
				{
					if ( *pzbuff < (izi >> 16) )
					{
						unsigned int newcolor = *(short *)(pbase + ((t >> 16) * cachewidth + (s >> 16)) * 2);
						unsigned int oldcolor = *(short *)pdest;
						unsigned int deltacolor, carrybits, blendbits, mask;

						const unsigned int highbits = 0x40100200;
						const unsigned int lowbits = 0x80200400;
						const unsigned int redblue = 0x7c1f;
						const unsigned int green = 0x03e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						carrybits = 0;
						blendbits = r_blend & ~15;

						if ( blendbits >= 240 )
						{
							oldcolor += newcolor;
							carrybits = oldcolor & lowbits;
						}
						else
						{
							deltacolor = newcolor >> 1;
							mask = 256;
							do
							{
								mask >>= 1;
								deltacolor &= ~highbits;
								oldcolor &= ~lowbits;
								if ( blendbits & mask )
								{
									blendbits ^= mask;
									oldcolor += deltacolor;
									carrybits |= oldcolor & lowbits;
								}
								deltacolor >>= 1;
							}
							while ( blendbits );
						}

						if ( carrybits )
						{
							oldcolor |= lowbits - (carrybits >> 5);
						}
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					pzbuff++;
					izi += izistep;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}
			else
			{
				do
				{
					if ( *pzbuff < (izi >> 16) )
					{
						unsigned int newcolor = *(short *)(pbase + ((t >> 16) * cachewidth + (s >> 16)) * 2);
						unsigned int oldcolor = *(short *)pdest, prevcolor;
						unsigned int deltacolor, carrybits, blendbits, mask;

						const unsigned int highbits = 0x80100400;
						const unsigned int lowbits = 0x00200800;
						const unsigned int redblue = 0xf81f;
						const unsigned int green = 0x07e0;

						oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
						newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

						carrybits = 0;
						blendbits = r_blend & ~15;

						if ( blendbits >= 240 )
						{
							prevcolor = oldcolor;
							oldcolor += newcolor;
							carrybits = oldcolor & lowbits;
							if ( oldcolor < prevcolor )
								carrybits |= 1;
						}
						else
						{
							deltacolor = newcolor >> 1;
							mask = 256;
							do
							{
								mask >>= 1;
								deltacolor &= ~highbits;
								oldcolor &= ~lowbits;
								if ( blendbits & mask )
								{
									blendbits ^= mask;
									prevcolor = oldcolor;
									oldcolor += deltacolor;
									carrybits |= oldcolor & lowbits;
									if ( oldcolor < prevcolor )
										carrybits |= 1;
								}
								deltacolor >>= 1;
							}
							while ( blendbits );
						}

						if ( carrybits )
						{
							carrybits = __rord( carrybits, 1 );
							oldcolor |= ((carrybits | (lowbits >> 1)) - (carrybits >> 5)) << 1;
						}
						*(short *)pdest = ((oldcolor >> 16) & redblue) | (oldcolor & green);
					}
					pdest += 2;
					pzbuff++;
					izi += izistep;
					s += sstep;
					t += tstep;
				}
				while ( --spancount > 0 );
			}

			s = snext;
			t = tnext;
		}
		while ( count > 0 );
	}
	while ( (pspan = pspan->pnext) != NULL );
}

void D_DrawTransHoles( espan_t *pspan )
{
	fixed16_t s, t;
	byte *pbase, *pdest;
	short *pzbuff;

	int count, spancount;
	fixed16_t snext, tnext, sstep, tstep;
	float sdivz, tdivz, zi, z, du, dv, spancountminus1;
	float sdivz8stepu, tdivz8stepu, zi8stepu;
	int izi, izistep;

	sstep = 0;
	tstep = 0;

	pbase = cacheblock;
	sdivz8stepu = d_sdivzstepu * 8;
	tdivz8stepu = d_tdivzstepu * 8;
	zi8stepu = d_zistepu * 8;
	izistep = (int)(d_zistepu * 0x8000 * 0x10000);

	do
	{
		pdest = d_viewbuffer + screenwidth * pspan->v + pspan->u * 2;
		pzbuff = zspantable[pspan->v] + pspan->u;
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

		if ( zi > 0.9 )
		{
			izi = 0x7f000000;
			izistep = 0;
		}
		else
			izi = (int)(zi * 0x8000 * 0x10000);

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
				if ( *pzbuff < (izi >> 16) )
				{
					unsigned short newcolor;

					newcolor = *(short *)(pbase + ((t >> 16) * cachewidth + (s >> 16)) * 2);
					if ( newcolor != 31 )
					{
						*(short *)pdest = newcolor;
						*pzbuff = izi >> 16;
					}
				}
				pdest += 2;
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

void R_DrawTEntitiesOnList( qboolean clientOnly )
{
	int i, j, clipflags, done = 0;
	vec3_t oldorigin;
	model_t *clmodel;
	float minmaxs[6];
	edge_t ledges[NUMSTACKEDGES + 1];
	surf_t lsurfs[NUMSTACKSURFACES + 1];

	if ( !r_drawentities.value )
		return;

	if ( auxedges )
		r_edges = auxedges;
	else
		r_edges = (edge_t *)(((unsigned int)ledges + CACHE_SIZE - 1) & ~(CACHE_SIZE - 1));

	if ( r_surfsonstack )
	{
		surfaces = (surf_t *)(((unsigned int)lsurfs + CACHE_SIZE - 1) & ~(CACHE_SIZE - 1));
		surf_max = surfaces + r_cnumsurfs;
		surfaces--;
	}

	r_intentities = true;
	VectorCopy( modelorg, oldorigin );
	insubmodel = true;
	r_dlightframecount = r_framecount;

	if ( !clientOnly )
	{
		for ( i = 0; i < numTransObjs; i++ )
		{
			currententity = transObjects[i].pEnt;

			r_blend = CL_FxBlend( currententity );
			if ( !r_blend )
				continue;

			if ( currententity->curstate.rendermode == kRenderGlow && currententity->model->type != mod_sprite )
				Con_Printf( "Non-sprite set to glow!\n" );

			clmodel = currententity->model;
			switch ( clmodel->type )
			{
			case mod_brush:
				RotatedBBox( clmodel->mins, clmodel->maxs, currententity->angles, minmaxs, minmaxs + 3 );
				VectorAdd( minmaxs, currententity->origin, minmaxs );
				VectorAdd( (minmaxs + 3), currententity->origin, (minmaxs + 3) );

				clipflags = R_BmodelCheckBBox( clmodel, minmaxs );
				if ( clipflags == BMODEL_FULLY_CLIPPED )
					break;
				R_BeginEdgeFrame();

				VectorCopy( currententity->origin, r_entorigin );
				VectorSubtract( r_origin, r_entorigin, modelorg );
				VectorCopy( modelorg, r_worldmodelorg );
				r_pcurrentvertbase = clmodel->vertexes;
				R_RotateBmodel();

				if ( currententity->curstate.rendermode == kRenderTransAlpha )
				{
					int k;
					if ( clmodel->firstmodelsurface )
					{
						for ( k = 0; k < MAX_DLIGHTS; k++ )
						{
							vec3_t saveOrigin;
							if ( cl_dlights[k].die < cl.time || !cl_dlights[k].radius )
								continue;

							VectorCopy( cl_dlights[k].origin, saveOrigin );
							VectorSubtract( cl_dlights[k].origin, currententity->origin, cl_dlights[k].origin );
							R_MarkLights( &cl_dlights[k], 1u << k, clmodel->nodes + clmodel->hulls[0].firstclipnode );
							VectorCopy( saveOrigin, cl_dlights[k].origin );
						}
					}
				}

				switch ( currententity->curstate.rendermode )
				{
				case kRenderTransColor:
					d_drawspans = D_DrawTranslucentColor;
					break;
				case kRenderTransTexture:
					d_drawspans = D_DrawTranslucentTexture;
					break;
				case kRenderTransAlpha:
					d_drawspans = D_DrawTransHoles;
					break;
				case kRenderTransAdd:
					d_drawspans = D_DrawTranslucentAdd;
					break;
				}

				if ( r_drawpolys | r_drawculledpolys )
					R_ZDrawSubmodelPolys( clmodel );
				else
				{
					r_pefragtopnode = NULL;
					for ( j = 0; j < 3; ++j )
					{
						r_emins[j] = minmaxs[j];
						r_emaxs[j] = minmaxs[j+3];
					}
					R_SplitEntityOnNode2( cl.worldmodel->nodes );
					if ( r_pefragtopnode )
					{
						currententity->topnode = r_pefragtopnode;
						r_clipflags = clipflags;
						R_DrawSubmodelPolygons( clmodel, clipflags );
						currententity->topnode = NULL;
					}
				}

				VectorCopy( base_vpn, vpn );
				VectorCopy( base_vup, vup );
				VectorCopy( base_vright, vright );
				VectorCopy( oldorigin, modelorg );
				R_TransformFrustum();
				R_ScanEdges();
				break;

			case mod_sprite:
				switch ( currententity->curstate.rendermode )
				{
				case kRenderTransTexture:
					spritedraw = D_SpriteDrawSpansTrans;
					break;
				case kRenderTransAdd:
					spritedraw = D_SpriteDrawSpansAdd;
					break;
				case kRenderGlow:
					spritedraw = D_SpriteDrawSpansGlow;
					break;
				case kRenderTransAlpha:
					spritedraw = D_SpriteDrawSpansAlpha;
					break;
				default:
					spritedraw = D_SpriteDrawSpans;
					break;
				}
				if ( currententity->curstate.body )
				{
					float *pAttachment = R_GetAttachmentPoint( currententity->curstate.skin, currententity->curstate.body );
					VectorCopy( pAttachment, r_entorigin );
				}
				else
				{
					VectorCopy( currententity->origin, r_entorigin );
				}

				VectorSubtract( r_origin, r_entorigin, modelorg );
				if ( currententity->curstate.rendermode == kRenderGlow )
					r_blend = r_blend * GlowBlend( currententity );
				if ( r_blend )
					R_DrawSprite();
				break;

			case mod_alias:
				break;

			case mod_studio:
			{
				void *poldpolysetdraw = polysetdraw;
				if ( currententity->curstate.rendermode == kRenderTransAdd )
					polysetdraw = D_PolysetDrawSpansTransAdd;
				else if ( currententity->curstate.rendermode == kRenderTransAlpha )
					polysetdraw = D_PolysetDrawHole;
				else
					polysetdraw = D_PolysetDrawSpansTrans;

				if ( currententity->player )
				{
					pStudioAPI->StudioDrawPlayer( STUDIO_RENDER | STUDIO_EVENTS,
						&cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
				}
				else if ( currententity->curstate.movetype == MOVETYPE_FOLLOW )
				{
					const int count = numTransObjs;
					for ( j = 0; j < count; j++ )
					{
						if ( transObjects[j].pEnt->index == currententity->curstate.aiment )
						{
							currententity = transObjects[j].pEnt;
							if ( currententity->player )
								pStudioAPI->StudioDrawPlayer( 0, &cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
							else
								pStudioAPI->StudioDrawModel( 0 );
							currententity = transObjects[i].pEnt;
							pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
							break;
						}
					}
				}
				else
				{
					pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
				}
				polysetdraw = poldpolysetdraw;
				break;
			}
			}
		}
	}

	insubmodel = false;
	ClientDLL_DrawTransparentTriangles();
	d_drawspans = D_DrawSpans8;
	r_intentities = false;
	numTransObjs = 0;
}
#else
void R_DrawTEntitiesOnList( qboolean clientOnly )
{
	int i, j;

	if ( !r_drawentities.value )
		return;

	if ( !clientOnly )
	{
		for ( i = 0; i < numTransObjs; i++ )
		{
			R_SetFogEnabled( false );
			currententity = transObjects[i].pEnt;

			r_blend = CL_FxBlend( currententity );
			if ( r_blend <= 0 )
				continue;
			r_blend *= 1.0 / 255.0;

			if ( currententity->curstate.rendermode == kRenderGlow && currententity->model->type != mod_sprite )
				Con_DPrintf( "Non-sprite set to glow!\n" );

			switch ( currententity->model->type )
			{
			case mod_brush:
				if ( g_bUserFogOn && currententity->curstate.rendermode != kRenderGlow &&
					currententity->curstate.rendermode != kRenderTransAdd )
					R_SetFogEnabled( true );
				R_DrawBrushModel( currententity );
				break;

			case mod_sprite:
				if ( currententity->curstate.body )
				{
					float *pAttachment = R_GetAttachmentPoint( currententity->curstate.skin, currententity->curstate.body );
					VectorCopy( pAttachment, r_entorigin );
				}
				else
				{
					VectorCopy( currententity->origin, r_entorigin );
				}

				if ( currententity->curstate.rendermode == kRenderGlow )
					r_blend = r_blend * GlowBlend( currententity );
				if ( r_blend )
					R_DrawSpriteModel( currententity );
				break;

			case mod_alias:
				R_DrawAliasModel( currententity );
				break;

			case mod_studio:
				if ( !currententity->curstate.renderamt )
					break;
				if ( currententity->player )
				{
					pStudioAPI->StudioDrawPlayer( STUDIO_RENDER | STUDIO_EVENTS,
						&cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
				}
				else if ( currententity->curstate.movetype == MOVETYPE_FOLLOW )
				{
					for ( j = 0; j < numTransObjs; j++ )
					{
						if ( transObjects[j].pEnt->index == currententity->curstate.aiment )
						{
							currententity = transObjects[j].pEnt;
							if ( currententity->player )
								pStudioAPI->StudioDrawPlayer( 0, &cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
							else
								pStudioAPI->StudioDrawModel( 0 );
							currententity = transObjects[i].pEnt;
							pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
							break;
						}
					}
				}
				else
				{
					pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
				}
				break;
			}
		}
	}

	GL_DisableMultitexture();
	qglEnable( GL_ALPHA_TEST );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );

	if ( g_bUserFogOn )
		R_SetFogEnabled( false );
	ClientDLL_DrawTransparentTriangles();
	if ( g_bUserFogOn )
		R_SetFogEnabled( true );

	numTransObjs = 0;
	r_blend = 1;
}
#endif
