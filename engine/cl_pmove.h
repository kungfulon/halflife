#ifndef HL_ENGINE_CL_PMOVE_H
#define HL_ENGINE_CL_PMOVE_H

#include "model.h"
#include "sound.h"

#ifdef __cplusplus
extern "C" {
#endif

msurface_t *SurfaceAtPoint( model_t *pModel, mnode_t *node, vec_t *start, vec_t *end );
struct sfx_s *CL_LookupSound( const char *pName );
void PM_CL_PlaybackEventFull( int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 );
const char *PM_CL_TraceTexture( int ground, float *vstart, float *vend );
void PM_CL_PlaySound( int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_PMOVE_H
