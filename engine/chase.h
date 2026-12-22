#ifndef HL_ENGINE_CHASE_H
#define HL_ENGINE_CHASE_H

#include "engine_common.h"

#ifdef __cplusplus
extern "C" {
#endif

extern cvar_t chase_active;
extern cvar_t chase_back;
extern cvar_t chase_right;
extern cvar_t chase_up;

void Chase_Init( void );
void Chase_Reset( void );
void TraceLine( vec_t *start, vec_t *end, vec_t *impact );
void Chase_Update( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CHASE_H
