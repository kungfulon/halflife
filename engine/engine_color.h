#ifndef HL_ENGINE_COLOR_H
#define HL_ENGINE_COLOR_H

#include "engine_common.h"

#ifdef __cplusplus
extern "C" {
#endif

short hlRGB( word *p, int i );
extern qboolean is15bit;
extern word *r_palette;
extern byte r_lut[65536];
extern word red_64klut[65536];
extern word green_64klut[65536];
extern word blue_64klut[65536];

#ifdef __cplusplus
}
#endif

#ifdef SW_ENGINE
// Interpolate in the channel's original bit positions, then mask on packing.
#define BLEND_CHANNEL(old, src, mask, alpha) \
	(((old) & (mask)) + (((((src) & (mask)) - ((old) & (mask))) * (byte)(alpha)) >> 8))
#endif

#endif // HL_ENGINE_COLOR_H
