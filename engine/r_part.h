#ifndef HL_ENGINE_R_PART_H
#define HL_ENGINE_R_PART_H

#include "effects.h"

#ifdef __cplusplus
extern "C" {
#endif

extern particle_t *free_particles;
extern particle_t *active_particles;
extern particle_t *gpActiveTracers;
extern cl_entity_t *cl_beamentities[64];
extern int cl_numbeamentities;
extern color24 gTracerColors[12];

void R_BeamInit( void );
void R_BeamClear( void );
void R_InitParticles( void );
void R_ClearParticles( void );
void R_FreeDeadParticles( particle_t **ppparticles );
void R_ReadPointFile_f( void );
void R_ParseParticleEffect( void );
void R_DrawParticles( void );
BEAM *R_BeamAlloc( void );
void R_BeamSetup( BEAM *pbeam, vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed );
void SetBeamAttributes( BEAM *pbeam, float r, float g, float b, float framerate, int startFrame );
void R_DrawBeamEntList( float frametime );
cl_entity_t *R_GetBeamAttachmentEntity( int index );
float *R_BeamGetAttachmentPoint( cl_entity_t *ent, int attachment );
void R_KillDeadBeams( int deadEntity );
void Noise( float *noise, int divs );
void SineNoise( float *noise, int divs );
int ScreenTransform( vec_t *point, vec_t *screen );
void WorldTransform( vec_t *screen, vec_t *point );
void R_DrawSegs( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments, int flags );
void R_DrawTorus( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments );
void R_DrawDisk( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments );
void R_DrawCylinder( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments );
void R_DrawBeamFollow( BEAM *pbeam );
void R_DrawRing( vec_t *source, vec_t *delta, float width, float amplitude, float freq, float speed, int segments );
int R_BeamCull( vec_t *start, vec_t *end, int pvsOnly );
void R_BeamDraw( BEAM *pbeam, float frametime );
void R_BeamDrawList( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_R_PART_H
