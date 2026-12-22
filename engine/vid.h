#ifndef HL_ENGINE_VID_H
#define HL_ENGINE_VID_H

#include "vmodes.h"

#ifdef __cplusplus
extern "C" {
#endif

extern viddef_t vid;
#ifdef SW_ENGINE
extern byte *vid_surfcache;
extern int vid_surfcachesize;
qboolean VID_AllocBuffers( void );
float GetXMouseAspectRatioAdjustment( void );
float GetYMouseAspectRatioAdjustment( void );
void SetXMouseAspectRatioAdjustment( float flAdjustment );
void SetYMouseAspectRatioAdjustment( float flAdjustment );
#endif

extern void (*VID_FlipScreen)( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VID_H
