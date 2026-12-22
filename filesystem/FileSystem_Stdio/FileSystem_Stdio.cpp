#include "BaseFileSystem.h"

class CFileSystem_Stdio : public CBaseFileSystem
{
public:
	CFileSystem_Stdio();
	virtual ~CFileSystem_Stdio();

	virtual void Mount();
	virtual void Unmount();

	virtual void GetLocalCopy( const char *pFileName );
	virtual void LogLevelLoadStarted( const char *name );
	virtual void LogLevelLoadFinished( const char *name );
	virtual int HintResourceNeed( const char *hintlist, int forgetEverything );
	virtual int PauseResourcePreloading();
	virtual int ResumeResourcePreloading();
	virtual int SetVBuf( FileHandle_t stream, char *buffer, int mode, long size );
	virtual void GetInterfaceVersion( char *p, int maxlen );

	virtual WaitForResourcesHandle_t WaitForResources( const char *resourcelist );
	virtual bool GetWaitForResourcesProgress( WaitForResourcesHandle_t handle, float *progress, bool *complete );
	virtual void CancelWaitForResources( WaitForResourcesHandle_t handle );
	virtual bool IsAppReadyForOfflinePlay( int appID );

protected:
	virtual FILE *FS_fopen( const char *filename, const char *options, bool bFromCache );
	virtual void FS_fclose( FILE *fp );
	virtual void FS_fseek( FILE *fp, int64 pos, int seekType );
	virtual long FS_ftell( FILE *fp );
	virtual int FS_feof( FILE *fp );
	virtual size_t FS_fread( void *dest, size_t count, size_t size, FILE *fp );
	virtual size_t FS_fwrite( const void *src, size_t count, size_t size, FILE *fp );
	virtual size_t FS_vfprintf( FILE *fp, const char *fmt, va_list list );
	virtual int FS_ferror( FILE *fp );
	virtual int FS_fflush( FILE *fp );
	virtual char *FS_fgets( char *dest, int destSize, FILE *fp );
	virtual int FS_stat( const char *path, struct stat *buf );

	virtual HANDLE FS_FindFirstFile( char *findname, FIND_DATA *dat );
	virtual bool FS_FindNextFile( HANDLE handle, FIND_DATA *dat );
	virtual bool FS_FindClose( HANDLE handle );

	virtual bool IsThreadSafe();
	virtual bool IsFileImmediatelyAvailable( const char *pFileName );

private:
	bool m_bMounted;
};

CFileSystem_Stdio::CFileSystem_Stdio()
{
	m_bMounted = false;
}

CFileSystem_Stdio::~CFileSystem_Stdio()
{
	RemoveAllSearchPaths();
	Trace_DumpUnclosedFiles();
}

void CFileSystem_Stdio::Mount()
{
	CBaseFileSystem::Mount();
	m_bMounted = true;
}

void CFileSystem_Stdio::Unmount()
{
	m_bMounted = false;
	CBaseFileSystem::Unmount();
}

FILE *CFileSystem_Stdio::FS_fopen( const char *filename, const char *options, bool bFromCache )
{
	FILE *tst = fopen( filename, options );
	if ( !tst && !strchr( options, 'w' ) && !strchr( options, '+' ) )
	{
		const char *file = findFileInDirCaseInsensitive( filename );
		tst = fopen( file, options );
	}
	return tst;
}

void CFileSystem_Stdio::FS_fclose( FILE *fp )
{
	fclose( fp );
}

void CFileSystem_Stdio::FS_fseek( FILE *fp, int64 pos, int seekType )
{
	int ret = fseek( fp, pos, seekType );
}

long CFileSystem_Stdio::FS_ftell( FILE *fp )
{
	return ftell( fp );
}

int CFileSystem_Stdio::FS_feof( FILE *fp )
{
	return feof( fp );
}

size_t CFileSystem_Stdio::FS_fread( void *dest, size_t count, size_t size, FILE *fp )
{
	return fread( dest, count, size, fp );
}

size_t CFileSystem_Stdio::FS_fwrite( const void *src, size_t count, size_t size, FILE *fp )
{
	return fwrite( src, count, size, fp );
}

size_t CFileSystem_Stdio::FS_vfprintf( FILE *fp, const char *fmt, va_list list )
{
	return vfprintf( fp, fmt, list );
}

int CFileSystem_Stdio::FS_ferror( FILE *fp )
{
	return ferror( fp );
}

int CFileSystem_Stdio::FS_fflush( FILE *fp )
{
	return fflush( fp );
}

char *CFileSystem_Stdio::FS_fgets( char *dest, int destSize, FILE *fp )
{
	return fgets( dest, destSize, fp );
}

int CFileSystem_Stdio::FS_stat( const char *path, struct stat *buf )
{
	int rt = stat( path, buf );
	if ( rt == -1 )
	{
		const char *file = findFileInDirCaseInsensitive( path );
		if ( file )
			rt = stat( file, buf );
	}
	return rt;
}

HANDLE CFileSystem_Stdio::FS_FindFirstFile( char *findname, FIND_DATA *dat )
{
	return (HANDLE)FindFirstFile( findname, dat );
}

bool CFileSystem_Stdio::FS_FindNextFile( HANDLE handle, FIND_DATA *dat )
{
	return FindNextFile( (int)handle, dat );
}

bool CFileSystem_Stdio::FS_FindClose( HANDLE handle )
{
	return ::FindClose( (int)handle );
}

bool CFileSystem_Stdio::IsThreadSafe()
{
	return true;
}

bool CFileSystem_Stdio::IsFileImmediatelyAvailable( const char *pFileName )
{
	return true;
}

void CFileSystem_Stdio::GetLocalCopy( const char *pFileName )
{
}

void CFileSystem_Stdio::LogLevelLoadStarted( const char *name )
{
}

void CFileSystem_Stdio::LogLevelLoadFinished( const char *name )
{
}

int CFileSystem_Stdio::HintResourceNeed( const char *hintlist, int forgetEverything )
{
	return 0;
}

int CFileSystem_Stdio::PauseResourcePreloading()
{
	return 0;
}

int CFileSystem_Stdio::ResumeResourcePreloading()
{
	return 0;
}

int CFileSystem_Stdio::SetVBuf( FileHandle_t stream, char *buffer, int mode, long size )
{
	CFileHandle *fh = (CFileHandle *)stream;
	if ( !fh )
	{
		Warning( (FileWarningLevel_t)-1, "FS:  Tried to SetVBuf NULL file handle!\n" );
		return 0;
	}
	return setvbuf( fh->m_pFile, buffer, mode, size );
}

void CFileSystem_Stdio::GetInterfaceVersion( char *p, int maxlen )
{
	strncpy( p, "Stdio", maxlen );
}

WaitForResourcesHandle_t CFileSystem_Stdio::WaitForResources( const char *resourcelist )
{
	return 0;
}

bool CFileSystem_Stdio::GetWaitForResourcesProgress( WaitForResourcesHandle_t handle, float *progress, bool *complete )
{
	if ( progress )
		*progress = 0.0f;
	if ( complete )
		*complete = true;
	return false;
}

void CFileSystem_Stdio::CancelWaitForResources( WaitForResourcesHandle_t handle )
{
}

bool CFileSystem_Stdio::IsAppReadyForOfflinePlay( int appID )
{
	return true;
}

EXPOSE_SINGLE_INTERFACE( CFileSystem_Stdio, IFileSystem, FILESYSTEM_INTERFACE_VERSION );
