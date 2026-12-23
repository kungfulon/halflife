#include "engine_common.h"
#ifdef _WIN32
#include HLSDK_ALLOCA_HEADER
#endif
#include "client.h"
#include "server.h"
#include "pr_dlls.h"
#include "client_api.h"
#include "sys.h"
#include "conprint.h"
#include "mem.h"
#include "zone.h"
#include "sound.h"
#include "decal.h"
#include "GLQUAKE.H"
#include "gl_water.h"
#include "gl_cvars.h"
#include "view.h"
#include "r_trans.h"
#include "cl_main.h"
#include "cl_spectator.h"
#include "DetailTexture.h"
#include <math.h>
#include <stdint.h>
#include <stddef.h>

extern int r_dlightactive;
extern cvar_t gl_display_lists;

extern int gl_FilterTexture;
extern cvar_t gl_reduce_shader_changes;
extern mplane_t *mirror_plane;
extern int mirrortexturenum;
extern mleaf_t *r_oldviewleaf;
extern mleaf_t *r_viewleaf;
extern float gldepthmin;
texture_t *Draw_DecalTexture( int index );
extern qboolean g_bUsingInGameAdvertisements;
void AngleVectorsTranspose( const vec_t *angles, vec_t *forward, vec_t *right, vec_t *up );
void *Hunk_Alloc( int size );
extern int gl_lightmap_format;
extern qboolean filterMode;
extern float filterColorRed;
extern float filterColorGreen;
extern float filterColorBlue;
extern float filterBrightness;
byte *COM_LoadFile( char *path, int usehunk, int *pLength );
void Mem_Free( void *p );
qboolean R_UseLegacyRender( void );
extern cvar_t gl_use_shaders;
extern cvar_t sv_allow_shaders;
#define MAX_DECAL_POOL 4096
#define DECAL_CACHE_SIZE 256
#define FDECAL_PERMANENT 0x01
#define FDECAL_CUSTOM 0x04
#define FDECAL_FLIPX 0x08
#define FDECAL_FLIPY 0x10
#define FDECAL_CLIPTEST 0x20
#define FDECAL_NOCLIP 0x40
#define FDECAL_MANAGED 0x80
#define BACKFACE_EPSILON 0.01
#define VERTEXSIZE 7
#define BLOCK_WIDTH 128
#define BLOCK_HEIGHT 128
#define MAX_LIGHTMAPS 64

typedef struct
{
	int l;
	int t;
	int w;
	int h;
} glRect_t;

typedef struct
{
	int decalIndex;
	float decalVert[4][7];
} decalcache_t;

GLuint R_LoadVertexAndFragmentProgram( const char *vertexFilename, const char *fragmentFilename, const char *pExtra );
GLuint R_LoadFragmentOnlyProgram( const char *filename, const char *pExtra );
void R_CleanupShaders( void );
void R_LoadShaders( void );
void R_ReloadShaders( void );
qboolean R_UsingShaders( void );
void R_UseProgram( GLuint prog );
void R_SetFogEnabled( qboolean bEnable );
void R_SetFogMode( int nGLFogMode );
void R_AddDynamicLights( msurface_t *surf );
void R_BuildLightMap( msurface_t *psurf, byte *dest, int stride );
texture_t *R_TextureAnimation( msurface_t *s );
void GL_DisableMultitexture( void );
void GL_EnableMultitexture( void );
void R_DrawSequentialPoly( msurface_t *s, int face, qboolean cleanUpShaderState );
void R_ReUploadLightmap( msurface_t *fa );
void R_ReUploadLightmaps( void );
void R_RenderDynamicLightmaps( msurface_t *fa );
void DrawGLWaterPoly( glpoly_t *p );
void DrawGLWaterPolyLightmap( glpoly_t *p );
void DrawGLPoly( glpoly_t *p );
float ScrollOffset( msurface_t *psurface, cl_entity_t *pEntity );
void DrawGLPolyScroll( msurface_t *psurface, cl_entity_t *pEntity );
void DrawGLSolidPoly( glpoly_t *p );
void R_BlendLightmaps( void );
void R_RenderBrushPoly( msurface_t *fa );
void R_MirrorChain( msurface_t *s );
void R_DrawWaterChain( msurface_t *pChain );
void DrawTextureChains( void );
void R_SetRenderMode( cl_entity_t *pEntity );
void R_DrawBrushModel( cl_entity_t *e );
void R_RecursiveWorldNode( mnode_t *node, qboolean cleanUpShaderState );
void R_DrawWorld( void );
void R_MarkLeaves( void );
int AllocBlock( int w, int h, int *x, int *y );
void BuildSurfaceDisplayList( msurface_t *fa );
void GL_CreateSurfaceLightmap( msurface_t *surf );
void GL_BuildLightmaps( void );
void R_DecalInit( void );
static void R_InvalidateSurface( msurface_t *surface );
int R_DecalIndex( decal_t *pdecal );
int R_DecalCacheIndex( int index );
decalcache_t *R_DecalCacheSlot( int decalIndex );
void R_DecalCacheClear( decal_t *pdecal );
void R_DecalUnlink( decal_t *pdecal );
decal_t *R_DecalAlloc( decal_t *pdecal );
void R_DecalRemoveAll( int textureIndex );
void R_DecalRemoveNonPermanent( int textureIndex );
void R_DecalRemoveWithFlag( int flags );
void R_DecalNode( mnode_t *node, float flScale );
int DecalListAdd( DECALLIST *pList, int count );
int DecalDepthCompare( const DECALLIST *elem1, const DECALLIST *elem2 );
int DecalListCreate( DECALLIST *pList );
int R_DecalUnProject( decal_t *pdecal, vec_t *position );
void R_DecalShoot_( texture_t *ptexture, int index, int entity, int modelIndex, vec_t *position, int flags, float flScale );
void R_DecalShoot( int textureIndex, int entity, int modelIndex, vec_t *position, int flags );
void R_DecalShootScaled( int textureIndex, int entity, int modelIndex, vec_t *position, int flags, float flScale );
void R_FireCustomDecal( int textureIndex, int entity, int modelIndex, vec_t *position, int flags, float scale );
void R_CustomDecalShoot( texture_t *ptexture, int playernum, int entity, int modelIndex, vec_t *position, int flags );
decal_t *R_DecalIntersect( msurface_t *psurf, int *pcount, float x, float y );
void R_InsertCustomDecal( decal_t *pdecal, msurface_t *surface );
void R_DecalCreate( msurface_t *psurface, int textureIndex, float scale, float x, float y );
int Inside( float *vert, int edge );
void Intersect( float *one, float *two, int edge, float *out );
int SHClip( float *vert, int vertCount, float *out, int edge );
void R_DecalVertsLight( float *v, msurface_t *psurf, int vertCount );
float *R_DecalVertsClip( float *poutVerts, decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount );
float *R_DecalVertsNoclip( decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, qboolean bMultitexture );
void R_DecalPoly( float *v, texture_t *ptexture, msurface_t *psurf, int vertCount );
void R_DecalMPoly( float *v, texture_t *ptexture, msurface_t *psurf, int vertCount );
void R_DrawDecals( qboolean bMultitexture );

int skytexturenum;
int lightmap_bytes;
int lightmap_used;
int lightmap_textures[64] = { 0 };
colorVec blocklights[324];
int active_lightmaps;
glpoly_t *lightmap_polys[64];
qboolean lightmap_modified[64];
glRect_t lightmap_rectchange[64];
int allocated[64][128];
static msurface_t *gDecalSurfs[500];
static int gDecalSurfCount;
byte lightmaps[4194304];
msurface_t *skychain = NULL;
msurface_t *waterchain = NULL;
static qboolean g_bTriedToCreateWorldShader;
static GLuint g_fsWorldProgram[8];
static GLint g_nFogEnabledUniformLocation[8];
static GLint g_nFogModeUniformLocation[8];
static GLuint g_uCurrentProgram;
static qboolean g_bHasShaderFunctions;
lpMTexFUNC glMTexCoord2fSGIS = NULL;
qboolean mtexenabled = false;
static qboolean wasUsingShaders;
mvertex_t *r_pcurrentvertbase;
model_t *currentmodel;
int nColinElim;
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
decalcache_t gDecalCache[256];
static float vert[32][7];
static float outvert[32][7];

static bool R_CheckShader( GLuint shader, const char *filename )
{
	GLint status, logLength;
	qglGetShaderiv( shader, GL_COMPILE_STATUS, &status );
	qglGetShaderiv( shader, GL_INFO_LOG_LENGTH, &logLength );
	if ( status == GL_TRUE )
		Con_Printf( "Successfully compiled \"%s\"\n", filename );
	else
		Con_Printf( "ERROR: failed to compile shader \"%s\"\n", filename );
	if ( logLength > 1 )
	{
		GLchar *msg = HLSDK_ALLOCA( logLength );
		qglGetShaderInfoLog( shader, logLength, NULL, msg );
		Con_Printf( "Compiler reported: %s", msg );
	}
	return status == GL_TRUE;
}

static GLuint R_CreateShader( const char *filename, GLenum type, const char *pExtra )
{
	GLchar *filebuffer;
	const GLchar *buffer[2];
	int bufferLen[2];
	int bufferCount = 0;
	GLuint shader;

	if ( pExtra )
	{
		buffer[bufferCount] = pExtra;
		bufferLen[bufferCount] = strlen( pExtra );
		bufferCount++;
	}
	filebuffer = (GLchar *)COM_LoadFile( (char *)filename, 5, &bufferLen[bufferCount] );
	if ( !filebuffer )
		return 0;
	buffer[bufferCount++] = filebuffer;
	shader = qglCreateShader( type );
	qglShaderSource( shader, bufferCount, buffer, bufferLen );
	Mem_Free( filebuffer );
	qglCompileShader( shader );
	if ( !R_CheckShader( shader, filename ) )
	{
		qglDeleteShader( shader );
		return 0;
	}
	return shader;
}

static bool R_CheckProgram( GLuint program )
{
	GLint status, logLength;
	qglGetProgramiv( program, GL_LINK_STATUS, &status );
	qglGetProgramiv( program, GL_INFO_LOG_LENGTH, &logLength );
	if ( status != GL_TRUE )
		Con_Printf( "ERROR: failed to link program!\n" );
	else
		Con_Printf( "Successfully linked program!\n" );
	if ( logLength > 1 )
	{
		GLchar *msg = HLSDK_ALLOCA( logLength );
		qglGetProgramInfoLog( program, logLength, NULL, msg );
		Con_Printf( "Compiler reported: %s", msg );
	}
	return status == GL_TRUE;
}

static GLuint R_CreateProgram( GLuint *pShaders, int count )
{
	int i;
	GLuint prog = qglCreateProgram();
	for ( i = 0; i < count; i++ )
		qglAttachShader( prog, pShaders[i] );
	qglLinkProgram( prog );
	if ( !R_CheckProgram( prog ) )
	{
		qglDeleteProgram( prog );
		return 0;
	}
	return prog;
}

GLuint R_LoadVertexAndFragmentProgram( const char *vertexFilename, const char *fragmentFilename, const char *pExtra )
{
	GLuint shaders[2];
	shaders[0] = R_CreateShader( vertexFilename, GL_VERTEX_SHADER, pExtra );
	shaders[1] = R_CreateShader( fragmentFilename, GL_FRAGMENT_SHADER, pExtra );
	if ( shaders[0] && shaders[1] )
	{
		GLuint program = R_CreateProgram( shaders, 2 );
		qglDeleteShader( shaders[0] );
		qglDeleteShader( shaders[1] );
		return program;
	}
	if ( shaders[0] )
		qglDeleteShader( shaders[0] );
	if ( shaders[1] )
		qglDeleteShader( shaders[1] );
	return 0;
}

GLuint R_LoadFragmentOnlyProgram( const char *filename, const char *pExtra )
{
	GLuint fs = R_CreateShader( filename, GL_FRAGMENT_SHADER, pExtra );
	if ( fs )
	{
		GLuint program = R_CreateProgram( &fs, 1 );
		qglDeleteShader( fs );
		return program;
	}
	return 0;
}

void R_CleanupShaders( void )
{
	int i;
	for ( i = 0; i < 8; i++ )
	{
		if ( g_fsWorldProgram[i] )
		{
			qglDeleteProgram( g_fsWorldProgram[i] );
			g_fsWorldProgram[i] = 0;
		}
	}
	for ( i = 0; i < 8; i++ )
		g_nFogEnabledUniformLocation[i] = -1;
	for ( i = 0; i < 8; i++ )
		g_nFogModeUniformLocation[i] = -1;
}

void R_LoadShaders( void )
{
	if ( R_UseLegacyRender() )
		return;
	if ( !qglCreateShader || !qglDeleteShader || !qglShaderSource || !qglGetProgramiv ||
		 !qglGetProgramInfoLog || !qglAttachShader || !qglLinkProgram || !qglCreateProgram ||
		 !qglDeleteProgram || !qglUseProgram || !qglCompileShader )
		return;
	g_bHasShaderFunctions = true;
	if ( !g_bTriedToCreateWorldShader )
	{
		int i;
		for ( i = 0; i < 8; i++ )
		{
			char defineBuffer[128];
			snprintf( defineBuffer, sizeof( defineBuffer ), "#version 420 compatibility\n#define TEXTURE_MASK %d\n", i );
			g_fsWorldProgram[i] = R_LoadVertexAndFragmentProgram( "gl_shaders/vs_world.vert", "gl_shaders/fs_world.frag", defineBuffer );
			if ( !g_fsWorldProgram[i] )
			{
				R_CleanupShaders();
				break;
			}
			g_nFogEnabledUniformLocation[i] = qglGetUniformLocation( g_fsWorldProgram[i], "fogEnabled" );
			g_nFogModeUniformLocation[i] = qglGetUniformLocation( g_fsWorldProgram[i], "fogMode" );
		}
		g_bTriedToCreateWorldShader = true;
	}
}

void R_ReloadShaders( void )
{
	R_CleanupShaders();
	g_bTriedToCreateWorldShader = false;
	R_LoadShaders();
}

qboolean R_UsingShaders( void )
{
	if ( !g_bHasShaderFunctions )
		return false;
	if ( !gl_use_shaders.value || !sv_allow_shaders.value )
		return false;
	return true;
}

void R_UseProgram( GLuint prog )
{
	if ( !g_bHasShaderFunctions )
		return;
	if ( !R_UsingShaders() )
		prog = 0;
	if ( prog != g_uCurrentProgram )
	{
		qglUseProgram( prog );
		g_uCurrentProgram = prog;
	}
}

void R_SetFogEnabled( qboolean bEnable )
{
	if ( bEnable )
		glEnable( GL_FOG );
	else
		glDisable( GL_FOG );
	R_LoadShaders();
	if ( R_UsingShaders() )
	{
		int i;
		for ( i = 0; i < 8; i++ )
		{
			if ( g_fsWorldProgram[i] && g_nFogEnabledUniformLocation[i] != -1 )
			{
				R_UseProgram( g_fsWorldProgram[i] );
				qglUniform1ui( g_nFogEnabledUniformLocation[i], bEnable );
			}
		}
		R_UseProgram( 0 );
	}
}

void R_SetFogMode( int nGLFogMode )
{
	glFogi( GL_FOG_MODE, nGLFogMode );
	R_LoadShaders();
	if ( R_UsingShaders() )
	{
		int i;
		for ( i = 0; i < 8; i++ )
		{
			if ( g_fsWorldProgram[i] && g_nFogModeUniformLocation[i] != -1 )
			{
				R_UseProgram( g_fsWorldProgram[i] );
				int nShaderFogMode = 0;
				if ( nGLFogMode == GL_EXP2 )
					nShaderFogMode = 2;
				else if ( nGLFogMode == GL_EXP )
					nShaderFogMode = 1;
				qglUniform1ui( g_nFogModeUniformLocation[i], nShaderFogMode );
			}
		}
		R_UseProgram( 0 );
	}
}

void R_AddDynamicLights( msurface_t *surf )
{
	int lnum, sd, td;
	float dist, rad, minlight;
	vec3_t local, impact;
	int s, t, smax, tmax;
	mtexinfo_t *tex;

	smax = (surf->extents[0] >> 4) + 1;
	tmax = (surf->extents[1] >> 4) + 1;
	tex = surf->texinfo;
	for ( lnum = 0; lnum < MAX_DLIGHTS; lnum++ )
	{
		if ( !((surf->dlightbits >> lnum) & 1) )
			continue;
		rad = cl_dlights[lnum].radius;
		VectorSubtract( cl_dlights[lnum].origin, currententity->origin, impact );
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

void R_BuildLightMap( msurface_t *psurf, byte *dest, int stride )
{
	int smax, tmax;
	int t;
	int i, j, k, size;
	color24 *lightmap;
	colorVec *bl;
	unsigned int scale;
	unsigned int lightscale;
	int maps;
	int maxSize;

	if ( R_UsingShaders() || (gl_overbright.value && gl_texsort) )
		lightscale = 256;
	else
		lightscale = (int)(pow( 2.0, 1.0 / v_lightgamma.value ) * 256.0 + 0.5);

	psurf->cached_dlight = psurf->dlightbits & r_dlightactive;
	psurf->dlightbits = psurf->cached_dlight;
	smax = (psurf->extents[0] >> 4) + 1;
	tmax = (psurf->extents[1] >> 4) + 1;
	size = smax * tmax;
	lightmap = psurf->samples;

	maxSize = sizeof( blocklights ) / sizeof( blocklights[0] );
	if ( size > maxSize )
	{
		Sys_Error( "Error: lightmap for texture %s too large (%d x %d = %d luxels); cannot exceed %d\n",
			psurf->texinfo->texture->name, smax, tmax, size, maxSize );
		return;
	}

	if ( filterMode )
	{
		for ( i = 0; i < size; i++ )
		{
			blocklights[i].r = (255 << 8) * filterColorRed * filterBrightness;
			blocklights[i].g = (255 << 8) * filterColorGreen * filterBrightness;
			blocklights[i].b = (255 << 8) * filterColorBlue * filterBrightness;
		}
	}
	else if ( r_fullbright.value || !cl.worldmodel->lightdata )
	{
		for ( i = 0; i < size; i++ )
		{
			blocklights[i].r = 255 << 8;
			blocklights[i].g = 255 << 8;
			blocklights[i].b = 255 << 8;
		}
	}
	else
	{
		for ( i = 0; i < size; i++ )
		{
			blocklights[i].r = 0;
			blocklights[i].g = 0;
			blocklights[i].b = 0;
		}
		if ( lightmap )
		{
			for ( maps = 0; maps < MAXLIGHTMAPS && psurf->styles[maps] != 255; maps++ )
			{
				scale = d_lightstylevalue[psurf->styles[maps]];
				psurf->cached_light[maps] = scale;
				for ( i = 0; i < size; i++ )
				{
					blocklights[i].r += lightmap[i].r * scale;
					blocklights[i].g += lightmap[i].g * scale;
					blocklights[i].b += lightmap[i].b * scale;
				}
				lightmap += size;
			}
		}
		if ( psurf->dlightframe == r_framecount )
			R_AddDynamicLights( psurf );
	}

	bl = blocklights;
	switch ( gl_lightmap_format )
	{
	case GL_RGBA:
		stride -= 4 * smax;
		for ( i = 0; i < tmax; i++, dest += stride )
		{
			for ( j = 0; j < smax; j++ )
			{
				for ( k = 0; k < 3; k++ )
				{
					t = ((unsigned int *)bl)[k];
					t = (t * lightscale) >> 14;
					if ( t > 1023 )
						t = 1023;
					dest[k] = lightgammatable[t] >> 2;
				}
				bl++;
				if ( gl_monolights.value )
				{
					dest[3] = 255 - ((76 * dest[0] + 149 * dest[1] + 29 * dest[2]) >> 8);
					dest[0] = dest[1] = dest[2] = 255;
				}
				else
					dest[3] = 255;
				dest += 4;
			}
		}
		break;
	case GL_LUMINANCE:
	case GL_INTENSITY:
		for ( i = 0; i < tmax; i++, dest += stride )
		{
			for ( j = 0; j < smax; j++ )
			{
				t = bl->r;
				bl++;
				t >>= 8;
				if ( t > 255 )
					t = 255;
				dest[j] = 255 - t;
			}
		}
		break;
	default:
		Sys_Error( "Bad lightmap format" );
		break;
	}
}

texture_t *R_TextureAnimation( msurface_t *s )
{
	texture_t *base;
	int reletive;
	int count;
	static int rtable[20][20];
	int tu, tv;
	texture_t *tm2;

	base = s->texinfo->texture;

	if ( !rtable[0][0] )
	{
		for ( tu = 0; tu < 20; ++tu )
			for ( tv = 0; tv < 20; ++tv )
				rtable[tu][tv] = RandomLong( 0, 32767 );
	}
	if ( currententity->curstate.frame && base->alternate_anims )
		base = base->alternate_anims;
	if ( !base->anim_total )
		return base;

	if ( base->name[0] == '-' )
	{
		tm2 = base;
		// The separate check on the selected chain is inferred. Scout folds it away.
		if ( tm2->anim_total )
		{
			tu = (s->texturemins[0] + (tm2->width << 16)) / tm2->width;
			tv = (s->texturemins[1] + (tm2->height << 16)) / tm2->height;
			reletive = rtable[tu % 20][tv % 20] % tm2->anim_total;
			count = 0;
			while ( tm2->anim_min > reletive || tm2->anim_max <= reletive )
			{
				tm2 = tm2->anim_next;
				if ( !tm2 )
					Sys_Error( "R_TextureAnimation: broken cycle" );
				if ( ++count > 100 )
					Sys_Error( "R_TextureAnimation: infinite cycle" );
			}
			return tm2;
		}
	}
	reletive = (int)(cl.time * 10) % base->anim_total;
	count = 0;
	while ( base->anim_min > reletive || base->anim_max <= reletive )
	{
		base = base->anim_next;
		if ( !base )
			Sys_Error( "R_TextureAnimation: broken cycle" );
		if ( ++count > 100 )
			Sys_Error( "R_TextureAnimation: infinite cycle" );
	}
	return base;
}

void GL_DisableMultitexture( void )
{
	if ( mtexenabled )
	{
		qglDisable( GL_TEXTURE_2D );
		GL_SelectTexture( TEXTURE0_SGIS );
		mtexenabled = false;
	}
}

void GL_EnableMultitexture( void )
{
	if ( gl_mtexable )
	{
		GL_SelectTexture( TEXTURE1_SGIS );
		qglEnable( GL_TEXTURE_2D );
		mtexenabled = true;
	}
}

void R_DrawSequentialPoly( msurface_t *s, int face, qboolean cleanUpShaderState )
{
	glpoly_t *p;
	float *v;
	int i;
	texture_t *t;
	glRect_t *theRect;
	int renderDetailTexture;
	int textureMask = 0;

	R_LoadShaders();
	if ( currententity->curstate.rendermode == kRenderTransColor )
	{
		R_UseProgram( 0 );
		GL_DisableMultitexture();
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		qglEnable( GL_BLEND );
		t = R_TextureAnimation( s );
		GL_Bind( t->gl_texturenum );
		qglDisable( GL_TEXTURE_2D );
		DrawGLSolidPoly( s->polys );
		qglEnable( GL_TEXTURE_2D );
		GL_EnableMultitexture();
		return;
	}

	if ( !(s->flags & (SURF_DRAWSKY | SURF_DRAWTURB | SURF_UNDERWATER)) )
	{
		if ( !filterMode )
			R_RenderDynamicLightmaps( s );
		if ( gl_mtexable && (currententity->curstate.rendermode == kRenderNormal ||
			currententity->curstate.rendermode == kRenderTransAlpha) )
		{
			p = s->polys;
			t = R_TextureAnimation( s );
			GL_SelectTexture( TEXTURE0_SGIS );
			GL_Bind( t->gl_texturenum );
			textureMask |= 1;
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			if ( currententity->curstate.rendermode == kRenderTransColor )
			{
				qglDisable( GL_TEXTURE_2D );
				textureMask &= ~1;
			}
			GL_EnableMultitexture();
			if ( filterMode )
			{
				GL_Bind( gl_FilterTexture );
				textureMask |= 2;
			}
			else
			{
				GL_Bind( lightmap_textures[s->lightmaptexturenum] );
				textureMask |= 2;
			}

			i = s->lightmaptexturenum;
			if ( lightmap_modified[i] )
			{
				lightmap_modified[i] = false;
				theRect = &lightmap_rectchange[i];
				qglTexSubImage2D( GL_TEXTURE_2D, 0, 0, theRect->t, BLOCK_WIDTH, theRect->h, gl_lightmap_format,
					GL_UNSIGNED_BYTE, lightmaps + (i * BLOCK_HEIGHT + theRect->t) * BLOCK_WIDTH * lightmap_bytes );
				theRect->l = BLOCK_WIDTH;
				theRect->t = BLOCK_HEIGHT;
				theRect->w = theRect->h = 0;
			}
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			renderDetailTexture = DT_SetRenderState( t->gl_texturenum );
			if ( renderDetailTexture )
				textureMask |= 4;
			float sOffset = 0;
			if ( s->flags & SURF_DRAWTILED )
				sOffset = ScrollOffset( s, currententity );
			R_UseProgram( g_fsWorldProgram[textureMask] );

			if ( s->displaylist.gl_displaylist &&
				(currententity->curstate.rendermode != s->displaylist.rendermode ||
				 s->displaylist.scrolloffset != sOffset ||
				 renderDetailTexture != s->displaylist.renderDetailTexture) )
			{
				glDeleteLists( s->displaylist.gl_displaylist, 1 );
				s->displaylist.gl_displaylist = 0;
			}

			if ( gl_display_lists.value && s->displaylist.gl_displaylist )
				glCallList( s->displaylist.gl_displaylist );
			else
			{
				if ( gl_display_lists.value )
				{
					s->displaylist.gl_displaylist = glGenLists( 1 );
					s->displaylist.rendermode = currententity->curstate.rendermode;
					s->displaylist.scrolloffset = sOffset;
					s->displaylist.renderDetailTexture = renderDetailTexture;
					glNewList( s->displaylist.gl_displaylist, GL_COMPILE_AND_EXECUTE );
				}
				qglBegin( GL_POLYGON );
				for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
				{
					qglMTexCoord2fSGIS( TEXTURE0_SGIS, v[3] + sOffset, v[4] );
					qglMTexCoord2fSGIS( TEXTURE1_SGIS, v[5], v[6] );
					if ( renderDetailTexture )
						DT_SetTextureCoordinates( v[3] + sOffset, v[4] );
					qglVertex3fv( v );
				}
				qglEnd();
				if ( gl_display_lists.value )
					glEndList();
			}

			if ( renderDetailTexture )
			{
				DT_ClearRenderState();
				textureMask &= ~4;
			}
			R_UseProgram( g_fsWorldProgram[textureMask] );
			if ( !gl_texsort && s->pdecals )
			{
				gDecalSurfs[gDecalSurfCount] = s;
				gDecalSurfCount++;
				if ( gDecalSurfCount > 500 )
					Sys_Error( "Too many decal surfaces!\n" );
				if ( currententity->curstate.rendermode == kRenderNormal )
					R_DrawDecals( true );
			}
			if ( cleanUpShaderState )
				R_UseProgram( 0 );
			if ( gl_wireframe.value )
			{
				R_UseProgram( 0 );
				qglDisable( GL_TEXTURE_2D );
				qglColor3f( 1, 1, 1 );
				if ( gl_wireframe.value == 2 )
					qglDisable( GL_DEPTH_TEST );
				qglBegin( GL_LINE_LOOP );
				v = p->verts[0];
				for ( i = 0; i < p->numverts; i++, v += VERTEXSIZE )
					qglVertex3fv( v );
				qglEnd();
				qglEnable( GL_TEXTURE_2D );
				if ( gl_wireframe.value == 2 )
					qglEnable( GL_DEPTH_TEST );
			}
		}
		else
		{
			p = s->polys;
			t = R_TextureAnimation( s );
			GL_DisableMultitexture();
			GL_Bind( t->gl_texturenum );
			textureMask |= 1;
			R_UseProgram( g_fsWorldProgram[textureMask] );
			if ( s->flags & SURF_DRAWTILED )
				DrawGLPolyScroll( s, currententity );
			else
			{
				qglBegin( GL_POLYGON );
				v = p->verts[0];
				for ( i = 0; i < p->numverts; i++, v += VERTEXSIZE )
				{
					qglTexCoord2f( v[3], v[4] );
					qglVertex3fv( v );
				}
				qglEnd();
			}
			if ( !gl_texsort && s->pdecals )
			{
				gDecalSurfs[gDecalSurfCount] = s;
				gDecalSurfCount++;
				if ( gDecalSurfCount > 500 )
					Sys_Error( "Too many decal surfaces!\n" );
				R_DrawDecals( false );
			}
			if ( cleanUpShaderState )
				R_UseProgram( 0 );
			if ( gl_wireframe.value )
			{
				R_UseProgram( 0 );
				qglDisable( GL_TEXTURE_2D );
				qglColor3f( 1, 1, 1 );
				if ( gl_wireframe.value == 2 )
					qglDisable( GL_DEPTH_TEST );
				qglBegin( GL_LINE_LOOP );
				v = p->verts[0];
				for ( i = 0; i < p->numverts; i++, v += VERTEXSIZE )
					qglVertex3fv( v );
				qglEnd();
				qglEnable( GL_TEXTURE_2D );
				if ( gl_wireframe.value == 2 )
					qglEnable( GL_DEPTH_TEST );
			}
			if ( currententity->curstate.rendermode == kRenderNormal )
			{
				R_UseProgram( g_fsWorldProgram[textureMask] );
				if ( filterMode )
					GL_Bind( gl_FilterTexture );
				else
					GL_Bind( lightmap_textures[s->lightmaptexturenum] );
				qglEnable( GL_BLEND );
				qglBegin( GL_POLYGON );
				for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
				{
					qglTexCoord2f( v[5], v[6] );
					qglVertex3fv( v );
				}
				qglEnd();
				qglDisable( GL_BLEND );
				if ( cleanUpShaderState )
					R_UseProgram( 0 );
			}
		}
	}
	else if ( s->flags & SURF_DRAWTURB )
	{
		R_UseProgram( 0 );
		GL_DisableMultitexture();
		GL_Bind( s->texinfo->texture->gl_texturenum );
		EmitWaterPolys( s, face );
	}
}

void R_ReUploadLightmap( msurface_t *fa )
{
	byte *base;
	glRect_t *theRect;
	int smax, tmax;
	lightmap_modified[fa->lightmaptexturenum] = true;
	theRect = &lightmap_rectchange[fa->lightmaptexturenum];
	if ( fa->light_t < theRect->t )
	{
		if ( theRect->h )
			theRect->h += theRect->t - fa->light_t;
		theRect->t = fa->light_t;
	}
	if ( fa->light_s < theRect->l )
	{
		if ( theRect->w )
			theRect->w += theRect->l - fa->light_s;
		theRect->l = fa->light_s;
	}
	smax = (fa->extents[0] >> 4) + 1;
	tmax = (fa->extents[1] >> 4) + 1;
	if ( theRect->w + theRect->l < fa->light_s + smax )
		theRect->w = fa->light_s - theRect->l + smax;
	if ( theRect->h + theRect->t < fa->light_t + tmax )
		theRect->h = fa->light_t - theRect->t + tmax;
	base = lightmaps + fa->lightmaptexturenum * lightmap_bytes * BLOCK_WIDTH * BLOCK_HEIGHT;
	base += (fa->light_t * BLOCK_WIDTH + fa->light_s) * lightmap_bytes;
	R_BuildLightMap( fa, base, BLOCK_WIDTH * lightmap_bytes );
}

void R_ReUploadLightmaps( void )
{
	model_t *m;
	int i, j;
	for ( j = 1; j < MAX_MODELS; j++ )
	{
		m = cl.model_precache[j];
		if ( !m )
			break;
		if ( m->name[0] == '*' || !m->numsurfaces )
			continue;
		m = CL_GetModelByIndex( j );
		for ( i = 0; i < m->numsurfaces; i++ )
		{
			msurface_t *surf = &m->surfaces[i];
			if ( surf->flags & (SURF_DRAWSKY | SURF_DRAWTURB) )
				continue;
			if ( (surf->flags & SURF_DRAWTILED) && (surf->texinfo->flags & TEX_SPECIAL) )
				continue;
			R_ReUploadLightmap( surf );
		}
	}
}

void R_RenderDynamicLightmaps( msurface_t *fa )
{
	int maps;
	c_brush_polys++;
	if ( fa->flags & (SURF_DRAWSKY | SURF_DRAWTURB) )
		return;
	fa->polys->chain = lightmap_polys[fa->lightmaptexturenum];
	lightmap_polys[fa->lightmaptexturenum] = fa->polys;
	for ( maps = 0; maps < MAXLIGHTMAPS && fa->styles[maps] != 255; maps++ )
		if ( d_lightstylevalue[fa->styles[maps]] != fa->cached_light[maps] )
			goto dynamic;
	if ( fa->dlightframe == r_framecount || fa->cached_dlight )
	{
	dynamic:
		if ( r_dynamic.value )
			R_ReUploadLightmap( fa );
	}
}

void DrawGLWaterPoly( glpoly_t *p )
{
	int i;
	float *v;
	vec3_t nv;
	qglBegin( GL_TRIANGLE_FAN );
	for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
	{
		qglTexCoord2f( v[3], v[4] );
		nv[0] = v[0] + 8 * sin( v[1] * 0.05 + realtime ) * sin( v[2] * 0.05 + realtime );
		nv[1] = v[1] + 8 * sin( v[0] * 0.05 + realtime ) * sin( v[2] * 0.05 + realtime );
		nv[2] = v[2];
		qglVertex3fv( nv );
	}
	qglEnd();
}

void DrawGLWaterPolyLightmap( glpoly_t *p )
{
	int i;
	float *v;
	vec3_t nv;
	qglBegin( GL_TRIANGLE_FAN );
	for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
	{
		qglTexCoord2f( v[5], v[6] );
		nv[0] = v[0] + 8 * sin( v[1] * 0.05 + realtime ) * sin( v[2] * 0.05 + realtime );
		nv[1] = v[1] + 8 * sin( v[0] * 0.05 + realtime ) * sin( v[2] * 0.05 + realtime );
		nv[2] = v[2];
		qglVertex3fv( nv );
	}
	qglEnd();
}

void DrawGLPoly( glpoly_t *p )
{
	int i;
	float *v;
	qglBegin( GL_POLYGON );
	for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
	{
		qglTexCoord2f( v[3], v[4] );
		qglVertex3fv( v );
	}
	qglEnd();
}

float ScrollOffset( msurface_t *psurface, cl_entity_t *pEntity )
{
	float speed, sOffset;
	speed = ((pEntity->curstate.rendercolor.g << 8) + pEntity->curstate.rendercolor.b) / 16.0;
	if ( !pEntity->curstate.rendercolor.r )
		speed = -speed;
	sOffset = cl.time * speed * (1.0 / psurface->texinfo->texture->width);
	if ( sOffset < 0 )
		sOffset = fmod( sOffset, -1.0 );
	else
		sOffset = fmod( sOffset, 1.0 );
	return sOffset;
}

void DrawGLPolyScroll( msurface_t *psurface, cl_entity_t *pEntity )
{
	int i;
	float *v;
	float sOffset = ScrollOffset( psurface, pEntity );
	glpoly_t *p = psurface->polys;
	qglBegin( GL_POLYGON );
	for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
	{
		qglTexCoord2f( v[3] + sOffset, v[4] );
		qglVertex3fv( v );
	}
	qglEnd();
}

void DrawGLSolidPoly( glpoly_t *p )
{
	int i;
	float *v;
	qglColor4f( (float)currententity->curstate.rendercolor.r / 256.0, (float)currententity->curstate.rendercolor.g / 256.0,
		(float)currententity->curstate.rendercolor.b / 256.0, r_blend );
	qglBegin( GL_POLYGON );
	for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
		qglVertex3fv( v );
	qglEnd();
	if ( gl_wireframe.value )
	{
		if ( gl_wireframe.value == 2 )
			qglDisable( GL_DEPTH_TEST );
		qglColor3f( 1, 1, 1 );
		qglBegin( GL_LINE_LOOP );
		for ( i = 0, v = p->verts[0]; i < p->numverts; i++, v += VERTEXSIZE )
			qglVertex3fv( v );
		qglEnd();
		if ( gl_wireframe.value == 2 )
			qglEnable( GL_DEPTH_TEST );
	}
}

void R_BlendLightmaps( void )
{
	int i, j;
	glpoly_t *p;
	float *v;

	if ( filterMode || r_fullbright.value || !gl_texsort )
		return;
	qglDepthMask( GL_FALSE );
	if ( gl_lightmap_format == GL_LUMINANCE )
		qglBlendFunc( GL_ZERO, GL_ONE_MINUS_SRC_COLOR );
	else if ( gl_lightmap_format == GL_INTENSITY )
	{
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
		qglColor4f( 0, 0, 0, 1 );
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	}
	else if ( gl_lightmap_format == GL_RGBA && !gl_monolights.value )
	{
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
		if ( gl_overbright.value )
		{
			qglBlendFunc( GL_DST_COLOR, GL_SRC_COLOR );
			qglColor4f( 2.0/3.0, 2.0/3.0, 2.0/3.0, 1 );
		}
		else
			qglBlendFunc( GL_ZERO, GL_SRC_COLOR );
	}
	else
	{
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
		qglColor4f( 0, 0, 0, 1 );
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	}
	if ( !r_lightmap.value )
		qglEnable( GL_BLEND );

	for ( i = 0; i < MAX_LIGHTMAPS; i++ )
	{
		p = lightmap_polys[i];
		if ( !p )
			continue;
		GL_Bind( lightmap_textures[i] );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		if ( lightmap_modified[i] )
		{
			lightmap_modified[i] = false;
			qglTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, BLOCK_WIDTH, BLOCK_HEIGHT, gl_lightmap_format,
				GL_UNSIGNED_BYTE, lightmaps + i * lightmap_bytes * BLOCK_WIDTH * BLOCK_HEIGHT );
		}
		for ( ; p; p = p->chain )
		{
			if ( p->flags & SURF_UNDERWATER )
				DrawGLWaterPolyLightmap( p );
			else if ( p->flags & SURF_DRAWTURB )
			{
				float tempVert[3];
				glpoly_t *wp;

				for ( wp = p; wp; wp = wp->next )
				{
					qglBegin( GL_POLYGON );
					v = wp->verts[0];
					qglColor3f( 1, 1, 1 );
					for ( j = 0; j < wp->numverts; j++, v += VERTEXSIZE )
					{
						qglTexCoord2f( v[5], v[6] );
						tempVert[0] = v[0];
						tempVert[1] = v[1];
						tempVert[2] = v[2] + gl_wateramp.value * turbsin[(int)(cl.time * 160 + tempVert[0] + tempVert[1]) & 255]
							+ 0.8 * gl_wateramp.value * turbsin[(int)(cl.time * 171 + tempVert[0] * 5 - tempVert[1]) & 255];
						qglVertex3fv( tempVert );
					}
					qglEnd();
				}
			}
			else
			{
				qglBegin( GL_POLYGON );
				v = p->verts[0];
				for ( j = 0; j < p->numverts; j++, v += VERTEXSIZE )
				{
					qglTexCoord2f( v[5], v[6] );
					qglVertex3fv( v );
				}
				qglEnd();
			}
		}
	}
	qglDisable( GL_BLEND );
	if ( gl_lightmap_format == GL_LUMINANCE )
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	else if ( gl_lightmap_format == GL_INTENSITY || gl_monolights.value )
	{
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
		qglColor4f( 1, 1, 1, 1 );
	}
	qglDepthMask( GL_TRUE );
}

void R_RenderBrushPoly( msurface_t *fa )
{
	texture_t *t;
	byte *base;
	int maps;

	c_brush_polys++;
	if ( fa->flags & SURF_DRAWSKY )
		return;
	t = R_TextureAnimation( fa );
	GL_Bind( t->gl_texturenum );
	if ( fa->flags & SURF_DRAWTURB )
	{
		EmitWaterPolys( fa, 0 );
		return;
	}
	if ( fa->flags & SURF_UNDERWATER )
		DrawGLWaterPoly( fa->polys );
	else if ( currententity->curstate.rendermode == kRenderTransColor )
	{
		qglDisable( GL_TEXTURE_2D );
		DrawGLSolidPoly( fa->polys );
		qglEnable( GL_TEXTURE_2D );
	}
	else if ( fa->flags & SURF_DRAWTILED )
		DrawGLPolyScroll( fa, currententity );
	else
		DrawGLPoly( fa->polys );

	fa->polys->chain = lightmap_polys[fa->lightmaptexturenum];
	lightmap_polys[fa->lightmaptexturenum] = fa->polys;
	if ( fa->pdecals )
	{
		gDecalSurfs[gDecalSurfCount] = fa;
		gDecalSurfCount++;
		if ( gDecalSurfCount > 500 )
			Sys_Error( "Too many decal surfaces!\n" );
	}
	for ( maps = 0; maps < MAXLIGHTMAPS && fa->styles[maps] != 255; maps++ )
		if ( d_lightstylevalue[fa->styles[maps]] != fa->cached_light[maps] )
			goto dynamic;
	if ( fa->dlightframe == r_framecount || fa->cached_dlight )
	{
	dynamic:
		if ( r_dynamic.value )
		{
			lightmap_modified[fa->lightmaptexturenum] = true;
			base = lightmaps + fa->lightmaptexturenum * lightmap_bytes * BLOCK_WIDTH * BLOCK_HEIGHT;
			base += (fa->light_t * BLOCK_WIDTH + fa->light_s) * lightmap_bytes;
			R_BuildLightMap( fa, base, BLOCK_WIDTH * lightmap_bytes );
		}
	}
}

void R_MirrorChain( msurface_t *s )
{
	if ( mirror )
		return;
	mirror = true;
	mirror_plane = s->plane;
}

void R_DrawWaterChain( msurface_t *pChain )
{
	msurface_t *s;
	if ( !pChain )
		return;
	qglColor4ub( 255, 255, 255, 255 );
	for ( s = pChain; s; s = s->texturechain )
	{
		GL_Bind( s->texinfo->texture->gl_texturenum );
		EmitWaterPolys( s, 0 );
	}
}

void DrawTextureChains( void )
{
	int i;
	msurface_t *s;
	texture_t *t;
	int iSounds = 100;
	currententity = cl_entities;
	if ( !gl_texsort )
	{
		GL_DisableMultitexture();
		if ( skychain )
		{
			R_DrawSkyChain( skychain );
			skychain = NULL;
		}
		if ( waterchain )
		{
			R_DrawWaterChain( waterchain );
			waterchain = NULL;
		}
	}
	for ( i = 0; i < cl.worldmodel->numtextures; i++ )
	{
		t = cl.worldmodel->textures[i];
		if ( !t )
			continue;
		s = t->texturechain;
		if ( !s )
			continue;
		if ( i == skytexturenum )
			R_DrawSkyChain( s );
		else if ( i == mirrortexturenum && r_mirroralpha.value != 1 )
		{
			R_MirrorChain( s );
			continue;
		}
		else
		{
			if ( (s->flags & SURF_DRAWTURB) && r_wateralpha.value != 1 )
				continue;
			for ( ; s; s = s->texturechain )
				R_RenderBrushPoly( s );
		}
		t->texturechain = NULL;
		if ( !iSounds-- )
		{
			S_ExtraUpdate();
			iSounds = 100;
		}
	}
}

void R_SetRenderMode( cl_entity_t *pEntity )
{
	if ( pEntity->curstate.rendermode != kRenderNormal )
	{
		if ( pEntity->curstate.rendermode == kRenderTransColor )
		{
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
			qglTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ALPHA );
		}
		else if ( pEntity->curstate.rendermode == kRenderTransAdd )
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_ONE, GL_ONE );
			qglColor4f( r_blend, r_blend, r_blend, 1 );
			qglDepthMask( GL_FALSE );
		}
		else if ( pEntity->curstate.rendermode == kRenderTransAlpha )
		{
			qglEnable( GL_ALPHA_TEST );
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglColor4f( 1, 1, 1, 1 );
			qglDisable( GL_BLEND );
			qglAlphaFunc( GL_GREATER, gl_alphamin.value );
			return;
		}
		else
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
			qglColor4f( 1, 1, 1, r_blend );
			qglDepthMask( GL_FALSE );
		}
		qglEnable( GL_BLEND );
	}
	else
		qglColor4f( 1, 1, 1, 1 );
}

#if defined(__GNUC__) && __GNUC__ == 5 && __GNUC_MINOR__ == 4 && defined(__i386__) && defined(__ELF__) && defined(__OPTIMIZE__) && !defined(__clang__)
// Inferred Scout calling sequence. The i386 stack slots for the surface
// and its winding are also the layout of this pair. Grouping them lets
// GCC share just the call. The weak reference binds to the existing
// three-argument R_DrawSequentialPoly in this file.
typedef struct
{
	msurface_t *surface;
	int face;
} brushface_t;

_Static_assert( sizeof( brushface_t ) == 8 && __alignof__( brushface_t ) == 4 &&
	sizeof( qboolean ) == 4 && offsetof( brushface_t, face ) == 4,
	"Unexpected i386 brush face layout" );
static void R_DrawOrientedPoly( brushface_t face, qboolean cleanUpShaderState )
	__attribute__((weakref("R_DrawSequentialPoly")));

static inline void R_DrawBrushFace( msurface_t *psurf, int side, qboolean cleanUpShaderState )
{
	R_DrawOrientedPoly( (brushface_t){ psurf, side }, cleanUpShaderState );

	// Three compiler barriers bring the common tail to Scout's five
	// operations. With two, GCC duplicates the call. None emits code.
	__atomic_signal_fence( __ATOMIC_ACQ_REL );
	__atomic_signal_fence( __ATOMIC_ACQ_REL );
	__atomic_signal_fence( __ATOMIC_ACQ_REL );
}
#else
static inline void R_DrawBrushFace( msurface_t *psurf, int side, qboolean cleanUpShaderState )
{
	R_DrawSequentialPoly( psurf, side, cleanUpShaderState );
}
#endif

void R_DrawBrushModel( cl_entity_t *e )
{
	int k;
	vec3_t mins, maxs;
	int i;
	msurface_t *psurf;
	float dot;
	mplane_t *pplane;
	model_t *clmodel;
	qboolean rotated;

	currententity = e;
	currenttexture = -1;
	clmodel = e->model;
	if ( e->angles[0] || e->angles[1] || e->angles[2] )
	{
		rotated = true;
		for ( i = 0; i < 3; i++ )
		{
			mins[i] = e->origin[i] - clmodel->radius;
			maxs[i] = e->origin[i] + clmodel->radius;
		}
	}
	else
	{
		rotated = false;
		VectorAdd( e->origin, clmodel->mins, mins );
		VectorAdd( e->origin, clmodel->maxs, maxs );
	}
	if ( R_CullBox( mins, maxs ) )
		return;
	qglColor3f( 1, 1, 1 );
	Q_memset( lightmap_polys, 0, sizeof( lightmap_polys ) );
	VectorSubtract( r_refdef.vieworg, e->origin, modelorg );
	if ( rotated )
	{
		vec3_t temp;
		vec3_t forward, right, up;

		VectorCopy( modelorg, temp );
		AngleVectors( e->angles, forward, right, up );
		modelorg[0] = DotProduct( temp, forward );
		modelorg[1] = -DotProduct( temp, right );
		modelorg[2] = DotProduct( temp, up );
	}
	psurf = clmodel->surfaces + clmodel->firstmodelsurface;
	if ( clmodel->firstmodelsurface && !gl_flashblend.value )
	{
		for ( k = 0; k < MAX_DLIGHTS; k++ )
		{
			vec3_t saveOrigin;
			if ( cl_dlights[k].die < cl.time || !cl_dlights[k].radius )
				continue;
			VectorCopy( cl_dlights[k].origin, saveOrigin );
			VectorSubtract( cl_dlights[k].origin, e->origin, cl_dlights[k].origin );
			R_MarkLights( &cl_dlights[k], 1U << k, clmodel->nodes + clmodel->hulls[0].firstclipnode );
			VectorCopy( saveOrigin, cl_dlights[k].origin );
		}
	}

	qglPushMatrix();
	R_RotateForEntity( e->origin, e );
	bool cleanUpShaderState = !gl_reduce_shader_changes.value;
	R_SetRenderMode( e );
	for ( i = 0; i < clmodel->nummodelsurfaces; ++i, ++psurf )
	{
		pplane = psurf->plane;
		if ( psurf->flags & SURF_DRAWTURB )
		{
			if ( pplane->type != PLANE_Z && !gl_watersides.value )
				continue;
			if ( mins[2] + 1 >= pplane->dist )
				continue;
		}
		dot = DotProduct( modelorg, pplane->normal ) - pplane->dist;
		if ( ((psurf->flags & SURF_PLANEBACK) && dot < -BACKFACE_EPSILON) ||
			 (!(psurf->flags & SURF_PLANEBACK) && dot > BACKFACE_EPSILON) )
		{
			if ( gl_texsort )
			{
				R_UseProgram( 0 );
				R_RenderBrushPoly( psurf );
			}
			else
			{
				R_SetRenderMode( e );
				R_DrawBrushFace( psurf, 0, cleanUpShaderState );
			}
		}
		else if ( psurf->flags & SURF_DRAWTURB )
		{
			R_SetRenderMode( e );
			R_DrawBrushFace( psurf, 1, cleanUpShaderState );
		}
	}
	R_UseProgram( 0 );
	if ( currententity->curstate.rendermode != kRenderNormal )
	{
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
		qglDisable( GL_BLEND );
	}
	if ( gl_texsort || currententity->curstate.rendermode == kRenderTransColor )
	{
		if ( currententity->curstate.rendermode != kRenderTransAlpha )
		{
			R_DrawDecals( false );
			if ( currententity->curstate.rendermode == kRenderNormal )
				R_BlendLightmaps();
		}
		else if ( gl_lightholes.value )
		{
			qglDepthFunc( GL_EQUAL );
			R_BlendLightmaps();
			if ( !gl_ztrick.value || gldepthmin < 0.5 )
				qglDepthFunc( GL_LEQUAL );
			else
				qglDepthFunc( GL_GEQUAL );
		}
	}
	qglPopMatrix();
	qglDepthMask( GL_TRUE );
	qglDisable( GL_ALPHA_TEST );
	qglAlphaFunc( GL_NOTEQUAL, 0 );
	qglDisable( GL_BLEND );
}

void R_RecursiveWorldNode( mnode_t *node, qboolean cleanUpShaderState )
{
	int c, side;
	mplane_t *plane;
	msurface_t *surf, **mark;
	mleaf_t *pleaf;
	double dot;

	if ( node->contents == CONTENTS_SOLID )
		return;
	if ( node->visframe != r_visframecount )
		return;
	if ( R_CullBox( node->minmaxs, node->minmaxs + 3 ) )
		return;

	if ( node->contents < 0 )
	{
		pleaf = (mleaf_t *)node;
		mark = pleaf->firstmarksurface;
		c = pleaf->nummarksurfaces;
		if ( c )
		{
			do
			{
				(*mark)->visframe = r_framecount;
				mark++;
			} while ( --c );
		}
		if ( pleaf->efrags )
			R_StoreEfrags( &pleaf->efrags );
		return;
	}

	plane = node->plane;
	switch ( plane->type )
	{
	case PLANE_X:
		dot = modelorg[0] - plane->dist;
		break;
	case PLANE_Y:
		dot = modelorg[1] - plane->dist;
		break;
	case PLANE_Z:
		dot = modelorg[2] - plane->dist;
		break;
	default:
		dot = DotProduct( modelorg, plane->normal ) - plane->dist;
		break;
	}
	if ( dot >= 0 )
		side = 0;
	else
		side = 1;
	R_RecursiveWorldNode( node->children[side], cleanUpShaderState );

	c = node->numsurfaces;
	if ( c )
	{
		surf = cl.worldmodel->surfaces + node->firstsurface;
		if ( dot < -BACKFACE_EPSILON )
			side = 1;
		else if ( dot > BACKFACE_EPSILON )
			side = 0;
		for ( ; c; c--, surf++ )
		{
			if ( surf->visframe != r_framecount )
				continue;
			if ( !(surf->flags & SURF_UNDERWATER) && ((dot < 0) ^ !!(surf->flags & SURF_PLANEBACK)) )
				continue;
			if ( gl_texsort )
			{
				if ( mirror && surf->texinfo->texture == cl.worldmodel->textures[mirrortexturenum] )
					continue;
				surf->texturechain = surf->texinfo->texture->texturechain;
				surf->texinfo->texture->texturechain = surf;
			}
			else if ( surf->flags & SURF_DRAWSKY )
			{
				surf->texturechain = skychain;
				skychain = surf;
			}
			else if ( surf->flags & SURF_DRAWTURB )
			{
				surf->texturechain = waterchain;
				waterchain = surf;
			}
			else
				R_DrawSequentialPoly( surf, 0, cleanUpShaderState );
		}
	}
	R_RecursiveWorldNode( node->children[!side], cleanUpShaderState );
}

void R_DrawWorld( void )
{
	cl_entity_t ent;
	Q_memset( &ent, 0, sizeof( ent ) );
	ent.model = cl.worldmodel;
	currenttexture = -1;
	VectorCopy( r_refdef.vieworg, modelorg );
	ent.curstate.rendercolor.r = gWaterColor.r;
	ent.curstate.rendercolor.g = gWaterColor.g;
	ent.curstate.rendercolor.b = gWaterColor.b;
	currententity = &ent;
	qglColor3f( 1, 1, 1 );
	Q_memset( lightmap_polys, 0, sizeof( lightmap_polys ) );
	R_ClearSkyBox();
	if ( wasUsingShaders != R_UsingShaders() )
	{
		R_ReUploadLightmaps();
		wasUsingShaders = R_UsingShaders();
	}

	if ( !gl_texsort )
	{
		if ( gl_lightmap_format == GL_LUMINANCE )
			qglBlendFunc( GL_ZERO, GL_ONE_MINUS_SRC_COLOR );
		else if ( gl_lightmap_format == GL_INTENSITY )
		{
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
			qglColor4f( 0, 0, 0, 1 );
			qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		}
		else if ( gl_lightmap_format == GL_RGBA )
			qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	}
	gDecalSurfCount = 0;
	bool cleanUpShaderState = !gl_reduce_shader_changes.value;
	R_RecursiveWorldNode( cl.worldmodel->nodes, cleanUpShaderState );
	R_UseProgram( 0 );
	gDecalSurfCount = 0;
	DrawTextureChains();
	S_ExtraUpdate();
	if ( !CL_IsDevOverviewMode() )
	{
		R_DrawDecals( false );
		R_BlendLightmaps();
	}
}

void R_MarkLeaves( void )
{
	byte *vis;
	mnode_t *node;
	int i;
	byte solid[4096];
	if ( r_oldviewleaf == r_viewleaf && !r_novis.value )
		return;
	if ( mirror )
		return;
	r_visframecount++;
	r_oldviewleaf = r_viewleaf;
	if ( r_novis.value )
	{
		Q_memset( solid, 0xff, (cl.worldmodel->numleafs + 7) >> 3 );
		vis = solid;
	}
	else
		vis = Mod_LeafPVS( r_viewleaf, cl.worldmodel );
	for ( i = 0; i < cl.worldmodel->numleafs; i++ )
	{
		if ( vis[i >> 3] & (1 << (i & 7)) )
		{
			node = (mnode_t *)&cl.worldmodel->leafs[i+1];
			do
			{
				if ( node->visframe == r_visframecount )
					break;
				node->visframe = r_visframecount;
				node = node->parent;
			} while ( node );
		}
	}
}

int AllocBlock( int w, int h, int *x, int *y )
{
	int i, j, best, best2, texnum;
	for ( texnum = 0; texnum < MAX_LIGHTMAPS; texnum++ )
	{
		best = BLOCK_HEIGHT;
		for ( i = 0; i < BLOCK_WIDTH - w; i++ )
		{
			best2 = 0;
			for ( j = 0; j < w; j++ )
			{
				if ( allocated[texnum][i+j] >= best )
					break;
				if ( allocated[(unsigned)texnum][i+j] > best2 )
					best2 = allocated[texnum][i+j];
			}
			if ( j == w )
			{
				*x = i;
				*y = best = best2;
			}
		}
		if ( best + h > BLOCK_HEIGHT )
			continue;
		for ( i = 0; i < w; i++ )
			allocated[texnum][*x+i] = best + h;
		return texnum;
	}
	Sys_Error( "AllocBlock: full" );
	return 0;
}

void BuildSurfaceDisplayList( msurface_t *fa )
{
	int i, lindex, lnumverts;
	medge_t *pedges, *r_pedge;
	int vertpage = 0;
	float *vec;
	float s, t;
	glpoly_t *poly;

	pedges = currentmodel->edges;
	lnumverts = fa->numedges;
	poly = Hunk_Alloc( sizeof( glpoly_t ) + (lnumverts - 4) * VERTEXSIZE * sizeof( float ) );
	poly->next = fa->polys;
	poly->flags = fa->flags;
	fa->polys = poly;
	poly->numverts = lnumverts;
	for ( i = 0; i < lnumverts; ++i )
	{
		lindex = currentmodel->surfedges[fa->firstedge + i];
		if ( lindex > 0 )
		{
			r_pedge = &pedges[lindex];
			vec = r_pcurrentvertbase[r_pedge->v[0]].position;
		}
		else
		{
			r_pedge = &pedges[-lindex];
			vec = r_pcurrentvertbase[r_pedge->v[1]].position;
		}
		s = DotProduct( vec, fa->texinfo->vecs[0] ) + fa->texinfo->vecs[0][3];
		s /= fa->texinfo->texture->width;
		t = DotProduct( vec, fa->texinfo->vecs[1] ) + fa->texinfo->vecs[1][3];
		t /= fa->texinfo->texture->height;
		VectorCopy( vec, poly->verts[i] );
		poly->verts[i][3] = s;
		poly->verts[i][4] = t;

		s = DotProduct( vec, fa->texinfo->vecs[0] ) + fa->texinfo->vecs[0][3];
		s -= fa->texturemins[0];
		s += fa->light_s * 16;
		s += 8;
		s /= BLOCK_WIDTH * 16;
		t = DotProduct( vec, fa->texinfo->vecs[1] ) + fa->texinfo->vecs[1][3];
		t -= fa->texturemins[1];
		t += fa->light_t * 16;
		t += 8;
		t /= BLOCK_HEIGHT * 16;
		poly->verts[i][5] = s;
		poly->verts[i][6] = t;
	}

	if ( !gl_keeptjunctions.value && !(fa->flags & SURF_UNDERWATER) )
	{
		for ( i = 0; i < lnumverts; i++ )
		{
			vec3_t v1, v2;
			float *prev, *thisPoint, *next;

			prev = poly->verts[(i + lnumverts - 1) % lnumverts];
			thisPoint = poly->verts[i];
			next = poly->verts[(i + 1) % lnumverts];
			VectorSubtract( thisPoint, prev, v1 );
			VectorNormalize( v1 );
			VectorSubtract( next, prev, v2 );
			VectorNormalize( v2 );
			if ( fabs( v1[0] - v2[0] ) <= 0.001 && fabs( v1[1] - v2[1] ) <= 0.001 && fabs( v1[2] - v2[2] ) <= 0.001 )
			{
				int j;
				for ( j = i + 1; j < lnumverts; ++j )
				{
					int k;
					for ( k = 0; k < VERTEXSIZE; k++ )
						poly->verts[j-1][k] = poly->verts[j][k];
				}
				lnumverts--;
				nColinElim++;
				i--;
			}
		}
	}
	poly->numverts = lnumverts;
}

void GL_CreateSurfaceLightmap( msurface_t *surf )
{
	int smax, tmax;
	byte *base;
	if ( surf->flags & (SURF_DRAWSKY | SURF_DRAWTURB) )
		return;
	if ( (surf->flags & SURF_DRAWTILED) && (surf->texinfo->flags & TEX_SPECIAL) )
		return;
	smax = (surf->extents[0] >> 4) + 1;
	tmax = (surf->extents[1] >> 4) + 1;
	surf->lightmaptexturenum = AllocBlock( smax, tmax, &surf->light_s, &surf->light_t );
	base = lightmaps + surf->lightmaptexturenum * lightmap_bytes * BLOCK_WIDTH * BLOCK_HEIGHT;
	base += (surf->light_t * BLOCK_WIDTH + surf->light_s) * lightmap_bytes;
	R_BuildLightMap( surf, base, BLOCK_WIDTH * lightmap_bytes );
}

// Keep the brush model and its vertex base together for the surface walk.
static inline model_t *R_SetLightmapModel( int index )
{
	model_t *m = CL_GetModelByIndex( index );
	r_pcurrentvertbase = m->vertexes;
	currentmodel = m;
	return m;
}

void GL_BuildLightmaps( void )
{
	int i, j;
	model_t *m;
	R_LoadShaders();
	wasUsingShaders = R_UsingShaders();
	// Inferred safeguard. R_UsingShaders already returns false when
	// the shader entry points are missing. Scout folds the extra test.
	if ( !g_bHasShaderFunctions )
		wasUsingShaders = false;
	Q_memset( allocated, 0, sizeof( allocated ) );
	r_framecount = 1;
	if ( !lightmap_textures[0] )
		for ( i = 0; i < MAX_LIGHTMAPS; i++ )
			lightmap_textures[i] = GL_GenTexture();
	gl_lightmap_format = GL_RGBA;
	lightmap_bytes = 4;
	lightmap_used = gl_lightmap_format;
	for ( j = 1; j < MAX_MODELS; j++ )
	{
		m = cl.model_precache[j];
		if ( !m )
			break;
		if ( m->name[0] == '*' )
			continue;
		if ( !m->numsurfaces )
			continue;
		m = R_SetLightmapModel( j );
		for ( i = 0; i < m->numsurfaces; i++ )
		{
			msurface_t *surface = &m->surfaces[i];
			GL_CreateSurfaceLightmap( surface );
			if ( !(surface->flags & SURF_DRAWTURB) && !surface->polys )
				BuildSurfaceDisplayList( surface );
		}
	}
	if ( !gl_texsort )
		GL_SelectTexture( TEXTURE1_SGIS );
	for ( i = 0; i < MAX_LIGHTMAPS; i++ )
	{
		if ( !allocated[i][0] )
			break;
		lightmap_modified[i] = false;
		GL_Bind( lightmap_textures[i] );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		qglPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
		qglTexImage2D( GL_TEXTURE_2D, 0, lightmap_used, BLOCK_WIDTH, BLOCK_HEIGHT, 0, gl_lightmap_format,
			GL_UNSIGNED_BYTE, lightmaps + i * BLOCK_WIDTH * BLOCK_HEIGHT * lightmap_bytes );
	}
	if ( !gl_texsort )
		GL_SelectTexture( TEXTURE0_SGIS );
}

void R_DecalInit( void )
{
	int i;
	Q_memset( gDecalPool, 0, sizeof( gDecalPool ) );
	gDecalCount = 0;
	for ( i = 0; i < DECAL_CACHE_SIZE; i++ )
		gDecalCache[i].decalIndex = -1;
}

int R_DecalIndex( decal_t *pdecal )
{
	return pdecal - gDecalPool;
}

int R_DecalCacheIndex( int index )
{
	return index & (DECAL_CACHE_SIZE - 1);
}

decalcache_t *R_DecalCacheSlot( int decalIndex )
{
	int cacheIndex = decalIndex & (DECAL_CACHE_SIZE - 1);
	return &gDecalCache[cacheIndex];
}

void R_DecalCacheClear( decal_t *pdecal )
{
	int index = R_DecalIndex( pdecal );
	decalcache_t *pCache = R_DecalCacheSlot( index );
	if ( pCache->decalIndex == index )
		pCache->decalIndex = -1;
}

void R_DecalUnlink( decal_t *pdecal )
{
	decal_t *tmp;
	R_DecalCacheClear( pdecal );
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
		pDecal = &gDecalPool[i];
		if ( pDecal->texture == textureIndex )
		{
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

void R_DecalNode( mnode_t *node, float flScale )
{
	mplane_t *splitplane;
	float dist;

	if ( !node || node->contents < 0 )
		return;
	splitplane = node->plane;
	dist = DotProduct( gDecalPos, splitplane->normal ) - splitplane->dist;
	if ( dist > gDecalSize )
	{
		R_DecalNode( node->children[0], flScale );
		return;
	}
	if ( dist < -gDecalSize )
	{
		R_DecalNode( node->children[1], flScale );
		return;
	}

	if ( dist < 4 && dist > -4 )
	{
		int w, h;
		float s, t, scale;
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
			if ( (surf->flags & 0x100) && (gDecalFlags & FDECAL_CUSTOM) )
				continue;
			tex = surf->texinfo;
			scale = flScale == -1 ? Length( tex->vecs[0] ) : flScale;
			if ( !scale )
				continue;
			s = DotProduct( gDecalPos, tex->vecs[0] ) + tex->vecs[0][3] - surf->texturemins[0];
			t = DotProduct( gDecalPos, tex->vecs[1] ) + tex->vecs[1][3] - surf->texturemins[1];
			w = gDecalTexture->width * scale;
			h = gDecalTexture->height * scale;
			s -= w * 0.5;
			t -= h * 0.5;
			if ( s <= -w || t <= -h || s > surf->extents[0] + w || t > surf->extents[1] + h )
				continue;

			scale = 1.0 / scale;
			s = (s + surf->texturemins[0]) / tex->texture->width;
			t = (t + surf->texturemins[1]) / tex->texture->height;
			if ( gDecalFlags & (FDECAL_CUSTOM | FDECAL_MANAGED) )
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
	R_DecalNode( node->children[0], flScale );
	R_DecalNode( node->children[1], flScale );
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
	if ( cl.worldmodel )
	{
		for ( i = 0; i < MAX_DECAL_POOL; ++i )
		{
			if ( !gDecalPool[i].psurface || (gDecalPool[i].flags & (FDECAL_CUSTOM | FDECAL_MANAGED)) )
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
	}
	qsort( pList, total, sizeof( DECALLIST ), (int (*)(const void *, const void *))DecalDepthCompare );
	return total;
}

int R_DecalUnProject( decal_t *pdecal, vec_t *position )
{
	float s, t, scale, inverseScale;
	mtexinfo_t *pTexinfo;
	texture_t *ptexture;
	int entityIndex;

	if ( !pdecal || !pdecal->psurface )
		return -1;
	s = pdecal->dx;
	t = pdecal->dy;
	pTexinfo = pdecal->psurface->texinfo;
	s = pTexinfo->texture->width * s - pdecal->psurface->texturemins[0];
	t = pTexinfo->texture->height * t - pdecal->psurface->texturemins[1];
	scale = Length( pTexinfo->vecs[0] ) * 0.5;
	ptexture = Draw_DecalTexture( pdecal->texture );
	s = s + ptexture->width * scale + pdecal->psurface->texturemins[0] - pTexinfo->vecs[0][3];
	t = t + ptexture->height * scale + pdecal->psurface->texturemins[1] - pTexinfo->vecs[1][3];

	// The original assumes a nonzero texture axis on projected surfaces.
	scale = fabs( Length( pTexinfo->vecs[0] ) );
	if ( scale )
	{
		inverseScale = 1.0 / scale;
		inverseScale *= inverseScale;
	}
	VectorScale( pTexinfo->vecs[0], s * inverseScale, position );
	VectorMA( position, t * inverseScale, pTexinfo->vecs[1], position );
	VectorMA( position, pdecal->psurface->plane->dist, pdecal->psurface->plane->normal, position );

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

void R_DecalShoot_( texture_t *ptexture, int index, int entity, int modelIndex, vec_t *position, int flags, float flScale )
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
	gDecalTexture = ptexture;
	gDecalIndex = index;
	if ( !(flags & FDECAL_CUSTOM) )
		flags |= FDECAL_CLIPTEST;
	gDecalFlags = flags;
	gDecalEntity = entity;
	gDecalSize = ptexture->width >> 1;
	gDecalAppliedScale = -1;
	if ( gDecalSize < (int)(ptexture->height >> 1) )
		gDecalSize = ptexture->height >> 1;
	if ( strstr( ptexture->name, "}z_" ) )
		R_DecalNode( pnodes, RandomFloat( 0.1, 0.15 ) );
	else if ( flScale != 1 )
		R_DecalNode( pnodes, flScale );
	else
		R_DecalNode( pnodes, -1 );
}

void R_DecalShoot( int textureIndex, int entity, int modelIndex, vec_t *position, int flags )
{
	texture_t *ptexture = Draw_DecalTexture( textureIndex );
	R_DecalShoot_( ptexture, textureIndex, entity, modelIndex, position, flags, 1 );
}

void R_DecalShootScaled( int textureIndex, int entity, int modelIndex, vec_t *position, int flags, float flScale )
{
	texture_t *ptexture = Draw_DecalTexture( textureIndex );
	R_DecalShoot_( ptexture, textureIndex, entity, modelIndex, position, flags, flScale );
}

void R_FireCustomDecal( int textureIndex, int entity, int modelIndex, vec_t *position, int flags, float scale )
{
	texture_t *ptexture = Draw_DecalTexture( textureIndex );
	mnode_t *pnodes;
	cl_entity_t *pent;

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
	gDecalTexture = ptexture;
	gDecalIndex = textureIndex;
	if ( !(flags & FDECAL_CUSTOM) )
		flags |= FDECAL_CLIPTEST;
	gDecalFlags = flags;
	gDecalEntity = entity;
	gDecalSize = ptexture->width >> 1;
	if ( gDecalSize < (int)(ptexture->height >> 1) )
		gDecalSize = ptexture->height >> 1;
	R_DecalNode( pnodes, scale );
}

void R_CustomDecalShoot( texture_t *ptexture, int playernum, int entity, int modelIndex, vec_t *position, int flags )
{
	int plindex = -1 - playernum;
	R_DecalShoot_( ptexture, plindex, entity, modelIndex, position, flags, 1 );
}

decal_t *R_DecalIntersect( msurface_t *psurf, int *pcount, float x, float y )
{
	decal_t *plist, *plast = NULL;
	int dist, lastDist = 65535, dx, dy;
	texture_t *ptexture;
	float w, h, maxWidth;
	qboolean bPermanent;

	*pcount = 0;
	w = psurf->texinfo->texture->width;
	h = psurf->texinfo->texture->height;
	plist = psurf->pdecals;
	x = x * w + (gDecalTexture->width >> 1);
	y = y * h + (gDecalTexture->height >> 1);
	maxWidth = gDecalTexture->width * 1.5;
	for ( ; plist; plist = plist->pnext )
	{
		ptexture = Draw_DecalTexture( plist->texture );
		bPermanent = plist->flags & (FDECAL_PERMANENT | FDECAL_MANAGED);
		if ( bPermanent || !(ptexture->width <= maxWidth) )
			continue;
		dx = abs( (int)(x - (plist->dx * w + (ptexture->width >> 1))) );
		dy = abs( (int)(y - (plist->dy * h + (ptexture->height >> 1))) );
		if ( dx < dy )
			dist = dy + dx * 0.5;
		else
			dist = dx + dy * 0.5;
		if ( dist * plist->scale < 8 )
		{
			(*pcount)++;
			if ( !plast || dist <= lastDist )
			{
				lastDist = dist;
				plast = plist;
			}
		}
	}
	return plast;
}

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

void R_DecalCreate( msurface_t *psurface, int textureIndex, float scale, float x, float y )
{
	decal_t *pdecal, *pold;
	int count;
	pold = R_DecalIntersect( psurface, &count, x, y );
	// Ordinary callers check r_decals before projecting onto a surface.
	if ( count <= 3 )
		pold = NULL;
	pdecal = R_DecalAlloc( pold );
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

int Inside( float *vert, int edge )
{
	switch ( edge )
	{
	case 0:
		if ( vert[3] > 0 )
			return 1;
		return 0;
	case 1:
		if ( vert[3] < 1 )
			return 1;
		return 0;
	case 2:
		if ( vert[4] > 0 )
			return 1;
		return 0;
	case 3:
		if ( vert[4] < 1 )
			return 1;
		return 0;
	}
	return 0;
}

void Intersect( float *one, float *two, int edge, float *out )
{
	float t;
	if ( edge < 2 )
	{
		if ( edge == 0 )
		{
			t = one[3] / (one[3] - two[3]);
			out[3] = 0;
		}
		else
		{
			t = (one[3] - 1.0) / (one[3] - two[3]);
			out[3] = 1;
		}
		out[4] = one[4] + t * (two[4] - one[4]);
	}
	else
	{
		if ( edge == 2 )
		{
			t = one[4] / (one[4] - two[4]);
			out[4] = 0;
		}
		else
		{
			t = (one[4] - 1.0) / (one[4] - two[4]);
			out[4] = 1;
		}
		out[3] = one[3] + t * (two[3] - one[3]);
	}
	out[0] = one[0] + t * (two[0] - one[0]);
	out[1] = one[1] + t * (two[1] - one[1]);
	out[2] = one[2] + t * (two[2] - one[2]);
}

int SHClip( float *vert, int vertCount, float *out, int edge )
{
	int j, outCount;
	float *s, *p;

	outCount = 0;
	// An empty pass has no previous vertex. Only use the address inside the loop.
	s = (float *)((uintptr_t)vert + (vertCount - 1) * VERTEXSIZE * sizeof( *vert ));
	for ( j = 0; j < vertCount; j++ )
	{
		p = vert + j * VERTEXSIZE;
		if ( Inside( p, edge ) )
		{
			if ( Inside( s, edge ) )
			{
				Q_memcpy( out, p, VERTEXSIZE * sizeof( float ) );
				outCount++;
				out += VERTEXSIZE;
			}
			else
			{
				Intersect( s, p, edge, out );
				out += VERTEXSIZE;
				outCount++;
				Q_memcpy( out, p, VERTEXSIZE * sizeof( float ) );
				outCount++;
				out += VERTEXSIZE;
			}
		}
		else if ( Inside( s, edge ) )
		{
			Intersect( p, s, edge, out );
			out += VERTEXSIZE;
			outCount++;
		}
		s = p;
	}
	return outCount;
}

void R_DecalVertsLight( float *v, msurface_t *psurf, int vertCount )
{
	int j;
	float s, t;
	for ( j = 0; j < vertCount; j++, v += VERTEXSIZE )
	{
		s = DotProduct( v, psurf->texinfo->vecs[0] ) + psurf->texinfo->vecs[0][3];
		s -= psurf->texturemins[0];
		s += psurf->light_s * 16;
		s += 8;
		s /= BLOCK_WIDTH * 16;
		t = DotProduct( v, psurf->texinfo->vecs[1] ) + psurf->texinfo->vecs[1][3];
		t -= psurf->texturemins[1];
		t += psurf->light_t * 16;
		t += 8;
		t /= BLOCK_HEIGHT * 16;
		v[5] = s;
		v[6] = t;
	}
}

float *R_DecalVertsClip( float *poutVerts, decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount )
{
	float *v;
	float scalex, scaley;
	int j, outCount;

	scalex = psurf->texinfo->texture->width * pdecal->scale / ptexture->width;
	scaley = psurf->texinfo->texture->height * pdecal->scale / ptexture->height;
	if ( !poutVerts )
		poutVerts = vert[0];
	for ( j = 0, v = psurf->polys->verts[0]; j < psurf->polys->numverts; j++, v += VERTEXSIZE )
	{
		VectorCopy( v, vert[j] );
		vert[j][3] = (v[3] - pdecal->dx) * scalex;
		vert[j][4] = (v[4] - pdecal->dy) * scaley;
		if ( pdecal->flags & FDECAL_FLIPX )
			vert[j][3] = 1 - vert[j][3];
		if ( pdecal->flags & FDECAL_FLIPY )
			vert[j][4] = 1 - vert[j][4];
	}
	outCount = SHClip( vert[0], psurf->polys->numverts, outvert[0], 0 );
	outCount = SHClip( outvert[0], outCount, vert[0], 1 );
	outCount = SHClip( vert[0], outCount, outvert[0], 2 );
	outCount = SHClip( outvert[0], outCount, poutVerts, 3 );
	if ( outCount && (pdecal->flags & FDECAL_CLIPTEST) )
	{
		pdecal->flags &= ~FDECAL_CLIPTEST;
		if ( outCount == 4 )
		{
			int clipped = 0;
			for ( j = 0, v = poutVerts; j < outCount && !clipped; ++j, v += VERTEXSIZE )
			{
				float s, t;
				s = v[3];
				t = v[4];
				if ( (s != 0 && s != 1) || (t != 0 && t != 1) )
				{
					clipped = 1;
				}
			}
			if ( !clipped )
				pdecal->flags |= FDECAL_NOCLIP;
		}
	}
	*pvertCount = outCount;
	return poutVerts;
}

float *R_DecalVertsNoclip( decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, qboolean bMultitexture )
{
	float *vlist;
	decalcache_t *pCache;
	int decalIndex, outCount;
	decalIndex = R_DecalIndex( pdecal );
	pCache = R_DecalCacheSlot( decalIndex );
	if ( pCache->decalIndex == decalIndex )
		return pCache->decalVert[0];
	pCache->decalIndex = decalIndex;
	vlist = R_DecalVertsClip( pCache->decalVert[0], pdecal, psurf, ptexture, &outCount );
	if ( bMultitexture )
		R_DecalVertsLight( vlist, psurf, 4 );
	return vlist;
}

void R_DecalPoly( float *v, texture_t *ptexture, msurface_t *psurf, int vertCount )
{
	int j;
	GL_Bind( ptexture->gl_texturenum );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	qglBegin( GL_POLYGON );
	for ( j = 0; j < vertCount; j++, v += VERTEXSIZE )
	{
		qglTexCoord2f( v[3], v[4] );
		qglVertex3fv( v );
	}
	qglEnd();
}

void R_DecalMPoly( float *v, texture_t *ptexture, msurface_t *psurf, int vertCount )
{
	int j;
	GL_SelectTexture( TEXTURE0_SGIS );
	GL_Bind( ptexture->gl_texturenum );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	GL_EnableMultitexture();
	GL_Bind( lightmap_textures[psurf->lightmaptexturenum] );
	qglBegin( GL_POLYGON );
	for ( j = 0; j < vertCount; j++, v += VERTEXSIZE )
	{
		qglMTexCoord2fSGIS( TEXTURE0_SGIS, v[3], v[4] );
		qglMTexCoord2fSGIS( TEXTURE1_SGIS, v[5], v[6] );
		qglVertex3fv( v );
	}
	qglEnd();
}

void R_DrawDecals( qboolean bMultitexture )
{
	decal_t *plist;
	int i, outCount;
	texture_t *ptexture;
	msurface_t *psurf;
	float *v;
	if ( !gDecalSurfCount )
		return;
	qglEnable( GL_BLEND );
	qglEnable( GL_ALPHA_TEST );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	qglDepthMask( GL_FALSE );
	if ( gl_polyoffset.value )
	{
		qglEnable( GL_POLYGON_OFFSET_FILL );
		if ( !gl_ztrick.value || gldepthmin < 0.5 )
			qglPolygonOffset( -1, -gl_polyoffset.value );
		else
			qglPolygonOffset( 1, gl_polyoffset.value );
	}

	for ( i = 0; i < gDecalSurfCount; i++ )
	{
		psurf = gDecalSurfs[i];
		for ( plist = psurf->pdecals; plist; plist = plist->pnext )
		{
			ptexture = Draw_DecalTexture( plist->texture );
			if ( !(plist->flags & FDECAL_NOCLIP) )
			{
				v = R_DecalVertsClip( NULL, plist, psurf, ptexture, &outCount );
				if ( outCount && bMultitexture )
					R_DecalVertsLight( v, psurf, outCount );
			}
			if ( plist->flags & FDECAL_NOCLIP )
			{
				v = R_DecalVertsNoclip( plist, psurf, ptexture, bMultitexture );
				outCount = 4;
			}
			if ( outCount )
			{
				if ( bMultitexture )
					R_DecalMPoly( v, ptexture, psurf, outCount );
				else
					R_DecalPoly( v, ptexture, psurf, outCount );
			}
		}
	}
	if ( gl_polyoffset.value )
		qglDisable( GL_POLYGON_OFFSET_FILL );
	qglDisable( GL_ALPHA_TEST );
	qglDisable( GL_BLEND );
	qglDepthMask( GL_TRUE );
	gDecalSurfCount = 0;
}

// The software renderer clears its surface cache here. The hardware
// surface has no cache slots and the original emits no invalidation code.
static void R_InvalidateSurface( msurface_t *surface )
{
}
