#ifndef HL_ENGINE_CL_DEMO_H
#define HL_ENGINE_CL_DEMO_H

#include "client.h"
#include "ref_params.h"
#include "pm_movevars.h"
#include "demo_api.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct demoheader_s
{
	char szFileStamp[6];
	int nDemoProtocol;
	int nNetProtocolVersion;
	char szMapName[260];
	char szDllDir[260];
	CRC32_t mapCRC;
	int nDirectoryOffset;
} demoheader_t;

typedef struct demoentry_s
{
	int nEntryType;
	char szDescription[64];
	int nFlags;
	int nCDTrack;
	float fTrackTime;
	int nFrames;
	int nOffset;
	int nFileLength;
} demoentry_t;

typedef struct demo_info_s
{
	float timestamp;
	ref_params_t rp;
	usercmd_t cmd;
	movevars_t movevars;
	vec3_t view;
	int viewmodel;
} demo_info_t;

typedef struct demodirectory_s
{
	int nEntries;
	demoentry_t *p_rgEntries;
} demodirectory_t;


extern demoheader_t demoheader;
extern demodirectory_t demodir;
extern demoentry_t *pCurrentEntry;
extern int nCurEntryIndex;
extern demo_info_t g_rp;
extern cvar_t cl_gamegauge;

float CL_DemoOutTime( void );
float CL_DemoInTime( void );
void CL_FixPointers( demo_info_t *info );
void CL_DemoCopyFileChunk( FILE *dst, FILE *src, int nSize );
void CL_SetDemoViewInfo( ref_params_t *rp, vec_t *view, int viewmodel );
void CL_GetDemoViewInfo_OLD( ref_params_t *rp, vec_t *view, int *viewmodel );
void CL_GetDemoViewInfo( ref_params_t *rp, float *view, int *viewmodel );
void CL_AppendDemo_f( void );
void CL_SwapDemo_f( void );
void CL_SetDemoInfo_f( void );
void CL_RemoveDemo_f( void );
void CL_ListDemo_f( void );
void CL_DemoSectionStart( void );
qboolean CL_SwitchToNextDemoSection( void );
void CL_DemoWriteSequenceInfo( FileHandle_t fp, int length );
void CL_ReadNetchanState_OLD( void );
void CL_ReadNetchanState( void );
void CL_DemoWriteCmdInfo( FileHandle_t fp );
void CL_DemoFrameInfo( demo_info_t *rp, float time );
void CL_DemoReadCmdInfo( float time );
void CL_RecordHUDCommand( char *cmdname );
void CL_WriteDLLUpdate( client_data_t *cdata );
void CL_DemoAnim( int anim, int body );
void CL_DemoQueueSound( int channel, const char *sample, float volume, float attenuation, int flags, int pitch );
void CL_DemoPlaySound( int channel, char *sample, float attenuation, float volume, int flags, int pitch );
void CL_DemoParseSound( void );
void CL_DemoEvent( int flags, int idx, float delay, event_args_t *pargs );
void CL_DemoParseEvent( void );
void CL_DemoParseAnim( void );
void CL_BeginDemoStartup( void );
void CL_WriteDemoStartup( int start, sizebuf_t *msg );
void CL_StopPlayback( void );
void CL_WriteDemoMessage( int start, sizebuf_t *msg );
void CL_Stop_f( void );
void CL_Record_f( void );
void CL_PlayDemo_f( void );
void CL_ViewDemo_f( void );
void CL_FinishTimeDemo( void );
void CL_TimeDemo_f( void );
void CL_WavePlayLen_f( void );
void CL_GameGauge_f( void );
void CL_FinishGameGauge( void );
void CL_GGSpeeds( float flCurTime );
void CL_WriteClientDLLMessage( int size, unsigned char *buf );
void CL_ReadClientDLLData( void );
int CL_DemoAPIRecording( void );
int CL_DemoAPIPlayback( void );
int CL_DemoAPITimedemo( void );
qboolean CL_ReadDemoMessage_OLD( void );
qboolean CL_ReadDemoMessage( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_DEMO_H
