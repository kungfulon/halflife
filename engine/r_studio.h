#ifndef HL_ENGINE_R_STUDIO_H
#define HL_ENGINE_R_STUDIO_H

#include "engine_common.h"
#include "cvardef.h"
#include "progs.h"
#include "model.h"
#include "studio.h"
struct alight_s;
#include "r_studioint.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef HW_ENGINE
#define STUDIO_RENDER 1
#define STUDIO_EVENTS 2
#endif

void QuaternionMatrix(vec_t *quaternion, float (*matrix)[4]);
void QuaternionSlerp( vec_t *p, vec_t *q, float t, vec_t *qt );
void AngleQuaternion( vec_t *angles, vec_t *quaternion );
void R_StudioSlerpBones( vec4_t *q1, vec3_t *pos1, vec4_t *q2, vec3_t *pos2, float s );
void R_StudioCalcBoneQuaterion( int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *q );
void R_StudioCalcBonePosition( int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *pos );
void R_StudioCalcBoneAdj( float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, byte mouthopen );
void R_StudioAccumulateBoneVerts( vec_t *mins, vec_t *maxs, int *vertcount, vec_t *bone_mins, vec_t *bone_maxs, int *bonecount );
void R_StudioBoundBone( vec_t *mins, vec_t *maxs, int *bonecount, const vec_t *point );
void SV_SetStudioHullPlane( mplane_t *pplane, int iBone, int k, float dist );
void R_StudioPlayerBlend( mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch );
int R_StudioBodyVariations( model_t *model );
void AnimationAutomove( const edict_t *pEdict, float flTime );
void GetAttachment( const edict_t *pEdict, int iAttachment, float *rgflOrigin, float *rgflAngles );
void GetBonePosition( const edict_t *pEdict, int iBone, float *rgflOrigin, float *rgflAngles );
int ModelFrameCount( model_t *model );
void SV_InitStudioHull( void );
void R_InitStudioCache( void );
void R_FlushStudioCache( void );
qboolean DoesSphereIntersect( float *vSphereCenter, float fSphereRadiusSquared, float *vLinePt, float *vLineDir );
hull_t *R_StudioHull( model_t *pModel, float frame, int sequence, const vec_t *angles, const vec_t *origin, const vec_t *size, const byte *pcontroller, const byte *pblending, int *pNumHulls, const edict_t *pEdict, int bSkipShield );
void SV_StudioSetupBones( model_t *pModel, float frame, int sequence, const vec_t *angles, const vec_t *origin, const byte *pcontroller, const byte *pblending, int iBone, const edict_t *edict );
void R_ResetSvBlending( void );
int R_GetStudioBounds( const char *filename, float *mins, float *maxs );
int R_StudioComputeBounds( byte *pBuffer, float *mins, float *maxs );
extern cvar_t sv_clienttrace;
extern cvar_t r_cachestudio;
extern cvar_t r_cullsequencebox;
extern server_studio_api_t server_studio_api;
extern sv_blending_interface_t *g_pSvBlendingAPI;
extern float rotationmatrix[3][4];
extern float bonetransform[128][3][4];
int SV_HitgroupForStudioHull( int index );
hull_t *SV_HullForStudioModel( const edict_t *pEdict, const vec_t *mins, const vec_t *maxs, vec_t *offset, int *pNumHulls );
qboolean SV_CheckSphereIntersection( edict_t *ent, const vec_t *start, const vec_t *end );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_R_STUDIO_H
