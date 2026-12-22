#ifndef HL_ENGINE_DECAL_H
#define HL_ENGINE_DECAL_H

#include "engine_common.h"

typedef struct
{
	char name[16];
	unsigned char ucFlags;
} decalname_t;

#ifdef __cplusplus
extern "C" {
#endif

void Decal_Init( void );
qboolean CustomDecal_Validate( void *raw, int nFileSize );
int Draw_DecalSize( int number );
extern decalname_t sv_decalnames[512];
extern int sv_decalnamecount;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_DECAL_H
