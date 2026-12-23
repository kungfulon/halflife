#ifndef BASEFILESYSTEM_H
#define BASEFILESYSTEM_H

#include "../../common/compiler.h"
#include <stdarg.h>
#include "port.h"
#include "FileSystem.h"
#include "linux_support.h"
#include "utlsymbol.h"

class CBaseFileSystem;
CBaseFileSystem *BaseFileSystem();

// Search paths and pack directories are shared between implementations.
// Actual file and directory operations are supplied by the derived class.
class CBaseFileSystem : public IFileSystem
{
public:
	static CBaseFileSystem *s_pFileSystem;

	CBaseFileSystem();
	virtual ~CBaseFileSystem();

	virtual void Mount();
	virtual void Unmount();

	virtual FileHandle_t Open( const char *pFileName, const char *pOptions, const char *pathID = NULL );
	virtual FileHandle_t OpenFromCacheForRead( const char *pFileName, const char *pOptions, const char *pathID = NULL );
	virtual void Close( FileHandle_t file );
	virtual void Seek( FileHandle_t file, int pos, FileSystemSeek_t whence );
	virtual unsigned int Tell( FileHandle_t file );
	virtual unsigned int Size( FileHandle_t file );
	virtual unsigned int Size( const char *pFileName );
	virtual bool IsOk( FileHandle_t file );
	virtual void Flush( FileHandle_t file );
	virtual bool EndOfFile( FileHandle_t file );
	virtual int Read( void *pOutput, int size, FileHandle_t file );
	virtual int Write( const void *pInput, int size, FileHandle_t file );
	virtual char *ReadLine( char *pOutput, int maxChars, FileHandle_t file );
	virtual int FPrintf( FileHandle_t file, char *pFormat, ... );
	virtual void *GetReadBuffer( FileHandle_t file, int *outBufferSize, bool failIfNotInCache );
	virtual void ReleaseReadBuffer( FileHandle_t file, void *readBuffer );

	virtual bool GetCurrentDirectory( char *pDirectory, int maxlen );
	virtual void CreateDirHierarchy( const char *path, const char *pathID = NULL );
	virtual bool IsDirectory( const char *pFileName );
	virtual const char *GetLocalPath( const char *pFileName, char *pLocalPath, int localPathBufferSize );
	virtual void RemoveFile( const char *pRelativePath, const char *pathID = NULL );

	virtual void RemoveAllSearchPaths();
	virtual void AddSearchPath( const char *pPath, const char *pathID = NULL );
	virtual bool RemoveSearchPath( const char *pPath );
	virtual bool FileExists( const char *pFileName );
	virtual long GetFileTime( const char *pFileName );
	virtual long GetFileModificationTime( const char *pFileName );
	virtual void FileTimeToString( char *pString, int maxCharsIncludingTerminator, long fileTime );

	virtual const char *FindFirst( const char *pWildCard, FileFindHandle_t *pHandle, const char *pathID = NULL );
	virtual const char *FindNext( FileFindHandle_t handle );
	virtual bool FindIsDirectory( FileFindHandle_t handle );
	virtual void FindClose( FileFindHandle_t handle );
	virtual char *ParseFile( char *pFileBytes, char *pToken, bool *pWasQuoted );
	virtual bool FullPathToRelativePath( const char *pFullpath, char *pRelative );
	virtual void PrintOpenedFiles();
	virtual void SetWarningFunc( void (*pfnWarning)( const char *, ... ) );
	virtual void SetWarningLevel( FileWarningLevel_t level );
	virtual bool AddPackFile( const char *pFileName, const char *pathID );

	FILE *Trace_FOpen( const char *filename, const char *options, bool bFromCache = false );
	void Trace_FClose( FILE *fp );
	void Trace_DumpUnclosedFiles();

	virtual FILE *FS_fopen( const char *filename, const char *options, bool bFromCache ) = 0;
	virtual void FS_fclose( FILE *fp ) = 0;
	virtual void FS_fseek( FILE *fp, int64 pos, int seekType ) = 0;
	virtual long FS_ftell( FILE *fp ) = 0;
	virtual int FS_feof( FILE *fp ) = 0;
	virtual size_t FS_fread( void *dest, size_t count, size_t size, FILE *fp ) = 0;
	virtual size_t FS_fwrite( const void *src, size_t count, size_t size, FILE *fp ) = 0;
	virtual size_t FS_vfprintf( FILE *fp, const char *fmt, va_list list ) = 0;
	virtual int FS_ferror( FILE *fp ) = 0;
	virtual int FS_fflush( FILE *fp ) = 0;
	virtual char *FS_fgets( char *dest, int destSize, FILE *fp ) = 0;
	virtual int FS_stat( const char *path, struct stat *buf ) = 0;

	virtual HANDLE FS_FindFirstFile( char *findname, FIND_DATA *dat ) = 0;
	virtual bool FS_FindNextFile( HANDLE handle, FIND_DATA *dat ) = 0;
	virtual bool FS_FindClose( HANDLE handle ) = 0;

	virtual bool IsThreadSafe() = 0;
	virtual bool IsFileImmediatelyAvailable( const char *pFileName ) = 0;

	virtual void AddSearchPathNoWrite( const char *pPath, const char *pathID );

protected:
	struct FindData_t
	{
		FIND_DATA findData;
		int currentSearchPathID;
		int limitedPathID;
		CUtlVector<char> wildCardString;
		HANDLE findHandle;
	};

	enum { MAX_FILES_IN_PACK = 32768 };

	typedef struct
	{
		char name[56];
		int filepos;
		int filelen;
	} packfile_t;

	typedef struct
	{
		char id[4];
		int dirofs;
		int dirlen;
	} packheader_t;

	#pragma pack(push, 1)
	typedef struct
	{
		char name[112];
		int64 filepos;
		int64 filelen;
	} packfile64_t;

	typedef struct
	{
		char id[4];
		int64 dirofs;
		int64 dirlen;
	} packheader64_t;

	typedef struct
	{
		char id[8];
		int64 packheaderpos;
		int64 originalfilesize;
	} packappenededheader_t;
	#pragma pack(pop)

	class CPackFileEntry
	{
	public:
		CUtlSymbol m_Name;
		int64 m_nPosition;
		int64 m_nLength;
	};

	class CFileHandle
	{
	public:
		CFileHandle()
		{
			m_pFile = NULL;
			m_nStartOffset = 0;
			m_nLength = 0;
			m_nFileTime = 0;
			m_nModificationTime = 0;
			m_bPack = false;
			m_bErrorFlagged = false;
		}

		FILE *m_pFile;
		bool m_bPack;
		bool m_bErrorFlagged;
		int64 m_nStartOffset;
		int64 m_nLength;
		long m_nFileTime;
		long m_nModificationTime;
	};

	class CSearchPath
	{
	public:
		CSearchPath();
		~CSearchPath();

		static bool PackFileLessFunc( const CPackFileEntry &src1, const CPackFileEntry &src2 );

		CUtlSymbol m_Path;
		CUtlSymbol m_PathID;

		bool m_bIsMapPath;
		bool m_bIsPackFile;
		long m_lPackFileTime;
		CFileHandle *m_hPackFile;
		int m_nNumPackFiles;
		unsigned int m_iCurSearchFile;
		bool m_bAllowWrite;
		CUtlRBTree<CPackFileEntry, int> m_PackFiles;
	};

	class COpenedFile
	{
	public:
		COpenedFile();
		~COpenedFile();
		COpenedFile( const COpenedFile &src );
		bool operator==( const COpenedFile &src ) const;

		void SetName( const char *name );
		const char *GetName();

		FILE *m_pFile;
		char *m_pName;
	};

	void AddSearchPathInternal( const char *pPath, const char *pathID, bool bAllowWrite );
	static bool OpenedFileLessFunc( const COpenedFile &src1, const COpenedFile &src2 );

	void Warning( FileWarningLevel_t level, const char *fmt, ... );
	void FixSlashes( char *str );
	void FixPath( char *str );
	void StripFilename( char *path );

	CSearchPath *GetWritePath( const char *pathID = NULL );
	FileHandle_t FindFile( const CSearchPath *path, const char *pFileName, const char *pOptions, bool bFromCache = false );
	int FastFindFileSize( const CSearchPath *path, const char *pFileName );
	void RemoveAllMapSearchPaths();

	void AddPackFiles( const char *pPath );
	bool AddPackFileFromPath( const char *pPath, const char *pakfile, bool bCheckForAppendedPack, const char *pathID = NULL );
	bool PreparePackFile( CSearchPath &packfile, int64 offsetofpackinmetafile );
	bool Prepare64BitPackFile( CSearchPath &packfile, int64 offsetofpackinmetafile );

	const char *SearchPakFile( const char *pWildCard, int currentSearchPathID, bool first );
	bool FileInSearchPaths( const char *pSearchWildcard, const char *pFileName, int minSearchPathID, int maxSearchPathID );

	bool FindNextFileHelper( FindData_t *pFindData );
	const char *FindFirstHelper( const char *pWildCard, FileFindHandle_t *pHandle, int searchPath, FindData_t *pFindData );

	CUtlVector<COpenedFile> m_OpenedFiles;
	CUtlVector<FILE *> m_PackFileHandles;
	CUtlVector<FindData_t> m_FindData;
	CUtlVector<CSearchPath> m_SearchPaths;

	FileWarningLevel_t m_fwLevel;
	void (*m_pfnWarning)( const char *, ... );
	int m_nOpenCount;
};

#endif // BASEFILESYSTEM_H
