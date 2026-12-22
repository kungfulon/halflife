#ifndef HL_ENGINE_TEXTURES_H
#define HL_ENGINE_TEXTURES_H

#include "engine_common.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean TEX_InitFromWad( char *path );
void TEX_AddAnimatingTextures( void );
int TEX_LoadLump( char *name, byte *dest, int destSize );
void TEX_CleanupWadInfo( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_TEXTURES_H
