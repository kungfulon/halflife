#include "BaseFileSystem.h"
#include "../../common/compiler.h"
#include "characterset.h"
#include HLSDK_ALLOCA_HEADER
#include <time.h>

float g_flDummyFloat = 1.0f;

CBaseFileSystem *CBaseFileSystem::s_pFileSystem;

static const char *COM_FileExtension( const char *in )
{
	static char exten[8];
	int i;

	while ( *in && *in != '.' )
		in++;
	if ( !*in )
		return "";

	in++;
	for ( i = 0; i < 7 && *in; i++, in++ )
		exten[i] = *in;
	exten[i] = 0;

	return exten;
}

static const char *COM_LastFileExtension( const char *in )
{
	const char *cur;
	int i = -1;
	if ( !in )
		return "";

	for ( cur = in; *cur; cur++ )
	{
		if ( *cur == '.' )
			i = cur - in;
	}

	if ( i < 0 )
		return "";

	return COM_FileExtension( in + i );
}

CBaseFileSystem *BaseFileSystem()
{
	return CBaseFileSystem::s_pFileSystem;
}

CBaseFileSystem::CBaseFileSystem()
{
	s_pFileSystem = this;
	m_fwLevel = FILESYSTEM_WARNING_REPORTUNCLOSED;
	m_pfnWarning = NULL;
	m_nOpenCount = 0;
}

CBaseFileSystem::~CBaseFileSystem()
{
}

void CBaseFileSystem::Mount()
{
	g_flDummyFloat *= 2;
}

void CBaseFileSystem::Unmount()
{
}

void CBaseFileSystem::CreateDirHierarchy( const char *path, const char *pathID )
{
	CSearchPath *searchPath = GetWritePath( pathID );

	int len = strlen( path ) + strlen( searchPath->m_Path.String() ) + 1;
	char *buf = (char *)_alloca( len + 1 );
	strcpy( buf, searchPath->m_Path.String() );
	strcat( buf, path );
	FixSlashes( buf );

	char *s = buf;
	char *end = buf + len;
	while ( s < end )
	{
		if ( *s == '/' )
		{
			*s = 0;
			mkdir( buf, 0744 );
			*s = '/';
		}
		s++;
	}
	mkdir( buf, 0744 );
}

void CBaseFileSystem::PrintOpenedFiles()
{
	Trace_DumpUnclosedFiles();
}

bool CBaseFileSystem::GetCurrentDirectory( char *pDirectory, int maxlen )
{
	if ( !getcwd( pDirectory, maxlen ) )
		return false;

	FixSlashes( pDirectory );
	int len = strlen( pDirectory );
	if ( pDirectory[len-1] == '/' )
		pDirectory[len-1] = 0;

	return true;
}

void CBaseFileSystem::AddSearchPathNoWrite( const char *pPath, const char *pathID )
{
	AddSearchPathInternal( pPath, pathID, false );
}

void CBaseFileSystem::AddSearchPath( const char *pPath, const char *pathID )
{
	AddSearchPathInternal( pPath, pathID, true );
}

void CBaseFileSystem::AddSearchPathInternal( const char *pPath, const char *pathID, bool bAllowWrite )
{
	if ( strstr( pPath, ".bsp" ) )
	{
		return;
	}

	const size_t NewPathSize = MAX_PATH + 2;
	char *newPath = (char *)_alloca( NewPathSize );

	if ( !pPath || pPath[0] != '/' )
	{
		GetCurrentDirectory( newPath, MAX_PATH );
		FixPath( newPath );
		if ( strcmp( pPath, "." ) )
		{
			strncat( newPath, pPath, NewPathSize );
			newPath[NewPathSize-1] = 0;
		}
	}
	else
	{
		strncpy( newPath, pPath, NewPathSize );
		newPath[NewPathSize-1] = 0;
	}
	FixPath( newPath );

	CUtlSymbol pathSymbol( newPath );
	CUtlSymbol pathIDSymbol( pathID );

	for ( int i = 0; i < m_SearchPaths.Count(); i++ )
	{
		CSearchPath &sp = m_SearchPaths[i];
		if ( sp.m_Path == pathSymbol && sp.m_PathID == pathIDSymbol )
			return;
	}

	int newIndex = m_SearchPaths.AddToTail();
	CSearchPath &sp = m_SearchPaths[newIndex];
	sp.m_Path = pathSymbol;
	sp.m_PathID = pathIDSymbol;
	sp.m_bAllowWrite = bAllowWrite;

	AddPackFiles( newPath );
}

bool CBaseFileSystem::RemoveSearchPath( const char *pPath )
{
	// Shipped allocation assumes that pPath already includes the root.
	char *newPath = (char *)_alloca( strlen( pPath ) + 2 );

	if ( !pPath || pPath[0] != '/' )
	{
		GetCurrentDirectory( newPath, MAX_PATH );
		FixPath( newPath );
		if ( strcmp( pPath, "." ) )
			strcat( newPath, pPath );
	}
	else
	{
		strcpy( newPath, pPath );
	}

	FixPath( newPath );

	CUtlSymbol lookup( newPath );

	bool bret = false;
	for ( int i = m_SearchPaths.Count() - 1; i >= 0; i-- )
	{
		if ( lookup == m_SearchPaths[i].m_Path )
		{
			m_SearchPaths.Remove( i );
			bret = true;
		}
	}
	return bret;
}

CBaseFileSystem::CSearchPath *CBaseFileSystem::GetWritePath( const char *pathID )
{
	int iPath = 0;
	CSearchPath *searchPath = &m_SearchPaths[iPath];
	while ( searchPath && iPath < m_SearchPaths.Count() && !searchPath->m_bAllowWrite )
	{
		searchPath = &m_SearchPaths[++iPath];
	}

	if ( pathID )
	{
		CUtlSymbol lookup( pathID );
		for ( int i = 0; i < m_SearchPaths.Count(); i++ )
		{
			if ( m_SearchPaths[i].m_PathID == lookup )
				return &m_SearchPaths[i];
		}
	}

	return searchPath;
}

bool CBaseFileSystem::IsDirectory( const char *pFileName )
{
	struct stat buf;
	int i;
	for ( i = 0; i < m_SearchPaths.Count(); i++ )
	{
		CSearchPath *sp = &m_SearchPaths[i];
		if ( sp->m_bIsPackFile )
			continue;

		char *pTmpFileName = (char *)_alloca( strlen( sp->m_Path.String() ) + strlen( pFileName ) + 1 );
		strcpy( pTmpFileName, m_SearchPaths[i].m_Path.String() );
		strcat( pTmpFileName, pFileName );
		FixSlashes( pTmpFileName );

		if ( FS_stat( pTmpFileName, &buf ) != -1 && ( buf.st_mode & S_IFDIR ) )
			return true;
	}
	return false;
}

FileHandle_t CBaseFileSystem::FindFile( const CSearchPath *path, const char *pFileName, const char *pOptions, bool bFromCache )
{
	if ( path->m_bIsPackFile )
	{
		CPackFileEntry search;
		char *temp = (char *)_alloca( strlen( pFileName ) + 1 );
		strcpy( temp, pFileName );
		strlwr( temp );
		FixSlashes( temp );
		search.m_Name = temp;

		int searchresult = path->m_PackFiles.Find( search );
		if ( searchresult != path->m_PackFiles.InvalidIndex() )
		{
			CPackFileEntry result = path->m_PackFiles[searchresult];
			FS_fseek( path->m_hPackFile->m_pFile, path->m_hPackFile->m_nStartOffset + result.m_nPosition, SEEK_SET );

			CFileHandle *fh = new CFileHandle;
			fh->m_pFile = path->m_hPackFile->m_pFile;
			fh->m_nStartOffset = result.m_nPosition;
			fh->m_nLength = result.m_nLength;
			fh->m_nFileTime = path->m_lPackFileTime;
			fh->m_nModificationTime = path->m_lPackFileTime;
			fh->m_bPack = true;
			return fh;
		}
		return FILESYSTEM_INVALID_HANDLE;
	}

	bool bWrite = false;
	if ( strchr( pOptions, 'w' ) || strchr( pOptions, '+' ) )
		bWrite = true;

	if ( bWrite && !path->m_bAllowWrite )
		return FILESYSTEM_INVALID_HANDLE;

	char *pTmpFileName = (char *)_alloca( strlen( path->m_Path.String() ) + strlen( pFileName ) + 1 );
	strcpy( pTmpFileName, path->m_Path.String() );
	strcat( pTmpFileName, pFileName );
	FixSlashes( pTmpFileName );

	FILE *fp = Trace_FOpen( pTmpFileName, pOptions, bFromCache );
	if ( fp )
	{
		CFileHandle *fh = new CFileHandle;
		fh->m_pFile = fp;

		struct stat buf;
		int sr = FS_stat( pTmpFileName, &buf );
		if ( sr == -1 )
		{
			Warning( (FileWarningLevel_t)-1, "_stat on file %s which appeared to exist failed!!!\n", pTmpFileName );
		}
		// As in the original, stat failure warns and still consumes buf.
		fh->m_nFileTime = buf.st_mtime;
		fh->m_nModificationTime = buf.st_mtime;
		if ( fh->m_nFileTime < buf.st_ctime )
		{
			fh->m_nFileTime = buf.st_ctime;
		}
		fh->m_nLength = buf.st_size;
		fh->m_nStartOffset = 0;
		return fh;
	}
	return FILESYSTEM_INVALID_HANDLE;
}

bool CBaseFileSystem::FileExists( const char *pFileName )
{
	for ( int i = 0; i < m_SearchPaths.Count(); i++ )
	{
		int size = FastFindFileSize( &m_SearchPaths[i], pFileName );
		if ( size != -1 )
			return true;
	}
	return false;
}

FileHandle_t CBaseFileSystem::Open( const char *pFileName, const char *pOptions, const char *pathID )
{
	if ( strchr( pOptions, 'r' ) && !strchr( pOptions, '+' ) )
	{
		CUtlSymbol lookup;
		if ( pathID )
		{
			lookup = pathID;
		}

		for ( int i = 0; i < m_SearchPaths.Count(); i++ )
		{
			if ( pathID && !( m_SearchPaths[i].m_PathID == lookup ) )
				continue;

			FileHandle_t filehandle = FindFile( &m_SearchPaths[i], pFileName, pOptions );
			if ( filehandle )
				return filehandle;
		}
		return FILESYSTEM_INVALID_HANDLE;
	}

	CSearchPath *searchPath = GetWritePath( pathID );
	char *pTmpFileName = (char *)_alloca( strlen( searchPath->m_Path.String() ) + strlen( pFileName ) + 2 );
	strcpy( pTmpFileName, searchPath->m_Path.String() );
	strcat( pTmpFileName, pFileName );
	FixSlashes( pTmpFileName );
	FILE *fp = Trace_FOpen( pTmpFileName, pOptions );
	if ( fp )
	{
		CFileHandle *fh = new CFileHandle;
		struct stat buf;
		int sr = FS_stat( pTmpFileName, &buf );
		if ( sr == -1 )
		{
			Warning( (FileWarningLevel_t)-1, "_stat on file %s which appeared to exist failed!!!\n", pTmpFileName );
		}
		fh->m_nFileTime = buf.st_mtime;
		fh->m_nModificationTime = buf.st_mtime;
		fh->m_nLength = buf.st_size;
		fh->m_nStartOffset = 0;
		fh->m_bPack = false;
		fh->m_pFile = fp;
		return fh;
	}

	return FILESYSTEM_INVALID_HANDLE;
}

FileHandle_t CBaseFileSystem::OpenFromCacheForRead( const char *pFileName, const char *pOptions, const char *pathID )
{
	CUtlSymbol lookup;
	if ( pathID )
	{
		lookup = pathID;
	}

	for ( int i = 0; i < m_SearchPaths.Count(); i++ )
	{
		if ( pathID && !( m_SearchPaths[i].m_PathID == lookup ) )
			continue;

		FileHandle_t filehandle = FindFile( &m_SearchPaths[i], pFileName, pOptions, true );
		if ( filehandle )
			return filehandle;
	}
	return FILESYSTEM_INVALID_HANDLE;
}

void CBaseFileSystem::Close( FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Close NULL file handle!\n" );
		return;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Close NULL file pointer inside valid file handle!\n" );
		return;
	}

	// A pack owns its stream. The original also leaves the per-open
	// handle allocated on this path.
	if ( m_PackFileHandles.Find( fh->m_pFile ) != -1 )
		return;

	Trace_FClose( fh->m_pFile );
	fh->m_pFile = NULL;
	delete fh;
}

void CBaseFileSystem::Seek( FileHandle_t file, int pos, FileSystemSeek_t whence )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "Tried to Seek NULL file handle!\n" );
		return;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Seek NULL file pointer inside valid file handle!\n" );
		return;
	}

	int seekType;
	if ( whence == FILESYSTEM_SEEK_HEAD )
		seekType = SEEK_SET;
	else if ( whence == FILESYSTEM_SEEK_CURRENT )
		seekType = SEEK_CUR;
	else
		seekType = SEEK_END;

	if ( fh->m_bPack )
	{
		if ( seekType == SEEK_CUR )
		{
			FS_fseek( fh->m_pFile, pos, seekType );
		}
		else if ( seekType == SEEK_SET )
		{
			FS_fseek( fh->m_pFile, pos + fh->m_nStartOffset, seekType );
		}
		else
		{
			FS_fseek( fh->m_pFile, pos + fh->m_nStartOffset + fh->m_nLength, seekType );
		}
	}
	else
	{
		FS_fseek( fh->m_pFile, pos, seekType );
	}
}

unsigned int CBaseFileSystem::Tell( FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Tell NULL file handle!\n" );
		return 0;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Tell NULL file pointer inside valid file handle!\n" );
		return 0;
	}

	return FS_ftell( fh->m_pFile ) - fh->m_nStartOffset;
}

unsigned int CBaseFileSystem::Size( FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Size NULL file handle!\n" );
		return 0;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Size NULL file pointer inside valid file handle!\n" );
		return 0;
	}

	return fh->m_nLength;
}

unsigned int CBaseFileSystem::Size( const char *pFileName )
{
	for ( int i = 0; i < m_SearchPaths.Count(); i++ )
	{
		int size = FastFindFileSize( &m_SearchPaths[i], pFileName );
		if ( size != -1 )
			return size;
	}
	return -1;
}

int CBaseFileSystem::FastFindFileSize( const CSearchPath *path, const char *pFileName )
{
	struct stat buf;

	if ( path->m_bIsPackFile )
	{
		CPackFileEntry search;
		char *temp = (char *)_alloca( strlen( pFileName ) + 1 );
		strcpy( temp, pFileName );
		strlwr( temp );
		FixSlashes( temp );
		search.m_Name = temp;

		int searchresult = path->m_PackFiles.Find( search );
		if ( searchresult != path->m_PackFiles.InvalidIndex() )
		{
			CPackFileEntry result = path->m_PackFiles[searchresult];
			return result.m_nLength;
		}
	}
	else
	{
		char pTmpFileName[MAX_PATH + 128];
		strcpy( pTmpFileName, path->m_Path.String() );
		strcat( pTmpFileName, pFileName );
		FixSlashes( pTmpFileName );
		if ( FS_stat( pTmpFileName, &buf ) != -1 )
		{
			return buf.st_size;
		}
	}

	return -1;
}

bool CBaseFileSystem::EndOfFile( FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to EndOfFile NULL file handle!\n" );
		return true;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to EndOfFile NULL file pointer inside valid file handle!\n" );
		return true;
	}

	if ( fh->m_bPack )
	{
		if ( FS_ftell( fh->m_pFile ) >= fh->m_nStartOffset + fh->m_nLength )
			return true;
		return false;
	}

	return FS_feof( fh->m_pFile ) != 0;
}

int CBaseFileSystem::Read( void *pOutput, int size, FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Read NULL file handle!\n" );
		return 0;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Read NULL file pointer inside valid file handle!\n" );
		return 0;
	}

	int result = FS_fread( pOutput, 1, size, fh->m_pFile );
	if ( result != size )
		fh->m_bErrorFlagged = true;

	return result;
}

int CBaseFileSystem::Write( const void *pInput, int size, FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Write NULL file handle!\n" );
		return 0;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Write NULL file pointer inside valid file handle!\n" );
		return 0;
	}

	return FS_fwrite( pInput, 1, size, fh->m_pFile );
}

int CBaseFileSystem::FPrintf( FileHandle_t file, char *pFormat, ... )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to FS: fprintf NULL file handle!\n" );
		return 0;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to FS: fprintf NULL file pointer inside valid file handle!\n" );
		return 0;
	}

	va_list args;
	va_start( args, pFormat );
	int len = FS_vfprintf( fh->m_pFile, pFormat, args );
	va_end( args );

	return len;
}

void *CBaseFileSystem::GetReadBuffer( FileHandle_t file, int *outBufferSize, bool failIfNotInCache )
{
	*outBufferSize = 0;
	return NULL;
}

void CBaseFileSystem::ReleaseReadBuffer( FileHandle_t file, void *readBuffer )
{

}

bool CBaseFileSystem::IsOk( FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to IsOk NULL file handle!\n" );
		return false;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to IsOk NULL file pointer inside valid file handle!\n" );
		return false;
	}

	if ( fh->m_bErrorFlagged )
		return false;

	return FS_ferror( fh->m_pFile ) == 0;
}

void CBaseFileSystem::Flush( FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Flush NULL file handle!\n" );
		return;
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to Flush NULL file pointer inside valid file handle!\n" );
		return;
	}

	FS_fflush( fh->m_pFile );
}

char *CBaseFileSystem::ReadLine( char *pOutput, int maxChars, FileHandle_t file )
{
	CFileHandle *fh = (CFileHandle *)file;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to ReadLine NULL file handle!\n" );
		return (char *)"";
	}
	if ( !fh->m_pFile )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to ReadLine NULL file pointer inside valid file handle!\n" );
		return (char *)"";
	}

	return FS_fgets( pOutput, maxChars, fh->m_pFile );
}

void CBaseFileSystem::RemoveFile( const char *pRelativePath, const char *pathID )
{
	CSearchPath *searchPath = GetWritePath( pathID );
	char *pTmpFileName = (char *)_alloca( strlen( searchPath->m_Path.String() ) + strlen( pRelativePath ) + 2 );
	strcpy( pTmpFileName, searchPath->m_Path.String() );
	strcat( pTmpFileName, pRelativePath );
	FixSlashes( pTmpFileName );
	unlink( pTmpFileName );
}

const char *CBaseFileSystem::GetLocalPath( const char *pFileName, char *pLocalPath, int localPathBufferSize )
{
	if ( pFileName && pFileName[0] == '/' )
	{
		strncpy( pLocalPath, pFileName, localPathBufferSize );
		pLocalPath[localPathBufferSize - 1] = 0;
		FixSlashes( pLocalPath );
		return pLocalPath;
	}

	const char *pExt = COM_LastFileExtension( pFileName );
	bool bDisableUnsafePaths = !strcmp( pExt, "dll" ) ||
		!strcmp( pExt, "dylib" ) || !strcmp( pExt, "so" );

	struct stat buf;
	int i;
	for ( i = 0; i < m_SearchPaths.Count(); i++ )
	{
		if ( bDisableUnsafePaths && strstr( m_SearchPaths[i].m_Path.String(), "_downloads" ) )
			continue;

		if ( m_SearchPaths[i].m_bIsPackFile )
		{
			CPackFileEntry search;
			char *temp = (char *)_alloca( strlen( pFileName ) + 1 );
			strcpy( temp, pFileName );
			strlwr( temp );
			FixSlashes( temp );
			search.m_Name = temp;

			int searchresult = m_SearchPaths[i].m_PackFiles.Find( search );

			if ( searchresult != m_SearchPaths[i].m_PackFiles.InvalidIndex() )
			{
				char *pTmpFileName;
				int len = strlen( pFileName ) + 1;
				pTmpFileName = (char *)_alloca( len );
				strcpy( pTmpFileName, pFileName );

				snprintf( pLocalPath, localPathBufferSize - 1, "%s%s", m_SearchPaths[i].m_Path.String(), pTmpFileName );
				pLocalPath[localPathBufferSize - 1] = 0;
				FixSlashes( pLocalPath );

				return pLocalPath;
			}
		}
		else
		{
			char *pTmpFileName;
			int len = strlen( m_SearchPaths[i].m_Path.String() ) + strlen( pFileName ) + 1;
			pTmpFileName = (char *)_alloca( len );
			strcpy( pTmpFileName, m_SearchPaths[i].m_Path.String() );
			strcat( pTmpFileName, pFileName );
			FixSlashes( pTmpFileName );
			if ( FS_stat( pTmpFileName, &buf ) != -1 )
			{
				strncpy( pLocalPath, pTmpFileName, localPathBufferSize );
				pLocalPath[localPathBufferSize - 1] = 0;
				return pLocalPath;
			}
		}
	}
	return NULL;
}

FILE *CBaseFileSystem::Trace_FOpen( const char *filename, const char *options, bool bFromCache )
{
	FILE *fp = FS_fopen( filename, options, bFromCache );
	if ( fp )
	{
		COpenedFile file;
		file.SetName( filename );
		file.m_pFile = fp;
		m_OpenedFiles.AddToTail( file );

		m_nOpenCount++;
		if ( m_fwLevel >= FILESYSTEM_WARNING_REPORTALLACCESSES )
		{
			Warning( FILESYSTEM_WARNING_REPORTALLACCESSES, "---FS:  open %s %p %i\n", filename, fp, m_nOpenCount );
		}
	}
	return fp;
}

void CBaseFileSystem::Trace_FClose( FILE *fp )
{
	if ( fp )
	{
		COpenedFile file;
		file.m_pFile = fp;

		int result = m_OpenedFiles.Find( file );
		if ( result != -1 )
		{
			m_nOpenCount--;
			COpenedFile found = m_OpenedFiles[result];
			if ( m_fwLevel >= FILESYSTEM_WARNING_REPORTALLACCESSES )
			{
				Warning( FILESYSTEM_WARNING_REPORTALLACCESSES, "---FS:  close %s %p %i\n", found.GetName(), fp, m_nOpenCount );
			}
			m_OpenedFiles.FindAndRemove( found );
		}
		else
		{
			if ( m_fwLevel >= FILESYSTEM_WARNING_REPORTALLACCESSES )
			{
				Warning( FILESYSTEM_WARNING_REPORTALLACCESSES, "Tried to close unknown file pointer %p\n", fp );
			}
		}
		FS_fclose( fp );
	}
}

void CBaseFileSystem::Trace_DumpUnclosedFiles()
{
	for ( int i = 0; i < m_OpenedFiles.Count(); i++ )
	{
		COpenedFile *found = &m_OpenedFiles[i];
		if ( m_fwLevel >= FILESYSTEM_WARNING_REPORTUNCLOSED )
		{
			Warning( FILESYSTEM_WARNING_REPORTUNCLOSED, "File %s was never closed\n", found->GetName() );
		}
	}
}

bool CBaseFileSystem::AddPackFile( const char *pFileName, const char *pathID )
{
	return AddPackFileFromPath( "", pFileName, true, pathID );
}

bool CBaseFileSystem::AddPackFileFromPath( const char *pPath, const char *pakfile, bool bCheckForAppendedPack, const char *pathID )
{
	char fullpath[MAX_PATH];
	snprintf( fullpath, sizeof( fullpath ), "%s%s", pPath, pakfile );
	FixSlashes( fullpath );

	struct stat buf;
	if ( FS_stat( fullpath, &buf ) == -1 )
		return false;

	int size = m_SearchPaths.Count();
	m_SearchPaths.AddToTail();
	CSearchPath *sp = &m_SearchPaths[size];

	sp->m_Path = pPath;
	sp->m_PathID = pathID;
	sp->m_bIsPackFile = true;
	sp->m_lPackFileTime = GetFileTime( pakfile );
	sp->m_hPackFile = new CFileHandle;
	sp->m_hPackFile->m_pFile = Trace_FOpen( fullpath, "rb" );
	int64 headeroffset = 0;

	if ( bCheckForAppendedPack )
	{
		packappenededheader_t appended;
		FS_fseek( sp->m_hPackFile->m_pFile, -(int)sizeof( appended ), SEEK_END );
		FS_fread( &appended, 1, sizeof( appended ), sp->m_hPackFile->m_pFile );

		if ( appended.id[0] == 'P' &&
			 appended.id[1] == 'A' &&
			 appended.id[2] == 'C' &&
			 appended.id[3] == 'K' &&
			 appended.id[4] == 'A' &&
			 appended.id[5] == 'P' &&
			 appended.id[6] == 'P' &&
			 appended.id[7] == 'E' )
		{
			headeroffset = appended.packheaderpos;
		}
		else
		{
			m_SearchPaths.Remove( size );
			return false;
		}
	}

	if ( PreparePackFile( *sp, headeroffset ) )
	{
		m_PackFileHandles.AddToTail( sp->m_hPackFile->m_pFile );
	}
	else
	{
		// The original also runs the search path destructor on this error.
		Trace_FClose( sp->m_hPackFile->m_pFile );
		m_SearchPaths.Remove( size );
		return false;
	}

	return true;
}

bool CBaseFileSystem::PreparePackFile( CSearchPath &packfile, int64 offsetofpackinmetafile )
{
	packheader_t header;
	int i;
	packfile_t *newfiles;
	int numpackfiles;

	FS_fseek( packfile.m_hPackFile->m_pFile, packfile.m_hPackFile->m_nStartOffset + offsetofpackinmetafile, SEEK_SET );
	FS_fread( &header, 1, sizeof( header ), packfile.m_hPackFile->m_pFile );

	if ( header.id[0] == 'P' &&
		 header.id[1] == 'K' &&
		 header.id[2] == '6' &&
		 header.id[3] == '4' )
	{
		return Prepare64BitPackFile( packfile, offsetofpackinmetafile );
	}
	if ( header.id[0] != 'P' ||
		 header.id[1] != 'A' ||
		 header.id[2] != 'C' ||
		 header.id[3] != 'K' )
	{
		Warning( (FileWarningLevel_t)-1, "%s is not a packfile", packfile.m_Path.String() );
		return false;
	}

	numpackfiles = header.dirlen / sizeof( packfile_t );
	if ( numpackfiles > MAX_FILES_IN_PACK )
	{
		Warning( (FileWarningLevel_t)-1, "%s has %i files", packfile.m_Path.String(), numpackfiles );
		return false;
	}

	if ( numpackfiles <= 0 )
	{
		return false;
	}

	newfiles = new packfile_t[numpackfiles];
	if ( !newfiles )
	{
		Warning( (FileWarningLevel_t)-1, "%s out of memory allocating directoryf for %i files", packfile.m_Path.String(), numpackfiles );
		return false;
	}

	FS_fseek( packfile.m_hPackFile->m_pFile, header.dirofs + offsetofpackinmetafile + packfile.m_hPackFile->m_nStartOffset, SEEK_SET );
	Read( newfiles, header.dirlen, packfile.m_hPackFile );

	for ( i = 0; i < numpackfiles; i++ )
	{
		CPackFileEntry lookup;
		strlwr( newfiles[i].name );
		FixSlashes( newfiles[i].name );
		lookup.m_Name = newfiles[i].name;
		lookup.m_nPosition = offsetofpackinmetafile + newfiles[i].filepos;
		lookup.m_nLength = newfiles[i].filelen;

		packfile.m_PackFiles.Insert( lookup );
	}

	packfile.m_nNumPackFiles = numpackfiles;
	delete[] newfiles;

	return true;
}

bool CBaseFileSystem::Prepare64BitPackFile( CSearchPath &packfile, int64 offsetofpackinmetafile )
{
	packheader64_t header;
	packfile64_t *newfiles;
	int numpackfiles;

	FS_fseek( packfile.m_hPackFile->m_pFile, packfile.m_hPackFile->m_nStartOffset + offsetofpackinmetafile, SEEK_SET );
	FS_fread( &header, 1, sizeof( header ), packfile.m_hPackFile->m_pFile );

	if ( header.id[0] != 'P' ||
		 header.id[1] != 'K' ||
		 header.id[2] != '6' ||
		 header.id[3] != '4' )
	{
		Warning( (FileWarningLevel_t)-1, "%s is not a packfile", packfile.m_Path.String() );
		return false;
	}

	numpackfiles = header.dirlen / sizeof( packfile64_t );
	if ( numpackfiles > MAX_FILES_IN_PACK )
	{
		Warning( (FileWarningLevel_t)-1, "%s has %i files", packfile.m_Path.String(), numpackfiles );
		return false;
	}

	if ( numpackfiles <= 0 )
	{
		return false;
	}

	newfiles = new packfile64_t[numpackfiles];
	if ( !newfiles )
	{
		Warning( (FileWarningLevel_t)-1, "%s out of memory allocating directoryf for %i files", packfile.m_Path.String(), numpackfiles );
		return false;
	}

	FS_fseek( packfile.m_hPackFile->m_pFile, header.dirofs + offsetofpackinmetafile + packfile.m_hPackFile->m_nStartOffset, SEEK_SET );
	Read( newfiles, header.dirlen, packfile.m_hPackFile );

	for ( int i = 0; i < numpackfiles; i++ )
	{
		CPackFileEntry lookup;
		strlwr( newfiles[i].name );
		FixSlashes( newfiles[i].name );
		lookup.m_Name = newfiles[i].name;
		lookup.m_nPosition = offsetofpackinmetafile + newfiles[i].filepos;
		lookup.m_nLength = newfiles[i].filelen;

		packfile.m_PackFiles.Insert( lookup );
	}

	packfile.m_nNumPackFiles = numpackfiles;
	delete[] newfiles;

	return true;
}

void CBaseFileSystem::AddPackFiles( const char *pPath )
{
	int pakcount = 0;
	int i;
	for ( i = 0; ; i++ )
	{
		char pakfile[512];
		char fullpath[512];
		snprintf( pakfile, sizeof( pakfile ), "pak%i.pak", i );
		snprintf( fullpath, sizeof( fullpath ), "%s%s", pPath, pakfile );
		FixSlashes( fullpath );

		struct stat buf;
		if ( FS_stat( fullpath, &buf ) == -1 )
			break;
		pakcount++;
	}

	for ( i = pakcount - 1; i >= 0; i-- )
	{
		char pakfile[512];
		snprintf( pakfile, sizeof( pakfile ), "pak%i.pak", i );
		AddPackFileFromPath( pPath, pakfile, false, "" );
	}
}

void CBaseFileSystem::RemoveAllMapSearchPaths()
{
	for ( int i = m_SearchPaths.Count() - 1; i >= 0; i-- )
	{
		if ( m_SearchPaths[i].m_bIsMapPath )
			m_SearchPaths.Remove( i );
	}
}

static int WildCardMatch( const char *mask, const char *name )
{
	if ( !strcmp( name, "." ) || !strcmp( name, ".." ) )
		return 0;
	if ( !strcmp( mask, "*.*" ) )
		return 1;

	while ( *mask && *name )
	{
		if ( *mask == '*' )
		{
			mask++;
			if ( !*mask )
				return 1;

			while ( *name && toupper( *mask ) != toupper( *name ) )
				name++;
			if ( !*name )
				return 0;
			continue;
		}
		else if ( *mask != '?' )
		{
			if ( toupper( *mask ) != toupper( *name ) )
				return 0;

			mask++;
			name++;
			if ( !*mask && !*name )
				return 1;
			continue;
		}
		mask++;
		name++;
	}

	return !*mask && !*name;
}

const char *CBaseFileSystem::SearchPakFile( const char *pWildCard, int currentSearchPathID, bool first )
{
	if ( first )
	{
		m_SearchPaths[currentSearchPathID].m_iCurSearchFile = 0;
	}

	while ( m_SearchPaths[currentSearchPathID].m_iCurSearchFile < m_SearchPaths[currentSearchPathID].m_PackFiles.Count() )
	{
		const char *file = m_SearchPaths[currentSearchPathID].m_PackFiles[m_SearchPaths[currentSearchPathID].m_iCurSearchFile].m_Name.String();
		if ( WildCardMatch( pWildCard, file ) )
		{
			m_SearchPaths[currentSearchPathID].m_iCurSearchFile++;
			return file;
		}
		m_SearchPaths[currentSearchPathID].m_iCurSearchFile++;
	}

	return NULL;
}

const char *CBaseFileSystem::FindFirst( const char *pWildCard, FileFindHandle_t *pHandle, const char *pathID )
{
	FileFindHandle_t hTmpHandle;
	hTmpHandle = m_FindData.Count();
	m_FindData.AddToTail();
	FindData_t *pFindData = &m_FindData[hTmpHandle];

	pFindData->wildCardString.AddMultipleToTail( strlen( pWildCard ) + 1 );
	strcpy( pFindData->wildCardString.Base(), pWildCard );
	FixSlashes( pFindData->wildCardString.Base() );

	CUtlSymbol lookup;
	lookup = pathID;

	for ( pFindData->currentSearchPathID = 0; pFindData->currentSearchPathID < m_SearchPaths.Count(); pFindData->currentSearchPathID++ )
	{
		if ( pathID && !( m_SearchPaths[pFindData->currentSearchPathID].m_PathID == lookup ) )
			continue;

		if ( pathID )
		{
			pFindData->limitedPathID = lookup;
		}
		else
		{
			pFindData->limitedPathID = -1;
		}

		const char *fileName = FindFirstHelper( pWildCard, pHandle, pFindData->currentSearchPathID, pFindData );
		if ( fileName )
			return fileName;
	}

	m_FindData.Remove( hTmpHandle );
	return NULL;
}

const char *CBaseFileSystem::FindFirstHelper( const char *pWildCard, FileFindHandle_t *pHandle, int searchPath, FindData_t *pFindData )
{
	if ( m_SearchPaths[searchPath].m_bIsPackFile )
	{
		const char *fname = SearchPakFile( pFindData->wildCardString.Base(), searchPath, true );
		if ( fname )
		{
			pFindData->findHandle = (HANDLE)-1;
			*pHandle = m_FindData.Count() - 1;
			return fname;
		}
	}
	else
	{
		char *pTmpFileName;
		int size = strlen( m_SearchPaths[searchPath].m_Path.String() ) + pFindData->wildCardString.Count();

		pTmpFileName = (char *)malloc( size + 1 );
		strcpy( pTmpFileName, m_SearchPaths[searchPath].m_Path.String() );
		strcat( pTmpFileName, pFindData->wildCardString.Base() );
		FixSlashes( pTmpFileName );

		pFindData->findHandle = FS_FindFirstFile( pTmpFileName, &pFindData->findData );
		free( pTmpFileName );

		if ( pFindData->findHandle != (HANDLE)-1 )
		{
			*pHandle = m_FindData.Count() - 1;
			return pFindData->findData.cFileName;
		}
	}
	return NULL;
}

bool CBaseFileSystem::FileInSearchPaths( const char *pSearchWildcard, const char *pFileName, int minSearchPathID, int maxSearchPathID )
{
	if ( minSearchPathID > maxSearchPathID )
		return false;

	const char *tmp = pSearchWildcard + strlen( pSearchWildcard ) - 1;
	while ( *tmp != '/' && tmp > pSearchWildcard )
	{
		tmp--;
	}
	tmp++;
	if ( tmp <= pSearchWildcard )
		return false;

	int pathStrLen = tmp - pSearchWildcard;
	int fileNameStrLen = strlen( pFileName );
	char *pFileNameWithPath = (char *)_alloca( pathStrLen + fileNameStrLen + 1 );
	memcpy( pFileNameWithPath, pSearchWildcard, pathStrLen );
	pFileNameWithPath[pathStrLen] = 0;
	strcat( pFileNameWithPath, pFileName );

	int i;
	for ( i = minSearchPathID; i <= maxSearchPathID; i++ )
	{
		if ( m_SearchPaths[i].m_bIsPackFile )
		{
			int curSearch = m_SearchPaths[i].m_iCurSearchFile;
			bool ret = false;
			if ( SearchPakFile( pSearchWildcard, i, true ) )
			{
				ret = true;
			}
			m_SearchPaths[i].m_iCurSearchFile = curSearch;
			if ( ret )
				return true;
		}
		else
		{
			char *fullFilePath;
			int len = strlen( m_SearchPaths[i].m_Path.String() ) + strlen( pFileNameWithPath ) + 1;
			fullFilePath = (char *)_alloca( len );
			strcpy( fullFilePath, m_SearchPaths[i].m_Path.String() );
			strcat( fullFilePath, pFileNameWithPath );
			struct stat buf;
			if ( FS_stat( fullFilePath, &buf ) != -1 )
				return true;
		}
	}
	return false;
}

bool CBaseFileSystem::FindNextFileHelper( FindData_t *pFindData )
{
	if ( m_SearchPaths[pFindData->currentSearchPathID].m_bIsPackFile )
	{
		const char *file = SearchPakFile( pFindData->wildCardString.Base(), pFindData->currentSearchPathID, false );
		if ( file )
		{
			const char *pFileNameNoPath = strrchr( file, '/' );
			strcpy( pFindData->findData.cFileName, pFileNameNoPath ? pFileNameNoPath + 1 : file );
			FixSlashes( pFindData->findData.cFileName );
			return true;
		}
	}
	else
	{
		if ( FS_FindNextFile( pFindData->findHandle, &pFindData->findData ) )
			return true;
	}

	pFindData->currentSearchPathID++;

	if ( pFindData->findHandle != (HANDLE)-1 )
	{
		FS_FindClose( pFindData->findHandle );
	}
	pFindData->findHandle = (HANDLE)-1;

	while ( true )
	{
		if ( pFindData->currentSearchPathID >= m_SearchPaths.Count() )
			return false;

		if ( pFindData->limitedPathID != -1 )
		{
			if ( pFindData->limitedPathID != m_SearchPaths[pFindData->currentSearchPathID].m_PathID )
				return false;
		}

		if ( m_SearchPaths[pFindData->currentSearchPathID].m_bIsPackFile )
		{
			const char *file = SearchPakFile( pFindData->wildCardString.Base(), pFindData->currentSearchPathID, true );
			if ( file )
			{
				// This transition assumes the matching pack entry has a directory.
				strcpy( pFindData->findData.cFileName, strrchr( file, '/' ) + 1 );
				FixSlashes( pFindData->findData.cFileName );
				return true;
			}
		}
		else
		{
			char *pTmpFileName;
			pTmpFileName = (char *)_alloca( strlen( m_SearchPaths[pFindData->currentSearchPathID].m_Path.String() )
				+ pFindData->wildCardString.Count() );
			strcpy( pTmpFileName, m_SearchPaths[pFindData->currentSearchPathID].m_Path.String() );
			strcat( pTmpFileName, pFindData->wildCardString.Base() );
			FixSlashes( pTmpFileName );

			pFindData->findHandle = FS_FindFirstFile( pTmpFileName, &pFindData->findData );
			if ( pFindData->findHandle != (HANDLE)-1 )
				return true;
		}
		pFindData->currentSearchPathID++;
	}
}

const char *CBaseFileSystem::FindNext( FileFindHandle_t handle )
{
	if ( !m_FindData.Count() || handle >= m_FindData.Count() )
		return NULL;

	FindData_t *pFindData = &m_FindData[handle];
	if ( FindNextFileHelper( pFindData ) )
		return pFindData->findData.cFileName;

	return NULL;
}

bool CBaseFileSystem::FindIsDirectory( FileFindHandle_t handle )
{
	FindData_t *pFindData = &m_FindData[handle];
	return ( pFindData->findData.dwFileAttributes & S_IFDIR ) != 0;
}

void CBaseFileSystem::FindClose( FileFindHandle_t handle )
{
	if ( !m_FindData.Count() || handle >= m_FindData.Count() )
		return;

	FindData_t *pFindData = &m_FindData[handle];

	if ( pFindData->findHandle != (HANDLE)-1 )
	{
		FS_FindClose( pFindData->findHandle );
	}
	pFindData->findHandle = NULL;
	pFindData->wildCardString.Purge();
	m_FindData.FastRemove( handle );
}

static characterset_t g_BreakSet, g_BreakSetIncludingColons;

static void InitializeCharacterSets()
{
	static bool s_CharacterSetInitialized = false;
	if ( !s_CharacterSetInitialized )
	{
		CharacterSetBuild( &g_BreakSet, "{}()'" );
		CharacterSetBuild( &g_BreakSetIncludingColons, "{}()':" );
		s_CharacterSetInitialized = true;
	}
}

// Keep the parser in one body under Scout. GCC otherwise splits and
// reinlines its token loop, changing the order of the virtual methods.
HLSDK_NO_CLONE
char *CBaseFileSystem::ParseFile( char *pFileBytes, char *pToken, bool *pWasQuoted )
{
	if ( pWasQuoted )
		*pWasQuoted = false;

	if ( !pFileBytes )
		return NULL;

	InitializeCharacterSets();

	const bool com_ignorecolons = false;
	characterset_t &breaks = com_ignorecolons ? g_BreakSet : g_BreakSetIncludingColons;

	int c;
	int len = 0;
	pToken[0] = 0;

skipwhite:
	while ( ( c = *pFileBytes ) <= ' ' )
	{
		if ( !c )
			return NULL;
		pFileBytes++;
	}

	if ( c == '/' && pFileBytes[1] == '/' )
	{
		while ( *pFileBytes && *pFileBytes != '\n' )
			pFileBytes++;
		goto skipwhite;
	}

	if ( c == '"' )
	{
		if ( pWasQuoted )
			*pWasQuoted = true;
		pFileBytes++;
		while ( true )
		{
			c = *pFileBytes++;
			if ( c == '"' || !c )
			{
				pToken[len] = 0;
				return pFileBytes;
			}
			pToken[len] = c;
			len++;
		}
	}

	if ( breaks.set[c] )
	{
		pToken[len] = c;
		len++;
		pToken[len] = 0;
		return pFileBytes + 1;
	}

	do
	{
		pToken[len] = c;
		pFileBytes++;
		len++;
		c = *pFileBytes;
	}
	while ( !breaks.set[c] && c > ' ' );

	pToken[len] = 0;
	return pFileBytes;
}

// The inner handle checks in the two time queries are inferred. Scout
// folds them away and reproduces the original loop and caller layout.
long CBaseFileSystem::GetFileTime( const char *pFileName )
{
	for ( int i = 0; i < m_SearchPaths.Count(); i++ )
	{
		FileHandle_t filehandle = FindFile( &m_SearchPaths[i], pFileName, "rb" );
		if ( filehandle )
		{
			CFileHandle *fh = (CFileHandle *)filehandle;
			if ( !fh )
				continue;
			long time = fh->m_nFileTime;
			Close( filehandle );
			return time;
		}
	}

	return 0;
}

long CBaseFileSystem::GetFileModificationTime( const char *pFileName )
{
	for ( int i = 0; i < m_SearchPaths.Count(); i++ )
	{
		FileHandle_t filehandle = FindFile( &m_SearchPaths[i], pFileName, "rb" );
		if ( filehandle )
		{
			CFileHandle *fh = (CFileHandle *)filehandle;
			if ( !fh )
				continue;
			long time = fh->m_nModificationTime;
			Close( filehandle );
			return time;
		}
	}

	return 0;
}

void CBaseFileSystem::FileTimeToString( char *pString, int maxCharsIncludingTerminator, long fileTime )
{
	time_t timeTyped = fileTime;
	strncpy( pString, ctime( &timeTyped ), maxCharsIncludingTerminator );
	pString[maxCharsIncludingTerminator - 1] = 0;
}

void CBaseFileSystem::SetWarningFunc( void (*pfnWarning)( const char *, ... ) )
{
	m_pfnWarning = pfnWarning;
}

void CBaseFileSystem::SetWarningLevel( FileWarningLevel_t level )
{
	m_fwLevel = level;
}

void CBaseFileSystem::Warning( FileWarningLevel_t level, const char *fmt, ... )
{
	if ( m_fwLevel < level )
		return;

	va_list argptr;
	char warningtext[4096];

	va_start( argptr, fmt );
	vsnprintf( warningtext, sizeof( warningtext ), fmt, argptr );
	va_end( argptr );

	// This build passes the formatted message as the format string again.
	printf( warningtext );
	if ( m_pfnWarning )
	{
		m_pfnWarning( warningtext );
	}
	else
	{
		fprintf( stderr, warningtext );
	}
}

bool CBaseFileSystem::FullPathToRelativePath( const char *pFullpath, char *pRelative )
{
	bool success = false;
	int inlen = strlen( pFullpath );

	if ( inlen <= 0 )
	{
		pRelative[0] = 0;
		return success;
	}

	strcpy( pRelative, pFullpath );
	char *inpath = (char *)_alloca( inlen + 1 );
	strcpy( inpath, pFullpath );
	FixSlashes( inpath );

	for ( int i = 0; i < m_SearchPaths.Count() && !success; i++ )
	{
		if ( m_SearchPaths[i].m_bIsMapPath )
			continue;

		char *searchbase = new char[strlen( m_SearchPaths[i].m_Path.String() ) + 1];
		strcpy( searchbase, m_SearchPaths[i].m_Path.String() );
		FixSlashes( searchbase );

		if ( !strnicmp( searchbase, inpath, strlen( searchbase ) ) )
		{
			success = true;
			strcpy( pRelative, inpath + strlen( searchbase ) );
		}
		delete[] searchbase;
	}
	return success;
}

bool CBaseFileSystem::OpenedFileLessFunc( const COpenedFile &src1, const COpenedFile &src2 )
{
	return src1.m_pFile < src2.m_pFile;
}

void CBaseFileSystem::RemoveAllSearchPaths()
{
	m_SearchPaths.Purge();
	m_PackFileHandles.Purge();
}

void CBaseFileSystem::StripFilename( char *path )
{
	int length = strlen( path ) - 1;
	while ( length > 0 && path[length] != '/' )
		length--;

	path[length] = 0;
}

void CBaseFileSystem::FixSlashes( char *str )
{
	while ( *str )
	{
		if ( *str == '\\' )
			*str = '/';
		str++;
	}
}

void CBaseFileSystem::FixPath( char *str )
{
	char *lastChar = str + strlen( str ) - 1;
	if ( *lastChar != '/' && *lastChar != '\\' )
	{
		lastChar[1] = '/';
		lastChar[2] = 0;
	}
	FixSlashes( str );
}

CBaseFileSystem::COpenedFile::COpenedFile()
{
	m_pFile = NULL;
	m_pName = NULL;
}

CBaseFileSystem::COpenedFile::~COpenedFile()
{
	delete[] m_pName;
}

CBaseFileSystem::COpenedFile::COpenedFile( const COpenedFile &src )
{
	m_pFile = src.m_pFile;
	if ( src.m_pName )
	{
		m_pName = new char[strlen( src.m_pName ) + 1];
		strcpy( m_pName, src.m_pName );
	}
	else
	{
		m_pName = NULL;
	}
}

bool CBaseFileSystem::COpenedFile::operator==( const COpenedFile &src ) const
{
	return src.m_pFile == m_pFile;
}

void CBaseFileSystem::COpenedFile::SetName( const char *name )
{
	delete[] m_pName;
	m_pName = new char[strlen( name ) + 1];
	strcpy( m_pName, name );
}

const char *CBaseFileSystem::COpenedFile::GetName()
{
	return m_pName ? m_pName : "???";
}

bool CBaseFileSystem::CSearchPath::PackFileLessFunc( const CPackFileEntry &src1, const CPackFileEntry &src2 )
{
	return src1.m_Name < src2.m_Name;
}

CBaseFileSystem::CSearchPath::CSearchPath()
	: m_PackFiles( 0, 32, PackFileLessFunc )
{
	m_Path = "";
	m_bIsPackFile = false;
	m_bIsMapPath = false;
	m_lPackFileTime = 0;
	m_nNumPackFiles = 0;
	m_bAllowWrite = true;
}

CBaseFileSystem::CSearchPath::~CSearchPath()
{
	if ( m_bIsPackFile && m_hPackFile )
	{
		s_pFileSystem->m_PackFileHandles.FindAndRemove( m_hPackFile->m_pFile );
		s_pFileSystem->Close( m_hPackFile );
	}
}
