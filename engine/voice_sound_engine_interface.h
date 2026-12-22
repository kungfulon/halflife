#ifndef HL_ENGINE_VOICE_SOUND_ENGINE_INTERFACE_H
#define HL_ENGINE_VOICE_SOUND_ENGINE_INTERFACE_H


#ifdef __cplusplus
void VoiceSE_RegisterCvars( void );
bool VoiceSE_Init( void );
void VoiceSE_Term( void );
void VoiceSE_Idle( float frametime );
void VoiceSE_StartChannel( int iChannel );
void VoiceSE_EndChannel( int iChannel );
void VoiceSE_StartOverdrive( void );
void VoiceSE_EndOverdrive( void );
void VoiceSE_InitMouth( int entnum );
void VoiceSE_CloseMouth( int entnum );
void VoiceSE_MoveMouth( int entnum, short *pSamples, int nSamples );

extern "C" {
#endif

sfxcache_t *VoiceSE_GetSFXCache( sfx_t *pSFX );
void VoiceSE_NotifyFreeChannel( int iChannel );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VOICE_SOUND_ENGINE_INTERFACE_H
