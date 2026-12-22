#ifndef HL_ENGINE_EFFECTS_H
#define HL_ENGINE_EFFECTS_H

#include "r_efx.h"

#ifdef __cplusplus
extern "C" {
#endif

struct particle_s *R_AllocParticle(void (*callback)(struct particle_s *, float));
extern efx_api_t efx;

void R_BlobExplosion( vec_t *org );
void R_Blood( vec_t *org, vec_t *dir, int pcolor, int speed );
void R_BloodSprite( vec_t *org, int colorindex, int modelIndex, int modelIndex2, float size );
void R_BloodStream( vec_t *org, vec_t *dir, int pcolor, int speed );
void R_BreakModel( float *pos, float *size, float *dir, float random, float life, int count, int modelIndex, char flags );
void R_Bubbles( vec_t *mins, vec_t *maxs, float height, int modelIndex, int count, float speed );
void R_BubbleTrail( vec_t *start, vec_t *end, float height, int modelIndex, int count, float speed );
void R_BulletImpactParticles( vec_t *pos );
void R_EntityParticles( struct cl_entity_s *ent );
void R_Explosion( float *pos, int model, float scale, float framerate, int flags );
void R_FizzEffect( struct cl_entity_s *pent, int modelIndex, int density );
void R_FireField( vec_t *org, int radius, int modelIndex, int count, int flags, float life );
void R_FlickerParticles( vec_t *org );
void R_FunnelSprite( float *org, int modelIndex, int reverse );
void R_Implosion( vec_t *end, float radius, int count, float life );
void R_LargeFunnel( vec_t *org, int reverse );
void R_LavaSplash( vec_t *org );
void R_MultiGunshot( vec_t *org, vec_t *dir, vec_t *noise, int count, int decalCount, int *decalIndices );
void R_MuzzleFlash( float *pos1, int type );
void R_ParticleBox( float *mins, float *maxs, unsigned char r, unsigned char g, unsigned char b, float life );
void R_ParticleBurst( vec_t *pos, int size, int color, float life );
void R_ParticleExplosion( vec_t *org );
void R_ParticleExplosion2( vec_t *org, int colorStart, int colorLength );
void R_ParticleLine( float *start, float *end, unsigned char r, unsigned char g, unsigned char b, float life );
void R_PlayerSprites( int client, int modelIndex, int count, int size );
void R_Projectile(vec_t *origin, vec_t *velocity, int modelIndex, int life, int owner, void (*hitcallback)(struct tempent_s *, struct pmtrace_s *));
void R_RicochetSound( vec_t *pos );
void R_RicochetSprite( float *pos, model_t *pmodel, float duration, float scale );
void R_RocketFlare( float *pos );
void R_RocketTrail( vec_t *start, vec_t *end, int type );
void R_RunParticleEffect( vec_t *org, vec_t *dir, int color, int count );
void R_ShowLine( vec_t *start, vec_t *end );
void R_SparkEffect( float *pos, int count, int velocityMin, int velocityMax );
void R_SparkShower( float *pos );
void R_SparkStreaks( vec_t *pos, int count, int velocityMin, int velocityMax );
void R_Spray( vec_t *pos, vec_t *dir, int modelIndex, int count, int speed, int spread, int rendermode );
void R_Sprite_Explode( TEMPENTITY *pTemp, float scale, int flags );
void R_Sprite_Smoke( TEMPENTITY *pTemp, float scale );
void R_Sprite_Spray( vec_t *pos, vec_t *dir, int modelIndex, int count, int speed, int iRand );
void R_Sprite_Trail( int type, vec_t *start, vec_t *end, int modelIndex, int count, float life, float size, float amplitude, int renderamt, float speed );
void R_Sprite_WallPuff( TEMPENTITY *pTemp, float scale );
void R_StreakSplash( vec_t *pos, vec_t *dir, int color, int count, float speed, int velocityMin, int velocityMax );
void R_TracerEffect( vec_t *start, vec_t *end );
void R_UserTracerParticle(vec_t *org, vec_t *vel, float life, int colorIndex, float length, unsigned char context, void (*deathfunc)(struct particle_s *));
particle_t *R_TracerParticles( vec_t *org, vec_t *vel, float life );
void R_TeleportSplash( vec_t *org );
void R_TempSphereModel( float *pos, float speed, float life, int count, int modelIndex );
TEMPENTITY *R_TempModel( float *pos, float *dir, float *angles, float life, int modelIndex, int soundtype );
TEMPENTITY *R_DefaultSprite( float *pos, int spriteIndex, float framerate );
TEMPENTITY *R_TempSprite( float *pos, float *dir, float scale, int modelIndex, int rendermode, int renderfx, float a, float life, int flags );
int Draw_DecalIndex( int id );
int Draw_DecalIndexFromName( char *name );
void R_DecalShoot( int textureIndex, int entity, int modelIndex, vec_t *position, int flags );
void R_AttachTentToPlayer( int client, int modelIndex, float zoffset, float life );
void R_KillAttachedTents( int client );
BEAM *R_BeamCirclePoints( int type, vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b );
BEAM *R_BeamEntPoint( int startEnt, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b );
BEAM *R_BeamEnts( int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b );
BEAM *R_BeamFollow( int startEnt, int modelIndex, float life, float width, float r, float g, float b, float brightness );
void R_BeamKill( int deadEntity );
BEAM *R_BeamLightning( vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed );
BEAM *R_BeamPoints( vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b );
BEAM *R_BeamRing( int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b );
dlight_t *CL_AllocDlight( int key );
dlight_t *CL_AllocElight( int key );
TEMPENTITY *CL_TempEntAlloc( vec_t *org, model_t *model );
TEMPENTITY *CL_TempEntAllocNoModel( vec_t *org );
TEMPENTITY *CL_TempEntAllocHigh( vec_t *org, model_t *model );
TEMPENTITY *CL_AllocCustomTempEntity(float *origin, struct model_s *model, int high, void (*callback)(struct tempent_s *, float, float));
void R_GetPackedColor( short *packed, short color );
short R_LookupColor( unsigned char r, unsigned char g, unsigned char b );
void R_DecalRemoveNonPermanent( int textureIndex );
void R_FireCustomDecal( int textureIndex, int entity, int modelIndex, vec_t *position, int flags, float scale );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_EFFECTS_H
