#include "quakedef.h"

cvar_t sv_uploadinterval = { "sv_uploadinterval", "1.0" };

qboolean SV_CheckFile( sizebuf_t *msg, char *filename )
{
	resource_t p;

	Q_memset( &p, 0, sizeof( p ) );
	if ( Q_strlen( filename ) == 36 && !Q_strnicmp( filename, "!MD5", 4 ) )
	{
		COM_HexConvert( filename + 4, 32, p.rgucMD5_hash );
		if ( HPAK_GetDataPointer( "custom.hpk", &p, NULL, NULL ) )
			return true;
	}

	if ( !sv_allow_upload.value )
		return true;

	MSG_WriteByte( msg, svc_stufftext );
	MSG_WriteString( msg, va( "upload \"!MD5%s\"\n", MD5_Print( p.rgucMD5_hash ) ) );
	return false;
}

void SV_ClearResourceLists( client_t *cl )
{
	if ( !cl )
		Sys_Error( "SV_ClearResourceLists with NULL client!" );

	SV_ClearResourceList( &cl->resourcesneeded );
	SV_ClearResourceList( &cl->resourcesonhand );
}

void SV_CreateCustomizationList( client_t *pHost )
{
	resource_t *pResource;

	pHost->customdata.pNext = NULL;
	for ( pResource = pHost->resourcesonhand.pNext; pResource != &pHost->resourcesonhand; pResource = pResource->pNext )
	{
		customization_t *pList;
		qboolean bFound = false;
		for ( pList = pHost->customdata.pNext; pList; pList = pList->pNext )
		{
			if ( !Q_memcmp( pList->resource.rgucMD5_hash, pResource->rgucMD5_hash, 16 ) )
			{
				bFound = true;
				break;
			}
		}

		if ( bFound )
		{
			Con_DPrintf( "SV_CreateCustomization list, ignoring dup. resource for player %s\n", pHost->name );
		}
		else
		{
			customization_t *pCust;
			qboolean bNoError;
			int nLumps = 0;
			bNoError = COM_CreateCustomization( &pHost->customdata, pResource, -1, FCUST_FROMHPAK | FCUST_WIPEDATA, &pCust, &nLumps );
			if ( bNoError )
			{
				pCust->nUserData2 = nLumps;
				gEntityInterface.pfnPlayerCustomization( pHost->edict, pCust );
			}
			else if ( sv_allow_upload.value )
				Con_Printf( "Ignoring invalid custom decal from %s\n", pHost->name );
			else
				Con_Printf( "Ignoring custom decal from %s\n", pHost->name );
		}
	}
}

void SV_Customization( client_t *pPlayer, resource_t *pResource, qboolean bSkipPlayer )
{
	int i, nPlayerNumber = -1;

	for ( i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++ )
	{
		if ( host_client != pPlayer )
			continue;
		nPlayerNumber = i;
		break;
	}

	if ( nPlayerNumber == -1 )
	{
		Sys_Error( "Couldn't find player index for customization." );
		return;
	}

	for ( i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++ )
	{
		if ( ( !host_client->active && !host_client->spawned ) || host_client->fakeclient )
			continue;
		if ( host_client == pPlayer && bSkipPlayer )
			continue;

		MSG_WriteByte( &host_client->netchan.message, svc_customization );
		MSG_WriteByte( &host_client->netchan.message, nPlayerNumber );
		MSG_WriteByte( &host_client->netchan.message, pResource->type );
		MSG_WriteString( &host_client->netchan.message, pResource->szFileName );
		MSG_WriteShort( &host_client->netchan.message, pResource->nIndex );
		MSG_WriteLong( &host_client->netchan.message, pResource->nDownloadSize );
		MSG_WriteByte( &host_client->netchan.message, pResource->ucFlags );
		if ( pResource->ucFlags & RES_CUSTOM )
			SZ_Write( &host_client->netchan.message, pResource->rgucMD5_hash, 16 );
	}
}

void SV_RegisterResources( void )
{
	resource_t *pResource;
	client_t *pHost = host_client;

	host_client->uploading = false;
	for ( pResource = pHost->resourcesonhand.pNext; pResource != &pHost->resourcesonhand; pResource = pResource->pNext )
	{
		SV_CreateCustomizationList( pHost );
		SV_Customization( pHost, pResource, true );
	}

	host_client = pHost;
}

void SV_MoveToOnHandList( resource_t *pResource )
{
	if ( !pResource )
	{
		Con_DPrintf( "Null resource passed to SV_MoveToOnHandList\n" );
		return;
	}

	SV_RemoveFromResourceList( pResource );
	SV_AddToResourceList( pResource, &host_client->resourcesonhand );
}

void SV_AddToResourceList( resource_t *pResource, resource_t *pList )
{
	if ( pResource->pPrev || pResource->pNext )
	{
		Con_Printf( "Resource already linked\n" );
		return;
	}
	pResource->pPrev = pList->pPrev;
	pList->pPrev->pNext = pResource;
	pList->pPrev = pResource;
	pResource->pNext = pList;
}

void SV_ClearResourceList( resource_t *pList )
{
	resource_t *p, *n;

	for ( p = pList->pNext; p && p != pList; p = n )
	{
		n = p->pNext;
		SV_RemoveFromResourceList( p );
		Mem_Free( p );
	}
	pList->pPrev = pList;
	pList->pNext = pList;
}

void SV_RemoveFromResourceList( resource_t *pResource )
{
	pResource->pPrev->pNext = pResource->pNext;
	pResource->pNext->pPrev = pResource->pPrev;
	pResource->pPrev = NULL;
	pResource->pNext = NULL;
}

int SV_EstimateNeededResources( void )
{
	resource_t *p;
	int missing = 0, size;

	for ( p = host_client->resourcesneeded.pNext; p != &host_client->resourcesneeded; p = p->pNext )
	{
		size = 0;
		if ( p->type == t_decal && !HPAK_ResourceForHash( "custom.hpk", p->rgucMD5_hash, NULL ) )
			size = p->nDownloadSize;
		if ( size )
		{
			p->ucFlags |= RES_WASMISSING;
			missing += size;
		}
	}
	return missing;
}

void SV_RequestMissingResourcesFromClients( void )
{
	int i;

	for ( i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++ )
	{
		if ( !host_client->active && !host_client->spawned )
			continue;

		while ( SV_RequestMissingResources() )
			;
	}
}

qboolean SV_UploadComplete( client_t *cl )
{
	if ( cl->resourcesneeded.pNext != &cl->resourcesneeded )
		return false;

	SV_RegisterResources();
	SV_PropagateCustomizations();

	if ( sv_allow_upload.value )
		Con_DPrintf( "Custom resource propagation complete.\n" );
	cl->uploaddoneregistering = true;
	return true;
}

void SV_BatchUploadRequest( client_t *cl )
{
	resource_t *p, *n;
	char filename[260];

	for ( p = cl->resourcesneeded.pNext; p != &cl->resourcesneeded; p = n )
	{
		n = p->pNext;

		if ( !( p->ucFlags & RES_WASMISSING ) )
		{
			SV_MoveToOnHandList( p );
			continue;
		}

		if ( p->type == t_decal )
		{
			if ( !( p->ucFlags & RES_CUSTOM ) )
			{
				Con_Printf( "Non customization in upload queue!\n" );
				SV_MoveToOnHandList( p );
				continue;
			}

			snprintf( filename, sizeof( filename ), "!MD5%s", MD5_Print( p->rgucMD5_hash ) );
			if ( SV_CheckFile( &cl->netchan.message, filename ) )
				SV_MoveToOnHandList( p );
		}
	}
}

qboolean SV_RequestMissingResources( void )
{
	if ( !host_client->uploading || host_client->uploaddoneregistering )
		return false;

	SV_UploadComplete( host_client );
	return false;
}

void SV_ParseResourceList( client_t *pSenderClient )
{
	int i, total, totalsize;
	resource_t *resource;
	resourceinfo_t ri;
	int maxupload;

	total = MSG_ReadShort();
	if ( sv_max_upload_count.value > 0 )
	{
		total = total > (int)sv_max_upload_count.value ? (int)sv_max_upload_count.value : ( total < 0 ? 0 : total );
	}

	SV_ClearResourceList( &host_client->resourcesneeded );
	SV_ClearResourceList( &host_client->resourcesonhand );

	maxupload = sv_max_upload.value > 0 ? (int)( sv_max_upload.value * ( 1024 * 1024 ) ) : 1024 * 1024 * 1024;

	for ( i = 0; i < total; i++ )
	{
		resource = (resource_t *)Mem_ZeroMalloc( sizeof( resource_t ) );

		Q_strncpy( resource->szFileName, MSG_ReadString(), sizeof( resource->szFileName ) - 1 );
		resource->szFileName[sizeof( resource->szFileName ) - 1] = 0;

		resource->type = MSG_ReadByte();
		resource->nIndex = MSG_ReadShort();
		resource->nDownloadSize = MSG_ReadLong();
		resource->ucFlags = MSG_ReadByte();
		resource->pPrev = resource->pNext = NULL;

		resource->ucFlags &= ~RES_WASMISSING;

		if ( resource->ucFlags & RES_CUSTOM )
			MSG_ReadBuf( 16, resource->rgucMD5_hash );

		SV_AddToResourceList( resource, &host_client->resourcesneeded );
		if ( msg_badread )
		{
			SV_ClearResourceList( &host_client->resourcesneeded );
			SV_ClearResourceList( &host_client->resourcesonhand );
			return;
		}

		if ( resource->type > t_world || resource->nDownloadSize < 0 || resource->nDownloadSize > maxupload )
		{
			SV_ClearResourceList( &host_client->resourcesneeded );
			SV_ClearResourceList( &host_client->resourcesonhand );
			return;
		}
	}

	if ( sv_allow_upload.value )
		Con_DPrintf( "Verifying and uploading resources...\n" );

	totalsize = COM_SizeofResourceList( &host_client->resourcesneeded, &ri );
	if ( totalsize != 0 )
	{
		int bytestodownload;

		Con_DPrintf( "Custom resources total %.2fK\n", (float)totalsize / 1024.0 );
		if ( ri.info[t_model].size )
			Con_DPrintf( "  Models:  %.2fK\n", (float)ri.info[t_model].size / 1024.0 );
		if ( ri.info[t_sound].size )
			Con_DPrintf( "  Sounds:  %.2fK\n", (float)ri.info[t_sound].size / 1024.0 );
		if ( ri.info[t_decal].size )
			Con_DPrintf( "  Decals:  %.2fK\n", (float)ri.info[t_decal].size / 1024.0 );
		if ( ri.info[t_skin].size )
			Con_DPrintf( "  Skins :  %.2fK\n", (float)ri.info[t_skin].size / 1024.0 );
		if ( ri.info[t_generic].size )
			Con_DPrintf( "  Generic :  %.2fK\n", (float)ri.info[t_generic].size / 1024.0 );
		if ( ri.info[t_eventscript].size )
			Con_DPrintf( "  Events  :  %.2fK\n", (float)ri.info[t_eventscript].size / 1024.0 );
		Con_DPrintf( "----------------------\n" );

		bytestodownload = SV_EstimateNeededResources();
		if ( bytestodownload > maxupload )
		{
			SV_ClearResourceList( &host_client->resourcesneeded );
			SV_ClearResourceList( &host_client->resourcesonhand );
			return;
		}

		if ( bytestodownload <= 1024 )
			Con_DPrintf( "Resources to request: %i bytes\n", bytestodownload );
		else
			Con_DPrintf( "Resources to request: %.2fK\n", (float)bytestodownload / 1024.0 );
	}

	host_client->uploading = true;
	host_client->uploaddoneregistering = false;
	SV_BatchUploadRequest( host_client );
}
