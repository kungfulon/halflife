#ifndef HL_ENGINE_SHARED_H
#define HL_ENGINE_SHARED_H

#include "engine_common.h"
#include "steam/isteamgameserver_c_api.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "server_internal.h"
#include "filter.h"
#include "LoadBlob.h"
#include "client_api.h"
#include "usermsg.h"
#include "r_shared.h"
#include "decal.h"
#include "keys.h"
#include "ipratelimitWrapper.h"
#include "master.h"
#include "winquake.h"

// common/steam/isteamgameserver_c_api.h
bool ISteamGameServer_BUpdateUserData( uint64 steamid, const char *netname, uint32 score );

// engine/LoadBlob.h
void *NLoadBlobFile( const char *pstFileName, BlobFootprint_t *pblobfootprint, void *pv, char fLoadAsDll );
void FreeBlob( BlobFootprint_t *pblobfootprint );

// engine/SystemWrapper.h
void SystemWrapper_Init( void );
void SystemWrapper_RunFrame( double time );
void SystemWrapper_ShutDown( void );

// engine/chase.h
void Chase_Init( void );

// engine/cl_pred.h
void CL_SetLastUpdate( void );
void CL_RedoPrediction( void );

// engine/cl_spectator.h
void CL_MoveSpectatorCamera( void );

// engine/cmd.h
void R_DecalRemoveAll( int textureIndex );

// engine/console.h
void Con_Init( void );
void Con_Shutdown( void );

#include "czmodelcheck.h"

#include "decals.h"

// engine/delta_packet.h
extern int SV_UPDATE_BACKUP;
extern int SV_UPDATE_MASK;

// engine/download.h
void CL_HTTPUpdate( void );

// engine/draw.h
void Draw_Init( void );
void Draw_Shutdown( void );
void Draw_DecalShutdown( void );

// engine/event_hook.h
void CL_InitEventSystem( void );

// engine/host_cmd.h
char *Host_SaveGameDirectory( void );
void Host_InitializeGameDLL( void );
void Host_NextDemo( void );
void Host_UpdateStats( void );
extern int current_skill;
extern int gHostSpawnCount;

#ifndef HW_ENGINE
#include "d_iface.h"
#endif
#include "render.h"
#include "ifilesystem.h"
#include "info.h"

// engine/keys.h
extern keydest_t key_dest;
void Key_Init( void );

// engine/modinfo.h
extern modinfo_t gmodinfo;

// engine/screen.h
void SCR_Init( void );
void SCR_UpdateScreen( void );
void SCR_BeginLoadingPlaque( qboolean reconnect );
void SCR_EndLoadingPlaque( void );
extern int giSubState;
extern float scr_con_current;
extern qboolean scr_skipupdate;
extern cvar_t console;

// engine/server.h
void SetCareerAudioState( int state );
void Steam_ActivateInputSet( bool bInMenu );
void Steam_ShowOnScreenKeyboard( int fieldX, int fieldY );
void Steam_InitClient( void );
int Steam_GSInitiateGameConnection( void *pData, int cbMaxData, uint64 steamID, uint32 unIPServer, uint16 usPortServer, qboolean bSecure );
void Steam_GSTerminateGameConnection( void );
void Steam_ShutdownClient( void );
void Steam_SetRichPresenceInfo( const char *pszNiceMapName );
void Steam_SetRichPresenceOverride( const char *pszString );
void Steam_SetRichPresenceGameMode( const char *pszString );
void Master_SetMaster_f( void );
const char *CL_MapLocalizationString( const char *pszBSPName );
void Steam_RunFrame( void );
qboolean Steam_NotifyClientConnect( client_t *cl, const void *pvSteam2Key, unsigned int ucbSteam2Key );
qboolean Steam_NotifyBotConnect( client_t *cl );
uint64 Steam_GSGetSteamID( void );
qboolean Steam_GSBSecure( void );
qboolean Steam_GSBLoggedOn( void );
qboolean Steam_GSBSecurePreference( void );
const char *Steam_GetGSUniverse( void );
void Steam_HandleIncomingPacket( byte *data, int len, int fromip, uint16 port );
const char *Steam_GetCommunityName( void );
uint64 Steam_StringToSteamID( const char *pStr );
qboolean Steam_GSSteamIDIsValidOrLAN( uint64 uSteamId );
void Net_CloseFakeUDPPorts( qboolean bClient );
void Steam_Activate( void );
void Steam_NotifyOfLevelChange( void );
void HPAK_CheckSize( char *pakname );
extern float scr_centertime_off;
qboolean PR_IsEmptyString( const char *s );
void TrimSpace( const char *source, char *dest );
void Host_Kick_f( void );
void Host_ClearSaveDirectory( void );
void Steam_ProcessInsecureLaunchParameters( void );
void SV_Shutdown( void );
extern cvar_t suitvolume;
void Steam_ClientRunFrame( void );
extern int g_iQuitCommandIssued;
extern bool bLowViolenceBuild;
void VID_WriteBuffer( const char *pFilename );
void S_PrintStats( void );
extern qboolean gfBackground;
extern qboolean cl_inmovie;
void CL_WriteMessageHistory( int starting_count, int cmd );
char *CopyString( char *in );
void NotifyDedicatedServerUI( const char *message );
void Steam_NotifyClientDisconnect( client_t *cl );
void Steam_Shutdown( void );
void CheckGore( void );
void Host_CheckConnectionFailure( void );
void Host_CheckDyanmicStructures( void );
void Host_ClearClients( qboolean bFramesOnly );
void Host_ComputeFPS( double frametime );
void Host_EndGame( char *message, ... );
qboolean Host_FilterTime( float time );
void Host_GetHostInfo( float *fps, int *nActive, int *unused, int *nMaxPlayers, char *pszMap );
void Host_InitLocal( void );
void Host_Speeds( double *time );
void Host_UpdateScreen( void );
void Host_UpdateSounds( void );
void Host_Version( void );
void Host_WriteCustomConfig( void );
void Info_WriteVars( FileHandle_t fp );
void Master_Heartbeat_f( void );
qboolean Master_IsLanGame( void );
void SV_ClearClientStates( void );
void _Host_Frame( float time );
void Host_WriteConfiguration( void );
void Steam_UpdateRichPresence( void );
extern uint32 g_nFakeIP;
extern uint16 g_arFakePorts[1];
void SV_CountProxies( int *proxies );
void SV_AllocPacketEntities( client_frame_t *frame );
qboolean SV_IsPlayerIndex( int index );
void SV_GatherStatistics( void );
void SV_User_f( void );
void SV_Users_f( void );
void SV_Localinfo_f( void );
void SV_Serverinfo_f( void );
void SV_FindModelNumbers( void );
void SV_DownloadingModules( void );
byte COM_BlockSequenceCRCByte( byte *base, int length, int sequence );
void SetMinMaxSize( edict_t *e, const float *min, const float *max, qboolean rotate );
void QueryClientCvarValue( const edict_t *player, const char *cvarName );
void QueryClientCvarValue2( const edict_t *player, const char *cvarName, int requestID );
uint64 ISteamGameServer_CreateUnauthenticatedUserConnection( void );
void R_MarkLeaves( void );
extern int r_visframecount;
extern mleaf_t *r_oldviewleaf;
int SV_ModelIndex( const char *name );
int SV_HashString( const char *string, int iBounds );
int SV_LookupSoundIndex( const char *sample );
void SV_BuildHashedSoundLookupTable( void );
void SV_AddSampleToHashedLookupTable( const char *pszSample, int iSampleIndex );
extern cvar_t sys_ticrate;
extern cvar_t sys_timescale;
extern cvar_t fps_max;
extern cvar_t host_killtime;
extern cvar_t sv_stats;
extern cvar_t fps_override;
extern qboolean g_bUsingInGameAdvertisements;
extern byte *host_colormap;
extern cvar_t host_framerate;
extern cvar_t pausable;
extern const char *g_InGameAdsAllowed[3];
void SeedRandomNumberGenerator( void );
int32 ran1( void );
float fran1( void );
int GetGameAppID( void );
extern edict_t **g_moved_edict;
extern vec3_t *g_moved_from;

// engine/sound.h
void S_Shutdown( void );
void S_StopAllSounds( qboolean clear );

#include "textures.h"

#include "unicode_strtools_c.h"

// engine/usermsg.h
int RegUserMsg( const char *pszName, int iSize );
extern UserMsg *sv_gpNewUserMsgs;
extern UserMsg *sv_gpUserMsgs;

// engine/vid.h
int VID_Init( word *palette );

// engine/view.h
extern byte texgammatable[256];
void V_Init( void );

// engine/voice.h
void Voice_RegisterCvars( void );
void Voice_Deinit( void );
qboolean Voice_IsRecording( void );
qboolean Voice_RecordStart( const char *pUncompressedFile, const char *pDecompressedFile, const char *pMicInputFile );
qboolean Voice_RecordStop( void );

// engine/wad.h
int W_LoadWadFile( char *filename );
void W_CleanupName( char *in, char *out );
void W_Shutdown( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SHARED_H
