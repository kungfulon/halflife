#ifndef HL_ENGINE_PR_EDICT_H
#define HL_ENGINE_PR_EDICT_H

#include "engine_common.h"
#include "cvardef.h"
#include "progs.h"

#ifdef __cplusplus
extern "C" {
#endif

char *ED_ParseEdict( char *data, edict_t *ent );
void ED_ClearEdict( edict_t *e );
void FreeEntPrivateData( edict_t *pEdict );
void ED_Count( void );
char *ED_NewString( const char *string );
void PR_Init( void );
void *PvAllocEntPrivateData( edict_t *pEdict, int32 cb );
void *PvEntPrivateData( edict_t *pEdict );
edict_t *PEntityOfEntOffset( int iEntOffset );
int EntOffsetOfPEntity( const edict_t *pEdict );
edict_t *PEntityOfEntIndex( int iEntIndex );
edict_t *PEntityOfEntIndexAllEntities( int iEntIndex );
const char *SzFromIndex( int iString );
entvars_t *GetVarsOfEnt( edict_t *pEdict );
edict_t *FindEntityByVars( entvars_t *pvars );
float CVarGetFloat( const char *szVarName );
const char *CVarGetString( const char *szVarName );
cvar_t *CVarGetPointer( const char *szVarName );
void CVarSetFloat( const char *szVarName, float flValue );
void CVarSetString( const char *szVarName, const char *szValue );
void CVarRegister( cvar_t *pCvar );
int AllocEngineString( const char *szValue );
void SaveSpawnParms( edict_t *pEdict );
void *GetModelPtr( edict_t *pEdict );
void FreeAllEntPrivateData( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_PR_EDICT_H
