#ifndef HL_ENGINE_GLQUAKE_H
#define HL_ENGINE_GLQUAKE_H

#include "model.h"
#include "r_local.h"
#include "dlight.h"
#include "qgl.h"
#include "fogdefs.h"

#ifdef SW_ENGINE
typedef struct glpoly_s glpoly_t;
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
	GLT_SYSTEM,
	GLT_DECAL,
	GLT_HUDSPRITE,
	GLT_STUDIO,
	GLT_WORLD,
	GLT_SPRITE
} GL_TEXTURETYPE;

extern cvar_t r_decals;
extern cvar_t r_wateralpha;

extern int r_framecount;
extern vec3_t modelorg;
extern int r_visframecount;
extern int c_brush_polys;
extern int c_alias_polys;
extern int currenttexture;
extern int cnttextures[2];
extern qboolean mirror;
extern mplane_t *mirror_plane;
extern alight_t r_viewlighting;
extern vec3_t r_plightvec;
extern float r_world_matrix[16];
extern float r_base_world_matrix[16];
extern float gProjectionMatrix[16];
extern float gWorldToScreen[16];
extern float gScreenToWorld[16];
extern mleaf_t *r_oldviewleaf;
extern float r_avertexnormals[162][3];
extern int particletexture;
extern int playertextures[16];
extern int mirrortexturenum;
extern cl_entity_t r_worldentity;
extern mleaf_t *r_viewleaf;
extern int gl_mtexable;
extern qboolean envmap;
extern int skytexturenum;
extern const char *gl_vendor;
extern const char *gl_version;
extern const char *gl_renderer;
extern const char *gl_extensions;
extern vec3_t r_entorigin;
extern cl_entity_t *currententity;
extern int glx, gly, glwidth, glheight;
extern int texture_mode;
extern qboolean gSpriteMipMap;
extern stvert_t stverts[1024];
extern mtriangle_t triangles[2048];
extern trivertx_t *poseverts[256];

int GL_LoadTexture( char *identifier, GL_TEXTURETYPE textureType, int width, int height, byte *data, int mipmap, int iType, byte *pPal );
void R_DrawBrushModel( cl_entity_t *e );
void R_DrawAliasModel( cl_entity_t *e );
void R_DrawSpriteModel( cl_entity_t *e );
#ifdef HL_ENGINE_GL_EXTENSIONS
typedef void (*BINDTEXFUNCPTR)( GLenum, GLuint );
#endif
typedef void (*lpMTexFUNC)( GLenum, GLfloat, GLfloat );
extern lpMTexFUNC glMTexCoord2fSGIS;
extern int TEXTURE0_SGIS;
extern int TEXTURE1_SGIS;
extern int TEXTURE2_SGIS;
extern qboolean mtexenabled;
void GL_SelectTexture( GLenum target );
void GL_DisableMultitexture( void );
void GL_EnableMultitexture( void );
void GL_Bind( int texnum );
int ScreenTransform( vec_t *point, vec_t *screen );
void WorldTransform( vec_t *screen, vec_t *point );
void R_SetFogEnabled( qboolean bEnable );
void R_SetFogMode( int nGLFogMode );
extern int r_dlightframecount;
extern int r_dlightchanged;
extern int r_dlightactive;
extern mplane_t *lightplane;
extern vec3_t lightspot;
extern int d_lightstylevalue[256];
void R_AnimateLight( void );
void AddLightBlend( float r, float g, float b, float a2 );
void R_RenderDlight( dlight_t *light );
void R_RenderDlights( void );
void R_MarkLights( dlight_t *light, int bit, mnode_t *node );
void R_PushDlights( void );
colorVec RecursiveLightPoint( mnode_t *node, vec_t *start, vec_t *end );
colorVec R_LightVec( vec_t *start, vec_t *end );
colorVec R_LightPoint( vec_t *p );
void GL_UnloadTexture( char *identifier );
void GL_MakeAliasModelDisplayLists( model_t *m, aliashdr_t *hdr );
void R_RemoveEfrags( cl_entity_t *ent );
void R_SplitEntityOnNode( mnode_t *node );
void R_AddEfrags( cl_entity_t *ent );
void R_StoreEfrags( efrag_t **ppefrag );
void GL_Dump_f( void );
void R_InitTextures( void );
void R_UploadEmptyTex( void );
void R_InitParticleTexture( void );
void R_Envmap_f( void );
void R_Init( void );
void R_TranslatePlayerSkin( int playernum );
void R_NewMap( void );
void R_TimeRefresh_f( void );
void D_FlushCaches( void );
void r_prefertexturefiltering_hook_callback( cvar_t *cvar );
void R_CheckVariables( void );
void R_RenderView( void );
GLint GL_GenTexture( void );
void GL_LoadFilterTexture( float r, float g, float b, float brightness );
void GL_UnloadTextures( void );
GLuint R_LoadVertexAndFragmentProgram( const char *vertexFilename, const char *fragmentFilename, const char *pExtra );
GLuint R_LoadFragmentOnlyProgram( const char *filename, const char *pExtra );
void R_CleanupShaders( void );
void R_LoadShaders( void );
qboolean R_UsingShaders( void );
void R_UseProgram( GLuint prog );
void R_AddDynamicLights( msurface_t *surf );
void R_BuildLightMap( msurface_t *psurf, byte *dest, int stride );
#ifndef SW_ENGINE
texture_t *R_TextureAnimation( msurface_t *s );
#endif
void R_ReUploadLightmap( msurface_t *fa );
void R_ReUploadLightmaps( void );
void R_RenderDynamicLightmaps( msurface_t *fa );
void DrawGLWaterPoly( glpoly_t *p );
void DrawGLWaterPolyLightmap( glpoly_t *p );
void DrawGLPoly( glpoly_t *p );
float ScrollOffset( msurface_t *psurface, cl_entity_t *pEntity );
void DrawGLPolyScroll( msurface_t *psurface, cl_entity_t *pEntity );
void DrawGLSolidPoly( glpoly_t *p );
int AllocBlock( int w, int h, int *x, int *y );
void BuildSurfaceDisplayList( msurface_t *fa );
void GL_CreateSurfaceLightmap( msurface_t *surf );
void GL_BuildLightmaps( void );
void R_DecalInit( void );
void R_LoadSkys( void );
void R_ReloadShaders( void );
void GL_BeginRendering( int *x, int *y, int *width, int *height );
void GL_EndRendering( void );

void ProjectPointOnPlane( vec_t *dst, const vec_t *p, const vec_t *normal );
void PerpendicularVector( vec_t *dst, const vec_t *src );
void RotatePointAroundVector( vec_t *dst, const vec_t *dir, const vec_t *point, float degrees );
qboolean R_CullBox( vec_t *mins, vec_t *maxs );
void R_RotateForEntity( vec_t *origin, cl_entity_t *e );
void GL_DrawAliasFrame( aliashdr_t *paliashdr, int posenum );
void GL_DrawAliasShadow( aliashdr_t *paliashdr, int posenum );
void R_SetupAliasFrame( int frame, aliashdr_t *paliashdr );
void R_DrawEntitiesOnList( void );
void R_DrawViewModel( void );
void R_PreDrawViewModel( void );
void R_PolyBlend( void );
int SignbitsForPlane( mplane_t *out );
void R_SetFrustum( void );
void R_ForceCVars( qboolean mp );
void R_SetupFrame( void );
void MYgluPerspective( GLdouble fovy, GLdouble aspect, GLdouble zNear, GLdouble zFar );
float CalcFov( float fov_x, float width, float height );
float ScaleFOVByWidthRatio( float fovDegrees, float ratio );
void R_SetupGL( void );
void R_Clear( void );
void R_LoadOverviewSpriteModel( model_t *mod, byte *pdata, int XTiles, int yTiles );
model_t *R_LoadMapSprite( const char *szFilename );
void R_RenderScene( void );
void R_SetStackBase( void );

extern texture_t *r_notexture_mip;

#ifdef __cplusplus
}
#endif

#include "render.h"

#endif // HL_ENGINE_GLQUAKE_H
