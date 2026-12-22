#ifndef HL_ENGINE_UNICODE_STRTOOLS_C_H
#define HL_ENGINE_UNICODE_STRTOOLS_C_H

// The SDK-facing unicode_strtools.h uses C++ linkage syntax.
#include "engine_common.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean Q_UnicodeValidate( const char *pUTF8 );
qboolean Q_StripUnprintableAndSpace( char *pch );
char *Q_UnicodeAdvance( char *pUTF8, int nChars );
qboolean V_UTF8ToUChar32( const char *pUTF8_, uchar32 *uValueOut );
int Q_UnicodeRepair( char *pUTF8 );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_UNICODE_STRTOOLS_C_H
