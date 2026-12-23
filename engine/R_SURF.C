#define HL_ENGINE_NO_DRAW
#include <fpu_control.h>
#include "../common/compiler.h"
#include "engine_common.h"
#include "model.h"
#include "vmodes.h"
#include "client.h"
#include "r_local.h"
#include "d_local.h"
#include "server.h"
#include "d_iface.h"
#include "mem.h"
#include "r_trans.h"
#include "render.h"
#include "engine_color.h"
#include "sys.h"
#include "conprint.h"
#include "zone.h"
#include "decal.h"
#include "view.h"
#include "pr_dlls.h"

#define MAX_DECAL_POOL 4096
#define FDECAL_PERMANENT 0x01
#define FDECAL_CUSTOM 0x04
#define FDECAL_FLIPX 0x08
#define FDECAL_FLIPY 0x10
#define FDECAL_MANAGED 0x80

texture_t *Draw_DecalTexture( int index );
void AngleVectorsTranspose( const vec_t *angles, vec_t *forward, vec_t *right, vec_t *up );
int LeafId( msurface_t *psurface );
void R_DrawInitLut( void );
void R_SetupTextureIndex( int u );
void R_InvalidateSurface( msurface_t *surface );
void R_DrawSurfaceBlock16( void );
void R_DrawSurfaceBlock16Holes( void );
void R_DrawSurfaceBlock16Fullbright1( void );
void R_DrawSurfaceBlock16Filtered( void );
void R_DrawSurfaceBlock16Fullbright2( void );
void R_DrawSurfaceBlock16Fullbright3( void );
void R_DrawSurfaceBlock16Fullbright4( void );
void R_DrawSurfaceBlock16Fullbright5( void );
static void R_DecalRect( decal_t *decals, vrect_t *decalrect, int surfmip );
static int R_DecalUnProject( decal_t *pdecal, vec_t *position );
void R_DecalCreate( msurface_t *psurface, int textureIndex, int scale, int x, int y );
static void R_DecalCacheSurface( byte *psource, short unsigned int *ppalette, byte *pdest );
static void R_DrawDecals( decal_t *list, byte *decalbuffer, int s, int t );
static void R_DrawScaledDecal( decal_t *list, byte *decalbuffer, int s, int t );
static short unsigned int *R_DecalLightSurface( unsigned char *psource, short unsigned int *prowdest );
static short unsigned int *R_DecalFullbrightSurface( unsigned char *psource, short unsigned int *prowdest );
static short unsigned int *R_DecalFilteredSurface( unsigned char *psource, short unsigned int *prowdest );

drawsurf_t r_drawsurf;
int lightleft;
int sourcesstep;
int blocksize;
int sourcetstep;
int lightdelta;
int lightdeltastep;
int lightright;
int lightleftstep;
int lightrightstep;
int blockdivshift;
unsigned int blockdivmask;
void *prowdestbase;
unsigned char *pbasesource;
int surfrowbytes;
int r_stepback;
int r_lightwidth;
int r_numhblocks;
int r_numvblocks;
int r_deltav;
unsigned char *r_sourcemax;
colorVec *r_lightptr;
colorVec blocklights[324];
texture_t *r_basetexture[18];
int r_offset;
int sourcevstep;
short unsigned int *r_palette;
double lut_8byte_aligner;
byte r_lut[65536];
word red_64klut[65536];
word lut_realigner1[256];
word green_64klut[65536];
word lut_realigner2[256];
word blue_64klut[65536];
static decal_t gDecalPool[4096];
static int gDecalCount;
static vec3_t gDecalPos;
static model_t *gDecalModel;
static texture_t *gDecalTexture;
static int gDecalIndex;
static int gDecalSize;
static int gDecalFlags;
static int gDecalEntity;
float gDecalAppliedScale;
static int gBits[8] = { 0, 0, 1, 1, 2, 2, 2, 3 };
static int rtable[20][20] = {
	{ 1630, 2723, 2341, 227, 534, 916, 2865, 356, 1445, 2401, 780, 2919, 3136, 2817, 770, 496, 338, 2106, 2607, 2420 },
	{ 951, 2377, 3087, 2028, 595, 444, 3128, 1635, 2979, 3341, 1707, 1580, 2947, 299, 88, 433, 2364, 73, 774, 1361 },
	{ 418, 1919, 430, 3347, 2211, 1829, 1942, 118, 2595, 2530, 1669, 2043, 3326, 637, 2126, 1487, 2005, 1086, 13, 1734 },
	{ 2407, 1413, 3095, 2829, 2314, 1470, 536, 207, 604, 2233, 1398, 679, 1950, 1951, 603, 2686, 297, 2195, 9, 728 },
	{ 318, 2777, 2214, 2611, 3282, 1256, 1422, 3031, 3225, 404, 955, 641, 751, 2885, 1468, 2589, 2375, 522, 587, 2365 },
	{ 3257, 1240, 1531, 2298, 1876, 2893, 2132, 841, 260, 254, 3132, 2026, 929, 2756, 2739, 68, 3206, 2833, 1647, 2421 },
	{ 1494, 1831, 77, 2103, 522, 14, 3145, 39, 2828, 736, 473, 1874, 1225, 234, 775, 1842, 1396, 669, 2693, 2566 },
	{ 2225, 1424, 2026, 2315, 1669, 732, 1419, 2645, 2670, 1707, 3175, 1457, 154, 890, 237, 2528, 1942, 3124, 815, 3268 },
	{ 1730, 1330, 817, 1521, 590, 1553, 1987, 2254, 1385, 3176, 1134, 2284, 227, 2775, 1372, 367, 1569, 437, 2100, 3233 },
	{ 2373, 1126, 738, 2245, 316, 963, 2273, 860, 1459, 1242, 2176, 1097, 1080, 1208, 2491, 2052, 2610, 1964, 151, 1856 },
	{ 704, 2625, 275, 1074, 407, 2265, 2551, 330, 312, 811, 375, 246, 83, 1665, 1314, 808, 1811, 766, 1053, 1360 },
	{ 456, 2259, 1010, 3007, 3341, 2599, 3153, 2824, 1931, 2255, 468, 2647, 1674, 1027, 2662, 2393, 1558, 497, 2539, 2057 },
	{ 2029, 2030, 139, 233, 1600, 224, 1665, 2150, 2233, 702, 2921, 2574, 327, 2393, 156, 1266, 2614, 2393, 722, 2325 },
	{ 651, 3022, 1815, 1783, 1796, 3111, 842, 2068, 2717, 2888, 2587, 1272, 3041, 1050, 1565, 1783, 105, 2659, 773, 2396 },
	{ 2291, 2313, 814, 2385, 1011, 1730, 2685, 456, 2234, 117, 2423, 1648, 2175, 3245, 423, 933, 1210, 1221, 2182, 2446 },
	{ 2020, 1646, 1698, 437, 3240, 1092, 2303, 1054, 1377, 59, 285, 977, 874, 2432, 1089, 515, 2388, 2667, 2465, 467 },
	{ 856, 579, 776, 2459, 3097, 1458, 301, 1127, 1268, 3016, 1262, 2904, 2735, 978, 2111, 2782, 2594, 1633, 2724, 1305 },
	{ 2559, 3056, 1993, 1852, 708, 721, 1280, 2830, 1701, 2537, 678, 1481, 880, 3310, 2316, 2549, 732, 1452, 3106, 2287 },
	{ 3106, 729, 1324, 2862, 2996, 2823, 886, 867, 3074, 2968, 1399, 2778, 1744, 1767, 103, 705, 22, 341, 2328, 260 },
	{ 3336, 467, 2052, 1564, 2234, 2026, 1583, 1928, 9, 3084, 2093, 256, 1262, 1483, 974, 3311, 3295, 1658, 2164, 249 }
};
short unsigned int fpu_cw;
short unsigned int my_cw = 0x037f;
extern qboolean g_bUsingInGameAdvertisements;

void R_AddDynamicLights( void )
{
	msurface_t *surf;
	int lnum, sd, td;
	float dist, rad, minlight;
	vec3_t local, impact;
	int s, t, smax, tmax;
	mtexinfo_t *tex;

	surf = r_drawsurf.surf;
	smax = (surf->extents[0] >> 4) + 1;
	tmax = (surf->extents[1] >> 4) + 1;
	tex = surf->texinfo;
	for ( lnum = 0; lnum < MAX_DLIGHTS; lnum++ )
	{
		if ( !((surf->dlightbits >> lnum) & 1) )
			continue;
		VectorSubtract( cl_dlights[lnum].origin, currententity->origin, impact );
		rad = cl_dlights[lnum].radius;
		dist = DotProduct( impact, surf->plane->normal ) - surf->plane->dist;
		rad -= fabs( dist );
		minlight = cl_dlights[lnum].minlight;
		if ( rad < minlight )
			continue;
		minlight = rad - minlight;
		local[0] = DotProduct( impact, tex->vecs[0] ) + tex->vecs[0][3] - surf->texturemins[0];
		local[1] = DotProduct( impact, tex->vecs[1] ) + tex->vecs[1][3] - surf->texturemins[1];

		for ( t = 0; t < tmax; t++ )
		{
			td = local[1] - t * 16;
			if ( td < 0 )
				td = -td;
			for ( s = 0; s < smax; s++ )
			{
				sd = local[0] - s * 16;
				if ( sd < 0 )
					sd = -sd;
				if ( sd > td )
					dist = sd + (td >> 1);
				else
					dist = td + (sd >> 1);
				if ( dist < minlight )
				{
					int32 delta = (rad - dist) * 256;
					blocklights[t*smax+s].r += (delta * cl_dlights[lnum].color.r) >> 8;
					blocklights[t*smax+s].g += (delta * cl_dlights[lnum].color.g) >> 8;
					blocklights[t*smax+s].b += (delta * cl_dlights[lnum].color.b) >> 8;
				}
			}
		}
	}
}

void R_BuildLightMap( void )
{
	int smax, tmax;
	int i, size;
	color24 *lightmap;
	unsigned int scale;
	int maps;
	msurface_t *surf;

	surf = r_drawsurf.surf;
	smax = (surf->extents[0] >> 4) + 1;
	tmax = (surf->extents[1] >> 4) + 1;
	size = smax * tmax;
	if ( filterMode )
	{
		for ( i = 0; i < size; i++ )
		{
			blocklights[i].r = 65535 * filterColorRed * filterBrightness;
			blocklights[i].g = 65535 * filterColorGreen * filterBrightness;
			blocklights[i].b = 65535 * filterColorBlue * filterBrightness;
		}
		return;
	}
	if ( r_fullbright.value == 1 || !cl.worldmodel->lightdata )
	{
		for ( i = 0; i < size; i++ )
		{
			blocklights[i].r = 65535;
			blocklights[i].g = 65535;
			blocklights[i].b = 65535;
		}
		return;
	}

	lightmap = surf->samples;
	for ( i = 0; i < size; i++ )
	{
		blocklights[i].r = r_refdef.ambientlight.r << 8;
		blocklights[i].g = r_refdef.ambientlight.g << 8;
		blocklights[i].b = r_refdef.ambientlight.b << 8;
	}

	if ( lightmap )
	{
		if ( r_lightmap.value == -1 && r_lightstyle.value == -1 )
		{
			for ( maps = 0; maps < MAXLIGHTMAPS && surf->styles[maps] != 255; maps++ )
			{
				scale = r_drawsurf.lightadj[maps];
				for ( i = 0; i < size; i++ )
				{
					blocklights[i].r += lightmap[i].r * scale;
					blocklights[i].g += lightmap[i].g * scale;
					blocklights[i].b += lightmap[i].b * scale;
				}
				lightmap += size;
			}
		}
		else
		{
			for ( maps = 0; maps < MAXLIGHTMAPS && surf->styles[maps] != 255; maps++ )
			{
				if ( maps == r_lightmap.value || surf->styles[maps] == r_lightstyle.value )
				{
					scale = 264;
					for ( i = 0; i < size; i++ )
					{
						blocklights[i].r += lightmap[i].r * scale;
						blocklights[i].g += lightmap[i].g * scale;
						blocklights[i].b += lightmap[i].b * scale;
					}
				}
				lightmap += size;
			}
		}
	}
	if ( surf->dlightframe == r_framecount )
		R_AddDynamicLights();

	for ( i = 0; i < size; i++ )
	{
		if ( blocklights[i].r >= 0xff00 )
			blocklights[i].r = 0xff00;
		else
			blocklights[i].r = (lightgammatable[blocklights[i].r >> 6] << 6) & 0xff00;
		if ( blocklights[i].g >= 0xff00 )
			blocklights[i].g = 0xff00;
		else
			blocklights[i].g = (lightgammatable[blocklights[i].g >> 6] << 6) & 0xff00;
		if ( blocklights[i].b >= 0xff00 )
			blocklights[i].b = 0xff00;
		else
			blocklights[i].b = (lightgammatable[blocklights[i].b >> 6] << 6) & 0xff00;
	}
}

texture_t *R_TextureAnimation( texture_t *base )
{
	int relative;
	int count;

	if ( currententity->curstate.frame && base->alternate_anims )
		base = base->alternate_anims;
	if ( !base->anim_total )
		return base;
	if ( base->name[0] == '-' )
		return base;
	relative = (int)(cl.time * 10) % base->anim_total;
	count = 0;
	while ( base->anim_min > relative || base->anim_max <= relative )
	{
		base = base->anim_next;
		if ( !base )
			Sys_Error( "R_TextureAnimation: broken cycle" );
		if ( ++count > 100 )
			Sys_Error( "R_TextureAnimation: infinite cycle" );
	}
	return base;
}

void R_DrawSurface( void )
{
	int smax, tmax;
	int u, v;
	decal_t *decals;
	int soffset, basetoffset;
	int horzblockstep;
	byte *pcolumndest;
	void (*pblockdrawer)( void );
	unsigned short *(*pdecaldrawer)( unsigned char *, unsigned short * );

	R_BuildLightMap();
	surfrowbytes = r_drawsurf.rowbytes;
	blocksize = 16 >> r_drawsurf.surfmip;
	blockdivshift = 4 - r_drawsurf.surfmip;
	blockdivmask = (1 << blockdivshift) - 1;
	r_lightwidth = (r_drawsurf.surf->extents[0] >> 4) + 1;
	r_numhblocks = r_drawsurf.surfwidth >> blockdivshift;
	r_numvblocks = r_drawsurf.surfheight >> blockdivshift;

	decals = r_drawsurf.surf->pdecals;
	if ( currententity->curstate.rendermode == kRenderTransAlpha )
	{
		pblockdrawer = R_DrawSurfaceBlock16Holes;
		pdecaldrawer = NULL;
		decals = NULL;
	}
	else if ( currententity->curstate.rendermode != kRenderNormal || (r_drawsurf.surf->flags & SURF_DRAWTILED) )
	{
		if ( filterMode )
		{
			pblockdrawer = R_DrawSurfaceBlock16Filtered;
			pdecaldrawer = R_DecalFilteredSurface;
		}
		else
		{
			pblockdrawer = R_DrawSurfaceBlock16Fullbright1;
			pdecaldrawer = R_DecalFullbrightSurface;
		}
	}
	else if ( filterMode )
	{
		pblockdrawer = R_DrawSurfaceBlock16Filtered;
		pdecaldrawer = R_DecalFilteredSurface;
	}
	else
	{
		switch ( (int)r_fullbright.value )
		{
		case 1:
			pblockdrawer = R_DrawSurfaceBlock16Fullbright1;
			pdecaldrawer = R_DecalFullbrightSurface;
			break;
		case 2:
			pblockdrawer = R_DrawSurfaceBlock16Fullbright2;
			pdecaldrawer = R_DecalFullbrightSurface;
			break;
		case 3:
			pblockdrawer = R_DrawSurfaceBlock16Fullbright3;
			pdecaldrawer = NULL;
			decals = NULL;
			break;
		case 4:
		case 5:
			pblockdrawer = R_DrawSurfaceBlock16Fullbright5;
			pdecaldrawer = NULL;
			decals = NULL;
			break;
		default:
			pblockdrawer = R_DrawSurfaceBlock16;
			pdecaldrawer = R_DecalLightSurface;
			break;
		}
	}

	horzblockstep = blocksize * 2;
	smax = r_drawsurf.texture->width >> r_drawsurf.surfmip;
	tmax = r_drawsurf.texture->height >> r_drawsurf.surfmip;
	sourcetstep = smax;
	sourcevstep = smax * blocksize;
	r_stepback = smax * tmax;
	soffset = ((r_drawsurf.surf->texturemins[0] >> r_drawsurf.surfmip) + (smax << 16)) % smax;
	basetoffset = (((r_drawsurf.surf->texturemins[1] >> r_drawsurf.surfmip) + (tmax << 16)) % tmax) * smax;
	R_SetupTextureIndex( 0 );
	pcolumndest = (byte *)r_drawsurf.surfdat;
	R_DrawInitLut();

	if ( decals )
	{
		byte *psource;
		unsigned short *prowdest;
		word *ppalette;
		vrect_t decalrect;
		int vmax;
		static byte decalbuffer[16 * 16 * 4];

		R_DecalRect( decals, &decalrect, r_drawsurf.surfmip );
		decalrect.x >>= blockdivshift;
		decalrect.y >>= blockdivshift;
		decalrect.width = (decalrect.width + blocksize - 1) >> blockdivshift;
		decalrect.height = (decalrect.height + blocksize - 1) >> blockdivshift;
		vmax = r_numvblocks;
		for ( u = 0; u < r_numhblocks; u++ )
		{
			r_lightptr = &blocklights[u];
			r_deltav = 0;
			prowdestbase = pcolumndest;
			r_offset = soffset + basetoffset;
			if ( u < decalrect.x || u > decalrect.width )
				pblockdrawer();
			else
			{
				prowdest = (unsigned short *)pcolumndest;
				r_numvblocks = decalrect.y;
				if ( r_numvblocks )
				{
					pblockdrawer();
					prowdest += (surfrowbytes / 2) * r_numvblocks * blocksize;
				}

				for ( v = decalrect.y; v < decalrect.height; v++ )
				{
					psource = (byte *)r_basetexture[v] + r_basetexture[v]->offsets[r_drawsurf.surfmip] + r_offset;
					ppalette = (word *)((byte *)r_basetexture[v] + r_basetexture[v]->paloffset);
					R_DecalCacheSurface( psource, ppalette, decalbuffer );
					R_DrawDecals( decals, decalbuffer, u << blockdivshift, v << blockdivshift );
					prowdest = pdecaldrawer( decalbuffer, prowdest );
				}
				r_numvblocks = vmax - decalrect.height;
				if ( r_numvblocks > 0 )
				{
					r_deltav = v;
					prowdestbase = prowdest;
					pblockdrawer();
				}
			}
			r_numvblocks = vmax;
			soffset += blocksize;
			if ( soffset >= smax )
			{
				R_SetupTextureIndex( u + 1 );
				soffset = 0;
			}
			pcolumndest += horzblockstep;
		}
	}
	else
	{
		r_deltav = 0;
		for ( u = 0; u < r_numhblocks; u++ )
		{
			r_lightptr = &blocklights[u];
			prowdestbase = pcolumndest;
			r_offset = soffset + basetoffset;
			pblockdrawer();
			soffset += blocksize;
			if ( soffset >= smax )
			{
				R_SetupTextureIndex( u + 1 );
				soffset = 0;
			}
			pcolumndest += horzblockstep;
		}
	}
}

void R_SetupTextureIndex( int u )
{
	int v;
	texture_t *tm, *tm2;
	int relative;
	int count;
	int tu, tv;

	tm = r_drawsurf.texture;
	if ( tm->name[0] == '-' && tm->anim_total )
	{
		tu = r_drawsurf.surf->texturemins[0] + (tm->width << 16);
		tu = (tu + u * 16) / tm->width;
		for ( v = 0; v < r_numvblocks; v++ )
		{
			tv = r_drawsurf.surf->texturemins[1] + (tm->height << 16);
			tv = (tv + v * 16) / tm->height;
			relative = rtable[tu % 20][tv % 20] % tm->anim_total;
			tm2 = tm;
			count = 0;
			while ( tm2->anim_min > relative || tm2->anim_max <= relative )
			{
				tm2 = tm2->anim_next;
				if ( !tm2 )
					Sys_Error( "R_TextureAnimation: broken cycle" );
				if ( ++count > 100 )
					Sys_Error( "R_TextureAnimation: infinite cycle" );
			}
			r_basetexture[v] = tm2;
		}
	}
	else if ( r_basetexture[0] != tm )
	{
		for ( v = 0; v < 18; v++ )
			r_basetexture[v] = tm;
	}
}

void R_InvalidateSurface( msurface_t *surface )
{
	surfcache_t *cache;
	int i;

	for ( i = 0; i < 4; i++ )
	{
		cache = surface->cachespots[i];
		if ( cache )
			cache->texture = NULL;
	}
}

#define PACK_LIGHT(c) ((((c).r & 0xffffLL) << 32) | (((c).g & 0xffffLL) << 16) | ((c).b & 0xffffLL))

void R_DrawSurfaceBlock16( void )
{
	byte *psource;
	unsigned short *ppalette;
	unsigned short *prowdest;
	unsigned short *prowloop;
	double clight, clightdelta, corners[2][2], cornerdeltas[2];
	int i, j, v;

	prowdest = (unsigned short *)prowdestbase;
	_FPU_GETCW( fpu_cw );
	_FPU_SETCW( my_cw );
	corners[0][0] = PACK_LIGHT( r_lightptr[0] );
	corners[0][1] = PACK_LIGHT( r_lightptr[1] );
	for ( v = 0; v < r_numvblocks; v++ )
	{
		r_lightptr += r_lightwidth;
		corners[1][0] = PACK_LIGHT( r_lightptr[0] );
		corners[1][1] = PACK_LIGHT( r_lightptr[1] );
		cornerdeltas[0] = (long long)(corners[1][0] - corners[0][0]) >> blockdivshift;
		cornerdeltas[1] = (long long)(corners[1][1] - corners[0][1]) >> blockdivshift;
		psource = (byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->offsets[r_drawsurf.surfmip] + r_offset;
		ppalette = (unsigned short *)((byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->paloffset);

		for ( i = 0; i < blocksize; i++,
			corners[0][0] += cornerdeltas[0],
			corners[0][1] += cornerdeltas[1] )
		{
			prowloop = prowdest;
			clight = corners[0][0];
			clightdelta = (long long)(corners[0][1] - corners[0][0]) >> blockdivshift;
			for ( j = 0; j < blocksize; j++, clight += clightdelta )
			{
				unsigned short *pColor = ppalette + (psource[j] << 2);
				uint32 r = r_lut[pColor[2] + (((long long)clight >> 32) & 0xff00)];
				uint32 g = r_lut[pColor[1] + (((long long)clight >> 16) & 0xff00)];
				uint32 b = r_lut[pColor[0] + ((long long)clight & 0xff00)];
				if ( is15bit )
				{
					r = (r << 7) & 0x7c00;
					g = (g << 2) & 0x03e0;
					b >>= 3;
				}
				else
				{
					r = (r << 8) & 0xf800;
					g = (g << 3) & 0x07e0;
					b >>= 3;
				}
				*prowloop++ = r | g | b;
			}
			psource += sourcetstep;
			prowdest += surfrowbytes / 2;
		}
		corners[0][0] = corners[1][0];
		corners[0][1] = corners[1][1];
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
	_FPU_SETCW( fpu_cw );
}

#undef PACK_LIGHT

void R_DrawSurfaceBlock16Holes( void )
{
	colorVec clightleft, clightright, clightleftstep, clightrightstep;
	colorVec clight, clightstep;
	int v, i, j;
	byte pix, *psource;
	unsigned short *prowdest, *ppalette, *pColor;
	uint32 r, g, b;
	int fFullBright;

	prowdest = (unsigned short *)prowdestbase;
	for ( v = 0; v < r_numvblocks; v++ )
	{
		clightleft.r = r_lightptr[0].r;
		clightleft.g = r_lightptr[0].g;
		clightleft.b = r_lightptr[0].b;
		clightright.r = r_lightptr[1].r;
		clightright.g = r_lightptr[1].g;
		clightright.b = r_lightptr[1].b;
		r_lightptr += r_lightwidth;
		clightleftstep.r = (r_lightptr[0].r - clightleft.r) >> blockdivshift;
		clightleftstep.g = (r_lightptr[0].g - clightleft.g) >> blockdivshift;
		clightleftstep.b = (r_lightptr[0].b - clightleft.b) >> blockdivshift;
		clightrightstep.r = (r_lightptr[1].r - clightright.r) >> blockdivshift;
		clightrightstep.g = (r_lightptr[1].g - clightright.g) >> blockdivshift;
		clightrightstep.b = (r_lightptr[1].b - clightright.b) >> blockdivshift;
		psource = (byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->offsets[r_drawsurf.surfmip] + r_offset;
		ppalette = (unsigned short *)((byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->paloffset);

		for ( i = 0; i < blocksize; i++ )
		{
			clight.r = clightleft.r;
			clight.g = clightleft.g;
			clight.b = clightleft.b;
			clightstep.r = (clightright.r - clightleft.r) >> blockdivshift;
			clightstep.g = (clightright.g - clightleft.g) >> blockdivshift;
			clightstep.b = (clightright.b - clightleft.b) >> blockdivshift;
			for ( j = 0; j < blocksize; j++ )
			{
				pix = psource[j];
				if ( pix == 255 )
					prowdest[j] = 0x001f;
				else
				{
					pColor = ppalette + (pix << 2);
					r = r_lut[pColor[2] + (clight.r & 0xff00)];
					g = r_lut[pColor[1] + (clight.g & 0xff00)];
					b = r_lut[pColor[0] + (clight.b & 0xff00)];
					if ( is15bit )
						prowdest[j] = ((short)(r << 7) & 0x7c00) | ((short)(g << 2) & 0x03e0) | (b >> 3);
					else
						prowdest[j] = ((short)(r << 8) & 0xf800) | ((short)(g << 3) & 0x07e0) | (b >> 3);
				}
				clight.r += clightstep.r;
				clight.g += clightstep.g;
				clight.b += clightstep.b;
			}
			clightleft.r += clightleftstep.r;
			clightleft.g += clightleftstep.g;
			clightleft.b += clightleftstep.b;
			clightright.r += clightrightstep.r;
			clightright.g += clightrightstep.g;
			clightright.b += clightrightstep.b;
			psource += sourcetstep;
			prowdest += surfrowbytes / 2;
		}
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
}

void R_DrawSurfaceBlock16Fullbright1( void )
{
	int v, i, j;
	byte pix, *psource;
	unsigned short *prowdest, *ppalette, *pColor;
	uint32 r, g, b;

	prowdest = (unsigned short *)prowdestbase;
	for ( v = 0; v < r_numvblocks; v++ )
	{
		psource = (byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->offsets[r_drawsurf.surfmip] + r_offset;
		ppalette = (unsigned short *)((byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->paloffset);

		for ( i = 0; i < blocksize; i++ )
		{
			for ( j = 0; j < blocksize; j++ )
			{
				pix = psource[j];
				pColor = ppalette + (pix << 2);
				r = pColor[2];
				g = pColor[1];
				b = pColor[0];
				if ( is15bit )
					prowdest[j] = ((r << 7) & 0x7c00) | ((g << 2) & 0x03e0) | (b >> 3);
				else
					prowdest[j] = ((r << 8) & 0xf800) | ((g << 3) & 0x07e0) | (b >> 3);
			}
			psource += sourcetstep;
			prowdest += surfrowbytes / 2;
		}
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
}

void R_DrawSurfaceBlock16Filtered( void )
{
	int v, i, j;
	byte pix, *psource;
	unsigned short *prowdest, *ppalette, *pColor;
	unsigned long r, g, b;

	prowdest = (unsigned short *)prowdestbase;
	for ( v = 0; v < r_numvblocks; v++ )
	{
		psource = (byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->offsets[r_drawsurf.surfmip] + r_offset;
		ppalette = (unsigned short *)((byte *)r_basetexture[v + r_deltav] + r_basetexture[v + r_deltav]->paloffset);

		for ( i = 0; i < blocksize; i++ )
		{
			for ( j = 0; j < blocksize; j++ )
			{
				pix = psource[j];
				pColor = ppalette + (pix << 2);
				r = pColor[2] * filterColorRed * filterBrightness;
				g = pColor[1] * filterColorGreen * filterBrightness;
				b = pColor[0] * filterColorBlue * filterBrightness;
				if ( is15bit )
					prowdest[j] = ((r << 7) & 0x7c00) | ((g << 2) & 0x03e0) | (b >> 3);
				else
					prowdest[j] = ((r << 8) & 0xf800) | ((g << 3) & 0x07e0) | (b >> 3);
			}
			psource += sourcetstep;
			prowdest += surfrowbytes / 2;
		}
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
}

void R_DrawSurfaceBlock16Fullbright2( void )
{
	colorVec clightleft, clightright, clightleftstep, clightrightstep;
	colorVec clight, clightstep;
	int v, i, j;
	unsigned short *prowdest;
	uint32 r, g, b;

	prowdest = (unsigned short *)prowdestbase;
	for ( v = 0; v < r_numvblocks; v++ )
	{
		clightleft.r = r_lightptr[0].r;
		clightleft.g = r_lightptr[0].g;
		clightleft.b = r_lightptr[0].b;
		clightright.r = r_lightptr[1].r;
		clightright.g = r_lightptr[1].g;
		clightright.b = r_lightptr[1].b;
		r_lightptr += r_lightwidth;
		clightleftstep.r = (r_lightptr[0].r - clightleft.r) >> blockdivshift;
		clightleftstep.g = (r_lightptr[0].g - clightleft.g) >> blockdivshift;
		clightleftstep.b = (r_lightptr[0].b - clightleft.b) >> blockdivshift;
		clightrightstep.r = (r_lightptr[1].r - clightright.r) >> blockdivshift;
		clightrightstep.g = (r_lightptr[1].g - clightright.g) >> blockdivshift;
		clightrightstep.b = (r_lightptr[1].b - clightright.b) >> blockdivshift;

		for ( i = 0; i < blocksize; i++ )
		{
			clight.r = clightleft.r;
			clight.g = clightleft.g;
			clight.b = clightleft.b;
			clightstep.r = (clightright.r - clightleft.r) >> blockdivshift;
			clightstep.g = (clightright.g - clightleft.g) >> blockdivshift;
			clightstep.b = (clightright.b - clightleft.b) >> blockdivshift;
			for ( j = 0; j < blocksize; j++ )
			{
				if ( is15bit )
				{
					prowdest[j] = ((clight.r >> 1) & 0x7c00) | ((clight.g >> 6) & 0x03e0) | ((clight.b >> 11) & 0x001f);
				}
				else
				{
					prowdest[j] = (clight.r & 0xf800) | ((clight.g >> 5) & 0x07e0) | ((clight.b >> 11) & 0x001f);
				}
				clight.r += clightstep.r;
				clight.g += clightstep.g;
				clight.b += clightstep.b;
			}
			clightleft.r += clightleftstep.r;
			clightleft.g += clightleftstep.g;
			clightleft.b += clightleftstep.b;
			clightright.r += clightrightstep.r;
			clightright.g += clightrightstep.g;
			clightright.b += clightrightstep.b;
			prowdest += surfrowbytes / 2;
		}
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
}

void R_DrawSurfaceBlock16Fullbright3( void )
{
	colorVec clightleft, clightright, clightleftstep, clightrightstep;
	colorVec clight, clightstep;
	int v, i, j;
	unsigned short *prowdest;
	uint32 r, g, b;

	prowdest = (unsigned short *)prowdestbase;
	for ( v = 0; v < r_numvblocks; v++ )
	{
		clightleft.r = r_lightptr[0].r;
		clightleft.g = r_lightptr[0].g;
		clightleft.b = r_lightptr[0].b;
		clightright.r = r_lightptr[1].r;
		clightright.g = r_lightptr[1].g;
		clightright.b = r_lightptr[1].b;
		r_lightptr += r_lightwidth;
		clightleftstep.r = (r_lightptr[0].r - clightleft.r) >> blockdivshift;
		clightleftstep.g = (r_lightptr[0].g - clightleft.g) >> blockdivshift;
		clightleftstep.b = (r_lightptr[0].b - clightleft.b) >> blockdivshift;
		clightrightstep.r = (r_lightptr[1].r - clightright.r) >> blockdivshift;
		clightrightstep.g = (r_lightptr[1].g - clightright.g) >> blockdivshift;
		clightrightstep.b = (r_lightptr[1].b - clightright.b) >> blockdivshift;

		for ( i = 0; i < blocksize; i++ )
		{
			clight.r = clightleft.r;
			clight.g = clightleft.g;
			clight.b = clightleft.b;
			clightstep.r = (clightright.r - clightleft.r) >> blockdivshift;
			clightstep.g = (clightright.g - clightleft.g) >> blockdivshift;
			clightstep.b = (clightright.b - clightleft.b) >> blockdivshift;
			for ( j = 0; j < blocksize; j++ )
			{
				if ( is15bit )
				{
					prowdest[j] = ((clight.r >> 1) & 0x7c00) | ((clight.g >> 6) & 0x03e0) | ((clight.b >> 11) & 0x001f);
					if ( !j || !i )
					{
						r = prowdest[j] & 0x7c00;
						g = prowdest[j] & 0x03e0;
						b = prowdest[j] & 0x001f;
						r += ((int)((0 - (int)r) * 255) >> r_drawsurf.surfmip) >> 8;
						g += ((int)((0 - (int)g) * 255) >> r_drawsurf.surfmip) >> 8;
						prowdest[j] = (r & 0x7c00) | (g & 0x03e0) |
							b;
					}
				}
				else
				{
					prowdest[j] = (clight.r & 0xf800) | ((clight.g >> 5) & 0x07e0) | ((clight.b >> 11) & 0x001f);
					if ( !j || !i )
					{
						r = prowdest[j] & 0xf800;
						g = prowdest[j] & 0x07e0;
						b = prowdest[j] & 0x001f;
						r += ((int)((0 - (int)r) * 255) >> r_drawsurf.surfmip) >> 8;
						g += ((int)((0 - (int)g) * 255) >> r_drawsurf.surfmip) >> 8;
						prowdest[j] = (r & 0xf800) | (g & 0x07e0) |
							b;
					}
				}
				clight.r += clightstep.r;
				clight.g += clightstep.g;
				clight.b += clightstep.b;
			}
			clightleft.r += clightleftstep.r;
			clightleft.g += clightleftstep.g;
			clightleft.b += clightleftstep.b;
			clightright.r += clightrightstep.r;
			clightright.g += clightrightstep.g;
			clightright.b += clightrightstep.b;
			prowdest += surfrowbytes / 2;
		}
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
}

void R_DrawSurfaceBlock16Fullbright4( void )
{
	colorVec clightleft, clightright, clightleftstep, clightrightstep;
	colorVec clight, clightstep;
	int v, i, j;
	unsigned short *prowdest;
	uint32 r, g, b;

	prowdest = (unsigned short *)prowdestbase;
	for ( v = 0; v < r_numvblocks; v++ )
	{
		clightleft.r = r_lightptr[0].r;
		clightleft.g = r_lightptr[0].g;
		clightleft.b = r_lightptr[0].b;
		clightright.r = r_lightptr[1].r;
		clightright.g = r_lightptr[1].g;
		clightright.b = r_lightptr[1].b;
		r_lightptr += r_lightwidth;
		clightleftstep.r = (r_lightptr[0].r - clightleft.r) >> blockdivshift;
		clightleftstep.g = (r_lightptr[0].g - clightleft.g) >> blockdivshift;
		clightleftstep.b = (r_lightptr[0].b - clightleft.b) >> blockdivshift;
		clightrightstep.r = (r_lightptr[1].r - clightright.r) >> blockdivshift;
		clightrightstep.g = (r_lightptr[1].g - clightright.g) >> blockdivshift;
		clightrightstep.b = (r_lightptr[1].b - clightright.b) >> blockdivshift;

		for ( i = 0; i < blocksize; i++ )
		{
			clight.r = clightleft.r;
			clight.g = clightleft.g;
			clight.b = clightleft.b;
			clightstep.r = (clightright.r - clightleft.r) >> blockdivshift;
			clightstep.g = (clightright.g - clightleft.g) >> blockdivshift;
			clightstep.b = (clightright.b - clightleft.b) >> blockdivshift;
			for ( j = 0; j < blocksize; j++ )
			{
				r = r_lut[255 + (clight.r & 0xff00)];
				g = r_lut[255 + (clight.g & 0xff00)];
				b = r_lut[255 + (clight.b & 0xff00)];
				if ( is15bit )
				{
					prowdest[j] = ((short)(r << 7) & 0x7c00) | ((short)(g << 2) & 0x03e0) | (b >> 3);
					if ( !j || !i )
					{
						r = prowdest[j] & 0x7c00;
						g = prowdest[j] & 0x03e0;
						b = prowdest[j] & 0x001f;
						r += ((int)((0 - (int)r) * 255) >> r_drawsurf.surfmip) >> 8;
						g += ((int)((0 - (int)g) * 255) >> r_drawsurf.surfmip) >> 8;
						prowdest[j] = (r & 0x7c00) | (g & 0x03e0) |
							b;
					}
				}
				else
				{
					prowdest[j] = ((short)(r << 8) & 0xf800) | ((short)(g << 3) & 0x07e0) | (b >> 3);
					if ( !j || !i )
					{
						r = prowdest[j] & 0xf800;
						g = prowdest[j] & 0x07e0;
						b = prowdest[j] & 0x001f;
						r += ((int)((0 - (int)r) * 255) >> r_drawsurf.surfmip) >> 8;
						g += ((int)((0 - (int)g) * 255) >> r_drawsurf.surfmip) >> 8;
						prowdest[j] = (r & 0xf800) | (g & 0x07e0) |
							b;
					}
				}
				clight.r += clightstep.r;
				clight.g += clightstep.g;
				clight.b += clightstep.b;
			}
			clightleft.r += clightleftstep.r;
			clightleft.g += clightleftstep.g;
			clightleft.b += clightleftstep.b;
			clightright.r += clightrightstep.r;
			clightright.g += clightrightstep.g;
			clightright.b += clightrightstep.b;
			prowdest += surfrowbytes / 2;
		}
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
}

void R_DrawSurfaceBlock16Fullbright5( void )
{
	colorVec clightleft, clightright, clightleftstep, clightrightstep;
	colorVec clight, clightstep;
	colorVec mipcolors[4] = { { 255, 0, 0 }, { 255, 255, 0 }, { 0, 255, 0 }, { 0, 255, 255 } };
	int v, i, j;
	unsigned short *prowdest;
	uint32 r, g, b;

	prowdest = (unsigned short *)prowdestbase;
	for ( v = 0; v < r_numvblocks; v++ )
	{
		clightleft.r = r_lightptr[0].r;
		clightleft.g = r_lightptr[0].g;
		clightleft.b = r_lightptr[0].b;
		clightright.r = r_lightptr[1].r;
		clightright.g = r_lightptr[1].g;
		clightright.b = r_lightptr[1].b;
		r_lightptr += r_lightwidth;
		clightleftstep.r = (r_lightptr[0].r - clightleft.r) >> blockdivshift;
		clightleftstep.g = (r_lightptr[0].g - clightleft.g) >> blockdivshift;
		clightleftstep.b = (r_lightptr[0].b - clightleft.b) >> blockdivshift;
		clightrightstep.r = (r_lightptr[1].r - clightright.r) >> blockdivshift;
		clightrightstep.g = (r_lightptr[1].g - clightright.g) >> blockdivshift;
		clightrightstep.b = (r_lightptr[1].b - clightright.b) >> blockdivshift;

		for ( i = 0; i < blocksize; i++ )
		{
			clight.r = clightleft.r;
			clight.g = clightleft.g;
			clight.b = clightleft.b;
			clightstep.r = (clightright.r - clightleft.r) >> blockdivshift;
			clightstep.g = (clightright.g - clightleft.g) >> blockdivshift;
			clightstep.b = (clightright.b - clightleft.b) >> blockdivshift;
			for ( j = 0; j < blocksize; j++ )
			{
				r = r_lut[mipcolors[r_drawsurf.surfmip].r + (clight.r & 0xff00)];
				g = r_lut[mipcolors[r_drawsurf.surfmip].g + (clight.g & 0xff00)];
				b = r_lut[mipcolors[r_drawsurf.surfmip].b + (clight.b & 0xff00)];
				if ( is15bit )
				{
					prowdest[j] = ((short)(r << 7) & 0x7c00) | ((short)(g << 2) & 0x03e0) | (b >> 3);
					if ( !j || !i )
					{
						r = prowdest[j] & 0x7c00;
						g = prowdest[j] & 0x03e0;
						b = prowdest[j];
						r += ((int)((0 - (int)r) * 255) >> r_drawsurf.surfmip) >> 8;
						g += ((int)((0 - (int)g) * 255) >> r_drawsurf.surfmip) >> 8;
						b += ((int)((31 - (int)(b & 0x001f)) * 255) >> r_drawsurf.surfmip) >> 8;
						prowdest[j] = (r & 0x7c00) | (g & 0x03e0) | (b & 0x001f);
					}
				}
				else
				{
					prowdest[j] = ((short)(r << 8) & 0xf800) | ((short)(g << 3) & 0x07e0) | (b >> 3);
					if ( !j || !i )
					{
						r = prowdest[j] & 0xf800;
						g = prowdest[j] & 0x07e0;
						b = prowdest[j];
						r += ((int)((0 - (int)r) * 255) >> r_drawsurf.surfmip) >> 8;
						g += ((int)((0 - (int)g) * 255) >> r_drawsurf.surfmip) >> 8;
						b += ((int)((31 - (int)(b & 0x001f)) * 255) >> r_drawsurf.surfmip) >> 8;
						prowdest[j] = (r & 0xf800) | (g & 0x07e0) | (b & 0x001f);
					}
				}
				clight.r += clightstep.r;
				clight.g += clightstep.g;
				clight.b += clightstep.b;
			}
			clightleft.r += clightleftstep.r;
			clightleft.g += clightleftstep.g;
			clightleft.b += clightleftstep.b;
			clightright.r += clightrightstep.r;
			clightright.g += clightrightstep.g;
			clightright.b += clightrightstep.b;
			prowdest += surfrowbytes / 2;
		}
		r_offset += sourcevstep;
		if ( r_offset >= r_stepback )
			r_offset -= r_stepback;
	}
}

void R_DrawInitLut( void )
{
	int i, j, k;

	if ( r_lut[65535] )
		return;
	for ( i = 0; i < 256; i++ )
	{
		for ( j = 0; j < 256; j++ )
		{
			k = min( i * j / 192, 255 );
			r_lut[(j * 256) + i] = k;
			if ( is15bit )
			{
				red_64klut[(j * 256) + i] = (k << 7) & 0x7c00;
				green_64klut[(j * 256) + i] = (k << 2) & 0x3e0;
				blue_64klut[(j * 256) + i] = k >> 3;
			}
			else
			{
				red_64klut[(j * 256) + i] = (k << 8) & 0xf800;
				green_64klut[(j * 256) + i] = (k << 3) & 0x7e0;
				blue_64klut[(j * 256) + i] = k >> 3;
			}
		}
	}
}

void R_DecalInit( void )
{
	Q_memset( gDecalPool, 0, sizeof( gDecalPool ) );
	gDecalCount = 0;
}

void R_DecalUnlink( decal_t *pdecal )
{
	decal_t *tmp;
	if ( pdecal->psurface )
	{
		tmp = pdecal->psurface->pdecals;
		if ( tmp == pdecal )
			pdecal->psurface->pdecals = pdecal->pnext;
		else
		{
			if ( !tmp )
				Sys_Error( "Bad decal list" );
			while ( tmp->pnext )
			{
				if ( tmp->pnext == pdecal )
				{
					tmp->pnext = pdecal->pnext;
					break;
				}
				tmp = tmp->pnext;
			}
		}
	}
	if ( pdecal->psurface )
		R_InvalidateSurface( pdecal->psurface );
	pdecal->psurface = NULL;
}

decal_t *R_DecalAlloc( decal_t *pdecal )
{
	int limit;
	limit = MAX_DECAL_POOL;
	if ( r_decals.value < MAX_DECAL_POOL && !(gDecalFlags & FDECAL_MANAGED) )
		limit = (int)r_decals.value;
	if ( !limit )
		return NULL;
	if ( !pdecal )
	{
		int count = 0;
		do
		{
			gDecalCount++;
			if ( gDecalCount >= limit )
				gDecalCount = 0;
			pdecal = gDecalPool + gDecalCount;
			count++;
		} while ( (pdecal->flags & (FDECAL_PERMANENT | FDECAL_MANAGED)) && count < limit );
	}
	R_DecalUnlink( pdecal );
	return pdecal;
}

void R_DecalRemoveAll( int textureIndex )
{
	int i;
	decal_t *pDecal;
	for ( i = 0; i < MAX_DECAL_POOL; i++ )
	{
		if ( gDecalPool[i].texture == textureIndex )
		{
			pDecal = gDecalPool + i;
			R_DecalUnlink( pDecal );
			Q_memset( pDecal, 0, sizeof( *pDecal ) );
		}
	}
}

void R_DecalRemoveNonPermanent( int textureIndex )
{
	int i;
	decal_t *pDecal;
	for ( i = 0; i < MAX_DECAL_POOL; i++ )
	{
		if ( gDecalPool[i].texture != textureIndex )
			continue;
		pDecal = gDecalPool + i;
		if ( pDecal && (pDecal->flags & FDECAL_PERMANENT) )
			continue;
		R_DecalUnlink( pDecal );
		Q_memset( pDecal, 0, sizeof( *pDecal ) );
	}
}

void R_DecalRemoveWithFlag( int flags )
{
	int i;
	decal_t *pDecal;
	for ( i = 0; i < MAX_DECAL_POOL; i++ )
	{
		pDecal = &gDecalPool[i];
		if ( pDecal->flags & flags )
		{
			R_DecalUnlink( pDecal );
			Q_memset( pDecal, 0, sizeof( *pDecal ) );
		}
	}
}

static void R_DecalRect( decal_t *decals, vrect_t *decalrect, int surfmip )
{
	int x, y, w, h;
	texture_t *texture;

	w = (r_drawsurf.surf->extents[0] >> surfmip) - 1;
	h = (r_drawsurf.surf->extents[1] >> surfmip) - 1;
	decalrect->x = w;
	decalrect->y = h;
	decalrect->width = 0;
	decalrect->height = 0;

	for ( ; decals; decals = decals->pnext )
	{
		texture = Draw_DecalTexture( decals->texture );
		x = decals->dx >> surfmip;
		y = decals->dy >> surfmip;
		if ( x < decalrect->x )
			decalrect->x = x;
		if ( y < decalrect->y )
			decalrect->y = y;
		x += (texture->width >> surfmip) << decals->scale;
		y += (texture->height >> surfmip) << decals->scale;
		if ( x > decalrect->width )
			decalrect->width = x;
		if ( y > decalrect->height )
			decalrect->height = y;
	}

	if ( decalrect->x < 0 )
		decalrect->x = 0;
	if ( decalrect->y < 0 )
		decalrect->y = 0;
	if ( decalrect->width > w )
		decalrect->width = w;
	if ( decalrect->height > h )
		decalrect->height = h;
}

void R_DecalNode( mnode_t *node )
{
	mplane_t *splitplane;
	float dist;

	if ( !node || node->contents < 0 )
		return;
	splitplane = node->plane;
	dist = DotProduct( gDecalPos, splitplane->normal ) - splitplane->dist;
	if ( dist > gDecalSize )
	{
		R_DecalNode( node->children[0] );
		return;
	}
	if ( dist < -gDecalSize )
	{
		R_DecalNode( node->children[1] );
		return;
	}

	if ( dist < 4 && dist > -4 )
	{
		int w, h, scale;
		float s, t, size;
		msurface_t *surf;
		int i;
		mtexinfo_t *tex;
		vec3_t cross, normal;
		float face;

		surf = gDecalModel->surfaces + node->firstsurface;
		for ( i = 0; i < node->numsurfaces; ++i, ++surf )
		{
			if ( surf->flags & (SURF_DRAWTURB | SURF_DRAWTILED) )
				continue;
			tex = surf->texinfo;
			size = Length( tex->vecs[0] );
			if ( size < 0 )
				size = -size;
			else if ( !size )
				continue;
			s = DotProduct( gDecalPos, tex->vecs[0] ) + tex->vecs[0][3] - surf->texturemins[0];
			t = DotProduct( gDecalPos, tex->vecs[1] ) + tex->vecs[1][3] - surf->texturemins[1];
			if ( size < 1 )
			{
				scale = 0;
				w = gDecalTexture->width;
				h = gDecalTexture->height;
			}
			else
			{
				scale = (int)size > 7 ? 3 : gBits[(int)size];
				if ( gDecalFlags & FDECAL_MANAGED )
					scale = 0;
				w = gDecalTexture->width << scale;
				h = gDecalTexture->height << scale;
			}
			s -= w >> 1;
			t -= h >> 1;
			if ( s <= -w || t <= -h || s > surf->extents[0] + w || t > surf->extents[1] + h )
				continue;
			if ( (gDecalFlags & FDECAL_CUSTOM) || (gDecalFlags & FDECAL_MANAGED) )
			{
				if ( surf->flags & SURF_PLANEBACK )
					VectorScale( surf->plane->normal, -1, normal );
				else
					VectorCopy( surf->plane->normal, normal );
				CrossProduct( surf->texinfo->vecs[0], normal, cross );
				face = DotProduct( cross, surf->texinfo->vecs[1] );
				if ( face < 0 )
					gDecalFlags |= FDECAL_FLIPX;
				else
					gDecalFlags &= ~FDECAL_FLIPX;
				CrossProduct( surf->texinfo->vecs[1], normal, cross );
				face = DotProduct( cross, surf->texinfo->vecs[0] );
				if ( gDecalFlags & FDECAL_FLIPX )
					face = -face;
				if ( face > 0 )
					gDecalFlags |= FDECAL_FLIPY;
				else
					gDecalFlags &= ~FDECAL_FLIPY;
			}
			if ( (gDecalFlags & FDECAL_MANAGED) && gDecalAppliedScale == -1 )
				gDecalAppliedScale = Length( tex->vecs[0] );
			R_DecalCreate( surf, gDecalIndex, scale, s, t );
		}
	}
	R_DecalNode( node->children[0] );
	R_DecalNode( node->children[1] );
}

int DecalListAdd( DECALLIST *pList, int count )
{
	int i;
	vec3_t tmp;
	DECALLIST *pdecal = &pList[count];
	for ( i = 0; i < count; i++ )
	{
		if ( pdecal->name == pList[i].name && pdecal->entityIndex == pList[i].entityIndex )
		{
			VectorSubtract( pdecal->position, pList[i].position, tmp );
			if ( Length( tmp ) < 2 )
				return count;
		}
	}
	return count + 1;
}

int DecalDepthCompare( const DECALLIST *elem1, const DECALLIST *elem2 )
{
	if ( elem1->depth > elem2->depth )
		return -1;
	if ( elem1->depth < elem2->depth )
		return 1;
	return 0;
}

int DecalListCreate( DECALLIST *pList )
{
	int total = 0, i, depth;
	for ( i = 0; i < MAX_DECAL_POOL; ++i )
	{
		if ( !gDecalPool[i].psurface || (gDecalPool[i].flags & FDECAL_CUSTOM) )
			continue;
		if ( gDecalPool[i].flags & FDECAL_MANAGED )
			continue;
		decal_t *pdecals;
		texture_t *ptexture;

		depth = 0;
		for ( pdecals = gDecalPool[i].psurface->pdecals; pdecals && pdecals != &gDecalPool[i]; pdecals = pdecals->pnext )
			depth++;
		pList[total].depth = depth;
		pList[total].flags = gDecalPool[i].flags;
		pList[total].entityIndex = R_DecalUnProject( &gDecalPool[i], pList[total].position );
		ptexture = Draw_DecalTexture( gDecalPool[i].texture );
		pList[total].name = ptexture->name;
		total = DecalListAdd( pList, total );
	}
	qsort( pList, total, sizeof( DECALLIST ), (int (*)(const void *, const void *))DecalDepthCompare );
	return total;
}

static int R_DecalUnProject( decal_t *pdecal, vec_t *position )
{
	float s, t, r, scale, inverseScale;
	mtexinfo_t *pTexinfo;
	texture_t *ptexture;
	int w, h, shift;
	int entityIndex;

	if ( !pdecal || !pdecal->psurface )
		return -1;
	s = pdecal->dx;
	t = pdecal->dy;
	pTexinfo = pdecal->psurface->texinfo;
	scale = fabs( Length( pTexinfo->vecs[0] ) );
	if ( scale )
	{
		inverseScale = 1.0 / scale;
		inverseScale *= inverseScale;
	}
	else
		inverseScale = 0;
	ptexture = Draw_DecalTexture( pdecal->texture );
	if ( scale < 1 )
	{
		w = ptexture->width;
		h = ptexture->height;
	}
	else
	{
		shift = (int)scale > 7 ? 3 : gBits[(int)scale];
		w = ptexture->width << shift;
		h = ptexture->height << shift;
	}
	s = s + (w >> 1) + pdecal->psurface->texturemins[0] - pTexinfo->vecs[0][3];
	t = t + (h >> 1) + pdecal->psurface->texturemins[1] - pTexinfo->vecs[1][3];
	VectorScale( pTexinfo->vecs[0], s * inverseScale, position );
	VectorMA( position, t * inverseScale, pTexinfo->vecs[1], position );
	r = pdecal->psurface->plane->dist;
	if ( pdecal->psurface->flags & SURF_PLANEBACK )
		r += 2;
	else
		r -= 2;
	VectorMA( position, r, pdecal->psurface->plane->normal, position );

	entityIndex = pdecal->entityIndex;
	if ( entityIndex )
	{
		hull_t *phull;
		vec3_t temp;
		edict_t *pEdict;
		model_t *pModel;

		pEdict = &sv.edicts[entityIndex];
		pModel = NULL;
		if ( pEdict->v.modelindex )
			pModel = sv.models[pEdict->v.modelindex];
		if ( !pModel || pModel->type != mod_brush )
			return 0;

		phull = &pModel->hulls[0];
		if ( pEdict->v.angles[0] || pEdict->v.angles[1] || pEdict->v.angles[2] )
		{
			vec3_t forward, right, up;

			AngleVectorsTranspose( pEdict->v.angles, forward, right, up );
			VectorCopy( position, temp );
			position[0] = DotProduct( temp, forward );
			position[1] = DotProduct( temp, right );
			position[2] = DotProduct( temp, up );
		}
		if ( pModel->firstmodelsurface )
		{
			VectorAdd( position, phull->clip_mins, position );
			VectorAdd( position, pEdict->v.origin, position );
		}
	}
	return entityIndex;
}

void R_DecalShoot_( texture_t *ptexture, int index, int entity, int modelIndex, vec_t *position, int flags )
{
	mnode_t *pnodes;
	cl_entity_t *pent;

	if ( g_bUsingInGameAdvertisements && ptexture && !Q_stricmp( ptexture->name, "}lambda06" ) )
		flags |= FDECAL_CUSTOM;
	pent = &cl_entities[entity];
	VectorCopy( position, gDecalPos );
	if ( pent )
	{
		gDecalModel = pent->model;
		if ( !gDecalModel && modelIndex )
			gDecalModel = CL_GetModelByIndex( modelIndex );
		if ( !gDecalModel && sv.active )
			gDecalModel = sv.models[sv.edicts[entity].v.modelindex];
	}
	else
		gDecalModel = NULL;
	if ( !pent || !gDecalModel || gDecalModel->type != mod_brush || !ptexture )
	{
		Con_DPrintf( "Decals must hit mod_brush!\n" );
		return;
	}
	pnodes = gDecalModel->nodes;
	if ( entity )
	{
		hull_t *phull;
		vec3_t temp;

		if ( gDecalModel->firstmodelsurface )
		{
			phull = &gDecalModel->hulls[0];
			VectorSubtract( position, phull->clip_mins, gDecalPos );
			VectorSubtract( gDecalPos, pent->origin, gDecalPos );
			pnodes += phull->firstclipnode;
		}
		if ( pent->angles[0] || pent->angles[1] || pent->angles[2] )
		{
			vec3_t forward, right, up;
			AngleVectors( pent->angles, forward, right, up );
			VectorCopy( gDecalPos, temp );
			gDecalPos[0] = DotProduct( temp, forward );
			gDecalPos[1] = -DotProduct( temp, right );
			gDecalPos[2] = DotProduct( temp, up );
		}
	}
	gDecalEntity = entity;
	gDecalTexture = ptexture;
	gDecalIndex = index;
	gDecalFlags = flags;
	gDecalSize = ptexture->width >> 1;
	gDecalAppliedScale = -1;
	if ( gDecalSize < (int)(ptexture->height >> 1) )
		gDecalSize = ptexture->height >> 1;
	R_DecalNode( pnodes );
}

void R_FireCustomDecal( int textureIndex, int entity, int modelIndex, vec_t *position, int flags, float scale, float scaletime )
{
}

void R_DecalShoot( int textureIndex, int entity, int modelIndex, vec_t *position, int flags )
{
	texture_t *ptexture = Draw_DecalTexture( textureIndex );
	R_DecalShoot_( ptexture, textureIndex, entity, modelIndex, position, flags );
}

void R_CustomDecalShoot( texture_t *ptexture, int playernum, int entity, int modelIndex, vec_t *position, int flags )
{
	int plindex = -1 - playernum;
	R_DecalShoot_( ptexture, plindex, entity, modelIndex, position, flags );
}

decal_t *R_DecalIntersect( decal_t *plist, int *pcount, int x, int y )
{
	decal_t *plast;
	int dist, lastDist, dx, dy, maxWidth;
	texture_t *ptexture;
	qboolean bPermanent;

	*pcount = 0;
	plast = NULL;
	lastDist = 0xffff;
	maxWidth = (gDecalTexture->width * 3) >> 1;
	for ( ; plist; plist = plist->pnext )
	{
		ptexture = Draw_DecalTexture( plist->texture );
		bPermanent = (plist->flags & (FDECAL_PERMANENT | FDECAL_MANAGED)) != 0;
		if ( bPermanent || (int)ptexture->width > maxWidth )
			continue;
		dx = x - (plist->dx + (ptexture->width >> 1));
		if ( dx < 0 )
			dx = -dx;
		dy = y - (plist->dy + (ptexture->height >> 1));
		if ( dy < 0 )
			dy = -dy;
		if ( dx < dy )
			dist = dy + (dx >> 1);
		else
			dist = dx + (dy >> 1);
		if ( dist <= 5 )
		{
			(*pcount)++;
			if ( !plast || dist <= lastDist )
			{
				plast = plist;
				lastDist = dist;
			}
		}
	}
	return plast;
}

// The caller starts an empty list itself.
void R_InsertCustomDecal( decal_t *pdecal, msurface_t *surface )
{
	decal_t *p = surface->pdecals, *prev = NULL;

	while ( p )
	{
		if ( p->flags & FDECAL_MANAGED )
		{
			pdecal->pnext = p;
			if ( prev )
				break;
			surface->pdecals = pdecal;
			return;
		}
		prev = p;
		p = p->pnext;
	}
	prev->pnext = pdecal;
}

void R_DecalCreate( msurface_t *psurface, int textureIndex, int scale, int x, int y )
{
	decal_t *pdecal, *pold;
	int count;

	if ( r_drawflat.value == 2 )
		Con_Printf( "Leaf: %d\n", LeafId( psurface ) );
	pold = R_DecalIntersect( psurface->pdecals, &count, x + (gDecalTexture->width >> 1), y + (gDecalTexture->height >> 1) );
	if ( count <= 5 )
		pold = NULL;
	pdecal = R_DecalAlloc( pold );

	// This path assumes the configured decal pool is nonempty.
	pdecal->flags = gDecalFlags;
	pdecal->dx = x;
	pdecal->dy = y;
	pdecal->texture = textureIndex;
	pdecal->pnext = NULL;
	pold = psurface->pdecals;
	if ( !pold )
		psurface->pdecals = pdecal;
	else if ( !(pdecal->flags & FDECAL_CUSTOM) )
	{
		while ( pold->pnext )
			pold = pold->pnext;
		pold->pnext = pdecal;
	}
	else
		R_InsertCustomDecal( pdecal, psurface );
	pdecal->psurface = psurface;
	pdecal->scale = scale;
	pdecal->entityIndex = gDecalEntity;
	R_InvalidateSurface( psurface );
}

static void R_DecalCacheSurface( byte *psource, unsigned short *ppalette, byte *pdest )
{
	int i, j;
	byte pix;
	unsigned short *pColor;

	for ( i = 0; i < blocksize; i++ )
	{
		for ( j = 0; j < blocksize; j++ )
		{
			pix = psource[j];
			pColor = ppalette + (pix << 2);
			pdest[0] = pColor[2];
			pdest[1] = pColor[1];
			pdest[2] = pColor[0];
			pdest[3] = pix;
			pdest += 4;
		}
		psource += sourcetstep;
	}
	r_offset += sourcevstep;
	if ( r_offset >= r_stepback )
		r_offset -= r_stepback;
}

// Both decal paths read four bytes at a packed RGB entry on i386.
// Skipping transparent index 255 keeps the unaligned load within the palette.
static void R_DrawDecals( decal_t *list, byte *decalbuffer, int s, int t )
{
	// Retain the empty-list guard before the scan, even when the caller
	// already knows the list is nonempty. Scout folds it into the loop.
	if ( !list )
		return;

	while ( list )
	{
		if ( list->scale )
			R_DrawScaledDecal( list, decalbuffer, s, t );
		else
		{
			int x, y, w, h, srcMod, destMod, destPix, mip;
			int i;
			int savew;
			byte *psource, *pdest, pix;
			byte *ppalette;
			byte *pColor;
			texture_t *texture;

			mip = r_drawsurf.surfmip;
			texture = Draw_DecalTexture( list->texture );
			x = (list->dx >> r_drawsurf.surfmip) - s;
			y = (list->dy >> r_drawsurf.surfmip) - t;
			savew = w = texture->width >> mip;
			h = texture->height >> mip;
			srcMod = savew;
			destPix = 4;
			if ( x >= blocksize || y >= blocksize || x <= -w || y <= -h )
				goto next;

			psource = (byte *)texture + texture->offsets[mip];
			ppalette = (byte *)texture + texture->paloffset;
			if ( list->flags & FDECAL_FLIPX )
				psource += w - 1;

			w += x;
			h += y;
			if ( y < 0 )
			{
				psource -= y * srcMod;
				y = 0;
			}
			if ( x < 0 )
			{
				if ( list->flags & FDECAL_FLIPX )
					psource += x;
				else
					psource -= x;
				x = 0;
			}
			if ( w > blocksize )
				w = blocksize;
			if ( h > blocksize )
				h = blocksize;
			w -= x;
			h -= y;
			pdest = decalbuffer + destPix * (y * blocksize + x);
			destMod = destPix * (blocksize - w);

			if ( texture->name[0] == '{' )
			{
				if ( texture->name[1] == '^' )
				{
					while ( h-- )
					{
						for ( i = 0; i < w; i++ )
						{
							unsigned short *pEntry;
							if ( list->flags & FDECAL_FLIPX )
								pEntry = (unsigned short *)ppalette + (psource[-i] << 2);
							else
								pEntry = (unsigned short *)ppalette + (psource[i] << 2);
							pdest[0] = pEntry[2];
							pdest[1] = pEntry[1];
							pdest[2] = pEntry[0];
							pdest[3] = 0;
							pdest += destPix;
						}
						psource += srcMod;
						pdest += destMod;
					}
				}
				else
				{
					while ( h-- )
					{
						for ( i = 0; i < w; i++ )
						{
							pix = psource[i];
							if ( pix != 255 )
							{
								pColor = ppalette + pix + pix + pix;
								*(int *)pdest = *(int *)pColor;
								pdest[3] = 0;
							}
							pdest += destPix;
						}
						psource += srcMod;
						pdest += destMod;
					}
				}
			}
			else
			{
				while ( h-- )
				{
					for ( i = 0; i < w; i++ )
					{
						pix = psource[i];
						if ( pix )
						{
							pdest[0] += ((ppalette[255 * 3 + 0] - pdest[0]) * pix) >> 8;
							pdest[1] += ((ppalette[255 * 3 + 1] - pdest[1]) * pix) >> 8;
							pdest[2] += ((ppalette[255 * 3 + 2] - pdest[2]) * pix) >> 8;
							pdest[3] = 0;
						}
						pdest += destPix;
					}
					psource += srcMod;
					pdest += destMod;
				}
			}
		}
next:
		list = list->pnext;
	}
}

static void R_DrawScaledDecal( decal_t *list, byte *decalbuffer, int s, int t )
{
	int x, y, w, h, u0, du, dv, mod, scale;
	int frac;
	byte *psource, *pdest, pix;
	byte *ppalette;
	byte *pColor;
	texture_t *texture;
	int savew;

	scale = list->scale;
	frac = (1 << scale) - 1;
	texture = Draw_DecalTexture( list->texture );
	x = (list->dx >> r_drawsurf.surfmip) - s;
	y = (list->dy >> r_drawsurf.surfmip) - t;
	savew = w = (texture->width >> r_drawsurf.surfmip) << scale;
	h = (texture->height >> r_drawsurf.surfmip) << scale;
	if ( x >= blocksize || y >= blocksize || x <= -w || y <= -h )
		return;

	psource = (byte *)texture + texture->offsets[r_drawsurf.surfmip];
	if ( list->flags & FDECAL_FLIPX )
		psource += w - 1;
	ppalette = (byte *)texture + texture->paloffset;

	w += x;
	h += y;
	u0 = 0;
	dv = frac;
	if ( y < 0 )
	{
		psource += (-y >> scale) * (texture->width >> r_drawsurf.surfmip);
		dv -= -y & frac;
		y = 0;
	}
	if ( x < 0 )
	{
		if ( list->flags & FDECAL_FLIPX )
		{
			psource -= -x >> scale;
			u0 = x & frac;
		}
		else
		{
			psource += -x >> scale;
			u0 = -x & frac;
		}
		x = 0;
	}
	if ( w > blocksize )
		w = blocksize;
	if ( h > blocksize )
		h = blocksize;
	w -= x;
	h -= y;
	pdest = decalbuffer + 4 * (y * blocksize + x);
	mod = 4 * (blocksize - w);
	w += u0;
	if ( !list->scale )
		return;

	if ( texture->name[0] == '{' )
	{
		if ( texture->name[1] == '^' )
		{
			while ( h-- )
			{
				for ( du = u0; du < w; du++ )
				{
					int slot = du >> scale;
					unsigned short *pEntry;
					if ( list->flags & FDECAL_FLIPX )
						pEntry = (unsigned short *)ppalette + (psource[-slot] << 2);
					else
						pEntry = (unsigned short *)ppalette + (psource[slot] << 2);
					pdest[0] = pEntry[2];
					pdest[1] = pEntry[1];
					pdest[2] = pEntry[0];
					pdest[3] = 0;
					pdest += 4;
				}
				pdest += mod;
				if ( dv )
					dv--;
				else
				{
					psource += texture->width >> r_drawsurf.surfmip;
					dv = frac;
				}
			}
		}
		else
		{
			while ( h-- )
			{
				for ( du = u0; du < w; du++ )
				{
					pix = psource[du >> scale];
					if ( pix != 255 )
					{
						pColor = ppalette + pix + pix + pix;
						*(int *)pdest = *(int *)pColor;
						pdest[3] = 0;
					}
					pdest += 4;
				}
				pdest += mod;
				if ( dv )
					dv--;
				else
				{
					psource += texture->width >> r_drawsurf.surfmip;
					dv = frac;
				}
			}
		}
	}
	else
	{
		while ( h-- )
		{
			for ( du = u0; du < w; du++ )
			{
				pix = psource[du >> scale];
				if ( pix )
				{
					pdest[0] += ((ppalette[255 * 3 + 0] - pdest[0]) * pix) >> 8;
					pdest[1] += ((ppalette[255 * 3 + 1] - pdest[1]) * pix) >> 8;
					pdest[2] += ((ppalette[255 * 3 + 2] - pdest[2]) * pix) >> 8;
					pdest[3] = 0;
				}
				pdest += 4;
			}
			pdest += mod;
			if ( dv )
				dv--;
			else
			{
				psource += texture->width >> r_drawsurf.surfmip;
				dv = frac;
			}
		}
	}
}

// Inferred Scout settings for the two byte temporaries and the aligned
// block loops. The indexed palette byte and the RGB cursor address the
// same texel. The compiler drops the full-bright clamps on byte input.
#if defined(__GNUC__) && __GNUC__ == 5 && defined(__i386__)
HLSDK_GCC_OPTIMIZE("no-tree-ter", "align-loops=16", "align-jumps=16")
#endif
static unsigned short *R_DecalLightSurface( unsigned char *psource, unsigned short *prowdest )
{
	colorVec clightleft, clightright, clightleftstep, clightrightstep;
	colorVec clight, clightstep;
	int i, j;
	uint32 r, g, b;
	int fFullBright;

	clightleft.r = r_lightptr[0].r;
	clightleft.g = r_lightptr[0].g;
	clightleft.b = r_lightptr[0].b;
	clightright.r = r_lightptr[1].r;
	clightright.g = r_lightptr[1].g;
	clightright.b = r_lightptr[1].b;
	r_lightptr += r_lightwidth;
	clightleftstep.r = (r_lightptr[0].r - clightleft.r) >> blockdivshift;
	clightleftstep.g = (r_lightptr[0].g - clightleft.g) >> blockdivshift;
	clightleftstep.b = (r_lightptr[0].b - clightleft.b) >> blockdivshift;
	clightrightstep.r = (r_lightptr[1].r - clightright.r) >> blockdivshift;
	clightrightstep.g = (r_lightptr[1].g - clightright.g) >> blockdivshift;
	clightrightstep.b = (r_lightptr[1].b - clightright.b) >> blockdivshift;
	fFullBright = r_drawsurf.texture->name[2] == '~';

	for ( i = 0; i < blocksize; i++ )
	{
		clight = clightleft;
		clightstep.r = (clightright.r - clightleft.r) >> blockdivshift;
		clightstep.g = (clightright.g - clightleft.g) >> blockdivshift;
		clightstep.b = (clightright.b - clightleft.b) >> blockdivshift;
		byte *pRow = psource;

		for ( j = 0; j < blocksize; j++, clight.r += clightstep.r, clight.g += clightstep.g, clight.b += clightstep.b )
		{
			byte red, green;

			r = psource[0];
			g = psource[1];
			b = psource[2];
			if ( fFullBright > 0 && pRow[j * 4 + 3] >= 224 )
			{
				red = min( r, 255u );
				green = min( g, 255u );
				b = min( b, 255u );
			}
			else
			{
				red = r_lut[r + (clight.r & 0xff00)];
				green = r_lut[g + (clight.g & 0xff00)];
				b = r_lut[b + (clight.b & 0xff00)];
			}
			if ( is15bit )
			{
				r = red << 7;
				g = green << 2;
				b >>= 3;
				uint32 color = (r & 0x7c00) | (g & 0x03e0);
				prowdest[j] = color | b;
			}
			else
			{
				r = red << 8;
				g = green << 3;
				b >>= 3;
				uint32 color = (r & ~0x07ffu) | (g & 0x07e0);
				prowdest[j] = color | b;
			}
			psource = pRow + (j + 1) * 4;
		}
		clightleft.r += clightleftstep.r;
		clightleft.g += clightleftstep.g;
		clightleft.b += clightleftstep.b;
		clightright.r += clightrightstep.r;
		clightright.g += clightrightstep.g;
		clightright.b += clightrightstep.b;
		prowdest += surfrowbytes / 2;
	}
	return prowdest;
}

static unsigned short *R_DecalFullbrightSurface( unsigned char *psource, unsigned short *prowdest )
{
	int i, j;
	uint32 r, g, b;

	r_lightptr += r_lightwidth;

	for ( i = 0; i < blocksize; i++ )
	{
		for ( j = 0; j < blocksize; j++ )
		{
			r = psource[0];
			g = psource[1];
			b = psource[2];
			if ( is15bit )
				prowdest[j] = ((r << 7) & 0x7c00) | ((g << 2) & 0x03e0) | (b >> 3);
			else
				prowdest[j] = ((r << 8) & 0xf800) | ((g << 3) & 0x07e0) | (b >> 3);
			psource += 4;
		}
		prowdest += surfrowbytes / 2;
	}
	return prowdest;
}

static unsigned short *R_DecalFilteredSurface( unsigned char *psource, unsigned short *prowdest )
{
	int i, j;
	unsigned long r, g, b;

	r_lightptr += r_lightwidth;

	for ( i = 0; i < blocksize; i++ )
	{
		for ( j = 0; j < blocksize; j++ )
		{
			r = psource[0] * filterColorRed * filterBrightness;
			g = psource[1] * filterColorGreen * filterBrightness;
			b = psource[2] * filterColorBlue * filterBrightness;
			if ( is15bit )
				prowdest[j] = ((r << 7) & 0x7c00) | ((g << 2) & 0x03e0) | (b >> 3);
			else
				prowdest[j] = ((r << 8) & 0xf800) | ((g << 3) & 0x07e0) | (b >> 3);
			psource += 4;
		}
		prowdest += surfrowbytes / 2;
	}
	return prowdest;
}
