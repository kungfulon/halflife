#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "sys.h"
#include "conprint.h"
#include "engine_color.h"

float surfscale;
qboolean r_cache_thrash;
int sc_size;
surfcache_t *sc_rover;
surfcache_t *sc_base;
extern word *gWaterLastPalette;
qboolean is15bit = false;

#define GUARDSIZE 4

void D_CheckCacheGuard( void )
{
	byte *s;
	int i;

	s = (byte *)sc_base + sc_size;
	for ( i = 0; i < GUARDSIZE; i++ )
		if ( s[i] != (byte)i )
			Sys_Error( "D_CheckCacheGuard: failed" );
}

void D_ClearCacheGuard( void )
{
	byte *s;
	int i;

	s = (byte *)sc_base + sc_size;
	for ( i = 0; i < GUARDSIZE; i++ )
		s[i] = i;
}

void D_InitCaches( void )
{
	Con_Printf( "%ik surface cache\n", vid_surfcachesize / 1024 );
	sc_size = vid_surfcachesize - GUARDSIZE;
	sc_rover = sc_base = (surfcache_t *)vid_surfcache;
	sc_base->next = NULL;
	sc_base->owner = NULL;
	sc_base->size = sc_size;
	D_ClearCacheGuard();
}

void D_FlushCaches( void )
{
	surfcache_t *c;

	if ( !sc_base )
		return;

	for ( c = sc_base; c; c = c->next )
	{
		if ( c->owner )
			*c->owner = NULL;
	}

	sc_rover = sc_base;
	sc_base->next = NULL;
	sc_base->owner = NULL;
	sc_base->size = sc_size;
	gWaterLastPalette = NULL;
}

surfcache_t *D_SCAlloc( int width, int size )
{
	surfcache_t *new_surf;
	qboolean wrapped_this_time;

	if ( width < 0 || width > 256 )
		Sys_Error( "D_SCAlloc: bad cache width %d\n", width );

	if ( size <= 0 || size > 256 * 256 * 2 )
		Sys_Error( "D_SCAlloc: bad cache size %d\n", size );

	size = (size + offsetof( surfcache_t, data ) + 3) & ~3;
	if ( size > sc_size )
		Sys_Error( "D_SCAlloc: %i > cache size", size );

	wrapped_this_time = false;
	if ( !sc_rover || (byte *)sc_rover - (byte *)sc_base > sc_size - size )
	{
		if ( sc_rover )
			wrapped_this_time = true;
		sc_rover = sc_base;
	}

	new_surf = sc_rover;
	if ( sc_rover->owner )
		*sc_rover->owner = NULL;

	while ( new_surf->size < size )
	{
		sc_rover = sc_rover->next;
		if ( !sc_rover )
			Sys_Error( "D_SCAlloc: hit the end of memory" );
		if ( sc_rover->owner )
			*sc_rover->owner = NULL;

		new_surf->size += sc_rover->size;
		new_surf->next = sc_rover->next;
	}

	if ( new_surf->size - size > 256 )
	{
		sc_rover = (surfcache_t *)((byte *)new_surf + size);
		sc_rover->size = new_surf->size - size;
		sc_rover->next = new_surf->next;
		sc_rover->width = 0;
		sc_rover->owner = NULL;
		new_surf->next = sc_rover;
		new_surf->size = size;
	}
	else
		sc_rover = new_surf->next;

	new_surf->width = width;
	if ( width > 0 )
		new_surf->height = (size - offsetof( surfcache_t, data )) / width;
	new_surf->owner = NULL;

	if ( d_roverwrapped )
	{
		if ( wrapped_this_time || sc_rover >= d_initial_rover )
			r_cache_thrash = true;
	}
	else if ( wrapped_this_time )
	{
		d_roverwrapped = true;
	}

	D_CheckCacheGuard();
	return new_surf;
}

void D_SCDump( void )
{
	surfcache_t *test;

	for ( test = sc_base; test; test = test->next )
	{
		if ( test == sc_rover )
			Sys_Printf( "ROVER:\n" );
		printf( "%p : %i bytes     %i width\n", test, test->size, test->width );
	}
}

int MaskForNum( int num )
{
	if ( num == 128 )
		return 127;
	if ( num == 64 )
		return 63;
	if ( num == 32 )
		return 31;
	if ( num == 16 )
		return 15;
	return 255;
}

int D_log2( int num )
{
	int c = 0;
	while ( (num >>= 1) != 0 )
		c++;
	return c;
}

surfcache_t *D_CacheSurface( msurface_t *surface, int miplevel )
{
	surfcache_t *cache;

	r_drawsurf.texture = R_TextureAnimation( surface->texinfo->texture );
	r_drawsurf.lightadj[0] = d_lightstylevalue[surface->styles[0]];
	r_drawsurf.lightadj[1] = d_lightstylevalue[surface->styles[1]];
	r_drawsurf.lightadj[2] = d_lightstylevalue[surface->styles[2]];
	r_drawsurf.lightadj[3] = d_lightstylevalue[surface->styles[3]];

	cache = surface->cachespots[miplevel];
	if ( cache && cache->dlight >= surface->dlightframe - 1 )
		cache->dlight = surface->dlightframe;

	if ( cache && cache->dlight == surface->dlightframe &&
		 !(surface->dlightbits & r_dlightchanged) &&
		 cache->texture == r_drawsurf.texture &&
		 cache->lightadj[0] == r_drawsurf.lightadj[0] &&
		 cache->lightadj[1] == r_drawsurf.lightadj[1] &&
		 cache->lightadj[2] == r_drawsurf.lightadj[2] &&
		 cache->lightadj[3] == r_drawsurf.lightadj[3] )
		return cache;

	surfscale = 1.0 / (1 << miplevel);
	r_drawsurf.surfmip = miplevel;
	r_drawsurf.surfwidth = surface->extents[0] >> miplevel;
	r_drawsurf.rowbytes = r_drawsurf.surfwidth * 2;
	r_drawsurf.surfheight = surface->extents[1] >> miplevel;

	if ( !cache )
	{
		cache = D_SCAlloc( r_drawsurf.surfwidth, r_drawsurf.rowbytes * r_drawsurf.surfheight );
		surface->cachespots[miplevel] = cache;
		cache->owner = &surface->cachespots[miplevel];
		cache->mipscale = surfscale;
	}

	surface->dlightbits &= r_dlightactive;
	cache->dlight = surface->dlightframe;
	r_drawsurf.surfdat = cache->data;
	cache->texture = r_drawsurf.texture;
	cache->lightadj[0] = r_drawsurf.lightadj[0];
	cache->lightadj[1] = r_drawsurf.lightadj[1];
	cache->lightadj[2] = r_drawsurf.lightadj[2];
	cache->lightadj[3] = r_drawsurf.lightadj[3];

	r_drawsurf.surf = surface;
	c_surf++;
	R_DrawSurface();

	return surface->cachespots[miplevel];
}
