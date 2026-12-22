#ifndef HL_ENGINE_R_LOCAL_H
#define HL_ENGINE_R_LOCAL_H

#include "model.h"
#include "cvardef.h"
#include "studio.h"

#ifdef SW_ENGINE
#include "r_shared.h"
typedef struct cl_entity_s cl_entity_t;
typedef struct efrag_s efrag_t;
typedef struct dlight_s dlight_t;
typedef struct finalvert_s finalvert_t;

typedef struct bedge_s
{
	mvertex_t *v[2];
	struct bedge_s *pnext;
} bedge_t;

typedef struct clipplane_s
{
	vec3_t normal;
	float dist;
	struct clipplane_s *next;
	byte leftedge;
	byte rightedge;
	byte reserved[2];
} clipplane_t;

typedef struct btofpoly_s
{
	int clipflags;
	msurface_t *psurf;
} btofpoly_t;

#endif

typedef struct alight_s alight_t;
struct alight_s
{
	int ambientlight;
	int shadelight;
	vec3_t color;
	float *plightvec;
};

typedef struct
{
	float fv[3];
} auxvert_t;

#ifdef __cplusplus
extern "C" {
#endif

#ifdef SW_ENGINE
#define CACHE_SIZE 32
#define NUMSTACKEDGES 14400
#define NUMSTACKSURFACES 4000
#define BMODEL_FULLY_CLIPPED 16

#define ALIAS_LEFT_CLIP   0x01
#define ALIAS_TOP_CLIP    0x02
#define ALIAS_RIGHT_CLIP  0x04
#define ALIAS_BOTTOM_CLIP 0x08
#define ALIAS_Z_CLIP      0x10
#define ALIAS_ONSEAM      0x20
#define ALIAS_XY_CLIP_MASK 0x0f
#define ALIAS_CLIP_MASK   0x1f
#define ALIAS_Z_CLIP_PLANE 5

extern cvar_t r_draworder;
extern cvar_t r_speeds;
extern cvar_t r_luminance;
extern cvar_t r_graphheight;
extern cvar_t r_waterwarp;
extern cvar_t r_fullbright;
extern cvar_t r_decals;
extern cvar_t r_lightmap;
extern cvar_t r_lightstyle;
extern cvar_t r_drawentities;
extern cvar_t r_drawflat;
extern cvar_t r_ambient_r;
extern cvar_t r_ambient_g;
extern cvar_t r_ambient_b;
extern cvar_t r_numsurfs;
extern cvar_t r_numedges;
extern cvar_t r_traceglow;
extern qboolean filterMode;
extern float filterColorRed;
extern float filterColorGreen;
extern float filterColorBlue;
extern float filterBrightness;

extern clipplane_t view_clipplanes[4];

void R_RenderWorld( void );

extern mplane_t screenedge[4];
extern vec3_t r_origin;
extern vec3_t r_entorigin;

extern int r_visframecount;

extern qboolean insubmodel;
extern vec3_t r_worldmodelorg;
void R_DrawSprite( void );
void R_RenderFace( msurface_t *fa, int clipflags );
void R_RenderPoly( msurface_t *fa, int clipflags );
void R_RenderBmodelFace( bedge_t *pedges, msurface_t *psurf );
void R_TransformFrustum( void );

texture_t *R_TextureAnimation( texture_t *base );

void R_DrawSubmodelPolygons( model_t *pmodel, int clipflags );
void R_DrawSolidClippedSubmodelPolygons( model_t *pmodel );
void R_BeginEdgeFrame( void );
void R_ScanEdges( void );
void D_DrawSurfaces( void );

void R_RotateBmodel( void );
extern int c_faceclip;
extern int r_polycount;
extern int r_wholepolycount;

extern int *pfrustum_indexes[4];

extern int erroradjustdown;
extern int erroradjustup;
extern int errorterm;
extern int ubasestep;

extern int r_currentkey;
extern int r_currentbkey;

extern int numbtofpolys;
extern btofpoly_t *pbtofpolys;
void R_ZDrawSubmodelPolys( model_t *pmodel );

extern int a_skinwidth;

extern finalvert_t *pfinalverts;
extern auxvert_t *pauxverts;

int R_BmodelCheckBBox( model_t *clmodel, float *minmaxs );
qboolean R_CullBox( vec_t *mins, vec_t *maxs );

extern int r_amodels_drawn;
extern edge_t *auxedges;
extern int r_numallocatededges;
extern edge_t *edge_max;
extern edge_t *edge_p;
extern edge_t *r_edges;
extern edge_t *newedges[1600];
extern edge_t *removeedges[1600];
extern int screenwidth;

extern int r_bmodelactive;
extern float aliasxcenter;
extern float aliasxscale;
extern float aliasycenter;
extern float aliasyscale;
extern int r_outofsurfaces;
extern int r_outofedges;
extern mvertex_t *r_pcurrentvertbase;
void R_AliasClipTriangle( mtriangle_t *ptri );
extern float r_time1;
extern float db_time1;
extern float db_time2;
extern float dp_time1;
extern float dp_time2;
extern float rw_time1;
extern float rw_time2;
extern float de_time1;
extern float de_time2;
extern float dv_time1;
extern float dv_time2;
extern float se_time1;
extern float se_time2;
extern int r_frustum_indexes[24];
extern int r_cnumsurfs;
extern int r_maxedgesseen;
extern int r_maxsurfsseen;
extern qboolean r_surfsonstack;
extern qboolean r_dowarpold;
extern qboolean r_viewchanged;
extern mleaf_t *r_oldviewleaf;
extern mleaf_t *r_viewleaf;
extern vec3_t r_emaxs;
extern vec3_t r_emins;
extern mnode_t *r_pefragtopnode;
extern int r_clipflags;
void R_StoreEfrags( efrag_t **ppefrag );
void R_TimeGraph( void );
void R_PrintAliasStats( void );
void R_PrintTimes( void );
void R_PrintDSpeeds( void );
void R_ScreenLuminance( void );
colorVec R_LightPoint( vec_t *p );
colorVec R_LightVec( vec_t *start, vec_t *end );
void R_SetupFrame( void );
void R_SplitEntityOnNode2( mnode_t *node );
void R_MarkLights( dlight_t *light, int bit, mnode_t *node );
void R_StudioVertBuffer( void );

void R_DrawSkyChain( msurface_t *psurf );
void R_ClearSkyBox( void );
void R_DrawSkyBox( int sortKey );

void RotatedBBox( vec_t *mins, vec_t *maxs, vec_t *angles, vec_t *tmins, vec_t *tmaxs );

void R_LoadSkys( void );
void R_FilterSkyBox( void );
void R_InitParticles( void );
void R_ClearParticles( void );
void R_DrawParticles( void );
void R_DecalInit( void );
void AddTEntity( cl_entity_t *pEnt );

extern int r_dlightframecount;
extern int r_dlightchanged;
extern int r_dlightactive;
void R_AnimateLight( void );

void R_DrawTEntitiesOnList( qboolean clientOnly );
#endif

extern cvar_t r_wadtextures;
void R_SetStackBase( void );
mstudioanim_t *R_GetAnim( model_t *psubmodel, mstudioseqdesc_t *pseqdesc );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_R_LOCAL_H
