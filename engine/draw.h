#ifndef HL_ENGINE_DRAW_H
#define HL_ENGINE_DRAW_H

#include "model.h"
#include "vmodes.h"
#include "wad.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct cachewad_s cachewad_t;
typedef void (*PFNCACHE)(cachewad_t *, byte *);

#ifdef SW_ENGINE
typedef struct cachepic_s cachepic_t;
#define cacheentry_t cachepic_t
struct cachepic_s
{
	char name[64];
	cache_user_t cache;
};
#else
typedef struct
{
	char name[64];
	cache_user_t cache;
} cacheentry_t;
#endif

struct cachewad_s
{
	char *name;
	cacheentry_t *cache;
	int cacheCount;
	int cacheMax;
	struct lumpinfo_s *lumps;
	int lumpCount;
	int cacheExtra;
	PFNCACHE pfnCacheBuild;
	int numpaths;
	char **basedirs;
	int *lumppathindices;
#ifndef SW_ENGINE
	int tempWad;
#endif
};

qpic_t *Draw_CachePic( char *path );
int Draw_StringLen( const char *psz, unsigned int font );
int Draw_MessageFontInfo( short *pWidth, unsigned int font );
int Draw_MessageCharacterAdd( int x, int y, int num, int rr, int gg, int bb, unsigned int font );
void Draw_ResetTextColor( void );
void Draw_SetTextColor( float r, float g, float b );
void Draw_GetDefaultColor( void );
int Draw_Character( int x, int y, int num, unsigned int font );
int Draw_String( int x, int y, char *str );
void Draw_Pic( int x, int y, qpic_t *pic );
#ifdef SW_ENGINE
void Draw_Shutdown( void );
void Draw_TransPic( int x, int y, qpic_t *pic );
void Draw_TileClear( int x, int y, int w, int h );
qpic_t *Draw_PicFromWad( char *pszName );
#endif

void Draw_AlphaSubPic( int xDest, int yDest, int xSrc, int ySrc, int iWidth, int iHeight, qpic_t *pPic, colorVec *pc, int iAlpha );
void Draw_AlphaPic( int x, int y, qpic_t *pic, colorVec *pc, int iAlpha );
void Draw_AlphaAddPic( int x, int y, qpic_t *pic, colorVec *pc, int iAlpha );
void Draw_Pic2( int x, int y, int w, int h, qpic_t *pic );
void EnableScissorTest( int x, int y, int width, int height );
void DisableScissorTest( void );
void Draw_SpriteFrame( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect );
void Draw_SpriteFrameHoles( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect );
void Draw_SpriteFrameAdditive( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect );
void Draw_SpriteFrameGeneric( mspriteframe_t *pFrame, word *pPalette, int x, int y, const wrect_t *prcSubRect, int src, int dest, int width, int height );
void Draw_ConsoleBackground( int lines );
void Draw_FillRGBA( int x, int y, int w, int h, int r, int g, int b, int a );
void Draw_FillRGBABlend( int x, int y, int w, int h, int r, int g, int b, int a );
void Draw_Fill( int x, int y, int w, int h, int c );
void Draw_FadeScreen( void );
void Draw_BeginDisc( void );
void Draw_EndDisc( void );
void Draw_CacheWadHandler( cachewad_t *wad, PFNCACHE fn, int extraDataSize );
void Draw_MiptexTexture( cachewad_t *wad, byte *data );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_DRAW_H
