#include <stdio.h>
#include "vgui_EngineSurface.h"
#ifndef SW_ENGINE
#include <GL/gl.h>
#endif

#define vgui2 vgui
#include "vgui/VGuiVertex.h"
#undef vgui2

#ifndef SW_ENGINE
extern "C" GLint GL_GenTexture( void );
#endif

EXPOSE_SINGLE_INTERFACE( EngineSurface, IEngineSurface, "EngineSurface007" );

void EngineSurface::freeEngineSurface( void )
{
	if ( s_pEngineSurface )
	{
		delete s_pEngineSurface;
		s_pEngineSurface = NULL;
	}
}

EngineSurface *EngineSurface::s_pEngineSurface;

EngineSurface::~EngineSurface( void )
{
	deleteRenderPlat();
	s_pEngineSurface = NULL;
}

void EngineSurface::drawSetColor( int r, int g, int b, int a )
{
	_drawColor[0] = r;
	_drawColor[1] = g;
	_drawColor[2] = b;
	_drawColor[3] = a;
}

void EngineSurface::drawSetTextColor( int r, int g, int b, int a )
{
	if ( _drawTextColor[0] != r || _drawTextColor[1] != g || _drawTextColor[2] != b || _drawTextColor[3] != a )
	{
		drawFlushText();
		_drawTextColor[0] = r;
		_drawTextColor[1] = g;
		_drawTextColor[2] = b;
		_drawTextColor[3] = a;
	}
}

void EngineSurface::drawSetTextPos( int x, int y )
{
	_drawTextPos[0] = x;
	_drawTextPos[1] = y;
}

void EngineSurface::drawGetTextPos( int &x, int &y )
{
	x = _drawTextPos[0];
	y = _drawTextPos[1];
}

int EngineSurface::createNewTextureID( void )
{
#ifdef SW_ENGINE
	static int textNum = 4000;
	return ++textNum;
#else
	return GL_GenTexture();
#endif
}
