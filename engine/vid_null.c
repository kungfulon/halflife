#include "quakedef.h"

void *Hunk_AllocName( int size, char *name );

qboolean scr_skipupdate;
float scr_con_current;
float scr_centertime_off;
viddef_t vid;
vec3_t vup;
vec3_t vpn;
vec3_t vright;
vec3_t r_origin;
int r_pixbytes = 1;
texture_t *r_notexture_mip;
int r_visframecount;
mleaf_t *r_viewleaf;
mleaf_t *r_oldviewleaf;
byte texgammatable[256];
cvar_t r_wadtextures = { "r_wadtextures", "0" };
cvar_t scr_downloading = { "scr_downloading", "-1.0" };

// Dedicated server. The client-side entry points below are intentionally inert.
void VID_SetPalette( word *palette ) {}
void VID_ShiftPalette( word *palette ) {}
void VID_WriteBuffer( const char *pFilename ) {}
int VID_Init( word *palette ) { return 1; }
void D_FlushCaches( void ) {}
void R_SetStackBase( void ) {}
void SCR_UpdateScreen( void ) {}
void V_Init( void ) {}
void Draw_Init( void ) {}
void SCR_Init( void ) {}
void R_Init( void ) {}
void SCR_BeginLoadingPlaque( qboolean reconnect ) {}
void SCR_EndLoadingPlaque( void ) {}
void R_InitSky( void ) {}
void R_MarkLeaves( void ) {}

void R_InitTextures( void )
{
	int x, y, m;
	byte *dest;

	// A checkerboard at each mip level for missing textures.
	r_notexture_mip = Hunk_AllocName( sizeof( texture_t ) + 16*16 + 8*8 + 4*4 + 2*2, "notexture" );
	r_notexture_mip->width = r_notexture_mip->height = 16;
	r_notexture_mip->offsets[0] = sizeof( texture_t );
	r_notexture_mip->offsets[1] = sizeof( texture_t ) + 16*16;
	r_notexture_mip->offsets[2] = sizeof( texture_t ) + 16*16 + 8*8;
	r_notexture_mip->offsets[3] = sizeof( texture_t ) + 16*16 + 8*8 + 4*4;

	for ( m = 0; m < 4; m++ )
	{
		dest = (byte *)r_notexture_mip + r_notexture_mip->offsets[m];
		for ( y = 0; y < ( 16 >> m ); y++ )
			for ( x = 0; x < ( 16 >> m ); x++ )
				if ( ( y < ( 8 >> m ) ) ^ ( x < ( 8 >> m ) ) )
					*dest++ = 0;
				else
					*dest++ = 255;
	}
}

void StartLoadingProgressBar( const char *loadingType, int numProgressPoints ) {}
void ContinueLoadingProgressBar( const char *loadingType, int progressPoint, float progressFraction ) {}
void SetLoadingProgressBarStatusText( const char *statusText ) {}
