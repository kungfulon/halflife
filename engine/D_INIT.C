#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"

cvar_t d_subdiv16 = { "d_subdiv16", "1" };
cvar_t d_mipcap = { "d_mipcap", "0" };
cvar_t d_mipscale = { "d_mipscale", "1" };
cvar_t d_spriteskip = { "d_spriteskip", "0", FCVAR_ARCHIVE };
surfcache_t *d_initial_rover;
qboolean d_roverwrapped;
int d_minmip;
float d_scalemip[3];
static float basemip[3] = { 1.0f, 0.4f, 0.2f };
extern int d_aflatcolor;
void (*d_drawspans)(espan_t *);

void D_Init( void )
{
	Cvar_RegisterVariable( &d_mipcap );
	Cvar_RegisterVariable( &d_subdiv16 );
	Cvar_RegisterVariable( &d_mipscale );
	Cvar_RegisterVariable( &d_spriteskip );

	r_drawpolys = false;
	r_worldpolysbacktofront = false;
	r_recursiveaffinetriangles = true;
	r_pixbytes = 1;
	r_aliasuvscale = 1.0;
	D_InitFade();
}

void D_CopyRects( vrect_t *prects, int transparent )
{
}

void D_TurnZOn( void )
{
}

void D_SetupFrame( void )
{
	int i;

	if ( r_dowarp )
	{
		d_viewbuffer = r_warpbuffer;
		screenwidth = WARP_WIDTH;
	}
	else
	{
		d_viewbuffer = vid.buffer;
		screenwidth = vid.rowbytes;
	}

	d_roverwrapped = false;
	d_initial_rover = sc_rover;

	d_minmip = (int)d_mipcap.value;
	if ( d_minmip > 3 )
		d_minmip = 3;
	else if ( d_minmip < 0 )
		d_minmip = 0;

	for ( i = 0; i < 3; i++ )
		d_scalemip[i] = basemip[i] * d_mipscale.value;

	d_drawspans = D_DrawSpans8;
	d_aflatcolor = 0;
}

void D_UpdateRects( vrect_t *prect )
{
}
