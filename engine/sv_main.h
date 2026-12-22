#ifndef HL_ENGINE_SV_MAIN_H
#define HL_ENGINE_SV_MAIN_H

#include "server_internal.h"
#include "filter.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean BIsValveGame( void );
qboolean CheckChallengeNr( netadr_t *adr, int nChallengeValue );
int GetChallengeNr( netadr_t *adr );
void ReplyServerChallenge( netadr_t *adr );
qboolean RequireValidChallenge( netadr_t *adr );
int SVC_GameDllQuery( const char *s );
void SVC_GetChallenge( void );
void SVC_Info( qboolean bDetailed );
void SVC_InfoString( void );
void SVC_Ping( void );
void SVC_PlayerInfo( void );
void SVC_RuleInfo( void );
void SVC_ServiceChallenge( void );
void SV_AddFailedRcon( netadr_t *adr );
void SV_AddIP_f( void );
void SV_AddResource( resourcetype_t type, char *name, int size, unsigned char flags, int index );
void SV_AddToFatPAS( vec_t *org, mnode_t *node );
void SV_AddToFatPVS( vec_t *org, mnode_t *node );
void SV_BanId_f( void );
void SV_BeginFileDownload_f( void );
void SV_BeginRedirect( redirect_t rd, netadr_t *addr );
void SV_BuildReconnect( sizebuf_t *msg );
int SV_CheckChallenge( netadr_t *adr, int nChallengeValue );
void SV_CheckCmdTimes( void );
int SV_CheckForDuplicateNames( char *userinfo, qboolean bIsReconnecting, int nExcludeSlot );
int SV_CheckForDuplicateSteamID( client_t *client );
int SV_CheckIPConnectionReuse( netadr_t *adr );
int SV_CheckIPRestrictions( netadr_t *adr, int nAuthProtocol );
int SV_CheckKeyInfo( netadr_t *adr, char *protinfo, unsigned short *port, int *pAuthProtocol, char *pszRaw, int nRawSize, char *cdkey );
void SV_CheckMapDifferences( void );
int SV_CheckProtocol( netadr_t *adr, int nProtocol );
void SV_CheckRate( client_t *cl );
qboolean SV_CheckRconFailure( netadr_t *adr );
void SV_CheckTimeouts( void );
void SV_CheckUpdateRate( double *rate );
int SV_CheckUserInfo( netadr_t *adr, char *userinfo, qboolean bIsReconnecting, int nReconnectSlot, char *name );
void SV_CleanupEnts( void );
qboolean SV_CompareUserID( USERID_t *id1, USERID_t *id2 );
void SV_ConnectClient( void );
void SV_ConnectionlessPacket( void );
void SV_CreateBaseline( void );
void SV_CreateGenericResources( void );
int SV_CreatePacketEntities( sv_delta_t type, client_t *client, packet_entities_t *to, sizebuf_t *msg );
void SV_CreateResourceList( void );
void SV_Drop_f( void );
void SV_EmitEvents( client_t *cl, packet_entities_t *pack, sizebuf_t *msg );
void SV_EmitPacketEntities( client_t *client, packet_entities_t *to, sizebuf_t *msg );
void SV_EmitPings( client_t *client, sizebuf_t *msg );
void SV_EndRedirect( void );
void SV_FailDownload( char *filename );
qboolean SV_FilterPacket( void );
qboolean SV_FilterUser( USERID_t *userid );
int SV_FindBestBaseline( int index, entity_state_t **baseline, entity_state_t *to, int num, qboolean custom );
int SV_FindEmptySlot( netadr_t *adr, int *pslot, client_t **ppClient );
int SV_FinishCertificateCheck( netadr_t *adr, int nAuthProtocol, char *szRawCertificate, char *userinfo );
void SV_FlushRedirect( void );
int SV_GetFragmentSize( void *state );
int SV_GetFakeClientCount( void );
qboolean SV_GetModInfo( char *pszInfo, char *pszDL, int *version, int *size, qboolean *svonly, qboolean *cldll, char *pszHLVersion );
void SV_GetNetInfo( client_t *client, int *ping, int *packet_loss );
void SV_HandleRconPacket( void );
qboolean SV_HasEventsInQueue( client_t *client );
void SV_InitDeltas( void );
void SV_InvokeCallback( void );
qboolean SV_IsSimulating( void );
void SV_KickPlayer( int nPlayerSlot, int nReason );
void SV_ListIP_f( void );
void SV_ListId_f( void );
void SV_New_f( void );
void SV_ProcessFile( client_t *cl, char *filename );
void SV_QueryMovevarsChanged( void );
void SV_Rcon( netadr_t *net_from );
int SV_Rcon_Validate( void );
void SV_ReadPackets( void );
void SV_ReallocateDynamicData( void );
void SV_ReconnectAllClients( void );
void SV_RegisterDelta( char *name, char *loadfile );
void SV_RejectConnection( netadr_t *adr, char *fmt, ... );
void SV_RejectConnectionForPassword( netadr_t *adr );
void SV_RemoveIP_f( void );
void SV_RemoveId_f( void );
void SV_ResetRcon_f( void );
void SV_RunMapChangeConfig( char *pszLevel );
void SV_SendBan( void );
qboolean SV_SendClientDatagram( client_t *client );
void SV_SendClientMessages( void );
void SV_SendRes_f( void );
void SV_SendResources( sizebuf_t *msg );
void SV_SendServerinfo( sizebuf_t *msg, client_t *client );
void SV_SendUserReg( sizebuf_t *msg );
void SV_SetCallback( int num, qboolean remove, qboolean custom, int *numbase, qboolean full, int offset );
void SV_SetMoveVars( void );
void SV_SetNewInfo( int newblindex );
qboolean SV_ShouldUpdatePing( client_t *client );
void SV_Spawn_f( void );
USERID_t *SV_StringToUserID( const char *str );
void SV_UpdateToReliableMessages( void );
void SV_WriteClientdataToMessage( client_t *client, sizebuf_t *msg );
void SV_WriteDeltaDescriptionsToClient( sizebuf_t *msg );
void SV_WriteDeltaHeader( int num, qboolean remove, qboolean custom, int *numbase, qboolean newbl, int newblindex, qboolean full, int offset );
void SV_WriteEntitiesToClient( client_t *client, sizebuf_t *msg );
void SV_WriteIP_f( void );
void SV_WriteId_f( void );
void SV_WriteMovevarsToClient( sizebuf_t *message );
void SV_WriteSpawn( sizebuf_t *msg );
void SV_WriteVoiceCodec( sizebuf_t *pBuf );
qboolean StringToFilter( char *s, ipfilter_t *f );
void TRACE_DELTA( char *fmt, ... );
qboolean ValidChallenge( netadr_t *adr, int challengeNr );
qboolean ValidInfoChallenge( netadr_t *adr, const char *nugget );
extern qboolean g_bOutOfDateRestart;
extern int g_userid;
extern char *gNullString;
extern int num_servers;
extern int gPacketSuppressed;
extern char localmodels[512][5];
extern ipfilter_t ipfilters[32768];
extern int numipfilters;
extern userfilter_t userfilters[32768];
extern int numuserfilters;
extern int sv_playermodel;
extern int player_datacounts[32];
extern char outputbuf[1400];
extern netadr_t sv_redirectto;
extern int fatbytes;
extern byte fatpvs[1024];
extern int fatpasbytes;
extern byte fatpas[1024];
extern int g_bCS_CZ_Flags_Initialized;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_MAIN_H
