#include <algorithm>
#include <SDL2/SDL.h>
#include "quakedef.h"
#include "port.h"
#include "ivideomode.h"
#include "vgui_EngineSurface.h"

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
	qboolean LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height );
	void SCR_DrawConsole( void );
	void FillBackGround( void );
	extern qboolean scr_drawloading;
	extern keydest_t key_dest;
	void ClientDLL_HudRedraw( int intermission );
	extern cl_enginefunc_dst_t g_engdstAddrs;
	void VGui_ViewportPaintBackground( int *extents );
	void Draw_FillRGB( int x, int y, int width, int height, int r, int g, int b );
	void Draw_LineRGB( int x1, int y1, int x2, int y2, int r, int g, int b );
	void Draw_ScaledRGBAImage( int x, int y, int wide, int tall, int srcx, int srcy, int srcw, int srch, int texw, int texh, byte *rgba );
	void Draw_RGBAImage( int x, int y, int srcx, int srcy, int srcw, int srch, int texw, int texh,
		byte *rgba, int istext, byte textr, byte textg, byte textb, byte globalAlphaScale );
	void Draw_RGBAImageAdditive( int x, int y, int srcx, int srcy, int srcw, int srch, int texw, int texh,
		byte *rgba, int istext, byte textr, byte textg, byte textb, byte globalAlphaScale );
}

int g_TranslateX, g_TranslateY;

typedef struct vgui_texture_s
{
	vgui_texture_s *next;
	int id;
	int wide, tall;
	unsigned char *prgba;
} vgui_texture_t;

#define TEXTURE_HASH_SIZE 317

class EngineSurfaceTextures
{
public:
	EngineSurfaceTextures( void );
	~EngineSurfaceTextures( void );
	void InitTextures( void );
	void FreeTextures( void );
	int GetHashVal( int id );
	void Insert( int id, int wide, int tall, const char *praw );
	void Remove( int id );
	vgui_texture_t *GetTexture( int id );

private:
	vgui_texture_t *hash[TEXTURE_HASH_SIZE];
};

EngineSurfaceTextures::EngineSurfaceTextures( void )
{
	InitTextures();
}

EngineSurfaceTextures::~EngineSurfaceTextures( void )
{
	FreeTextures();
}

int EngineSurfaceTextures::GetHashVal( int id )
{
	return id % TEXTURE_HASH_SIZE;
}

void EngineSurfaceTextures::InitTextures( void )
{
	int i;
	for ( i = 0; i < TEXTURE_HASH_SIZE; i++ )
		hash[i] = NULL;
}

void EngineSurfaceTextures::FreeTextures( void )
{
	int i;
	vgui_texture_t *p, *n;
	for ( i = 0; i < TEXTURE_HASH_SIZE; i++ )
	{
		for ( p = hash[i]; p; p = n )
		{
			n = p->next;
			// Scout calls scalar delete here and in Remove, despite the array allocation.
			delete p->prgba;
			delete p;
		}
		hash[i] = NULL;
	}
}

void EngineSurfaceTextures::Insert( int id, int wide, int tall, const char *praw )
{
	int slot;
	vgui_texture_t *p;

	Remove( id );
	slot = GetHashVal( id );
	p = new vgui_texture_t;
	p->id = id;
	p->prgba = new unsigned char[wide * tall * 4];
	memcpy( p->prgba, praw, wide * tall * 4 );
	p->wide = wide;
	p->tall = tall;
	p->next = hash[slot];
	hash[slot] = p;
}

void EngineSurfaceTextures::Remove( int id )
{
	int slot;
	vgui_texture_t *p, *kill;

	slot = GetHashVal( id );
	p = hash[slot];
	if ( !p )
		return;
	if ( p->id == id )
	{
		hash[slot] = p->next;
		delete p->prgba;
		delete p;
		return;
	}
	while ( p->next )
	{
		if ( p->next->id == id )
		{
			kill = p->next;
			p->next = kill->next;
			delete kill->prgba;
			delete kill;
			return;
		}
		p = p->next;
	}
}

vgui_texture_t *EngineSurfaceTextures::GetTexture( int id )
{
	int slot;
	vgui_texture_t *p;

	slot = GetHashVal( id );
	p = hash[slot];
	while ( p )
	{
		if ( p->id == id )
			return p;
		p = p->next;
	}
	return NULL;
}

// The private platform type is incomplete in DWARF. The offsets are from the software methods.
class EngineSurfaceRenderPlat
{
public:
	int viewport[4];
	EngineSurfaceTextures *textures;
	vgui_texture_t *current;
};

static_assert( sizeof( EngineSurfaceRenderPlat ) == 24, "software surface state" );
static_assert( sizeof( EngineSurfaceTextures ) == 1268, "software texture table" );
static_assert( sizeof( vgui_texture_t ) == 20, "software texture entry" );

void EngineSurface::createRenderPlat( void )
{
	_renderPlat = new EngineSurfaceRenderPlat();
	_renderPlat->textures = new EngineSurfaceTextures;
}

void EngineSurface::deleteRenderPlat( void )
{
	// Only the texture table is released in the original.
	if ( _renderPlat->textures )
	{
		delete _renderPlat->textures;
		_renderPlat->textures = NULL;
	}
}

void EngineSurface::drawFilledRect( int x0, int y0, int x1, int y1 )
{
	if ( _drawColor[3] == 0 )
		Draw_FillRGB( x0 + _renderPlat->viewport[0] + g_TranslateX, y0 + _renderPlat->viewport[1] + g_TranslateY,
			x1 - x0, y1 - y0, _drawColor[0], _drawColor[1], _drawColor[2] );
	else if ( _drawColor[3] != 255 )
		Draw_FillRGBABlend( x0 + _renderPlat->viewport[0] + g_TranslateX, y0 + _renderPlat->viewport[1] + g_TranslateY,
			x1 - x0, y1 - y0, _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
}

void EngineSurface::drawPolyLine( int *px, int *py, int n )
{
	int i;
	for ( i = 0; i < n - 1; i++ )
	{
		int x1, x2, y1, y2;
		y1 = py[i] + _renderPlat->viewport[1] + g_TranslateY;
		x1 = px[i] + _renderPlat->viewport[0] + g_TranslateX;
		y2 = py[i+1] + _renderPlat->viewport[1] + g_TranslateY;
		x2 = px[i+1] + _renderPlat->viewport[0] + g_TranslateX;
		Draw_LineRGB( x1, y1, x2, y2, _drawTextColor[0], _drawTextColor[1], _drawTextColor[2] );
	}
}

void EngineSurface::drawTexturedPolygon( vgui::VGuiVertex *pVertices, int n )
{
}

void EngineSurface::drawLine( int x1, int y1, int x2, int y2 )
{
	Draw_LineRGB( x1 + _renderPlat->viewport[0] + g_TranslateX, y1 + _renderPlat->viewport[1] + g_TranslateY,
		x2 + _renderPlat->viewport[0] + g_TranslateX, y2 + _renderPlat->viewport[1] + g_TranslateY,
		_drawTextColor[0], _drawTextColor[1], _drawTextColor[2] );
}

void EngineSurface::drawOutlinedRect( int x0, int y0, int x1, int y1 )
{
	drawFilledRect( x0 + g_TranslateX, y0 + g_TranslateY, x1 + g_TranslateX, y0 + 1 + g_TranslateY );
	drawFilledRect( x0 + g_TranslateX, y1 - 1 + g_TranslateY, x1 + g_TranslateX, y1 + g_TranslateY );
	drawFilledRect( x0 + g_TranslateX, y0 + 1 + g_TranslateY, x0 + 1 + g_TranslateX, y1 - 1 + g_TranslateY );
	drawFilledRect( x1 - 1 + g_TranslateX, y0 + 1 + g_TranslateY, x1 + g_TranslateX, y1 - 1 + g_TranslateY );
}

void EngineSurface::drawSetTextureRGBA( int id, const char *rgba, int wide, int tall, int hardwareFilter, int hasAlphaChannel )
{
	if ( _renderPlat->textures )
		_renderPlat->textures->Insert( id, wide, tall, rgba );
}

void EngineSurface::drawSetTextureBGRA( int id, const char *rgba, int wide, int tall, int hardwareFilter, int hasAlphaChannel )
{
	if ( _renderPlat->textures )
		_renderPlat->textures->Insert( id, wide, tall, rgba );
}

void EngineSurface::drawUpdateRegionTextureBGRA( int nTextureID, int x, int y, const unsigned char *pchData, int wide, int tall )
{
}

void EngineSurface::drawSetTexture( int id )
{
	if ( _renderPlat->textures )
		_renderPlat->current = _renderPlat->textures->GetTexture( id );
	else
		_renderPlat->current = NULL;
}

void EngineSurface::drawTexturedRect( int x0, int y0, int x1, int y1 )
{
	if ( !_renderPlat->current )
		return;

	int x = x0 + _renderPlat->viewport[0] + g_TranslateX;
	int y = y0 + _renderPlat->viewport[1] + g_TranslateY;

	if ( x1 - x0 != _renderPlat->current->wide || y1 - y0 != _renderPlat->current->tall )
	{
		Draw_ScaledRGBAImage( x, y, x1 - x0, y1 - y0, 0, 0, _renderPlat->current->wide, _renderPlat->current->tall,
			_renderPlat->current->wide, _renderPlat->current->tall, _renderPlat->current->prgba );
	}
	else
	{
		Draw_RGBAImage( x, y, 0, 0, x1 - x0, y1 - y0,
			_renderPlat->current->wide, _renderPlat->current->tall, _renderPlat->current->prgba,
			0, _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
	}
}

void EngineSurface::drawTexturedRectAdd( int x0, int y0, int x1, int y1 )
{
	if ( !_renderPlat->current )
		return;

	int x = x0 + _renderPlat->viewport[0] + g_TranslateX;
	int y = y0 + _renderPlat->viewport[1] + g_TranslateY;

	if ( x1 - x0 != _renderPlat->current->wide || y1 - y0 != _renderPlat->current->tall )
	{
		Draw_ScaledRGBAImage( x, y, x1 - x0, y1 - y0, 0, 0, _renderPlat->current->wide, _renderPlat->current->tall,
			_renderPlat->current->wide, _renderPlat->current->tall, _renderPlat->current->prgba );
	}
	else
	{
		Draw_RGBAImageAdditive( x, y, 0, 0, x1 - x0, y1 - y0,
			_renderPlat->current->wide, _renderPlat->current->tall, _renderPlat->current->prgba,
			0, _drawColor[0], _drawColor[1], _drawColor[2], 255 - _drawColor[3] );
	}
}

void EngineSurface::drawPrintChar( int x, int y, int wide, int tall, float s0, float t0, float s1, float t1 )
{
	int srcx, srcy;
	if ( !_renderPlat->current )
		return;

	srcx = (int)(s0 * _renderPlat->current->wide);
	srcy = (int)(t0 * _renderPlat->current->tall);
	Draw_RGBAImage( x + _renderPlat->viewport[0] + g_TranslateX, y + _renderPlat->viewport[1] + g_TranslateY,
		srcx, srcy, wide, tall, _renderPlat->current->wide, _renderPlat->current->tall, _renderPlat->current->prgba,
		1, _drawTextColor[0], _drawTextColor[1], _drawTextColor[2], 255 );
}

void EngineSurface::drawPrintCharAdd( int x, int y, int wide, int tall, float s0, float t0, float s1, float t1 )
{
	int srcx, srcy;
	if ( !_renderPlat->current )
		return;

	srcx = (int)(s0 * _renderPlat->current->wide);
	srcy = (int)(t0 * _renderPlat->current->tall);
	Draw_RGBAImageAdditive( x + _renderPlat->viewport[0] + g_TranslateX, y + _renderPlat->viewport[1] + g_TranslateY,
		srcx, srcy, wide, tall, _renderPlat->current->wide, _renderPlat->current->tall, _renderPlat->current->prgba,
		1, _drawTextColor[0], _drawTextColor[1], _drawTextColor[2], 255 - _drawTextColor[3] );
}

void EngineSurface::drawFlushText( void )
{
}

void EngineSurface::drawSetSubTextureRGBA( int textureID, int drawX, int drawY, const unsigned char *rgba, int subTextureWide, int subTextureTall )
{
	vgui_texture_t *texture = _renderPlat->textures->GetTexture( textureID );

	for ( int y = 0; y < subTextureTall; y++ )
	{
		const unsigned char *row = rgba + y * subTextureWide * 4;
		memcpy( texture->prgba + ((drawY + y) * texture->wide + drawX) * 4, row, subTextureWide * 4 );
	}
	_renderPlat->current = texture;
}

void EngineSurface::drawSetTextureFile( int id, const char *filename, int hardwareFilter, bool forceReload )
{
	vgui_texture_t *texture = _renderPlat->textures->GetTexture( id );
	if ( !texture || forceReload )
	{
		byte *buf = (byte *)malloc( 1024 * 1024 );
		int width, height;
		char name[4096];

		snprintf( name, sizeof( name ), "%s.tga", filename );
		if ( LoadTGA( name, buf, 1024 * 1024, &width, &height ) )
			drawSetTextureRGBA( id, (const char *)buf, width, height, hardwareFilter, 0 );
		else
		{
			snprintf( name, sizeof( name ), "%s.bmp", filename );
			FileHandle_t f = FS_Open( name, "rb" );
			if ( f )
			{
				VGui_LoadBMP( f, buf, 1024 * 1024, &width, &height );
				drawSetTextureRGBA( id, (const char *)buf, width, height, hardwareFilter, 0 );
			}
		}
		texture = _renderPlat->textures->GetTexture( id );
		free( buf );
	}
	if ( texture )
		_renderPlat->current = texture;
}

void EngineSurface::drawGetTextureSize( int id, int &wide, int &tall )
{
	vgui_texture_t *texture = _renderPlat->textures->GetTexture( id );
	if ( texture )
	{
		wide = texture->wide;
		tall = texture->tall;
	}
	else
	{
		wide = 0;
		tall = 0;
	}
}

int EngineSurface::isTextureIdValid( int id )
{
	return _renderPlat->textures->GetTexture( id ) != NULL;
}

void EngineSurface::resetViewPort( void )
{
	_renderPlat->viewport[0] = 0;
	_renderPlat->viewport[1] = 0;
	_renderPlat->viewport[2] = 0;
	_renderPlat->viewport[3] = 0;
}

void EngineSurface::pushMakeCurrent( int *insets, int *absExtents, int *clipRect, bool translateToScreenSpace )
{
	int surfaceAbsExtents[4];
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

	int x0, y0, x1, y1;
	x0 = absExtents[0];
	y0 = absExtents[1];
	x1 = absExtents[2];
	y1 = absExtents[3];

	x0 -= surfaceAbsExtents[0];
	y0 -= surfaceAbsExtents[1];
	x1 -= surfaceAbsExtents[0];
	y1 -= surfaceAbsExtents[1];
	_renderPlat->viewport[0] = x0;
	_renderPlat->viewport[1] = y0;
	_renderPlat->viewport[2] = x1;
	_renderPlat->viewport[3] = y1;

	x0 = clipRect[0];
	y0 = clipRect[1];
	x1 = clipRect[2];
	y1 = clipRect[3];
	x0 -= surfaceAbsExtents[0];
	y0 -= surfaceAbsExtents[1];
	x1 -= surfaceAbsExtents[0];
	y1 -= surfaceAbsExtents[1];
	g_TranslateX = insets[0];
	g_TranslateY = insets[1];
	if ( x0 != rect.left || y0 != rect.top || x1 != rect.right || y1 != rect.bottom )
		EnableScissorTest( x0 - insets[0], y0 - insets[1], x1 - x0 + insets[0], y1 - y0 + insets[1] );
}

void EngineSurface::popMakeCurrent( void )
{
	DisableScissorTest();
	resetViewPort();
}

void VGui_ViewportPaintBackground( int *extents )
{
	g_engdstAddrs.VGui_ViewportPaintBackground( &extents );
	V_RenderView();
	FillBackGround();
	if ( !scr_drawloading && (cl.intermission != 1 || (!scr_drawloading && key_dest != key_game)) )
		SCR_DrawConsole();
	if ( cls.state == ca_active )
	{
		bool bState = false;
		if ( cl.intermission == 1 )
			bState = true;
		ClientDLL_HudRedraw( bState );
	}
}
