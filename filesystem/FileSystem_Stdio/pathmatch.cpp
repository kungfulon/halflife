#include <alloca.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <utime.h>
#include "SDL_assert.h"
#include "../../common/stricmp.h"

static bool s_bShowDiag;

#define PATH_DIAG( ... ) do { if ( s_bShowDiag ) fprintf( stderr, __VA_ARGS__ ); } while ( 0 )

// Use the unwrapped functions for lookups inside the matcher itself.
extern "C"
{
FILE *__real_freopen( const char *path, const char *mode, FILE *stream );
FILE *__real_fopen( const char *path, const char *mode );
FILE *__real_fopen64( const char *path, const char *mode );
int __real_open( const char *pathname, int flags, mode_t mode );
int __real_open64( const char *pathname, int flags, mode_t mode );
int __real_access( const char *pathname, int mode );
int __real_stat( const char *path, struct stat *buf );
int __real_lstat( const char *path, struct stat *buf );
int __real_scandir( const char *dirp, struct dirent ***namelist, int (*filter)(const struct dirent *), int (*compar)(const struct dirent **, const struct dirent **) );
DIR *__real_opendir( const char *name );
int __real___xstat( int __ver, const char *__filename, struct stat *__stat_buf );
int __real___lxstat( int __ver, const char *__filename, struct stat *__stat_buf );
int __real___xstat64( int __ver, const char *__filename, struct stat *__stat_buf );
int __real___lxstat64( int __ver, const char *__filename, struct stat *__stat_buf );
int __real_chmod( const char *path, mode_t mode );
int __real_chown( const char *path, uid_t owner, gid_t group );
int __real_lchown( const char *path, uid_t owner, gid_t group );
int __real_symlink( const char *oldpath, const char *newpath );
int __real_link( const char *oldpath, const char *newpath );
int __real_mknod( const char *pathname, mode_t mode, dev_t dev );
int __real_mount( const char *source, const char *target, const char *filesystemtype, unsigned long mountflags, const void *data );
int __real_unlink( const char *pathname );
int __real_mkfifo( const char *pathname, mode_t mode );
int __real_rename( const char *oldpath, const char *newpath );
int __real_utime( const char *filename, const struct utimbuf *times );
int __real_utimes( const char *filename, const struct timeval *times );
int __real_mkdir( const char *pathname, mode_t mode );
// The shipped wrapper declares a pointer return. Both this and libc's
// integer result occupy EAX on i386.
char *__real_rmdir( const char *pathname );
}

typedef struct CaseFoldMapping
{
	uint32_t from;
	uint32_t to0;
	uint32_t to1;
	uint32_t to2;
} CaseFoldMapping;

typedef struct CaseFoldHashBucket
{
	const uint8_t count;
	const CaseFoldMapping *list;
} CaseFoldHashBucket;

#include "pathmatch_casefolding.h"

class CDirPtr
{
public:
	CDirPtr() : m_pDir( NULL ) {}
	CDirPtr( DIR *pDir ) : m_pDir( pDir ) {}
	~CDirPtr() { Close(); }

	void operator=( DIR *pDir ) { Close(); m_pDir = pDir; }

	operator DIR *() { return m_pDir; }
	operator bool() { return m_pDir != NULL; }

private:
	void Close() { if ( m_pDir ) closedir( m_pDir ); }

	DIR *m_pDir;
};

// Temporarily truncate the search path at a component boundary.
class CDirTrimmer
{
public:
	CDirTrimmer( char *pPath, size_t nTrimIdx )
	{
		m_idx = nTrimIdx;
		m_pPath = pPath;
		m_c = m_pPath[m_idx];
		m_pPath[m_idx] = 0;
	}
	~CDirTrimmer() { m_pPath[m_idx] = m_c; }

	operator const char *() { return m_pPath; }

private:
	size_t m_idx;
	char *m_pPath;
	char m_c;
};

enum PathMod_t
{
	kPathUnchanged,
	kPathLowered,
	kPathChanged,
	kPathFailed
};

static bool Descend( char *pPath, size_t nStartIdx, bool bAllowBasenameMismatch, size_t nLevel )
{
	PATH_DIAG( "(%zu) Descend: %s, (%s), %s\n", nLevel, pPath, pPath + nStartIdx, bAllowBasenameMismatch ? "true" : "false " );

	size_t nNextSlash = nStartIdx + 1;
	if ( !pPath[nNextSlash] )
		return true;

	bool bIsDir = false;
	while ( pPath[nNextSlash] && pPath[nNextSlash] != '/' )
	{
		nNextSlash++;
	}
	if ( pPath[nNextSlash] == '/' )
		bIsDir = true;

	if ( __real_access( CDirTrimmer( pPath, nNextSlash ), F_OK ) == 0 )
	{
		if ( !bIsDir )
			return true;

		bool bRet = Descend( pPath, nNextSlash, bAllowBasenameMismatch, nLevel + 1 );
		if ( bRet )
			return true;
	}

	CDirPtr spDir;
	if ( nStartIdx )
	{
		spDir = __real_opendir( CDirTrimmer( pPath, nStartIdx ) );
		++nStartIdx;
	}
	else
	{
		const char *pRoot = ".";
		if ( pPath[0] == '/' )
		{
			pRoot = "/";
			++nStartIdx;
		}
		spDir = __real_opendir( pRoot );
	}

	errno = 0;
	struct dirent *pEntry = spDir ? readdir( spDir ) : NULL;
	char *pszComponent = pPath + nStartIdx;
	size_t cbComponent = nNextSlash - nStartIdx;
	while ( pEntry )
	{
		PATH_DIAG( "\t(%zu) comparing %s with %s\n", nLevel, pEntry->d_name, (const char *)CDirTrimmer( pszComponent, cbComponent ) );

		// The exact spelling has already been tried above.
		bool bMatches = !stricmp( CDirTrimmer( pszComponent, cbComponent ), pEntry->d_name ) &&
			strcmp( CDirTrimmer( pszComponent, cbComponent ), pEntry->d_name );

		if ( bMatches )
		{
			char *pSrc = pEntry->d_name;
			char *pDst = pszComponent;

			while ( *pSrc && *pSrc != '/' )
			{
				*pDst++ = *pSrc++;
			}

			if ( !bIsDir )
				return true;

			if ( Descend( pPath, nNextSlash, bAllowBasenameMismatch, nLevel + 1 ) )
				return true;
		}

		pEntry = readdir( spDir );
	}

	if ( s_bShowDiag && bIsDir )
	{
		char *pszTmpComponent, *pszTmpPath;
		{
			CDirTrimmer component( pszComponent, cbComponent );
			const char *pszTmp = component;
			pszTmpComponent = strdupa( pszTmp );
		}
		{
			CDirTrimmer path( pPath, nStartIdx );
			const char *pszTmp = path;
			pszTmpPath = strdupa( pszTmp );
		}
		PATH_DIAG( "(%zu) readdir failed to find '%s' in '%s'\n", nLevel, pszTmpComponent, pszTmpPath );
	}

	if ( !bIsDir && bAllowBasenameMismatch )
		return true;

	return false;
}

static char *GetSteamContentPath()
{
	char szContentLink[PATH_MAX];
	snprintf( szContentLink, sizeof( szContentLink ), "%s/.steam/steam", getenv( "HOME" ) );
	szContentLink[sizeof( szContentLink ) - 1] = 0;

	char *pszContentPath = (char *)malloc( PATH_MAX + 1 );
	pszContentPath[0] = 0;
	if ( realpath( szContentLink, pszContentPath ) )
	{
		strcat( pszContentPath, "/" );
	}
	else
	{
		pszContentPath[0] = 0;
		pszContentPath[1] = '/';
	}
	return pszContentPath;
}

PathMod_t pathmatch( const char *pszIn, char **ppszOut, bool bAllowBasenameMismatch, char *pszOutBuf, size_t OutBufLen )
{
	static const char *s_pszDbgPathMatch = getenv( "DBG_PATHMATCH" );
	s_bShowDiag = s_pszDbgPathMatch != NULL;
	*ppszOut = NULL;

	if ( __real_access( pszIn, F_OK ) == 0 )
		return kPathUnchanged;

	char *pPath;
	if ( strlen( pszIn ) >= OutBufLen )
	{
		pPath = strdup( pszIn );
	}
	else
	{
		strncpy( pszOutBuf, pszIn, OutBufLen );
		pPath = pszOutBuf;
	}

	if ( !pPath )
		return kPathFailed;

	char *p = pPath;
	size_t nStartIdx;
	{
		static char *pszSteamPath;
		static size_t nSteamPathLen;

		if ( !pszSteamPath )
		{
			pszSteamPath = GetSteamContentPath();
			nSteamPathLen = strlen( pszSteamPath );
		}

		if ( !strnicmp( pPath, pszSteamPath, nSteamPathLen ) )
		{
			memcpy( pPath, pszSteamPath, nSteamPathLen );
			// The original assumes a nonempty Steam content path here.
			nStartIdx = nSteamPathLen - 1;
			p += nStartIdx;
		}
		else
		{
			nStartIdx = 0;
		}
	}

	char *pBasename = p;
	for ( ; *p; p++ )
	{
		if ( *p == '/' )
			pBasename = p + 1;

		*p = tolower( *p );
	}

	if ( __real_access( pPath, F_OK ) == 0 )
	{
		*ppszOut = pPath;
		PATH_DIAG( "Lowered '%s' -> '%s'\n", pszIn, pPath );
		return kPathLowered;
	}

	if ( bAllowBasenameMismatch )
	{
		const char *pSrc = pszIn + ( pBasename - pPath );
		while ( *pBasename )
		{
			*pBasename++ = *pSrc++;
		}
	}

	if ( s_pszDbgPathMatch && strcasestr( s_pszDbgPathMatch, pszIn ) )
	{
		PATH_DIAG( "Breaking '%s' in '%s'\n", pszIn, s_pszDbgPathMatch );
		// User-selected diagnostic breakpoint on i386.
		SDL_TriggerBreakpoint();
	}

	bool bSuccess = Descend( pPath, nStartIdx, bAllowBasenameMismatch, 0 );
	if ( bSuccess )
	{
		*ppszOut = pPath;
		PATH_DIAG( "Matched '%s' -> '%s'\n", pszIn, pPath );
	}
	else
	{
		PATH_DIAG( "Unmatched %s\n", pszIn );
	}

	return bSuccess ? kPathChanged : kPathFailed;
}

class CWrap
{
public:
	CWrap( const char *pSuppliedPath, bool bAllowMismatchedBasename = false )
		: m_pSuppliedPath( pSuppliedPath ), m_pBestMatch( NULL )
	{
		m_eResult = pathmatch( pSuppliedPath, &m_pBestMatch, bAllowMismatchedBasename, m_BestMatchBuf, sizeof( m_BestMatchBuf ) );
		if ( !m_pBestMatch )
			m_pBestMatch = (char *)m_pSuppliedPath;
	}

	~CWrap()
	{
		if ( m_pBestMatch != m_pSuppliedPath && m_pBestMatch != m_BestMatchBuf )
			free( m_pBestMatch );
	}

	const char *GetBest() const { return m_pBestMatch; }
	const char *GetOriginal() const { return m_pSuppliedPath; }
	PathMod_t GetMatchResult() const { return m_eResult; }

	operator const char *() { return GetBest(); }

private:
	const char *m_pSuppliedPath;
	char *m_pBestMatch;
	char m_BestMatchBuf[512];
	PathMod_t m_eResult;
};

extern "C" __attribute__((visibility("default")))
char *SteamRealPath( char *szOrigPath, char *szFinalPath, uint uiFinalPathCapacity )
{
	char szRealPath[PATH_MAX];
	char *szMatchPath = NULL;
	char PathMatchBuf[PATH_MAX];

	PathMod_t pmStat;
	if ( uiFinalPathCapacity == 0 || !szFinalPath || uiFinalPathCapacity > PATH_MAX )
		return NULL;

	pmStat = pathmatch( szOrigPath, &szMatchPath, true, PathMatchBuf, sizeof( PathMatchBuf ) );
	if ( pmStat == kPathFailed )
		return NULL;

	if ( !szMatchPath )
		szMatchPath = szOrigPath;

	if ( realpath( szMatchPath, szRealPath ) != szRealPath )
		return NULL;

	strncpy( szFinalPath, szRealPath, uiFinalPathCapacity );
	return szFinalPath;
}

// Linker wrappers
extern "C"
{

FILE *__wrap_freopen( const char *path, const char *mode, FILE *stream )
{
	bool bAllowBasenameMismatch = strpbrk( mode, "wa+" ) != NULL;
	CWrap mpath( path, bAllowBasenameMismatch );
	return __real_freopen( mpath, mode, stream );
}

FILE *__wrap_fopen( const char *path, const char *mode )
{
	bool bAllowBasenameMismatch = strpbrk( mode, "wa+" ) != NULL;
	CWrap mpath( path, bAllowBasenameMismatch );
	return __real_fopen( mpath, mode );
}

FILE *__wrap_fopen64( const char *path, const char *mode )
{
	bool bAllowBasenameMismatch = strpbrk( mode, "wa+" ) != NULL;
	CWrap mpath( path, bAllowBasenameMismatch );
	return __real_fopen64( mpath, mode );
}

int __wrap_open( const char *pathname, int flags, mode_t mode )
{
	bool bAllowBasenameMismatch = ( flags & ( O_WRONLY | O_RDWR ) ) != 0;
	CWrap mpath( pathname, bAllowBasenameMismatch );
	return __real_open( mpath, flags, mode );
}

int __wrap_open64( const char *pathname, int flags, mode_t mode )
{
	bool bAllowBasenameMismatch = ( flags & ( O_WRONLY | O_RDWR ) ) != 0;
	CWrap mpath( pathname, bAllowBasenameMismatch );
	return __real_open64( mpath, flags, mode );
}

int __wrap_creat( const char *pathname, mode_t mode )
{
	return __wrap_open( pathname, O_CREAT | O_WRONLY | O_TRUNC, mode );
}

int __wrap_access( const char *pathname, int mode )
{
	return __real_access( CWrap( pathname ), mode );
}

int __wrap_stat( const char *path, struct stat *buf )
{
	return __real_stat( CWrap( path ), buf );
}

int __wrap_lstat( const char *path, struct stat *buf )
{
	return __real_lstat( CWrap( path ), buf );
}

int __wrap_scandir( const char *dirp, struct dirent ***namelist, int (*filter)(const struct dirent *), int (*compar)(const struct dirent **, const struct dirent **) )
{
	return __real_scandir( CWrap( dirp ), namelist, filter, compar );
}

DIR *__wrap_opendir( const char *name )
{
	return __real_opendir( CWrap( name ) );
}

int __wrap___xstat( int __ver, const char *__filename, struct stat *__stat_buf )
{
	return __real___xstat( __ver, CWrap( __filename ), __stat_buf );
}

int __wrap___lxstat( int __ver, const char *__filename, struct stat *__stat_buf )
{
	return __real___lxstat( __ver, CWrap( __filename ), __stat_buf );
}

int __wrap___xstat64( int __ver, const char *__filename, struct stat *__stat_buf )
{
	return __real___xstat64( __ver, CWrap( __filename ), __stat_buf );
}

int __wrap___lxstat64( int __ver, const char *__filename, struct stat *__stat_buf )
{
	return __real___lxstat64( __ver, CWrap( __filename ), __stat_buf );
}

int __wrap_chmod( const char *path, mode_t mode )
{
	return __real_chmod( CWrap( path ), mode );
}

int __wrap_chown( const char *path, uid_t owner, gid_t group )
{
	return __real_chown( CWrap( path ), owner, group );
}

int __wrap_lchown( const char *path, uid_t owner, gid_t group )
{
	return __real_lchown( CWrap( path ), owner, group );
}

int __wrap_symlink( const char *oldpath, const char *newpath )
{
	return __real_symlink( CWrap( oldpath ), CWrap( newpath, true ) );
}

int __wrap_link( const char *oldpath, const char *newpath )
{
	return __real_link( CWrap( oldpath ), CWrap( newpath, true ) );
}

int __wrap_mknod( const char *pathname, mode_t mode, dev_t dev )
{
	return __real_mknod( CWrap( pathname, true ), mode, dev );
}

int __wrap_mount( const char *source, const char *target, const char *filesystemtype, unsigned long mountflags, const void *data )
{
	return __real_mount( CWrap( source ), CWrap( target ), filesystemtype, mountflags, data );
}

int __wrap_unlink( const char *pathname )
{
	return __real_unlink( CWrap( pathname ) );
}

int __wrap_mkfifo( const char *pathname, mode_t mode )
{
	return __real_mkfifo( CWrap( pathname, true ), mode );
}

int __wrap_rename( const char *oldpath, const char *newpath )
{
	return __real_rename( CWrap( oldpath ), CWrap( newpath, true ) );
}

int __wrap_utime( const char *filename, const struct utimbuf *times )
{
	return __real_utime( CWrap( filename ), times );
}

int __wrap_utimes( const char *filename, const struct timeval *times )
{
	return __real_utimes( CWrap( filename ), times );
}

int __wrap_mkdir( const char *pathname, mode_t mode )
{
	return __real_mkdir( CWrap( pathname, true ), mode );
}

char *__wrap_rmdir( const char *pathname )
{
	return __real_rmdir( CWrap( pathname ) );
}

} // extern "C"
