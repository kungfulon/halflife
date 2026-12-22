#define __NO_CTYPE
#include <SDL2/SDL.h>
#include "VGUI_App.h"
#include "VGUI_Panel.h"
#include "VGUI_BitmapTGA.h"
#include "VGUI_FileInputStream.h"
#include "VGUI_EngineSurfaceWrap.h"
#include "VGUI_Font.h"
#include "VGUI_Cursor.h"
#include "VGUI_ImagePanel.h"
#include "quakedef.h"
#include "port.h"
#include "igame.h"
#include "ivideomode.h"
#include "vgui2/imousecontrol.h"
#include "vgui_intwrap2.h"

#define vgui2 vgui
#include "vgui/VGuiVertex.h"
#undef vgui2

using namespace vgui;

extern IMouseControl *mousecontrol;
extern bool s_bCursorVisible;

extern "C"
{
extern cvar_t m_rawinput;
qboolean BUsesSDLInput( void );
float GetXMouseAspectRatioAdjustment( void );
float GetYMouseAspectRatioAdjustment( void );
int KeyCode_VirtualKeyToVGUI( int keyCode );
}

static const int s_nFontPages = 8;
static const int s_nFontPageDimension = 512;

class FontInfoVGUI
{
public:
	int id;
	int pageCount;
	int pageForChar[256];
	int bindIndex[s_nFontPages];
	float texCoord[256][s_nFontPages];
	int contextCount;

	FontInfoVGUI()
	{
		id = 0;
		pageCount = 0;
		// Legacy fonts must fit in the four pages initialized here.
		bindIndex[0] = 0;
		bindIndex[1] = 0;
		bindIndex[2] = 0;
		bindIndex[3] = 0;
		for ( int i = 0; i < 256; i++ )
			pageForChar[i] = 0;
		contextCount = -1;
	}
};

static_assert( sizeof( FontInfoVGUI ) == 9260, "VGUI font cache ABI" );

static SDL_Cursor *staticDefaultCursor[20];
static SDL_Cursor *staticCurrentCursor;
static int staticContextCount;
static unsigned char staticRGBA[s_nFontPageDimension * s_nFontPageDimension * 4];
static vgui::Font *staticFont;
static FontInfoVGUI *staticFontInfoVGUI;
static vgui::Dar<FontInfoVGUI*> staticFontInfoVGUIDar;

EngineSurfaceWrap::EngineSurfaceWrap( vgui::Panel *embeddedPanel, IEngineSurface *engineSurface )
	: vgui::SurfaceBase( embeddedPanel )
{
	_engineSurface = engineSurface;
	staticFont = NULL;
	staticFontInfoVGUI = NULL;
	staticFontInfoVGUIDar.setCount( 0 );
	_cursorLocked = false;
	++staticContextCount;

	FileInputStream *fis = new FileInputStream( "valve/gfx/vgui/mouse.tga", false );
	_emulatedMouseImage = new BitmapTGA( fis, true );
	fis->close();
	delete fis;

	if ( !SDL_WasInit( SDL_INIT_VIDEO ) )
	{
		SDL_SetHint( "SDL_VIDEO_X11_XRANDR", "1" );
		SDL_SetHint( "SDL_VIDEO_X11_XVIDMODE", "1" );
		SDL_InitSubSystem( SDL_INIT_VIDEO );
	}

	staticDefaultCursor[Cursor::dc_none] = NULL;
	staticDefaultCursor[Cursor::dc_arrow] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_ARROW );
	staticDefaultCursor[Cursor::dc_ibeam] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_IBEAM );
	staticDefaultCursor[Cursor::dc_hourglass] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_WAIT );
	staticDefaultCursor[Cursor::dc_crosshair] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_CROSSHAIR );
	staticDefaultCursor[Cursor::dc_up] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENS );
	staticDefaultCursor[Cursor::dc_sizenwse] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENWSE );
	staticDefaultCursor[Cursor::dc_sizenesw] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENESW );
	staticDefaultCursor[Cursor::dc_sizewe] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZEWE );
	staticDefaultCursor[Cursor::dc_sizens] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENS );
	staticDefaultCursor[Cursor::dc_sizeall] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZEALL );
	staticDefaultCursor[Cursor::dc_no] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_NO );
	staticDefaultCursor[Cursor::dc_hand] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_HAND );
	staticCurrentCursor = staticDefaultCursor[Cursor::dc_arrow];
}

EngineSurfaceWrap::~EngineSurfaceWrap( void )
{
	delete _emulatedMouseImage;
	for ( int i = 0; i < 20; ++i )
	{
		if ( staticDefaultCursor[i] )
			SDL_FreeCursor( staticDefaultCursor[i] );
	}
}

static void CheckModifierDiff( uint32 diff, uint32 mask, uint32 old, vgui::KeyCode code, vgui::App *app, vgui::SurfaceBase *surface )
{
	if ( diff & mask )
	{
		if ( old & mask )
			app->internalKeyReleased( code, surface );
		else
			app->internalKeyPressed( code, surface );
	}
}

static void CheckModState( vgui::App *app, vgui::SurfaceBase *surface )
{
	static uint32 s_lastModifierCode;
	uint32 diff = s_lastModifierCode ^ SDL_GetModState();
	CheckModifierDiff( diff, KMOD_LSHIFT, s_lastModifierCode, KEY_LSHIFT, app, surface );
	CheckModifierDiff( diff, KMOD_LALT, s_lastModifierCode, KEY_LALT, app, surface );
	CheckModifierDiff( diff, KMOD_LCTRL, s_lastModifierCode, KEY_LCONTROL, app, surface );
	CheckModifierDiff( diff, KMOD_RSHIFT, s_lastModifierCode, KEY_LSHIFT, app, surface );
	CheckModifierDiff( diff, KMOD_RALT, s_lastModifierCode, KEY_RALT, app, surface );
	CheckModifierDiff( diff, KMOD_RCTRL, s_lastModifierCode, KEY_RCONTROL, app, surface );
	CheckModifierDiff( diff, KMOD_CAPS, s_lastModifierCode, KEY_CAPSLOCK, app, surface );
	CheckModifierDiff( diff, KMOD_LGUI, s_lastModifierCode, KEY_LWIN, app, surface );
	CheckModifierDiff( diff, KMOD_RGUI, s_lastModifierCode, KEY_RWIN, app, surface );
	s_lastModifierCode = SDL_GetModState();
}

void EngineSurfaceWrap::AppHandler( void *event, void *userData )
{
	SurfaceBase *surface = this;
	App *app = App::getInstance();
	if ( !surface || !app )
		return;

	SDL_Event ev = *(SDL_Event *)event;
	switch ( ev.type )
	{
	case SDL_KEYDOWN:
		app->internalKeyPressed( (KeyCode)( KeyCode_VirtualKeyToVGUI( ev.key.keysym.sym ) - 1 ), surface );
		app->internalKeyTyped( (KeyCode)( KeyCode_VirtualKeyToVGUI( ev.key.keysym.sym ) - 1 ), surface );
		CheckModState( app, surface );
		break;
	case SDL_KEYUP:
		app->internalKeyReleased( (KeyCode)( KeyCode_VirtualKeyToVGUI( ev.key.keysym.sym ) - 1 ), surface );
		CheckModState( app, surface );
		break;
	case SDL_MOUSEMOTION:
		if ( VideoMode_IsWindowed() )
			app->internalCursorMoved( ev.motion.x, ev.motion.y, surface );
		else
		{
			int wW, wT, vW, vT;
			SDL_GetWindowSize( (SDL_Window *)game->GetMainWindow(), &wW, &wT );
			VideoMode_GetCurrentVideoMode( &vW, &vT, NULL );
			int xpos = (float)vW / wW * ev.motion.x;
			int ypos = (float)vT / wT * ev.motion.y;
			float fXCenterDelta = xpos - vW / 2;
			xpos += fXCenterDelta * ( GetXMouseAspectRatioAdjustment() - 1.0 );
			float fYCenterDelta = ypos - vT / 2;
			ypos += fYCenterDelta * ( GetYMouseAspectRatioAdjustment() - 1.0 );
			app->internalCursorMoved( xpos, ypos, surface );
		}
		break;

	case SDL_MOUSEBUTTONDOWN:
	case SDL_MOUSEBUTTONUP:
		{
			MouseCode mouseCode = MOUSE_LEFT;
			switch ( ev.button.button )
			{
			case SDL_BUTTON_LEFT: mouseCode = MOUSE_LEFT; break;
			case SDL_BUTTON_MIDDLE: mouseCode = MOUSE_MIDDLE; break;
			case SDL_BUTTON_RIGHT: mouseCode = MOUSE_RIGHT; break;
			}
			if ( ev.type == SDL_MOUSEBUTTONDOWN )
				app->internalMousePressed( mouseCode, surface );
			else
				app->internalMouseReleased( mouseCode, surface );
		}
		break;
	case SDL_MOUSEWHEEL:
		app->internalMouseWheeled( ev.wheel.y, surface );
		break;
	}
}

void EngineSurfaceWrap::setCursor( vgui::Cursor *cursor )
{
	if ( !mousecontrol->VGUI2MouseControl() && !VGuiWrap2_IsGameUIVisible() &&
		cursor && !_cursorLocked )
	{
		bool bPrevCursorVisible = s_bCursorVisible;
		s_bCursorVisible = true;
		_currentCursor = cursor;
		_emulatedCursor->setImage( _emulatedMouseImage );

		switch ( cursor->getDefaultCursor() )
		{
		case Cursor::dc_none:
			_emulatedCursor->setImage( NULL );
			s_bCursorVisible = false;
			// fall through
		case Cursor::dc_arrow:
		case Cursor::dc_ibeam:
		case Cursor::dc_hourglass:
		case Cursor::dc_crosshair:
		case Cursor::dc_up:
		case Cursor::dc_sizenwse:
		case Cursor::dc_sizenesw:
		case Cursor::dc_sizewe:
		case Cursor::dc_sizens:
		case Cursor::dc_sizeall:
		case Cursor::dc_no:
		case Cursor::dc_hand:
			staticCurrentCursor = staticDefaultCursor[cursor->getDefaultCursor()];
			break;
		default:
			break;
		}

		if ( s_bCursorVisible )
			SDL_SetCursor( staticCurrentCursor );
		if ( !_cursorLocked )
		{
			if ( s_bCursorVisible < bPrevCursorVisible )
			{
				if ( m_rawinput.value && BUsesSDLInput() )
					SDL_SetRelativeMouseMode( SDL_TRUE );
				else
					SDL_ShowCursor( SDL_DISABLE );
				SDL_PumpEvents();
				int deltaX, deltaY;
				SDL_GetRelativeMouseState( &deltaX, &deltaY );
			}
			if ( s_bCursorVisible && !bPrevCursorVisible )
			{
				if ( m_rawinput.value && BUsesSDLInput() )
					SDL_SetRelativeMouseMode( SDL_FALSE );
				else
					SDL_ShowCursor( SDL_ENABLE );
			}
		}
	}
}

void EngineSurfaceWrap::invalidate( vgui::Panel *panel )
{
}

void EngineSurfaceWrap::drawSetTextFont( vgui::Font *font )
{
	staticFont = font;
	if ( !staticFont )
		return;

	staticFontInfoVGUI = NULL;
	bool buildFont = false;
	for ( int i = 0; i < staticFontInfoVGUIDar.getCount(); ++i )
	{
		if ( staticFontInfoVGUIDar[i]->id == staticFont->getId() )
		{
			staticFontInfoVGUI = staticFontInfoVGUIDar[i];
			if ( staticFontInfoVGUI->contextCount != staticContextCount )
			{
				buildFont = true;
				break;
			}
		}
	}
	if ( !staticFontInfoVGUI )
	{
		staticFontInfoVGUI = new FontInfoVGUI();
		staticFontInfoVGUI->id = staticFont->getId();
		staticFontInfoVGUIDar.addElement( staticFontInfoVGUI );
		buildFont = true;
	}
	if ( buildFont )
	{
		staticFontInfoVGUI->contextCount = staticContextCount;
		int currentPage = 0;
		memset( staticRGBA, 0, sizeof( staticRGBA ) );
		int x = 0, y = 0;

		for ( int i = 0; i < 256; ++i )
		{
			int abcA, abcB, abcC;
			staticFont->getCharABCwide( i, abcA, abcB, abcC );
			int wide = staticFont->getWide();
			if ( !isprint( (char)i ) )
				continue;

			int tall = staticFont->getTall();
			if ( x + wide >= s_nFontPageDimension )
			{
				x = 0;
				y += tall + 1;
			}
			if ( y + tall >= s_nFontPageDimension )
			{
				if ( !staticFontInfoVGUI->bindIndex[currentPage] )
				{
					int bindIndex = createNewTextureID();
					staticFontInfoVGUI->bindIndex[currentPage] = bindIndex;
				}
				drawSetTextureRGBA( staticFontInfoVGUI->bindIndex[currentPage], (const char *)staticRGBA, s_nFontPageDimension, s_nFontPageDimension );
				// The final upload below requires a slot even after the loop.
				if ( ++currentPage == s_nFontPages )
					break;
				x = y = 0;
				memset( staticRGBA, 0, sizeof( staticRGBA ) );
			}
			staticFont->getCharRGBA( i, x, y, s_nFontPageDimension, s_nFontPageDimension, staticRGBA );
			staticFontInfoVGUI->pageForChar[i] = currentPage;
			staticFontInfoVGUI->texCoord[i][0] = x / (float)s_nFontPageDimension;
			staticFontInfoVGUI->texCoord[i][1] = y / (float)s_nFontPageDimension;
			staticFontInfoVGUI->texCoord[i][2] = ( x + wide ) / (float)s_nFontPageDimension;
			staticFontInfoVGUI->texCoord[i][3] = ( y + tall ) / (float)s_nFontPageDimension;
			x += wide + 1;
		}

		if ( !staticFontInfoVGUI->bindIndex[currentPage] )
		{
			int bindIndex = createNewTextureID();
			staticFontInfoVGUI->bindIndex[currentPage] = bindIndex;
		}
		drawSetTextureRGBA( staticFontInfoVGUI->bindIndex[currentPage], (const char *)staticRGBA, s_nFontPageDimension, s_nFontPageDimension );
		staticFontInfoVGUI->pageCount = currentPage + 1;
	}
}

void EngineSurfaceWrap::drawPrintText( const char *text, int textLen )
{
	if ( !text || !staticFont || !staticFontInfoVGUI )
		return;

	int x, y;
	drawGetTextPos( x, y );
	int tall = staticFont->getTall();
	for ( int i = 0; i < textLen; ++i )
	{
		uchar ch = text[i];
		int abcA, abcB, abcC;
		staticFont->getCharABCwide( ch, abcA, abcB, abcC );
		x += abcA;
		int wide = staticFont->getWide();
		drawSetTexture( staticFontInfoVGUI->bindIndex[staticFontInfoVGUI->pageForChar[ch]] );
		drawPrintChar( x, y, wide, tall,
			staticFontInfoVGUI->texCoord[ch][0], staticFontInfoVGUI->texCoord[ch][1],
			staticFontInfoVGUI->texCoord[ch][2], staticFontInfoVGUI->texCoord[ch][3] );
		x += wide;
		x += abcC;
	}
	drawSetTextPos( x, y );
}

void EngineSurfaceWrap::createPopup( vgui::Panel *panel )
{
}

void EngineSurfaceWrap::lockCursor( void )
{
	_cursorLocked = true;
}

void EngineSurfaceWrap::unlockCursor( void )
{
	_cursorLocked = false;
	setCursor( _currentCursor );
}

void EngineSurfaceWrap::setTitle( const char *title )
{
}

bool EngineSurfaceWrap::setFullscreenMode( int wide, int tall, int bpp )
{
	return false;
}

void EngineSurfaceWrap::setWindowedMode( void )
{
}

void EngineSurfaceWrap::setAsTopMost( bool state )
{
}

bool EngineSurfaceWrap::hasFocus( void )
{
	return true;
}

bool EngineSurfaceWrap::isWithin( int x, int y )
{
	return true;
}

void EngineSurfaceWrap::pushMakeCurrent( vgui::Panel *panel, bool useInsets )
{
	int insets[4] = { 0, 0, 0, 0 };
	int absExtents[4], clipRect[4];
	if ( useInsets )
		panel->getInset( insets[0], insets[1], insets[2], insets[3] );
	panel->getAbsExtents( absExtents[0], absExtents[1], absExtents[2], absExtents[3] );
	panel->getClipRect( clipRect[0], clipRect[1], clipRect[2], clipRect[3] );
	_engineSurface->pushMakeCurrent( insets, absExtents, clipRect, true );
}

void EngineSurfaceWrap::popMakeCurrent( vgui::Panel *panel )
{
	_engineSurface->popMakeCurrent();
}

void EngineSurfaceWrap::enableMouseCapture( bool state )
{
}

void EngineSurfaceWrap::swapBuffers( void )
{
}

void EngineSurfaceWrap::applyChanges( void )
{
}

void EngineSurfaceWrap::drawFilledRect( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawFilledRect( x0, y0, x1, y1 );
}

void EngineSurfaceWrap::drawOutlinedRect( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawOutlinedRect( x0, y0, x1, y1 );
}

void EngineSurfaceWrap::drawPolyLine( int *px, int *py, int n )
{
	_engineSurface->drawPolyLine( px, py, n );
}

void EngineSurfaceWrap::drawTexturedPolygon( vgui::VGuiVertex *pVertices, int n )
{
	_engineSurface->drawTexturedPolygon( pVertices, n );
}

void EngineSurfaceWrap::drawLine( int x1, int y1, int x2, int y2 )
{
	_engineSurface->drawLine( x1, y1, x2, y2 );
}

void EngineSurfaceWrap::drawSetTextureRGBA( int id, const char *rgba, int wide, int tall )
{
	_engineSurface->drawSetTextureRGBA( id, rgba, wide, tall, false, false );
}

void EngineSurfaceWrap::drawSetTextureBGRA( int id, const char *rgba, int wide, int tall, int hardwareFilter, int hasAlphaChannel )
{
	_engineSurface->drawSetTextureBGRA( id, rgba, wide, tall, hardwareFilter, hasAlphaChannel );
}

void EngineSurfaceWrap::drawUpdateRegionTextureBGRA( int nTextureID, int x, int y, const unsigned char *pchData, int wide, int tall )
{
	_engineSurface->drawUpdateRegionTextureBGRA( nTextureID, x, y, pchData, wide, tall );
}

void EngineSurfaceWrap::drawSetTexture( int id )
{
	_engineSurface->drawSetTexture( id );
}

void EngineSurfaceWrap::drawTexturedRect( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawTexturedRect( x0, y0, x1, y1 );
}

int EngineSurfaceWrap::createNewTextureID( void )
{
	return _engineSurface->createNewTextureID();
}

void EngineSurfaceWrap::drawSetColor( int r, int g, int b, int a )
{
	_engineSurface->drawSetColor( r, g, b, a );
}

void EngineSurfaceWrap::drawSetTextColor( int r, int g, int b, int a )
{
	_engineSurface->drawSetTextColor( r, g, b, a );
}

void EngineSurfaceWrap::drawSetTextPos( int x, int y )
{
	_engineSurface->drawSetTextPos( x, y );
}

void EngineSurfaceWrap::drawGetTextPos( int &x, int &y )
{
	_engineSurface->drawGetTextPos( x, y );
}

void EngineSurfaceWrap::drawPrintChar( int x, int y, int wide, int tall, float s0, float t0, float s1, float t1 )
{
	_engineSurface->drawPrintChar( x, y, wide, tall, s0, t0, s1, t1 );
}

void EngineSurfaceWrap::drawPrintCharAdd( int x, int y, int wide, int tall, float s0, float t0, float s1, float t1 )
{
	_engineSurface->drawPrintCharAdd( x, y, wide, tall, s0, t0, s1, t1 );
}

void EngineSurfaceWrap::GetMousePos( int &x, int &y )
{
	SDL_GetMouseState( &x, &y );
	if ( !VideoMode_IsWindowed() )
	{
		int wW, wT, vW, vT;
		SDL_GetWindowSize( (SDL_Window *)game->GetMainWindow(), &wW, &wT );
		VideoMode_GetCurrentVideoMode( &vW, &vT, NULL );
		x = (float)vW / wW * x;
		y = (float)vT / wT * y;
		const float fXCenterDelta = x - vW / 2;
		x += fXCenterDelta * ( GetXMouseAspectRatioAdjustment() - 1.0 );
		const float fYCenterDelta = y - vT / 2;
		y += fYCenterDelta * ( GetYMouseAspectRatioAdjustment() - 1.0 );
	}
	else
	{
		int wX, wY;
		SDL_GetWindowPosition( (SDL_Window *)game->GetMainWindow(), &wX, &wY );
		x += wX;
		y += wY;
	}
}
