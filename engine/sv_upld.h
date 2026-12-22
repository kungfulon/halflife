#ifndef HL_ENGINE_SV_UPLD_H
#define HL_ENGINE_SV_UPLD_H

#include "server_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean SV_CheckFile( sizebuf_t *msg, char *filename );
void SV_CreateCustomizationList( client_t *pHost );
void SV_Customization( client_t *pPlayer, resource_t *pResource, qboolean bSkipPlayer );
void SV_RegisterResources( void );
void SV_AddToResourceList( resource_t *pResource, resource_t *pList );
void SV_ClearResourceList( resource_t *pList );
void SV_RemoveFromResourceList( resource_t *pResource );
int SV_EstimateNeededResources( void );
qboolean SV_UploadComplete( client_t *cl );
void SV_BatchUploadRequest( client_t *cl );
qboolean SV_RequestMissingResources( void );
void SV_ParseResourceList( client_t *pSenderClient );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_UPLD_H
