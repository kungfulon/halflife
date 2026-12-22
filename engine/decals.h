#ifndef HL_ENGINE_DECALS_H
#define HL_ENGINE_DECALS_H

#if defined( SW_ENGINE ) && defined( HL_ENGINE_NO_DRAW )
typedef struct cachewad_s cachewad_t;
#elif defined( HW_ENGINE )
#include "draw.h"
#else
#include "r_shared.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

void Draw_CacheWadInit( char *name, int cacheMax, cachewad_t *wad );
void *Draw_CacheGet( cachewad_t *wad, int index );
int Draw_CacheIndex( cachewad_t *wad, char *path );
extern qboolean gfCustomBuild;
extern char szCustName[10];

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_DECALS_H
