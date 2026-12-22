#ifndef HL_ENGINE_DEMOPLAYERWRAPPER_H
#define HL_ENGINE_DEMOPLAYERWRAPPER_H

#include "ref_params.h"

#ifdef __cplusplus
extern "C" {
#endif

int DemoPlayer_Init( void );
void DemoPlayer_SetActive( int state );
int DemoPlayer_IsActive( void );
int DemoPlayer_LoadGame( char *filename );
void DemoPlayer_SetEditMode( int state );
int DemoPlayer_ReadDemoMessage( unsigned char *buffer, int size );
void DemoPlayer_GetDemoViewInfo( ref_params_t *rp, float *view, int *viewmodel );
void DemoPlayer_Stop( void );
void DemoPlayer_ShowGUI( void );
void DemoPlayer_ReadNetchanState( int *incoming_sequence, int *incoming_acknowledged, int *incoming_reliable_acknowledged, int *incoming_reliable_sequence, int *outgoing_sequence, int *reliable_sequence, int *last_reliable_sequence );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_DEMOPLAYERWRAPPER_H
