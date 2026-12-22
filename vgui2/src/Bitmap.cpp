#include "bitmap.h"
#include "vgui_internal.h"
#include <stdlib.h>
#include <string.h>

using namespace vgui2;

Bitmap::Bitmap( const char *filename, bool hardwareFiltered )
{
	_filtered = hardwareFiltered;
	_filename = (char *)malloc( strlen( filename ) + 1 );
	strcpy( _filename, filename );
	_id = 0;
	_uploaded = false;
	_color = Color( 255, 255, 255, 255 );
	_pos[0] = _pos[1] = 0;
	_valid = true;
	wide = 0;
	tall = 0;
	_additive = false;

	ForceUpload();
}

Bitmap::~Bitmap()
{
	if ( _filename )
		free( _filename );
}

void Bitmap::GetSize( int &wide, int &tall )
{
	wide = 0;
	tall = 0;
	if ( _valid )
		g_pSurface->DrawGetTextureSize( _id, wide, tall );
}

void Bitmap::GetContentSize( int &wide, int &tall )
{
	GetSize( wide, tall );
}

void Bitmap::SetSize( int x, int y )
{
	wide = x;
	tall = y;
}

void Bitmap::SetPos( int x, int y )
{
	_pos[0] = x;
	_pos[1] = y;
}

void Bitmap::SetColor( Color col )
{
	_color = col;
}

const char *Bitmap::GetName()
{
	return _filename;
}

void Bitmap::Paint()
{
	if ( !_valid )
		return;

	if ( !_id )
		_id = g_pSurface->CreateNewTextureID( false );

	if ( !_uploaded )
		ForceUpload();

	g_pSurface->DrawSetTextureFile( _id, _filename, _filtered, false );
	g_pSurface->DrawSetColor( _color.r(), _color.g(), _color.b(), _color.a() );

	if ( !wide )
		GetSize( wide, tall );

	if ( _additive )
		g_pSurface->DrawTexturedRectAdd( _pos[0], _pos[1], _pos[0] + wide, _pos[1] + tall );
	else
		g_pSurface->DrawTexturedRect( _pos[0], _pos[1], _pos[0] + wide, _pos[1] + tall );
}

void Bitmap::ForceUpload()
{
	if ( !_valid )
		return;

	if ( _uploaded )
		return;

	if ( !_id )
		_id = g_pSurface->CreateNewTextureID( false );

	g_pSurface->DrawSetTextureFile( _id, _filename, _filtered, false );
	_uploaded = true;
	_valid = g_pSurface->IsTextureIDValid( _id );
	GetSize( wide, tall );
}

HCursor Bitmap::GetID()
{
	return _id;
}
