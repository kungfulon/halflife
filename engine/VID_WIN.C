#include "port.h"
#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "winquake.h"
#include "host.h"
#include "conprint.h"
#include "engine_color.h"

#include <SDL2/SDL.h>

RECT window_rect;
int window_center_x;
int window_center_y;
byte *vid_surfcache;
int vid_surfcachesize;
static int VID_highhunkmark;
static float s_fXMouseAspectAdjustment = 1;
static float s_fYMouseAspectAdjustment = 1;
byte *gppal = NULL;

float GetXMouseAspectRatioAdjustment( void )
{
	return s_fXMouseAspectAdjustment;
}

float GetYMouseAspectRatioAdjustment( void )
{
	return s_fYMouseAspectAdjustment;
}

void SetXMouseAspectRatioAdjustment( float flAdjustment )
{
	s_fXMouseAspectAdjustment = flAdjustment;
}

void SetYMouseAspectRatioAdjustment( float flAdjustment )
{
	s_fYMouseAspectAdjustment = flAdjustment;
}

qboolean VID_AllocBuffers( void )
{
	int tsize, tbuffersize;
	int width, height;

	vid.maxwarpwidth = 320;
	vid.maxwarpheight = 200;
	vid.colormap = gppal;
	vid.fullbright = 256;

	width = vid.width;
	height = vid.height;
	is15bit = vid.is15bit;

	tsize = width * height * sizeof( short );
	tbuffersize = D_SurfaceCacheForRes( width, height );
	tsize += tbuffersize;

	if ( host_parms.memsize - tsize + 0x130000 < minimum_memory )
	{
		Con_SafePrintf( "Not enough memory for video mode\n" );
		return false;
	}

	vid_surfcachesize = tbuffersize;

	if ( d_pzbuffer )
	{
		D_FlushCaches();
		Hunk_FreeToHighMark( VID_highhunkmark );
		d_pzbuffer = NULL;
	}

	VID_highhunkmark = Hunk_HighMark();
	d_pzbuffer = (short *)Hunk_HighAllocName( tsize, "video" );
	vid_surfcache = (byte *)(d_pzbuffer + width * height);
	D_InitCaches();

	return true;
}

int VID_Init( word *palette )
{
	gppal = (byte *)palette;
	if ( !VID_AllocBuffers() )
		return 0;

	S_Init();
	return 1;
}

void VID_TakeSnapshot( const char *pFilename )
{
}

void VID_WriteBuffer( const char *pFilename )
{
}

void VID_UpdateWindowVars( RECT *prc, int x, int y )
{
	if ( pmainwindow )
	{
		int w, h, x, y;
		SDL_GetWindowSize( *pmainwindow, &w, &h );
		SDL_GetWindowPosition( *pmainwindow, &x, &y );
		prc->left = x;
		prc->right = x + w;
		prc->top = y;
		prc->bottom = y + h;

		window_center_x = x + w / 2;
		window_center_y = y + h / 2;
	}
	else
	{
		window_center_x = x;
		window_center_y = y;
	}
	window_rect = *prc;
}
