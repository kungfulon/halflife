#include "quakedef.h"
#include "cl_draw.h"
#include "cl_tent.h"
#ifdef SW_ENGINE
#include "engine_color.h"
#else
#include "GLQUAKE.H"
#endif

#define MAX_SPRITES 256

typedef struct spritelist_s
{
	model_t *pSprite;
	char *pName;
	int frameCount;
} SPRITELIST;

extern viddef_t vid;
extern qboolean filterMode;
extern float filterColorRed, filterColorGreen, filterColorBlue;
extern float filterBrightness;

static SPRITELIST *gSpriteList;
static int gSpriteCount;
static msprite_t *gpSprite;
word gSpritePalette[256];
HANDLE_SPRITE ghCrosshair;
wrect_t gCrosshairRc;
int gCrosshairR;
int gCrosshairG;
int gCrosshairB;
qboolean gSpriteMipMap = true;

void SetFilterMode( int mode )
{
	RecEngSetFilterMode( mode );
	filterMode = mode;
}

void SetFilterColor( float r, float g, float b )
{
	RecEngSetFilterColor( r, g, b );
	filterColorRed = r;
	filterColorGreen = g;
	filterColorBlue = b;
}

void SetFilterBrightness( float brightness )
{
	RecEngSetFilterBrightness( brightness );
	filterBrightness = brightness;
}

void SetCrosshair( HANDLE_SPRITE hspr, wrect_t rc, int r, int g, int b )
{
	RecEngSetCrosshair( hspr, rc, r, g, b );
	ghCrosshair = hspr;
	gCrosshairRc = rc;
	gCrosshairR = r;
	gCrosshairG = g;
	gCrosshairB = b;
}

void DrawCrosshair( int x, int y )
{
	if ( ghCrosshair )
	{
		SPR_Set( ghCrosshair, gCrosshairR, gCrosshairG, gCrosshairB );
		y -= (gCrosshairRc.bottom - gCrosshairRc.top) / 2;
		x -= (gCrosshairRc.right - gCrosshairRc.left) / 2;
		SPR_DrawHoles( 0, x, y, &gCrosshairRc );
	}
}

HANDLE_SPRITE SPR_Load( const char *pTextureName )
{
	int i;

	RecEngSPR_Load( pTextureName );
	if ( !pTextureName || !gSpriteList || gSpriteCount <= 0 )
		return 0;
	for ( i = 0; i < gSpriteCount; i++ )
	{
		if ( !gSpriteList[i].pSprite )
		{
			gSpriteList[i].pName = Mem_Malloc( Q_strlen( pTextureName ) + 1 );
			Q_strcpy( gSpriteList[i].pName, pTextureName );
		}
		if ( !Q_stricmp( pTextureName, gSpriteList[i].pName ) )
		{
			gSpriteMipMap = false;
			gSpriteList[i].pSprite = Mod_ForName( pTextureName, false, true );
			gSpriteMipMap = true;
			if ( !gSpriteList[i].pSprite )
				return 0;
			gSpriteList[i].frameCount = ModelFrameCount( gSpriteList[i].pSprite );
			return i + 1;
		}
	}

	Sys_Error( "cannot allocate more than %d HUD sprites\n", MAX_SPRITES );
	return 0;
}

void SPR_Shutdown( void )
{
	int i;

	if ( !host_initialized )
		return;
	if ( gSpriteList )
	{
		for ( i = 0; i < gSpriteCount; i++ )
		{
			if ( gSpriteList[i].pSprite )
				Mod_UnloadSpriteTextures( gSpriteList[i].pSprite );
			if ( gSpriteList[i].pName )
				Mem_Free( gSpriteList[i].pName );
		}
		Mem_Free( gSpriteList );
	}
	gSpriteList = NULL;
	gSpriteCount = 0;
	gpSprite = NULL;
	ghCrosshair = 0;
}

void SPR_Shutdown_NoModelFree( void )
{
	int i;

	if ( !host_initialized )
		return;
	if ( gSpriteList )
	{
		for ( i = 0; i < gSpriteCount; i++ )
		{
			if ( gSpriteList[i].pName )
				Mem_Free( gSpriteList[i].pName );
		}
		Mem_Free( gSpriteList );
	}
	gSpriteList = NULL;
	gSpriteCount = 0;
	gpSprite = NULL;
	ghCrosshair = 0;
}

SPRITELIST *SPR_Get( HANDLE_SPRITE hSprite )
{
	int spriteIndex = hSprite - 1;
	if ( spriteIndex < 0 || spriteIndex >= gSpriteCount )
		return NULL;
	return &gSpriteList[spriteIndex];
}

const struct model_s *SPR_GetModelPointer( HANDLE_SPRITE hSprite )
{
	SPRITELIST *pList = SPR_Get( hSprite );
	if ( !pList )
		return NULL;
	return pList->pSprite;
}

msprite_t *SPR_Pointer( SPRITELIST *pList )
{
	return pList->pSprite->cache.data;
}

void SPR_Init( void )
{
	int listSize;

	if ( gSpriteList )
		return;
	ghCrosshair = 0;
	gSpriteCount = MAX_SPRITES;
	listSize = sizeof( SPRITELIST ) * gSpriteCount;
	gSpriteList = Mem_ZeroMalloc( listSize );
	gpSprite = NULL;
}

int SPR_Frames( HANDLE_SPRITE hSprite )
{
	SPRITELIST *pList;
	RecEngSPR_Frames( hSprite );
	pList = SPR_Get( hSprite );
	if ( !pList )
		return 0;
	return pList->frameCount;
}

int SPR_Width( HANDLE_SPRITE hSprite, int frame )
{
	mspriteframe_t *pFrame;
	SPRITELIST *pList;
	msprite_t *pSprite;

	RecEngSPR_Width( hSprite, frame );
	pList = SPR_Get( hSprite );
	if ( !pList )
		return 0;
	pSprite = SPR_Pointer( pList );
	pFrame = R_GetSpriteFrame( pSprite, frame );
	if ( !pFrame )
		return 0;
	return pFrame->width;
}

int SPR_Height( HANDLE_SPRITE hSprite, int frame )
{
	mspriteframe_t *pFrame;
	SPRITELIST *pList;
	msprite_t *pSprite;

	RecEngSPR_Height( hSprite, frame );
	pList = SPR_Get( hSprite );
	if ( !pList )
		return 0;
	pSprite = SPR_Pointer( pList );
	pFrame = R_GetSpriteFrame( pSprite, frame );
	if ( !pFrame )
		return 0;
	return pFrame->height;
}

void UnpackPalette( word *pDest, word *pSource, int r, int g, int b )
{
#ifdef SW_ENGINE
	word *red, *green, *blue;
	int i;

	r = (r * 192) & 0xFF00;
	g = (g * 192) & 0xFF00;
	b = (b * 192) & 0xFF00;

	red = red_64klut + r;
	green = green_64klut + g;
	blue = blue_64klut + b;

	for ( i = 0; i < 256; i++ )
		pDest[i] = red[pSource[i*4]] | green[pSource[i*4+1]] | blue[pSource[i*4+2]];
#endif
}

void SPR_Set( HANDLE_SPRITE hSprite, int r, int g, int b )
{
	SPRITELIST *pList;

	RecEngSPR_Set( hSprite, r, g, b );
	pList = SPR_Get( hSprite );
	if ( !pList )
		return;
	gpSprite = SPR_Pointer( pList );
	if ( gpSprite )
	{
#ifdef SW_ENGINE
		word *pPalette = (word *)((byte *)gpSprite + gpSprite->paloffset);
		UnpackPalette( gSpritePalette, pPalette, r, g, b );
#else
		qglColor4f( r / 255.0, g / 255.0, b / 255.0, 1 );
#endif
	}
}

void SPR_Draw( int frame, int x, int y, const wrect_t *prc )
{
	mspriteframe_t *pFrame;

	RecEngSPR_Draw( frame, x, y, prc );
	if ( !gpSprite || x >= (int)vid.width || y >= (int)vid.height )
		return;
	pFrame = R_GetSpriteFrame( gpSprite, frame );
	if ( !pFrame )
	{
		Con_DPrintf( "Client.dll SPR_Draw error:  invalid frame\n" );
		return;
	}
	Draw_SpriteFrame( pFrame, gSpritePalette, x, y, prc );
}

void SPR_DrawHoles( int frame, int x, int y, const wrect_t *prc )
{
	mspriteframe_t *pFrame;

	RecEngSPR_DrawHoles( frame, x, y, prc );
	if ( !gpSprite || x >= (int)vid.width || y >= (int)vid.height )
		return;
	pFrame = R_GetSpriteFrame( gpSprite, frame );
	if ( !pFrame )
	{
		Con_DPrintf( "Client.dll SPR_DrawHoles error:  invalid frame\n" );
		return;
	}
	Draw_SpriteFrameHoles( pFrame, gSpritePalette, x, y, prc );
}

void SPR_DrawAdditive( int frame, int x, int y, const wrect_t *prc )
{
	mspriteframe_t *pFrame;

	RecEngSPR_DrawAdditive( frame, x, y, prc );
	if ( !gpSprite || x >= (int)vid.width || y >= (int)vid.height )
		return;
	pFrame = R_GetSpriteFrame( gpSprite, frame );
	if ( !pFrame )
	{
		Con_DPrintf( "Client.dll SPR_DrawAdditive error:  invalid frame\n" );
		return;
	}
	Draw_SpriteFrameAdditive( pFrame, gSpritePalette, x, y, prc );
}

void SPR_DrawGeneric( int frame, int x, int y, const wrect_t *prc, int src, int dest, int width, int height )
{
	mspriteframe_t *pFrame;

	RecEngSPR_DrawGeneric( frame, x, y, prc, src, dest, width, height );
	if ( !gpSprite || x >= (int)vid.width || y >= (int)vid.height )
		return;
	pFrame = R_GetSpriteFrame( gpSprite, frame );
	if ( !pFrame )
	{
		Con_DPrintf( "Client.dll SPR_DrawGeneric error: invalid frame\n" );
		return;
	}
	Draw_SpriteFrameGeneric( pFrame, gSpritePalette, x, y, prc, src, dest, width, height );
}

void SPR_EnableScissor( int x, int y, int width, int height )
{
	RecEngSPR_EnableScissor( x, y, width, height );
	EnableScissorTest( x, y, width, height );
}

void SPR_DisableScissor( void )
{
	RecEngSPR_DisableScissor();
	DisableScissorTest();
}
