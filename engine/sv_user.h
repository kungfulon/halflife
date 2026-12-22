#ifndef HL_ENGINE_SV_USER_H
#define HL_ENGINE_SV_USER_H

#include "server_internal.h"
#include "pm_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

void SV_AddLinksToPM( areanode_t *node, vec_t *origin );
void SV_AddLinksToPM_( areanode_t *node, float *pmove_mins, float *pmove_maxs );
float SV_CalcClientTime( client_t *cl );
void SV_CheckMovingGround( edict_t *player, float frametime );
void SV_ComputeLatency( client_t *cl );
void SV_ConvertPMTrace( trace_t *dest, pmtrace_t *src, edict_t *ent );
void SV_CopyEdictToPhysent( physent_t *pe, int e, edict_t *check );
void SV_EstablishTimeBase( client_t *cl, usercmd_t *cmds, int dropped, int numbackup, int numcmds );
qboolean SV_FileInConsistencyList( const char *filename, consistency_t **ppconsist );
entity_state_t *SV_FindEntInPack( int index, packet_entities_t *pack );
void SV_ForceFullClientsUpdate( void );
int SV_FullUpdate_Internal( void );
void SV_FullUpdate_f( void );
void SV_GetTrueMinMax( int player, float **fmin, float **fmax );
void SV_GetTrueOrigin( int player, vec_t *origin );
void SV_ParseConsistencyResponse( client_t *pSenderClient );
void SV_ParseCvarValue( client_t *cl );
void SV_ParseCvarValue2( client_t *cl );
void SV_ParseDelta( client_t *pSenderClient );
void SV_ParseMove( client_t *pSenderClient );
void SV_ParseStringCommand( client_t *pSenderClient );
void SV_ParseVoiceData( client_t *cl );
void SV_PlayerRunPreThink( edict_t *player, float time );
qboolean SV_PlayerRunThink( edict_t *ent, float frametime, double clienttimebase );
void SV_RestoreMove( client_t *host_client );
void SV_SendEnts_f( void );
qboolean SV_SetPlayer( int idnum );
void SV_SetupMove( client_t *host_client );
void SV_ShowServerinfo_f( void );
int SV_TransferConsistencyInfo( void );
int SV_UnlagCheckTeleport( vec_t *v1, vec_t *v2 );
int SV_ValidateClientCommand( char *pszCommand );
extern int giSkip;
extern qboolean nofind;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_USER_H
