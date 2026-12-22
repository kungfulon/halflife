#include "engine_common.h"
#include "client.h"
#include "vid.h"
#include "sys.h"
#include "conprint.h"
#include "cmd.h"
#include "host.h"
#include "cvar.h"
#include "mem.h"
#include "common.h"
#define HL_ENGINE_GL_EXTENSIONS
#include "GLQUAKE.H"
#undef HL_ENGINE_GL_EXTENSIONS
#include "gl_hw.h"
#include "gl_cvars.h"
#include "minmax.h"
#include "ivideomode.h"
#include "draw.h"
#include "DetailTexture.h"
#include <SDL2/SDL_video.h>

void GLimp_LogNewFrame( void );
void VideoMode_RestoreVideo( void );

void Sys_Sleep( int msec );
extern HWND *pmainwindow;
extern cvar_t gl_ansio;
extern GLenum oldtarget;
extern int bNeedsFullScreenModeSwitch;

typedef struct FBO_Container_t
{
	GLuint s_hBackBufferFBO;
	GLuint s_hBackBufferCB;
	GLuint s_hBackBufferDB;
	GLuint s_hBackBufferTex;
} FBO_Container_t;

FBO_Container_t s_MSAAFBO;
FBO_Container_t s_BackBufferFBO;
BOOL gfMiniDriver;
qboolean scr_skipupdate;
qboolean scr_skiponeupdate = false;
int gGLHardwareType = GL_HW_UNKNOWN;
const char *gl_vendor;
const char *gl_renderer;
const char *gl_version;
const char *gl_extensions;
static int bDoMSAAFBO = 1;
int bDoScaledFBO = 1;
static qboolean s_bSupportsBlitTexturing;
qboolean g_bSupportsNPOTTextures = false;
cvar_t gl_ztrick = { "gl_ztrick_old", "0" };
cvar_t gl_vsync = { "gl_vsync", "1", FCVAR_ARCHIVE };
cvar_t gl_lowlatency = { "gl_lowlatency", "0", FCVAR_ARCHIVE };
cvar_t gl_lowlatency_minslop_ms = { "gl_lowlatency_minslop_ms", "2", FCVAR_ARCHIVE };
cvar_t gl_lowlatency_maxslop_ms = { "gl_lowlatency_maxslop_ms", "5", FCVAR_ARCHIVE };
cvar_t gl_lowlatency_debugoutput = { "gl_lowlatency_debugoutput", "0", FCVAR_ARCHIVE };
double gGLLowLatencyThrottleMs = 0.0;
double gGLLowLatencyPrevPostFlipTimeMs = 0.0;
int gD3DMode = 0;
viddef_t vid;
float gldepthmin;
float gldepthmax;
int window_center_x;
int window_center_y;
RECT window_rect;
int texture_mode = GL_LINEAR;
int gl_mtexable = 0;
int TEXTURE0_SGIS = 0x835E;
int TEXTURE1_SGIS = 0x835F;
int TEXTURE2_SGIS = 0x8360;
static int s_bEnforceAspect = 1;
static float s_fXMouseAspectAdjustment = 1.0f;
static float s_fYMouseAspectAdjustment = 1.0f;
static qboolean vsync;

float GetXMouseAspectRatioAdjustment( void )
{
	return s_fXMouseAspectAdjustment;
}

float GetYMouseAspectRatioAdjustment( void )
{
	return s_fYMouseAspectAdjustment;
}

int GetRefreshRate( void )
{
	SDL_DisplayMode dm;
	if ( SDL_GetCurrentDisplayMode( 0, &dm ) != 0 || dm.refresh_rate <= 1 )
		return 60;
	return dm.refresh_rate;
}

void CheckTextureExtensions( void )
{
	qboolean texture_ext;

	if ( gl_extensions && Q_strstr( gl_extensions, "GL_EXT_paletted_texture" ) &&
		Q_strstr( gl_extensions, "GL_EXT_shared_texture_palette" ) )
	{
		qglColorTableEXT = SDL_GL_GetProcAddress( "glColorTableEXT" );
		Con_DPrintf( "Found paletted texture extension.\n" );
	}
	else
		qglColorTableEXT = NULL;

	texture_ext = gl_extensions && Q_strstr( gl_extensions, "GL_EXT_texture_object " );
	if ( texture_ext )
	{
		qglBindTexture = (BINDTEXFUNCPTR)SDL_GL_GetProcAddress( "glBindTextureEXT" );
		if ( !qglBindTexture )
			Sys_Error( "GetProcAddress for BindTextureEXT failed" );
	}
}

void CheckArrayExtensions( void )
{
	char *tmp = (char *)qglGetString( GL_EXTENSIONS );
	while ( *tmp )
	{
		if ( !Q_strncmp( tmp, "GL_EXT_vertex_array", Q_strlen( "GL_EXT_vertex_array" ) ) )
			return;
		tmp++;
	}
	Sys_Error( "Vertex array extension not present" );
}

void CheckMultiTextureExtensions( void )
{
	if ( gl_extensions && Q_strstr( gl_extensions, "GL_ARB_multitexture " ) )
	{
		GLint num;
		Con_DPrintf( "ARB Multitexture extensions found.\n" );
		qglMTexCoord2fSGIS = SDL_GL_GetProcAddress( "glMultiTexCoord2fARB" );
		qglSelectTextureSGIS = SDL_GL_GetProcAddress( "glActiveTextureARB" );
		TEXTURE0_SGIS = GL_TEXTURE0_ARB;
		TEXTURE1_SGIS = GL_TEXTURE1_ARB;
		TEXTURE2_SGIS = GL_TEXTURE2_ARB;
		oldtarget = TEXTURE0_SGIS;
		GL_SelectTexture( TEXTURE0_SGIS );
		gl_mtexable = 2;
		if ( Q_strstr( gl_extensions, "GL_ARB_texture_env_combine " ) ||
			Q_strstr( gl_extensions, "GL_EXT_texture_env_combine " ) )
		{
			qglGetIntegerv( GL_MAX_TEXTURE_UNITS_ARB, &num );
			if ( num > 2 )
			{
				Con_DPrintf( "%d texture units.  Detail texture supported.\n", num );
				gl_mtexable = num;
				DT_Initialize();
			}
		}
	}
	else if ( gl_extensions && Q_strstr( gl_extensions, "GL_SGIS_multitexture " ) )
	{
		Con_DPrintf( "Multitexture extensions found.\n" );
		qglMTexCoord2fSGIS = SDL_GL_GetProcAddress( "glMTexCoord2fSGIS" );
		qglSelectTextureSGIS = SDL_GL_GetProcAddress( "glSelectTextureSGIS" );
		TEXTURE0_SGIS = 0x835E;
		TEXTURE1_SGIS = 0x835F;
		TEXTURE2_SGIS = 0x8360;
		oldtarget = TEXTURE0_SGIS;
		gl_mtexable = 2;
		GL_SelectTexture( TEXTURE0_SGIS );
	}
	else
		Con_DPrintf( "NO Multitexture extensions found.\n" );
}

void CheckATINPatchExtensions( void )
{
	extern qboolean atismoothing;
	atismoothing = false;
}

void GL_Config( void )
{
	char lowerCase[256];

	Cbuf_InsertText( "exec hw/opengl.cfg\n" );
	Q_strncpy( lowerCase, gl_renderer, sizeof( lowerCase ) - 1 );
	lowerCase[sizeof( lowerCase ) - 1] = 0;
	if ( Q_strstr( gl_vendor, "3Dfx" ) )
	{
		gGLHardwareType = GL_HW_3Dfx;
		if ( Q_strstr( gl_renderer, "Voodoo(tm)" ) )
			Cbuf_InsertText( "exec hw/3DfxVoodoo1.cfg\n" );
		else if ( Q_strstr( gl_renderer, "Voodoo^2" ) )
			Cbuf_InsertText( "exec hw/3DfxVoodoo2.cfg\n" );
		else
			Cbuf_InsertText( "exec hw/3Dfx.cfg\n" );
	}
	else if ( Q_strstr( gl_vendor, "NVIDIA" ) )
	{
		if ( Q_strstr( gl_renderer, "RIVA 128" ) )
		{
			gGLHardwareType = GL_HW_RIVA128;
			Cbuf_InsertText( "exec hw/riva128.cfg\n" );
		}
		else if ( Q_strstr( gl_renderer, "TNT" ) )
		{
			gGLHardwareType = GL_HW_RIVATNT;
			Cbuf_InsertText( "exec hw/rivaTNT.cfg\n" );
		}
		else if ( strstr( gl_renderer, "Quadro" ) || strstr( gl_renderer, "GeForce" ) )
		{
			gGLHardwareType = GL_HW_GEFORCE;
			Cbuf_InsertText( "exec hw/geforce.cfg\n" );
		}
	}
	else if ( Q_strstr( lowerCase, "riva tnt" ) || Q_strstr( lowerCase, "velocity 4400" ) )
	{
		gGLHardwareType = GL_HW_RIVATNT;
		Cbuf_InsertText( "exec hw/rivaTNT.cfg\n" );
	}
	else if ( Q_strstr( gl_vendor, "PCX2" ) )
	{
		Cbuf_InsertText( "exec hw/PowerVRPCX2.cfg\n" );
		gGLHardwareType = GL_HW_PCX2;
	}
	else if ( Q_strstr( gl_vendor, "PowerVR" ) )
	{
		Cbuf_InsertText( "exec hw/PowerVRSG.cfg\n" );
		gGLHardwareType = GL_HW_PVRSG;
	}
	else if ( Q_strstr( gl_vendor, "V2200" ) )
	{
		Cbuf_InsertText( "exec hw/V2200.cfg\n" );
		gGLHardwareType = GL_HW_RENDITIONV2200;
	}
	else if ( Q_strstr( gl_vendor, "3Dlabs" ) )
	{
		Cbuf_InsertText( "exec hw/3Dlabs.cfg\n" );
		gGLHardwareType = GL_HW_3DLABS;
	}
	else if ( Q_strstr( gl_vendor, "Matrox" ) )
	{
		gGLHardwareType = GL_HW_UNKNOWN;
		Cbuf_InsertText( "exec hw/matrox.cfg\n" );
	}
	else if ( Q_strstr( gl_vendor, "ATI" ) &&
		( Q_strstr( gl_renderer, "Rage" ) || Q_strstr( gl_renderer, "RAGE" ) ) && Q_strstr( gl_renderer, "128" ) )
	{
		gGLHardwareType = GL_HW_UNKNOWN;
		Cbuf_InsertText( "exec hw/ATIRage128.cfg\n" );
	}
	else
	{
		gGLHardwareType = GL_HW_UNKNOWN;
		if ( Q_strstr( gl_renderer, "Matrox" ) && Q_strstr( gl_renderer, "G200" ) )
			Cbuf_InsertText( "exec hw/G200d3d.cfg\n" );
		else if ( Q_strstr( gl_renderer, "ATI" ) &&
			( Q_strstr( gl_renderer, "Rage" ) || Q_strstr( gl_renderer, "RAGE" ) ) && Q_strstr( gl_renderer, "128" ) )
			Cbuf_InsertText( "exec hw/ATIRage128d3d.cfg\n" );
		else if ( Q_strstr( gl_vendor, "NVIDIA" ) )
			Cbuf_InsertText( "exec hw/nvidiad3d.cfg\n" );
	}
}

void GL_Init( void )
{
	int iShowExtensions;
	int r, g, b, a, depth;

	gl_vendor = (const char *)qglGetString( GL_VENDOR );
	if ( !gl_vendor )
	{
		Sys_Error( "Failed to query gl vendor string" );
		return;
	}
	Con_DPrintf( "GL_VENDOR: %s\n", gl_vendor );
	gl_renderer = (const char *)qglGetString( GL_RENDERER );
	Con_DPrintf( "GL_RENDERER: %s\n", gl_renderer );
	gl_version = (const char *)qglGetString( GL_VERSION );
	Con_DPrintf( "GL_VERSION: %s\n", gl_version );
	gl_extensions = (const char *)qglGetString( GL_EXTENSIONS );
	g_bSupportsNPOTTextures = false;
	iShowExtensions = COM_CheckParm( "-glext" );
	if ( iShowExtensions )
		Con_DPrintf( "GL_EXTENSIONS: %s\n", gl_extensions );

	if ( SDL_GL_GetAttribute( SDL_GL_RED_SIZE, &r ) )
	{
		const char *pErr = SDL_GetError();
		r = 0;
		Con_DPrintf( "Failed to get GL RED size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_GREEN_SIZE, &g ) )
	{
		const char *pErr = SDL_GetError();
		g = 0;
		Con_DPrintf( "Failed to get GL GREEN size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_BLUE_SIZE, &b ) )
	{
		const char *pErr = SDL_GetError();
		b = 0;
		Con_DPrintf( "Failed to get GL BLUE size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_ALPHA_SIZE, &a ) )
	{
		const char *pErr = SDL_GetError();
		a = 0;
		Con_DPrintf( "Failed to get GL ALPHA size (%s)\n", pErr );
	}
	if ( SDL_GL_GetAttribute( SDL_GL_DEPTH_SIZE, &depth ) )
	{
		const char *pErr = SDL_GetError();
		depth = 0;
		Con_DPrintf( "Failed to get GL DEPTH size (%s)\n", pErr );
	}
	Con_DPrintf( "GL_SIZES:  r:%d g:%d b:%d a:%d depth:%d\n", r, g, b, a, depth );

	CheckTextureExtensions();
	CheckMultiTextureExtensions();
	CheckATINPatchExtensions();
	if ( gl_extensions && Q_strstr( gl_extensions, "GL_ARB_texture_non_power_of_two" ) )
		g_bSupportsNPOTTextures = true;

	qglClearColor( 1, 0, 0, 0 );
	qglCullFace( GL_FRONT );
	qglEnable( GL_TEXTURE_2D );
	qglEnable( GL_ALPHA_TEST );
	qglAlphaFunc( GL_NOTEQUAL, 0 );
	qglPolygonMode( GL_FRONT_AND_BACK, GL_FILL );
	qglShadeModel( GL_FLAT );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
	qglTexParameterf( GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, gl_ansio.value );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
	GL_Config();
}

void GL_BeginRendering( int *x, int *y, int *width, int *height )
{
	extern cvar_t gl_clear;
	*x = *y = 0;
	if ( VideoMode_IsWindowed() )
	{
		*width = window_rect.right - window_rect.left;
		*height = window_rect.bottom - window_rect.top;
	}
	else
		VideoMode_GetCurrentVideoMode( width, height, NULL );

	vid.width = vid.conwidth = *width;
	vid.height = vid.conheight = *height;
	if ( gl_vsync.value != vsync )
	{
		SDL_GL_SetSwapInterval( gl_vsync.value > 0 );
		vsync = gl_vsync.value;
	}
	if ( s_BackBufferFBO.s_hBackBufferFBO )
	{
		if ( s_MSAAFBO.s_hBackBufferFBO )
			qglBindFramebufferEXT( GL_DRAW_FRAMEBUFFER_EXT, s_MSAAFBO.s_hBackBufferFBO );
		else
			qglBindFramebufferEXT( GL_DRAW_FRAMEBUFFER_EXT, s_BackBufferFBO.s_hBackBufferFBO );
		glClearColor( 0, 0, 0, 1 );
		if ( gl_clear.value )
			glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
		else
			qglClear( GL_DEPTH_BUFFER_BIT );
	}
	if ( VideoMode_IsWindowed() && bDoMSAAFBO )
		glEnable( GL_MULTISAMPLE );
	GLimp_LogNewFrame();
}

void GL_EndRendering( void )
{
	if ( s_BackBufferFBO.s_hBackBufferFBO )
	{
		int srcWide, srcTall;
		int dstX1, dstX2, dstY1, dstY2;
		float fSrcAspect, fDstAspect;
		VideoMode_GetCurrentVideoMode( &srcWide, &srcTall, NULL );
		if ( s_MSAAFBO.s_hBackBufferFBO )
		{
			qglBindFramebufferEXT( GL_DRAW_FRAMEBUFFER_EXT, s_BackBufferFBO.s_hBackBufferFBO );
			qglBindFramebufferEXT( GL_READ_FRAMEBUFFER_EXT, s_MSAAFBO.s_hBackBufferFBO );
			qglBlitFramebufferEXT( 0, 0, srcWide, srcTall, 0, 0, srcWide, srcTall, GL_COLOR_BUFFER_BIT, GL_LINEAR );
		}
		qglBindFramebufferEXT( GL_DRAW_FRAMEBUFFER_EXT, 0 );
		qglBindFramebufferEXT( GL_READ_FRAMEBUFFER_EXT, s_BackBufferFBO.s_hBackBufferFBO );
		glClearColor( 0, 0, 0, 0 );
		glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

		dstX1 = 0;
		dstX2 = window_rect.right - window_rect.left;
		dstY1 = 0;
		dstY2 = window_rect.bottom - window_rect.top;
		fSrcAspect = (float)srcWide / srcTall;
		fDstAspect = (float)dstX2 / dstY2;
		s_fXMouseAspectAdjustment = s_fYMouseAspectAdjustment = 1.0f;
		if ( s_bEnforceAspect && fDstAspect > fSrcAspect )
		{
			float fDesiredWidth = dstY2 * fSrcAspect;
			float fDiff = ( dstX2 - fDesiredWidth ) * 0.5f;
			dstX1 += (double)fDiff;
			dstX2 -= (double)fDiff;
			s_fXMouseAspectAdjustment = fDstAspect / fSrcAspect;
		}
		else if ( s_bEnforceAspect && fSrcAspect > fDstAspect )
		{
			float fDesiredHeight = ( 1.0 / fSrcAspect ) * dstX2;
			float fDiff = ( dstY2 - fDesiredHeight ) * 0.5f;
			s_fYMouseAspectAdjustment = fSrcAspect / fDstAspect;
			dstY1 += (double)fDiff;
			dstY2 -= (double)fDiff;
		}

		if ( s_bSupportsBlitTexturing )
			qglBlitFramebufferEXT( 0, 0, srcWide, srcTall, dstX1, dstY1, dstX2, dstY2, GL_COLOR_BUFFER_BIT, GL_LINEAR );
		else
		{
			int GL_TEX_MODE = GL_TEXTURE_RECTANGLE_ARB;
			int nWindowWidth = window_rect.right - window_rect.left;
			int nWindowHeight = window_rect.bottom - window_rect.top;
			int nTextWidth = srcWide;
			int nTextHeight = srcTall;
			glDisable( GL_BLEND );
			glDisable( GL_LIGHTING );
			glDisable( GL_DEPTH_TEST );
			glDisable( GL_ALPHA_TEST );
			glDisable( GL_CULL_FACE );
			qglMatrixMode( GL_PROJECTION );
			qglPushMatrix();
			glLoadIdentity();
			glOrtho( 0, nWindowWidth, nWindowHeight, 0, -1, 1 );
			qglMatrixMode( GL_MODELVIEW );
			qglPushMatrix();
			glLoadIdentity();
			qglViewport( 0, 0, nWindowWidth, nWindowHeight );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
			qglColor4f( 1, 1, 1, 1 );
			glEnable( GL_TEX_MODE );
			glBindTexture( GL_TEX_MODE, s_BackBufferFBO.s_hBackBufferTex );
			glBegin( GL_QUADS );
			glTexCoord2f( 0, nTextHeight );
			glVertex3f( dstX1, dstY1, 0 );
			glTexCoord2f( nTextWidth, nTextHeight );
			glVertex3f( dstX2, dstY1, 0 );
			glTexCoord2f( nTextWidth, 0 );
			glVertex3f( dstX2, dstY2, 0 );
			glTexCoord2f( 0, 0 );
			glVertex3f( dstX1, dstY2, 0 );
			glEnd();
			glBindTexture( GL_TEX_MODE, 0 );
			qglMatrixMode( GL_PROJECTION );
			qglPopMatrix();
			qglMatrixMode( GL_MODELVIEW );
			qglPopMatrix();
			glDisable( GL_TEX_MODE );
		}
		qglBindFramebufferEXT( GL_READ_FRAMEBUFFER_EXT, 0 );
	}

	double dPreFlipTimeMs = Sys_FloatTime() * 1000.0;
	double dFrameTimeMs = dPreFlipTimeMs > gGLLowLatencyPrevPostFlipTimeMs ? dPreFlipTimeMs - gGLLowLatencyPrevPostFlipTimeMs : 0;
	VID_FlipScreen();
	double dPostFlipTimeMs = Sys_FloatTime() * 1000.0;
	if ( gl_lowlatency.value > 0 )
	{
		glFinish();
		double dVBlankIntervalMs = 1.0 / GetRefreshRate() * 1000.0;
		double dSlopMs = dPostFlipTimeMs - dPreFlipTimeMs;
		dSlopMs = clamp( dSlopMs, 0.0, max( 0.0, dVBlankIntervalMs - dFrameTimeMs ) );

		if ( dSlopMs > gl_lowlatency_maxslop_ms.value )
			gGLLowLatencyThrottleMs += 0.1;
		else if ( dSlopMs < gl_lowlatency_minslop_ms.value )
			gGLLowLatencyThrottleMs -= 1.0;
		gGLLowLatencyThrottleMs = clamp( gGLLowLatencyThrottleMs, 0.0, max( 0.0, dVBlankIntervalMs - gl_lowlatency_minslop_ms.value ) );

		if ( gl_lowlatency_debugoutput.value > 0 )
			Con_Printf( "gl_lowlatency: VBlank Interval: %.2f Frame Time: %.2f, Slop: %.2f Throttle:%.2f\n",
				dVBlankIntervalMs, dFrameTimeMs, dSlopMs, gGLLowLatencyThrottleMs );
		Sys_Sleep( (int)gGLLowLatencyThrottleMs );
	}
	gGLLowLatencyPrevPostFlipTimeMs = dPostFlipTimeMs;
}

void VID_ShiftPalette( word *palette )
{
}

void FreeFBOObjects( void )
{
	if ( s_MSAAFBO.s_hBackBufferFBO )
		qglDeleteFramebuffersEXT( 1, &s_MSAAFBO.s_hBackBufferFBO );
	s_MSAAFBO.s_hBackBufferFBO = 0;
	if ( s_MSAAFBO.s_hBackBufferCB )
		qglDeleteRenderbuffersEXT( 1, &s_MSAAFBO.s_hBackBufferCB );
	s_MSAAFBO.s_hBackBufferCB = 0;
	if ( s_MSAAFBO.s_hBackBufferDB )
		qglDeleteRenderbuffersEXT( 1, &s_MSAAFBO.s_hBackBufferDB );
	s_MSAAFBO.s_hBackBufferDB = 0;
	if ( s_MSAAFBO.s_hBackBufferTex )
		qglDeleteTextures( 1, &s_MSAAFBO.s_hBackBufferTex );
	s_MSAAFBO.s_hBackBufferTex = 0;

	if ( s_BackBufferFBO.s_hBackBufferFBO )
		qglDeleteFramebuffersEXT( 1, &s_BackBufferFBO.s_hBackBufferFBO );
	s_BackBufferFBO.s_hBackBufferFBO = 0;
	if ( s_BackBufferFBO.s_hBackBufferCB )
		qglDeleteRenderbuffersEXT( 1, &s_BackBufferFBO.s_hBackBufferCB );
	s_BackBufferFBO.s_hBackBufferCB = 0;
	if ( s_BackBufferFBO.s_hBackBufferDB )
		qglDeleteRenderbuffersEXT( 1, &s_BackBufferFBO.s_hBackBufferDB );
	s_BackBufferFBO.s_hBackBufferDB = 0;
	if ( s_BackBufferFBO.s_hBackBufferTex )
		qglDeleteTextures( 1, &s_BackBufferFBO.s_hBackBufferTex );
	s_BackBufferFBO.s_hBackBufferTex = 0;
}

int GL_SetMode( HWND mainwindow, HDC *pmaindc, HGLRC *pbaseRC, int fD3D, const char *pszDriver, const char *pszCmdLine )
{
	int iVidCmd;

	gfMiniDriver = false;
	*pbaseRC = NULL;
	*pmaindc = NULL;
	s_bEnforceAspect = !COM_CheckParm( "-stretchaspect" );
	iVidCmd = COM_CheckParm( "-nomsaa" );
	if ( iVidCmd )
		bDoMSAAFBO = 0;
	iVidCmd = COM_CheckParm( "-nofbo" );
	if ( iVidCmd )
		bDoScaledFBO = 0;

	QGL_Init( pszDriver, pszCmdLine );
	gl_extensions = (const char *)qglGetString( GL_EXTENSIONS );
	s_bSupportsBlitTexturing = false;
	if ( gl_extensions && Q_strstr( gl_extensions, "GL_EXT_framebuffer_multisample_blit_scaled" ) )
		s_bSupportsBlitTexturing = true;
	iVidCmd = COM_CheckParm( "-directblit" );
	if ( iVidCmd )
		s_bSupportsBlitTexturing = true;
	iVidCmd = COM_CheckParm( "-nodirectblit" );
	if ( iVidCmd )
		s_bSupportsBlitTexturing = false;
	if ( !qglGenFramebuffersEXT || !qglBindFramebufferEXT || !qglBlitFramebufferEXT )
		bDoScaledFBO = 0;
	if ( gl_extensions && !Q_strstr( gl_extensions, "GL_ARB_texture_rectangle" ) &&
		!Q_strstr( gl_extensions, "GL_NV_texture_rectangle" ) )
		bDoScaledFBO = 0;

	if ( !VideoMode_IsWindowed() )
	{
		int wide, tall;
		memset( &s_MSAAFBO, 0, sizeof( s_MSAAFBO ) );
		memset( &s_BackBufferFBO, 0, sizeof( s_BackBufferFBO ) );
		VideoMode_GetCurrentVideoMode( &wide, &tall, NULL );

		if ( qglRenderbufferStorageMultisampleEXT && bDoMSAAFBO > 0 && gl_extensions &&
			Q_strstr( gl_extensions, "GL_EXT_framebuffer_multisample" ) )
		{
			qglGenFramebuffersEXT( 1, &s_MSAAFBO.s_hBackBufferFBO );
			qglBindFramebufferEXT( GL_FRAMEBUFFER_EXT, s_MSAAFBO.s_hBackBufferFBO );
			qglGenRenderbuffersEXT( 1, &s_MSAAFBO.s_hBackBufferCB );
			qglBindRenderbufferEXT( GL_RENDERBUFFER_EXT, s_MSAAFBO.s_hBackBufferCB );
			qglRenderbufferStorageMultisampleEXT( GL_RENDERBUFFER_EXT, 4, GL_RGBA8, wide, tall );
			qglFramebufferRenderbufferEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT,
				GL_RENDERBUFFER_EXT, s_MSAAFBO.s_hBackBufferCB );
			qglGenRenderbuffersEXT( 1, &s_MSAAFBO.s_hBackBufferDB );
			qglBindRenderbufferEXT( GL_RENDERBUFFER_EXT, s_MSAAFBO.s_hBackBufferDB );
			qglRenderbufferStorageMultisampleEXT( GL_RENDERBUFFER_EXT, 4, GL_DEPTH_COMPONENT24, wide, tall );
			qglFramebufferRenderbufferEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT,
				GL_RENDERBUFFER_EXT, s_MSAAFBO.s_hBackBufferDB );
			if ( qglCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT )
			{
				if ( s_MSAAFBO.s_hBackBufferFBO )
					qglDeleteFramebuffersEXT( 1, &s_MSAAFBO.s_hBackBufferFBO );
				s_MSAAFBO.s_hBackBufferFBO = 0;
				if ( s_MSAAFBO.s_hBackBufferCB )
					qglDeleteRenderbuffersEXT( 1, &s_MSAAFBO.s_hBackBufferCB );
				s_MSAAFBO.s_hBackBufferCB = 0;
				if ( s_MSAAFBO.s_hBackBufferDB )
					qglDeleteRenderbuffersEXT( 1, &s_MSAAFBO.s_hBackBufferDB );
				s_MSAAFBO.s_hBackBufferDB = 0;
				if ( s_MSAAFBO.s_hBackBufferTex )
					qglDeleteTextures( 1, &s_MSAAFBO.s_hBackBufferTex );
				s_MSAAFBO.s_hBackBufferTex = 0;
				Con_DPrintf( "Error initializing MSAA frame buffer\n" );
				s_MSAAFBO.s_hBackBufferFBO = 0;
			}
		}
		else
		{
			Con_DPrintf( "MSAA backbuffer rendering disabled.\n" );
			s_MSAAFBO.s_hBackBufferFBO = 0;
		}

		if ( bDoScaledFBO > 0 )
		{
			int GL_TEX_MODE = GL_TEXTURE_RECTANGLE_ARB;
			if ( s_MSAAFBO.s_hBackBufferFBO )
				glEnable( GL_MULTISAMPLE );
			glEnable( GL_TEX_MODE );
			qglGenFramebuffersEXT( 1, &s_BackBufferFBO.s_hBackBufferFBO );
			qglBindFramebufferEXT( GL_FRAMEBUFFER_EXT, s_BackBufferFBO.s_hBackBufferFBO );
			if ( !s_MSAAFBO.s_hBackBufferFBO )
			{
				qglGenRenderbuffersEXT( 1, &s_BackBufferFBO.s_hBackBufferDB );
				qglBindRenderbufferEXT( GL_RENDERBUFFER_EXT, s_BackBufferFBO.s_hBackBufferDB );
				qglRenderbufferStorageEXT( GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT24, wide, tall );
				qglFramebufferRenderbufferEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT,
					GL_RENDERBUFFER_EXT, s_BackBufferFBO.s_hBackBufferDB );
			}

			glGenTextures( 1, &s_BackBufferFBO.s_hBackBufferTex );
			glBindTexture( GL_TEX_MODE, s_BackBufferFBO.s_hBackBufferTex );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
			glTexParameteri( GL_TEX_MODE, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
			glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
			glTexImage2D( GL_TEX_MODE, 0, GL_RGBA, wide, tall, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
			qglFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEX_MODE, s_BackBufferFBO.s_hBackBufferTex, 0 );
			glBindTexture( GL_TEX_MODE, 0 );
			glDisable( GL_TEX_MODE );
		}

		if ( !bDoScaledFBO || qglCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT )
		{
			FreeFBOObjects();
			int iFreq = COM_CheckParm( "-freq" );
			int refresh = 0;
			if ( iFreq )
			{
				refresh = atoi( com_argv[iFreq + 1] );
				Con_DPrintf( "Setting refresh rate to %dHz\n", refresh );
			}
			SDL_DisplayMode requestedMode, mode;
			requestedMode.w = wide;
			requestedMode.h = tall;
			requestedMode.format = 0;
			requestedMode.refresh_rate = refresh;
			if ( !SDL_GetClosestDisplayMode( 0, &requestedMode, &mode ) )
				Sys_Error( "Error initializing Main frame buffer\n" );
			Con_DPrintf( "Setting closest display mode: width:%d height:%d freq:%d format:%u\n",
				mode.w, mode.h, mode.refresh_rate, mode.format );
			if ( !bDoScaledFBO )
				Con_DPrintf( "FBO backbuffer rendering disabled.\n" );
			else
				Con_DPrintf( "FBO backbuffer rendering disabled due to create error.\n" );

			SDL_SetWindowDisplayMode( mainwindow, &mode );
			bNeedsFullScreenModeSwitch = 1;
			VideoMode_RestoreVideo();
		}
		if ( bDoScaledFBO > 0 )
			qglBindFramebufferEXT( GL_FRAMEBUFFER_EXT, 0 );
	}
	else
		s_MSAAFBO.s_hBackBufferFBO = 0;
	return 1;
}

void GL_Shutdown( HWND hwnd, HDC hdc, HGLRC hglrc )
{
	FreeFBOObjects();
}

int VID_Init( word *palette )
{
	int iVidCmd;
	Cvar_RegisterVariable( &gl_ztrick );
	Cvar_RegisterVariable( &gl_vsync );
	Cvar_RegisterVariable( &gl_lowlatency );
	Cvar_RegisterVariable( &gl_lowlatency_minslop_ms );
	Cvar_RegisterVariable( &gl_lowlatency_maxslop_ms );
	Cvar_RegisterVariable( &gl_lowlatency_debugoutput );
	iVidCmd = COM_CheckParm( "-gl_log" );
	if ( iVidCmd )
		Cmd_AddCommand( "gl_log", GLimp_EnableLogging );
	return 1;
}

void VID_TakeSnapshot( const char *pFilename )
{
	int i;
	FileHandle_t fp;
	BITMAPFILEHEADER hdr;
	BITMAPINFOHEADER bi;
	DWORD imageSize;
	byte *hp, b, *pBlue, *pRed;
	int width, height;

	if ( bDoScaledFBO > 0 || VideoMode_IsWindowed() )
	{
		width = window_rect.right - window_rect.left;
		height = window_rect.bottom - window_rect.top;
	}
	else
	{
		width = vid.width;
		height = vid.height;
	}
	imageSize = width * height * 3;
	fp = FS_OpenPathID( pFilename, "wb", "GAMECONFIG" );
	if ( !fp )
		Sys_Error( "Couldn't create file for snapshot.\n" );

	hdr.bfType = 0x4D42;
	hdr.bfSize = sizeof( hdr ) + sizeof( bi ) + imageSize;
	hdr.bfReserved1 = 0;
	hdr.bfReserved2 = 0;
	hdr.bfOffBits = sizeof( hdr ) + sizeof( bi );
	if ( FS_Write( &hdr, sizeof( hdr ), 1, fp ) != sizeof( hdr ) )
		Sys_Error( "Couldn't write file header to snapshot.\n" );

	bi.biSize = sizeof( bi );
	bi.biWidth = width;
	bi.biHeight = height;
	bi.biPlanes = 1;
	bi.biBitCount = 24;
	bi.biCompression = 0;
	bi.biSizeImage = 0;
	bi.biXPelsPerMeter = 0;
	bi.biYPelsPerMeter = 0;
	bi.biClrUsed = 0;
	bi.biClrImportant = 0;
	if ( FS_Write( &bi, sizeof( bi ), 1, fp ) != sizeof( bi ) )
		Sys_Error( "Couldn't write bitmap header to snapshot.\n" );

	hp = Mem_Malloc( width * 3 * height + 4 );
	if ( !hp )
		Sys_Error( "Couldn't allocate bitmap header to snapshot.\n" );
	qglPixelStorei( GL_PACK_ALIGNMENT, 1 );
	qglReadPixels( 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, hp );
	pRed = hp;
	pBlue = hp + 2;
	for ( i = 0; i < width * height; i++ )
	{
		b = *pRed;
		*pRed = *pBlue;
		*pBlue = b;
		pRed += 3;
		pBlue += 3;
	}

	for ( i = 0; i < height; i++ )
	{
		int newWidth = width * 3;
		newWidth += ( 4 - newWidth % 4 ) % 4;
		if ( FS_Write( hp + width * 3 * i, newWidth, 1, fp ) != newWidth )
			Sys_Error( "Couldn't write bitmap data snapshot.\n" );
	}
	Mem_Free( hp );
	FS_Close( fp );
}

void VID_TakeSnapshotRect( const char *pFilename, int x, int y, int w, int h )
{
	int i;
	FileHandle_t fp;
	BITMAPFILEHEADER hdr;
	BITMAPINFOHEADER bi;
	int imageSize;
	byte *hp, b, *pBlue, *pRed;

	imageSize = w * h * 3;
	fp = FS_OpenPathID( pFilename, "wb", "GAMECONFIG" );
	if ( !fp )
		Sys_Error( "Couldn't create file for snapshot.\n" );

	hdr.bfType = 0x4D42;
	hdr.bfSize = sizeof( hdr ) + sizeof( bi ) + imageSize;
	hdr.bfReserved1 = 0;
	hdr.bfReserved2 = 0;
	hdr.bfOffBits = sizeof( hdr ) + sizeof( bi );
	if ( FS_Write( &hdr, sizeof( hdr ), 1, fp ) != sizeof( hdr ) )
		Sys_Error( "Couldn't write file header to snapshot.\n" );

	bi.biSize = sizeof( bi );
	bi.biWidth = w;
	bi.biHeight = h;
	bi.biPlanes = 1;
	bi.biBitCount = 24;
	bi.biCompression = 0;
	bi.biSizeImage = 0;
	bi.biXPelsPerMeter = 0;
	bi.biYPelsPerMeter = 0;
	bi.biClrUsed = 0;
	bi.biClrImportant = 0;
	if ( FS_Write( &bi, sizeof( bi ), 1, fp ) != sizeof( bi ) )
		Sys_Error( "Couldn't write bitmap header to snapshot.\n" );

	hp = Mem_Malloc( imageSize );
	if ( !hp )
		Sys_Error( "Couldn't allocate bitmap header to snapshot.\n" );
	qglPixelStorei( GL_PACK_ALIGNMENT, 1 );
	qglReadPixels( x, y, w, h, GL_RGB, GL_UNSIGNED_BYTE, hp );
	pRed = hp;
	pBlue = hp + 2;
	for ( i = 0; i < w * h; i++ )
	{
		b = *pRed;
		*pRed = *pBlue;
		*pBlue = b;
		pRed += 3;
		pBlue += 3;
	}

	for ( i = 0; i < h; i++ )
	{
		int newWidth = w * 3;
		newWidth += ( 4 - newWidth % 4 ) % 4;
		if ( FS_Write( hp + w * 3 * i, newWidth, 1, fp ) != newWidth )
			Sys_Error( "Couldn't write bitmap data snapshot.\n" );
	}
	Mem_Free( hp );
	FS_Close( fp );
}

void VID_WriteBuffer( const char *pFilename )
{
	static char basefilename[260];
	static int filenumber;
	char filename[260];
	if ( pFilename )
	{
		Q_strncpy( basefilename, pFilename, sizeof( basefilename ) - 1 );
		filename[sizeof( filename ) - 1] = 0;
		filenumber = 1;
	}
	snprintf( filename, sizeof( filename ) - 1, "%s%05d.bmp", basefilename, filenumber );
	filename[sizeof( filename ) - 1] = 0;
	VID_TakeSnapshot( filename );
	filenumber++;
}

void VID_UpdateWindowVars( RECT *prc, int x, int y )
{
	if ( pmainwindow )
	{
		int w, h, x, y;
		SDL_GetWindowSize( *pmainwindow, &w, &h );
		SDL_GetWindowPosition( *pmainwindow, &x, &y );
		window_center_x = x + w / 2;
		window_center_y = y + h / 2;
		prc->top = y;
		prc->left = x;
		prc->right = x + w;
		prc->bottom = y + h;
	}
	else
	{
		window_center_x = x;
		window_center_y = y;
	}
	window_rect = *prc;
}

int VID_AllocBuffers( void )
{
	return 1;
}
