#include "quakedef.h"
#include "GLQUAKE.H"

model_t *aliasmodel;
aliashdr_t *paliashdr;
qboolean used[8192];
int commands[8192];
int numcommands;
int vertexorder[8192];
int numorder;
int allverts;
int alltris;
int stripverts[128];
int striptris[128];
int stripcount;

int StripLength( int starttri, int startv )
{
	int m1, m2;
	int j;
	mtriangle_t *last, *check;
	int k;

	used[starttri] = 2;
	last = &triangles[starttri];
	stripverts[0] = last->vertindex[startv % 3];
	stripverts[1] = last->vertindex[(startv + 1) % 3];
	stripverts[2] = last->vertindex[(startv + 2) % 3];
	striptris[0] = starttri;
	stripcount = 1;
	m1 = stripverts[2];
	m2 = stripverts[1];

nexttri:
	for ( j = starttri + 1, check = &triangles[starttri + 1]; j < pheader->numtris; j++, check++ )
	{
		if ( check->facesfront != triangles[starttri].facesfront )
			continue;
		for ( k = 0; k < 3; k++ )
		{
			if ( check->vertindex[k] != m1 || check->vertindex[(k + 1) % 3] != m2 )
				continue;
			if ( used[j] )
				goto done;
			if ( stripcount & 1 )
				m2 = check->vertindex[(k + 2) % 3];
			else
				m1 = check->vertindex[(k + 2) % 3];
			stripverts[stripcount + 2] = check->vertindex[(k + 2) % 3];
			striptris[stripcount] = j;
			stripcount++;
			used[j] = 2;
			goto nexttri;
		}
	}
done:
	// Only the starting triangle stays marked across trials.
	for ( j = starttri + 1; j < pheader->numtris; j++ )
		if ( used[j] == 2 )
			used[j] = false;
	return stripcount;
}

int FanLength( int starttri, int startv )
{
	int m1, m2;
	int j;
	mtriangle_t *last, *check;
	int k;

	used[starttri] = 2;
	last = &triangles[starttri];
	stripverts[0] = last->vertindex[startv % 3];
	stripverts[1] = last->vertindex[(startv + 1) % 3];
	stripverts[2] = last->vertindex[(startv + 2) % 3];
	striptris[0] = starttri;
	stripcount = 1;
	m1 = stripverts[0];
	m2 = stripverts[2];

nexttri:
	for ( j = starttri + 1, check = &triangles[starttri + 1]; j < pheader->numtris; j++, check++ )
	{
		if ( check->facesfront != triangles[starttri].facesfront )
			continue;
		for ( k = 0; k < 3; k++ )
		{
			if ( check->vertindex[k] != m1 || check->vertindex[(k + 1) % 3] != m2 )
				continue;
			if ( used[j] )
				goto done;
			m2 = check->vertindex[(k + 2) % 3];
			stripverts[stripcount + 2] = check->vertindex[(k + 2) % 3];
			striptris[stripcount] = j;
			stripcount++;
			used[j] = 2;
			goto nexttri;
		}
	}
done:
	// Only the starting triangle stays marked across trials.
	for ( j = starttri + 1; j < pheader->numtris; j++ )
		if ( used[j] == 2 )
			used[j] = false;
	return stripcount;
}

void BuildTris( void )
{
	int i, j, k, startv;
	float s, t;
	int len, bestlen, besttype;
	int bestverts[1024], besttris[1024];
	int type;

	numorder = 0;
	numcommands = 0;
	Q_memset( used, 0, sizeof( used ) );

	for ( i = 0; i < pheader->numtris; i++ )
	{
		if ( used[i] )
			continue;
		bestlen = 0;
		for ( type = 0; type < 2; type++ )
		{
			for ( startv = 0; startv < 3; startv++ )
			{
				if ( type == 1 )
					len = StripLength( i, startv );
				else
					len = FanLength( i, startv );
				if ( len > bestlen )
				{
					besttype = type;
					bestlen = len;
					for ( j = 0; j < bestlen + 2; j++ )
						bestverts[j] = stripverts[j];
					for ( j = 0; j < bestlen; j++ )
						besttris[j] = striptris[j];
				}
			}
		}

		for ( j = 0; j < bestlen; j++ )
			used[besttris[j]] = true;

		if ( besttype == 1 )
			commands[numcommands++] = bestlen + 2;
		else
			commands[numcommands++] = -(bestlen + 2);

		for ( j = 0; j < bestlen + 2; j++ )
		{
			k = bestverts[j];
			vertexorder[numorder++] = k;
			s = stverts[k].s;
			t = stverts[k].t;
			if ( !triangles[besttris[0]].facesfront && stverts[k].onseam )
				s += pheader->skinwidth / 2;
			s = (s + 0.5) / pheader->skinwidth;
			t = (t + 0.5) / pheader->skinheight;
			*(float *)&commands[numcommands++] = s;
			*(float *)&commands[numcommands++] = t;
		}
	}

	commands[numcommands++] = 0;
	Con_DPrintf( "%3i tri %3i vert %3i cmd\n", pheader->numtris, numorder, numcommands );
	allverts += numorder;
	alltris += pheader->numtris;
}

void GL_MakeAliasModelDisplayLists( model_t *m, aliashdr_t *hdr )
{
	int i, j;
	int *cmds;
	trivertx_t *verts;
	char cache[64], fullpath[260];
	FileHandle_t f;

	aliasmodel = m;
	paliashdr = hdr;
	Q_strcpy( cache, "glquake/" );
	COM_StripExtension( m->name + Q_strlen( "progs/" ), cache + Q_strlen( "glquake/" ) );
	strncat( cache, ".ms2", sizeof( cache ) - strlen( cache ) - 1 );
	f = FS_Open( cache, "rb" );
	if ( f )
	{
		FS_Read( &numcommands, sizeof( numcommands ), 1, f );
		if ( numcommands * sizeof( int ) > sizeof( commands ) )
			Sys_Error( "GL_MakeAliasModelDisplayLists: num commands (%d) too large", numcommands );

		FS_Read( &numorder, sizeof( numorder ), 1, f );
		if ( numorder * sizeof( int ) > sizeof( vertexorder ) )
			Sys_Error( "GL_MakeAliasModelDisplayLists: num orders (%d) too large", numorder );

		FS_Read( commands, numcommands * sizeof( int ), 1, f );
		FS_Read( vertexorder, numorder * sizeof( int ), 1, f );
		FS_Close( f );
	}
	else
	{
		Con_Printf( "meshing %s...\n", m->name );
		BuildTris();

		snprintf( fullpath, sizeof( fullpath ), "%s", cache );
		f = FS_Open( fullpath, "wb" );
		if ( f )
		{
			FS_Write( &numcommands, sizeof( numcommands ), 1, f );
			FS_Write( &numorder, sizeof( numorder ), 1, f );
			FS_Write( commands, numcommands * sizeof( int ), 1, f );
			FS_Write( vertexorder, numorder * sizeof( int ), 1, f );
			FS_Close( f );
		}
	}

	paliashdr->poseverts = numorder;
	cmds = Hunk_Alloc( numcommands * sizeof( int ) );
	paliashdr->commands = (byte *)cmds - (byte *)paliashdr;
	Q_memcpy( cmds, commands, numcommands * sizeof( int ) );

	verts = Hunk_Alloc( paliashdr->numposes * paliashdr->poseverts * sizeof( trivertx_t ) );
	paliashdr->posedata = (byte *)verts - (byte *)paliashdr;
	for ( i = 0; i < paliashdr->numposes; i++ )
		for ( j = 0; j < numorder; j++ )
			*verts++ = poseverts[i][vertexorder[j]];
}
