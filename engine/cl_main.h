#ifndef HL_ENGINE_CL_MAIN_H
#define HL_ENGINE_CL_MAIN_H

#include "client.h"
#include "cl_servercache.h"

#ifdef __cplusplus
extern "C" {
#endif

void AddStartupTiming( const char *name );
void SetupStartupTimings( void );
void PrintStartupTimings( void );
void CL_CheckClientState( void );
void CL_UpdateSoundFade( void );
void CL_PingServers_f( void );
void CL_Slist_f( void );
void CL_PrintCachedServer( int slot );
void CL_AddToServerCache( server_cache_t *server );
void CL_ListCachedServers_f( void );
void CL_ParseServerList( void );
void CL_ParseBatchModList( void );
void CL_ParseBatchUserList( void );
int CL_GetFragmentSize( void *state );
void CL_ConnectClient( void );
int CL_ClientDllQuery( const char *s );
void CL_SendRcon( netadr_t *to, unsigned int challenge );
void CL_ServiceChallenge( void );
void CL_CreateResponse( netadr_t *to, const char *varname, const char *value );
void CL_ServiceGet( void );
void CL_Listen( char *address );
void CL_Listen_f( void );
void CL_Commentator_f( void );
qboolean IsFromConnectedServer( netadr_t adr );
void CL_ConnectionlessPacket( void );
qboolean CL_PrecacheResources( void );
void CL_MoveToOnHandList( resource_t *pResource );
const char *CL_CleanFileName( const char *filename );
void CL_RegisterCustomization( resource_t *resource );
void CL_ProcessFile( qboolean successfully_received, const char *filename );
int CL_GetMessage( void );
void CL_ReadPackets( void );
resource_t *CL_AddResource( resourcetype_t type, char *name, int size, qboolean bFatalIfMissing, int index );
void CL_CreateResourceList( void );
void CL_ClearCaches( void );
void CL_ClearClientState( void );
void CL_ClearState( qboolean bQuiet );
void CL_Disconnect( void );
void CL_Disconnect_f( void );
void CL_ShutDownClientStatic( void );
void CL_Retry_f( void );
char *CL_GetCDKeyHash( void );
void CL_ConnectTest( void );
void CL_SendConnectPacket( void );
void CL_CheckForResend( void );
void CL_Connect_f( void );
void CL_SignonReply( void );
void CL_PrintEntities_f( void );
void CL_TakeSnapshot_f( void );
void CL_StartMovie_f( void );
void CL_EndMovie_f( void );
void CL_Rcon_f( void );
void SetPal( int i );
dlight_t *CL_AllocDlight( int key );
dlight_t *CL_AllocElight( int key );
void CL_DecayLights( void );
void CL_ComputePacketLoss( void );
int CL_DriftInterpolationAmount( int goal );
void CL_ComputeClientInterpolationAmount( usercmd_t *cmd );
qboolean UserIsConnectedOnLoopback( void );
void CL_Move( void );
void CL_BeginUpload_f( void );
void CL_SendResourceListBlock( void );
void CL_HudMessage( const char *pMessage );
void CL_FullServerinfo_f( void );
void CL_Shutdown( void );
void CL_GameDir_f( void );
void CL_GetPlayerHulls( void );
void CL_Rate_f( void );
void GetPos( vec3_t *origin, vec3_t *angles );
void CL_SpecPos_f( void );
void CL_Init( void );
void CL_SendKeepaliveToServer( void );
void CL_KeepConnectionActive( void );
model_t *CL_GetModelByIndex( int index );
model_t *CL_GetWorldModel( void );
int CL_GetServerCount( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_MAIN_H
