#ifndef FILESYSTEM_INTERNAL_H
#define FILESYSTEM_INTERNAL_H

typedef int FileFindHandle_t;
typedef void *FileHandle_t;

typedef enum
{
	FILESYSTEM_SEEK_HEAD = 0,
	FILESYSTEM_SEEK_CURRENT = 1,
	FILESYSTEM_SEEK_TAIL = 2,
} FileSystemSeek_t;

enum
{
	FILESYSTEM_INVALID_FIND_HANDLE = -1,
};

typedef enum
{
	FILESYSTEM_WARNING_QUIET = 0,
	FILESYSTEM_WARNING_REPORTUNCLOSED,
	FILESYSTEM_WARNING_REPORTUSAGE,
	FILESYSTEM_WARNING_REPORTALLACCESSES
} FileWarningLevel_t;
#define FILESYSTEM_INVALID_HANDLE ((FileHandle_t)0)

void FS_RemoveAllSearchPaths( void );
void FS_AddSearchPath( const char *pPath, const char *pathID );
int FS_RemoveSearchPath( const char *pPath );
void FS_RemoveFile( const char *pRelativePath, const char *pathID );
void FS_CreateDirHierarchy( const char *path, const char *pathID );
int FS_FileExists( const char *pFileName );
int FS_IsDirectory( const char *pFileName );
FileHandle_t FS_Open( const char *pFileName, const char *pOptions );
FileHandle_t FS_OpenPathID( const char *pFileName, const char *pOptions, const char *pathID );
void FS_Close( FileHandle_t file );
void FS_Seek( FileHandle_t file, int pos, FileSystemSeek_t seekType );
unsigned int FS_Tell( FileHandle_t file );
unsigned int FS_Size( FileHandle_t file );
unsigned int FS_FileSize( const char *pFileName );
int32 FS_GetFileTime( const char *pFileName );
void FS_FileTimeToString( char *pStrip, int maxCharsIncludingTerminator, int32 fileTime );
int FS_IsOk( FileHandle_t file );
void FS_Flush( FileHandle_t file );
int FS_EndOfFile( FileHandle_t file );
int FS_Read( void *pOutput, int size, int count, FileHandle_t file );
int FS_Write( const void *pInput, int size, int count, FileHandle_t file );
char *FS_ReadLine( char *pOutput, int maxChars, FileHandle_t file );
int FS_FPrintf( FileHandle_t file, char *pFormat, ... );
const char *FS_FindFirst( const char *pWildCard, FileFindHandle_t *pHandle, const char *pathID );
const char *FS_FindNext( FileFindHandle_t handle );
int FS_FindIsDirectory( FileFindHandle_t handle );
void FS_FindClose( FileFindHandle_t handle );
void FS_GetLocalCopy( const char *pFileName );
const char *FS_GetLocalPath( const char *pFileName, char *pLocalPath, int localPathBufferSize );
char *FS_ParseFile( char *pFileBytes, char *pToken, int *pWasQuoted );
int FS_FullPathToRelativePath( const char *pFullpath, char *pRelative );
int FS_GetCurrentDirectory( char *pDirectory, int maxlen );
void FS_PrintOpenedFiles( void );
void FS_SetWarningFunc( void (*pfnWarning)( const char *, ... ) );
void FS_SetWarningLevel( FileWarningLevel_t level );
unsigned char FS_GetCharacter( FileHandle_t f );
void FS_LogLevelLoadStarted( const char *name );
void FS_LogLevelLoadFinished( const char *name );
int FS_SetVBuf( FileHandle_t stream, char *buffer, int mode, size_t size );
void FS_GetInterfaceVersion( char *p, int maxlen );
void *FS_GetReadBuffer( FileHandle_t file, int *outBufSize );
void FS_ReleaseReadBuffer( FileHandle_t file, void *buffer );
void FS_Unlink( const char *filename );
void FS_Rename( const char *originalName, const char *newName );
void *FS_LoadLibrary( const char *dllName );

#endif // FILESYSTEM_INTERNAL_H
