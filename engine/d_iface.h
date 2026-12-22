#ifndef HL_ENGINE_D_IFACE_H
#define HL_ENGINE_D_IFACE_H

#include "model.h"
#ifdef SW_ENGINE
#include "vmodes.h"
#include "basetypes.h"
typedef struct particle_s particle_t;

typedef struct
{
	float u;
	float v;
	float s;
	float t;
	float zi;
} emitpoint_t;

typedef struct polyvert_s
{
	float u;
	float v;
	float zi;
	float s;
	float t;
} polyvert_t;

typedef struct polydesc_s
{
	int numverts;
	float nearzi;
	msurface_t *pcurrentface;
	polyvert_t *pverts;
} polydesc_t;

#endif

typedef struct finalvert_s finalvert_t;
struct finalvert_s
{
	int v[6];
	int flags;
	float reserved;
};

typedef struct
{
	void *pskin;
	maliasskindesc_t *pskindesc;
	int skinwidth;
	int skinheight;
	mtriangle_t *ptriangles;
	finalvert_t *pfinalverts;
	int numtriangles;
	int drawtype;
	int seamfixupX16;
} affinetridesc_t;

#ifdef SW_ENGINE
typedef struct
{
	int nump;
	emitpoint_t *pverts;
	mspriteframe_t *pspriteframe;
	vec3_t vup;
	vec3_t vright;
	vec3_t vpn;
	float nearzi;
	float scale;
} spritedesc_t;

typedef struct
{
	int u;
	int v;
	float zi;
	int color;
} zpointdesc_t;

typedef struct
{
	pixel_t *surfdat;
	int rowbytes;
	msurface_t *surf;
	fixed8_t lightadj[4];
	texture_t *texture;
	int surfmip;
	int surfwidth;
	int surfheight;
} drawsurf_t;

#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef SW_ENGINE
#define WARP_WIDTH 640
extern cvar_t r_drawflat;
extern int d_spanpixcount;
extern int r_framecount;
extern qboolean r_drawpolys;
extern qboolean r_drawculledpolys;
extern qboolean r_worldpolysbacktofront;
extern qboolean r_recursiveaffinetriangles;

extern float r_aliasuvscale;
extern qboolean r_dowarp;
extern affinetridesc_t r_affinetridesc;
extern spritedesc_t r_spritedesc;

extern vec3_t r_ppn;
extern vec3_t r_pright;
extern vec3_t r_pup;

void D_PolysetDraw( void );
void D_DrawParticle( particle_t *pparticle );
void D_DrawPoly( void );
void D_DrawSprite( void );
void D_EndParticles( void );
void D_Init( void );
void D_ViewChanged( void );
void D_SetupFrame( void );
void D_StartParticles( void );
void D_TurnZOn( void );
void D_WarpScreen( void );
void D_FillRect( vrect_t *rect, unsigned char *color );
void D_UpdateRects( vrect_t *prect );

void D_PolysetUpdateTables( void );

extern drawsurf_t r_drawsurf;
void R_DrawSurface( void );

extern int c_surf;
extern vrect_t scr_vrect;
extern byte *r_warpbuffer;
#endif

extern int r_pixbytes;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_D_IFACE_H
