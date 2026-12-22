#include "quakedef.h"
#include "GLQUAKE.H"
#include "gl_cvars.h"
#include "cshift.h"
#include "view.h"
#include "cl_spectator.h"
#include <math.h>
#include <limits.h>

byte *COM_LoadFile( char *path, int usehunk, int *pLength );
void COM_FreeFile( void *buffer );
FileHandle_t FS_Open( const char *pFileName, const char *pOptions );
void GL_PaletteClearSky( void );
short GL_PaletteAdd( byte *pPal, qboolean isSky );
void LoadBMP8( FileHandle_t hFile, byte **pPalette, int *nPalette, byte **pImage, int *nWidth, int *nHeight );
void VideoMode_GetCurrentVideoMode( int *wide, int *tall, int *bpp );
extern cvar_t gl_palette_tex;
#define VERTEXSIZE 7
#define MAX_CLIP_VERTS 64
#define TURBSCALE (256.0 / (2 * M_PI))

extern model_t *loadmodel;
void *Hunk_Alloc( int size );
extern BOOL g_bFogSkybox;
extern qboolean filterMode;
extern float filterColorRed;
extern float filterColorGreen;
extern float filterColorBlue;
extern float filterBrightness;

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

cshift_t cshift_water;
int solidskytexture = 0;
int alphaskytexture = 0;
float speedscale;
colorVec gWaterColor;
msurface_t *warpface;
float turbsin[256] = {
	0, 0.19633, 0.392541, 0.588517, 0.784137, 0.979285, 1.17384, 1.3677,
	1.56072, 1.75281, 1.94384, 2.1337, 2.32228, 2.50945, 2.69512, 2.87916,
	3.06147, 3.24193, 3.42044, 3.59689, 3.77117, 3.94319, 4.11282, 4.27998,
	4.44456, 4.60647, 4.76559, 4.92185, 5.07515, 5.22538, 5.37247, 5.51632,
	5.65685, 5.79398, 5.92761, 6.05767, 6.18408, 6.30677, 6.42566, 6.54068,
	6.65176, 6.75883, 6.86183, 6.9607, 7.05537, 7.14579, 7.23191, 7.31368,
	7.39104, 7.46394, 7.53235, 7.59623, 7.65552, 7.71021, 7.76025, 7.80562,
	7.84628, 7.88222, 7.91341, 7.93984, 7.96148, 7.97832, 7.99036, 7.99759,
	8, 7.99759, 7.99036, 7.97832, 7.96148, 7.93984, 7.91341, 7.88222,
	7.84628, 7.80562, 7.76025, 7.71021, 7.65552, 7.59623, 7.53235, 7.46394,
	7.39104, 7.31368, 7.23191, 7.14579, 7.05537, 6.9607, 6.86183, 6.75883,
	6.65176, 6.54068, 6.42566, 6.30677, 6.18408, 6.05767, 5.92761, 5.79398,
	5.65685, 5.51632, 5.37247, 5.22538, 5.07515, 4.92185, 4.76559, 4.60647,
	4.44456, 4.27998, 4.11282, 3.94319, 3.77117, 3.59689, 3.42044, 3.24193,
	3.06147, 2.87916, 2.69512, 2.50945, 2.32228, 2.1337, 1.94384, 1.75281,
	1.56072, 1.3677, 1.17384, 0.979285, 0.784137, 0.588517, 0.392541, 0.19633,
	9.79717e-16, -0.19633, -0.392541, -0.588517, -0.784137, -0.979285, -1.17384, -1.3677,
	-1.56072, -1.75281, -1.94384, -2.1337, -2.32228, -2.50945, -2.69512, -2.87916,
	-3.06147, -3.24193, -3.42044, -3.59689, -3.77117, -3.94319, -4.11282, -4.27998,
	-4.44456, -4.60647, -4.76559, -4.92185, -5.07515, -5.22538, -5.37247, -5.51632,
	-5.65685, -5.79398, -5.92761, -6.05767, -6.18408, -6.30677, -6.42566, -6.54068,
	-6.65176, -6.75883, -6.86183, -6.9607, -7.05537, -7.14579, -7.23191, -7.31368,
	-7.39104, -7.46394, -7.53235, -7.59623, -7.65552, -7.71021, -7.76025, -7.80562,
	-7.84628, -7.88222, -7.91341, -7.93984, -7.96148, -7.97832, -7.99036, -7.99759,
	-8, -7.99759, -7.99036, -7.97832, -7.96148, -7.93984, -7.91341, -7.88222,
	-7.84628, -7.80562, -7.76025, -7.71021, -7.65552, -7.59623, -7.53235, -7.46394,
	-7.39104, -7.31368, -7.23191, -7.14579, -7.05537, -6.9607, -6.86183, -6.75883,
	-6.65176, -6.54068, -6.42566, -6.30677, -6.18408, -6.05767, -5.92761, -5.79398,
	-5.65685, -5.51632, -5.37247, -5.22538, -5.07515, -4.92185, -4.76559, -4.60647,
	-4.44456, -4.27998, -4.11282, -3.94319, -3.77117, -3.59689, -3.42044, -3.24193,
	-3.06147, -2.87916, -2.69512, -2.50945, -2.32228, -2.1337, -1.94384, -1.75281,
	-1.56072, -1.3677, -1.17384, -0.979285, -0.784137, -0.588517, -0.392541, -0.19633
};
TargaHeader targa_header;
char *suf[6] = { "rt", "bk", "lf", "ft", "up", "dn" };
int gLoadSky = 0;
int gSkyTexNumber[6] = { 0 };
vec_t skyclip[6][3] = {
	{ 1, 1, 0 },
	{ 1, -1, 0 },
	{ 0, -1, 1 },
	{ 0, 1, 1 },
	{ 1, 0, 1 },
	{ -1, 0, 1 }
};
int c_sky;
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
float skymins[2][6];
float skymaxs[2][6];
int skytexorder[6] = { 0, 2, 1, 3, 4, 5 };
static int gFakePlaneType[6] = { 1, -1, 2, -2, 3, -3 };

void EmitWireFrameWaterPolys( msurface_t *fa, int direction );
qboolean LoadTGA2( char *szFilename, byte *buffer, int bufferSize, int *width, int *height, int errFail );
void R_DrawSkyBox( void );

void BoundPoly( int numverts, float *verts, vec_t *mins, vec_t *maxs )
{
	int i, j;
	float *v;
	mins[0] = mins[1] = mins[2] = 9999;
	maxs[0] = maxs[1] = maxs[2] = -9999;
	for ( i = 0, v = verts; i < numverts; i++, v += 3 )
	{
		for ( j = 0; j < 3; j++ )
		{
			if ( v[j] < mins[j] )
				mins[j] = v[j];
			if ( v[j] > maxs[j] )
				maxs[j] = v[j];
		}
	}
}

void SubdividePolygon( int numverts, float *verts )
{
	int i, j, k;
	vec3_t mins, maxs;
	float m, *v;
	vec3_t front[64], back[64];
	int f, b;
	float dist[64], frac;
	glpoly_t *poly;
	float s, t;

	if ( numverts > 60 )
		Sys_Error( "numverts = %i", numverts );
	BoundPoly( numverts, verts, mins, maxs );
	for ( i = 0; i < 3; i++ )
	{
		m = (mins[i] + maxs[i]) * 0.5;
		m = 64 * floor( m / 64 + 0.5 );
		if ( maxs[i] - m < 8 )
			continue;
		if ( m - mins[i] < 8 )
			continue;
		v = verts + i;
		for ( j = 0; j < numverts; j++, v += 3 )
			dist[j] = *v - m;
		dist[j] = dist[0];
		v -= i;
		VectorCopy( verts, v );
		f = b = 0;
		for ( j = 0, v = verts; j < numverts; j++, v += 3 )
		{
			if ( dist[j] >= 0 )
			{
				VectorCopy( v, front[f] );
				f++;
			}
			if ( dist[j] <= 0 )
			{
				VectorCopy( v, back[b] );
				b++;
			}
			if ( !dist[j] || !dist[j+1] )
				continue;
			if ( (dist[j] > 0) != (dist[j+1] > 0) )
			{
				frac = dist[j] / (dist[j] - dist[j+1]);
				for ( k = 0; k < 3; k++ )
					front[f][k] = back[b][k] = v[k] + frac * (v[3+k] - v[k]);
				f++;
				b++;
			}
		}
		SubdividePolygon( f, front[0] );
		SubdividePolygon( b, back[0] );
		return;
	}

	poly = Hunk_Alloc( sizeof( glpoly_t ) + (numverts - 4) * VERTEXSIZE * sizeof( float ) );
	poly->next = warpface->polys;
	poly->flags = warpface->flags;
	warpface->polys = poly;
	poly->numverts = numverts;
	for ( i = 0, v = verts; i < numverts; i++, v += 3 )
	{
		VectorCopy( v, poly->verts[i] );
		s = DotProduct( v, warpface->texinfo->vecs[0] );
		t = DotProduct( v, warpface->texinfo->vecs[1] );
		poly->verts[i][3] = s;
		poly->verts[i][4] = t;
		s = DotProduct( v, warpface->texinfo->vecs[0] ) + warpface->texinfo->vecs[0][3];
		s -= warpface->texturemins[0];
		s += warpface->light_s * 128 * 16;
		s += 8;
		s /= 128 * 16;
		t = DotProduct( v, warpface->texinfo->vecs[1] ) + warpface->texinfo->vecs[1][3];
		t -= warpface->texturemins[1];
		t += warpface->light_t * 128 * 16;
		t += 8;
		t /= 128 * 16;
		poly->verts[i][5] = s;
		poly->verts[i][6] = t;
	}
}

void GL_SubdivideSurface( msurface_t *fa )
{
	vec3_t verts[64];
	int numverts, i, lindex;
	float *vec;

	warpface = fa;
	numverts = 0;
	if ( fa->numedges > sizeof( verts ) / sizeof( verts[0] ) )
	{
		Sys_Error( "Too many edges in model %s\n", loadmodel->name );
		return;
	}
	for ( i = 0; i < fa->numedges; i++ )
	{
		lindex = loadmodel->surfedges[fa->firstedge + i];
		if ( lindex > 0 )
			vec = loadmodel->vertexes[loadmodel->edges[lindex].v[0]].position;
		else
			vec = loadmodel->vertexes[loadmodel->edges[-lindex].v[1]].position;
		VectorCopy( vec, verts[numverts] );
		numverts++;
	}
	SubdividePolygon( numverts, verts[0] );
}

void D_SetFadeColor( int r, int g, int b, int fog )
{
	gWaterColor.r = r;
	gWaterColor.g = g;
	gWaterColor.b = b;
	cshift_water.destcolor[0] = r;
	cshift_water.destcolor[1] = g;
	cshift_water.destcolor[2] = b;
	cshift_water.percent = fog;
}

void EmitWireFrameWaterPolys( msurface_t *fa, int direction )
{
	glpoly_t *p;
	float *v;
	int i;
	float s, scale;
	float tempVert[3];

	if ( !gl_wireframe.value )
		return;
	if ( r_refdef.vieworg[2] > fa->polys->verts[0][2] )
		scale = currententity->curstate.scale;
	else
		scale = -currententity->curstate.scale;
	if ( gl_wireframe.value == 2 )
		qglDisable( GL_DEPTH_TEST );
	qglColor3f( 1, 1, 1 );
	for ( p = fa->polys; p; p = p->next )
	{
		qglBegin( GL_LINE_LOOP );
		if ( direction )
			v = p->verts[p->numverts-1];
		else
			v = p->verts[0];
		for ( i = 0; i < p->numverts; i++, v += VERTEXSIZE )
		{
			tempVert[0] = v[0];
			tempVert[1] = v[1];
			s = (turbsin[(int)(cl.time * 160 + tempVert[0] + tempVert[1]) & 255] + 8)
				+ (turbsin[(int)(cl.time * 171 + tempVert[0] * 5 - tempVert[1]) & 255] + 8) * 0.8;
			tempVert[2] = v[2] + s * scale;
			qglVertex3fv( tempVert );
			if ( direction )
				v -= 2 * VERTEXSIZE;
		}
		qglEnd();
	}
	if ( gl_wireframe.value == 2 )
		qglEnable( GL_DEPTH_TEST );
}

void EmitWaterPolys( msurface_t *fa, int direction )
{
	glpoly_t *p;
	float *v;
	int i;
	float s, t, os, ot, scale;
	float tempVert[3];
	byte *pSourcePalette;

	pSourcePalette = fa->texinfo->texture->pPal;
	D_SetFadeColor( pSourcePalette[9], pSourcePalette[10], pSourcePalette[11], pSourcePalette[12] );
	if ( r_refdef.vieworg[2] > fa->polys->verts[0][2] )
		scale = currententity->curstate.scale;
	else
		scale = -currententity->curstate.scale;
	for ( p = fa->polys; p; p = p->next )
	{
		qglBegin( GL_POLYGON );
		if ( direction )
			v = p->verts[p->numverts-1];
		else
			v = p->verts[0];
		for ( i = 0; i < p->numverts; i++, v += VERTEXSIZE )
		{
			os = v[3];
			ot = v[4];
			tempVert[0] = v[0];
			tempVert[1] = v[1];
			s = (turbsin[(int)(cl.time * 160 + tempVert[0] + tempVert[1]) & 255] + 8)
				+ (turbsin[(int)(cl.time * 171 + tempVert[0] * 5 - tempVert[1]) & 255] + 8) * 0.8;
			tempVert[2] = v[2] + s * scale;
			s = (os + turbsin[(int)((ot * 0.125 + cl.time) * TURBSCALE) & 255]);
			t = (ot + turbsin[(int)((os * 0.125 + cl.time) * TURBSCALE) & 255]);
			s /= 64;
			t /= 64;
			qglTexCoord2f( s, t );
			qglVertex3fv( tempVert );
			if ( direction )
				v -= 2 * VERTEXSIZE;
		}
		qglEnd();
	}
	EmitWireFrameWaterPolys( fa, direction );
}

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

qboolean LoadTGA2( char *szFilename, byte *buffer, int bufferSize, int *width, int *height, int errFail )
{
	int columns, rows, numPixels, targaPixelBytes;
	byte *pixbuf, *targa_rgba;
	int row, column;
	unsigned char *tgafile_mem_buffer, *p, *end;
	int fileLen, requiredBufferBytes;

	tgafile_mem_buffer = COM_LoadFile( szFilename, 5, &fileLen );
	if ( !tgafile_mem_buffer )
		return false;
	p = tgafile_mem_buffer;
	end = p + fileLen;
	if ( width )
		*width = 0;
	if ( height )
		*height = 0;
	if ( p + sizeof( TargaHeader ) > end )
	{
		if ( errFail )
			Sys_Error( "LoadTGA: file shorter than TGA file header length\n" );
		else
		{
			COM_FreeFile( tgafile_mem_buffer );
			Con_Printf( "LoadTGA: file shorter than TGA file header length\n" );
			return false;
		}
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
		if ( errFail )
			Sys_Error( "LoadTGA: Only type 2 and 10 targa RGB images supported\n" );
		else
		{
			COM_FreeFile( tgafile_mem_buffer );
			Con_Printf( "LoadTGA: Only type 2 and 10 targa RGB images supported\n" );
			return false;
		}
	}
	if ( targa_header.colormap_type != 0 ||
		(targa_header.pixel_size != 32 && targa_header.pixel_size != 24) )
	{
		if ( errFail )
			Sys_Error( "Texture_LoadTGA: Only 32 or 24 bit images supported (no colormaps)\n" );
		else
		{
			COM_FreeFile( tgafile_mem_buffer );
			Con_Printf( "Texture_LoadTGA: Only 32 or 24 bit images supported (no colormaps)\n" );
			return false;
		}
	}
	columns = targa_header.width;
	rows = targa_header.height;
	numPixels = columns * rows;
	if ( numPixels > INT_MAX / 4 )
		return false;
	requiredBufferBytes = numPixels * 4;
	if ( width )
		*width = targa_header.width;
	if ( height )
		*height = targa_header.height;
	if ( requiredBufferBytes > bufferSize )
	{
		if ( errFail )
			Sys_Error( "LoadTGA: texture too large (%ux%u>256x256)\n", targa_header.width, targa_header.height );
		else
		{
			COM_FreeFile( tgafile_mem_buffer );
			Con_Printf( "LoadTGA: texture too large (%ux%u>256x256)\n", targa_header.width, targa_header.height );
			return false;
		}
	}
	targa_rgba = buffer;
	if ( targa_header.id_length )
		p += targa_header.id_length;
	if ( targa_header.image_type == 2 )
	{
		targaPixelBytes = targa_header.pixel_size == 24 ? numPixels * 3 : numPixels * 4;
		if ( p + targaPixelBytes > end )
		{
			if ( errFail )
				Sys_Error( "LoadTGA: file shorter than length of texture\n" );
			else
			{
				COM_FreeFile( tgafile_mem_buffer );
				Con_Printf( "LoadTGA: file shorter than length of texture\n" );
				return false;
			}
		}
		for ( row = rows - 1; row >= 0; row-- )
		{
			pixbuf = targa_rgba + row * columns * 4;
			for ( column = 0; column < columns; column++ )
			{
				unsigned char red, green, blue, alphabyte;
				switch ( targa_header.pixel_size )
				{
				case 24:
					blue = *p++;
					green = *p++;
					red = *p++;
					*pixbuf++ = red;
					*pixbuf++ = green;
					*pixbuf++ = blue;
					*pixbuf++ = 255;
					break;
				case 32:
					blue = *p++;
					green = *p++;
					red = *p++;
					alphabyte = *p++;
					*pixbuf++ = red;
					*pixbuf++ = green;
					*pixbuf++ = blue;
					*pixbuf++ = alphabyte;
					break;
				}
			}
		}
	}
	else if ( targa_header.image_type == 10 )
	{
		// This path assumes complete packets from the engine's trusted assets.
		unsigned char red, green, blue, alphabyte;
		unsigned char packetHeader, packetSize, j;
		for ( row = rows - 1; row >= 0; row-- )
		{
			pixbuf = targa_rgba + row * columns * 4;
			for ( column = 0; column < columns; )
			{
				packetHeader = *p++;
				packetSize = 1 + (packetHeader & 0x7f);
				if ( packetHeader & 0x80 )
				{
					switch ( targa_header.pixel_size )
					{
					case 24:
						blue = *p++;
						green = *p++;
						red = *p++;
						alphabyte = 255;
						break;
					case 32:
						blue = *p++;
						green = *p++;
						red = *p++;
						alphabyte = *p++;
						break;
					}
					for ( j = 0; j < packetSize; j++ )
					{
						*pixbuf++ = red;
						*pixbuf++ = green;
						*pixbuf++ = blue;
						*pixbuf++ = alphabyte;
						column++;
						if ( column == columns )
						{
							column = 0;
							if ( row > 0 )
								row--;
							else
								goto breakOut;
							pixbuf = targa_rgba + row * columns * 4;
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
							blue = *p++;
							green = *p++;
							red = *p++;
							*pixbuf++ = red;
							*pixbuf++ = green;
							*pixbuf++ = blue;
							*pixbuf++ = 255;
							break;
						case 32:
							blue = *p++;
							green = *p++;
							red = *p++;
							alphabyte = *p++;
							*pixbuf++ = red;
							*pixbuf++ = green;
							*pixbuf++ = blue;
							*pixbuf++ = alphabyte;
							break;
						}
						column++;
						if ( column == columns )
						{
							column = 0;
							if ( row > 0 )
								row--;
							else
								goto breakOut;
							pixbuf = targa_rgba + row * columns * 4;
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
	return true;
}

qboolean LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height )
{
	return LoadTGA2( szFilename, buffer, bufferSize, width, height, false );
}

void R_LoadSkys( void )
{
	int i, j, skipBMP;
	char name[64];
	byte *buffer;
	qboolean printed = false;

	if ( !gLoadSky )
	{
		for ( i = 0; i < 6; i++ )
		{
			if ( gSkyTexNumber[i] )
			{
				qglDeleteTextures( 1, (GLuint *)&gSkyTexNumber[i] );
				gSkyTexNumber[i] = 0;
			}
		}
		return;
	}
	skipBMP = 1;
	if ( qglColorTableEXT && gl_palette_tex.value )
	{
		GL_PaletteClearSky();
		skipBMP = 0;
	}
	buffer = Mem_Malloc( 256 * 256 * 4 );

retry:
	for ( i = 0; i < 6; i++ )
	{
		int loadedBMP, palCount, bmpWidth, bmpHeight, paletteIndex;
		byte *packPalette, *pImage;
		FileHandle_t hFile;

		snprintf( name, sizeof( name ), "gfx/env/%s%s.bmp", movevars.skyName, suf[i] );
		loadedBMP = 0;
		if ( !skipBMP )
		{
			hFile = FS_Open( name, "rb" );
			if ( hFile )
			{
				LoadBMP8( hFile, &packPalette, &palCount, &pImage, &bmpWidth, &bmpHeight );
				if ( bmpWidth * bmpHeight > 0 )
				{
					paletteIndex = GL_PaletteAdd( packPalette, true );
					if ( paletteIndex >= 0 )
					{
						if ( !gSkyTexNumber[i] )
							gSkyTexNumber[i] = GL_GenTexture();
						GL_Bind( gSkyTexNumber[i] );
						qglTexImage2D( GL_TEXTURE_2D, 0, GL_COLOR_INDEX8_EXT, 256, 256, 0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE, pImage );
						loadedBMP = 1;
					}
					Mem_Free( pImage );
					Mem_Free( packPalette );
				}
			}
		}
		if ( !loadedBMP )
		{
			int w, h, bpp;
			skipBMP = 1;
			snprintf( name, sizeof( name ), "gfx/env/%s%s.tga", movevars.skyName, suf[i] );
			if ( !LoadTGA( name, buffer, 256 * 256 * 4, NULL, NULL ) )
			{
				Con_Printf( "R_LoadSkys: Couldn't load %s\n", name );
				if ( i == 0 && Q_strcmp( movevars.skyName, "desert" ) )
				{
					Q_strcpy( movevars.skyName, "desert" );
					goto retry;
				}
				continue;
			}
			if ( gl_dither.value )
			{
				for ( j = 0; j < 256 * 256 * 4; j += 4 )
				{
					if ( buffer[j] < 252 )
					{
						buffer[j] |= buffer[j] >> 6;
						buffer[j] = texgammatable[buffer[j]];
					}
					if ( buffer[j+1] < 252 )
					{
						buffer[j+1] |= buffer[j+1] >> 6;
						buffer[j+1] = texgammatable[buffer[j+1]];
					}
					if ( buffer[j+2] < 252 )
					{
						buffer[j+2] |= buffer[j+2] >> 6;
						buffer[j+2] = texgammatable[buffer[j+2]];
					}
				}
			}
			if ( !gSkyTexNumber[i] )
				gSkyTexNumber[i] = GL_GenTexture();
			GL_Bind( gSkyTexNumber[i] );
			VideoMode_GetCurrentVideoMode( &w, &h, &bpp );
			if ( bpp == 32 )
				qglTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, buffer );
			else
				qglTexImage2D( GL_TEXTURE_2D, 0, GL_RGB5_A1, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, buffer );
		}
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		if ( !printed )
		{
			Con_DPrintf( "SKY:  " );
			printed = true;
		}
		if ( loadedBMP )
			Con_DPrintf( "%s%s - paletted, ", movevars.skyName, suf[i] );
		else
			Con_DPrintf( "%s%s, ", movevars.skyName, suf[i] );
	}
	if ( printed )
		Con_DPrintf( "done\n" );
	Mem_Free( buffer );
	gLoadSky = 0;
}

void DrawSkyPolygon( int nump, vec_t *vecs )
{
	int i, j;
	vec3_t v, av;
	float s, t, dv;
	int axis;
	float *vp;
	c_sky++;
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
		else if ( d < 0.1 ) // Both comparisons use positive 0.1 in hw.so.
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

void R_DrawSkyChain( msurface_t *s )
{
	msurface_t *fa;
	int i;
	vec3_t verts[MAX_CLIP_VERTS];
	glpoly_t *p;

	if ( CL_IsDevOverviewMode() )
		return;
	c_sky = 0;
	for ( fa = s; fa; fa = fa->texturechain )
	{
		for ( p = fa->polys; p; p = p->next )
		{
			for ( i = 0; i < p->numverts; i++ )
				VectorSubtract( p->verts[i], r_origin, verts[i] );
			ClipSkyPolygon( p->numverts, verts[0], 0 );
		}
	}
	R_DrawSkyBox();
}

void R_ClearSkyBox( void )
{
	int i;
	for ( i = 0; i < 6; i++ )
	{
		skymins[0][i] = skymins[1][i] = 9999;
		skymaxs[0][i] = skymaxs[1][i] = -9999;
	}
}

void MakeSkyVec( float s, float t, int axis )
{
	vec3_t v, b;
	int j, k;
	float width = 0.57735f * movevars.zmax;

	if ( s < -1 )
		s = -1;
	else if ( s > 1 )
		s = 1;
	if ( t < -1 )
		t = -1;
	else if ( t > 1 )
		t = 1;
	b[0] = s * width;
	b[1] = t * width;
	b[2] = width;
	for ( j = 0; j < 3; j++ )
	{
		k = st_to_vec[axis][j];
		if ( k < 0 )
			v[j] = -b[-k-1];
		else
			v[j] = b[k-1];
		v[j] += r_origin[j];
	}
	s = (s + 1) * 0.5;
	t = (t + 1) * 0.5;
	if ( s < 1.0 / 512 )
		s = 1.0 / 512;
	else if ( s > 511.0 / 512 )
		s = 511.0 / 512;
	if ( t < 1.0 / 512 )
		t = 1.0 / 512;
	else if ( t > 511.0 / 512 )
		t = 511.0 / 512;
	t = 1.0 - t;
	qglTexCoord2f( s, t );
	qglVertex3fv( v );
}

void R_DrawSkyBox( void )
{
	int i, iFogTurnedOff = 0;
	vec3_t normal;
	float r, g, b;

	if ( filterMode )
	{
		r = filterColorRed * filterBrightness;
		g = filterColorGreen * filterBrightness;
		b = filterColorBlue * filterBrightness;
	}
	else
		r = g = b = 1;
	GL_DisableMultitexture();
	if ( !g_bFogSkybox && qglIsEnabled( GL_FOG ) == GL_TRUE )
	{
		iFogTurnedOff = 1;
		R_SetFogEnabled( false );
	}
	for ( i = 0; i < 6; i++ )
	{
		if ( skymins[0][i] >= skymaxs[0][i] || skymins[1][i] >= skymaxs[1][i] )
			continue;
		VectorClear( normal );
		switch ( gFakePlaneType[i] )
		{
		case 1: normal[0] = 1; break;
		case -1: normal[0] = -1; break;
		case 2: normal[1] = 1; break;
		case -2: normal[1] = -1; break;
		case 3: normal[2] = 1; break;
		case -3: normal[2] = -1; break;
		}
		if ( DotProduct( normal, vpn ) < 0.70710678 - 1 )
			continue;
		GL_Bind( gSkyTexNumber[skytexorder[i]] );
		qglColor3f( r, g, b );
		qglBegin( GL_QUADS );
		MakeSkyVec( skymins[0][i], skymins[1][i], i );
		MakeSkyVec( skymins[0][i], skymaxs[1][i], i );
		MakeSkyVec( skymaxs[0][i], skymaxs[1][i], i );
		MakeSkyVec( skymaxs[0][i], skymins[1][i], i );
		qglEnd();
	}
	if ( iFogTurnedOff )
		R_SetFogEnabled( true );
}

void R_InitSky( void )
{
	gLoadSky = 1;
}
