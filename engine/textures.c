#include "quakedef.h"

#define MAX_MAP_TEXTURES 512
int nummiptex;
char miptex[MAX_MAP_TEXTURES][64];
FILE *texfiles[128];
int nTexFiles = 0;

typedef struct
{
	lumpinfo_t lump;
	int iTexFile;
} texlumpinfo_t;

texlumpinfo_t *lumpinfo = NULL;
int nTexLumps = 0;

void SafeRead( FileHandle_t f, void *buffer, int count )
{
	if ( FS_Read( buffer, count, 1, f ) != count )
		Sys_Error( "File read failure" );
}

void CleanupName( char *in, char *out )
{
	int i;
	for ( i = 0; i < 16; i++ )
	{
		if ( !in[i] )
			break;
		out[i] = toupper( in[i] );
	}
	for ( ; i < 16; i++ )
		out[i] = 0;
}

int lump_sorter( const void *lump1, const void *lump2 )
{
	texlumpinfo_t *plump1 = (texlumpinfo_t *)lump1;
	texlumpinfo_t *plump2 = (texlumpinfo_t *)lump2;
	return strcmp( plump1->lump.name, plump2->lump.name );
}

void ForwardSlashes( char *pname )
{
	while ( *pname )
	{
		if ( *pname == '\\' )
			*pname = '/';
		pname++;
	}
}

qboolean TEX_InitFromWad( char *path )
{
	int i;
	wadinfo_t wadinfo;
	char szTmpPath[1024];
	char *pszWadFile;

	Q_strncpy( szTmpPath, path, sizeof(szTmpPath) - 2 );
	szTmpPath[sizeof(szTmpPath)-2] = 0;
	if ( !strchr( szTmpPath, ';' ) )
		Q_strcat( szTmpPath, ";" );

	pszWadFile = strtok( szTmpPath, ";" );
	while ( pszWadFile )
	{
		FileHandle_t texfile;
		char wadPath[260], wadName[260];

		ForwardSlashes( pszWadFile );
		if ( !COM_FileBase_s( pszWadFile, wadName, sizeof(wadName) ) )
		{
			Sys_Error( "TEX_InitFromWad: Invalid path length: %s", pszWadFile );
			return false;
		}
		snprintf( wadPath, 256, "%s", wadName );
		COM_DefaultExtension( wadPath, ".wad" );
		if ( Q_strstr( wadName, "pldecal" ) || Q_strstr( wadName, "tempdecal" ) )
		{
			pszWadFile = strtok( NULL, ";" );
			continue;
		}

		texfiles[nTexFiles] = (FILE *)FS_Open( wadPath, "rb" );
		if ( !texfiles[nTexFiles] )
		{
			Sys_Error( "WARNING: couldn't open %s\n", wadPath );
			return false;
		}
		texfile = texfiles[nTexFiles++];
		Con_DPrintf( "Using WAD File: %s\n", wadPath );
		SafeRead( texfile, &wadinfo, sizeof(wadinfo) );
		if ( Q_strncmp( wadinfo.identification, "WAD2", 4 ) && Q_strncmp( wadinfo.identification, "WAD3", 4 ) )
			Sys_Error( "TEX_InitFromWad: %s isn't a wadfile", wadPath );
		wadinfo.numlumps = LittleLong( wadinfo.numlumps );
		wadinfo.infotableofs = LittleLong( wadinfo.infotableofs );
		FS_Seek( texfile, wadinfo.infotableofs, FILESYSTEM_SEEK_HEAD );

		lumpinfo = (texlumpinfo_t *)Mem_Realloc( lumpinfo, (nTexLumps + wadinfo.numlumps) * sizeof(texlumpinfo_t) );
		for ( i = 0; i < wadinfo.numlumps; i++ )
		{
			SafeRead( texfile, &lumpinfo[nTexLumps].lump, sizeof(lumpinfo_t) );
			CleanupName( lumpinfo[nTexLumps].lump.name, lumpinfo[nTexLumps].lump.name );
			lumpinfo[nTexLumps].lump.filepos = LittleLong( lumpinfo[nTexLumps].lump.filepos );
			lumpinfo[nTexLumps].lump.disksize = LittleLong( lumpinfo[nTexLumps].lump.disksize );
			lumpinfo[nTexLumps].iTexFile = nTexFiles - 1;
			nTexLumps++;
		}
		pszWadFile = strtok( NULL, ";" );
	}
	qsort( lumpinfo, nTexLumps, sizeof(texlumpinfo_t), lump_sorter );
	return true;
}

void TEX_CleanupWadInfo( void )
{
	int i;
	if ( lumpinfo )
	{
		Mem_Free( lumpinfo );
		lumpinfo = NULL;
	}
	for ( i = 0; i < nTexFiles; i++ )
	{
		FS_Close( texfiles[i] );
		texfiles[i] = NULL;
	}
	nTexLumps = 0;
	nTexFiles = 0;
}

int TEX_LoadLump( char *name, byte *dest, int destSize )
{
	texlumpinfo_t key, *found;
	CleanupName( name, key.lump.name );
	found = (texlumpinfo_t *)bsearch( &key, lumpinfo, nTexLumps, sizeof(texlumpinfo_t), lump_sorter );
	if ( found )
	{
		if ( found->lump.disksize > destSize )
			Sys_Error( "TEX_LoadLump: texture lump \"%s\" too large to load", name );
		FS_Seek( texfiles[found->iTexFile], found->lump.filepos, FILESYSTEM_SEEK_HEAD );
		SafeRead( texfiles[found->iTexFile], dest, found->lump.disksize );
		return found->lump.disksize;
	}
	Con_SafePrintf( "WARNING: texture lump \"%s\" not found\n", name );
	return 0;
}

int FindMiptex( char *name )
{
	int i;
	for ( i = 0; i < nummiptex; i++ )
		if ( !Q_strcasecmp( name, miptex[i] ) )
			return i;
	if ( nummiptex == MAX_MAP_TEXTURES )
		Sys_Error( "Exceeded MAX_MAP_TEXTURES" );
	Q_strncpy( miptex[i], name, sizeof(miptex[i])-1 );
	miptex[i][sizeof(miptex[i])-1] = 0;
	nummiptex++;
	return i;
}

void TEX_AddAnimatingTextures( void )
{
	int base, i, j, k;
	char name[32];

	base = nummiptex;
	for ( i = 0; i < base; i++ )
	{
		if ( miptex[i][0] != '+' && miptex[i][0] != '-' )
			continue;
		Q_strncpy( name, miptex[i], sizeof(name)-1 );
		name[sizeof(name)-1] = 0;
		for ( j = 0; j < 20; j++ )
		{
			name[1] = j < 10 ? '0' + j : 'A' + j - 10;
			for ( k = 0; k < nTexLumps; k++ )
			{
				if ( !Q_strcmp( name, lumpinfo[k].lump.name ) )
				{
					FindMiptex( name );
					break;
				}
			}
		}
	}
	if ( base != nummiptex )
		Con_DPrintf( "added %i texture frames\n", nummiptex - base );
}
