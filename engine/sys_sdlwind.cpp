#include "SteamCommon.h"
#include <steam/steam_api.h>
#include <algorithm>
#include <SDL2/SDL.h>
#include "vgui2/BaseUISurface.h"
#include "quakedef.h"
#include "qgl.h"
#include "igame.h"
#include "iengine.h"
#include "ivideomode.h"
#include "cd.h"
#include "webm_video.h"
#include "keydefs.h"
#include "dll_state.h"

extern "C"
{
qboolean BUsesSDLInput( void );
extern cvar_t cl_mousegrab;
extern cvar_t cl_skipvid;
extern cvar_t m_rawinput;
extern keydest_t key_dest;
extern char chat_buffer[120];
extern int chat_bufferlen;
extern char g_szfullClientName[512];
extern const char *gl_renderer;
qboolean BIsValveGame( void );
int GetGameAppID( void );
int VGuiWrap2_IsGameUIVisible( void );
void VGui_CallEngineSurfaceAppHandler( void *event, void *userData );
void ClientDLL_IN_Accumulate( void );
void ClientDLL_ActivateMouse( void );
void ClientDLL_DeactivateMouse( void );
byte *COM_LoadFile( char *path, int usehunk, int *pLength );
qboolean LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height );
}

void ClearIOStates( void );

class CGame : public IGame
{
	bool m_bActiveApp;
	SDL_Window *m_hSDLWindow;
	SDL_GLContext m_hSDLGLContext;
	SDL_Renderer *m_hSDLRenderer;
	bool m_bCreatedRenderer;
	bool m_bExpectSyntheticMouseMotion;
	int m_nMouseTargetX;
	int m_nMouseTargetY;
	int m_nWarpDelta;
	bool m_bCursorVisible;
	int m_x;
	int m_y;
	int m_width;
	int m_height;
	bool m_bMultiplayer;
	bool m_bLegacyRender;

public:
	CGame( void );
	virtual ~CGame( void );
	virtual bool Init(void *);
	virtual bool Shutdown( void );
	virtual bool CreateGameWindow( void );
	virtual void SleepUntilInput(int);
	virtual HWND GetMainWindow( void );
	virtual HWND *GetMainWindowAddress( void );
	virtual void SetWindowXY(int, int);
	virtual void SetWindowSize(int, int);
	virtual void GetWindowRect(int *, int *, int *, int *);
	virtual bool IsActiveApp( void );
	virtual bool IsMultiplayer( void );
	virtual void PlayStartupVideos( void );
	virtual void PlayAVIAndWait(const char *);
	void AppActivate(bool);
	virtual void SetCursorVisible(bool);
	virtual bool OnlyLegacyRender( void ) const { return m_bLegacyRender; }

private:
	void SetActiveApp(bool);
	void ClearScreen( void );
};


enum mouse_keys
{
	LEFT = 1,
	RIGHT = 2,
	MIDDLE = 4,
	MOUSE4 = 8,
	MOUSE5 = 16,
};

static_assert( sizeof( CGame ) == 60, "CGame ABI" );

static CGame g_Game;
IGame *game = &g_Game;

static int SDLKeysymToKeyCode( SDL_Keysym keysym )
{
	switch ( keysym.scancode )
	{
	case SDL_SCANCODE_A: return 'a';
	case SDL_SCANCODE_B: return 'b';
	case SDL_SCANCODE_C: return 'c';
	case SDL_SCANCODE_D: return 'd';
	case SDL_SCANCODE_E: return 'e';
	case SDL_SCANCODE_F: return 'f';
	case SDL_SCANCODE_G: return 'g';
	case SDL_SCANCODE_H: return 'h';
	case SDL_SCANCODE_I: return 'i';
	case SDL_SCANCODE_J: return 'j';
	case SDL_SCANCODE_K: return 'k';
	case SDL_SCANCODE_L: return 'l';
	case SDL_SCANCODE_M: return 'm';
	case SDL_SCANCODE_N: return 'n';
	case SDL_SCANCODE_O: return 'o';
	case SDL_SCANCODE_P: return 'p';
	case SDL_SCANCODE_Q: return 'q';
	case SDL_SCANCODE_R: return 'r';
	case SDL_SCANCODE_S: return 's';
	case SDL_SCANCODE_T: return 't';
	case SDL_SCANCODE_U: return 'u';
	case SDL_SCANCODE_V: return 'v';
	case SDL_SCANCODE_W: return 'w';
	case SDL_SCANCODE_X: return 'x';
	case SDL_SCANCODE_Y: return 'y';
	case SDL_SCANCODE_Z: return 'z';
	case SDL_SCANCODE_1: return '1';
	case SDL_SCANCODE_2: return '2';
	case SDL_SCANCODE_3: return '3';
	case SDL_SCANCODE_4: return '4';
	case SDL_SCANCODE_5: return '5';
	case SDL_SCANCODE_6: return '6';
	case SDL_SCANCODE_7: return '7';
	case SDL_SCANCODE_8: return '8';
	case SDL_SCANCODE_9: return '9';
	case SDL_SCANCODE_0: return '0';
	case SDL_SCANCODE_RETURN: return K_ENTER;
	case SDL_SCANCODE_ESCAPE: return K_ESCAPE;
	case SDL_SCANCODE_BACKSPACE: return K_BACKSPACE;
	case SDL_SCANCODE_TAB: return K_TAB;
	case SDL_SCANCODE_SPACE: return K_SPACE;
	case SDL_SCANCODE_MINUS: return '-';
	case SDL_SCANCODE_EQUALS: return '=';
	case SDL_SCANCODE_LEFTBRACKET: return '[';
	case SDL_SCANCODE_RIGHTBRACKET: return ']';
	case SDL_SCANCODE_BACKSLASH: return '\\';
	case SDL_SCANCODE_SEMICOLON: return ';';
	case SDL_SCANCODE_APOSTROPHE: return '\'';
	case SDL_SCANCODE_GRAVE: return '`';
	case SDL_SCANCODE_COMMA: return ',';
	case SDL_SCANCODE_PERIOD: return '.';
	case SDL_SCANCODE_SLASH: return '/';
	case SDL_SCANCODE_CAPSLOCK: return K_CAPSLOCK;
	case SDL_SCANCODE_F1: return K_F1;
	case SDL_SCANCODE_F2: return K_F2;
	case SDL_SCANCODE_F3: return K_F3;
	case SDL_SCANCODE_F4: return K_F4;
	case SDL_SCANCODE_F5: return K_F5;
	case SDL_SCANCODE_F6: return K_F6;
	case SDL_SCANCODE_F7: return K_F7;
	case SDL_SCANCODE_F8: return K_F8;
	case SDL_SCANCODE_F9: return K_F9;
	case SDL_SCANCODE_F10: return K_F10;
	case SDL_SCANCODE_F11: return K_F11;
	case SDL_SCANCODE_F12: return K_F12;
	case SDL_SCANCODE_PAUSE: return K_PAUSE;
	case SDL_SCANCODE_INSERT: return K_INS;
	case SDL_SCANCODE_HOME: return K_HOME;
	case SDL_SCANCODE_PAGEUP: return K_PGUP;
	case SDL_SCANCODE_DELETE: return K_DEL;
	case SDL_SCANCODE_END: return K_END;
	case SDL_SCANCODE_PAGEDOWN: return K_PGDN;
	case SDL_SCANCODE_RIGHT: return K_RIGHTARROW;
	case SDL_SCANCODE_LEFT: return K_LEFTARROW;
	case SDL_SCANCODE_DOWN: return K_DOWNARROW;
	case SDL_SCANCODE_UP: return K_UPARROW;
	case SDL_SCANCODE_KP_DIVIDE: return K_KP_SLASH;
	case SDL_SCANCODE_KP_MULTIPLY: return K_KP_MUL;
	case SDL_SCANCODE_KP_MINUS: return K_KP_MINUS;
	case SDL_SCANCODE_KP_PLUS: return K_KP_PLUS;
	case SDL_SCANCODE_KP_ENTER: return K_KP_ENTER;
	case SDL_SCANCODE_KP_1: return K_KP_END;
	case SDL_SCANCODE_KP_2: return K_KP_DOWNARROW;
	case SDL_SCANCODE_KP_3: return K_KP_PGDN;
	case SDL_SCANCODE_KP_4: return K_KP_LEFTARROW;
	case SDL_SCANCODE_KP_5: return K_KP_5;
	case SDL_SCANCODE_KP_6: return K_KP_RIGHTARROW;
	case SDL_SCANCODE_KP_7: return K_KP_HOME;
	case SDL_SCANCODE_KP_8: return K_KP_UPARROW;
	case SDL_SCANCODE_KP_9: return K_KP_PGUP;
	case SDL_SCANCODE_KP_0: return K_KP_INS;
	case SDL_SCANCODE_KP_PERIOD: return K_KP_DEL;
	case SDL_SCANCODE_KP_DECIMAL: return K_KP_DEL;
	case SDL_SCANCODE_LCTRL: return K_CTRL;
	case SDL_SCANCODE_LSHIFT: return K_SHIFT;
	case SDL_SCANCODE_LALT: return K_ALT;
	case SDL_SCANCODE_LGUI: return K_WIN;
	case SDL_SCANCODE_RCTRL: return K_CTRL;
	case SDL_SCANCODE_RSHIFT: return K_SHIFT;
	case SDL_SCANCODE_RALT: return K_ALT;
	case SDL_SCANCODE_RGUI: return K_WIN;
	default: return 0;
	}
}

uint32 mouseCode;

qboolean BUsesSDLInput( void )
{
	static bool s_bInitialized;
	static bool s_bUseRawInput;
	if ( !s_bInitialized )
	{
		s_bUseRawInput = false;
		if ( BIsValveGame() )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "valve/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "cstrike/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "tfc/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "dod/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "gearbox/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "bshift/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "czeror/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "czero/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "opfor/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "dmc/cl_dlls/client" ) )
			s_bUseRawInput = true;
		if ( Q_strstr( g_szfullClientName, "ricochet/cl_dlls/client" ) )
			s_bUseRawInput = true;
	}
	return s_bUseRawInput ? true : false;
}

static bool bPausedByCareer;

void CGame::SleepUntilInput( int time )
{
	SDL_Event ev;
	bool bEvents;
	SDL_PumpEvents();
	bEvents = SDL_WaitEventTimeout( &ev, time ) > 0;
	while ( bEvents )
	{
		bool bDispatchVGUIEvent = true;
		switch ( ev.type )
		{
		case SDL_QUIT:
			if ( eng->GetState() == DLL_ACTIVE )
				eng->SetQuitting( IEngine::QUIT_TODESKTOP );
			break;
		case SDL_WINDOWEVENT:
			switch ( ev.window.event )
			{
			case SDL_WINDOWEVENT_MOVED:
				if ( videomode->IsWindowedMode() )
				{
					game->SetWindowXY( ev.window.data1, ev.window.data2 );
					videomode->UpdateWindowPosition();
				}
				break;
			case SDL_WINDOWEVENT_RESIZED:
				game->SetWindowSize( ev.window.data1, ev.window.data2 );
				videomode->UpdateWindowPosition();
				break;
			case SDL_WINDOWEVENT_FOCUS_GAINED:
				g_Game.AppActivate( true );
				break;
			case SDL_WINDOWEVENT_FOCUS_LOST:
				g_Game.AppActivate( false );
				break;
			case SDL_WINDOWEVENT_SHOWN:
				g_Game.AppActivate( true );
				break;
			case SDL_WINDOWEVENT_HIDDEN:
				g_Game.AppActivate( false );
				break;
			case SDL_WINDOWEVENT_CLOSE:
				if ( eng->GetState() == DLL_ACTIVE )
					eng->SetQuitting( IEngine::QUIT_TODESKTOP );
				if ( m_hSDLRenderer ? m_bCreatedRenderer : false )
					SDL_DestroyRenderer( m_hSDLRenderer );
				m_hSDLRenderer = NULL;
				SDL_DestroyWindow( m_hSDLWindow );
				m_hSDLWindow = NULL;
				return;
			}
			break;
		case SDL_KEYDOWN:
			eng->TrapKey_Event( SDLKeysymToKeyCode( ev.key.keysym ), true );
			break;
		case SDL_KEYUP:
			eng->TrapKey_Event( SDLKeysymToKeyCode( ev.key.keysym ), false );
			break;
		case SDL_TEXTINPUT:
			if ( key_dest == key_message )
			{
				int nText = std::min( (int)strlen( ev.text.text ), 119 - chat_bufferlen );
				Q_strncpy( chat_buffer + chat_bufferlen, ev.text.text, nText );
				chat_bufferlen += nText;
				chat_buffer[chat_bufferlen] = 0;
			}
			break;
		case SDL_MOUSEMOTION:
			if ( ( !cl_mousegrab.value || !m_rawinput.value ) && m_bActiveApp &&
				!g_BaseUISurface.IsCursorVisible() && !s_bCursorVisible && BUsesSDLInput() )
			{
				if ( m_bExpectSyntheticMouseMotion && ev.motion.x == m_nMouseTargetX && ev.motion.y == m_nMouseTargetY )
				{
					bDispatchVGUIEvent = false;
					m_bExpectSyntheticMouseMotion = false;
				}
				else if ( !m_bCursorVisible &&
					( ev.motion.x < m_nMouseTargetX - m_nWarpDelta || ev.motion.x > m_nMouseTargetX + m_nWarpDelta ||
					  ev.motion.y < m_nMouseTargetY - m_nWarpDelta || ev.motion.y > m_nMouseTargetY + m_nWarpDelta ) )
				{
					int deltaX, deltaY;
					ClientDLL_IN_Accumulate();
					SDL_WarpMouseInWindow( m_hSDLWindow, m_nMouseTargetX, m_nMouseTargetY );
					m_bExpectSyntheticMouseMotion = true;
					SDL_PumpEvents();
					SDL_GetRelativeMouseState( &deltaX, &deltaY );
				}
			}
			break;
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
			switch ( ev.button.button )
			{
			case SDL_BUTTON_LEFT:
				if ( ev.type == SDL_MOUSEBUTTONDOWN )
					mouseCode |= LEFT;
				else
					mouseCode &= ~LEFT;
				break;
			case SDL_BUTTON_MIDDLE:
				if ( ev.type == SDL_MOUSEBUTTONDOWN )
					mouseCode |= MIDDLE;
				else
					mouseCode &= ~MIDDLE;
				break;
			case SDL_BUTTON_RIGHT:
				if ( ev.type == SDL_MOUSEBUTTONDOWN )
					mouseCode |= RIGHT;
				else
					mouseCode &= ~RIGHT;
				break;
			case SDL_BUTTON_X1:
			case 6:
			case 8:
				if ( ev.type == SDL_MOUSEBUTTONDOWN )
					mouseCode |= MOUSE4;
				else
					mouseCode &= ~MOUSE4;
				break;
			case SDL_BUTTON_X2:
			case 7:
			case 9:
				if ( ev.type == SDL_MOUSEBUTTONDOWN )
					mouseCode |= MOUSE5;
				else
					mouseCode &= ~MOUSE5;
				break;
			}
			eng->TrapMouse_Event( mouseCode, ev.type == SDL_MOUSEBUTTONDOWN );
			break;
		case SDL_MOUSEWHEEL:
			eng->TrapKey_Event( (short)ev.wheel.y > 0 ? K_MWHEELUP : K_MWHEELDOWN, true );
			eng->TrapKey_Event( (short)ev.wheel.y > 0 ? K_MWHEELUP : K_MWHEELDOWN, false );
			break;
		}

		if ( bDispatchVGUIEvent )
			VGui_CallEngineSurfaceAppHandler( &ev, NULL );
		bEvents = SDL_PollEvent( &ev ) > 0;
	}
}

void CGame::AppActivate( bool fActive )
{
	if ( fActive )
	{
		fprintf( stderr, "AppActive: active\n" );
		if ( host_initialized )
		{
			ClearIOStates();
			cdaudio->Resume();
			if ( videomode->GetInitialized() )
			{
				if ( !VGuiWrap2_IsGameUIVisible() )
					ClientDLL_ActivateMouse();
				g_BaseUISurface.CalculateMouseVisible();
				int dx, dy;
				g_BaseUISurface.GetMouseDelta( &dx, &dy );
			}
			if ( VGuiWrap2_IsInCareerMatch() )
			{
				if ( bPausedByCareer )
				{
					Cmd_ExecuteString( "unpause", src_command );
					bPausedByCareer = false;
				}
			}
		}
	}
	else
	{
		fprintf( stderr, "AppActive: not active\n" );
		if ( host_initialized )
		{
			if ( videomode->GetInitialized() && !VGuiWrap2_IsGameUIVisible() )
				ClientDLL_DeactivateMouse();
			cdaudio->Pause();
			if ( VGuiWrap2_IsInCareerMatch() )
			{
				if ( !cl.paused )
				{
					Cmd_ExecuteString( "setpause", src_command );
					bPausedByCareer = true;
				}
			}
		}
	}
	SetActiveApp( fActive );
}

void GetWindowNameFromGameDir( char *output, int outputBufferSize )
{
	FileHandle_t f = FS_Open( "liblist.gam", "rt" );
	if ( !f )
		return;
	char line[512];
	while ( !FS_EndOfFile( f ) )
	{
		line[0] = 0;
		FS_ReadLine( line, sizeof( line ) - 1, f );
		line[sizeof( line ) - 1] = 0;
		if ( !strnicmp( line, "game", 4 ) )
		{
			char *start = strchr( line, '"' );
			char *end;
			int bytesToCopy;
			if ( start )
			{
				end = strchr( start + 1, '"' );
				if ( end )
				{
					bytesToCopy = end - start - 1;
					if ( bytesToCopy < outputBufferSize )
					{
						strncpy( output, start + 1, end - start - 1 );
						output[bytesToCopy] = 0;
					}
				}
			}
			break;
		}
	}
	FS_Close( f );
}

void SDL_SetAttributes( bool tryNewCtx )
{
	SDL_GL_ResetAttributes();
	SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
	SDL_GL_SetAttribute( SDL_GL_ACCELERATED_VISUAL, 1 );
	SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 24 );
	SDL_GL_SetAttribute( SDL_GL_RED_SIZE, 4 );
	SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE, 4 );
	SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE, 4 );
	SDL_GL_SetAttribute( SDL_GL_ALPHA_SIZE, 0 );
	if ( videomode->IsWindowedMode() )
	{
		SDL_GL_SetAttribute( SDL_GL_MULTISAMPLEBUFFERS, 1 );
		SDL_GL_SetAttribute( SDL_GL_MULTISAMPLESAMPLES, 4 );
	}
	if ( tryNewCtx )
	{
		SDL_GL_SetAttribute( SDL_GL_CONTEXT_MAJOR_VERSION, 4 );
		SDL_GL_SetAttribute( SDL_GL_CONTEXT_MINOR_VERSION, 2 );
		SDL_GL_SetAttribute( SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY );
	}
}

bool CGame::CreateGameWindow( void )
{
	int i = COM_CheckParm( "-noontop" );
	if ( i )
		SDL_SetHint( "SDL_ALLOW_TOPMOST", "0" );
	SDL_SetHint( "SDL_VIDEO_X11_XRANDR", "1" );
	SDL_SetHint( "SDL_VIDEO_X11_XVIDMODE", "1" );
	SDL_InitSubSystem( SDL_INIT_EVERYTHING );
	SDL_SetAttributes( true );

	char gameWindowName[512];
	strcpy( gameWindowName, "Half-Life" );
	GetWindowNameFromGameDir( gameWindowName, sizeof( gameWindowName ) );
	bool d3d = false;
#ifdef SW_ENGINE
	Uint32 flags = SDL_WINDOW_HIDDEN;
#else
	Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN;
#endif
	i = COM_CheckParm( "-noborder" );
	if ( i )
		flags |= SDL_WINDOW_BORDERLESS;
	m_hSDLWindow = SDL_CreateWindow( gameWindowName, 0, 0, 640, 480, flags );
	if ( !m_hSDLWindow )
	{
		SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 16 );
		SDL_GL_SetAttribute( SDL_GL_RED_SIZE, 3 );
		SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE, 3 );
		SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE, 3 );
		m_hSDLWindow = SDL_CreateWindow( gameWindowName, 0, 0, 640, 480, flags );
		if ( !m_hSDLWindow )
			Sys_Error( "Failed to create SDL Window" );
	}

	int width, height;
	byte *buffer = (byte *)malloc( 256 * 256 * 4 );
	if ( LoadTGA( "game.tga", buffer, 256 * 256 * 4, &width, &height ) )
	{
		int nAppId = GetGameAppID();
		bool bDrawFlippedIcon = true;
		if ( nAppId == 70 )
			bDrawFlippedIcon = false;

		if ( bDrawFlippedIcon )
		{
			// The shipped loop uses height - i. Its icon needs one spare row in the buffer.
			byte *bufferline = (byte *)malloc( width * 4 );
			for ( int i = 0; i < height / 2; i++ )
			{
				memcpy( bufferline, buffer + i * width * 4, width * 4 );
				memcpy( buffer + i * width * 4, buffer + ( height - i ) * width * 4, width * 4 );
				memcpy( buffer + ( height - i ) * width * 4, bufferline, width * 4 );
			}
			free( bufferline );
		}
		SDL_Surface *icon = SDL_CreateRGBSurfaceFrom( buffer, width, height, 32, width * 4,
			0x000000ff, 0x0000ff00, 0x00ff0000, 0xff000000 );
		if ( icon )
		{
			SDL_SetWindowIcon( m_hSDLWindow, icon );
			SDL_FreeSurface( icon );
		}
	}
	free( buffer );
	SDL_ShowWindow( m_hSDLWindow );
	SDL_StartTextInput();
#ifdef SW_ENGINE
	m_bCreatedRenderer = false;
	m_hSDLRenderer = SDL_GetRenderer( m_hSDLWindow );
	if ( !m_hSDLRenderer )
	{
		m_hSDLRenderer = SDL_CreateRenderer( m_hSDLWindow, -1, 0 );
		m_bCreatedRenderer = true;
	}
#else
	m_hSDLRenderer = NULL;
	m_bCreatedRenderer = false;
	m_hSDLGLContext = SDL_GL_CreateContext( m_hSDLWindow );
	if ( !m_hSDLGLContext )
	{
		SDL_SetAttributes( false );
		m_bLegacyRender = true;
		m_hSDLGLContext = SDL_GL_CreateContext( m_hSDLWindow );
	}

	if ( !m_hSDLWindow || !m_hSDLGLContext )
		Sys_Error( "Failed to create SDL Window" );

	int r, g, b, a, depth;
	if ( SDL_GL_GetAttribute( SDL_GL_RED_SIZE, &r ) )
	{
		const char *pErr = SDL_GetError();
		r = 0;
		Con_Printf( "Failed to get GL RED size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_GREEN_SIZE, &g ) )
	{
		const char *pErr = SDL_GetError();
		g = 0;
		Con_Printf( "Failed to get GL GREEN size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_BLUE_SIZE, &b ) )
	{
		const char *pErr = SDL_GetError();
		b = 0;
		Con_Printf( "Failed to get GL BLUE size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_ALPHA_SIZE, &a ) )
	{
		const char *pErr = SDL_GetError();
		a = 0;
		Con_Printf( "Failed to get GL ALPHA size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_DEPTH_SIZE, &depth ) )
	{
		const char *pErr = SDL_GetError();
		depth = 0;
		Con_Printf( "Failed to get GL DEPTH size (%s)\n", pErr );
	}
	Con_Printf( "GL_SIZES:  r:%d g:%d b:%d a:%d depth:%d\n", r, g, b, a, depth );
	if ( r < 3 || g < 3 || b < 3 || depth < 16 || ( gl_renderer && Q_strstr( gl_renderer, "GDI Generic" ) ) )
	{
		Sys_Error( "Failed to create SDL Window, unsupported video mode. A 16-bit color depth desktop is required and a supported GL driver.\n" );
		return false;
	}
#endif

	ClearScreen();
	m_nMouseTargetX = 640 / 2;
	m_nMouseTargetY = 480 / 2;
	m_nWarpDelta = 640 / 3;
	return true;
}

CGame::CGame( void )
{
	m_x = m_y = 0;
	m_width = m_height = 0;
	m_bActiveApp = true;
	m_bMultiplayer = false;
	m_bExpectSyntheticMouseMotion = false;
	m_nMouseTargetX = 0;
	m_nMouseTargetY = 0;
	m_nWarpDelta = 0;
	m_bCursorVisible = true;
	m_bLegacyRender = false;
}

CGame::~CGame( void )
{
}

bool CGame::Init( void *pvInstance )
{
	return true;
}

bool CGame::Shutdown( void )
{
	if ( m_hSDLRenderer && m_bCreatedRenderer )
		SDL_DestroyRenderer( m_hSDLRenderer );
	m_hSDLRenderer = NULL;
	SDL_DestroyWindow( m_hSDLWindow );
	m_hSDLWindow = NULL;
	SDL_Quit();
	return true;
}

HWND CGame::GetMainWindow( void )
{
	return m_hSDLWindow;
}

HWND *CGame::GetMainWindowAddress( void )
{
	return (HWND *)&m_hSDLWindow;
}

void CGame::SetWindowXY( int x, int y )
{
	m_x = x;
	m_y = y;
}

void CGame::SetWindowSize( int w, int h )
{
	m_width = w;
	m_height = h;
	SDL_SetWindowSize( m_hSDLWindow, w, h );
	m_nMouseTargetX = m_width / 2;
	m_nMouseTargetY = m_height / 2;
	m_nWarpDelta = std::max( m_height / 3, 200 );
	ClearScreen();
}

void CGame::GetWindowRect( int *x, int *y, int *w, int *h )
{
	if ( x )
		*x = m_x;
	if ( y )
		*y = m_y;
	if ( w )
		*w = m_width;
	if ( h )
		*h = m_height;
}

bool CGame::IsActiveApp( void )
{
	return m_bActiveApp;
}

void CGame::SetActiveApp( bool active )
{
	m_bActiveApp = active;
}

void CGame::ClearScreen( void )
{
#ifdef SW_ENGINE
	if ( m_hSDLRenderer )
	{
		SDL_SetRenderDrawColor( m_hSDLRenderer, 0, 0, 0, 0 );
		SDL_RenderClear( m_hSDLRenderer );
		SDL_RenderPresent( m_hSDLRenderer );
	}
#else
	glClearColor( 0, 0, 0, 0 );
	glClear( GL_COLOR_BUFFER_BIT );
	SDL_GL_SwapWindow( m_hSDLWindow );
#endif

}

void CGame::PlayStartupVideos( void )
{
	if ( cl_skipvid.value > 0 )
		return;

	Con_Printf( "Playing Startup Videos...\n" );
	char szTemp[512];
	snprintf( szTemp, sizeof( szTemp ) - 1, "../%s/media/StartupVids.txt", com_gamedir );
	COM_FixSlashes( szTemp );

	int length = 0;
	char *pbuffer = (char *)COM_LoadFile( szTemp, 5, &length );
	if ( !pbuffer || !length )
		return;

	SetCursorVisible( false );
	char *pstart = pbuffer;
	for ( ;; )
	{
		pstart = COM_Parse( pstart );
		if ( Q_strlen( com_token ) <= 0 )
			break;
		char szFileName[4096];
		FS_GetLocalPath( com_token, szFileName, sizeof( szFileName ) );
		PlayAVIAndWait( szFileName );
	}
	free( pbuffer );
	SetCursorVisible( true );
}

void CGame::PlayAVIAndWait( const char *fileName )
{
	WebMPlayer player;
	player.PlayVideo( fileName, m_hSDLWindow );
}

bool CGame::IsMultiplayer( void )
{
	return m_bMultiplayer;
}

void CGame::SetCursorVisible( bool bState )
{
	m_bCursorVisible = bState;
	if ( !bState && !cl_mousegrab.value )
		SDL_SetWindowGrab( m_hSDLWindow, SDL_FALSE );
}
