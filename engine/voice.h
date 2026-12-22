#ifndef HL_ENGINE_VOICE_H
#define HL_ENGINE_VOICE_H

#include "engine_common.h"

#define VOICE_NUM_CHANNELS 5
#define VOICE_SAMPLE_RATE 11025

#ifdef __cplusplus
int Voice_GetOutputData( const int iChannel, char *copyBufBytes, const int copyBufSize, const int samplePosition, const int sampleCount );
void Voice_NotifyFreeChannel( int iChannel );
void Voice_EndAllChannels( void );
void Voice_FlushChannel( int nChannel );

extern "C" {
#endif

void Voice_RegisterCvars( void );
qboolean Voice_Init( const char *pCodecName, int quality );
void Voice_Deinit( void );
qboolean Voice_GetLoopback( void );
void Voice_LocalPlayerTalkingAck( void );
void Voice_Idle( float frametime );
qboolean Voice_IsRecording( void );
qboolean Voice_RecordStart( const char *pUncompressedFile, const char *pDecompressedFile, const char *pMicInputFile );
qboolean Voice_RecordStop( void );
int Voice_GetCompressedData( char *pchDest, int nCount, qboolean bFinal );
int Voice_AssignChannel( int nEntity );
int Voice_GetChannel( int nEntity );
int Voice_AddIncomingData( int nChannel, const char *pchData, int nCount, int iSequenceNumber );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VOICE_H
