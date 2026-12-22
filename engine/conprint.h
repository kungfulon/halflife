#ifndef HL_ENGINE_CONPRINT_H
#define HL_ENGINE_CONPRINT_H

#ifdef __cplusplus
extern "C" {
#endif

void Con_Printf( char *fmt, ... );
void Con_DPrintf( char *fmt, ... );
void Con_SafePrintf( char *fmt, ... );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CONPRINT_H
