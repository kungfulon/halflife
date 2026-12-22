#include "Memorybitmap.h"
#include "vgui_internal.h"
#include <stdlib.h>
#include <string.h>

using namespace vgui2;

MemoryBitmap::MemoryBitmap( unsigned char *texture, int wide, int tall )
{
	_id = 0;
	_texture = texture;
	_uploaded = false;
	_color = Color( 255, 255, 255, 255 );
	_pos[0] = _pos[1] = 0;
	_valid = true;
	_w = wide;
	_h = tall;

	ForceUpload( texture, wide, tall );
}

MemoryBitmap::~MemoryBitmap()
{
}

void MemoryBitmap::GetSize( int &wide, int &tall )
{
	wide = 0;
	tall = 0;
	if ( _valid )
		g_pSurface->DrawGetTextureSize( _id, wide, tall );
}

void MemoryBitmap::GetContentSize( int &wide, int &tall )
{
	GetSize( wide, tall );
}

void MemoryBitmap::SetSize( int x, int y )
{
}

void MemoryBitmap::SetPos( int x, int y )
{
	_pos[0] = x;
	_pos[1] = y;
}

void MemoryBitmap::SetColor( Color col )
{
	_color = col;
}

const char *MemoryBitmap::GetName()
{
	return "MemoryBitmap";
}

void MemoryBitmap::Paint()
{
	if ( !_valid )
		return;

	if ( !_id )
		_id = g_pSurface->CreateNewTextureID( false );

	if ( !_uploaded )
		ForceUpload( _texture, _w, _h );

	g_pSurface->DrawSetTexture( _id );
	g_pSurface->DrawSetColor( _color.r(), _color.g(), _color.b(), _color.a() );

	int wide, tall;
	GetSize( wide, tall );
	g_pSurface->DrawTexturedRect( _pos[0], _pos[1], _pos[0] + wide, _pos[1] + tall );
}

void MemoryBitmap::ForceUpload( unsigned char *texture, int wide, int tall )
{
	_texture = texture;
	_w = wide;
	_h = tall;

	if ( !_valid || !_w || !_h )
		return;

	if ( !_id )
		_id = g_pSurface->CreateNewTextureID( false );

	g_pSurface->DrawSetTextureRGBA( _id, _texture, _w, _h, 0, true );
	_uploaded = true;
	_valid = g_pSurface->IsTextureIDValid( _id );
}

HCursor MemoryBitmap::GetID()
{
	return _id;
}
