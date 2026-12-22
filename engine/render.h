#ifndef HL_ENGINE_RENDER_H
#define HL_ENGINE_RENDER_H

#include "engine_common.h"
#include "basetypes.h"
#include "model.h"

typedef struct
{
	vrect_t vrect;
	vrect_t aliasvrect;
	int vrectright;
	int vrectbottom;
	int aliasvrectright;
	int aliasvrectbottom;
	float vrectrightedge;
	float fvrectx;
	float fvrecty;
	float fvrectx_adj;
	float fvrecty_adj;
	int vrect_x_adj_shift20;
	int vrectright_adj_shift20;
	float fvrectright_adj;
	float fvrectbottom_adj;
	float fvrectright;
	float fvrectbottom;
	float horizontalFieldOfView;
	float xOrigin;
	float yOrigin;
	vec3_t vieworg;
	vec3_t viewangles;
	color24 ambientlight;
	qboolean onlyClientDraws;
} refdef_t;

#ifdef __cplusplus
extern "C" {
#endif

#ifdef HW_ENGINE
extern refdef_t r_refdef;
#endif
#ifdef SW_ENGINE
extern int r_blend;
#endif

extern int r_dointerp;
extern vec3_t r_origin;
extern vec3_t vpn;
extern vec3_t vright;
extern vec3_t vup;
extern struct texture_s *r_notexture_mip;
void R_Init( void );
void R_InitTextures( void );
void R_InitSky( void );
#ifdef SW_ENGINE
void R_RenderView( void );
void R_ViewChanged( vrect_t *pvrect, int lineadj, float aspect );
void R_SetVrect( vrect_t *pvrectin, vrect_t *pvrect, int lineadj );
extern qboolean r_cache_thrash;
extern int (*D_SurfaceCacheForRes)( int, int );
void D_InitCaches( void );
#endif

void D_FlushCaches( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_RENDER_H
