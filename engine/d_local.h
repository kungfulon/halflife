#ifndef HL_ENGINE_D_LOCAL_H
#define HL_ENGINE_D_LOCAL_H

#include "engine_common.h"

#ifdef SW_ENGINE
#include "r_shared.h"
typedef struct surfcache_s surfcache_t;
#endif

struct surfcache_s
{
	struct surfcache_s *next;
	struct surfcache_s **owner;
	int lightadj[4];
	int dlight;
	int size;
	unsigned int width;
	unsigned int height;
	float mipscale;
	struct texture_s *texture;
	byte data[4];
};

#ifndef HL_ENGINE_SURFCACHE_ONLY

typedef struct sspan_s sspan_t;
struct sspan_s
{
	int u;
	int v;
	int count;
};

typedef struct
{
	void *pdest;
	short *pz;
	int count;
	byte *ptex;
	int sfrac;
	int tfrac;
	int light;
	int zi;
} spanpackage_t;

#ifdef SW_ENGINE
typedef struct
{
	int isflattop;
	int numleftedges;
	int *pleftedgevert0;
	int *pleftedgevert1;
	int *pleftedgevert2;
	int numrightedges;
	int *prightedgevert0;
	int *prightedgevert1;
	int *prightedgevert2;
} edgetable;

#ifdef __cplusplus
extern "C" {
#endif
extern float scale_for_mip;
extern qboolean d_roverwrapped;
extern surfcache_t *sc_rover;
extern surfcache_t *d_initial_rover;

extern float d_sdivzstepu;
extern float d_tdivzstepu;
extern float d_zistepu;
extern float d_sdivzstepv;
extern float d_tdivzstepv;
extern float d_zistepv;
extern float d_sdivzorigin;
extern float d_tdivzorigin;
extern float d_ziorigin;
extern fixed16_t sadjust;
extern fixed16_t tadjust;
extern fixed16_t bbextents;
extern fixed16_t bbextentt;

void D_DrawZSpans( espan_t *pspan );
void D_DrawTiled8( espan_t *pspan );
void D_DrawTiled8Trans( espan_t *pspan );
void TilingSetup( int sMask, int tMask, int tShift );
void D_InitFade( void );

surfcache_t *D_CacheSurface( msurface_t *surface, int miplevel );

extern short *d_pzbuffer;
extern unsigned int d_zrowbytes;
extern unsigned int d_zwidth;
extern int d_scantable[1600];
extern int d_vrectbottom_particle;
extern int d_vrectright_particle;
extern int d_vrectx;
extern int d_vrecty;
extern int d_vox_max;
extern int d_vox_min;
extern int d_vrectbottom_vox;
extern int d_vrectright_vox;
extern int d_pix_max;
extern int d_pix_min;
extern int d_pix_shift;
extern int d_y_aspect_shift;
extern pixel_t *d_viewbuffer;
extern short *zspantable[1600];
extern int d_minmip;
extern float d_scalemip[3];
extern void (*d_drawspans)(espan_t *);
extern qboolean r_intentities;
extern int r_blend;
extern void (*polysetdraw)(spanpackage_t *);

extern void (*spritedraw)(sspan_t *);

void D_SpriteDrawSpans( sspan_t *pspan );
void D_SpriteDrawSpansTrans( sspan_t *pspan );
void D_SpriteDrawSpansAdd( sspan_t *pspan );
void D_SpriteDrawSpansGlow( sspan_t *pspan );
void D_SpriteDrawSpansAlpha( sspan_t *pspan );
void D_DrawSpans8( espan_t *pspan );
void D_PolysetDrawSpans8( spanpackage_t *pspanpackage );
void D_PolysetDrawSpansTrans( spanpackage_t *pspanpackage );
void D_PolysetDrawSpansTransAdd( spanpackage_t *pspanpackage );
void D_PolysetDrawHole( spanpackage_t *pspanpackage );
#ifdef __cplusplus
}
#endif
#endif

#endif // HL_ENGINE_SURFCACHE_ONLY

#endif // HL_ENGINE_D_LOCAL_H
