#define HL_SOFTWARE_MODEL

#include "quakedef.h"
#include "cl_draw.h"
#include "hud.h"
#include "SBAR.H"
#include "screen.h"
#include "vid.h"

int ScreenTransform( vec_t *point, vec_t *screen );

extern cvar_t crosshair;
extern sfx_t *cl_sfx_geiger1;
extern sfx_t *cl_sfx_geiger2;
extern sfx_t *cl_sfx_geiger3;
extern sfx_t *cl_sfx_geiger4;
extern sfx_t *cl_sfx_geiger5;
extern sfx_t *cl_sfx_geiger6;

int gHealth = 100;
double gfFade = 0.0;
int gAmmo = 0;
double gfAmmoFade = 0.0;
int giHudLevel = 1;
int giSelectMode = 1;
int giSelAmmo1 = -1;
int giSelAmmo2 = -1;
int giClipAmmo;
int giTotalAmmo;
int giSecondAmmo;
int giAmmoDigits;
int giHealthWidth;
int giAmmoWidth;
int giGeigerRange = -1;
double gflGeigerDelay = -1.0;

void HudSizeUp( void )
{
	if ( scr_viewsize.value < 120 )
		Cvar_SetValue( "viewsize", scr_viewsize.value + 10 );
}

void HudSizeDown( void )
{
	if ( scr_viewsize.value > 30 )
		Cvar_SetValue( "viewsize", scr_viewsize.value - 10 );
}

void Sbar_Geiger( void )
{
	int pct;
	float flvol;
	sfx_t *rgsfx[3];
	int i;

	if ( gflGeigerDelay > cl.time )
		return;
	gflGeigerDelay = cl.time + 0.1;

	if ( giGeigerRange <= 0 || giGeigerRange >= 1000 )
		return;
	if ( giGeigerRange > 800 )
	{
		// Original i386 behavior. At 801 through 999, flvol is read
		// uninitialized below. The random draws still advance, but
		// pct is zero so the sound index and volume are never used.
		pct = 0;
	}
	else if ( giGeigerRange > 600 )
	{
		pct = 2;
		flvol = 0.4f;
		rgsfx[0] = cl_sfx_geiger1;
		rgsfx[1] = cl_sfx_geiger1;
		i = 2;
	}
	else if ( giGeigerRange > 500 )
	{
		pct = 4;
		flvol = 0.5f;
		rgsfx[0] = cl_sfx_geiger1;
		rgsfx[1] = cl_sfx_geiger2;
		i = 2;
	}
	else if ( giGeigerRange > 400 )
	{
		pct = 8;
		flvol = 0.6f;
		rgsfx[0] = cl_sfx_geiger1;
		rgsfx[1] = cl_sfx_geiger2;
		rgsfx[2] = cl_sfx_geiger3;
		i = 3;
	}
	else if ( giGeigerRange > 300 )
	{
		pct = 8;
		flvol = 0.7f;
		rgsfx[0] = cl_sfx_geiger2;
		rgsfx[1] = cl_sfx_geiger3;
		rgsfx[2] = cl_sfx_geiger4;
		i = 3;
	}
	else if ( giGeigerRange > 200 )
	{
		pct = 28;
		flvol = 0.78f;
		rgsfx[0] = cl_sfx_geiger2;
		rgsfx[1] = cl_sfx_geiger3;
		rgsfx[2] = cl_sfx_geiger4;
		i = 3;
	}
	else if ( giGeigerRange > 150 )
	{
		pct = 40;
		flvol = 0.8f;
		rgsfx[0] = cl_sfx_geiger3;
		rgsfx[1] = cl_sfx_geiger4;
		rgsfx[2] = cl_sfx_geiger5;
		i = 3;
	}
	else if ( giGeigerRange > 100 )
	{
		pct = 60;
		flvol = 0.85f;
		rgsfx[0] = cl_sfx_geiger3;
		rgsfx[1] = cl_sfx_geiger4;
		rgsfx[2] = cl_sfx_geiger5;
		i = 3;
	}
	else if ( giGeigerRange > 75 )
	{
		pct = 80;
		flvol = 0.9f;
		rgsfx[0] = cl_sfx_geiger4;
		rgsfx[1] = cl_sfx_geiger5;
		rgsfx[2] = cl_sfx_geiger6;
		i = 3;
	}
	else if ( giGeigerRange > 50 )
	{
		pct = 90;
		flvol = 0.95f;
		rgsfx[0] = cl_sfx_geiger5;
		rgsfx[1] = cl_sfx_geiger6;
		i = 2;
	}
	else
	{
		pct = 95;
		flvol = 1.0f;
		rgsfx[0] = cl_sfx_geiger5;
		rgsfx[1] = cl_sfx_geiger6;
		i = 2;
	}

	flvol = RandomFloat( 0, 0.5 ) * flvol + 0.25;
	if ( RandomLong( 0, 127 ) < pct || RandomLong( 0, 127 ) < pct )
		S_StartDynamicSound( -1, CHAN_AUTO, rgsfx[RandomLong( 0, i - 1 )], r_origin, flvol, 1.0, 0, 100 );
}

void Sbar_Draw( void )
{
	if ( !giHudLevel || scr_con_current == vid.height )
		return;

	scr_copyeverything = 1;
	if ( crosshair.value )
	{
		float x, y;
		vec3_t angles, forward, point, screen;

		x = scr_vrect.x + scr_vrect.width / 2;
		y = scr_vrect.y + scr_vrect.height / 2;
		VectorAdd( r_refdef.viewangles, cl.crosshairangle, angles );
		AngleVectors( angles, forward, NULL, NULL );
		VectorAdd( r_origin, forward, point );
		ScreenTransform( point, screen );
#ifdef SW_ENGINE
		x += screen[0] * xscale + 0.5;
		y += screen[1] * yscale + 0.5;
#else
		x += 0.5 * screen[0] * scr_vrect.width + 0.5;
		y += 0.5 * screen[1] * scr_vrect.height + 0.5;
#endif

		DrawCrosshair( x, y );
	}
}

#ifdef SW_ENGINE
void FillBackGround( void )
{
	int x, y, width, height;

	if ( scr_vrect.width == vid.width && scr_vrect.height == vid.height )
		return;
	if ( scr_vrect.height != vid.height )
	{
		y = scr_vrect.y + scr_vrect.height;
		Draw_Fill( 0, y, vid.width, vid.height - y, 0 );
	}
	if ( scr_vrect.x )
	{
		x = scr_vrect.x;
		height = scr_vrect.y + scr_vrect.height;
		Draw_Fill( 0, 0, x, height, 0 );
		Draw_Fill( scr_vrect.x + scr_vrect.width, 0, x, height, 0 );
	}
	if ( scr_vrect.height != vid.height )
	{
		width = vid.width;
		Draw_Fill( scr_vrect.x, 0, width, scr_vrect.y, 0 );
	}
}
#endif
