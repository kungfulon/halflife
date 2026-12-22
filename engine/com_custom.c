#include "quakedef.h"

qboolean CustomDecal_Init( struct cachewad_s *wad, void *raw, int nFileSize, int playernum );

void COM_ClearCustomizationList( customization_t *pHead, qboolean bCleanDecals )
{
	customization_t *pNext, *pCurrent;
	int i;

	for ( pCurrent = pHead->pNext; pCurrent; pCurrent = pNext )
	{
		pNext = pCurrent->pNext;
		if ( pCurrent->bInUse && pCurrent->pBuffer )
			Mem_Free( pCurrent->pBuffer );

		if ( pCurrent->bInUse && pCurrent->pInfo )
		{
			if ( pCurrent->resource.type == t_decal )
			{
				cachewad_t *pWad;
				cacheentry_t *pic;
				if ( bCleanDecals && cls.state == ca_active )
					R_DecalRemoveAll( -1 - pCurrent->resource.playernum );

				pWad = (cachewad_t *)pCurrent->pInfo;
				Mem_Free( pWad->lumps );
				for ( i = 0, pic = pWad->cache; i < pWad->cacheCount; i++, pic++ )
				{
					if ( Cache_Check( &pic->cache ) )
						Cache_Free( &pic->cache );
				}
				Mem_Free( pWad->name );
				Mem_Free( pWad->cache );
			}
			Mem_Free( pCurrent->pInfo );
		}
		Mem_Free( pCurrent );
	}
	pHead->pNext = NULL;
}

qboolean COM_CreateCustomization( customization_t *pListHead, resource_t *pResource, int playernumber,
	int flags, customization_t **pCustomization, int *nLumps )
{
	customization_t *pCust;
	qboolean bError = false;

	if ( pCustomization )
		*pCustomization = NULL;

	pCust = (customization_t *)Mem_ZeroMalloc( sizeof(customization_t) );
	pCust->resource = *pResource;
	if ( pResource->nDownloadSize <= 0 )
		bError = true;
	else
	{
		pCust->bInUse = true;
		if ( !( flags & FCUST_FROMHPAK ) )
			pCust->pBuffer = COM_LoadFile( pResource->szFileName, 5, NULL );
		else if ( !HPAK_GetDataPointer( "custom.hpk", pResource, (byte **)&pCust->pBuffer, NULL ) )
		{
			bError = true;
			goto done;
		}

		if ( ( pCust->resource.ucFlags & RES_CUSTOM ) && pCust->resource.type == t_decal )
		{
			void *pNewBuffer = NULL;
			cachewad_t *pWad;

			pCust->resource.playernum = playernumber;
			if ( !CustomDecal_Validate( pCust->pBuffer, pResource->nDownloadSize ) )
			{
				bError = true;
				goto done;
			}
			if ( !( flags & FCUST_IGNOREINIT ) )
			{
				pCust->pInfo = Mem_ZeroMalloc( sizeof( cachewad_t ) );
				pWad = (cachewad_t *)pCust->pInfo;
				if ( pResource->nDownloadSize < 1024 || pResource->nDownloadSize > 20480 )
				{
					bError = true;
					goto done;
				}

				bError = !CustomDecal_Init( pWad, pCust->pBuffer, pResource->nDownloadSize, playernumber );
				if ( bError )
					goto done;
				if ( pWad->lumpCount <= 0 )
				{
					bError = true;
					goto done;
				}

				if ( nLumps )
					*nLumps = pWad->lumpCount;
				pCust->bTranslated = true;
				pCust->nUserData1 = 0;
				pCust->nUserData2 = pWad->lumpCount;
				if ( flags & FCUST_WIPEDATA )
				{
					Mem_Free( pWad->name );
					Mem_Free( pWad->cache );
					Mem_Free( pWad->lumps );
					Mem_Free( pCust->pInfo );
					pCust->pInfo = NULL;
				}
			}
		}
	}

done:
	if ( !bError )
	{
		if ( pCustomization )
			*pCustomization = pCust;
		pCust->pNext = pListHead->pNext;
		pListHead->pNext = pCust;
	}
	else
	{
		if ( pCust->pBuffer )
			Mem_Free( pCust->pBuffer );
		if ( pCust->pInfo )
			Mem_Free( pCust->pInfo );
		Mem_Free( pCust );
	}
	return !bError;
}

int COM_SizeofResourceList( resource_t *pList, resourceinfo_t *ri )
{
	resource_t *p;
	int nSize = 0;
	Q_memset( ri, 0, sizeof(*ri) );
	for ( p = pList->pNext; p != pList; p = p->pNext )
	{
		nSize += p->nDownloadSize;
		if ( p->type == t_model && p->nIndex == 1 )
			ri->info[t_world].size += p->nDownloadSize;
		else if ( p->type < 8 )
			ri->info[p->type].size += p->nDownloadSize;
	}
	return nSize;
}
