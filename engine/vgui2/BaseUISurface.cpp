#include <SDL2/SDL.h>
#include <wctype.h>
#include <steam/steam_api.h>
#include <fontconfig/fontconfig.h>
#include "BaseUISurface.h"
#include "vgui2/vgui_surfacelib/vgui_key_translation.h"
#include "FontTextureCache.h"
#include "vgui/Dar.h"
#include "vgui/IVGui.h"
#include "vgui/IScheme.h"
#include "vgui/IPanel.h"
#include "vgui/IInput.h"
#include "vgui/Cursor.h"
#include "vgui/VGuiVertex.h"
#include "vgui/IImage.h"
#include "vgui_controls/Controls.h"
#include "vgui_surfacelib/FontManager.h"
#include "html/ichromehtmlwrapper.h"
#include "quakedef.h"
#include "FileSystem.h"
#include "port.h"
#include "qgl.h"
#include "ivideomode.h"
#include "igame.h"

#include "vgui2/src/IInputInternal.h"

int Q_UTF8ToUChar32( const char *pUTF8, uchar32 &uValueOut, bool &bErrorOut );

using namespace vgui2;

extern cl_enginefunc_t gEngfuncs;
extern "C"
{
const char *Key_NameForBinding( const char *pBinding );
int Key_StringToKeynum( char *str );
SDL_Keycode GetSDLKeycodeFromEngineKey( int iKey );
void Cvar_RegisterVariable( cvar_t *variable );
qboolean BUsesSDLInput( void );
extern cvar_t m_rawinput;
extern cvar_t cl_mousegrab;
float GetXMouseAspectRatioAdjustment( void );
float GetYMouseAspectRatioAdjustment( void );
}

template<class T>
inline void vgui2::Dar<T>::MoveElementToEnd( T elem )
{
	if ( _data[_count - 1] == elem )
		return;
	for ( int i = _count - 2; i >= 0; --i )
	{
		if ( _data[i] == elem )
		{
			memmove( &_data[i], &_data[i + 1], sizeof( T ) * ( _count - ( i + 1 ) ) );
			_data[_count - 1] = elem;
			return;
		}
	}
}

template<class T>
inline void vgui2::Dar<T>::InsertElementAt( T elem, int index )
{
	if ( index < 0 || index > _count )
		return;
	if ( index == _count || _count == 0 )
		AddElement( elem );
	else
	{
		AddElement( elem );
		for ( int i = _count - 1; i > index; --i )
			_data[i] = _data[i - 1];
		_data[index] = elem;
	}
}

static SDL_Cursor *staticDefaultCursor[20];
static SDL_Cursor *staticCurrentCursor;
static HWND thisWindow;
static int staticContextCount;
static vgui2::Dar<VPANEL> staticPopupList;
static CFontTextureCache g_FontTextureCache;
BaseUISurface g_BaseUISurface;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( BaseUISurface, ISurface, "VGUI_Surface026", g_BaseUISurface );

vgui2::IInputInternal *g_InputInternal;
bool BaseUISurface::m_bTranslateExtendedKeys = true;
cvar_t sdl_double_click_size = { "sdl_double_click_size", "2" };
cvar_t sdl_double_click_time = { "sdl_double_click_time", "400" };
bool s_bCursorVisible = true;
static bool s_bUsedRawInputLast;

vgui2::IInputInternal *inputinternal( void )
{
	return g_InputInternal;
}

extern "C" vgui2::KeyCode GetVGUI2KeyCodeForBind( const char *bind )
{
	int num = 0;
	const char *keyname = Key_NameForBinding( bind );
	if ( !keyname )
		return KEY_NONE;
	else
	{
		char upperKeyname[256];
		strcpy( upperKeyname, keyname );
		num = Key_StringToKeynum( upperKeyname );
		num = GetSDLKeycodeFromEngineKey( num );
	}
	if ( num > 0 )
		return KeyCode_VirtualKeyToVGUI( num );
	return KEY_NONE;
}

BaseUISurface::BaseUISurface( void )
{
	++staticContextCount;
	_restrictedPanel = 0;
	m_hCurrentFont = 0;
	_cursorLocked = false;
	m_iCurrentTexture = 0;
	m_pChromeController = NULL;
	_proportionalBaseWidth = BASE_WIDTH;
	_proportionalBaseHeight = BASE_HEIGHT;
	_proportionalBaseWidth_HD = BASE_WIDTH_HD;
	_proportionalBaseHeight_HD = BASE_HEIGHT_HD;
	_needMouse = true;
	_needKB = true;
	m_bVGUI2MouseControl = false;
	m_bFullScreen = false;
	m_deltax = m_deltay = 0;
	m_bSupportsEsc = false;
	m_bTranslateExtendedKeys = true;

	if ( !SDL_WasInit( SDL_INIT_VIDEO ) )
	{
		SDL_SetHint( "SDL_VIDEO_X11_XRANDR", "1" );
		SDL_SetHint( "SDL_VIDEO_X11_XVIDMODE", "1" );
		SDL_InitSubSystem( SDL_INIT_VIDEO );
	}

	staticDefaultCursor[dc_none] = NULL;
	staticDefaultCursor[dc_arrow] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_ARROW );
	staticDefaultCursor[dc_ibeam] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_IBEAM );
	staticDefaultCursor[dc_hourglass] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_WAIT );
	staticDefaultCursor[dc_crosshair] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_CROSSHAIR );
	staticDefaultCursor[dc_up] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENS );
	staticDefaultCursor[dc_sizenwse] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENWSE );
	staticDefaultCursor[dc_sizenesw] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENESW );
	staticDefaultCursor[dc_sizewe] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZEWE );
	staticDefaultCursor[dc_sizens] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZENS );
	staticDefaultCursor[dc_sizeall] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_SIZEALL );
	staticDefaultCursor[dc_no] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_NO );
	staticDefaultCursor[dc_hand] = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_HAND );
	staticCurrentCursor = staticDefaultCursor[dc_arrow];
}

BaseUISurface::~BaseUISurface( void )
{
	m_bAllowJavaScript = false;
}

void BaseUISurface::Init( vgui2::VPANEL embeddedPanel, IEngineSurface *engineSurface, IHTMLChromeController *pChromeController )
{
	_engineSurface = engineSurface;
	SetEmbeddedPanel( embeddedPanel );
	if ( SteamApps() )
		SetLanguage( SteamApps()->GetCurrentGameLanguage() );
	m_pEmulatedMouseImage = scheme()->GetImage( "gfx/vgui/mouse", false );
	AddCustomFontFile( "valve/resource/marlett.ttf" );
	Cvar_RegisterVariable( &sdl_double_click_size );
	Cvar_RegisterVariable( &sdl_double_click_time );
	m_pChromeController = pChromeController;
	if ( m_pChromeController )
	{
		m_pChromeController->Init( "htmlcache", "htmlcookies" );
		m_pChromeController->SetCefThreadTargetFrameRate( 60 );
	}
}

void BaseUISurface::SetEmbeddedPanel( vgui2::VPANEL panel )
{
	_embeddedPanel = panel;
}

void BaseUISurface::Shutdown( void )
{
	if ( m_pChromeController )
		m_pChromeController->Shutdown();
	m_CustomFontFileNames.RemoveAll();
	for ( int i = 0; i < sizeof( staticDefaultCursor ) / sizeof( staticDefaultCursor[0] ); ++i )
	{
		if ( staticDefaultCursor[i] )
			SDL_FreeCursor( staticDefaultCursor[i] );
	}
	staticPopupList.RemoveAll();
}

void BaseUISurface::GetProportionalBase( int &width, int &height )
{
	int wide, tall;
	GetScreenSize( wide, tall );
	width = min( _proportionalBaseWidth, wide );
	height = min( _proportionalBaseHeight, tall );
}

void BaseUISurface::GetHDProportionalBase( int &width, int &height )
{
	int wide, tall;
	GetScreenSize( wide, tall );
	width = min( _proportionalBaseWidth_HD, wide );
	height = min( _proportionalBaseHeight_HD, tall );
}

vgui2::VPANEL BaseUISurface::GetTopmostPopup( void )
{
	return staticPopupList.GetCount() ? staticPopupList[staticPopupList.GetCount() - 1] : 0;
}

vgui2::VPANEL BaseUISurface::GetEmbeddedPanel( void )
{
	return _embeddedPanel;
}

void BaseUISurface::RunFrame( void )
{
	if ( m_pChromeController )
		m_pChromeController->RunFrame();
}

void BaseUISurface::SetScreenBounds( int x, int y, int wide, int tall )
{
	m_iSurfaceBounds[0] = x;
	m_iSurfaceBounds[1] = y;
	m_iSurfaceBounds[2] = wide;
	m_iSurfaceBounds[3] = tall;
}

void BaseUISurface::GetAbsoluteWindowBounds( int &x, int &y, int &wide, int &tall )
{
	x = m_iSurfaceBounds[0];
	y = m_iSurfaceBounds[1];
	wide = m_iSurfaceBounds[2];
	tall = m_iSurfaceBounds[3];
}

void BaseUISurface::GetScreenSize( int &wide, int &tall )
{
	SCREENINFO screenInfo;
	screenInfo.iSize = sizeof( screenInfo );
	gEngfuncs.pfnGetScreenInfo( &screenInfo );
	wide = screenInfo.iWidth;
	tall = screenInfo.iHeight;
}

static void CheckModifierDiff( uint32 diff, uint32 mask, uint32 old, vgui2::KeyCode code )
{
	if ( diff & mask )
	{
		if ( old & mask )
			inputinternal()->InternalKeyCodeReleased( code );
		else
		{
			inputinternal()->InternalKeyCodePressed( code );
			inputinternal()->InternalKeyCodeTyped( code );
		}
	}
}

static void CheckModState( void )
{
	static uint32 s_lastModifierCode;
	uint32 diff = s_lastModifierCode ^ SDL_GetModState();
	CheckModifierDiff( diff, KMOD_LSHIFT, s_lastModifierCode, KEY_LSHIFT );
	CheckModifierDiff( diff, KMOD_LALT, s_lastModifierCode, KEY_LALT );
	CheckModifierDiff( diff, KMOD_LCTRL, s_lastModifierCode, KEY_LCONTROL );
	CheckModifierDiff( diff, KMOD_RSHIFT, s_lastModifierCode, KEY_LSHIFT );
	CheckModifierDiff( diff, KMOD_RALT, s_lastModifierCode, KEY_RALT );
	CheckModifierDiff( diff, KMOD_RCTRL, s_lastModifierCode, KEY_RCONTROL );
	CheckModifierDiff( diff, KMOD_CAPS, s_lastModifierCode, KEY_CAPSLOCK );
	CheckModifierDiff( diff, KMOD_LGUI, s_lastModifierCode, KEY_LWIN );
	CheckModifierDiff( diff, KMOD_RGUI, s_lastModifierCode, KEY_RWIN );
	s_lastModifierCode = SDL_GetModState();
}

void BaseUISurface::AppHandler( void *event, void *userData )
{
	SDL_Event ev = *(SDL_Event *)event;
	switch ( ev.type )
	{
	case SDL_KEYDOWN:
		inputinternal()->InternalKeyCodePressed( KeyCode_VirtualKeyToVGUI( ev.key.keysym.sym ) );
		inputinternal()->InternalKeyCodeTyped( KeyCode_VirtualKeyToVGUI( ev.key.keysym.sym ) );
		CheckModState();
		break;
	case SDL_KEYUP:
		inputinternal()->InternalKeyCodeReleased( KeyCode_VirtualKeyToVGUI( ev.key.keysym.sym ) );
		CheckModState();
		break;
	case SDL_TEXTINPUT:
		for ( int i = 0; i < sizeof( ev.text.text ) && ev.text.text[i]; )
		{
			bool bError;
			uchar32 uVal;
			int cb = Q_UTF8ToUChar32( &ev.text.text[i], uVal, bError );
			if ( bError )
				break;
			inputinternal()->InternalKeyTyped( uVal );
			i += cb;
		}
		break;

	case SDL_MOUSEMOTION:
		if ( VideoMode_IsWindowed() )
			inputinternal()->InternalCursorMoved( ev.motion.x, ev.motion.y );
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
			inputinternal()->InternalCursorMoved( xpos, ypos );
		}
		m_deltax += ev.motion.xrel;
		m_deltay += ev.motion.yrel;
		break;

	case SDL_MOUSEBUTTONDOWN:
	case SDL_MOUSEBUTTONUP:
		{
			MouseCode mouseCode;
			switch ( ev.button.button )
			{
			case SDL_BUTTON_MIDDLE: mouseCode = MOUSE_MIDDLE; break;
			case SDL_BUTTON_RIGHT: mouseCode = MOUSE_RIGHT; break;
			case SDL_BUTTON_X1:
			case 6:
			case 8: mouseCode = MOUSE_4; break;
			case SDL_BUTTON_X2:
			case 7:
			case 9: mouseCode = MOUSE_5; break;
			default: mouseCode = MOUSE_LEFT; break;
			}
			if ( ev.type == SDL_MOUSEBUTTONDOWN )
			{
				// The elapsed SDL tick count is compared as a signed 32-bit interval.
				bool bDoublePress = m_bGotMouseButtonDown &&
					(int)(ev.button.timestamp - m_MouseButtonDownTimeStamp) <= sdl_double_click_time.value &&
					abs( ev.button.x - m_MouseButtonDownX ) <= sdl_double_click_size.value &&
					abs( ev.button.y - m_MouseButtonDownY ) <= sdl_double_click_size.value;
				if ( bDoublePress )
				{
					m_bGotMouseButtonDown = false;
					inputinternal()->InternalMouseDoublePressed( mouseCode );
				}
				else
				{
					m_MouseButtonDownTimeStamp = ev.button.timestamp;
					m_MouseButtonDownX = ev.button.x;
					m_MouseButtonDownY = ev.button.y;
					m_bGotMouseButtonDown = true;
					inputinternal()->InternalMousePressed( mouseCode );
				}
			}
			else
				inputinternal()->InternalMouseReleased( mouseCode );
		}
		break;
	case SDL_MOUSEWHEEL:
		inputinternal()->InternalMouseWheeled( ev.wheel.y );
		break;
	}
}

void BaseUISurface::CalculateMouseVisible( void )
{
	if ( m_bIgnoreMouseVisCalc )
		return;
	_needMouse = false;
	_needKB = false;
	int i;
	for ( i = 0; i < surface()->GetPopupCount(); ++i )
	{
		int pop = surface()->GetPopup( i );
		bool isVisible = ipanel()->IsVisible( pop );
		int p = ipanel()->GetParent( pop );
		while ( p && isVisible )
		{
			isVisible = ipanel()->IsVisible( p );
			if ( !isVisible )
				break;
			p = ipanel()->GetParent( p );
		}
		if ( isVisible )
		{
			_needMouse |= ipanel()->IsMouseInputEnabled( pop );
			_needKB |= ipanel()->IsKeyBoardInputEnabled( pop );
		}
	}
	UnlockCursor();
	if ( _needMouse )
		SetCursor( dc_arrow );
	else
	{
		SetCursor( dc_none );
		LockCursor();
	}
}

bool BaseUISurface::NeedKBInput( void )
{
	return _needKB;
}

bool BaseUISurface::IsCursorVisible( void )
{
	return _currentCursor != dc_none;
}

void BaseUISurface::SetCursor( vgui2::HCursor cursor )
{
	_currentCursor = cursor;
	if ( !_cursorLocked )
	{
		bool bPrevCursorVisible = s_bCursorVisible;
		s_bCursorVisible = true;
		if ( cursor == dc_user )
		{
			s_bCursorVisible = false;
			staticCurrentCursor = NULL;
		}
		else
		{
			switch ( cursor )
			{
			case dc_none:
				s_bCursorVisible = false;
				// fall through
			case dc_arrow:
			case dc_ibeam:
			case dc_hourglass:
			case dc_crosshair:
			case dc_up:
			case dc_sizenwse:
			case dc_sizenesw:
			case dc_sizewe:
			case dc_sizens:
			case dc_sizeall:
			case dc_no:
			case dc_hand:
				staticCurrentCursor = staticDefaultCursor[cursor];
				break;
			default:
				break;
			}
		}
		if ( s_bCursorVisible )
			SDL_SetCursor( staticCurrentCursor );

		bool bUseRawInput = m_rawinput.value && BUsesSDLInput();
		if ( s_bUsedRawInputLast != bUseRawInput )
		{
			if ( !bPrevCursorVisible )
				SDL_ShowCursor( SDL_ENABLE );
			else
				SDL_SetRelativeMouseMode( SDL_FALSE );
			s_bUsedRawInputLast = bUseRawInput;
		}
		if ( !s_bCursorVisible && bPrevCursorVisible )
		{
			if ( bUseRawInput )
				SDL_SetRelativeMouseMode( SDL_TRUE );
			else
				SDL_ShowCursor( SDL_DISABLE );
			if ( cl_mousegrab.value )
				SDL_SetWindowGrab( (SDL_Window *)game->GetMainWindow(), SDL_TRUE );
			SDL_PumpEvents();
			int deltaX, deltaY;
			SDL_GetRelativeMouseState( &deltaX, &deltaY );
			game->SetCursorVisible( s_bCursorVisible );
		}
		if ( s_bCursorVisible && !bPrevCursorVisible )
		{
			if ( bUseRawInput )
				SDL_SetRelativeMouseMode( SDL_FALSE );
			else
				SDL_ShowCursor( SDL_ENABLE );
			if ( cl_mousegrab.value )
				SDL_SetWindowGrab( (SDL_Window *)game->GetMainWindow(), SDL_FALSE );
			SDL_PumpEvents();
			int deltaX, deltaY;
			SDL_GetRelativeMouseState( &deltaX, &deltaY );
			game->SetCursorVisible( s_bCursorVisible );
		}
	}
}

void BaseUISurface::DrawSetTextFont( vgui2::HFont font )
{
	m_hCurrentFont = font;
}

void BaseUISurface::DrawUnicodeChar( wchar_t ch )
{
	if ( !m_hCurrentFont )
		return;
	int x, y;
	DrawGetTextPos( x, y );
	int tall = GetFontTall( m_hCurrentFont );
	int currentTextureID = -1;
	int abcA, abcB, abcC;
	GetCharABCwide( m_hCurrentFont, ch, abcA, abcB, abcC );
	bool bUnderlined = FontManager().GetFontUnderlined( m_hCurrentFont );
	x += abcA;
	int wide = abcB;
	if ( bUnderlined )
	{
		wide += abcA + abcC;
		x -= abcA;
	}

	int newTexID = 0;
	float texCoords[4];
	if ( !g_FontTextureCache.GetTextureForChar( m_hCurrentFont, ch, &newTexID, texCoords ) )
		return;
	if ( newTexID != currentTextureID )
	{
		currentTextureID = newTexID;
		DrawSetTexture( currentTextureID );
	}
	DrawPrintChar( x, y, wide, tall, texCoords[0], texCoords[1], texCoords[2], texCoords[3] );
	x += wide;
	if ( !bUnderlined )
		x += abcC;
	DrawSetTextPos( x, y );
}

void BaseUISurface::DrawUnicodeCharAdd( wchar_t wch )
{
	if ( !m_hCurrentFont )
		return;
	int x, y;
	DrawGetTextPos( x, y );
	int tall = GetFontTall( m_hCurrentFont );
	int currentTextureID = -1;
	int abcA, abcB, abcC;
	GetCharABCwide( m_hCurrentFont, wch, abcA, abcB, abcC );
	x += abcA;
	int wide = abcB;

	int newTexID = 0;
	float texCoords[4];
	if ( !g_FontTextureCache.GetTextureForChar( m_hCurrentFont, wch, &newTexID, texCoords ) )
		return;
	if ( newTexID != currentTextureID )
	{
		currentTextureID = newTexID;
		DrawSetTexture( currentTextureID );
	}
	_engineSurface->drawPrintCharAdd( x, y, wide, tall, texCoords[0], texCoords[1], texCoords[2], texCoords[3] );
	x += wide;
	x += abcC;
	DrawSetTextPos( x, y );
}

void BaseUISurface::DrawFlushText( void )
{
	_engineSurface->drawFlushText();
}

void BaseUISurface::CreateBrowser( vgui2::VPANEL panel, IHTMLResponses *pBrowser, bool bPopupWindow, const char *pchUserAgentIdentifier )
{
	if ( m_pChromeController )
		m_pChromeController->CreateBrowser( pBrowser, false, "Valve Half-Life" );
}

void BaseUISurface::RemoveBrowser( vgui2::VPANEL panel, IHTMLResponses *pBrowser )
{
	if ( m_pChromeController )
		m_pChromeController->RemoveBrowser( pBrowser );
}

void BaseUISurface::DrawPrintText( const wchar_t *text, int textLen )
{
	if ( !text )
		return;
	for ( int i = 0; i < textLen; ++i )
		DrawUnicodeChar( text[i] );
}

void BaseUISurface::CreatePopup( vgui2::VPANEL panel, bool minimised, bool showTaskbarIcon, bool disabled, bool mouseInput, bool kbInput )
{
	if ( !ipanel()->GetParent( panel ) )
		ipanel()->SetParent( panel, GetEmbeddedPanel() );
	ipanel()->SetPopup( panel, true );
	staticPopupList.PutElement( panel );
	ipanel()->SetKeyBoardInputEnabled( panel, kbInput );
	ipanel()->SetMouseInputEnabled( panel, mouseInput );
}

void BaseUISurface::LockCursor( void )
{
	_cursorLocked = true;
}

void BaseUISurface::UnlockCursor( void )
{
	_cursorLocked = false;
}

void BaseUISurface::SetTitle( vgui2::VPANEL panel, const wchar_t *title )
{
}

bool BaseUISurface::setFullscreenMode( int wide, int tall, int bpp )
{
	m_bFullScreen = true;
	return false;
}

void BaseUISurface::setWindowedMode( void )
{
	m_bFullScreen = false;
}

void BaseUISurface::SetAsTopMost( bool state )
{
}

void BaseUISurface::SetAsToolBar( bool state )
{
}

bool BaseUISurface::SupportsFeature( vgui2::ISurface::SurfaceFeature_e feature )
{
	switch ( feature )
	{
	case ANTIALIASED_FONTS:
	case DROPSHADOW_FONTS:
#ifdef SW_ENGINE
		return false;
#else
		return true;
#endif
	case ESCAPE_KEY:
		return m_bSupportsEsc;
	default:
		return false;
	}
}

bool BaseUISurface::HasFocus( void )
{
	return true;
}

void BaseUISurface::SetTopLevelFocus( vgui2::VPANEL subFocus )
{
	while ( subFocus )
	{
		if ( ipanel()->IsPopup( subFocus ) )
		{
			BringToFront( subFocus );
			break;
		}
		subFocus = ipanel()->GetParent( subFocus );
	}
}

bool BaseUISurface::IsWithin( int x, int y )
{
	return true;
}

void BaseUISurface::PushMakeCurrent( vgui2::VPANEL panel, bool useInsets )
{
	m_iCurrentTexture = 0;
	int insets[4] = { 0, 0, 0, 0 };
	int absExtents[4], clipRect[4], wide, tall;
	if ( useInsets )
		ipanel()->GetInset( panel, insets[0], insets[1], insets[2], insets[3] );
	ipanel()->GetAbsPos( panel, absExtents[0], absExtents[1] );
	ipanel()->GetSize( panel, wide, tall );
	absExtents[2] = absExtents[0] + wide;
	absExtents[3] = absExtents[1] + tall;
	ipanel()->GetClipRect( panel, clipRect[0], clipRect[1], clipRect[2], clipRect[3] );
	_engineSurface->pushMakeCurrent( insets, absExtents, clipRect, false );
}

void BaseUISurface::PopMakeCurrent( vgui2::VPANEL panel )
{
	_engineSurface->popMakeCurrent();
}

void BaseUISurface::EnableMouseCapture( bool state )
{
}

void BaseUISurface::EnableMouseCapture( vgui2::VPANEL panel, bool state )
{
}

void BaseUISurface::Invalidate( vgui2::VPANEL panel )
{
}

void BaseUISurface::SwapBuffers( vgui2::VPANEL panel )
{
}

void BaseUISurface::PanelRequestFocus( vgui2::VPANEL panel )
{
}

void BaseUISurface::SetPanelVisible( vgui2::VPANEL panel, bool state )
{
}

void BaseUISurface::ApplyChanges( void )
{
}

void BaseUISurface::DrawFilledRect( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawFilledRect( x0, y0, x1, y1 );
}

void BaseUISurface::DrawOutlinedRect( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawOutlinedRect( x0, y0, x1, y1 );
}

void BaseUISurface::DrawLine( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawLine( x0, y0, x1, y1 );
}

void BaseUISurface::DrawPolyLine( int *px, int *py, int n )
{
	_engineSurface->drawPolyLine( px, py, n );
}

void BaseUISurface::DrawTexturedPolygon( vgui2::VGuiVertex *pVertices, int n )
{
	_engineSurface->drawTexturedPolygon( (vgui::VGuiVertex *)pVertices, n );
}

void BaseUISurface::DrawSetSubTextureRGBA( int textureID, int drawX, int drawY, const unsigned char *rgba, int subTextureWide, int subTextureTall )
{
	_engineSurface->drawSetSubTextureRGBA( textureID, drawX, drawY, rgba, subTextureWide, subTextureTall );
}

void BaseUISurface::DrawSetTexture( int id )
{
	if ( id != m_iCurrentTexture )
	{
		_engineSurface->drawSetTexture( id );
		m_iCurrentTexture = id;
	}
}

void BaseUISurface::DrawTexturedRect( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawTexturedRect( x0, y0, x1, y1 );
}

void BaseUISurface::DrawTexturedRectAdd( int x0, int y0, int x1, int y1 )
{
	_engineSurface->drawTexturedRectAdd( x0, y0, x1, y1 );
}

int BaseUISurface::CreateNewTextureID( bool procedural )
{
	return _engineSurface->createNewTextureID();
}

void BaseUISurface::DrawSetColor( int r, int g, int b, int a )
{
	_engineSurface->drawSetColor( r, g, b, 255 - a );
}

void BaseUISurface::DrawSetColor( Color col )
{
	DrawSetColor( col[0], col[1], col[2], col[3] );
}

void BaseUISurface::DrawSetTextColor( int r, int g, int b, int a )
{
	_engineSurface->drawSetTextColor( r, g, b, 255 - a );
}

void BaseUISurface::DrawSetTextColor( Color col )
{
	DrawSetTextColor( col[0], col[1], col[2], col[3] );
}

void BaseUISurface::DrawSetTextPos( int x, int y )
{
	_engineSurface->drawSetTextPos( x, y );
}

void BaseUISurface::DrawGetTextPos( int &x, int &y )
{
	_engineSurface->drawGetTextPos( x, y );
}

void BaseUISurface::DrawPrintChar( int x, int y, int wide, int tall, float s0, float t0, float s1, float t1 )
{
	_engineSurface->drawPrintChar( x, y, wide, tall, s0, t0, s1, t1 );
}

void BaseUISurface::AddPanel( vgui2::VPANEL panel )
{
	if ( ipanel()->IsPopup( panel ) )
		CreatePopup( panel, false, false, false, true, true );
}

void BaseUISurface::ReleasePanel( vgui2::VPANEL panel )
{
	staticPopupList.RemoveElement( panel );
	if ( panel == _restrictedPanel )
		_restrictedPanel = 0;
}

void BaseUISurface::MovePopupToFront( vgui2::VPANEL panel )
{
	staticPopupList.MoveElementToEnd( panel );
}

void BaseUISurface::MovePopupToBack( vgui2::VPANEL panel )
{
	staticPopupList.RemoveElement( panel );
	staticPopupList.InsertElementAt( panel, 0 );
}

bool BaseUISurface::ShouldPaintChildPanel( vgui2::VPANEL panel )
{
	if ( _restrictedPanel && !ipanel()->HasParent( panel, _restrictedPanel ) )
		return false;
	bool isPopup = ipanel()->IsPopup( panel );
	if ( isPopup )
	{
		int index = staticPopupList.FindElement( panel );
		if ( index != -1 )
			ipanel()->Render_SetPopupVisible( staticPopupList[index], true );
	}
	return !isPopup;
}

void BaseUISurface::DrawSetTextureFile( int id, const char *filename, int hardwareFilter, bool forceReload )
{
	_engineSurface->drawSetTextureFile( id, filename, hardwareFilter, forceReload );
}

void BaseUISurface::DrawSetTextureRGBA( int id, const unsigned char *rgba, int wide, int tall, int hardwareFilter, bool forceReload )
{
	_engineSurface->drawSetTextureRGBA( id, (const char *)rgba, wide, tall, hardwareFilter, false );
}

void BaseUISurface::DrawSetTextureRGBAWithAlphaChannel( int id, const unsigned char *rgba, int wide, int tall, int hardwareFilter, bool forceReload )
{
	_engineSurface->drawSetTextureRGBA( id, (const char *)rgba, wide, tall, hardwareFilter, true );
}

void BaseUISurface::DrawGetTextureSize( int id, int &wide, int &tall )
{
	_engineSurface->drawGetTextureSize( id, wide, tall );
}

bool BaseUISurface::IsTextureIDValid( int id )
{
	return _engineSurface->isTextureIdValid( id ) != 0;
}

void BaseUISurface::PlaySound( const char *fileName )
{
	gEngfuncs.pfnPlaySoundByName( (char *)fileName, 1.0f );
}

void BaseUISurface::SetNotifyIcon( vgui2::Image *, vgui2::VPANEL, const char * )
{
}

bool BaseUISurface::IsMinimized( vgui2::VPANEL panel )
{
	return ipanel()->Plat( panel ) == (SurfacePlat *)1;
}

void BaseUISurface::SetMinimized( vgui2::VPANEL VPanel, bool state )
{
	if ( state )
	{
		ipanel()->SetPlat( VPanel, (SurfacePlat *)1 );
		ipanel()->SetVisible( VPanel, false );
	}
	else
		ipanel()->SetPlat( VPanel, NULL );
}

void BaseUISurface::FlashWindow( vgui2::VPANEL, bool )
{
}

void BaseUISurface::BringToFront( vgui2::VPANEL panel )
{
	ipanel()->MoveToFront( panel );
	if ( ipanel()->IsPopup( panel ) )
		staticPopupList.MoveElementToEnd( panel );
}

void BaseUISurface::SetForegroundWindow( vgui2::VPANEL panel )
{
	BringToFront( panel );
}

void BaseUISurface::SetModalPanel( vgui2::VPANEL )
{
}

vgui2::VPANEL BaseUISurface::GetModalPanel( void )
{
	return _restrictedPanel;
}

bool BaseUISurface::SetWatchForComputerUse( bool state )
{
	return false;
}

double BaseUISurface::GetTimeSinceLastUse( void )
{
	return 0.0;
}

int BaseUISurface::GetPopupCount( void )
{
	return staticPopupList.GetCount();
}

vgui2::VPANEL BaseUISurface::GetPopup( int index )
{
	return staticPopupList[index];
}

void BaseUISurface::InternalSolveTraverse( vgui2::VPANEL panel )
{
	ipanel()->Solve( panel );
	for ( int i = 0; i < ipanel()->GetChildCount( panel ); ++i )
	{
		VPANEL child = ipanel()->GetChild( panel, i );
		if ( ipanel()->IsVisible( child ) )
			InternalSolveTraverse( child );
	}
}

void BaseUISurface::InternalThinkTraverse( vgui2::VPANEL panel )
{
	ipanel()->Think( panel );
	for ( int i = 0; i < ipanel()->GetChildCount( panel ); ++i )
	{
		VPANEL child = ipanel()->GetChild( panel, i );
		if ( ipanel()->IsVisible( child ) )
			InternalThinkTraverse( child );
	}
}

void BaseUISurface::InternalSchemeSettingsTraverse( vgui2::VPANEL panel, bool forceApplySchemeSettings )
{
	for ( int i = 0; i < ipanel()->GetChildCount( panel ); ++i )
	{
		VPANEL child = ipanel()->GetChild( panel, i );
		if ( forceApplySchemeSettings || ipanel()->IsVisible( child ) )
			InternalSchemeSettingsTraverse( child, forceApplySchemeSettings );
	}
	ipanel()->PerformApplySchemeSettings( panel );
}

void BaseUISurface::SolveTraverse( vgui2::VPANEL panel, bool forceApplySchemeSettings )
{
	InternalSchemeSettingsTraverse( panel, forceApplySchemeSettings );
	InternalThinkTraverse( panel );
	InternalSolveTraverse( panel );
}

void BaseUISurface::RestrictPaintToSinglePanel( vgui2::VPANEL panel )
{
	_restrictedPanel = panel;
	input()->SetAppModalSurface( panel );
}

void BaseUISurface::PaintTraverse( vgui2::VPANEL panel )
{
	if ( !ipanel()->IsVisible( panel ) )
		return;

	if ( panel == GetEmbeddedPanel() )
	{
		VPANEL renderpanel = panel;
		if ( _restrictedPanel )
			renderpanel = _restrictedPanel;
		int i;
		for ( i = 0; i < staticPopupList.GetCount(); ++i )
			ipanel()->Render_SetPopupVisible( staticPopupList[i], false );
		ipanel()->PaintTraverse( renderpanel, true, true );
		for ( i = 0; i < staticPopupList.GetCount(); ++i )
		{
			if ( ipanel()->Render_GetPopupVisible( staticPopupList[i] ) )
				ipanel()->PaintTraverse( staticPopupList[i], true, true );
		}
	}
	else
		ipanel()->PaintTraverse( panel, true, true );
}

vgui2::HFont BaseUISurface::CreateFont( void )
{
	return FontManager().CreateFont();
}

bool BaseUISurface::AddGlyphSetToFont( vgui2::HFont font, const char *windowsFontName, int tall, int weight, int blur, int scanlines, int flags, int lowRange, int highRange )
{
	return FontManager().AddGlyphSetToFont( font, windowsFontName, tall, weight, blur, scanlines, flags );
}

int BaseUISurface::GetFontTall( vgui2::HFont font )
{
	return FontManager().GetFontTall( font );
}

int BaseUISurface::GetFontBlur( vgui2::HFont font )
{
	return FontManager().GetFontBlur( font );
}

bool BaseUISurface::IsAdditive( vgui2::HFont font )
{
	return FontManager().IsAdditive( font );
}

int BaseUISurface::GetFontAscent( vgui2::HFont font, wchar_t wch )
{
	return FontManager().GetFontAscent( font, wch );
}

void BaseUISurface::GetCharABCwide( vgui2::HFont font, int ch, int &a, int &b, int &c )
{
	FontManager().GetCharABCwide( font, ch, a, b, c );
}

int BaseUISurface::GetCharacterWidth( vgui2::HFont font, int ch )
{
	return FontManager().GetCharacterWidth( font, ch );
}

void BaseUISurface::GetTextSize( vgui2::HFont font, const wchar_t *text, int &wide, int &tall )
{
	FontManager().GetTextSize( font, text, wide, tall );
}

bool BaseUISurface::AddCustomFontFile( const char *fontFileName )
{
	char fullPath[4096];
	filesystem()->GetLocalPath( fontFileName, fullPath, sizeof( fullPath ) );
	m_CustomFontFileNames.AddToTail( CUtlSymbol( fontFileName ) );
	return FcInit() == FcTrue && FcConfigAppFontAddFile( NULL, (const FcChar8 *)fullPath ) == FcTrue;
}

void BaseUISurface::GetWorkspaceBounds( int &x, int &y, int &wide, int &tall )
{
	x = 0;
	y = 0;
	ipanel()->GetSize( _embeddedPanel, wide, tall );
}

void BaseUISurface::GetMouseDelta( int *x, int *y )
{
	*x = m_deltax;
	*y = m_deltay;
	m_deltax = m_deltay = 0;
}

void BaseUISurface::SurfaceGetCursorPos( int &x, int &y )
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
}

void BaseUISurface::SurfaceSetCursorPos( int x, int y )
{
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
	SDL_WarpMouseInWindow( (SDL_Window *)game->GetMainWindow(), x, y );
}

bool BaseUISurface::DeleteTextureByID( int id )
{
#ifdef SW_ENGINE
	return false;
#else
	qglDeleteTextures( 1, (const GLuint *)&id );
	return true;
#endif
}

void BaseUISurface::DrawUpdateRegionTextureBGRA( int nTextureID, int x, int y, const unsigned char *pchData, int wide, int tall )
{
	_engineSurface->drawUpdateRegionTextureBGRA( nTextureID, x, y, pchData, wide, tall );
}

void BaseUISurface::DrawSetTextureBGRA( int id, const unsigned char *rgba, int wide, int tall )
{
	_engineSurface->drawSetTextureBGRA( id, (const char *)rgba, wide, tall, true, false );
}
