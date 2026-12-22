#ifndef HL_ENGINE_CD_WRAPPER_H
#define HL_ENGINE_CD_WRAPPER_H

#ifdef __cplusplus
extern "C" {
#endif

void CDAudio_Init( void );
void CDAudio_Shutdown( void );

void CDAudio_Play( int track, int looping );

void CDAudio_Pause( void );
void CDAudio_Resume( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CD_WRAPPER_H
