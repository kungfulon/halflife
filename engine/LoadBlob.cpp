#include "quakedef.h"
#include "FileSystem.h"
#include <dlfcn.h>

extern IFileSystem *g_pFileSystem;

typedef void (*FTYPE)( void * );

extern "C" char FIsBlob( const char *pstFileName )
{
	return 0;
}

void *NLoadBlobFile( const char *pstFileName, BlobFootprint_t *pblobfootprint, void *pv, char fLoadAsDll )
{
	void *nRet = NULL;
	if ( fLoadAsDll )
	{
		char rgchNew[2048];
		strcpy( rgchNew, pstFileName );

		char rgchLocalPath[2048];
		g_pFileSystem->GetLocalPath( rgchNew, rgchLocalPath, sizeof( rgchLocalPath ) );
		int32 hmoduleT = (int32)FS_LoadLibrary( rgchLocalPath );
		pblobfootprint->m_hDll = hmoduleT;
		if ( hmoduleT )
		{
			FTYPE pfF = (FTYPE)dlsym( (void *)hmoduleT, "F" );
			if ( pfF )
			{
				pfF( pv );
				nRet = (void *)hmoduleT;
			}
			else
			{
				dlclose( (void *)hmoduleT );
				return NULL;
			}
		}
	}
	return nRet;
}

void FreeBlob( BlobFootprint_t *pblobfootprint )
{
	if ( pblobfootprint->m_hDll )
		dlclose( (void *)pblobfootprint->m_hDll );
}
