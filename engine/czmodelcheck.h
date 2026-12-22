#ifndef HL_ENGINE_CZMODELCHECK_H
#define HL_ENGINE_CZMODELCHECK_H

#include "engine_common.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean IsGameSubscribed( const char *game );
qboolean IsCZPlayerModel( uint32 crc, const char *filename );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CZMODELCHECK_H
