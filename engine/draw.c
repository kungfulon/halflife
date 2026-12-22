#ifdef SW_ENGINE
#include "engine_common.h"
#include "model.h"
#include "cvardef.h"
#include "cl_entity.h"
#include "draw.h"
#include "d_iface.h"
#include "vid.h"
#include "engine_color.h"
#include <x86intrin.h>
#include "render.h"
#include "sys.h"
#include "conprint.h"
#include "mem.h"
#include "client_api.h"
#include "client.h"
#include "sound.h"
#include "decals.h"
#include "cvar.h"
#include "screen.h"
#include "view.h"
#include "vgui2/text_draw.h"

extern qboolean m_bDrawInitialized;
extern char decal_names[512][16];

void Sys_Warning( char *pszWarning, ... );
int IntersectWRect( const wrect_t *prc1, const wrect_t *prc2, wrect_t *prc );

typedef struct
{
	vrect_t rect;
	int width;
	int height;
	byte *ptexbytes;
	byte *palette;
	int rowbytes;
} rectdesc_t;

static int firsttime = 1;
static wrect_t scissor_rect;
static int scissor_x;
static int scissor_y;
static int scissor_x2;
static int scissor_y2;
static qboolean giScissorTest;
static rectdesc_t r_rectdesc;
qpic_t *draw_disc;
qpic_t *draw_backtile;
extern cvar_t con_color;
extern cachewad_t *menu_wad;
cachewad_t custom_wad;
cachepic_t menu_cachepics[16];
int menu_numcachepics;

short hlRGB( word *p, int i )
{
	p += i * 4;
	if ( is15bit )
		return (((short)p[2] << 7) & 0x7C00) | (((short)p[1] << 2) & 0x03E0) | ((short)p[0] >> 3);
	else
		return (((short)p[2] << 8) & 0xF800) | (((short)p[1] << 3) & 0x07E0) | ((short)p[0] >> 3);
}

short PackedRGB( byte *p, int i )
{
	p += i * 3;
	if ( is15bit )
		return (((short)p[0] << 7) & 0x7C00) | (((short)p[1] << 2) & 0x03E0) | ((short)p[2] >> 3);
	else
		return (((short)p[0] << 8) & 0xF800) | (((short)p[1] << 3) & 0x07E0) | ((short)p[2] >> 3);
}

short PutRGB( colorVec *pcv )
{
	if ( is15bit )
		return (((short)pcv->r << 7) & 0x7C00) | (((short)pcv->g << 2) & 0x03E0) | ((short)pcv->b >> 3);
	else
		return (((short)pcv->r << 8) & 0xF800) | (((short)pcv->g << 3) & 0x07E0) | ((short)pcv->b >> 3);
}

short RGBToPacked( unsigned char *p )
{
	if ( is15bit )
		return (((short)p[0] << 7) & 0x7C00) | (((short)p[1] << 2) & 0x03E0) | ((short)p[2] >> 3);
	else
		return (((short)p[0] << 8) & 0xF800) | (((short)p[1] << 3) & 0x07E0) | ((short)p[2] >> 3);
}

void GetRGB( short s, colorVec *pcv )
{
	pcv->b = (s & 0x001F) << 3;
	if ( is15bit )
	{
		pcv->g = (s & 0x03E0) >> 2;
		pcv->r = (s & 0x7C00) >> 7;
	}
	else
	{
		pcv->g = (s & 0x07E0) >> 3;
		pcv->r = (s & 0xF800) >> 8;
	}
}
#else
#include "quakedef.h"
#endif

void Draw_MiptexTexture( cachewad_t *wad, byte *data )
{
	texture_t *tex;
	miptex_t *mip, tmp;
	int i, pix, palette;
	byte *pal;

	if ( wad->cacheExtra != sizeof( texture_t ) - sizeof( miptex_t ) )
		Sys_Error( "Draw_MiptexTexture: Bad cached wad %s\n", wad->name );

	tex = (texture_t *)data;
	mip = (miptex_t *)( data + wad->cacheExtra );
	tmp = *mip;
	Q_memcpy( tex->name, tmp.name, sizeof( tex->name ) );
	tex->width = LittleLong( tmp.width );
	tex->height = LittleLong( tmp.height );
	tex->anim_total = tex->anim_min = tex->anim_max = 0;
	tex->anim_next = tex->alternate_anims = NULL;

	for ( i = 0; i < 4; ++i )
		tex->offsets[i] = LittleLong( tmp.offsets[i] ) + wad->cacheExtra;

	pix = tex->width * tex->height;
	pix += ( pix >> 2 ) + ( pix >> 4 ) + ( pix >> 6 );
	tex->paloffset = tex->offsets[0] + pix + sizeof( unsigned short );
	palette = *(unsigned short *)( (byte *)( mip + 1 ) + pix );
	pal = data + tex->paloffset;
	if ( gfCustomBuild )
	{
		Q_strncpy( tex->name, szCustName, sizeof( tex->name ) - 1 );
		tex->name[sizeof( tex->name ) - 1] = 0;
	}

	if ( pal[255*3] == 0 && pal[255*3+1] == 0 && pal[255*3+2] == 255 )
		tex->name[0] = '{';
	else
		tex->name[0] = '}';

	for ( i = 0; i < palette; i++ )
	{
		pal[i*3] = texgammatable[pal[i*3]];
		pal[i*3+1] = texgammatable[pal[i*3+1]];
		pal[i*3+2] = texgammatable[pal[i*3+2]];
	}
}

#ifdef SW_ENGINE
qpic_t *Draw_PicFromWad( char *pszName )
{
	if ( !pszName )
		return NULL;
	return W_GetLumpName( 0, pszName );
}

qpic_t *Draw_CachePic( char *path )
{
	qpic_t *ret;
	int idx;

	idx = Draw_CacheIndex( menu_wad, path );
	ret = Draw_CacheGet( menu_wad, idx );
	return ret;
}

void Draw_Init( void )
{
	Draw_Shutdown();
	VGUI2_Draw_Init();
	firsttime = 1;
	m_bDrawInitialized = true;
	menu_wad = Mem_Malloc( sizeof( *menu_wad ) );
	Q_memset( menu_wad, 0, sizeof( *menu_wad ) );
	Draw_CacheWadInit( "cached.wad", 16, menu_wad );
	Draw_CacheWadHandler( &custom_wad, Draw_MiptexTexture, sizeof( texture_t ) - sizeof( miptex_t ) );
	Q_memset( decal_names, 0, sizeof( decal_names ) );
	draw_disc = Draw_PicFromWad( "lambda" );
	Draw_GetDefaultColor();
}

void Draw_ResetTextColor( void )
{
	Draw_GetDefaultColor();
}

void Draw_SetTextColor( float r, float g, float b )
{
	g_engdstAddrs.pfnDrawSetTextColor( &r, &g, &b );
	VGUI2_Draw_SetTextColor( r * 255, g * 255, b * 255 );
}

void Draw_GetDefaultColor( void )
{
	int ir, ig, ib;
	int num = sscanf( con_color.string, "%i %i %i", &ir, &ig, &ib );
	if ( num == 3 )
		VGUI2_Draw_SetTextColor( ir, ig, ib );
}

int Draw_Character( int x, int y, int num, unsigned int font )
{
	return VGUI2_Draw_Character( x, y, num, font );
}

int Draw_String( int x, int y, char *str )
{
	int wide = VGUI2_DrawString( x, y, str, VGUI2_GetConsoleFont() );
	Draw_ResetTextColor();
	return x + wide;
}

void Draw_DebugChar( char num )
{
}

int Draw_StringLen( const char *psz, unsigned int font )
{
	return VGUI2_Draw_StringLen( psz, font );
}

int Draw_MessageFontInfo( short *pWidth, unsigned int font )
{
	return VGUI2_GetFontTall( font );
}

int Draw_MessageCharacterAdd( int x, int y, int num, int rr, int gg, int bb, unsigned int font )
{
	return VGUI2_Draw_CharacterAdd( x, y, num, rr, gg, bb, font );
}

void Draw_Pic( int x, int y, qpic_t *pic )
{
	byte *source, *palette;
	unsigned short *pusdest;
	int v, u;

	if ( !pic )
		return;
	if ( x < 0 || x + pic->width > (int)vid.width || y < 0 || y + pic->height > (int)vid.height )
	{
		Sys_Warning( "Draw_Pic: bad coordinates" );
		return;
	}

	source = pic->data;
	pusdest = (unsigned short *)vid.buffer + (vid.rowbytes >> 1) * y + x;
	palette = source + pic->width * pic->height + 2;
	for ( v = 0; v < pic->height; v++ )
	{
		for ( u = 0; u < pic->width; u++ )
			pusdest[u] = PackedRGB( palette, source[u] );
		pusdest += vid.rowbytes >> 1;
		source += pic->width;
	}
}

void Draw_AlphaPic( int x, int y, qpic_t *pPic, colorVec *pc, int iAlpha )
{
	if ( pPic )
		Draw_AlphaSubPic( x, y, 0, 0, pPic->width, pPic->height, pPic, pc, iAlpha );
}

void Draw_AlphaSubPic( int xDest, int yDest, int xSrc, int ySrc, int iWidth, int iHeight, qpic_t *pPic, colorVec *pc, int iAlpha )
{
	byte *source, *palette;
	unsigned short *pusdest;
	int v, u, iDestDelta;
	int r, g, b;

	if ( !pPic )
		return;
	if ( xDest < 0 || xDest + iWidth > (int)vid.width || yDest < 0 || yDest + iHeight > (int)vid.height )
	{
		Sys_Warning( "Draw_AlphaPic: bad coordinates" );
		return;
	}

	if ( pc )
	{
		r = pc->r;
		g = pc->g;
		b = pc->b;
	}

	source = pPic->data;
	pusdest = (unsigned short *)vid.buffer + (vid.rowbytes >> 1) * yDest + xDest;
	palette = source + pPic->width * pPic->height + 2;
	source += ySrc * pPic->width;
	iHeight += ySrc;
	iWidth += xSrc;
	iHeight = iHeight < pPic->height ? iHeight : pPic->height;
	iWidth = iWidth < pPic->width ? iWidth : pPic->width;
	iDestDelta = (vid.rowbytes >> 1) - (iWidth - xSrc);
	if ( pc )
	{
		for ( v = ySrc; v < iHeight; v++ )
		{
			for ( u = xSrc; u < iWidth; u++, pusdest++ )
			{
				if ( source[u] )
				{
					colorVec cv;
					int iNewAlpha = (source[u] * iAlpha) >> 8;
					GetRGB( *pusdest, &cv );
					cv.r = (r * iNewAlpha + cv.r * (255 - iNewAlpha)) >> 8;
					cv.g = (g * iNewAlpha + cv.g * (255 - iNewAlpha)) >> 8;
					cv.b = (b * iNewAlpha + cv.b * (255 - iNewAlpha)) >> 8;
					*pusdest = PutRGB( &cv );
				}
			}
			pusdest += iDestDelta;
			source += pPic->width;
		}
	}
	else
	{
		for ( v = ySrc; v < iHeight; v++ )
		{
			for ( u = xSrc; u < iWidth; u++, pusdest++ )
			{
				if ( source[u] != 255 )
				{
					colorVec cv;
					GetRGB( *pusdest, &cv );
					cv.r = (palette[source[u]*3] * iAlpha + cv.r * (255 - iAlpha)) >> 8;
					cv.g = (palette[source[u]*3+1] * iAlpha + cv.g * (255 - iAlpha)) >> 8;
					cv.b = (palette[source[u]*3+2] * iAlpha + cv.b * (255 - iAlpha)) >> 8;
					*pusdest = PutRGB( &cv );
				}
			}
			pusdest += iDestDelta;
			source += pPic->width;
		}
	}
}

void Draw_AlphaAddPic( int x, int y, qpic_t *pic, colorVec *pc, int iAlpha )
{
	byte *source, *palette;
	unsigned short *pusdest;
	int v, u;

	if ( !pic )
		return;
	if ( x < 0 || x + pic->width > (int)vid.width || y < 0 || y + pic->height > (int)vid.height )
	{
		Sys_Warning( "Draw_AlphaPic: bad coordinates" );
		return;
	}

	source = pic->data;
	pusdest = (unsigned short *)vid.buffer + (vid.rowbytes >> 1) * y + x;
	palette = source + pic->width * pic->height + 2;
	for ( v = 0; v < pic->height; v++ )
	{
		for ( u = 0; u < pic->width; u++ )
		{
			if ( source[u] != 255 )
			{
				colorVec cv;
				GetRGB( pusdest[u], &cv );
				cv.r += (palette[source[u]*3] * iAlpha) >> 8;
				if ( cv.r > 255 )
					cv.r = 255;
				cv.g += (palette[source[u]*3+1] * iAlpha) >> 8;
				if ( cv.g > 255 )
					cv.g = 255;
				cv.b += (palette[source[u]*3+2] * iAlpha) >> 8;
				if ( cv.b > 255 )
					cv.b = 255;
				pusdest[u] = PutRGB( &cv );
			}
		}
		pusdest += vid.rowbytes >> 1;
		source += pic->width;
	}
}

void Draw_FillRGBA( int x, int y, int width, int height, int r, int g, int b, int a )
{
	int v, u;
	unsigned short s, *pusdest;
	int packedColor;
	wrect_t rcSrc, rcDest;

	g_engdstAddrs.pfnFillRGBA( &x, &y, &width, &height, &r, &g, &b, &a );

	rcSrc.left = x;
	rcSrc.right = x + width;
	rcSrc.top = y;
	rcSrc.bottom = y + height;
	rcDest.left = rcDest.top = 0;
	rcDest.right = vid.width;
	rcDest.bottom = vid.height;
	if ( !IntersectWRect( &rcSrc, &rcDest, &rcDest ) )
		return;
	if ( giScissorTest && !IntersectWRect( &rcDest, &scissor_rect, &rcDest ) )
		return;

	pusdest = (unsigned short *)vid.buffer + rcDest.top * (vid.rowbytes >> 1) + rcDest.left;
	width = rcDest.right - rcDest.left;
	height = rcDest.bottom - rcDest.top;

	a = (a * 192) & 0xFF00;
	packedColor = red_64klut[r + a] | green_64klut[g + a] | blue_64klut[b + a];
	if ( is15bit )
	{
		for ( v = 0; v < height; v++, pusdest += vid.rowbytes >> 1 )
		{
			for ( u = 0; u < width; u++ )
			{
				s = pusdest[u];
				r = (s & 0x7C00) + (packedColor & 0x7C00);
				if ( r > 0x7C00 )
					r = 0x7C00;
				g = (s & 0x03E0) + (packedColor & 0x03E0);
				if ( g > 0x03E0 )
					g = 0x03E0;
				b = (s & 0x001F) + (packedColor & 0x001F);
				if ( b > 0x001F )
					b = 0x001F;
				pusdest[u] = r | g | b;
			}
		}
	}
	else
	{
		for ( v = 0; v < height; v++, pusdest += vid.rowbytes >> 1 )
		{
			for ( u = 0; u < width; u++ )
			{
				s = pusdest[u];
				r = (s & 0xF800) + (packedColor & 0xF800);
				if ( r > 0xF800 )
					r = 0xF800;
				g = (s & 0x07E0) + (packedColor & 0x07E0);
				if ( g > 0x07E0 )
					g = 0x07E0;
				b = (s & 0x001F) + (packedColor & 0x001F);
				if ( b > 0x001F )
					b = 0x001F;
				pusdest[u] = r | g | b;
			}
		}
	}
}

void Draw_FillRGBABlend( int x, int y, int width, int height, int r, int g, int b, int a )
{
	int v, u;
	unsigned short s, *pusdest;
	int packedColor;
	wrect_t rcSrc, rcDest;
	int alpha = a, oneMinusAlpha = 255 - a;

	rcSrc.left = x;
	rcSrc.right = x + width;
	rcSrc.top = y;
	rcSrc.bottom = y + height;
	rcDest.left = rcDest.top = 0;
	rcDest.right = vid.width;
	rcDest.bottom = vid.height;
	if ( !IntersectWRect( &rcSrc, &rcDest, &rcDest ) )
		return;
	if ( giScissorTest && !IntersectWRect( &rcDest, &scissor_rect, &rcDest ) )
		return;
	if ( !alpha )
		return;

	pusdest = (unsigned short *)vid.buffer + rcDest.top * (vid.rowbytes >> 1) + rcDest.left;
	width = rcDest.right - rcDest.left;
	height = rcDest.bottom - rcDest.top;

	a = (a * 192) & 0xFF00;
	packedColor = red_64klut[r + a] | green_64klut[g + a] | blue_64klut[b + a];
	if ( is15bit )
	{
		for ( v = 0; v < height; v++, pusdest += vid.rowbytes >> 1 )
		{
			for ( u = 0; u < width; u++ )
			{
				s = pusdest[u];
				r = (((s & 0x7C00) * oneMinusAlpha) >> 8) & 0x7C00;
				g = (((s & 0x03E0) * oneMinusAlpha) >> 8) & 0x03E0;
				b = (((s & 0x001F) * oneMinusAlpha) >> 8) & 0x001F;
				pusdest[u] = packedColor + (r | g | b);
			}
		}
	}
	else
	{
		for ( v = 0; v < height; v++, pusdest += vid.rowbytes >> 1 )
		{
			for ( u = 0; u < width; u++ )
			{
				s = pusdest[u];
				r = (((s & 0xF800) * oneMinusAlpha) >> 8) & 0xF800;
				g = (((s & 0x07E0) * oneMinusAlpha) >> 8) & 0x07E0;
				b = (((s & 0x001F) * oneMinusAlpha) >> 8) & 0x001F;
				pusdest[u] = packedColor + (r | g | b);
			}
		}
	}
}

void Draw_FillRGB( int x, int y, int width, int height, int r, int g, int b )
{
	int v, u;
	unsigned short *pusdest;
	colorVec cv;
	wrect_t rcSrc, rcDest;

	rcSrc.left = x;
	rcSrc.right = x + width;
	rcSrc.top = y;
	rcSrc.bottom = y + height;
	rcDest.left = rcDest.top = 0;
	rcDest.right = vid.width;
	rcDest.bottom = vid.height;
	if ( !IntersectWRect( &rcSrc, &rcDest, &rcDest ) )
		return;
	if ( giScissorTest && !IntersectWRect( &rcDest, &scissor_rect, &rcDest ) )
		return;

	pusdest = (unsigned short *)vid.buffer + rcDest.top * (vid.rowbytes >> 1) + rcDest.left;
	width = rcDest.right - rcDest.left;
	height = rcDest.bottom - rcDest.top;

	cv.r = r;
	cv.g = g;
	cv.b = b;
	if ( is15bit )
	{
		for ( v = 0; v < height; v++ )
		{
			for ( u = 0; u < width; u++ )
			{
				pusdest[u] = PutRGB( &cv );
			}
			pusdest += vid.rowbytes >> 1;
		}
	}
	else
	{
		for ( v = 0; v < height; v++ )
		{
			for ( u = 0; u < width; u++ )
			{
				pusdest[u] = PutRGB( &cv );
			}
			pusdest += vid.rowbytes >> 1;
		}
	}
}

void Draw_LineRGB( int x1, int y1, int x2, int y2, int r, int g, int b )
{
	unsigned short *pusdest;
	colorVec cv;
	wrect_t rcSrc, rcDest;
	int dx, dy;
	int xinc, yinc;

	dx = abs( x2 - x1 );
	dy = abs( y2 - y1 );
	xinc = x2 >= x1 ? 1 : -1;
	if ( y2 < y1 )
		yinc = -(vid.rowbytes >> 1);
	else
		yinc = vid.rowbytes >> 1;

	rcSrc.left = x1 < x2 ? x1 : x2;
	rcSrc.right = (x1 > x2 ? x1 : x2) + 1;
	rcSrc.top = y1 < y2 ? y1 : y2;
	rcSrc.bottom = (y1 > y2 ? y1 : y2) + 1;

	rcDest.left = rcDest.top = 0;
	rcDest.right = vid.width;
	rcDest.bottom = vid.height;
	if ( !IntersectWRect( &rcSrc, &rcDest, &rcDest ) )
		return;
	if ( giScissorTest && !IntersectWRect( &rcDest, &scissor_rect, &rcDest ) )
		return;

	// The original only rejects lines outside the rectangle. Callers supply in-bounds endpoints.
	pusdest = (unsigned short *)vid.buffer + (vid.rowbytes >> 1) * y1 + x1;
	cv.r = r;
	cv.g = g;
	cv.b = b;
	if ( dx >= dy )
	{
		int dPr = dy << 1;
		int dPru = dPr - (dx << 1);
		int P = dPr - dx;
		for ( ; dx >= 0; dx-- )
		{
			*pusdest = PutRGB( &cv );
			if ( P > 0 )
			{
				pusdest += xinc + yinc;
				P += dPru;
			}
			else
			{
				pusdest += xinc;
				P += dPr;
			}
		}
	}
	else
	{
		int dPr = dx << 1;
		int dPru = dPr - (dy << 1);
		int P = dPr - dy;
		for ( ; dy >= 0; dy-- )
		{
			*pusdest = PutRGB( &cv );
			if ( P > 0 )
			{
				pusdest += xinc + yinc;
				P += dPru;
			}
			else
			{
				pusdest += yinc;
				P += dPr;
			}
		}
	}
}

void Draw_TransPic( int x, int y, qpic_t *pic )
{
	byte *source, tbyte;
	byte *palette;
	unsigned short *pusdest;
	int v, u;

	if ( x < 0 || x + pic->width > vid.width || y < 0 || y + pic->height > vid.height )
		Sys_Error( "Draw_TransPic: bad coordinates" );

	source = pic->data;
	pusdest = (unsigned short *)vid.buffer + (vid.rowbytes >> 1) * y + x;
	palette = source + pic->width * pic->height + 2;
	for ( v = 0; v < pic->height; v++ )
	{
		for ( u = 0; u < pic->width; u++ )
		{
			tbyte = source[u];
			if ( tbyte != 255 )
				pusdest[u] = PackedRGB( palette, tbyte );
		}
		source += pic->width;
		pusdest += vid.rowbytes >> 1;
	}
}

void EnableScissorTest( int x, int y, int width, int height )
{
	scissor_rect.left = scissor_x = x > (int)vid.width ? (int)vid.width : x < 0 ? 0 : x;
	scissor_rect.top = scissor_y = y > (int)vid.height ? (int)vid.height : y < 0 ? 0 : y;
	scissor_rect.right = scissor_x2 = x + width > (int)vid.width ? (int)vid.width : x + width < 0 ? 0 : x + width;
	scissor_rect.bottom = scissor_y2 = y + height > (int)vid.height ? (int)vid.height : y + height < 0 ? 0 : y + height;
	giScissorTest = true;
}

void DisableScissorTest( void )
{
	giScissorTest = false;
	scissor_x = scissor_y = scissor_x2 = scissor_y2 = 0;
	scissor_rect.left = scissor_rect.right = scissor_rect.top = scissor_rect.bottom = 0;
}

int ValidateWRect( const wrect_t *prc )
{
	if ( !prc )
		return 0;
	if ( prc->left >= prc->right )
		return 0;
	if ( prc->top >= prc->bottom )
		return 0;
	return 1;
}

int IntersectWRect( const wrect_t *prc1, const wrect_t *prc2, wrect_t *prc )
{
	wrect_t rc;
	if ( !prc )
		prc = &rc;

	prc->left = prc1->left > prc2->left ? prc1->left : prc2->left;
	prc->right = prc1->right < prc2->right ? prc1->right : prc2->right;
	if ( prc->left < prc->right )
	{
		prc->top = prc1->top > prc2->top ? prc1->top : prc2->top;
		prc->bottom = prc1->bottom < prc2->bottom ? prc1->bottom : prc2->bottom;
		if ( prc->top < prc->bottom )
			return 1;
	}
	return 0;
}

int AdjustSubRect( mspriteframe_t *pFrame, int *pw, int *ph, const wrect_t *prcSubRect )
{
	wrect_t rc;
	int iOffset;
	if ( !ValidateWRect( prcSubRect ) )
		return 0;
	rc.left = rc.top = 0;
	rc.right = *pw;
	rc.bottom = *ph;
	if ( !IntersectWRect( prcSubRect, &rc, &rc ) )
		return 0;
	iOffset = rc.top * pFrame->width + rc.left;
	*pw = rc.right - rc.left;
	*ph = rc.bottom - rc.top;
	return iOffset;
}

int SpriteFrameClip( mspriteframe_t *pFrame, int *x, int *y, int *w, int *h, const wrect_t *prcSubRect )
{
	int offset = 0;
	if ( !pFrame )
		return 0;
	*w = pFrame->width;
	*h = pFrame->height;

	if ( prcSubRect )
		offset = AdjustSubRect( pFrame, w, h, prcSubRect );
	else if ( giScissorTest )
	{
		if ( *x < scissor_x )
		{
			*w -= scissor_x - *x < *w ? scissor_x - *x : *w;
			offset += scissor_x - *x;
			*x = scissor_x;
		}
		if ( *y < scissor_y )
		{
			*h -= scissor_y - *y < *h ? scissor_y - *y : *h;
			offset += (scissor_y - *y) * pFrame->width;
			*y = scissor_y;
		}
		if ( *y + *h > scissor_y2 )
			*h = scissor_y2 - *y > 0 ? scissor_y2 - *y : 0;
		if ( *x + *w > scissor_x2 )
			*w = scissor_x2 - *x > 0 ? scissor_x2 - *x : 0;
	}

	if ( *x < 0 )
	{
		*w += *x;
		offset = -*x;
		*x = 0;
	}
	if ( *y < 0 )
	{
		*h += *y;
		offset -= *y * pFrame->width;
		*y = 0;
	}
	if ( *y + *h > (int)vid.height )
		*h = vid.height - *y;
	if ( *x + *w > (int)vid.width )
		*w = vid.width - *x;
	if ( *h < 0 )
		*h = 0;
	return offset;
}

void Draw_SpriteFrame( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect )
{
	byte *pSource;
	word *pScreen;
	int i, width, height, delta;

	pSource = pFrame->pixels + SpriteFrameClip( pFrame, &x, &y, &width, &height, prcSubRect );
	pScreen = (word *)vid.buffer + (vid.rowbytes >> 1) * y + x;
	delta = vid.rowbytes >> 1;

	while ( height-- )
	{
		for ( i = 0; i < width; i++ )
		{
			pScreen[i] = pPalette[pSource[i]];
		}
		pScreen += delta;
		pSource += pFrame->width;
	}
}

void Draw_SpriteFrameHoles( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect )
{
	byte *pSource;
	word *pScreen;
	int i, width, height, delta;

	pSource = pFrame->pixels + SpriteFrameClip( pFrame, &x, &y, &width, &height, prcSubRect );
	pScreen = (word *)vid.buffer + (vid.rowbytes >> 1) * y + x;
	delta = vid.rowbytes >> 1;

	while ( height-- )
	{
		for ( i = 0; i < width; i++ )
		{
			if ( pSource[i] != 255 )
				pScreen[i] = pPalette[pSource[i]];
		}
		pScreen += delta;
		pSource += pFrame->width;
	}
}

static void Draw_SpriteFrameAdd15( byte *pSource, word *pPalette, word *pScreen, int width, int height, int delta, int sourceWidth )
{
	int i;
	unsigned int newcolor, oldcolor;

	while ( height-- )
	{
		for ( i = 0; i < width; i++ )
		{
			newcolor = pPalette[pSource[i]];
			if ( newcolor )
			{
				unsigned int carrybits;
				const unsigned int lowbits = 0x80200400;
				const unsigned int redblue = 0x7c1f;
				const unsigned int green = 0x03e0;

				oldcolor = pScreen[i];
				oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
				newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

				oldcolor += newcolor;
				carrybits = oldcolor & lowbits;

				if ( carrybits )
				{
					oldcolor |= lowbits - (carrybits >> 5);
				}
				pScreen[i] = ((oldcolor >> 16) & redblue) | (oldcolor & green);
			}
		}
		pScreen += delta;
		pSource += sourceWidth;
	}
}

static void Draw_SpriteFrameAdd16( byte *pSource, word *pPalette, word *pScreen, int width, int height, int delta, int sourceWidth )
{
	int i;
	unsigned int newcolor, oldcolor;

	while ( height-- )
	{
		for ( i = 0; i < width; i++ )
		{
			newcolor = pPalette[pSource[i]];
			if ( newcolor )
			{
				unsigned int prevcolor;
				unsigned int carrybits;
				const unsigned int lowbits = 0x00200800;
				const unsigned int redblue = 0xf81f;
				const unsigned int green = 0x07e0;

				oldcolor = pScreen[i];
				oldcolor = ((oldcolor & redblue) << 16) | (oldcolor & green);
				newcolor = ((newcolor & redblue) << 16) | (newcolor & green);

				prevcolor = oldcolor;
				oldcolor += newcolor;
				carrybits = oldcolor & lowbits;
				if ( oldcolor < prevcolor )
					carrybits |= 1;

				if ( carrybits )
				{
					carrybits = __rord( carrybits, 1 );
					oldcolor |= ((carrybits | (lowbits >> 1)) - (carrybits >> 5)) << 1;
				}
				pScreen[i] = ((oldcolor >> 16) & redblue) | (oldcolor & green);
			}
		}
		pScreen += delta;
		pSource += sourceWidth;
	}
}

void Draw_SpriteFrameAdditive( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect )
{
	byte *pSource;
	word *pScreen;
	int width, height, delta;

	pSource = pFrame->pixels + SpriteFrameClip( pFrame, &x, &y, &width, &height, prcSubRect );
	pScreen = (word *)vid.buffer + (vid.rowbytes >> 1) * y + x;
	delta = vid.rowbytes >> 1;
	if ( is15bit )
		Draw_SpriteFrameAdd15( pSource, pPalette, pScreen, width, height, delta, pFrame->width );
	else
		Draw_SpriteFrameAdd16( pSource, pPalette, pScreen, width, height, delta, pFrame->width );
}

void Draw_SpriteFrameGeneric( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect, int src, int dest, int swidth, int sheight )
{
	byte *pSource;
	word *pScreen;
	int width, height, delta;
	int numRows = (int)ceilf( (float)sheight / pFrame->height );
	int numCols = (int)ceilf( (float)swidth / pFrame->width );
	int row, col;
	int sx, sy;
	int clipHeight = sheight % pFrame->height;
	int clipWidth = swidth % pFrame->width;
	wrect_t subRect;

	subRect.left = subRect.top = 0;
	sy = y;
	for ( row = 0; row < numRows; row++ )
	{
		sx = x;
		for ( col = 0; col < numCols; col++ )
		{
			subRect.right = col == numCols - 1 ? clipWidth : pFrame->width;
			subRect.bottom = row == numRows - 1 ? clipHeight : pFrame->height;

			pSource = pFrame->pixels + SpriteFrameClip( pFrame, &x, &y, &width, &height, &subRect );
			pScreen = (word *)vid.buffer + (vid.rowbytes >> 1) * sy + sx;
			delta = vid.rowbytes >> 1;
			if ( is15bit )
				Draw_SpriteFrameAdd15( pSource, pPalette, pScreen, width, height, delta, pFrame->width );
			else
				Draw_SpriteFrameAdd16( pSource, pPalette, pScreen, width, height, delta, pFrame->width );

			sx += pFrame->width;
		}
		sy += pFrame->height;
	}
}

void Draw_ScaledRGBAImage( int x, int y, int wide, int tall, int srcx, int srcy, int srcw, int srch, int texw, int texh, unsigned char *rgba )
{
	byte *source;
	unsigned short *pusdest;
	int u, v;
	int offset = 0;
	int texwby4;
	float scalex, scaley;
	float invscalex, invscaley;
	int scalexmult256;
	int uOffset = 0;
	int vOffset = 0;

	if ( !rgba )
		return;
	if ( x > (int)vid.width || y > (int)vid.height || !wide || !tall )
		return;
	if ( x + wide > (int)vid.width )
		wide = vid.width - x;
	else if ( x < 0 )
	{
		if ( x + wide < 0 )
			return;
		uOffset = -x;
	}
	if ( y + tall > (int)vid.height )
		tall = vid.height - y;
	else if ( y < 0 )
	{
		if ( y + tall < 0 )
			return;
		vOffset = -y;
	}

	scalex = (float)srcw / wide;
	scaley = (float)srch / tall;
	invscalex = 1.0 / scalex;
	invscaley = 1.0 / scaley;
	scalexmult256 = (int)(scalex * 256.0);

	source = rgba + srcx * 4 + srcy * texw * 4 + offset;
	pusdest = (unsigned short *)vid.buffer + (x + uOffset) + (y + vOffset) * (vid.rowbytes >> 1);

	uOffset = (int)(uOffset * invscalex);
	vOffset = (int)(vOffset * invscaley);
	texwby4 = texw * 4;
	for ( v = vOffset; v < tall; v++ )
	{
		int *src = (int *)(source + (int)(v * scaley) * texwby4);
		int xaccum = uOffset * scalexmult256;
		for ( u = uOffset; u < wide; u++ )
		{
			int *xsrc = src + (xaccum >> 8);
			if ( *xsrc && ((byte *)xsrc)[3] )
				pusdest[u-uOffset] = RGBToPacked( (byte *)xsrc );
			xaccum += scalexmult256;
		}
		pusdest += vid.rowbytes >> 1;
	}
}

void Draw_RGBAImage( int x, int y, int srcx, int srcy, int srcw, int srch, int texw, int texh,
	unsigned char *rgba, int istext, unsigned char textr, unsigned char textg,
	unsigned char textb, unsigned char globalAlphaScale )
{
	byte *source;
	unsigned short *pusdest;
	int v, u;
	short packed;
	int offset = 0;

	if ( !rgba || !globalAlphaScale || x < 0 || x + srcw > (int)vid.width ||
		y < 0 || y + srch > (int)vid.height )
		return;

	if ( giScissorTest )
	{
		if ( x < scissor_x )
		{
			srcw -= scissor_x - x < srcw ? scissor_x - x : srcw;
			offset += (scissor_x - x) * 4;
			x = scissor_x;
		}
		if ( y < scissor_y )
		{
			srch -= scissor_y - y < srch ? scissor_y - y : srch;
			offset += (scissor_y - y) * texw * 4;
			y = scissor_y;
		}
		if ( y + srch > scissor_y2 )
			srch = scissor_y2 - y > 0 ? scissor_y2 - y : 0;
		if ( x + srcw > scissor_x2 )
			srcw = scissor_x2 - x > 0 ? scissor_x2 - x : 0;
	}
	if ( !srcw || !srch )
		return;

	source = rgba + srcx * 4 + texw * srcy * 4 + offset;
	pusdest = (unsigned short *)vid.buffer + (vid.rowbytes >> 1) * y + x;
	{
		int texwby4 = texw * 4;
		int alpha, oneMinusAlpha;
		int oneMinusGlobalAlphaScale = 256 - globalAlphaScale;
		for ( v = 0; v < srch; v++ )
		{
			byte *src = source;
			for ( u = 0; u < srcw; u++, src += 4 )
			{
				if ( *(int *)src )
				{
					unsigned int s;
					int r, g, b, out_r, out_g, out_b;

					alpha = (src[3] * globalAlphaScale) >> 8;
					oneMinusAlpha = 256 - alpha;

					s = pusdest[u];
					r = ((s >> 11) & 31) * oneMinusAlpha;
					g = ((s >> 5) & 63) * oneMinusAlpha;
					b = (s & 31) * oneMinusAlpha;
					if ( istext )
					{
						out_r = (r + (textr >> 3) * alpha) >> 8;
						out_g = (g + (textg >> 2) * alpha) >> 8;
						out_b = (b + (textb >> 3) * alpha) >> 8;
					}
					else
					{
						out_r = (r + (src[0] >> 3) * alpha) >> 8;
						out_g = (g + (src[1] >> 2) * alpha) >> 8;
						out_b = (b + (src[2] >> 3) * alpha) >> 8;
					}
					packed = (out_r << 11) | (out_g << 5) | out_b;
					pusdest[u] = packed;
				}
			}
			pusdest += vid.rowbytes >> 1;
			source += texwby4;
		}
	}
}

void Draw_RGBAImageAdd15( int x, int y, int srcx, int srcy, int srcw, int srch, int texw, int texh,
	unsigned char *rgba, int istext, unsigned char textr, unsigned char textg,
	unsigned char textb, unsigned char globalAlphaScale )
{
	byte *pSource;
	word *pScreen;
	int delta;
	int i;
	unsigned int newcolor, oldcolor;
	byte *sourceLine;

	// Inferred repeated bottom check. Scout emits a single bounds comparison.
	if ( !rgba || !globalAlphaScale || x < 0 || x + srcw > (int)vid.width ||
		y < 0 || y + srch > (int)vid.height ||
		__builtin_expect( y + srch > (int)vid.height, 0 ) )
		return;

	sourceLine = rgba + srcx * 4 + srcy * texw * 4;
	pScreen = (word *)vid.buffer + x + y * (vid.rowbytes >> 1);
	delta = vid.rowbytes >> 1;
	while ( srch-- )
	{
		pSource = sourceLine;
		for ( i = 0; i < srcw; i++, pSource += 4 )
		{
			int a = pSource[3];
			if ( a )
			{
				a = (a * 192) & 0xFF00;
				newcolor = red_64klut[a + ((textr * pSource[0]) >> 8)] |
					green_64klut[a + ((textg * pSource[1]) >> 8)] |
					blue_64klut[a + ((textb * pSource[2]) >> 8)];
				if ( newcolor )
				{
					int r, g, b;
					oldcolor = pScreen[i];
					r = ((int)oldcolor & 0x7C00) + ((int)newcolor & 0x7C00);
					if ( r > 0x7C00 )
						r = 0x7C00;
					g = ((int)oldcolor & 0x03E0) + ((int)newcolor & 0x03E0);
					if ( g > 0x03E0 )
						g = 0x03E0;
					b = ((int)oldcolor & 0x001F) + ((int)newcolor & 0x001F);
					if ( b > 0x001F )
						b = 0x001F;
					pScreen[i] = r | g | b;
				}
			}
		}
		pScreen += delta;
		sourceLine += texw * 4;
	}
}

void Draw_RGBAImageAdd16( int x, int y, int srcx, int srcy, int srcw, int srch, int texw, int texh,
	unsigned char *rgba, int istext, unsigned char textr, unsigned char textg,
	unsigned char textb, unsigned char globalAlphaScale )
{
	byte *pSource;
	word *pScreen;
	int delta;
	int rowX;
	unsigned int newcolor, oldcolor;
	byte *sourceLine;
	int uOffset = 0;
	int maxW = srcw;
	int vOffset = 0;
	int maxH = srch;

	if ( x > (int)vid.width || y > (int)vid.height || !texw || !texh )
		return;
	if ( x < 0 )
	{
		if ( x + srcw < 0 )
			return;
		uOffset = -x;
	}
	if ( y < 0 )
	{
		if ( y + srch < 0 )
			return;
		vOffset = -y;
	}

	if ( x + srcw > (int)vid.width )
		maxW = vid.width - x;
	if ( y + srch > (int)vid.height )
		maxH = vid.height - y;
	if ( !rgba )
		return;
	if ( !globalAlphaScale )
		return;

	sourceLine = rgba + (srcx + uOffset) * 4 + (srcy + vOffset) * texw * 4;
	pScreen = (word *)vid.buffer + (x + uOffset) + (y + vOffset) * (vid.rowbytes >> 1);
	delta = vid.rowbytes >> 1;
	// The original tests the decremented height and omits the final row.
	while ( maxH-- && maxH > vOffset )
	{
		pSource = sourceLine;
		for ( rowX = uOffset; rowX < maxW; rowX++, pSource += 4 )
		{
			int a = pSource[3];
			if ( a )
			{
				a = (a * 192) & 0xFF00;
				newcolor = red_64klut[a + ((textr * pSource[0]) >> 8)] |
					green_64klut[a + ((textg * pSource[1]) >> 8)] |
					blue_64klut[a + ((textb * pSource[2]) >> 8)];
				if ( newcolor )
				{
					int r, g, b;
					oldcolor = pScreen[rowX-uOffset];
					r = ((int)oldcolor & 0xF800) + ((int)newcolor & 0xF800);
					if ( r > 0xF800 )
						r = 0xF800;
					g = ((int)oldcolor & 0x07E0) + ((int)newcolor & 0x07E0);
					if ( g > 0x07E0 )
						g = 0x07E0;
					b = ((int)oldcolor & 0x001F) + ((int)newcolor & 0x001F);
					if ( b > 0x001F )
						b = 0x001F;
					pScreen[rowX-uOffset] = r | g | b;
				}
			}
		}
		pScreen += delta;
		sourceLine += texw * 4;
	}
}

void Draw_RGBAImageAdditive( int x, int y, int srcx, int srcy, int srcw, int srch, int texw, int texh,
	unsigned char *rgba, int istext, unsigned char textr, unsigned char textg,
	unsigned char textb, unsigned char globalAlphaScale )
{
	if ( is15bit )
		Draw_RGBAImageAdd15( x, y, srcx, srcy, srcw, srch, texw, texh, rgba, istext, textr, textg, textb, globalAlphaScale );
	else
		Draw_RGBAImageAdd16( x, y, srcx, srcy, srcw, srch, texw, texh, rgba, istext, textr, textg, textb, globalAlphaScale );
}

qpic_t *Draw_SetupConback( int screenwidth )
{
	qpic_t *pConBack;
	const char *picname;
	static char szTryFile[260];
	int width;

	if ( !firsttime )
		return Draw_CachePic( szTryFile );
	{
		firsttime = 0;
		picname = console.value ? "conback" : "loading";
		width = screenwidth;
		if ( width < 640 )
			snprintf( szTryFile, sizeof( szTryFile ), "gfx/%s400.lmp", picname );
		else
			snprintf( szTryFile, sizeof( szTryFile ), "gfx/%s640.lmp", picname );

		pConBack = Draw_CachePic( szTryFile );
		if ( !pConBack )
		{
			snprintf( szTryFile, sizeof( szTryFile ), "gfx/%s.lmp", picname );
			pConBack = Draw_CachePic( szTryFile );
			if ( !pConBack )
				Sys_Error( "Draw_SetupConback: Couldn't load conback.lmp" );
		}
	}

	return pConBack;
}

void Draw_ConsoleBackground( int lines )
{
	int x, y, v;
	byte *src, *palette;
	unsigned short *pusdest;
	int f, fstep;
	qpic_t *pConBack;
	char ver[100];
	short colors[256];

	pConBack = Draw_SetupConback( vid.width );
	pusdest = (unsigned short *)vid.conbuffer;
	palette = pConBack->data + pConBack->width * pConBack->height + 2;
	for ( x = 0; x < 256; x++ )
		colors[x] = PackedRGB( palette, x );

	for ( y = 0; y < lines; y++, pusdest += vid.conrowbytes >> 1 )
	{
		v = (vid.conheight - lines + y) * pConBack->height / vid.conheight;
		src = pConBack->data + v * pConBack->width;
		f = 0;
		fstep = (pConBack->width << 16) / vid.conwidth;
		for ( x = 0; x < (int)vid.conwidth; x += 4 )
		{
			pusdest[x] = colors[src[f >> 16]];
			f += fstep;
			pusdest[x+1] = colors[src[f >> 16]];
			f += fstep;
			pusdest[x+2] = colors[src[f >> 16]];
			f += fstep;
			pusdest[x+3] = colors[src[f >> 16]];
			f += fstep;
		}
	
	}

	snprintf( ver, sizeof( ver ), "Half-Life %i/%s (sw build %d)", 48, gpszVersionString, build_number() );
	x = vid.conwidth - Draw_StringLen( ver, VGUI2_GetConsoleFont() );
	if ( console.value && !(giSubState & 4) )
		Draw_String( x, 0, ver );
}

void R_DrawRect16( vrect_t *prect, int rowbytes, byte *psrc, byte *palette, int transparent )
{
	byte t;
	int i, j, srcdelta, destdelta;
	unsigned short *pdest;
	pdest = (unsigned short *)vid.buffer + prect->x + (vid.rowbytes >> 1) * prect->y;

	srcdelta = rowbytes - prect->width;
	destdelta = (vid.rowbytes >> 1) - prect->width;
	if ( transparent )
	{
		for ( i = 0; i < prect->height; i++ )
		{
			for ( j = 0; j < prect->width; j++ )
			{
				t = *psrc;
				if ( t != 255 )
					*pdest = PackedRGB( palette, t );
				psrc++;
				pdest++;
			}
			psrc += srcdelta;
			pdest += destdelta;
		}
	}
	else
	{
		for ( i = 0; i < prect->height; i++ )
		{
			for ( j = 0; j < prect->width; j++ )
			{
				*pdest = PackedRGB( palette, *psrc );
				psrc++;
				pdest++;
			}
			psrc += srcdelta;
			pdest += destdelta;
		}
	}
}

void Draw_TileClear( int x, int y, int w, int h )
{
}

void Draw_Fill( int x, int y, int w, int h, int c )
{
	unsigned short *pusdest;
	unsigned short uc;
	int u, v;

	pusdest = (unsigned short *)vid.buffer + x + (vid.rowbytes >> 1) * y;
	uc = c;
	for ( v = 0; v < h; v++, pusdest += vid.rowbytes >> 1 )
	{
		for ( u = 0; u < w; u++ )
			pusdest[u] = uc;
	}
}

void Draw_FadeScreen( void )
{
	int x, y, w;

	S_ExtraUpdate();
	w = vid.width;
	for ( y = 0; y < (int)vid.height; y++ )
	{
		unsigned short *sbuf = (unsigned short *)(vid.buffer + y * vid.rowbytes);
		for ( x = 0; x < w; x++ )
		{
			unsigned short color = sbuf[x];
			if ( is15bit )
				sbuf[x] = (color & 0xEADE) >> 1;
			else
				sbuf[x] = (color & 0xF7DE) >> 1;
		}
	}
	S_ExtraUpdate();
}

void Draw_BeginDisc( void )
{
}

void Draw_EndDisc( void )
{
}
#endif
