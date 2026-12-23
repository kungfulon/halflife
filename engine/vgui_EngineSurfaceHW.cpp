#include <algorithm>
#include "../common/compiler.h"
#include <SDL2/SDL.h>
#include "quakedef.h"
#include "port.h"
#include "GLQUAKE.H"
#include "ivideomode.h"
#include "vgui_EngineSurface.h"
#include "utlrbtree.h"

// The legacy surface uses the VGUI 1 namespace for this vertex type.
#define vgui2 vgui
#include "vgui/VGuiVertex.h"
#undef vgui2

#include "vgui_int.h"
#include "screen.h"
#include "hud.h"
#include "SBAR.H"
#include "view.h"

extern HWND *pmainwindow;
extern "C"
{
extern qboolean g_bSupportsNPOTTextures;
qboolean LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height );
qboolean IsPowerOfTwo( int value );
extern cvar_t fs_perf_warnings;
extern int glx;
extern int gly;
extern int glwidth;
extern int glheight;
void SCR_DrawConsole( void );
void SCR_DrawLoading( void );
extern qboolean scr_drawloading;
extern keydest_t key_dest;
void ClientDLL_HudRedraw( int intermission );
extern cl_enginefunc_dst_t g_engdstAddrs;
void VGui_ViewportPaintBackground( int *extents );
}

class TCoordRect
{
public:
	float s0, t0, s1, t1;
};

struct VertexBuffer_t
{
	float texcoords[2];
	float vertex[2];
};

enum { MAX_VERTEX_BUFFER_ENTRIES = 256 };
static VertexBuffer_t g_VertexBuffer[MAX_VERTEX_BUFFER_ENTRIES];
static int g_iVertexBufferEntriesUsed;

namespace
{
class Texture
{
public:
	int _id;
	int _wide;
	int _tall;
	float _s0, _t0, _s1, _t1;
};
}

static Texture *staticTextureCurrent;

bool VguiSurfaceTexturesLessFunc( const Texture &lhs, const Texture &rhs )
{
	return lhs._id < rhs._id;
}

CUtlRBTree<Texture, int> g_VGuiSurfaceTextures( 0, 128, VguiSurfaceTexturesLessFunc );

static Texture *staticGetTextureById( int id )
{
	Texture findTex = {};
	findTex._id = id;
	int index = g_VGuiSurfaceTextures.Find( findTex );
	if ( g_VGuiSurfaceTextures.IsValidIndex( index ) )
		return &g_VGuiSurfaceTextures[index];
	return NULL;
}

static Texture *staticAllocTextureForId( int id )
{
	Texture newTex = {};
	newTex._id = id;
	int index = g_VGuiSurfaceTextures.Insert( newTex );
	return &g_VGuiSurfaceTextures[index];
}

static GLfloat g_vgui_projection_matrix[16];
RECT g_ScissorRect;
bool g_bScissor;

float InterpTCoord( int val, int min, int max, float tMin, float tMax )
{
	float percent = (float)(val - min) / (max - min);
	return tMin + percent * (tMax - tMin);
}

bool IsRectEmpty( const RECT *rect )
{
	return rect->left == rect->right && rect->top == rect->bottom;
}

bool IntersectRect( RECT *dest, const RECT *src1, const RECT *src2 )
{
	if ( !dest || !src1 || !src2 )
		return false;

	// The prediction is inferred. Scout shares the clipping code with
	// the glyph and filled rectangle paths when inlining this test.
	if ( IsRectEmpty( src1 ) || IsRectEmpty( src2 ) ||
		src1->left >= src2->right || src1->right <= src2->left ||
		src1->top >= src2->bottom || HLSDK_UNLIKELY( src2->top >= src1->bottom ) )
	{
		dest->left = dest->top = dest->right = dest->bottom = 0;
		return false;
	}

	dest->left = std::max( src1->left, src2->left );
	dest->right = std::min( src1->right, src2->right );
	dest->top = std::max( src1->top, src2->top );
	dest->bottom = std::min( src1->bottom, src2->bottom );
	return true;
}

bool ScissorRect_TCoords( int x0, int y0, int x1, int y1, float s0, float t0, float s1, float t1, RECT *pOut, TCoordRect *pTCoords )
{
	RECT rcChar;
	rcChar.left = x0;
	rcChar.right = x1;
	rcChar.top = y0;
	rcChar.bottom = y1;
	if ( g_bScissor )
	{
		if ( !IntersectRect( pOut, &g_ScissorRect, &rcChar ) )
			return false;

		if ( pTCoords )
		{
			pTCoords->s0 = InterpTCoord( pOut->left, x0, x1, s0, s1 );
			pTCoords->s1 = InterpTCoord( pOut->right, x0, x1, s0, s1 );
			pTCoords->t0 = InterpTCoord( pOut->top, y0, y1, t0, t1 );
			pTCoords->t1 = InterpTCoord( pOut->bottom, y0, y1, t0, t1 );
		}
	}
	else
	{
		*pOut = rcChar;
		if ( pTCoords )
		{
			pTCoords->s0 = s0;
			pTCoords->t0 = t0;
			pTCoords->s1 = s1;
			pTCoords->t1 = t1;
		}
	}
	return true;
}

bool ScissorRect( int x0, int y0, int x1, int y1, RECT *pOut )
{
	return ScissorRect_TCoords( x0, y0, x1, y1, 0, 0, 0, 0, pOut, NULL );
}

void EngineSurface::createRenderPlat( void )
{
}

void EngineSurface::drawFilledRect( int x0, int y0, int x1, int y1 )
{
	RECT rcOut;
	if ( _drawColor[3] == 255 )
		return;
	if ( !ScissorRect( x0, y0, x1, y1, &rcOut ) )
		return;

	qglDisable( GL_TEXTURE_2D );
	qglColor4ub( _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
	qglBegin( GL_QUADS );
	qglVertex2f( rcOut.left, rcOut.top );
	qglVertex2f( rcOut.right, rcOut.top );
	qglVertex2f( rcOut.right, rcOut.bottom );
	qglVertex2f( rcOut.left, rcOut.bottom );
	qglEnd();
	qglEnable( GL_TEXTURE_2D );
}

void EngineSurface::drawPolyLine( int *px, int *py, int numPoints )
{
	qglDisable( GL_TEXTURE_2D );
	qglEnable( GL_BLEND );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE );
	qglColor4ub( _drawTextColor[0], _drawTextColor[1], _drawTextColor[2], 255 - _drawTextColor[3] );
	qglBegin( GL_LINES );
	for ( int i = 0; i < numPoints - 1; i++ )
	{
		int x1 = px[i], x2 = px[i + 1];
		int y1 = py[i], y2 = py[i + 1];
		qglVertex2f( x1, y1 );
		qglVertex2f( x2, y2 );
	}
	qglEnd();
	qglColor3f( 1, 1, 1 );
	qglEnable( GL_TEXTURE_2D );
	qglDisable( GL_BLEND );
}

void EngineSurface::drawTexturedPolygon( vgui::VGuiVertex *pVertices, int n )
{
	if ( _drawColor[3] == 255 )
		return;
	int x, y;
	float u, v;
	qglColor4ub( _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
	qglEnable( GL_TEXTURE_2D );
	qglBegin( GL_POLYGON );
	for ( int i = 0; i < n; ++i )
	{
		pVertices[i].GetVertex( x, y, u, v );
		qglTexCoord2f( u, v );
		qglVertex2f( x, y );
	}
	qglEnd();
}

void EngineSurface::drawLine( int x1, int y1, int x2, int y2 )
{
	qglDisable( GL_TEXTURE_2D );
	qglEnable( GL_BLEND );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE );
	qglColor4ub( _drawTextColor[0], _drawTextColor[1], _drawTextColor[2], 255 - _drawTextColor[3] );
	qglBegin( GL_LINES );
	qglVertex2f( x1, y1 );
	qglVertex2f( x2, y2 );
	qglEnd();
	qglColor3f( 1, 1, 1 );
	qglEnable( GL_TEXTURE_2D );
	qglDisable( GL_BLEND );
}

void EngineSurface::drawOutlinedRect( int x0, int y0, int x1, int y1 )
{
	if ( _drawColor[3] == 255 )
		return;
	qglDisable( GL_TEXTURE_2D );
	qglColor4ub( _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
	drawFilledRect( x0, y0, x1, y0 + 1 );
	drawFilledRect( x0, y1 - 1, x1, y1 );
	drawFilledRect( x0, y0 + 1, x0 + 1, y1 - 1 );
	drawFilledRect( x1 - 1, y0 + 1, x1, y1 - 1 );
}

void EngineSurface::drawPrintChar( int x, int y, int wide, int tall, float s0, float t0, float s1, float t1 )
{
	RECT rcOut = {};
	TCoordRect tRect;

	if ( _drawTextColor[3] == 255 )
		return;
	if ( !ScissorRect_TCoords( x, y, x + wide, y + tall, s0, t0, s1, t1, &rcOut, &tRect ) )
		return;
	if ( g_iVertexBufferEntriesUsed >= MAX_VERTEX_BUFFER_ENTRIES )
		drawFlushText();

	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[0] = tRect.s0;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[1] = tRect.t0;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].vertex[0] = rcOut.left;
	g_VertexBuffer[g_iVertexBufferEntriesUsed++].vertex[1] = rcOut.top;

	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[0] = tRect.s1;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[1] = tRect.t0;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].vertex[0] = rcOut.right;
	g_VertexBuffer[g_iVertexBufferEntriesUsed++].vertex[1] = rcOut.top;

	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[0] = tRect.s1;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[1] = tRect.t1;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].vertex[0] = rcOut.right;
	g_VertexBuffer[g_iVertexBufferEntriesUsed++].vertex[1] = rcOut.bottom;

	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[0] = tRect.s0;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].texcoords[1] = tRect.t1;
	g_VertexBuffer[g_iVertexBufferEntriesUsed].vertex[0] = rcOut.left;
	g_VertexBuffer[g_iVertexBufferEntriesUsed++].vertex[1] = rcOut.bottom;
}

void EngineSurface::drawPrintCharAdd( int x, int y, int wide, int tall, float s0, float t0, float s1, float t1 )
{
	RECT rcOut = {};
	TCoordRect tRect;

	if ( _drawTextColor[3] == 255 )
		return;
	if ( !ScissorRect_TCoords( x, y, x + wide, y + tall, s0, t0, s1, t1, &rcOut, &tRect ) )
		return;

	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE );
	qglEnable( GL_BLEND );
	qglEnable( GL_ALPHA_TEST );
	qglColor4ub( _drawTextColor[0], _drawTextColor[1], _drawTextColor[2], 255 - _drawTextColor[3] );
	qglBegin( GL_QUADS );
	qglTexCoord2f( tRect.s0, tRect.t0 );
	qglVertex2f( rcOut.left, rcOut.top );
	qglTexCoord2f( tRect.s1, tRect.t0 );
	qglVertex2f( rcOut.right, rcOut.top );
	qglTexCoord2f( tRect.s1, tRect.t1 );
	qglVertex2f( rcOut.right, rcOut.bottom );
	qglTexCoord2f( tRect.s0, tRect.t1 );
	qglVertex2f( rcOut.left, rcOut.bottom );
	qglEnd();
	qglDisable( GL_ALPHA_TEST );
	qglDisable( GL_BLEND );
}

void EngineSurface::drawSetTextureRGBA( int id, const char *rgba, int wide, int tall, int hardwareFilter, int hasAlphaChannel )
{
	Texture *texture = staticGetTextureById( id );
	if ( !texture )
		texture = staticAllocTextureForId( id );
	if ( !texture )
		return;

	texture->_id = id;
	texture->_wide = wide;
	texture->_tall = tall;

	long *pExpanded = NULL;
	long *pToUse = (long *)rgba;
	int wide2 = wide, tall2 = tall;
	if ( !g_bSupportsNPOTTextures )
	{
		int i;
		for ( i = 0; i < 32; ++i )
		{
			wide2 = 1 << i;
			if ( wide <= wide2 )
				break;
		}
		for ( i = 0; i < 32; ++i )
		{
			tall2 = 1 << i;
			if ( tall <= tall2 )
				break;
		}
		if ( wide != wide2 || tall != tall2 )
		{
			pExpanded = new long[wide2 * tall2];
			if ( !pExpanded )
				return;
			memset( pExpanded, 0, wide2 * tall2 * sizeof( long ) );
			for ( int y = 0; y < tall; y++ )
			{
				for ( int x = 0; x < wide; x++ )
					pExpanded[y * wide2 + x] = pToUse[y * wide + x];
			}
			pToUse = pExpanded;
		}
	}

	texture->_s0 = 0;
	texture->_t0 = 0;
	if ( pExpanded )
	{
		texture->_s1 = (float)wide / wide2;
		texture->_t1 = (float)tall / tall2;
	}
	else
	{
		texture->_s1 = 1;
		texture->_t1 = 1;
	}

	currenttexture = id;
	staticTextureCurrent = texture;
	qglBindTexture( GL_TEXTURE_2D, id );
	if ( hardwareFilter )
	{
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	}
	else
	{
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	}
	qglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
	qglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );

	int w, h, bpp;
	VideoMode_GetCurrentVideoMode( &w, &h, &bpp );
	if ( bpp == 32 || hasAlphaChannel )
		qglTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, wide2, tall2, 0, GL_RGBA, GL_UNSIGNED_BYTE, pToUse );
	else
		qglTexImage2D( GL_TEXTURE_2D, 0, GL_RGB5_A1, wide2, tall2, 0, GL_RGBA, GL_UNSIGNED_BYTE, pToUse );
	if ( pExpanded )
		delete[] pExpanded;
}

void EngineSurface::drawSetTextureBGRA( int id, const char *rgba, int wide, int tall, int hardwareFilter, int hasAlphaChannel )
{
	Texture *texture = staticGetTextureById( id );
	if ( !texture )
		texture = staticAllocTextureForId( id );
	if ( !texture )
		return;

	long *pExpanded = NULL;
	long *pToUse = (long *)rgba;
	int wide2 = wide, tall2 = tall;
	if ( !g_bSupportsNPOTTextures )
	{
		int i;
		for ( i = 0; i < 32; ++i )
		{
			wide2 = 1 << i;
			if ( wide <= wide2 )
				break;
		}
		for ( i = 0; i < 32; ++i )
		{
			tall2 = 1 << i;
			if ( tall <= tall2 )
				break;
		}
		if ( wide != wide2 || tall != tall2 )
		{
			pExpanded = new long[wide2 * tall2];
			if ( !pExpanded )
				return;
			memset( pExpanded, 0, wide2 * tall2 * sizeof( long ) );
			for ( int y = 0; y < tall; y++ )
			{
				for ( int x = 0; x < wide; x++ )
					pExpanded[y * wide2 + x] = pToUse[y * wide + x];
			}
			pToUse = pExpanded;
		}
	}

	texture->_id = id;
	texture->_wide = wide;
	texture->_tall = tall;
	texture->_s0 = 0;
	texture->_t0 = 0;
	if ( pExpanded )
	{
		texture->_s1 = (float)wide / wide2;
		texture->_t1 = (float)tall / tall2;
	}
	else
	{
		texture->_s1 = 1;
		texture->_t1 = 1;
	}

	currenttexture = id;
	staticTextureCurrent = texture;
	qglBindTexture( GL_TEXTURE_2D, id );
	if ( hardwareFilter )
	{
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	}
	else
	{
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	}
	qglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
	qglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );

	qglTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, wide2, tall2, 0, GL_BGRA, GL_UNSIGNED_BYTE, pToUse );
	if ( pExpanded )
		delete[] pExpanded;
}

void EngineSurface::drawUpdateRegionTextureBGRA( int nTextureID, int x, int y, const unsigned char *pchData, int wide, int tall )
{
	Texture *texture = staticGetTextureById( nTextureID );
	qglBindTexture( GL_TEXTURE_2D, nTextureID );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0 );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );

	// The original refreshes full rows of the input texture.
	qglPixelStorei( GL_UNPACK_ROW_LENGTH, texture->_wide );
	qglTexSubImage2D( GL_TEXTURE_2D, 0, 0, y, texture->_wide, tall,
		GL_BGRA, GL_UNSIGNED_BYTE, pchData + texture->_wide * y * 4 );
	glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
}

void EngineSurface::drawSetTexture( int id )
{
	if ( currenttexture != id )
	{
		drawFlushText();
		currenttexture = id;
	}
	staticTextureCurrent = staticGetTextureById( id );
	qglBindTexture( GL_TEXTURE_2D, id );
}

void EngineSurface::drawFlushText( void )
{
	if ( g_iVertexBufferEntriesUsed > 0 )
	{
		qglEnableClientState( GL_VERTEX_ARRAY );
		qglEnableClientState( GL_TEXTURE_COORD_ARRAY );
		qglEnable( GL_TEXTURE_2D );
		qglEnable( GL_BLEND );
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		qglColor4ub( _drawTextColor[0], _drawTextColor[1], _drawTextColor[2], 255 - _drawTextColor[3] );
		qglTexCoordPointer( 2, GL_FLOAT, sizeof( VertexBuffer_t ), g_VertexBuffer[0].texcoords );
		qglVertexPointer( 2, GL_FLOAT, sizeof( VertexBuffer_t ), g_VertexBuffer[0].vertex );
		qglDrawArrays( GL_QUADS, 0, g_iVertexBufferEntriesUsed );
		qglDisable( GL_BLEND );
		g_iVertexBufferEntriesUsed = 0;
	}
}

void EngineSurface::drawTexturedRectAdd( int x0, int y0, int x1, int y1 )
{
	RECT rcOut;
	TCoordRect tRect;
	Texture *tex = staticTextureCurrent;
	if ( !tex || _drawColor[3] == 255 )
		return;
	if ( !ScissorRect_TCoords( x0, y0, x1, y1, tex->_s0, tex->_t0, tex->_s1, tex->_t1, &rcOut, &tRect ) )
		return;

	qglEnable( GL_TEXTURE_2D );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE );
	qglEnable( GL_BLEND );
	qglEnable( GL_ALPHA_TEST );
	qglBindTexture( GL_TEXTURE_2D, tex->_id );
	currenttexture = tex->_id;
	qglColor4ub( _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
	qglBegin( GL_QUADS );
	qglTexCoord2f( tRect.s0, tRect.t0 );
	qglVertex2f( rcOut.left, rcOut.top );
	qglTexCoord2f( tRect.s1, tRect.t0 );
	qglVertex2f( rcOut.right, rcOut.top );
	qglTexCoord2f( tRect.s1, tRect.t1 );
	qglVertex2f( rcOut.right, rcOut.bottom );
	qglTexCoord2f( tRect.s0, tRect.t1 );
	qglVertex2f( rcOut.left, rcOut.bottom );
	qglEnd();
	qglDisable( GL_ALPHA_TEST );
	qglDisable( GL_BLEND );
}

void EngineSurface::drawTexturedRect( int x0, int y0, int x1, int y1 )
{
	RECT rcOut;
	TCoordRect tRect;
	Texture *tex = staticTextureCurrent;
	if ( !tex || _drawColor[3] == 255 )
		return;
	if ( !ScissorRect_TCoords( x0, y0, x1, y1, tex->_s0, tex->_t0, tex->_s1, tex->_t1, &rcOut, &tRect ) )
		return;

	qglEnable( GL_TEXTURE_2D );
	qglBindTexture( GL_TEXTURE_2D, tex->_id );
	currenttexture = tex->_id;
	qglColor4ub( _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
	qglBegin( GL_QUADS );
	qglTexCoord2f( tRect.s0, tRect.t0 );
	qglVertex2f( rcOut.left, rcOut.top );
	qglTexCoord2f( tRect.s1, tRect.t0 );
	qglVertex2f( rcOut.right, rcOut.top );
	qglTexCoord2f( tRect.s1, tRect.t1 );
	qglVertex2f( rcOut.right, rcOut.bottom );
	qglTexCoord2f( tRect.s0, tRect.t1 );
	qglVertex2f( rcOut.left, rcOut.bottom );
	qglEnd();
}

void EngineSurface::pushMakeCurrent( int *insets, int *absExtents, int *clipRect, bool translateToScreenSpace )
{
	int surfaceAbsExtents[4];
	int xTranslate, yTranslate;
	POINT pnt;
	RECT rect;

	pnt.x = 0;
	pnt.y = 0;
	if ( translateToScreenSpace )
	{
		if ( VideoMode_IsWindowed() )
			SDL_GetWindowPosition( (SDL_Window *)*pmainwindow, &pnt.x, &pnt.y );
		else
			pnt.x = pnt.y = 0;
	}

	rect.left = 0;
	rect.top = 0;
	if ( VideoMode_IsWindowed() )
		SDL_GetWindowSize( (SDL_Window *)*pmainwindow, &rect.right, &rect.bottom );
	else
		VideoMode_GetCurrentVideoMode( &rect.right, &rect.bottom, NULL );

	rect.right += rect.left;
	rect.bottom += rect.top;
	surfaceAbsExtents[0] = pnt.x;
	surfaceAbsExtents[1] = pnt.y;
	surfaceAbsExtents[2] = pnt.x + rect.right;
	surfaceAbsExtents[3] = pnt.y + rect.bottom;
	int wide = surfaceAbsExtents[2] - surfaceAbsExtents[0];
	int tall = surfaceAbsExtents[3] - surfaceAbsExtents[1];

	qglPushMatrix();
	qglMatrixMode( GL_PROJECTION );
	qglLoadIdentity();
	qglOrtho( 0, wide, tall, 0, -1, 1 );
	qglMatrixMode( GL_MODELVIEW );
	qglPushMatrix();
	qglLoadIdentity();

	qglTranslatef( insets[0], insets[1], 0 );
	xTranslate = insets[0];
	yTranslate = insets[1];

	int x0, y0, x1, y1;
	x0 = absExtents[0];
	y0 = absExtents[1];
	x1 = absExtents[2];
	y1 = absExtents[3];

	x0 -= surfaceAbsExtents[0];
	y0 -= surfaceAbsExtents[1];
	x1 -= surfaceAbsExtents[0];
	y1 -= surfaceAbsExtents[1];
	qglTranslatef( x0, y0, 0 );
	xTranslate += x0;
	yTranslate += y0;

	x0 = clipRect[0];
	y0 = clipRect[1];
	x1 = clipRect[2];
	y1 = clipRect[3];

	x0 -= surfaceAbsExtents[0];
	y0 -= surfaceAbsExtents[1];
	x1 -= surfaceAbsExtents[0];
	y1 -= surfaceAbsExtents[1];

	g_bScissor = true;
	g_ScissorRect.left = x0 - xTranslate;
	g_ScissorRect.top = y0 - yTranslate;
	g_ScissorRect.right = x1 - xTranslate;
	g_ScissorRect.bottom = y1 - yTranslate;
	qglEnable( GL_BLEND );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
}

void EngineSurface::popMakeCurrent( void )
{
	drawFlushText();
	qglMatrixMode( GL_PROJECTION );
	qglMatrixMode( GL_MODELVIEW );
	qglPopMatrix();
	qglPopMatrix();
	g_bScissor = false;
	qglEnable( GL_TEXTURE_2D );
}

void EngineSurface::drawSetTextureFile( int id, const char *filename, int hardwareFilter, bool forceReload )
{
	Texture *texture = staticGetTextureById( id );
	if ( !texture || forceReload )
	{
		byte *buf = (byte *)malloc( 1024 * 1024 );
		int width, height;
		char name[512];

		snprintf( name, sizeof( name ), "%s.tga", filename );
		if ( LoadTGA( name, buf, 1024 * 1024, &width, &height ) )
		{
			drawSetTextureRGBA( id, (const char *)buf, width, height, hardwareFilter, 0 );
			texture = staticGetTextureById( id );
		}
		else
		{
			snprintf( name, sizeof( name ), "%s.bmp", filename );
			FileHandle_t f = FS_Open( name, "rb" );
			if ( f )
			{
				VGui_LoadBMP( f, buf, 1024 * 1024, &width, &height );
				drawSetTextureRGBA( id, (const char *)buf, width, height, hardwareFilter, 0 );
				texture = staticGetTextureById( id );
			}
		}

		if ( fs_perf_warnings.value && (!IsPowerOfTwo( width ) || !IsPowerOfTwo( height )) )
			Con_DPrintf( "fs_perf_warnings: Resampling non-power-of-2 image '%s' (%dx%d)\n", filename, width, height );
		free( buf );
	}
	if ( texture )
		drawSetTexture( id );
}

void EngineSurface::drawSetSubTextureRGBA( int textureID, int drawX, int drawY, const unsigned char *rgba, int subTextureWide, int subTextureTall )
{
	qglTexSubImage2D( GL_TEXTURE_2D, 0, drawX, drawY, subTextureWide, subTextureTall, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
}

void EngineSurface::drawGetTextureSize( int id, int &wide, int &tall )
{
	Texture *texture = staticGetTextureById( id );
	if ( texture )
	{
		wide = texture->_wide;
		tall = texture->_tall;
	}
	else
	{
		wide = 0;
		tall = 0;
	}
}

int EngineSurface::isTextureIdValid( int id )
{
	return staticGetTextureById( id ) != NULL;
}

void EngineSurface::deleteRenderPlat( void )
{
}

void EngineSurface::resetViewPort( void )
{
}

void VGui_ViewportPaintBackground( int *extents )
{
	int old[4];
	POINT pnt;
	RECT rect;

	g_engdstAddrs.VGui_ViewportPaintBackground( &extents );
	GLFinishHud();
	old[0] = glx;
	old[1] = gly;
	old[2] = glwidth;
	old[3] = glheight;

	pnt.x = 0;
	pnt.y = 0;
	SDL_GetWindowPosition( (SDL_Window *)*pmainwindow, &pnt.x, &pnt.y );
	rect.left = 0;
	rect.top = 0;
	if ( VideoMode_IsWindowed() )
		SDL_GetWindowSize( (SDL_Window *)*pmainwindow, &rect.right, &rect.bottom );
	else
		VideoMode_GetCurrentVideoMode( &rect.right, &rect.bottom, NULL );

	glx = extents[0] - pnt.x;
	gly = glheight - (extents[3] - pnt.y);
	glwidth = extents[2] - extents[0];
	glheight = extents[3] - extents[1];
	SCR_CalcRefdef();
	V_RenderView();
	GLBeginHud();

	if ( cls.state == ca_active && cls.signon == 2 )
	{
		bool bState = false;
		if ( cl.intermission == 1 )
			bState = true;
		AllowFog( 0 );
		ClientDLL_HudRedraw( bState );
		AllowFog( 1 );
	}
	// The repeated loading check is inferred. Scout combines the two reads.
	if ( !scr_drawloading && ( cl.intermission != 1 ||
		( !scr_drawloading && key_dest != key_game ) ) )
	{
		SCR_DrawConsole();
	}
	SCR_DrawLoading();
	if ( cls.state == ca_active && cls.signon == 2 )
		Sbar_Draw();

	GLFinishHud();
	glx = old[0];
	gly = old[1];
	glwidth = old[2];
	glheight = old[3];
	SCR_CalcRefdef();
	GLBeginHud();
}
