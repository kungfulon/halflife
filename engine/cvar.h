#ifndef HL_ENGINE_CVAR_H
#define HL_ENGINE_CVAR_H

#include "engine_common.h"
#include "cvardef.h"

typedef struct cvarhook_s cvarhook_t;
typedef void (*pfnCvar_HookVariable_t)(cvar_t *);

#ifdef __cplusplus
extern "C" {
#endif

extern cvar_t *cvar_vars;
void Cvar_Init( void );
void Cvar_Shutdown( void );
void Cvar_RegisterVariable( cvar_t *variable );
void Cvar_Set( char *var_name, char *value );
void Cvar_DirectSet( struct cvar_s *var, char *value );
void Cvar_SetValue( char *var_name, float value );
int Cvar_VariableInt( char *var_name );
float Cvar_VariableValue( char *var_name );
char *Cvar_VariableString( char *var_name );
qboolean Cvar_CommandWithPrivilegeCheck( qboolean bIsPrivileged );
cvar_t *Cvar_FindVar( const char *var_name );
void Cvar_CmdInit( void );
void Cvar_UnlinkExternals( void );
int Cvar_CountServerVariables( void );
qboolean Cvar_HookVariable( const char *var_name, cvarhook_t *pHook );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CVAR_H
