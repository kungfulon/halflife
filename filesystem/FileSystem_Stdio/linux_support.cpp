#include "linux_support.h"
#include <alloca.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../common/stricmp.h"

int strlwr( char *src )
{
	while ( *src )
	{
		*src = tolower( *src );
		src++;
	}
	return 1;
}

char selectBuf[PATH_MAX];

int FileSelect( const struct dirent *ent )
{
	const char *mask = selectBuf;
	const char *name = ent->d_name;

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

			while ( *name && toupper( *name ) != toupper( *mask ) )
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

int FillDataStruct( FIND_DATA *dat )
{
	struct stat fileStat;
	if ( dat->numMatches < 0 )
		return -1;

	char szFileName[PATH_MAX];
	strcpy( szFileName, dat->cDir );
	strcat( szFileName, "/" );
	strcat( szFileName, dat->namelist[dat->numMatches]->d_name );
	strcpy( dat->cFileName, dat->namelist[dat->numMatches]->d_name );

	if ( stat( szFileName, &fileStat ) == 0 )
		dat->dwFileAttributes = fileStat.st_mode;
	else
		dat->dwFileAttributes = 0;

	free( dat->namelist[dat->numMatches] );
	dat->numMatches--;
	return 1;
}

int FindFirstFile( char *fileName, FIND_DATA *dat )
{
	char nameStore[PATH_MAX];
	char *dir;
	int n, iret;

	strcpy( nameStore, fileName );

	dir = strrchr( nameStore, '/' );
	if ( !dir )
		return -1;

	while ( dir )
	{
		struct stat dirChk;
		*dir = 0;
		// Original i386 code tests st_mode even when stat fails.
		stat( nameStore, &dirChk );
		if ( S_ISDIR( dirChk.st_mode ) )
			break;
		dir = strrchr( nameStore, '/' );
	}

	if ( !*nameStore )
		return -1;

	strcpy( selectBuf, fileName + strlen( nameStore ) + 1 );
	strcpy( dat->cDir, nameStore );

	n = scandir( nameStore, &dat->namelist, FileSelect, alphasort );
	if ( n < 0 )
	{
		printf( "scandir failed:%s\n", nameStore );
		return -1;
	}

	dat->numMatches = n - 1;
	iret = FillDataStruct( dat );
	if ( iret < 0 )
		free( dat->namelist );

	return iret;
}

bool FindNextFile( int handle, FIND_DATA *dat )
{
	if ( dat->numMatches < 0 )
	{
		free( dat->namelist );
		return false;
	}
	FillDataStruct( dat );
	return true;
}

bool FindClose( int handle )
{
	return true;
}

static char fileName[PATH_MAX];

int CheckName( const struct dirent *dir )
{
	return !stricmp( dir->d_name, fileName );
}

const char *findFileInDirCaseInsensitive( const char *file )
{
	const char *dirSep = strrchr( file, '/' );
	if ( !dirSep )
	{
		dirSep = strrchr( file, '\\' );
		if ( !dirSep )
			return NULL;
	}

	char *dirName = (char *)alloca( dirSep - file + 1 );
	strncpy( dirName, file, dirSep - file );
	dirName[dirSep - file] = 0;

	struct dirent **namelist;
	int n;

	strncpy( fileName, dirSep + 1, sizeof( fileName ) );
	n = scandir( dirName, &namelist, CheckName, alphasort );
	if ( n > 0 )
	{
		// The shipped code indexes by count before decrementing on ties.
		while ( n > 1 )
		{
			free( namelist[n] );
			n--;
		}

		snprintf( fileName, sizeof( fileName ), "%s/%s", dirName, namelist[0]->d_name );
		free( namelist[0] );
	}
	else
	{
		strncpy( fileName, file, sizeof( fileName ) );
		strlwr( fileName );
	}
	return fileName;
}
