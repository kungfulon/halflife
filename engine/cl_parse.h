#ifndef HL_ENGINE_CL_PARSE_H
#define HL_ENGINE_CL_PARSE_H

#include "client_api.h"
#include "usermsg.h"

#ifdef __cplusplus
extern "C" {
#endif

void CL_PlayerDropped( int nPlayerNumber );
cl_entity_t *CL_EntityNum( int num );
void AddNewUserMsg( void );
void DispatchUserMsg( int iMsg );
int DispatchDirectUserMsg( const char *pszName, int iSize, void *pBuf );
pfnUserMsgHook HookServerMsg( const char *pszName, pfnUserMsgHook pfn );
void CL_ShutDownUsrMessages( void );
void CL_Parse_Sound( void );
void CL_UpdateUserinfo( void );
qboolean CL_CheckFile( sizebuf_t *msg, char *filename );
void CL_ClearResourceList( resource_t *pList );
void CL_ClearResourceLists( void );
qboolean CL_CheckCRCs( char *pszMap );
void CL_PrecacheBSPModels( char *pfilename );
void CL_SendConsistencyInfo( sizebuf_t *msg );
void CL_RegisterResources( sizebuf_t *msg );
void CL_AddToResourceList( resource_t *pResource, resource_t *pList );
void CL_RemoveFromResourceList( resource_t *pResource );
int CL_EstimateNeededResources( void );
void CL_BatchResourceRequest( void );
void CL_StartResourceDownloading( char *pszMessage, qboolean bCustom );
void CL_ParseConsistencyInfo( void );
void CL_ParseResourceList( void );
void CL_ParseResourceLocation( void );
customization_t *CL_PlayerHasCustomization( int nPlayerNum, resourcetype_t type );
void CL_RemoveCustomization( int nPlayerNum, customization_t *pRemove );
void CL_ParseCustomization( void );
qboolean CL_RequestMissingResources( void );
void CL_DeallocateDynamicData( void );
void CL_ReallocateDynamicData( int nMaxClients );
void CL_CreateCustomizationList( void );
qboolean CL_CheckGameDirectory( char *gamedir );
int CL_BuildMapCycleListHints( char **hints, char *mapCycleMsg, char *firstMap );
void CL_ParseServerInfo( void );
void CL_ParseListen( void );
void CL_ParseBaseline( void );
void CL_ParseStatic( void );
void CL_ParseStaticSound( void );
void CL_ParseMovevars( void );
void CL_ParseSoundFade( void );
void CL_Parse_DeltaDescription( void );
void CL_Restore( const char *fileName );
void CL_DumpMessageLoad_f( void );
void CL_TransferMessageData( void );
void CL_ResetFrame( frame_t *frame );
char *CL_MsgInfo( int cmd );
void CL_WriteErrorMessage( int starting_count, int current_count, sizebuf_t *msg );
void CL_WriteMessageHistory( int starting_count, int cmd );
void CL_ParseServerMessage( qboolean normal_message );
void CL_ParseHLTV( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_PARSE_H
