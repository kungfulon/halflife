#include "quakedef.h"

cvar_t bgmvolume = { "bgmvolume", "1", FCVAR_ARCHIVE };
cvar_t MP3Volume = { "MP3Volume", "0.4", FCVAR_ARCHIVE | FCVAR_FILTERSTUFFTEXT };
cvar_t volume = { "volume", "0.7", FCVAR_ARCHIVE | FCVAR_FILTERSTUFFTEXT };
cvar_t suitvolume = { "suitvolume", "0.25", FCVAR_ARCHIVE };
vec3_t r_soundOrigin = { 0, 0, 0 };

// Dedicated server. The client-side entry points below are intentionally inert.
void S_Init( void ) {}
void S_AmbientOff( void ) {}
void S_AmbientOn( void ) {}
void S_Shutdown( void ) {}
void S_TouchSound( char *name ) {}
void S_ClearBuffer( void ) {}
void S_StartStaticSound( int entnum, int entchannel, sfx_t *sfxin, vec_t *origin, float fvol, float attenuation, int flags, int pitch ) {}
void S_StartDynamicSound( int entnum, int entchannel, sfx_t *sfx, vec_t *origin, float fvol, float attenuation, int flags, int pitch ) {}
void S_StopSound( int entnum, int entchannel ) {}
sfx_t *S_PrecacheSound( char *sample ) { return NULL; }
void S_ClearPrecache( void ) {}
void S_Update( vec_t *origin, vec_t *v_forward, vec_t *v_right, vec_t *v_up ) {}
void S_StopAllSounds( qboolean clear ) {}
void S_BeginPrecaching( void ) {}
void S_EndPrecaching( void ) {}
void S_ExtraUpdate( void ) {}
void S_LocalSound( char *s ) {}
void S_BlockSound( void ) {}
void S_PrintStats( void ) {}
qboolean Voice_RecordStart( const char *pUncompressedFile, const char *pDecompressedFile, const char *pMicInputFile ) { return false; }
qboolean Voice_IsRecording( void ) { return false; }
void Voice_RegisterCvars( void ) {}
void Voice_Deinit( void ) {}
void Voice_Idle( float frametime ) {}
qboolean Voice_RecordStop( void ) { return true; }
