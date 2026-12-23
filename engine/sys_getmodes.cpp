#include <stddef.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include <algorithm>
#include "quakedef.h"
#ifdef _WIN32
#include HLSDK_ALLOCA_HEADER
#endif
#include "qgl.h"
#include "vid.h"
#include "igame.h"
#include "ivideomode.h"
#include "snd_win.h"
#include "iregistry.h"
#include "UtlVector.h"

static_assert( sizeof( SDL_Event ) == 56 && offsetof( SDL_Event, type ) == 0,
	"i386 SDL_Event layout" );

extern "C"
{
void VOX_Init( void );
void VID_UpdateWindowVars( RECT *prc, int x, int y );
qboolean LoadTGA( char *szFilename, byte *buffer, int bufferSize, int *width, int *height );
}

int bNeedsFullScreenModeSwitch;

class CVideoMode_Common : public IVideoMode
{
	struct bimage_t
	{
		byte *buffer;
		int x;
		int y;
		int width;
		int height;
		bool scaled;
		bool fit;
	};

	enum { MAX_MODE_LIST = 32 };
	vmode_t m_rgModeList[MAX_MODE_LIST];
	vmode_t m_safeMode;
	int m_nNumModes;
	int m_nGameMode;
	bool m_bInitialized;
	CUtlVector<bimage_t> m_ImageID;
	int m_iBaseResX;
	int m_iBaseResY;

protected:
	bool m_bWindowed;

public:
	CVideoMode_Common( void );
	virtual ~CVideoMode_Common( void );
	virtual bool Init(void *);
	virtual void PlayStartupSequence( void );
	virtual void Shutdown( void );
	virtual bool AddMode(int, int, int);
	virtual vmode_t *GetMode(int);
	virtual int GetModeCount( void );
	virtual bool IsWindowedMode( void ) const;
	virtual bool GetInitialized( void ) const;
	virtual void SetInitialized(bool);
	virtual void UpdateWindowPosition( void );
	virtual void FlipScreen( void );
	virtual void RestoreVideo( void );
	virtual void ReleaseVideo( void );
	virtual int MaxBitsPerPixel( void );

protected:
	virtual void ReleaseFullScreen( void );
	virtual void ChangeDisplaySettingsToFullscreen( void );

private:
	void CenterEngineWindow(HWND, int, int);
	void DrawStartupGraphic(HWND);
	void LoadStartupGraphic( void );

protected:
	virtual vmode_t *GetCurrentMode( void );
	void AdjustWindowForMode( void );
	static float CalculatePixelAspect(unsigned int, unsigned int);
};

static_assert( sizeof( CVideoMode_Common ) == 444, "Video mode layout" );

CVideoMode_Common::CVideoMode_Common( void )
{
	m_nNumModes = 0;
	m_nGameMode = 0;
	m_bWindowed = false;
	m_bInitialized = false;

	SDL_DisplayMode mode;
	SDL_GetDesktopDisplayMode( 0, &mode );
	m_safeMode.width = mode.w;
	m_safeMode.height = mode.h;
	m_safeMode.bpp = 32;
}

CVideoMode_Common::~CVideoMode_Common( void )
{
}

bool CVideoMode_Common::GetInitialized( void ) const
{
	return m_bInitialized;
}

void CVideoMode_Common::SetInitialized( bool init )
{
	m_bInitialized = init;
}

bool CVideoMode_Common::IsWindowedMode( void ) const
{
	return m_bWindowed;
}

bool CVideoMode_Common::AddMode( int width, int height, int bpp )
{
	if ( m_nNumModes >= MAX_MODE_LIST )
		return false;

	for ( int i = 0; i < m_nNumModes; i++ )
	{
		vmode_t &mode = m_rgModeList[i];
		if ( mode.width == width && mode.height == height && mode.bpp == bpp )
			return true;
	}

	vmode_t &mode = m_rgModeList[m_nNumModes++];
	mode.width = width;
	mode.height = height;
	mode.bpp = bpp;
	return true;
}

vmode_t *CVideoMode_Common::GetMode( int num )
{
	if ( num >= m_nNumModes || num < 0 )
		return &m_safeMode;
	return &m_rgModeList[num];
}

int CVideoMode_Common::GetModeCount( void )
{
	return m_nNumModes;
}

int CVideoMode_Common::MaxBitsPerPixel( void )
{
	return 32;
}

vmode_t *CVideoMode_Common::GetCurrentMode( void )
{
	return GetMode( m_nGameMode );
}

static int VideoModeCompare( const void *arg1, const void *arg2 )
{
	vmode_t *m1 = (vmode_t *)arg1;
	vmode_t *m2 = (vmode_t *)arg2;

	if ( m1->width < m2->width )
		return -1;
	if ( m1->width == m2->width )
	{
		if ( m1->height < m2->height )
			return -1;
		if ( m1->height > m2->height )
			return 1;
		return 0;
	}
	return 1;
}

void SetupSDLVideoModes( void )
{
	SDL_SetHint( "SDL_VIDEO_X11_XRANDR", "1" );
	SDL_SetHint( "SDL_VIDEO_X11_XVIDMODE", "1" );
	SDL_InitSubSystem( SDL_INIT_VIDEO );
	int nDisplayModes = SDL_GetNumDisplayModes( 0 );
	for ( int i = 0; i < nDisplayModes; i++ )
	{
		SDL_DisplayMode mode;
		if ( SDL_GetDisplayMode( 0, i, &mode ) == 0 )
		{
			if ( !videomode->AddMode( mode.w, mode.h, 32 ) )
				return;
		}
	}
	SDL_QuitSubSystem( SDL_INIT_VIDEO );
}

qboolean R_UseLegacyRender( void )
{
	return game->OnlyLegacyRender() ? true : false;
}

bool CVideoMode_Common::Init( void *pvInstance )
{
	if ( !game->CreateGameWindow() )
		return false;

	SDL_DisplayMode mode;
	SDL_GetDesktopDisplayMode( 0, &mode );
	int desktopW = mode.w;
	int desktopH = mode.h;
	m_safeMode.width = desktopW;
	m_safeMode.height = desktopH;
	m_safeMode.bpp = 32;

	int x = registry->ReadInt( "DisplayWidth", desktopW );
	int y = registry->ReadInt( "DisplayHeight", desktopH );
	int bitsperpixel = 32;
	bitsperpixel = registry->ReadInt( "DisplayBPP", bitsperpixel );
	if ( COM_CheckParm( "-16bpp" ) )
		bitsperpixel = 16;
	if ( COM_CheckParm( "-24bpp" ) )
		bitsperpixel = 24;
	if ( COM_CheckParm( "-32bpp" ) )
		bitsperpixel = 32;

	int maxbits = MaxBitsPerPixel();
	bitsperpixel = std::min( bitsperpixel, maxbits );

	m_nNumModes = 0;
	SetupSDLVideoModes();
	if ( m_nNumModes > 1 )
		qsort( m_rgModeList, m_nNumModes, sizeof( vmode_t ), VideoModeCompare );

	int iOK = -1;
	int i;
	i = COM_CheckParm( "-width" );
	if ( i )
		x = atoi( com_argv[i + 1] );
	i = COM_CheckParm( "-w" );
	if ( i )
		x = atoi( com_argv[i + 1] );
	i = COM_CheckParm( "-height" );
	if ( i )
		y = atoi( com_argv[i + 1] );
	i = COM_CheckParm( "-h" );
	if ( i )
		y = atoi( com_argv[i + 1] );

#ifdef SW_ENGINE
	if ( x > 5120 )
		x = 5120;
	if ( y > 1600 )
		y = 1600;
#endif
	if ( IsWindowedMode() )
	{
		SDL_Rect rect;
		if ( !SDL_GetDisplayBounds( 0, &rect ) )
		{
			int wide = rect.w;
			int tall = rect.h;
			if ( x > wide )
				x = wide;
			if ( y > tall )
				y = tall;
		}
	}
	if ( x > 0 && y < 0 )
		y = (int)( x * 3.0 / 4.0 );

	for ( i = 0; i < m_nNumModes; i++ )
	{
		if ( x == m_rgModeList[i].width )
		{
			iOK = i;
			if ( y == m_rgModeList[i].height )
				goto selected;
		}
	}
	if ( iOK == -1 )
		i = 0;
	else
		i = iOK;
selected:
	m_nGameMode = i;

	bool bAllowForceRes = IsWindowedMode() || !COM_CheckParm( "-nofbo" );
	if ( bAllowForceRes && ( COM_CheckParm( "-forceres" ) || m_nNumModes <= 1 ) )
	{
		m_rgModeList[i].width = x;
		m_rgModeList[i].height = y;
		if ( !m_nNumModes )
			m_nNumModes = 1;
	}

	registry->WriteInt( "DisplayWidth", m_rgModeList[i].width );
	registry->WriteInt( "DisplayHeight", m_rgModeList[i].height );
	registry->WriteInt( "DisplayBPP", m_rgModeList[i].bpp );
	LoadStartupGraphic();
	AdjustWindowForMode();
	return true;
}

void CVideoMode_Common::PlayStartupSequence( void )
{
	if ( !COM_CheckParm( "-novid" ) )
		game->PlayStartupVideos();
	DrawStartupGraphic( game->GetMainWindow() );
}

void CVideoMode_Common::UpdateWindowPosition( void )
{
	RECT window_rect;
	int x, y, w, h;
	game->GetWindowRect( &x, &y, &w, &h );
	window_rect.left = x;
	window_rect.right = x + w;
	window_rect.top = y;
	window_rect.bottom = y + h;
	int cx = x + w / 2;
	int cy = y + h / 2;
	VID_UpdateWindowVars( &window_rect, cx, cy );
}

void CVideoMode_Common::ChangeDisplaySettingsToFullscreen( void )
{
}

void CVideoMode_Common::ReleaseFullScreen( void )
{
}

void CVideoMode_Common::AdjustWindowForMode( void )
{
	vmode_t *mode = GetCurrentMode();
	Snd_ReleaseBuffer();
	vid.width = mode->width;
	vid.height = mode->height;

	RECT WindowRect;
	WindowRect.left = WindowRect.top = 0;
	if ( !IsWindowedMode() )
	{
		WindowRect.right = mode->width;
		WindowRect.bottom = mode->height;
		ChangeDisplaySettingsToFullscreen();
		SDL_SetWindowPosition( (SDL_Window *)game->GetMainWindow(), 0, 0 );
	}
	else
	{
		WindowRect.right = m_rgModeList[m_nGameMode].width;
		WindowRect.bottom = m_rgModeList[m_nGameMode].height;
	}
	game->SetWindowSize( WindowRect.right, WindowRect.bottom );
	CenterEngineWindow( game->GetMainWindow(), WindowRect.right, WindowRect.bottom );
	Snd_AcquireBuffer();
	VOX_Init();
	UpdateWindowPosition();
}

void CVideoMode_Common::Shutdown( void )
{
	ReleaseFullScreen();
	if ( !GetInitialized() )
		return;

	SetInitialized( false );
	m_nGameMode = 0;
	videomode = NULL;
	delete this;
}

void CVideoMode_Common::FlipScreen( void )
{
}

void CVideoMode_Common::CenterEngineWindow( HWND hWndCenter, int width, int height )
{
	SDL_Rect rect;
	SDL_GetDisplayBounds( 0, &rect );
	int wide = rect.w;
	int tall = rect.h;
	int CenterX = ( wide - width ) / 2;
	int CenterY = ( tall - height ) / 2;
	if ( CenterX < 0 )
		CenterX = 0;
	if ( CenterY < 0 )
		CenterY = 0;

	game->SetWindowXY( CenterX, CenterY );
	SDL_SetWindowPosition( (SDL_Window *)hWndCenter, CenterX, CenterY );
}

void CVideoMode_Common::LoadStartupGraphic( void )
{
	FileHandle_t file = FS_Open( "resource/BackgroundLoadingLayout.txt", "rt" );
	if ( !file )
		return;

	int fileSize = FS_Size( file );
	char *buffer = (char *)HLSDK_ALLOCA( fileSize + 1 );
	memset( buffer, 0, fileSize + 1 );
	FS_Read( buffer, fileSize, 1, file );
	FS_Close( file );

	char token[512];
	while ( buffer && *buffer && (buffer = FS_ParseFile( buffer, token, NULL )) && token[0] )
	{
		if ( !stricmp( token, "resolution" ) )
		{
			buffer = FS_ParseFile( buffer, token, NULL );
			m_iBaseResX = atoi( token );
			buffer = FS_ParseFile( buffer, token, NULL );
			m_iBaseResY = atoi( token );
		}
		else
		{
			bimage_t &bimage = m_ImageID[m_ImageID.AddToTail()];
			bimage.buffer = (byte *)malloc( 256 * 256 * 4 );
			if ( !LoadTGA( token, bimage.buffer, 256 * 256 * 4, &bimage.width, &bimage.height ) )
			{
				m_ImageID.Remove( m_ImageID.Count() - 1 );
				return;
			}

			buffer = FS_ParseFile( buffer, token, NULL );
			bimage.scaled = !stricmp( token, "scaled" );
			bimage.fit = !stricmp( token, "fit" );
			buffer = FS_ParseFile( buffer, token, NULL );
			bimage.x = atoi( token );
			buffer = FS_ParseFile( buffer, token, NULL );
			bimage.y = atoi( token );
		}
	}
}

#ifndef SW_ENGINE
// Round the scaled outer edge once. Adding two rounded lengths can leave a seam.
static inline int ScaleImageEdge( int origin, int size, float scale )
{
	return (int)ceilf( ( origin + size ) * scale );
}
#endif

void CVideoMode_Common::DrawStartupGraphic( HWND window )
{
	if ( m_ImageID.Count() == 0 )
		return;

	int i;
#ifndef SW_ENGINE
	vmode_t localMode;
	int width, height;
	SDL_GetWindowSize( (SDL_Window *)window, &width, &height );
	localMode.width = width;
	localMode.height = height;
	vmode_t *mode = &localMode;
	CUtlVector<GLuint> vecGLTex;

	glViewport( 0, 0, mode->width, mode->height );
	glDisable( GL_DEPTH_TEST );
	glEnable( GL_TEXTURE_2D );
	glMatrixMode( GL_PROJECTION );
	glOrtho( 0, mode->width, mode->height, 0, -1, 1 );
	glClearColor( 0, 0, 0, 0 );
	glClear( GL_COLOR_BUFFER_BIT );

	float fSrcAspect, fDstAspect;
	int srcWide, srcTall;
	float flXDiff = 0.0f;
	float flYDiff = 0.0f;

	float xScale = (float)mode->width / m_iBaseResX;
	float yScale = (float)mode->height / m_iBaseResY;
	float fitScale = yScale;
	float fitAdjWidth = m_iBaseResX * fitScale;
	float fitAdjHeight = m_iBaseResY * fitScale;
	if ( mode->width > fitAdjWidth )
	{
		fitScale = xScale;
		fitAdjWidth = m_iBaseResX * fitScale;
		fitAdjHeight = m_iBaseResY * fitScale;
	}
	int fitOffsetX = mode->width / 2 - (int)( fitAdjWidth * 0.5f );
	int fitOffsetY = mode->height / 2 - (int)( fitAdjHeight * 0.5f );

	for ( int x = 0; x < m_ImageID.Count(); x++ )
	{
		bimage_t &bimage = m_ImageID[x];
		int dx, dy, dw, dt;
		if ( bimage.scaled )
		{
			dx = bimage.x ? (int)ceilf( bimage.x * xScale ) : 0;
			dy = bimage.y ? (int)ceilf( bimage.y * yScale ) : 0;
			dw = ScaleImageEdge( bimage.x, bimage.width, xScale );
			dt = ScaleImageEdge( bimage.y, bimage.height, yScale );
		}
		else if ( bimage.fit )
		{
			dx = fitOffsetX + ( bimage.x ? (int)ceilf( bimage.x * fitScale ) : 0 );
			dy = fitOffsetY + ( bimage.y ? (int)ceilf( bimage.y * fitScale ) : 0 );
			dw = dx + (int)ceilf( bimage.width * fitScale );
			dt = dy + (int)ceilf( bimage.height * fitScale );
		}
		else
		{
			dx = bimage.x ? (int)ceil( (double)bimage.x ) : 0;
			dy = bimage.y ? (int)ceil( (double)bimage.y ) : 0;
			dw = dx + bimage.width;
			dt = dy + bimage.height;
		}

		GLuint &tex = vecGLTex[vecGLTex.AddToTail()];
		glGenTextures( 1, &tex );
		glBindTexture( GL_TEXTURE_2D, tex );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 1 );

		int i;
		long *pExpanded = NULL;
		long *pToUse = (long *)bimage.buffer;
		int wide2 = bimage.width;
		int tall2 = bimage.height;
		for ( i = 0; i < 32; ++i )
		{
			wide2 = 1 << i;
			if ( bimage.width <= wide2 )
				break;
		}
		for ( i = 0; i < 32; ++i )
		{
			tall2 = 1 << i;
			if ( bimage.height <= tall2 )
				break;
		}

		if ( wide2 != bimage.width || tall2 != bimage.height )
		{
			pExpanded = new long[wide2 * tall2];
			if ( !pExpanded )
				return;
			memset( pExpanded, 0, wide2 * tall2 * sizeof( long ) );
			for ( int y = 0; y < bimage.height; y++ )
			{
				for ( int x = 0; x < bimage.width; x++ )
					pExpanded[y * wide2 + x] = ((long *)bimage.buffer)[y * bimage.width + x];
			}
			pToUse = pExpanded;
		}
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, wide2, tall2, 0, GL_RGBA, GL_UNSIGNED_BYTE, pToUse );
		float topv = 1.0f;
		float topu = 1.0f;
		if ( pExpanded )
		{
			topu = (float)bimage.width / wide2;
			topv = (float)bimage.height / tall2;
			delete[] pExpanded;
		}

		glBegin( GL_QUADS );
		glTexCoord2f( 0, topv );
		glVertex3i( dx, dt, 0 );
		glTexCoord2f( topu, topv );
		glVertex3i( dw, dt, 0 );
		glTexCoord2f( topu, 0 );
		glVertex3i( dw, dy, 0 );
		glTexCoord2f( 0, 0 );
		glVertex3i( dx, dy, 0 );
		glEnd();
	}

	SDL_GL_SwapWindow( (SDL_Window *)window );
	for ( i = 0; i < vecGLTex.Count(); i++ )
		glDeleteTextures( 1, &vecGLTex[i] );
#endif

	for ( i = 0; i < m_ImageID.Count(); i++ )
	{
		if ( m_ImageID[i].buffer )
			free( m_ImageID[i].buffer );
	}
	m_ImageID.Purge();
}

void CVideoMode_Common::RestoreVideo( void )
{
}

void CVideoMode_Common::ReleaseVideo( void )
{
}

float CVideoMode_Common::CalculatePixelAspect( unsigned int width, unsigned int height )
{
	if ( width >= 640 )
		return 1.0f;
	return (float)height / width * ( 4.0f / 3.0f );
}

#ifdef SW_ENGINE
class CVideoMode_SoftwareLinux : public CVideoMode_Common
{
public:
	CVideoMode_SoftwareLinux( bool windowed );
	virtual ~CVideoMode_SoftwareLinux( void );
	virtual const char *GetName( void ) { return "software"; }
	virtual bool Init( void *pvInstance );
	virtual void ReleaseVideo( void );
	virtual void RestoreVideo( void );
	virtual void FlipScreen( void );
	virtual int MaxBitsPerPixel( void );

private:
	virtual void ReleaseFullScreen( void );
	virtual void ChangeDisplaySettingsToFullscreen( void );
	void SetupSDLSurface( void );

	SDL_Texture *m_pTexture;
	SDL_Renderer *m_pRenderer;
	bool m_bOwnRenderer;
	int m_lastW;
	int m_lastH;
};

static_assert( sizeof( CVideoMode_SoftwareLinux ) == 464, "Software video mode layout" );

CVideoMode_SoftwareLinux::CVideoMode_SoftwareLinux( bool windowed )
	: m_pTexture( NULL ), m_pRenderer( NULL ), m_bOwnRenderer( false )
{
	m_bWindowed = windowed;
}

CVideoMode_SoftwareLinux::~CVideoMode_SoftwareLinux( void )
{
	if ( m_pTexture )
		SDL_DestroyTexture( m_pTexture );
	if ( m_bOwnRenderer && m_pRenderer )
		SDL_DestroyRenderer( m_pRenderer );
}

bool CVideoMode_SoftwareLinux::Init( void *pvInstance )
{
	bool bret = CVideoMode_Common::Init( pvInstance );

	vmode_t *mode = GetCurrentMode();
	mode->bpp = 16;
	vid.buffer = NULL;
	SetupSDLSurface();
	vid.numpages = 1;
	vid.bits = mode->bpp;
	vid.maxwarpwidth = 320;
	vid.maxwarpheight = 200;
	vid.is15bit = 0;
	vid.vidtype = VT_Software;
	SetInitialized( bret );
	return bret;
}

void CVideoMode_SoftwareLinux::SetupSDLSurface( void )
{
	SDL_Window *pWindow = (SDL_Window *)game->GetMainWindow();
	if ( !m_pRenderer )
	{
		m_pRenderer = SDL_GetRenderer( pWindow );
		if ( !m_pRenderer )
		{
			m_pRenderer = SDL_CreateRenderer( pWindow, -1, 0 );
			m_bOwnRenderer = true;
		}
	}
	SDL_SetHint( SDL_HINT_RENDER_SCALE_QUALITY, "2" );

	vmode_t *pMode = GetCurrentMode();
	if ( m_pTexture )
	{
		Uint32 format;
		int access;
		int textureW, textureH;
		SDL_QueryTexture( m_pTexture, &format, &access, &textureW, &textureH );
		if ( textureW != pMode->width || textureH != pMode->height )
		{
			SDL_DestroyTexture( m_pTexture );
			m_pTexture = NULL;
		}
	}
	if ( !m_pTexture )
		m_pTexture = SDL_CreateTexture( m_pRenderer, SDL_PIXELFORMAT_ARGB8888,
			SDL_TEXTUREACCESS_STREAMING, pMode->width, pMode->height );

	vid.width = vid.conwidth = pMode->width;
	vid.height = vid.conheight = pMode->height;
	vid.aspect = CalculatePixelAspect( vid.width, vid.height );

	if ( !vid.buffer || m_lastW != vid.width || m_lastH != vid.height )
	{
		if ( vid.buffer )
			free( vid.buffer );
		vid.conbuffer = vid.direct = vid.buffer = (pixel_t *)malloc( vid.width * vid.height * 2 );
		vid.conrowbytes = vid.rowbytes = vid.width * 2;
		m_lastW = vid.width;
		m_lastH = vid.height;
	}
}

typedef CVideoMode_SoftwareLinux CPlatformVideoMode;
#else
class CVideoMode_OpenGL : public CVideoMode_Common
{
public:
	CVideoMode_OpenGL(bool);
	virtual const char *GetName( void ) { return "gl"; }
	virtual bool Init(void *);
	virtual void ReleaseVideo( void );
	virtual void RestoreVideo( void );
	virtual void FlipScreen( void );

private:
	virtual void ReleaseFullScreen( void );
	virtual void ChangeDisplaySettingsToFullscreen( void );
};

CVideoMode_OpenGL::CVideoMode_OpenGL( bool windowed )
{
	m_bWindowed = windowed;
}

bool CVideoMode_OpenGL::Init( void *pvInstance )
{
	bool bret = CVideoMode_Common::Init( pvInstance );
	SetInitialized( bret );
	return bret;
}

typedef CVideoMode_OpenGL CPlatformVideoMode;
#endif

void CPlatformVideoMode::ReleaseVideo( void )
{
	if ( !IsWindowedMode() )
		ReleaseFullScreen();
}

void CPlatformVideoMode::RestoreVideo( void )
{
	if ( !IsWindowedMode() )
	{
		AdjustWindowForMode();
		SDL_ShowWindow( (SDL_Window *)game->GetMainWindow() );
	}
}

void CPlatformVideoMode::ReleaseFullScreen( void )
{
	if ( !IsWindowedMode() )
		SDL_SetWindowFullscreen( (SDL_Window *)game->GetMainWindow(), 0 );
}

void CPlatformVideoMode::ChangeDisplaySettingsToFullscreen( void )
{
	static int iLastScreenMode = SDL_WINDOW_FULLSCREEN_DESKTOP;
	if ( IsWindowedMode() )
		return;

	vmode_t *mode = GetCurrentMode();
	if ( !mode )
		return;

	int iScreenMode = bNeedsFullScreenModeSwitch > 0 ? SDL_WINDOW_FULLSCREEN : SDL_WINDOW_FULLSCREEN_DESKTOP;
	if ( iLastScreenMode != iScreenMode )
		SDL_SetWindowFullscreen( (SDL_Window *)game->GetMainWindow(), 0 );
	SDL_SetWindowFullscreen( (SDL_Window *)game->GetMainWindow(), iScreenMode );
	iLastScreenMode = iScreenMode;
}

#ifdef SW_ENGINE
void CVideoMode_SoftwareLinux::FlipScreen( void )
{
	SetupSDLSurface();

	unsigned char *pPixels = NULL;
	int nPitch = 0;
	SDL_LockTexture( m_pTexture, NULL, (void **)&pPixels, &nPitch );
	for ( int y = 0; y < vid.height; y++ )
	{
		for ( int x = 0; x < vid.width; x++ )
		{
			uint16_t *game_buffer = (uint16_t *)vid.buffer;
			uint16_t color = game_buffer[y * vid.width + x];

			uint32_t b = (color & 0x1F) << 3;
			uint32_t g = (color & 0x07E0) >> 3;
			uint32_t r = (color & 0xF800) >> 8;

			uint32_t *out_color = (uint32_t *)(pPixels + y * nPitch + x * 4);
			*out_color = b | (g << 8) | (r << 16) | 0xFF000000;
		}
	}
	SDL_UnlockTexture( m_pTexture );

	SDL_SetRenderDrawColor( m_pRenderer, 0, 0, 0, 255 );
	SDL_RenderClear( m_pRenderer );

	int windowW, windowH;
	SDL_GetWindowSize( (SDL_Window *)game->GetMainWindow(), &windowW, &windowH );

	float flSourceAspect = (float)vid.width / vid.height;
	float flDestAspect = (float)windowW / windowH;
	SDL_Rect destRect = {};
	if ( flSourceAspect >= flDestAspect )
	{
		destRect.w = windowW;
		destRect.h = windowW / flSourceAspect;
		destRect.y = (windowH - destRect.h) / 2;
		SetXMouseAspectRatioAdjustment( 1.0f );
		SetYMouseAspectRatioAdjustment( flSourceAspect / flDestAspect );
	}
	else
	{
		destRect.h = windowH;
		destRect.w = windowH * flSourceAspect;
		destRect.x = (windowW - destRect.w) / 2;
		SetXMouseAspectRatioAdjustment( flDestAspect / flSourceAspect );
		SetYMouseAspectRatioAdjustment( 1.0f );
	}

	SDL_RenderCopy( m_pRenderer, m_pTexture, NULL, &destRect );
	SDL_RenderPresent( m_pRenderer );
}

int CVideoMode_SoftwareLinux::MaxBitsPerPixel( void )
{
	return 16;
}
#else
void CVideoMode_OpenGL::FlipScreen( void )
{
	Sys_Error( "This shouldn't be called\n" );
}
#endif

IVideoMode *videomode;

void VideoMode_Create( void )
{
	bool windowed = registry->ReadInt( "ScreenWindowed", 0 ) != 0;
	if ( COM_CheckParm( "-sw" ) || COM_CheckParm( "-startwindowed" ) ||
		COM_CheckParm( "-windowed" ) || COM_CheckParm( "-window" ) )
		windowed = true;
	else if ( COM_CheckParm( "-full" ) || COM_CheckParm( "-fullscreen" ) )
		windowed = false;
	registry->WriteInt( "ScreenWindowed", windowed );

#ifdef SW_ENGINE
	videomode = new CVideoMode_SoftwareLinux( windowed );
#else
	bool d3d = registry->ReadInt( "EngineD3D", 0 ) != 0;
	if ( COM_CheckParm( "-d3d" ) )
		d3d = true;
	else if ( COM_CheckParm( "-gl" ) )
		d3d = false;

	videomode = new CVideoMode_OpenGL( windowed );
#endif
}

void VideoMode_SwitchMode( int hardware, int windowed )
{
	if ( !hardware )
	{
		registry->WriteString( "EngineDLL", "sw.so" );
		registry->WriteInt( "EngineD3D", 0 );
	}
	else
	{
		registry->WriteString( "EngineDLL", "hw.so" );
		registry->WriteInt( "EngineD3D", hardware == 2 );
	}
	registry->WriteInt( "ScreenWindowed", windowed );
}

void VideoMode_SetVideoMode( int width, int height, int bpp )
{
	registry->WriteInt( "DisplayWidth", width );
	registry->WriteInt( "DisplayHeight", height );
	registry->WriteInt( "DisplayBPP", bpp );
}

void VideoMode_GetVideoModes( struct vmode_s **liststart, int *count )
{
	*count = videomode->GetModeCount();
	*liststart = videomode->GetMode( 0 );
}

void VideoMode_GetCurrentVideoMode( int *wide, int *tall, int *bpp )
{
	vmode_t *mode = videomode->GetCurrentMode();
	if ( mode )
	{
		if ( wide )
			*wide = mode->width;
		if ( tall )
			*tall = mode->height;
		if ( bpp )
			*bpp = mode->bpp;
	}
}

void VideoMode_GetCurrentRenderer( char *name, int namelen, int *windowed, int *hdmodels, int *addons_folder )
{
	if ( name && namelen > 0 )
		strncpy( name, videomode->GetName(), namelen );
	if ( windowed )
		*windowed = videomode->IsWindowedMode();
	if ( hdmodels )
		*hdmodels = registry->ReadInt( "hdmodels", 0 ) > 0;
	if ( addons_folder )
		*addons_folder = registry->ReadInt( "addons_folder", 0 ) > 0;
}

int VideoMode_IsWindowed( void )
{
	return videomode && videomode->IsWindowedMode();
}

void VideoMode_RestoreVideo( void )
{
	videomode->RestoreVideo();
}
