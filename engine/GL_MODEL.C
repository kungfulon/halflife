#include "engine_common.h"
#include "server_internal.h"
#include "r_studioint.h"
#include "cmd.h"
#include "czmodelcheck.h"
#include "decals.h"
#include "textures.h"
#include "render.h"
#include "GLQUAKE.H"
#include "gl_water.h"
#include "DetailTexture.h"
#include "../common/stricmp.h"


extern int g_bIsCStrike;
void Mod_LoadStudioModel( model_t *mod, void *buffer );

#define IDALIASHEADER  0x4f504449 // IDPO
#define IDSPRITEHEADER 0x50534449 // IDSP
#define IDSTUDIOHEADER 0x54534449 // IDST

model_t *loadmodel;
char loadname[32];
char *wadpath = NULL;

model_t mod_known[MAX_KNOWN_MODELS];
int mod_numknown = 0;
static int gSpriteTextureFormat;

typedef struct
{
	qboolean shouldCRC;
	qboolean firstCRCDone;
	CRC32_t initialCRC;
} mod_known_info_t;

static mod_known_info_t mod_known_info[MAX_KNOWN_MODELS];

void *Mod_Extradata( model_t *mod )
{
	void *r;

	if ( !mod )
		return NULL;
	if ( mod->type == mod_sprite && mod->cache.data )
		return mod->cache.data;
	r = Cache_Check( &mod->cache );
	if ( r )
		return r;
	Mod_LoadModel( mod, true, false );
	if ( !mod->cache.data )
		Sys_Error( "Mod_Extradata: caching failed" );
	return mod->cache.data;
}

mleaf_t *Mod_PointInLeaf( vec_t *p, model_t *model )
{
	mnode_t *node;
	float d;
	mplane_t *plane;

	if ( !model || !model->nodes )
		Sys_Error( "Mod_PointInLeaf: bad model" );

	node = model->nodes;
	while ( 1 )
	{
		if ( node->contents < 0 )
			return (mleaf_t *)node;
		plane = node->plane;
		d = DotProduct( p, plane->normal ) - plane->dist;
		if ( d > 0 )
			node = node->children[0];
		else
			node = node->children[1];
	}
}

void Mod_ClearAll( void )
{
	int i;
	model_t *mod;

	for ( i = 0, mod = mod_known; i < mod_numknown; i++, mod++ )
	{
		if ( mod->type == mod_alias || mod->needload == NL_CLIENT )
			continue;
		if ( mod->needload != NL_UNREFERENCED )
		{
			for ( int surface = 0; surface < mod->numsurfaces; surface++ )
			{
				mdisplaylist_t *displaylist = &mod->surfaces[surface].displaylist;
				if ( displaylist->gl_displaylist )
				{
					glDeleteLists( displaylist->gl_displaylist, 1 );
					displaylist->gl_displaylist = 0;
				}
			}
			mod->needload = NL_UNREFERENCED;
		}
		if ( mod->type == mod_sprite )
			mod->cache.data = NULL;
	}
}

void Mod_FillInCRCInfo( qboolean trackCRC, int model_number )
{
	mod_known_info_t *p;

	p = &mod_known_info[model_number];
	p->shouldCRC = trackCRC;
	p->firstCRCDone = false;
	p->initialCRC = 0;
}

model_t *Mod_FindName( qboolean trackCRC, const char *name )
{
	int i;
	model_t *mod, *avail;

	if ( !name[0] )
		Sys_Error( "Mod_FindName: NULL name" );

	avail = NULL;
	for ( i = 0, mod = mod_known; i < mod_numknown; i++, mod++ )
	{
		if ( !Q_strcmp( mod->name, name ) )
			break;
		if ( mod->needload != NL_UNREFERENCED )
			continue;
		if ( !avail || ( mod->type != mod_alias && mod->type != mod_studio ) )
			avail = mod;
	}

	if ( i == mod_numknown )
	{
		if ( mod_numknown >= MAX_KNOWN_MODELS )
		{
			if ( avail )
			{
				mod = avail;
				Mod_FillInCRCInfo( trackCRC, mod - mod_known );
			}
			else
				Sys_Error( "mod_numknown >= MAX_KNOWN_MODELS" );
		}
		else
		{
			Mod_FillInCRCInfo( trackCRC, i );
			mod_numknown++;
		}

		Q_strncpy( mod->name, name, sizeof( mod->name ) - 1 );
		mod->name[sizeof( mod->name ) - 1] = 0;
		if ( mod->needload != NL_CLIENT )
			mod->needload = NL_NEEDS_LOADED;
	}
	return mod;
}

qboolean Mod_ValidateCRC( const char *name, CRC32_t crc )
{
	model_t *mod;
	mod_known_info_t *p;

	mod = Mod_FindName( true, name );
	p = &mod_known_info[mod - mod_known];
	if ( !p->firstCRCDone )
		return true;
	return p->initialCRC == crc;
}

void Mod_NeedCRC( const char *name, qboolean needCRC )
{
	model_t *mod;
	mod_known_info_t *p;

	mod = Mod_FindName( false, name );
	p = &mod_known_info[mod - mod_known];
	p->shouldCRC = needCRC;
}

void Mod_ChangeGame( void )
{
	int i;
	model_t *mod;
	mod_known_info_t *p;

	for ( i = 0, mod = mod_known; i < mod_numknown; i++, mod++ )
	{
		if ( mod->type == mod_studio && Cache_Check( &mod->cache ) )
			Cache_Free( &mod->cache );
		p = &mod_known_info[i];
		p->firstCRCDone = false;
		p->initialCRC = 0;

		for ( int surface = 0; surface < mod->numsurfaces; surface++ )
		{
			mdisplaylist_t *displaylist = &mod->surfaces[surface].displaylist;
			if ( displaylist->gl_displaylist )
			{
				glDeleteLists( displaylist->gl_displaylist, 1 );
				displaylist->gl_displaylist = 0;
			}
		}
	}
}

void SetCStrikeFlags( void );

model_t *Mod_LoadModel( model_t *mod, qboolean crash, qboolean trackCRC )
{
	int length;
	unsigned int *buf;
	char tmpName[4096];
	FileHandle_t hFile;

	if ( mod->type == mod_alias || mod->type == mod_studio )
	{
		if ( Cache_Check( &mod->cache ) )
		{
			mod->needload = NL_PRESENT;
			return mod;
		}
	}
	else if ( mod->needload == NL_PRESENT || mod->needload == NL_CLIENT )
	{
		return mod;
	}

	if ( COM_CheckParm( "-steam" ) && mod->name[0] == '/' )
	{
		char *p = mod->name;
		while ( *p == '/' )
			p++;
		strncpy( tmpName, p, sizeof( tmpName ) - 1 );
		tmpName[sizeof( tmpName ) - 1] = 0;
		strncpy( mod->name, tmpName, sizeof( mod->name ) - 1 );
		mod->name[sizeof( mod->name ) - 1] = 0;
	}

	hFile = FS_Open( mod->name, "rb" );
	buf = NULL;
	if ( hFile )
	{
		buf = FS_GetReadBuffer( hFile, &length );
		if ( buf && LittleLong( *buf ) == IDSTUDIOHEADER )
		{
			FS_ReleaseReadBuffer( hFile, buf );
			buf = NULL;
		}
		if ( !buf )
		{
			length = FS_Size( hFile );
			buf = Hunk_TempAlloc( length + 1 );
			FS_Read( buf, length, 1, hFile );
			FS_Close( hFile );
			hFile = NULL;
		}
	}

	if ( !buf )
	{
		if ( crash || developer.value > 2 )
			Sys_Error( "Mod_NumForName: %s not found", mod->name );
		Con_Printf( "Error: could not load file %s\n", mod->name );
		return NULL;
	}

	if ( trackCRC )
	{
		mod_known_info_t *p = &mod_known_info[mod - mod_known];
		if ( p->shouldCRC )
		{
			CRC32_t currentCRC;
			CRC32_Init( &currentCRC );
			CRC32_ProcessBuffer( &currentCRC, buf, length );
			currentCRC = CRC32_Final( currentCRC );

			if ( !p->firstCRCDone )
			{
				qboolean badModel = false;
				p->initialCRC = currentCRC;
				p->firstCRCDone = true;
				SetCStrikeFlags();

				if ( !IsGameSubscribed( "czero" ) && g_bIsCStrike )
					badModel = IsCZPlayerModel( currentCRC, mod->name );

				if ( badModel && cls.state != ca_dedicated )
				{
					COM_ExplainDisconnection( true, "Cannot continue with altered model %s, disconnecting.", mod->name );
					CL_Disconnect();
					return NULL;
				}
			}
			else if ( currentCRC != p->initialCRC )
			{
				Sys_Error( "%s has been modified since starting the engine.  Consider running system diagnostics to check for faulty hardware.\n", mod->name );
				return NULL;
			}
		}
	}

	if ( developer.value > 1 )
		Con_DPrintf( "loading %s\n", mod->name );

	COM_FileBase( mod->name, loadname );
	loadmodel = mod;
	mod->needload = NL_PRESENT;

	switch ( LittleLong( *buf ) )
	{
	case IDALIASHEADER:
		Mod_LoadAliasModel( mod, buf );
		break;
	case IDSPRITEHEADER:
		Mod_LoadSpriteModel( mod, buf );
		break;
	case IDSTUDIOHEADER:
		Mod_LoadStudioModel( mod, buf );
		break;
	default:
		DT_LoadDetailMapFile( loadname );
		Mod_LoadBrushModel( mod, buf );
		break;
	}

	if ( hFile )
	{
		FS_ReleaseReadBuffer( hFile, buf );
		FS_Close( hFile );
	}
	return mod;
}

void Mod_MarkClient( model_t *pModel )
{
	pModel->needload = NL_CLIENT;
}

model_t *Mod_ForName( const char *name, qboolean crash, qboolean trackCRC )
{
	model_t *mod;

	mod = Mod_FindName( trackCRC, name );
	return Mod_LoadModel( mod, crash, trackCRC );
}

byte *mod_base;

cachewad_t ad_wad;
static int tested;
static int ad_enabled;

void Mod_AdInit( void )
{
	int i;
	char *s;
	static char filename[260];

	tested = 1;
	i = COM_CheckParm( "-ad" );
	if ( !i )
		return;
	s = com_argv[i + 1];
	if ( !s || !*s )
		return;

	snprintf( filename, sizeof( filename ), "%s", s );
	if ( (int)FS_FileSize( filename ) <= 0 )
	{
		Con_Printf( "No -ad file specified, skipping\n" );
		return;
	}
	Draw_CacheWadInit( filename, 16, &ad_wad );
	Draw_CacheWadHandler( &ad_wad, Draw_MiptexTexture, sizeof(texture_t) - sizeof(miptex_t) );
	ad_enabled = 1;
}

void Mod_AdSwap( texture_t *src, int pixels, unsigned char **rawtex, unsigned char **pPal, int entries )
{
	texture_t *tex;
	if ( !tested )
		return;
	tex = Draw_CacheGet( &ad_wad, Draw_CacheIndex( &ad_wad, "img" ) );
	if ( !tex )
		return;

	*rawtex = (byte *)( tex + 1 );
	*pPal = (byte *)( tex + 1 ) + pixels + 2;
}

void Mod_LoadTextures( lump_t *l )
{
	int i, j, pixels, palette, num, max, altmax;
	miptex_t *mt;
	texture_t *tx, *tx2;
	texture_t *anims[10], *altanims[10];
	dmiptexlump_t *m;
	byte dtexdata[349002];
	byte *pPal;
	qboolean wads_parsed = false;
	double starttime = Sys_FloatTime();
	unsigned char *rawtex;
	qboolean IsCzeroAndIsSkyCullAndIsD3D;

	if ( !tested )
		Mod_AdInit();

	if ( !l->filelen )
	{
		loadmodel->textures = NULL;
		return;
	}

	m = (dmiptexlump_t *)( mod_base + l->fileofs );
	m->nummiptex = LittleLong( m->nummiptex );
	loadmodel->numtextures = m->nummiptex;
	loadmodel->textures = Hunk_AllocName( m->nummiptex * sizeof( *loadmodel->textures ), loadname );

	for ( i = 0; i < m->nummiptex; i++ )
	{
		m->dataofs[i] = LittleLong( m->dataofs[i] );
		if ( m->dataofs[i] == -1 )
			continue;
		mt = (miptex_t *)( (byte *)m + m->dataofs[i] );

		if ( r_wadtextures.value || !LittleLong( mt->offsets[0] ) )
		{
			if ( !wads_parsed )
			{
				TEX_InitFromWad( wadpath );
				TEX_AddAnimatingTextures();
				wads_parsed = true;
			}
			if ( !TEX_LoadLump( mt->name, dtexdata, sizeof( dtexdata ) ) )
			{
				m->dataofs[i] = -1;
				continue;
			}
			mt = (miptex_t *)dtexdata;
		}

		mt->width = LittleLong( mt->width );
		mt->height = LittleLong( mt->height );
		for ( j = 0; j < 4; j++ )
			mt->offsets[j] = LittleLong( mt->offsets[j] );
		if ( ( mt->width & 15 ) || ( mt->height & 15 ) )
			Sys_Error( "Texture %s is not 16 aligned", mt->name );

		pixels = mt->width * mt->height / 64 * 85;
		palette = *(unsigned short *)( (byte *)( mt + 1 ) + pixels ) * 3;

		tx = Hunk_AllocName( sizeof( texture_t ) + palette, loadname );
		loadmodel->textures[i] = tx;
		Q_memcpy( tx->name, mt->name, sizeof( tx->name ) );
		tx->width = mt->width;
		tx->height = mt->height;

		pPal = (byte *)( mt + 1 ) + pixels + 2;
		tx->pPal = (byte *)( tx + 1 );
		Q_memcpy( tx->pPal, pPal, palette );
		rawtex = (byte *)( mt + 1 );
		if ( ad_enabled && !Q_stricmp( tx->name, "DEFAULT" ) )
			Mod_AdSwap( tx, pixels, &rawtex, &pPal, palette );

		// The Linux build records the Direct3D sky flag as constant false.
		IsCzeroAndIsSkyCullAndIsD3D = false;
		if ( !Q_strncmp( mt->name, "sky", 3 ) )
			R_InitSky();
		else
		{
			texture_mode = GL_LINEAR_MIPMAP_NEAREST;
			if ( mt->name[0] == '{' )
				tx->gl_texturenum = GL_LoadTexture( mt->name, GLT_WORLD, tx->width, tx->height, rawtex, 1, 1, pPal );
			else
				tx->gl_texturenum = GL_LoadTexture( mt->name, GLT_WORLD, tx->width, tx->height, rawtex, 1, 0, pPal );
			texture_mode = GL_LINEAR;
		}
		DT_LoadDetailTexture( mt->name, tx->gl_texturenum );
	}

	if ( wads_parsed )
		TEX_CleanupWadInfo();

	// Group normal and alternate frames by the part after the sequence number.
	for ( i = 0; i < m->nummiptex; i++ )
	{
		tx = loadmodel->textures[i];
		if ( !tx || ( tx->name[0] != '+' && tx->name[0] != '-' ) )
			continue;
		if ( tx->anim_next )
			continue;

		Q_memset( anims, 0, sizeof( anims ) );
		Q_memset( altanims, 0, sizeof( altanims ) );

		max = tx->name[1];
		altmax = 0;
		if ( max >= 'a' && max <= 'z' )
			max -= 'a' - 'A';
		if ( max >= '0' && max <= '9' )
		{
			max -= '0';
			anims[max] = tx;
			max++;
		}
		else if ( max >= 'A' && max <= 'J' )
		{
			altmax = max - 'A';
			max = 0;
			altanims[altmax] = tx;
			altmax++;
		}
		else
			Sys_Error( "Bad animating texture %s", tx->name );

		for ( j = i + 1; j < m->nummiptex; j++ )
		{
			tx2 = loadmodel->textures[j];
			if ( !tx2 || ( tx2->name[0] != '+' && tx2->name[0] != '-' ) )
				continue;
			if ( Q_strcmp( tx2->name + 2, tx->name + 2 ) )
				continue;

			num = tx2->name[1];
			if ( num >= 'a' && num <= 'z' )
				num -= 'a' - 'A';
			if ( num >= '0' && num <= '9' )
			{
				num -= '0';
				anims[num] = tx2;
				if ( num >= max )
					max = num + 1;
			}
			else if ( num >= 'A' && num <= 'J' )
			{
				num -= 'A';
				altanims[num] = tx2;
				altmax = num >= altmax ? num + 1 : altmax;
			}
			else
				Sys_Error( "Bad animating texture %s", tx->name );
		}

		for ( j = 0; j < max; j++ )
		{
			tx2 = anims[j];
			if ( !tx2 )
				Sys_Error( "Missing frame %i of %s", j, tx->name );
			tx2->anim_total = max;
			tx2->anim_min = j;
			tx2->anim_max = j + 1;
			tx2->anim_next = anims[(j + 1) % max];
			if ( altmax )
				tx2->alternate_anims = altanims[0];
		}
		for ( j = 0; j < altmax; j++ )
		{
			tx2 = altanims[j];
			if ( !tx2 )
				Sys_Error( "Missing frame %i of %s", j, tx->name );
			tx2->anim_total = altmax;
			tx2->anim_min = j;
			tx2->anim_max = j + 1;
			tx2->anim_next = altanims[(j + 1) % altmax];
			if ( max )
				tx2->alternate_anims = anims[0];
		}
	}
	Con_DPrintf( "Texture load: %6.1fms\n", ( Sys_FloatTime() - starttime ) * 1000.0 );
}

void Mod_LoadLighting( lump_t *l )
{
	if ( !l->filelen )
	{
		loadmodel->lightdata = NULL;
		return;
	}
	loadmodel->lightdata = Hunk_AllocName( l->filelen, loadname );
	Q_memcpy( loadmodel->lightdata, mod_base + l->fileofs, l->filelen );
}

void Mod_LoadVisibility( lump_t *l )
{
	if ( !l->filelen )
	{
		loadmodel->visdata = NULL;
		return;
	}
	loadmodel->visdata = Hunk_AllocName( l->filelen, loadname );
	Q_memcpy( loadmodel->visdata, mod_base + l->fileofs, l->filelen );
}

void Mod_LoadEntities( lump_t *l )
{
	char *pszInputStream;

	if ( !l->filelen )
	{
		loadmodel->entities = NULL;
		return;
	}
	loadmodel->entities = Hunk_AllocName( l->filelen, loadname );
	Q_memcpy( loadmodel->entities, mod_base + l->fileofs, l->filelen );

	if ( loadmodel->entities )
	{
		pszInputStream = COM_Parse( loadmodel->entities );
		while ( *pszInputStream )
		{
			if ( com_token[0] == '}' )
				break;
			if ( !Q_strcmp( com_token, "wad" ) )
			{
				COM_Parse( pszInputStream );
				if ( wadpath )
					Mem_Free( wadpath );
				wadpath = Mem_Strdup( com_token );
				break;
			}
			pszInputStream = COM_Parse( pszInputStream );
		}
	}
}

void Mod_LoadVertexes( lump_t *l )
{
	dvertex_t *in;
	mvertex_t *out;
	int i, count;

	in = (dvertex_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->vertexes = out;
	loadmodel->numvertexes = count;

	for ( i = 0; i < count; i++, in++, out++ )
	{
		out->position[0] = LittleFloat( in->point[0] );
		out->position[1] = LittleFloat( in->point[1] );
		out->position[2] = LittleFloat( in->point[2] );
	}
}

void Mod_LoadSubmodels( lump_t *l )
{
	dmodel_t *in, *out;
	int i, j, count;

	in = (dmodel_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->submodels = out;
	loadmodel->numsubmodels = count;

	for ( i = 0; i < count; i++, in++, out++ )
	{
		for ( j = 0; j < 3; j++ )
		{
			out->mins[j] = LittleFloat( in->mins[j] ) - 1;
			out->maxs[j] = LittleFloat( in->maxs[j] ) + 1;
			out->origin[j] = LittleFloat( in->origin[j] );
		}
		for ( j = 0; j < MAX_MAP_HULLS; j++ )
			out->headnode[j] = LittleLong( in->headnode[j] );
		out->visleafs = LittleLong( in->visleafs );
		out->firstface = LittleLong( in->firstface );
		out->numfaces = LittleLong( in->numfaces );
	}
}

void Mod_LoadEdges( lump_t *l )
{
	dedge_t *in;
	medge_t *out;
	int i, count;

	in = (dedge_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( ( count + 1 ) * sizeof( *out ), loadname );

	loadmodel->edges = out;
	loadmodel->numedges = count;

	for ( i = 0; i < count; i++, in++, out++ )
	{
		out->v[0] = LittleShort( in->v[0] );
		out->v[1] = LittleShort( in->v[1] );
	}
}

void Mod_LoadTexinfo( lump_t *l )
{
	texinfo_t *in;
	mtexinfo_t *out;
	int i, j, count;
	int miptex;
	float len1, len2;

	in = (texinfo_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->numtexinfo = count;
	loadmodel->texinfo = out;

	for ( i = 0; i < count; i++, in++, out++ )
	{
		for ( j = 0; j < 8; j++ )
			((float *)out->vecs)[j] = LittleFloat( ((float *)in->vecs)[j] );

		len1 = Length( out->vecs[0] );
		len2 = Length( out->vecs[1] );
		len1 = ( len1 + len2 ) / 2;
		if ( len1 < 0.32 )
			out->mipadjust = 4;
		else if ( len1 < 0.49 )
			out->mipadjust = 3;
		else if ( len1 < 0.99 )
			out->mipadjust = 2;
		else
			out->mipadjust = 1;

		miptex = LittleLong( in->miptex );
		out->flags = LittleLong( in->flags );
		if ( !loadmodel->textures )
		{
			out->texture = r_notexture_mip;
			out->flags = 0;
		}
		else
		{
			if ( miptex >= loadmodel->numtextures )
				Sys_Error( "miptex >= loadmodel->numtextures" );
			out->texture = loadmodel->textures[miptex];
			if ( !out->texture )
			{
				out->texture = r_notexture_mip;
				out->flags = 0;
			}
		}
	}
}

void CalcSurfaceExtents( msurface_t *s )
{
	float mins[2], maxs[2], val;
	int i, j, e;
	mvertex_t *v;
	mtexinfo_t *tex;
	int bmins[2], bmaxs[2];

	mins[0] = mins[1] = 999999;
	maxs[0] = maxs[1] = -99999;
	tex = s->texinfo;

	for ( i = 0; i < s->numedges; i++ )
	{
		e = loadmodel->surfedges[s->firstedge + i];
		if ( e >= 0 )
			v = &loadmodel->vertexes[loadmodel->edges[e].v[0]];
		else
			v = &loadmodel->vertexes[loadmodel->edges[-e].v[1]];

		for ( j = 0; j < 2; j++ )
		{
			val = v->position[0] * (double)tex->vecs[j][0]
				+ v->position[1] * (double)tex->vecs[j][1]
				+ v->position[2] * (double)tex->vecs[j][2]
				+ (double)tex->vecs[j][3];
			if ( val < mins[j] )
				mins[j] = val;
			if ( val > maxs[j] )
				maxs[j] = val;
		}
	}

	for ( i = 0; i < 2; i++ )
	{
		bmins[i] = floorf( mins[i] / 16 );
		bmaxs[i] = ceilf( maxs[i] / 16 );
		s->texturemins[i] = bmins[i] * 16;
		s->extents[i] = ( bmaxs[i] - bmins[i] ) * 16;
		if ( !( tex->flags & TEX_SPECIAL ) && s->extents[i] > 512 )
			Sys_Error( "Bad surface extents %d/%d at position (%d,%d,%d)",
				s->extents[0], s->extents[1], (int)v->position[0], (int)v->position[1], (int)v->position[2] );
	}
}

void Mod_LoadFaces( lump_t *l )
{
	dface_t *in;
	msurface_t *out;
	int i, count, surfnum;
	int planenum, side;
	qboolean IsCzeroAndIsSkyCullAndIsD3D;

	in = (dface_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->numsurfaces = count;
	loadmodel->surfaces = out;

	for ( surfnum = 0; surfnum < count; surfnum++, in++, out++ )
	{
		out->firstedge = LittleLong( in->firstedge );
		out->numedges = LittleShort( in->numedges );
		out->flags = 0;
		out->pdecals = NULL;

		out->displaylist.gl_displaylist = 0;
		out->displaylist.rendermode = 0;
		out->displaylist.scrolloffset = 0.0f;
		out->displaylist.renderDetailTexture = 0;

		planenum = LittleShort( in->planenum );
		side = LittleShort( in->side );
		if ( side )
			out->flags |= SURF_PLANEBACK;

		out->plane = loadmodel->planes + planenum;
		out->texinfo = loadmodel->texinfo + LittleShort( in->texinfo );

		CalcSurfaceExtents( out );

		for ( i = 0; i < MAXLIGHTMAPS; i++ )
			out->styles[i] = in->styles[i];
		i = LittleLong( in->lightofs );
		if ( i == -1 )
			out->samples = NULL;
		else
			out->samples = (color24 *)( (byte *)loadmodel->lightdata + i );

		IsCzeroAndIsSkyCullAndIsD3D = false;
		if ( !Q_strncmp( out->texinfo->texture->name, "sky", 3 ) )
		{
			out->flags |= SURF_DRAWSKY | SURF_DRAWTILED;
			continue;
		}
		if ( !Q_strncmp( out->texinfo->texture->name, "scroll", 6 ) )
		{
			out->flags |= SURF_DRAWTILED;
			continue;
		}
		if ( out->texinfo->texture->name[0] == '!'
			|| !strnicmp( out->texinfo->texture->name, "laser", 5 )
			|| !strnicmp( out->texinfo->texture->name, "water", 5 ) )
		{
			out->flags |= SURF_DRAWTURB;
			GL_SubdivideSurface( out );
			continue;
		}
		if ( out->texinfo->flags & TEX_SPECIAL )
			out->flags |= SURF_DRAWTILED;
	}
}

void Mod_SetParent( mnode_t *node, mnode_t *parent )
{
	node->parent = parent;
	if ( node->contents < 0 )
		return;
	Mod_SetParent( node->children[0], node );
	Mod_SetParent( node->children[1], node );
}

void Mod_LoadNodes( lump_t *l )
{
	int i, j, count, p;
	dnode_t *in;
	mnode_t *out;

	in = (dnode_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->nodes = out;
	loadmodel->numnodes = count;

	for ( i = 0; i < count; i++, in++, out++ )
	{
		for ( j = 0; j < 3; j++ )
		{
			out->minmaxs[j] = LittleShort( in->mins[j] );
			out->minmaxs[3+j] = LittleShort( in->maxs[j] );
		}

		p = LittleLong( in->planenum );
		out->plane = loadmodel->planes + p;
		out->firstsurface = LittleShort( in->firstface );
		out->numsurfaces = LittleShort( in->numfaces );
		for ( j = 0; j < 2; j++ )
		{
			p = LittleShort( in->children[j] );
			if ( p >= 0 )
				out->children[j] = loadmodel->nodes + p;
			else
				out->children[j] = (mnode_t *)( loadmodel->leafs + ( -1 - p ) );
		}
	}

	Mod_SetParent( loadmodel->nodes, NULL );
}

void Mod_LoadLeafs( lump_t *l )
{
	dleaf_t *in;
	mleaf_t *out;
	int i, j, count, p;

	in = (dleaf_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->numleafs = count;
	loadmodel->leafs = out;

	for ( i = 0; i < count; i++, out++, in++ )
	{
		for ( j = 0; j < 3; j++ )
		{
			out->minmaxs[j] = LittleShort( in->mins[j] );
			out->minmaxs[3+j] = LittleShort( in->maxs[j] );
		}

		out->contents = LittleLong( in->contents );
		out->firstmarksurface = loadmodel->marksurfaces + in->firstmarksurface;
		out->nummarksurfaces = LittleShort( in->nummarksurfaces );

		p = LittleLong( in->visofs );
		if ( p == -1 )
			out->compressed_vis = NULL;
		else
			out->compressed_vis = loadmodel->visdata + p;
		out->efrags = NULL;
		for ( j = 0; j < NUM_AMBIENTS; j++ )
			out->ambient_sound_level[j] = in->ambient_level[j];
	}
}

void Mod_LoadClipnodes( lump_t *l )
{
	dclipnode_t *in, *out;
	int i, count;
	hull_t *hull;

	in = (dclipnode_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->clipnodes = out;
	loadmodel->numclipnodes = count;

	hull = &loadmodel->hulls[1];
	hull->clipnodes = out;
	hull->firstclipnode = 0;
	hull->lastclipnode = count - 1;
	hull->planes = loadmodel->planes;
	hull->clip_mins[0] = -16;
	hull->clip_mins[1] = -16;
	hull->clip_mins[2] = -36;
	hull->clip_maxs[0] = 16;
	hull->clip_maxs[1] = 16;
	hull->clip_maxs[2] = 36;

	hull = &loadmodel->hulls[2];
	hull->clipnodes = out;
	hull->firstclipnode = 0;
	hull->lastclipnode = count - 1;
	hull->planes = loadmodel->planes;
	hull->clip_mins[0] = -32;
	hull->clip_mins[1] = -32;
	hull->clip_mins[2] = -32;
	hull->clip_maxs[0] = 32;
	hull->clip_maxs[1] = 32;
	hull->clip_maxs[2] = 32;

	hull = &loadmodel->hulls[3];
	hull->clipnodes = out;
	hull->firstclipnode = 0;
	hull->lastclipnode = count - 1;
	hull->planes = loadmodel->planes;
	hull->clip_mins[0] = -16;
	hull->clip_mins[1] = -16;
	hull->clip_mins[2] = -18;
	hull->clip_maxs[0] = 16;
	hull->clip_maxs[1] = 16;
	hull->clip_maxs[2] = 18;

	for ( i = 0; i < count; i++, out++, in++ )
	{
		out->planenum = LittleLong( in->planenum );
		out->children[0] = LittleShort( in->children[0] );
		out->children[1] = LittleShort( in->children[1] );
	}
}

void Mod_MakeHull0( void )
{
	mnode_t *in, *child;
	dclipnode_t *out;
	int i, j, count;
	hull_t *hull;

	hull = &loadmodel->hulls[0];
	in = loadmodel->nodes;
	count = loadmodel->numnodes;
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	hull->clipnodes = out;
	hull->firstclipnode = 0;
	hull->lastclipnode = count - 1;
	hull->planes = loadmodel->planes;

	for ( i = 0; i < count; i++, out++, in++ )
	{
		out->planenum = in->plane - loadmodel->planes;
		for ( j = 0; j < 2; j++ )
		{
			child = in->children[j];
			if ( child->contents < 0 )
				out->children[j] = child->contents;
			else
				out->children[j] = child - loadmodel->nodes;
		}
	}
}

void Mod_LoadMarksurfaces( lump_t *l )
{
	int i, j, count;
	short *in;
	msurface_t **out;

	in = (short *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->nummarksurfaces = count;
	loadmodel->marksurfaces = out;

	for ( i = 0; i < count; i++ )
	{
		j = LittleShort( in[i] );
		if ( j >= loadmodel->numsurfaces )
			Sys_Error( "Mod_ParseMarksurfaces: bad surface number" );
		out[i] = loadmodel->surfaces + j;
	}
}

void Mod_LoadSurfedges( lump_t *l )
{
	int i, count;
	int *in, *out;

	in = (int *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * sizeof( *out ), loadname );

	loadmodel->surfedges = out;
	loadmodel->numsurfedges = count;

	for ( i = 0; i < count; i++ )
	{
		out[i] = LittleLong( in[i] );
	}
}

void Mod_LoadPlanes( lump_t *l )
{
	int i, j;
	mplane_t *out;
	dplane_t *in;
	int count, bits;

	in = (dplane_t *)( mod_base + l->fileofs );
	if ( l->filelen % sizeof( *in ) )
		Sys_Error( "MOD_LoadBmodel: funny lump size in %s", loadmodel->name );
	count = l->filelen / sizeof( *in );
	out = Hunk_AllocName( count * 2 * sizeof( *out ), loadname );

	loadmodel->planes = out;
	loadmodel->numplanes = count;

	for ( i = 0; i < count; i++, in++, out++ )
	{
		bits = 0;
		for ( j = 0; j < 3; j++ )
		{
			out->normal[j] = LittleFloat( in->normal[j] );
			if ( out->normal[j] < 0 )
				bits |= 1 << j;
		}
		out->dist = LittleFloat( in->dist );
		out->type = LittleLong( in->type );
		out->signbits = bits;
	}
}

float RadiusFromBounds( vec_t *mins, vec_t *maxs )
{
	int i;
	vec3_t corner;

	for ( i = 0; i < 3; i++ )
		corner[i] = fabs( mins[i] ) > fabs( maxs[i] ) ? fabs( mins[i] ) : fabs( maxs[i] );
	return Length( corner );
}

void Mod_LoadBrushModel( model_t *mod, void *buffer )
{
	int i, j;
	dheader_t *header;
	dmodel_t *bm;

	loadmodel->type = mod_brush;
	header = buffer;
	i = LittleLong( header->version );
	if ( i != BSPVERSION && i != 29 )
	{
		if ( cls.state != ca_dedicated )
		{
			COM_ExplainDisconnection( true, "Mod_LoadBrushModel: %s has wrong version number (%i should be %i)\n", mod->name, i, BSPVERSION );
			CL_Disconnect();
		}
		return;
	}

	mod_base = buffer;
	for ( i = 0; i < sizeof( dheader_t ) / 4; i++ )
		((int *)header)[i] = LittleLong( ((int *)header)[i] );

	Mod_LoadVertexes( &header->lumps[LUMP_VERTEXES] );
	Mod_LoadEdges( &header->lumps[LUMP_EDGES] );
	Mod_LoadSurfedges( &header->lumps[LUMP_SURFEDGES] );

	// Blue Shift exchanges the first two lump indices.
	if ( !stricmp( com_gamedir, "bshift" ) )
	{
		Mod_LoadEntities( &header->lumps[LUMP_PLANES] );
		Mod_LoadTextures( &header->lumps[LUMP_TEXTURES] );
		Mod_LoadLighting( &header->lumps[LUMP_LIGHTING] );
		Mod_LoadPlanes( &header->lumps[LUMP_ENTITIES] );
	}
	else
	{
		Mod_LoadEntities( &header->lumps[LUMP_ENTITIES] );
		Mod_LoadTextures( &header->lumps[LUMP_TEXTURES] );
		Mod_LoadLighting( &header->lumps[LUMP_LIGHTING] );
		Mod_LoadPlanes( &header->lumps[LUMP_PLANES] );
	}

	Mod_LoadTexinfo( &header->lumps[LUMP_TEXINFO] );
	Mod_LoadFaces( &header->lumps[LUMP_FACES] );
	Mod_LoadMarksurfaces( &header->lumps[LUMP_MARKSURFACES] );
	Mod_LoadVisibility( &header->lumps[LUMP_VISIBILITY] );
	Mod_LoadLeafs( &header->lumps[LUMP_LEAFS] );
	Mod_LoadNodes( &header->lumps[LUMP_NODES] );
	Mod_LoadClipnodes( &header->lumps[LUMP_CLIPNODES] );
	Mod_LoadSubmodels( &header->lumps[LUMP_MODELS] );

	for ( i = 0; i < mod->numsurfaces; i++ )
	{
		if ( mod->surfaces[i].firstedge + mod->surfaces[i].numedges > mod->numsurfedges )
			Sys_Error( "MOD_LoadBrushModel: more surfedges referenced than loaded in %s", mod->name );
	}
	for ( i = 0; i < mod->numleafs; i++ )
	{
		int firstmarksurface = mod->leafs[i].firstmarksurface - mod->marksurfaces;
		if ( firstmarksurface + mod->leafs[i].nummarksurfaces > mod->nummarksurfaces )
			Sys_Error( "MOD_LoadBrushModel: more marksurfaces referenced than loaded in %s", mod->name );
	}
	for ( i = 0; i < mod->numnodes; i++ )
	{
		if ( mod->nodes[i].firstsurface + mod->nodes[i].numsurfaces > mod->numsurfaces )
			Sys_Error( "MOD_LoadBrushModel: more surfaces referenced than loaded in %s", mod->name );
	}
	for ( i = 0; i < mod->numsubmodels; i++ )
	{
		if ( mod->submodels[i].firstface + mod->submodels[i].numfaces > mod->numsurfaces )
			Sys_Error( "MOD_LoadBrushModel: more faces referenced than loaded in %s", mod->name );
	}

	Mod_MakeHull0();

	mod->numframes = 2;
	mod->flags = 0;
	for ( i = 0; i < mod->numsubmodels; i++ )
	{
		bm = &mod->submodels[i];
		mod->hulls[0].firstclipnode = bm->headnode[0];
		for ( j = 1; j < MAX_MAP_HULLS; j++ )
		{
			mod->hulls[j].firstclipnode = bm->headnode[j];
			mod->hulls[j].lastclipnode = mod->numclipnodes - 1;
		}
		mod->firstmodelsurface = bm->firstface;
		mod->nummodelsurfaces = bm->numfaces;
		VectorCopy( bm->maxs, mod->maxs );
		VectorCopy( bm->mins, mod->mins );
		mod->radius = RadiusFromBounds( mod->mins, mod->maxs );
		mod->numleafs = bm->visleafs;

		if ( i < mod->numsubmodels - 1 )
		{
			char name[10];
			snprintf( name, sizeof( name ), "*%i", i + 1 );
			loadmodel = Mod_FindName( false, name );
			*loadmodel = *mod;
			Q_strncpy( loadmodel->name, name, sizeof( loadmodel->name ) - 1 );
			loadmodel->name[sizeof( loadmodel->name ) - 1] = 0;
			mod = loadmodel;
		}
	}
}

#define ALIAS_VERSION 6
#define MAXALIASVERTS 1024
#define MAXALIASTRIS 2048
#define MAXALIASFRAMES 256
#define MAXALIASSKINS 32
#define MAX_LBM_HEIGHT 480

aliashdr_t *pheader;
stvert_t stverts[MAXALIASVERTS];
mtriangle_t triangles[MAXALIASTRIS];
trivertx_t *poseverts[MAXALIASFRAMES];
int posenum;

void *Mod_LoadAliasFrame( void *pin, maliasframedesc_t *frame )
{
	trivertx_t *pinframe;
	int i;
	daliasframe_t *pdaliasframe = pin;

	Q_strncpy( frame->name, pdaliasframe->name, sizeof( frame->name ) - 1 );
	frame->name[sizeof( frame->name ) - 1] = 0;
	frame->firstpose = posenum;
	frame->numposes = 1;

	// Both bound copies target bboxmin in this renderer.
	for ( i = 0; i < 3; i++ )
	{
		frame->bboxmin.v[i] = pdaliasframe->bboxmin.v[i];
		frame->bboxmin.v[i] = pdaliasframe->bboxmax.v[i];
	}

	pinframe = (trivertx_t *)( pdaliasframe + 1 );
	poseverts[posenum] = pinframe;
	posenum++;
	return pinframe + pheader->numverts;
}

void *Mod_LoadAliasGroup( void *pin, maliasframedesc_t *frame )
{
	daliasgroup_t *pingroup = pin;
	int i, numframes;
	daliasinterval_t *pin_intervals;
	void *ptemp;

	numframes = LittleLong( pingroup->numframes );
	frame->firstpose = posenum;
	frame->numposes = numframes;
	for ( i = 0; i < 3; i++ )
	{
		frame->bboxmin.v[i] = pingroup->bboxmin.v[i];
		frame->bboxmin.v[i] = pingroup->bboxmax.v[i];
	}

	pin_intervals = (daliasinterval_t *)( pingroup + 1 );
	frame->interval = LittleFloat( pin_intervals->interval );
	ptemp = pin_intervals + numframes;
	for ( i = 0; i < numframes; i++ )
	{
		poseverts[posenum++] = (trivertx_t *)( (daliasframe_t *)ptemp + 1 );
		ptemp = (trivertx_t *)( (daliasframe_t *)ptemp + 1 ) + pheader->numverts;
	}
	return ptemp;
}

byte player_8bit_texels[64000];

typedef struct
{
	short x, y;
} floodfill_t;

#define FLOODFILL_FIFO_SIZE 4096
#define FLOODFILL_FIFO_MASK ( FLOODFILL_FIFO_SIZE - 1 )

#define FLOODFILL_STEP(offset, dx, dy) \
	if ( pos[offset] == fillcolor ) \
	{ \
		pos[offset] = 255; \
		fifo[inpt].x = x + (dx); \
		fifo[inpt].y = y + (dy); \
		inpt = (inpt + 1) & FLOODFILL_FIFO_MASK; \
	} \
	else if ( pos[offset] != 255 ) \
		fdc = pos[offset]

void Mod_FloodFillSkin( byte *skin, int skinwidth, int skinheight )
{
	byte fillcolor = *skin;
	floodfill_t fifo[FLOODFILL_FIFO_SIZE];
	int inpt = 0, outpt = 0;
	int filledcolor = 0;

	if ( fillcolor == filledcolor || fillcolor == 255 )
		return;

	fifo[inpt].x = 0;
	fifo[inpt].y = 0;
	inpt = (inpt + 1) & FLOODFILL_FIFO_MASK;

	while ( outpt != inpt )
	{
		int x = fifo[outpt].x;
		int y = fifo[outpt].y;
		int fdc = filledcolor;
		byte *pos = &skin[x + skinwidth * y];
		outpt = (outpt + 1) & FLOODFILL_FIFO_MASK;

		if ( x > 0 ) { FLOODFILL_STEP( -1, -1, 0 ); }
		if ( x < skinwidth - 1 ) { FLOODFILL_STEP( 1, 1, 0 ); }
		if ( y > 0 ) { FLOODFILL_STEP( -skinwidth, 0, -1 ); }
		if ( y < skinheight - 1 ) { FLOODFILL_STEP( skinwidth, 0, 1 ); }
		*pos = fdc;
	}
}

void *Mod_LoadAllSkins( int numskins, daliasskintype_t *pskintype )
{
	int i;
	char name[32];
	int s;
	byte *skin;

	skin = (byte *)( pskintype + 1 );
	if ( numskins < 1 || numskins > MAXALIASSKINS )
		Sys_Error( "Mod_LoadAliasModel: Invalid # of skins: %d\n", numskins );

	for ( i = 0; i < numskins; i++ )
	{
		Mod_FloodFillSkin( skin, pheader->skinwidth, pheader->skinheight );
		s = pheader->skinwidth * pheader->skinheight;
		if ( !Q_strcmp( loadmodel->name, "progs/player.mdl" ) )
		{
			if ( s > sizeof( player_8bit_texels ) )
				Sys_Error( "Player skin too large" );
			Q_memcpy( player_8bit_texels, pskintype + 1, s );
		}
		snprintf( name, sizeof( name ), "%s_%i", loadmodel->name, i );
		pheader->gl_texturenum[i] = GL_LoadTexture( name, GLT_STUDIO, pheader->skinwidth, pheader->skinheight,
			(byte *)( pskintype + 1 ), 1, 0, NULL );
		pskintype = (daliasskintype_t *)( (byte *)( pskintype + 1 ) + s );
	}
	return pskintype;
}

void Mod_LoadAliasModel( model_t *mod, void *buffer )
{
	int i, j;
	mdl_t *pinmodel;
	stvert_t *pinstverts;
	dtriangle_t *pintriangles;
	int version, numframes, size;
	daliasframetype_t *pframetype;
	daliasskintype_t *pskintype;
	int start, end, total;

	start = Hunk_LowMark();
	pinmodel = buffer;
	version = LittleLong( pinmodel->version );
	if ( version != ALIAS_VERSION )
		Sys_Error( "Mod_LoadAliasModel: Model %s has wrong version number (%i should be %i)",
			mod->name, version, ALIAS_VERSION );

	size = sizeof( *pheader ) + (LittleLong( pinmodel->numframes ) - 1) * sizeof( pheader->frames[0] );
	pheader = Hunk_AllocName( size, loadname );
	mod->flags = LittleLong( pinmodel->flags );
	pheader->boundingradius = LittleFloat( pinmodel->boundingradius );
	pheader->numskins = LittleLong( pinmodel->numskins );
	pheader->skinwidth = LittleLong( pinmodel->skinwidth );
	pheader->skinheight = LittleLong( pinmodel->skinheight );
	if ( pheader->skinheight > MAX_LBM_HEIGHT )
		Sys_Error( "Mod_LoadAliasModel: Model %s has a skin taller than %d", mod->name, MAX_LBM_HEIGHT );

	pheader->numverts = LittleLong( pinmodel->numverts );
	if ( pheader->numverts <= 0 )
		Sys_Error( "Mod_LoadAliasModel: Model %s has no vertices: %d", mod->name, pheader->numverts );
	if ( pheader->numverts > MAXALIASVERTS )
		Sys_Error( "Mod_LoadAliasModel: Model %s has too many vertices: %d", mod->name, pheader->numverts );

	pheader->numtris = LittleLong( pinmodel->numtris );
	if ( pheader->numtris <= 0 )
		Sys_Error( "Mod_LoadAliasModel: Model %s has no triangles: %d", mod->name, pheader->numtris );
	if ( pheader->numtris > MAXALIASTRIS )
		Sys_Error( "Mod_LoadAliasModel: Model %s has too many triangles: %d", mod->name, pheader->numtris );

	pheader->numframes = LittleLong( pinmodel->numframes );
	if ( pheader->numframes <= 0 )
		Sys_Error( "Mod_LoadAliasModel: Model %s has no frames: %d", mod->name, pheader->numframes );
	if ( pheader->numframes > MAXALIASFRAMES )
		Sys_Error( "Mod_LoadAliasModel: Model %s has too many frames: %d", mod->name, pheader->numframes );

	pheader->size = LittleFloat( pinmodel->size ) * (1.0 / 11.0);
	mod->synctype = LittleLong( pinmodel->synctype );
	mod->numframes = pheader->numframes;
	for ( i = 0; i < 3; i++ )
	{
		pheader->scale[i] = LittleFloat( pinmodel->scale[i] );
		pheader->scale_origin[i] = LittleFloat( pinmodel->scale_origin[i] );
		pheader->eyeposition[i] = LittleFloat( pinmodel->eyeposition[i] );
	}

	pskintype = (daliasskintype_t *)( pinmodel + 1 );
	pinstverts = Mod_LoadAllSkins( pheader->numskins, pskintype );
	for ( i = 0; i < pheader->numverts; i++ )
	{
		stverts[i].onseam = LittleLong( pinstverts[i].onseam );
		stverts[i].s = LittleLong( pinstverts[i].s );
		stverts[i].t = LittleLong( pinstverts[i].t );
	}
	pintriangles = (dtriangle_t *)( pinstverts + pheader->numverts );
	// Scout reloads the triangle count after the LittleLong callbacks.
	for ( i = 0; i < ((const volatile aliashdr_t *)pheader)->numtris; i++, pintriangles++ )
	{
		triangles[i].facesfront = LittleLong( pintriangles->facesfront );
		for ( j = 0; j < 3; j++ )
			triangles[i].vertindex[j] = LittleLong( pintriangles->vertindex[j] );
	}

	pframetype = (daliasframetype_t *)pintriangles;
	// The original Scout loop never decodes poses. Its discarded bound
	// is unknown. Keep the header's frame count and skip the pose data.
	posenum = 0;
	numframes = 0;
	for ( i = 0; i < numframes; i++ )
	{
		if ( LittleLong( pframetype->type ) == ALIAS_SINGLE )
			pframetype = Mod_LoadAliasFrame( pframetype + 1, &pheader->frames[i] );
		else
			pframetype = Mod_LoadAliasGroup( pframetype + 1, &pheader->frames[i] );
	}
	pheader->numposes = posenum;
	mod->type = mod_alias;
	mod->mins[0] = mod->mins[1] = mod->mins[2] = -16;
	mod->maxs[0] = mod->maxs[1] = mod->maxs[2] = 16;

	GL_MakeAliasModelDisplayLists( mod, pheader );
	end = Hunk_LowMark();
	total = end - start;
	Cache_Alloc( &mod->cache, total, loadname );
	if ( !mod->cache.data )
		return;
	Q_memcpy( mod->cache.data, pheader, total );
	Hunk_FreeToLowMark( start );
}

byte *pspritepal;

void Mod_SpriteTextureName( char *pszName, int nNameSize, const char *pcszModelName, int framenum )
{
	snprintf( pszName, nNameSize, "%s_%i", pcszModelName, framenum );
}

void *Mod_LoadSpriteFrame( void *pin, mspriteframe_t **ppframe, int framenum )
{
	dspriteframe_t *pinframe;
	mspriteframe_t *pspriteframe;
	int width, height, size, origin[2];
	int textureType;
	byte *pdata, *ppal;
	char name[256];
	byte bPal[768];

	Q_memcpy( bPal, pspritepal, sizeof( bPal ) );
	ppal = bPal;
	pinframe = pin;
	width = LittleLong( pinframe->width );
	height = LittleLong( pinframe->height );
	size = width * height;
	pspriteframe = Hunk_AllocName( sizeof( *pspriteframe ), loadname );
	Q_memset( pspriteframe, 0, sizeof( *pspriteframe ) );
	*ppframe = pspriteframe;

	pspriteframe->width = width;
	pspriteframe->height = height;
	origin[0] = LittleLong( pinframe->origin[0] );
	origin[1] = LittleLong( pinframe->origin[1] );

	pspriteframe->up = origin[1];
	pspriteframe->down = origin[1] - height;
	pspriteframe->left = origin[0];
	pspriteframe->right = width + origin[0];

	Mod_SpriteTextureName( name, sizeof( name ), loadmodel->name, framenum );
	pdata = (byte *)( pinframe + 1 );
	// Original i386 behavior. Only these four formats assign textureType.
	// An unknown format passes an indeterminate value to GL_LoadTexture.
	switch ( gSpriteTextureFormat )
	{
	case SPR_NORMAL:
	case SPR_ADDITIVE:
		textureType = 0;
		break;
	case SPR_INDEXALPHA:
		textureType = 3;
		break;
	case SPR_ALPHTEST:
		textureType = 1;
		break;
	}

	if ( gSpriteMipMap )
		pspriteframe->gl_texturenum = GL_LoadTexture( name, GLT_SPRITE, width, height, pdata, gSpriteMipMap, textureType, ppal );
	else
		pspriteframe->gl_texturenum = GL_LoadTexture( name, GLT_HUDSPRITE, width, height, pdata, 0, textureType, ppal );
	return (byte *)(pinframe + 1) + size;
}

void Mod_UnloadSpriteTextures( model_t *pModel )
{
	int i;
	msprite_t *pSprite;
	char name[256];

	if ( pModel->type != mod_sprite )
		return;
	pModel->needload = NL_NEEDS_LOADED;
	pSprite = pModel->cache.data;
	if ( !pSprite )
		return;
	{
		for ( i = 0; i < pSprite->numframes; i++ )
		{
			Mod_SpriteTextureName( name, sizeof( name ), pModel->name, i );
			GL_UnloadTexture( name );
		}
	}
}

void *Mod_LoadSpriteGroup( void *pin, mspriteframe_t **ppframe, int framenum )
{
	dspritegroup_t *pingroup;
	mspritegroup_t *pspritegroup;
	int i, numframes;
	dspriteinterval_t *pin_intervals;
	float *poutintervals;
	void *ptemp;

	pingroup = pin;
	numframes = LittleLong( pingroup->numframes );
	pspritegroup = Hunk_AllocName( sizeof( *pspritegroup ) +
		( numframes - 1 ) * sizeof( pspritegroup->frames[0] ), loadname );
	pspritegroup->numframes = numframes;
	*ppframe = (mspriteframe_t *)pspritegroup;

	pin_intervals = (dspriteinterval_t *)( pingroup + 1 );
	poutintervals = Hunk_AllocName( numframes * sizeof( float ), loadname );
	pspritegroup->intervals = poutintervals;
	for ( i = 0; i < numframes; i++ )
	{
		*poutintervals = LittleFloat( pin_intervals->interval );
		if ( *poutintervals <= 0 )
			Sys_Error( "Mod_LoadSpriteGroup: interval<=0" );
		poutintervals++;
		pin_intervals++;
	}

	ptemp = pin_intervals;
	for ( i = 0; i < numframes; i++ )
		ptemp = Mod_LoadSpriteFrame( ptemp, &pspritegroup->frames[i], framenum * 100 + i );
	return ptemp;
}

#define SPRITE_VERSION 2

void Mod_LoadSpriteModel( model_t *mod, void *buffer )
{
	int i, version;
	dsprite_t *pin;
	msprite_t *psprite;
	int numframes, size, palsize;
	dspriteframetype_t *pframetype;

	pin = buffer;
	version = LittleLong( pin->version );
	if ( version != SPRITE_VERSION )
		Sys_Error( "%s has wrong version number (%i should be %i)", mod->name, version, SPRITE_VERSION );

	numframes = LittleLong( pin->numframes );
	size = sizeof( *psprite ) + ( numframes - 1 ) * sizeof( psprite->frames[0] );
	palsize = *(short *)( pin + 1 ) * 3 + 2;
	psprite = Hunk_AllocName( size + palsize, loadname );
	mod->cache.data = psprite;

	psprite->type = LittleLong( pin->type );
	gSpriteTextureFormat = psprite->texFormat = LittleLong( pin->texFormat );
	psprite->maxwidth = LittleLong( pin->width );
	psprite->maxheight = LittleLong( pin->height );
	psprite->beamlength = LittleFloat( pin->beamlength );
	mod->synctype = LittleLong( pin->synctype );
	psprite->numframes = numframes;

	mod->mins[0] = mod->mins[1] = -psprite->maxwidth / 2;
	mod->maxs[0] = mod->maxs[1] = psprite->maxwidth / 2;
	mod->mins[2] = -psprite->maxheight / 2;
	mod->maxs[2] = psprite->maxheight / 2;

	psprite->paloffset = size + sizeof( short );
	pspritepal = (byte *)psprite + size;
	Q_memcpy( pspritepal, (byte *)( pin + 1 ) + 2, palsize );

	if ( numframes < 1 )
		Sys_Error( "Mod_LoadSpriteModel: Invalid # of frames: %d\n", numframes );
	mod->numframes = numframes;
	mod->flags = 0;

	pframetype = (dspriteframetype_t *)( (byte *)( pin + 1 ) + palsize );
	for ( i = 0; i < numframes; i++ )
	{
		spriteframetype_t frametype = LittleLong( pframetype->type );
		psprite->frames[i].type = frametype;
		if ( frametype == SPR_SINGLE )
			pframetype = Mod_LoadSpriteFrame( pframetype + 1, &psprite->frames[i].frameptr, i );
		else
			pframetype = Mod_LoadSpriteGroup( pframetype + 1, &psprite->frames[i].frameptr, i );
	}
	mod->type = mod_sprite;
}

void Mod_Print( void )
{
	int i;
	model_t *mod;

	Con_Printf( "Cached models:\n" );
	for ( i = 0, mod = mod_known; i < mod_numknown; i++, mod++ )
	{
		Con_Printf( "%8p : %s", mod->cache.data, mod->name );
		if ( mod->needload & NL_UNREFERENCED )
			Con_Printf( " (!R)" );
		if ( mod->needload & NL_NEEDS_LOADED )
			Con_Printf( " (!P)" );
		Con_Printf( "\n" );
	}
}
