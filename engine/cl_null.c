#include "engine_common.h"
#include "filesystem_internal.h"
#include "cvardef.h"
#include "keys.h"
#include "client.h"

struct playermove_s;

client_static_t cls;
client_state_t cl;
cvar_t rate = { "rate", "2500", FCVAR_FILTERSTUFFTEXT };
keydest_t key_dest = key_game;
qboolean nomaster = false;
qboolean cl_inmovie;
cvar_t console = { "console", "0.0", FCVAR_ARCHIVE };
cvar_t pm_dumpents = { "pm_dumpents", "0" };

// Dedicated server. The client-side entry points below are intentionally inert.
void CL_RecordHUDCommand( char *cmdname ) {}
void R_DecalRemoveAll( int textureIndex ) {}
void CL_CheckForResend( void ) {}
qboolean CL_CheckFile( sizebuf_t *msg, char *filename ) { return true; }
void CL_ClearClientState( void ) {}
void CL_Connect_f( void ) {}
void CL_DecayLights( void ) {}
void CL_Disconnect( void ) {}
void CL_Disconnect_f( void ) {}
void CL_EmitEntities( void ) {}
void CL_InitClosest( void ) {}
void CL_Init( void ) {}
void CL_Particle( vec_t *origin, int color, float life, int zpos, int zvel ) {}
void CL_PredictMove( qboolean repredicting ) {}
void CL_PrintLogos( void ) {}
void CL_ReadPackets( void ) {}
qboolean CL_RequestMissingResources( void ) { return false; }
void CL_Move( void ) {}
void CL_SendConnectPacket( void ) {}
void CL_StopPlayback( void ) {}
void CL_UpdateSoundFade( void ) {}
void CL_AdjustClock( void ) {}
void Key_WriteBindings( FileHandle_t f ) {}
void ClientDLL_UpdateClientData( void ) {}
void ClientDLL_HudVidInit( void ) {}
void Chase_Init( void ) {}
void Key_Init( void ) {}
void ClientDLL_Init( void ) {}
void Con_Shutdown( void ) {}
int DispatchDirectUserMsg( const char *pszName, int iSize, void *pBuf ) { return 0; }
void CL_ShutDownUsrMessages( void ) {}
void CL_ShutDownClientStatic( void ) {}
void ClientDLL_MoveClient( struct playermove_s *pmove ) {}
void CL_Shutdown( void ) {}
void ClientDLL_Frame( double time ) {}
void ClientDLL_CAM_Think( void ) {}
void CL_InitEventSystem( void ) {}
void CL_CheckClientState( void ) {}
void CL_RedoPrediction( void ) {}
void CL_SetLastUpdate( void ) {}
void Con_NPrintf( int idx, char *fmt, ... ) {}
void CL_WriteMessageHistory( int starting_count, int cmd ) {}
void CL_MoveSpectatorCamera( void ) {}
void CL_AddVoiceToDatagram( qboolean bFinal ) {}
void CL_VoiceIdle( void ) {}
void PollDInputDevices( void ) {}
void CL_KeepConnectionActive( void ) {}
void CL_UpdateModuleC( void ) {}
int VGuiWrap2_IsInCareerMatch() { return 0; }
void VguiWrap2_GetCareerUI() {}
int VGuiWrap2_GetLocalizedStringLength( const char *label ) { return 0; }
void ConstructTutorMessageDecayBuffer( int *buffer, int bufferLength ) {}
void ProcessTutorMessageDecayBuffer( int *buffer, int bufferLength ) {}
int GetTimesTutorMessageShown( int id ) { return -1; }
void RegisterTutorMessageShown( int mid ) {}
void ResetTutorMessageDecayData() {}
void SetCareerAudioState( int state ) {}
