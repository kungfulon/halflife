#ifndef HL_ENGINE_FILES_H
#define HL_ENGINE_FILES_H

#include "engine_common.h"

#ifdef __cplusplus
extern "C" {
#endif

void COM_WriteFile( char *filename, void *data, int len );
void COM_CopyFile( char *netpath, char *cachepath );
int COM_ExpandFilename( char *filename );
int COM_FileSize( char *filename );
byte *COM_LoadFileLimit( char *path, int pos, int cbmax, int *pcbread, FileHandle_t *phFile );
byte *COM_LoadStackFile( char *path, void *buffer, int bufsize, int *length );
void COM_AddAppDirectory( char *pszBaseDir, const char *appName );
void COM_AddDefaultDir( char *pszDir );
qboolean COM_SetupDirectories( void );
int COM_CompareFileTime( char *filename1, char *filename2, int *iCompare );
void COM_GetGameDir( char *szGameDir );
byte *COM_LoadTempFile( char *path, int *pLength );
byte *COM_LoadHunkFile( char *path );
void COM_LoadCacheFile( char *path, struct cache_user_s *cu );
void COM_ListMaps( char *pszSubString );
void COM_CopyFileChunk( FileHandle_t dst, FileHandle_t src, int nSize );
byte *COM_LoadFile( char *path, int usehunk, int *pLength );
void COM_CreatePath( char *path );
void COM_Log( char *pszFile, char *fmt, ... );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_FILES_H
