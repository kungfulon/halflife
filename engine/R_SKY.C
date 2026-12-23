#include "quakedef.h"
#include "../common/compiler.h"
#include "d_iface.h"
#include "vid.h"
#include "engine_color.h"
#include "render.h"
#include "pm_movevars.h"
#include "cvar.h"
#include "zone.h"
#include "conprint.h"
#include "sys.h"

#include <limits.h>

#define MAX_CLIP_VERTS 64
#define SKY_SIZE 256
#define SKY_DISTANCE 2048.0

byte *COM_LoadFile( char *path, int usehunk, int *pLength );
void COM_FreeFile( void *buffer );
byte *R_LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height, qboolean _32bit );
static void R_InitFakeSkyModel( void );
void GetRGB( short s, colorVec *pcv );

typedef struct _TargaHeader
{
	unsigned char id_length;
	unsigned char colormap_type;
	unsigned char image_type;
	unsigned short colormap_index;
	unsigned short colormap_length;
	unsigned char colormap_size;
	unsigned short x_origin;
	unsigned short y_origin;
	unsigned short width;
	unsigned short height;
	unsigned char pixel_size;
	unsigned char attributes;
} TargaHeader;

static char *suf[6] = { "rt", "bk", "lf", "ft", "up", "dn" };
static pixel_t *gSkies[6];
static pixel_t *gFilteredSkies[6];
static int skytexorder[6] = { 0, 2, 1, 3, 4, 5 };
static int gFakePlaneType[6] = { 1, -1, -2, 2, 3, -3 };
static msurface_t gFakeSurface[6];
static texture_t gFakeTex;
static mtexinfo_t gFakeTexInfo[6];
static mplane_t gFakePlanes[6];
static bedge_t gFakeEdges[4];
static mvertex_t gFakeVerts[4];
static int gLoadSky;
static int gDrawSky;
static cl_entity_t gFakeEntity;
static float skymins[2][6];
static float skymaxs[2][6];
vec_t skyclip[6][3] = {
	{ 1, 1, 0 },
	{ 1, -1, 0 },
	{ 0, -1, 1 },
	{ 0, 1, 1 },
	{ 1, 0, 1 },
	{ -1, 0, 1 }
};
int st_to_vec[6][3] = {
	{ 3, -1, 2 },
	{ -3, 1, 2 },
	{ 1, 3, 2 },
	{ -1, -3, 2 },
	{ -2, -1, 3 },
	{ 2, -1, -3 }
};
int vec_to_st[6][3] = {
	{ -2, 3, 1 },
	{ 2, 3, -1 },
	{ 1, 3, 2 },
	{ -1, 3, -2 },
	{ -2, -1, 3 },
	{ -2, 1, -3 }
};

int fgetLittleShort( unsigned char **p )
{
	byte b1 = *(*p)++;
	byte b2 = *(*p)++;
	return (short)(b1 + (b2 << 8));
}

int fgetLittleLong( unsigned char **p )
{
	byte b1 = *(*p)++;
	byte b2 = *(*p)++;
	byte b3 = *(*p)++;
	byte b4 = *(*p)++;
	return b1 + (b2 << 8) + (b3 << 16) + ((unsigned)b4 << 24);
}

short PutDitheredRGB( colorVec *pcv )
{
	int r, g, b;

	r = pcv->r |= (pcv->r & 0xc0) >> 6;
	g = pcv->g |= (pcv->g & 0xc0) >> 6;
	b = pcv->b |= (pcv->b & 0xc0) >> 6;
	if ( is15bit )
		return (((short)r << 7) & 0x7c00) | (((short)g << 2) & 0x03e0) | ((short)b >> 3);
	else
		return (((short)r << 8) & 0xf800) | (((short)g << 3) & 0x07e0) | ((short)b >> 3);
}

qboolean LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height )
{
	// The buffer is optional. Both prediction hints are inferred.
	byte *result = R_LoadTGA( szFilename,
		HLSDK_LIKELY( buffer != NULL ) ? buffer : NULL,
		bufferSize, width, height, true );
	return HLSDK_UNLIKELY( result == NULL ) ? false : true;
}

byte *R_LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height, qboolean _32bit )
{
	int columns, rows, numPixels, stride, targaPixelBytes;
	byte *pixbuf, *targa_rgba;
	int row, column;
	TargaHeader targa_header;
	unsigned char alphabyte = 255;
	unsigned char *tgafile_mem_buffer, *p, *end;
	int fileLen;
	int requiredBufferBytes;

	tgafile_mem_buffer = COM_LoadFile( szFilename, 5, &fileLen );
	if ( !tgafile_mem_buffer )
		return NULL;
	p = tgafile_mem_buffer;
	end = p + fileLen;
	if ( width )
		*width = 0;
	if ( height )
		*height = 0;
	if ( p + sizeof( TargaHeader ) > end )
	{
		COM_FreeFile( tgafile_mem_buffer );
		Con_DPrintf( "R_LoadTGA: file shorter than TGA file header length\n" );
		return NULL;
	}

	targa_header.id_length = *p++;
	targa_header.colormap_type = *p++;
	targa_header.image_type = *p++;
	targa_header.colormap_index = fgetLittleShort( &p );
	targa_header.colormap_length = fgetLittleShort( &p );
	targa_header.colormap_size = *p++;
	targa_header.x_origin = fgetLittleShort( &p );
	targa_header.y_origin = fgetLittleShort( &p );
	targa_header.width = fgetLittleShort( &p );
	targa_header.height = fgetLittleShort( &p );
	targa_header.pixel_size = *p++;
	targa_header.attributes = *p++;

	if ( targa_header.image_type != 2 && targa_header.image_type != 10 )
	{
		COM_FreeFile( tgafile_mem_buffer );
		Con_DPrintf( "R_LoadTGA: Only type 2 and 10 targa RGB images supported\n" );
		return NULL;
	}
	if ( targa_header.colormap_type != 0 ||
		(targa_header.pixel_size != 32 && targa_header.pixel_size != 24) )
	{
		COM_FreeFile( tgafile_mem_buffer );
		Con_DPrintf( "R_LoadTGA: Only 32 or 24 bit images supported (no colormaps)\n" );
		return NULL;
	}

	columns = targa_header.width;
	rows = targa_header.height;
	numPixels = columns * rows;
	// Compressed TGA packets always expand to 16-bit pixels in the software renderer.
	stride = targa_header.image_type == 2 && _32bit ? 4 : 2;
	if ( numPixels > INT_MAX / stride )
		return NULL;
	requiredBufferBytes = numPixels * stride;
	if ( !buffer )
		buffer = Hunk_AllocName( requiredBufferBytes, "SKYBOX" );
	else if ( requiredBufferBytes > bufferSize )
	{
		COM_FreeFile( tgafile_mem_buffer );
		Con_DPrintf( "R_LoadTGA: texture too large (%ux%u)\n", targa_header.width, targa_header.height );
		return NULL;
	}

	targa_rgba = buffer;
	if ( targa_header.id_length )
		p += targa_header.id_length;
	if ( targa_header.image_type == 2 )
	{
		targaPixelBytes = targa_header.pixel_size == 24 ? numPixels * 3 : numPixels * 4;
		if ( p + targaPixelBytes > end )
		{
			COM_FreeFile( tgafile_mem_buffer );
			Con_DPrintf( "R_LoadTGA: file shorter than length of texture\n" );
			return NULL;
		}
		for ( row = rows - 1; row >= 0; row-- )
		{
			if ( _32bit )
				pixbuf = targa_rgba + row * columns * 4;
			else
				pixbuf = targa_rgba + row * columns * 2;
			for ( column = 0; column < columns; column++ )
			{
				colorVec color;
				switch ( targa_header.pixel_size )
				{
				case 24:
					color.b = *p++;
					color.g = *p++;
					color.r = *p++;
					break;
				case 32:
					color.b = *p++;
					color.g = *p++;
					color.r = *p++;
					alphabyte = *p++;
					break;
				}
				if ( _32bit )
				{
					*pixbuf++ = color.r;
					*pixbuf++ = color.g;
					*pixbuf++ = color.b;
					*pixbuf++ = alphabyte;
				}
				else
				{
					*(short *)pixbuf = PutDitheredRGB( &color );
					pixbuf += 2;
				}
			}
		}
	}
	else if ( targa_header.image_type == 10 )
	{
		// This path assumes complete packets from the engine's trusted assets.
		// Both inferred exits mark the final row exhausted before leaving the packet loop.
		unsigned char alphabyte, packetHeader, packetSize, j;
		colorVec color;
		for ( row = rows - 1; row >= 0; row-- )
		{
			pixbuf = targa_rgba + row * columns * 2;
			for ( column = 0; column < columns; )
			{
				packetHeader = *p++;
				packetSize = 1 + (packetHeader & 0x7f);
				if ( packetHeader & 0x80 )
				{
					switch ( targa_header.pixel_size )
					{
					case 24:
						color.b = *p++;
						color.g = *p++;
						color.r = *p++;
						alphabyte = 255;
						break;
					case 32:
						color.b = *p++;
						color.g = *p++;
						color.r = *p++;
						alphabyte = *p++;
						break;
					}
					for ( j = 0; j < packetSize; j++ )
					{
						*(short *)pixbuf = PutDitheredRGB( &color );
						pixbuf += 2;
						++column;
						if ( column == columns )
						{
							column = 0;
							if ( row > 0 )
								row--;
							else
							{
								row--;
								goto breakOut;
							}
							pixbuf = targa_rgba + row * columns * 2;
						}
					}
				}
				else
				{
					for ( j = 0; j < packetSize; j++ )
					{
						switch ( targa_header.pixel_size )
						{
						case 24:
							color.b = *p++;
							color.g = *p++;
							color.r = *p++;
							*(short *)pixbuf = PutDitheredRGB( &color );
							pixbuf += 2;
							break;
						case 32:
							color.b = *p++;
							color.g = *p++;
							color.r = *p++;
							alphabyte = *p++;
							*(short *)pixbuf = PutDitheredRGB( &color );
							pixbuf += 2;
							break;
						}
						++column;
						if ( column == columns )
						{
							column = 0;
							if ( row > 0 )
								row--;
							else
							{
								row--;
								goto breakOut;
							}
							pixbuf = targa_rgba + row * columns * 2;
						}
					}
				}
			}
		breakOut:;
		}
	}

	COM_FreeFile( tgafile_mem_buffer );
	if ( width )
		*width = targa_header.width;
	if ( height )
		*height = targa_header.height;
	return targa_rgba;
}

// Inferred Scout i386 setting for the inlined decoder's row pointer and stride.
#if defined(__i386__) && defined(__GNUC__) && __GNUC__ == 5 && __GNUC_MINOR__ == 4
HLSDK_GCC_OPTIMIZE("no-tree-loop-ivcanon")
#endif
void R_LoadSkys( void )
{
	int i, skipTGA;
	FILE *f;
	char name[64];
	qboolean printed = false;

	if ( !gLoadSky )
		return;

	skipTGA = 0;
retry:
	for ( i = 0; i < 6; i++ )
	{
		snprintf( name, sizeof( name ), "gfx/env/%s%s.tga", movevars.skyName, suf[i] );
		gSkies[i] = R_LoadTGA( name, NULL, 0, NULL, NULL, false );
		// Inferred index check. Scout folds this into the six-face loop.
		if ( i < ARRAYSIZE( gSkies ) && !gSkies[i] )
		{
			Con_Printf( "R_LoadSkys: Couldn't load %s\n", name );
			gSkies[i] = NULL;
			if ( i == 0 && Q_strcmp( movevars.skyName, "desert" ) )
			{
				Cvar_Set( "movevars.skyname", "desert" );
				goto retry;
			}
			continue;
		}
		if ( !printed )
		{
			printed = true;
			Con_DPrintf( "SKY:  " );
		}
		Con_DPrintf( "%s%s, ", movevars.skyName, suf[i] );
		gFilteredSkies[i] = Hunk_AllocName( SKY_SIZE * SKY_SIZE * 2, "FILTEREDSKYBOX" );
	}
	if ( printed )
		Con_DPrintf( "done\n" );
	R_InitFakeSkyModel();
	gLoadSky = 0;
}

void DrawSkyPolygon( int nump, vec_t *vecs )
{
	int i, j;
	vec3_t v, av;
	float s, t, dv;
	int axis;
	float *vp;
	VectorCopy( vec3_origin, v );
	for ( i = 0, vp = vecs; i < nump; ++i, vp += 3 )
		VectorAdd( vp, v, v );
	av[0] = fabs( v[0] );
	av[1] = fabs( v[1] );
	av[2] = fabs( v[2] );
	if ( av[0] > av[1] && av[0] > av[2] )
	{
		if ( v[0] < 0 )
			axis = 1;
		else
			axis = 0;
	}
	else if ( av[1] > av[2] && av[1] > av[0] )
	{
		if ( v[1] < 0 )
			axis = 3;
		else
			axis = 2;
	}
	else
	{
		if ( v[2] < 0 )
			axis = 5;
		else
			axis = 4;
	}

	for ( i = 0; i < nump; ++i, vecs += 3 )
	{
		j = vec_to_st[axis][2];
		if ( j > 0 )
			dv = vecs[j-1];
		else
			dv = -vecs[-j-1];
		j = vec_to_st[axis][0];
		if ( j < 0 )
			s = -vecs[-j-1] / dv;
		else
			s = vecs[j-1] / dv;
		j = vec_to_st[axis][1];
		if ( j < 0 )
			t = -vecs[-j-1] / dv;
		else
			t = vecs[j-1] / dv;
		if ( s < skymins[0][axis] )
			skymins[0][axis] = s;
		if ( t < skymins[1][axis] )
			skymins[1][axis] = t;
		if ( s > skymaxs[0][axis] )
			skymaxs[0][axis] = s;
		if ( t > skymaxs[1][axis] )
			skymaxs[1][axis] = t;
	}
}

void ClipSkyPolygon( int nump, vec_t *vecs, int stage )
{
	float *norm, *v;
	qboolean front, back;
	float d, e;
	float dists[MAX_CLIP_VERTS];
	int sides[MAX_CLIP_VERTS];
	vec3_t newv[2][MAX_CLIP_VERTS];
	int newc[2];
	int i, j;

	if ( nump > MAX_CLIP_VERTS - 2 )
		Sys_Error( "ClipSkyPolygon: MAX_CLIP_VERTS" );
	if ( stage == 6 )
	{
		DrawSkyPolygon( nump, vecs );
		return;
	}
	front = back = false;
	norm = skyclip[stage];
	for ( i = 0, v = vecs; i < nump; i++, v += 3 )
	{
		d = DotProduct( v, norm );
		if ( d > 0.1 )
		{
			front = true;
			sides[i] = 0;
		}
		else if ( d < 0.1 ) // Both comparisons use positive 0.1 in sw.so.
		{
			back = true;
			sides[i] = 1;
		}
		else
			sides[i] = 2;
		dists[i] = d;
	}
	if ( !front || !back )
	{
		ClipSkyPolygon( nump, vecs, stage + 1 );
		return;
	}
	sides[nump] = sides[0];
	dists[nump] = dists[0];
	VectorCopy( vecs, vecs + nump * 3 );
	newc[0] = newc[1] = 0;
	for ( i = 0, v = vecs; i < nump; i++, v += 3 )
	{
		switch ( sides[i] )
		{
		case 0:
			VectorCopy( v, newv[0][newc[0]] );
			newc[0]++;
			break;
		case 1:
			VectorCopy( v, newv[1][newc[1]] );
			newc[1]++;
			break;
		case 2:
			VectorCopy( v, newv[0][newc[0]] );
			VectorCopy( v, newv[1][newc[1]] );
			newc[0]++;
			newc[1]++;
			break;
		}
		if ( sides[i] == 2 || sides[i+1] == 2 || sides[i] == sides[i+1] )
			continue;
		d = dists[i] / (dists[i] - dists[i+1]);
		for ( j = 0; j < 3; j++ )
		{
			e = v[j] + d * (v[j+3] - v[j]);
			newv[0][newc[0]][j] = e;
			newv[1][newc[1]][j] = e;
		}
		newc[0]++;
		newc[1]++;
	}
	ClipSkyPolygon( newc[0], newv[0][0], stage + 1 );
	ClipSkyPolygon( newc[1], newv[1][0], stage + 1 );
}

void R_DrawSkyChain( msurface_t *psurf )
{
	medge_t *pedge, *pedges;
	int i, lindex;
	vec3_t verts[MAX_CLIP_VERTS];

	gDrawSky = 1;
	if ( psurf->numedges <= 0 )
		return;
	pedges = currententity->model->edges;
	for ( i = 0; i < psurf->numedges; i++ )
	{
		lindex = currententity->model->surfedges[psurf->firstedge + i];
		if ( lindex > 0 )
		{
			pedge = &pedges[lindex];
			VectorSubtract( r_pcurrentvertbase[pedge->v[0]].position, r_origin, verts[i] );
		}
		else
		{
			lindex = -lindex;
			pedge = &pedges[lindex];
			VectorSubtract( r_pcurrentvertbase[pedge->v[1]].position, r_origin, verts[i] );
		}
	}
	ClipSkyPolygon( psurf->numedges, verts[0], 0 );
}

void R_ClearSkyBox( void )
{
	int i;
	for ( i = 0; i < 6; i++ )
	{
		skymins[0][i] = skymins[1][i] = 9999;
		skymaxs[0][i] = skymaxs[1][i] = -9999;
	}
	gDrawSky = 0;
}

void MakeSkyVec( float s, float t, int axis, vec_t *output )
{
	vec3_t b;
	int j, k;

	if ( s < -1 )
		s = -1;
	else if ( s > 1 )
		s = 1;
	if ( t < -1 )
		t = -1;
	else if ( t > 1 )
		t = 1;
	b[0] = s * SKY_DISTANCE;
	b[1] = t * SKY_DISTANCE;
	b[2] = SKY_DISTANCE;
	for ( j = 0; j < 3; j++ )
	{
		k = st_to_vec[axis][j];
		if ( k < 0 )
			output[j] = -b[-k-1];
		else
			output[j] = b[k-1];
	}
}

static void R_InitFakeSkyModel( void )
{
	int i;

	gFakeEdges[0].v[0] = &gFakeVerts[0];
	gFakeEdges[0].v[1] = &gFakeVerts[1];
	gFakeEdges[1].v[0] = &gFakeVerts[1];
	gFakeEdges[1].v[1] = &gFakeVerts[2];
	gFakeEdges[2].v[0] = &gFakeVerts[2];
	gFakeEdges[2].v[1] = &gFakeVerts[3];
	gFakeEdges[3].v[0] = &gFakeVerts[3];
	gFakeEdges[3].v[1] = &gFakeVerts[0];
	gFakeEdges[0].pnext = &gFakeEdges[1];
	gFakeEdges[1].pnext = &gFakeEdges[2];
	gFakeEdges[2].pnext = &gFakeEdges[3];
	gFakeEdges[3].pnext = NULL;
	gFakeTex.width = SKY_SIZE;
	gFakeTex.height = SKY_SIZE;
	Q_memset( gFakeSurface, 0, sizeof( gFakeSurface ) );
	// The original clears 240 bytes of the 264-byte texture-info array.
	Q_memset( gFakeTexInfo, 0, 240 );
	for ( i = 0; i < 6; i++ )
	{
		gFakeSurface[i].texturemins[0] = 0;
		gFakeSurface[i].texturemins[1] = 0;
		gFakeSurface[i].extents[0] = SKY_SIZE;
		gFakeSurface[i].extents[1] = SKY_SIZE;
		gFakeSurface[i].texinfo = &gFakeTexInfo[i];
		gFakeSurface[i].samples = (color24 *)gSkies[skytexorder[i]];
		gFakeSurface[i].plane = &gFakePlanes[i];
		gFakeSurface[i].flags = SURF_DRAWSKY;

		VectorClear( gFakePlanes[i].normal );
		VectorClear( gFakeTexInfo[i].vecs[0] );
		VectorClear( gFakeTexInfo[i].vecs[1] );
		gFakeTexInfo[i].texture = &gFakeTex;
		switch ( gFakePlaneType[i] )
		{
		case 1:
		case -1:
			gFakePlanes[i].normal[0] = 1;
			gFakeTexInfo[i].vecs[0][1] = gFakePlaneType[i] < 0 ? 0.0625 : -0.0625;
			gFakeTexInfo[i].vecs[1][2] = -0.0625;
			gFakePlanes[i].type = 0;
			gFakePlanes[i].dist = gFakePlaneType[i] < 0 ? -SKY_DISTANCE : SKY_DISTANCE;
			break;
		case 2:
		case -2:
			gFakePlanes[i].normal[1] = 1;
			gFakeTexInfo[i].vecs[0][0] = gFakePlaneType[i] < 0 ? -0.0625 : 0.0625;
			gFakeTexInfo[i].vecs[1][2] = 0.0625;
			gFakePlanes[i].type = 1;
			gFakePlanes[i].dist = gFakePlaneType[i] < 0 ? -SKY_DISTANCE : SKY_DISTANCE;
			break;
		case 3:
		case -3:
			gFakePlanes[i].normal[2] = 1;
			gFakeTexInfo[i].vecs[0][1] = -0.0625;
			gFakeTexInfo[i].vecs[1][0] = gFakePlaneType[i] < 0 ? -0.0625 : 0.0625;
			gFakePlanes[i].type = 2;
			gFakePlanes[i].dist = gFakePlaneType[i] < 0 ? -SKY_DISTANCE : SKY_DISTANCE;
			break;
		}
		gFakeTexInfo[i].vecs[0][3] = SKY_SIZE / 2;
		gFakeTexInfo[i].vecs[1][3] = SKY_SIZE / 2;
		gFakeTexInfo[i].mipadjust = 1;
	}
}

void R_DrawSkyBox( int sortKey )
{
	int i;
	cl_entity_t *saveEntity;
	vec3_t oldmodelorg;

	if ( !gDrawSky )
		return;
	if ( r_draworder.value )
		r_currentbkey = 1;
	else
		r_currentbkey = sortKey + 1;
	r_clipflags = 15;

	saveEntity = currententity;
	VectorCopy( modelorg, oldmodelorg );
	VectorCopy( r_origin, r_entorigin );
	VectorCopy( r_entorigin, gFakeEntity.origin );
	VectorSubtract( r_origin, r_entorigin, modelorg );
	VectorCopy( modelorg, r_worldmodelorg );
	currententity = &gFakeEntity;
	VectorClear( currententity->angles );
	R_RotateBmodel();

	insubmodel = true;
	for ( i = 0; i < 6; i++ )
	{
		if ( skymins[0][i] >= skymaxs[0][i] || skymins[1][i] >= skymaxs[1][i] )
			continue;
		MakeSkyVec( skymins[0][i], skymins[1][i], i, gFakeVerts[0].position );
		MakeSkyVec( skymins[0][i], skymaxs[1][i], i, gFakeVerts[1].position );
		MakeSkyVec( skymaxs[0][i], skymaxs[1][i], i, gFakeVerts[2].position );
		MakeSkyVec( skymaxs[0][i], skymins[1][i], i, gFakeVerts[3].position );
		R_RenderBmodelFace( gFakeEdges, &gFakeSurface[i] );
	}
	// The software pass leaves currententity and insubmodel set.
	VectorCopy( oldmodelorg, modelorg );
	VectorCopy( base_vpn, vpn );
	VectorCopy( base_vright, vright );
	VectorCopy( base_vup, vup );
	R_TransformFrustum();
}

void R_InitSky( void )
{
	gLoadSky = 1;
}

void R_FilterSkyBox( void )
{
	short *srcData;
	short *dstData;
	int pixelIndex;
	int surfaceIndex;
	colorVec color;
	float r = filterColorRed * filterBrightness;
	float g = filterColorGreen * filterBrightness;
	float b = filterColorBlue * filterBrightness;

	for ( surfaceIndex = 0; surfaceIndex < 6; surfaceIndex++ )
	{
		if ( filterMode && gFakeSurface[surfaceIndex].samples )
		{
			srcData = (short *)gFakeSurface[surfaceIndex].samples;
			dstData = (short *)gFilteredSkies[surfaceIndex];
			for ( pixelIndex = 0; pixelIndex < 256.0 * 256.0; pixelIndex++ )
			{
				GetRGB( srcData[pixelIndex], &color );
				color.r *= r;
				color.g *= g;
				color.b *= b;
				dstData[pixelIndex] = PutDitheredRGB( &color );
			}
			gFakeSurface[surfaceIndex].samples = (color24 *)dstData;
		}
		else
			gFakeSurface[surfaceIndex].samples = (color24 *)gSkies[skytexorder[surfaceIndex]];
	}
}
