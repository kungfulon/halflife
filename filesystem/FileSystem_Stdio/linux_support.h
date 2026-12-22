#ifndef LINUX_SUPPORT_H
#define LINUX_SUPPORT_H

#include <dirent.h>
#include <limits.h>
#include <sys/stat.h>

typedef struct
{
	int dwFileAttributes;
	char cFileName[PATH_MAX];

	int numMatches;
	struct dirent **namelist;
	char cDir[PATH_MAX];
} FIND_DATA;

int strlwr( char *src );
int FindFirstFile( char *fileName, FIND_DATA *dat );
bool FindNextFile( int handle, FIND_DATA *dat );
bool FindClose( int handle );
const char *findFileInDirCaseInsensitive( const char *file );

#endif // LINUX_SUPPORT_H
