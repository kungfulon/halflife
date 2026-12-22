#ifndef HL_ENGINE_CL_TENT_H
#define HL_ENGINE_CL_TENT_H

#include "model.h"
#include "effects.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean CL_ShowTEBlood( void );
model_t *CL_TentModel( const char *pName );
void CL_InitTEnts( void );
void R_AttachTentToPlayer2( int client, struct model_s *pModel, float zoffset, float life );
void CL_ParseTextMessage( void );
void CL_ParseTEnt( void );
void CL_TempEntInit( void );
void CL_TempEntPrepare( TEMPENTITY *pTemp, model_t *model );
void CL_TempEntPlaySound( TEMPENTITY *pTemp, float damp );
int CL_AddVisibleEntity( cl_entity_t *pEntity );
void CL_TempEntUpdate( void );
int CL_FxBlend( cl_entity_t *ent );
void CL_FxTransform(cl_entity_t *ent, float (*transform)[4]);
mspriteframe_t *R_GetSpriteFrame( msprite_t *pSprite, int frame );
void R_GetSpriteAxes( cl_entity_t *pEntity, int type, vec_t *forward, vec_t *right, vec_t *up );
void R_SpriteColor( colorVec *pColor, cl_entity_t *pEntity, int alpha );
float *R_GetAttachmentPoint( int entity, int attachment );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_TENT_H
