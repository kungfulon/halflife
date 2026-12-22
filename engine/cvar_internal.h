#ifndef HL_ENGINE_CVAR_INTERNAL_H
#define HL_ENGINE_CVAR_INTERNAL_H

#include "engine_common.h"
#include "cvar.h"

struct cvarhook_s
{
	pfnCvar_HookVariable_t hook;
	cvar_t *cvar;
	struct cvarhook_s *next;
};

#ifdef __cplusplus
extern "C" {
#endif

qboolean Cvar_Command( void );
const char *Cvar_IsMultipleTokens( const char *varname );
char *Cvar_CompleteVariable( char *search, int forward );
void Cvar_RemoveHudCvars( void );
void Cvar_WriteVariables( FileHandle_t f );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CVAR_INTERNAL_H
