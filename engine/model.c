#include "engine_api.h"
#include "cmd.h"
#include "cvar.h"
#include "../common/stricmp.h"
#ifdef SW_ENGINE
#include "studio.h"
#include "vid.h"
#else
#include "d_local.h"
#ifdef SW_ENGINE
#include "d_iface.h"
#endif
#include "r_local.h"
#include "r_studio.h"
#endif
#include "sv_proto.h"
#include "wad.h"
#include "host_cmd.h"
#include "pm_defs.h"

#ifdef SW_ENGINE
void SW_Mod_Init( void );
extern int r_pixbytes;
extern cvar_t r_wadtextures;
#endif
extern int g_bIsCStrike;
void Mod_LoadStudioModel( model_t *mod, void *buffer );
qboolean IsGameSubscribed( const char *game );

#define IDALIASHEADER  0x4f504449 // IDPO
#define IDSPRITEHEADER 0x50534449 // IDSP
#define IDSTUDIOHEADER 0x54534449 // IDST

model_t *loadmodel;
char loadname[32];
char *wadpath = NULL;

model_t mod_known[MAX_KNOWN_MODELS];
int mod_numknown;

typedef struct
{
	qboolean shouldCRC;
	qboolean firstCRCDone;
	CRC32_t initialCRC;
} mod_known_info_t;

static mod_known_info_t mod_known_info[MAX_KNOWN_MODELS];

void SW_Mod_Init( void )
{
}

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
	if ( mod->type == mod_brush )
		Sys_Error( "Mod_ExtraData called with mod_brush!\n" );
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
		if ( plane->type < 3 )
			d = p[plane->type] - plane->dist;
		else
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
		if ( mod->needload == NL_CLIENT )
			continue;
		mod->needload = NL_UNREFERENCED;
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
		Sys_Error( "Mod_ForName: NULL name" );

	avail = NULL;
	for ( i = 0, mod = mod_known; i < mod_numknown; i++, mod++ )
	{
		if ( !Q_strcasecmp( mod->name, name ) )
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

void SetCStrikeFlags( void );

model_t *Mod_LoadModel( model_t *mod, qboolean crash, qboolean trackCRC )
{
	int length;
	unsigned int *buf;
	char tmpName[260];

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

	buf = (unsigned int *)COM_LoadFileForMe( mod->name, &length );
	if ( !buf )
	{
		if ( crash )
			Sys_Error( "Mod_NumForName: %s not found", mod->name );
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

	if ( !COM_FileBase_s( mod->name, loadname, sizeof( loadname ) ) )
	{
		Sys_Error( "Mod_LoadModel: Bad model name length: %s\n", mod->name );
		return NULL;
	}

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
		Mod_LoadBrushModel( mod, buf );
		break;
	}

	if ( g_modfuncs.m_pfnModelLoad )
		g_modfuncs.m_pfnModelLoad( mod, buf );

	Mem_Free( buf );
	return mod;
}

void Mod_MarkClient( model_t *pModel )
{
	pModel->needload = NL_CLIENT;
}

model_t *Mod_ForName( const char *name, qboolean crash, qboolean trackCRC )
{
	model_t *mod;
	model_t *mreturn;

	mod = Mod_FindName( trackCRC, name );
	mreturn = mod;
	if ( mod )
		mreturn = Mod_LoadModel( mod, crash, trackCRC );
	return mreturn;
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
#ifdef SW_ENGINE
	Draw_CacheWadHandler( &ad_wad, Draw_MiptexTexture, sizeof( texture_t ) - sizeof( miptex_t ) );
#endif
	ad_enabled = 1;
}

void Mod_AdSwap( texture_t *src, int pixels, int entries )
{
	int j;
	unsigned char ( *mippal )[3];
	unsigned short ( *texpal )[4];
	texture_t *tex;

	if ( !tested )
		return;
	tex = Draw_CacheGet( &ad_wad, Draw_CacheIndex( &ad_wad, "img" ) );
	if ( !tex )
		return;

	Q_memcpy( src + 1, tex + 1, pixels );
	mippal = (void *)( (byte *)( tex + 1 ) + pixels + 2 );
	texpal = (void *)( (byte *)( src + 1 ) + pixels + 2 );
	for ( j = 0; j < entries; j++ )
	{
		texpal[j][3] = 0;
		texpal[j][2] = mippal[j][0];
		texpal[j][1] = mippal[j][1];
		texpal[j][0] = mippal[j][2];
	}
}

void Mod_LoadTextures( lump_t *l )
{
	int i, j, pixels, palette, num, max, altmax;
	miptex_t *mt;
	texture_t *tx, *tx2;
	texture_t *anims[10], *altanims[10];
	dmiptexlump_t *m;
	unsigned char ( *mippal )[3];
	unsigned short ( *texpal )[4];
	byte dtexdata[348994];
	qboolean wads_parsed = false;
	double starttime = Sys_FloatTime();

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

		for ( j = 0; j < 4; j++ )
			mt->offsets[j] = LittleLong( mt->offsets[j] );

		mt->width = LittleLong( mt->width );
		mt->height = LittleLong( mt->height );
		if ( ( mt->width & 15 ) || ( mt->height & 15 ) )
			Sys_Error( "Texture %s is not 16 aligned", mt->name );

		pixels = mt->width * mt->height / 64 * 85;
		palette = *(unsigned short *)( (byte *)( mt + 1 ) + pixels ) * sizeof( *texpal );

		tx = Hunk_AllocName( sizeof( texture_t ) + pixels + 2 + palette, loadname );
		loadmodel->textures[i] = tx;

		Q_memcpy( tx->name, mt->name, sizeof( tx->name ) );
		if ( strchr( tx->name, '~' ) )
			tx->name[2] = ' ';

		tx->width = mt->width;
		tx->height = mt->height;
		for ( j = 0; j < 4; j++ )
			tx->offsets[j] = mt->offsets[j] + sizeof( texture_t ) - sizeof( miptex_t );
		tx->paloffset = sizeof( texture_t ) + pixels + 2;
		Q_memcpy( tx + 1, mt + 1, pixels + 2 );

		mippal = (void *)( (byte *)( mt + 1 ) + pixels + 2 );
		texpal = (void *)( (byte *)( tx + 1 ) + pixels + 2 );

		if ( !Q_strncmp( mt->name, "sky", 3 ) )
			R_InitSky();

		for ( j = 0; j < (int)( palette / sizeof( *texpal ) ); j++ )
		{
			texpal[j][3] = 0;
			texpal[j][2] = texgammatable[mippal[j][0]];
			texpal[j][1] = texgammatable[mippal[j][1]];
			texpal[j][0] = texgammatable[mippal[j][2]];
		}

		if ( ad_enabled && !Q_stricmp( tx->name, "DEFAULT" ) )
			Mod_AdSwap( tx, pixels, (int)( palette / sizeof( *texpal ) ) );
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
				if ( num >= altmax )
					altmax = num + 1;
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
	if ( !l->filelen )
	{
		loadmodel->entities = NULL;
		return;
	}
	loadmodel->entities = Hunk_AllocName( l->filelen, loadname );
	Q_memcpy( loadmodel->entities, mod_base + l->fileofs, l->filelen );

	if ( loadmodel->entities )
	{
		char *pszInputStream = COM_Parse( loadmodel->entities );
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
		if ( !( tex->flags & TEX_SPECIAL ) && s->extents[i] > 256 )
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

		if ( !Q_strncmp( out->texinfo->texture->name, "sky", 3 ) )
		{
			out->flags |= SURF_DRAWSKY | SURF_DRAWTILED;
			continue;
		}
		if ( !Q_strncmp( out->texinfo->texture->name, "scroll", 6 ) )
		{
			out->flags |= SURF_DRAWTILED;
			out->extents[0] = out->texinfo->texture->width;
			out->extents[1] = out->texinfo->texture->height;
			continue;
		}
		if ( out->texinfo->texture->name[0] == '!'
			|| !Q_strnicmp( out->texinfo->texture->name, "laser", 5 )
			|| !Q_strnicmp( out->texinfo->texture->name, "water", 5 ) )
		{
			out->flags |= SURF_DRAWTURB | SURF_DRAWTILED;
			for ( i = 0; i < 2; i++ )
			{
				out->extents[i] = 16384;
				out->texturemins[i] = -8192;
				out->texinfo->flags |= TEX_SPECIAL;
			}
			continue;
		}
		if ( out->texinfo->flags & TEX_SPECIAL )
		{
			out->flags |= SURF_DRAWTILED;
			out->extents[0] = out->texinfo->texture->width;
			out->extents[1] = out->texinfo->texture->height;
		}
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

	if ( count )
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
		Sys_Error( "Mod_LoadBrushModel: %s has wrong version number (%i should be %i)", mod->name, i, BSPVERSION );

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

void *Mod_LoadAliasFrame( void *pin, int *pframeindex, int numv,
	trivertx_t *pbboxmin, trivertx_t *pbboxmax, aliashdr_t *pheader, char *name )
{
	trivertx_t *pframe, *pinframe;
	int i, j;
	daliasframe_t *pdaliasframe;

	pdaliasframe = pin;
	Q_strcpy( name, pdaliasframe->name );
	for ( i = 0; i < 3; i++ )
	{
		pbboxmin->v[i] = pdaliasframe->bboxmin.v[i];
		pbboxmax->v[i] = pdaliasframe->bboxmax.v[i];
	}

	pinframe = (trivertx_t *)( pdaliasframe + 1 );
	pframe = Hunk_AllocName( numv * sizeof( *pframe ), loadname );
	*pframeindex = (byte *)pframe - (byte *)pheader;

	for ( i = 0; i < numv; i++ )
	{
		int k;
		pframe[i].lightnormalindex = pinframe[i].lightnormalindex;
		for ( j = 0; j < 3; j++ )
			pframe[i].v[j] = pinframe[i].v[j];
	}
	return pinframe + numv;
}

void *Mod_LoadAliasGroup( void *pin, int *pframeindex, int numv,
	trivertx_t *pbboxmin, trivertx_t *pbboxmax, aliashdr_t *pheader, char *name )
{
	daliasgroup_t *pingroup;
	maliasgroup_t *paliasgroup;
	int i, numframes;
	daliasinterval_t *pin_intervals;
	float *poutintervals;
	void *ptemp;

	pingroup = pin;
	numframes = LittleLong( pingroup->numframes );
	paliasgroup = Hunk_AllocName( sizeof( *paliasgroup ) +
		( numframes - 1 ) * sizeof( paliasgroup->frames[0] ), loadname );
	paliasgroup->numframes = numframes;
	for ( i = 0; i < 3; i++ )
	{
		pbboxmin->v[i] = pingroup->bboxmin.v[i];
		pbboxmax->v[i] = pingroup->bboxmax.v[i];
	}

	*pframeindex = (byte *)paliasgroup - (byte *)pheader;
	pin_intervals = (daliasinterval_t *)( pingroup + 1 );
	poutintervals = Hunk_AllocName( numframes * sizeof( float ), loadname );
	paliasgroup->intervals = (byte *)poutintervals - (byte *)pheader;
	for ( i = 0; i < numframes; i++ )
	{
		*poutintervals = LittleFloat( pin_intervals->interval );
		if ( *poutintervals <= 0 )
			Sys_Error( "Mod_LoadAliasGroup: interval<=0" );
		poutintervals++;
		pin_intervals++;
	}

	ptemp = pin_intervals;
	for ( i = 0; i < numframes; i++ )
	{
		ptemp = Mod_LoadAliasFrame( ptemp, &paliasgroup->frames[i].frame, numv,
			&paliasgroup->frames[i].bboxmin, &paliasgroup->frames[i].bboxmax, pheader, name );
	}
	return ptemp;
}

void *Mod_LoadAliasSkin( void *pin, int *pskinindex, int skinsize, aliashdr_t *pheader )
{
	byte *pskin, *pinskin;
	unsigned short *pusskin;

	pinskin = pin;
	pskin = Hunk_AllocName( skinsize * r_pixbytes, loadname );
	*pskinindex = pskin - (byte *)pheader;

	if ( r_pixbytes == 1 )
		Q_memcpy( pskin, pinskin, skinsize );
	else if ( r_pixbytes != 2 )
		Sys_Error( "Mod_LoadAliasSkin: driver set invalid r_pixbytes: %d\n", r_pixbytes );

	return pinskin + skinsize;
}

void *Mod_LoadAliasSkinGroup( void *pin, int *pskinindex, int skinsize, aliashdr_t *pheader )
{
	daliasskingroup_t *pinskingroup;
	maliasskingroup_t *paliasskingroup;
	int i, numskins;
	daliasskininterval_t *pinskinintervals;
	float *poutskinintervals;
	void *ptemp;

	pinskingroup = pin;
	numskins = LittleLong( pinskingroup->numskins );
	paliasskingroup = Hunk_AllocName( sizeof( *paliasskingroup ) +
		( numskins - 1 ) * sizeof( paliasskingroup->skindescs[0] ), loadname );
	paliasskingroup->numskins = numskins;
	*pskinindex = (byte *)paliasskingroup - (byte *)pheader;

	pinskinintervals = (daliasskininterval_t *)( pinskingroup + 1 );
	poutskinintervals = Hunk_AllocName( numskins * sizeof( float ), loadname );
	paliasskingroup->intervals = (byte *)poutskinintervals - (byte *)pheader;
	for ( i = 0; i < numskins; i++ )
	{
		*poutskinintervals = LittleFloat( pinskinintervals->interval );
		if ( *poutskinintervals <= 0 )
			Sys_Error( "Mod_LoadAliasSkinGroup: interval<=0" );
		poutskinintervals++;
		pinskinintervals++;
	}

	ptemp = pinskinintervals;
	for ( i = 0; i < numskins; i++ )
		ptemp = Mod_LoadAliasSkin( ptemp, &paliasskingroup->skindescs[i].skin, skinsize, pheader );
	return ptemp;
}

#define ALIAS_VERSION 6
#define MAX_LBM_HEIGHT 480
#define MAXALIASVERTS 2000

void Mod_LoadAliasModel( model_t *mod, void *buffer )
{
	int i;
	mdl_t *pmodel, *pinmodel;
	stvert_t *pstverts, *pinstverts;
	aliashdr_t *pheader;
	mtriangle_t *ptri;
	dtriangle_t *pintriangles;
	int version, numframes, numskins, size;
	daliasframetype_t *pframetype;
	daliasskintype_t *pskintype;
	maliasskindesc_t *pskindesc;
	int skinsize, start, end, total;

	start = Hunk_LowMark();
	pinmodel = buffer;
	version = LittleLong( pinmodel->version );
	if ( version != ALIAS_VERSION )
		Sys_Error( "Mod_LoadAliasModel: Model %s has wrong version number (%i should be %i)",
			mod->name, version, ALIAS_VERSION );

	// The cache may move the entire model. Its internal references are offsets.
	size = sizeof( aliashdr_t ) + ( LittleLong( pinmodel->numframes ) - 1 ) * sizeof( maliasframedesc_t )
		+ sizeof( mdl_t )
		+ LittleLong( pinmodel->numverts ) * sizeof( stvert_t )
		+ LittleLong( pinmodel->numtris ) * sizeof( mtriangle_t );

	pheader = Hunk_AllocName( size, loadname );
	pmodel = (mdl_t *)( (byte *)pheader + sizeof( aliashdr_t ) +
		( LittleLong( pinmodel->numframes ) - 1 ) * sizeof( maliasframedesc_t ) );

	mod->flags = LittleLong( pinmodel->flags );
	pmodel->boundingradius = LittleFloat( pinmodel->boundingradius );
	pmodel->numskins = LittleLong( pinmodel->numskins );
	pmodel->skinwidth = LittleLong( pinmodel->skinwidth );
	pmodel->skinheight = LittleLong( pinmodel->skinheight );

	if ( pmodel->skinheight > MAX_LBM_HEIGHT )
		Sys_Error( "Mod_LoadAliasModel: Model %s has a skin taller than %d", mod->name, MAX_LBM_HEIGHT );

	pmodel->numverts = LittleLong( pinmodel->numverts );
	if ( pmodel->numverts <= 0 )
		Sys_Error( "Mod_LoadAliasModel: Model %s has no vertices: %d", mod->name, pmodel->numverts );
	if ( pmodel->numverts > MAXALIASVERTS )
		Sys_Error( "Mod_LoadAliasModel: Model %s has too many vertices: %d", mod->name, pmodel->numverts );

	pmodel->numtris = LittleLong( pinmodel->numtris );
	if ( pmodel->numtris <= 0 )
		Sys_Error( "Mod_LoadAliasModel: Model %s has no triangles: %d", mod->name, pmodel->numtris );

	pmodel->numframes = LittleLong( pinmodel->numframes );
	if ( pmodel->numframes <= 0 )
		Sys_Error( "Mod_LoadAliasModel: Model %s has no frames: %d", mod->name, pmodel->numframes );

	pmodel->size = LittleFloat( pinmodel->size ) * ( 1.0 / 11.0 );
	mod->synctype = LittleLong( pinmodel->synctype );
	mod->numframes = pmodel->numframes;

	for ( i = 0; i < 3; i++ )
	{
		pmodel->scale[i] = LittleFloat( pinmodel->scale[i] );
		pmodel->scale_origin[i] = LittleFloat( pinmodel->scale_origin[i] );
		pmodel->eyeposition[i] = LittleFloat( pinmodel->eyeposition[i] );
	}

	numskins = pmodel->numskins;
	numframes = pmodel->numframes;
	if ( pmodel->skinwidth & 3 )
		Sys_Error( "Mod_LoadAliasModel: skinwidth not multiple of 4" );
	pheader->model = (byte *)pmodel - (byte *)pheader;
	skinsize = pmodel->skinheight * pmodel->skinwidth;

	if ( numskins < 1 )
		Sys_Error( "Mod_LoadAliasModel: Invalid # of skins: %d\n", numskins );

	pskintype = (daliasskintype_t *)( pinmodel + 1 );
	pskindesc = Hunk_AllocName( numskins * sizeof( *pskindesc ), loadname );
	pheader->skindesc = (byte *)pskindesc - (byte *)pheader;
	for ( i = 0; i < numskins; i++ )
	{
		aliasskintype_t skintype = LittleLong( pskintype->type );
		pskindesc[i].type = skintype;
		if ( skintype == ALIAS_SKIN_SINGLE )
			pskintype = Mod_LoadAliasSkin( pskintype + 1, &pskindesc[i].skin, skinsize, pheader );
		else
			pskintype = Mod_LoadAliasSkinGroup( pskintype + 1, &pskindesc[i].skin, skinsize, pheader );
	}

	pstverts = (stvert_t *)( pmodel + 1 );
	pinstverts = (stvert_t *)pskintype;
	pheader->stverts = (byte *)pstverts - (byte *)pheader;
	for ( i = 0; i < pmodel->numverts; i++ )
	{
		pstverts[i].onseam = LittleLong( pinstverts[i].onseam );
		pstverts[i].s = LittleLong( pinstverts[i].s ) << 16;
		pstverts[i].t = LittleLong( pinstverts[i].t ) << 16;
	}

	ptri = (mtriangle_t *)( pstverts + pmodel->numverts );
	pintriangles = (dtriangle_t *)( pinstverts + pmodel->numverts );
	pheader->triangles = (byte *)ptri - (byte *)pheader;
	for ( i = 0; i < pmodel->numtris; i++ )
	{
		int j;
		ptri[i].facesfront = LittleLong( pintriangles[i].facesfront );
		for ( j = 0; j < 3; j++ )
			ptri[i].vertindex[j] = LittleLong( pintriangles[i].vertindex[j] );
	}

	if ( numframes < 1 )
		Sys_Error( "Mod_LoadAliasModel: Invalid # of frames: %d\n", numframes );

	pframetype = (daliasframetype_t *)( pintriangles + pmodel->numtris );
	for ( i = 0; i < numframes; i++ )
	{
		aliasframetype_t frametype = LittleLong( pframetype->type );
		pheader->frames[i].type = frametype;
		if ( frametype == ALIAS_SINGLE )
			pframetype = Mod_LoadAliasFrame( pframetype + 1, &pheader->frames[i].frame, pmodel->numverts,
				&pheader->frames[i].bboxmin, &pheader->frames[i].bboxmax, pheader, pheader->frames[i].name );
		else
			pframetype = Mod_LoadAliasGroup( pframetype + 1, &pheader->frames[i].frame, pmodel->numverts,
				&pheader->frames[i].bboxmin, &pheader->frames[i].bboxmax, pheader, pheader->frames[i].name );
	}

	mod->type = mod_alias;
	mod->mins[0] = mod->mins[1] = mod->mins[2] = -16;
	mod->maxs[0] = mod->maxs[1] = mod->maxs[2] = 16;

	{
		unsigned short *pPal = Hunk_AllocName( 256 * 4 * sizeof( *pPal ), loadname );
		unsigned char *pPalSrc = (unsigned char *)pframetype;
		for ( i = 0; i < 256; i++ )
		{
			pPal[4*i] = pPalSrc[3*i+2];
			pPal[4*i+1] = pPalSrc[3*i+1];
			pPal[4*i+2] = pPalSrc[3*i];
			pPal[4*i+3] = 0;
		}
		pheader->palette = (byte *)pPal - (byte *)pheader;
	}

	end = Hunk_LowMark();
	total = end - start;
	Cache_Alloc( &mod->cache, total, loadname );
	if ( !mod->cache.data )
		return;
	Q_memcpy( mod->cache.data, pheader, total );
	Hunk_FreeToLowMark( start );
}

void *Mod_LoadSpriteFrame( void *pin, mspriteframe_t **ppframe )
{
	dspriteframe_t *pinframe;
	mspriteframe_t *pspriteframe;
	int width, height, size, origin[2];
	unsigned short *ppixout;
	byte *ppixin;

	pinframe = pin;
	width = LittleLong( pinframe->width );
	height = LittleLong( pinframe->height );
	size = width * height;
	pspriteframe = Hunk_AllocName( sizeof( *pspriteframe ) + size * r_pixbytes, loadname );
	Q_memset( pspriteframe, 0, sizeof( *pspriteframe ) + size * r_pixbytes );
	*ppframe = pspriteframe;

	pspriteframe->width = width;
	pspriteframe->height = height;
	origin[0] = LittleLong( pinframe->origin[0] );
	origin[1] = LittleLong( pinframe->origin[1] );

	pspriteframe->up = origin[1];
	pspriteframe->down = origin[1] - height;
	pspriteframe->left = origin[0];
	pspriteframe->right = width + origin[0];

	if ( r_pixbytes == 1 )
		Q_memcpy( pspriteframe->pixels, pinframe + 1, size );
	else if ( r_pixbytes != 2 )
		Sys_Error( "Mod_LoadSpriteFrame: driver set invalid r_pixbytes: %d\n", r_pixbytes );

	return (byte *)( pinframe + 1 ) + size;
}

void *Mod_LoadSpriteGroup( void *pin, mspriteframe_t **ppframe )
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
		ptemp = Mod_LoadSpriteFrame( ptemp, &pspritegroup->frames[i] );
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
	int entries;

	pin = buffer;
	version = LittleLong( pin->version );
	if ( version != SPRITE_VERSION )
		Sys_Error( "%s has wrong version number (%i should be %i)", mod->name, version, SPRITE_VERSION );

	numframes = LittleLong( pin->numframes );
	size = sizeof( *psprite ) + ( numframes - 1 ) * sizeof( psprite->frames[0] );
	palsize = *(short *)( pin + 1 ) * 4 * sizeof( unsigned short ) + 2;
	psprite = Hunk_AllocName( size + palsize, loadname );
	mod->cache.data = psprite;

	psprite->type = LittleLong( pin->type );
	psprite->texFormat = LittleLong( pin->texFormat );
	psprite->maxwidth = LittleLong( pin->width );
	psprite->maxheight = LittleLong( pin->height );
	psprite->beamlength = LittleFloat( pin->beamlength );
	mod->synctype = LittleLong( pin->synctype );
	psprite->numframes = numframes;

	mod->mins[0] = mod->mins[1] = -psprite->maxwidth / 2;
	mod->maxs[0] = mod->maxs[1] = psprite->maxwidth / 2;
	mod->mins[2] = -psprite->maxheight / 2;
	mod->maxs[2] = psprite->maxheight / 2;

	psprite->paloffset = size + 2;
	{
		byte *palsrc = (byte *)( pin + 1 ) + 2;
		unsigned short *paldest = (unsigned short *)( (byte *)psprite + size );
		entries = *paldest++ = *(unsigned short *)( pin + 1 );
		for ( i = 0; i < entries; i++ )
		{
			paldest[4*i] = palsrc[3*i];
			paldest[4*i+1] = palsrc[3*i+1];
			paldest[4*i+2] = palsrc[3*i+2];
			paldest[4*i+3] = 0;
		}
	}

	if ( numframes < 1 )
		Sys_Error( "Mod_LoadSpriteModel: Invalid # of frames: %d\n", numframes );
	mod->numframes = numframes;
	mod->flags = 0;

	pframetype = (dspriteframetype_t *)( (byte *)( pin + 1 ) + 2 + 3 * entries );
	for ( i = 0; i < numframes; i++ )
	{
		spriteframetype_t frametype = LittleLong( pframetype->type );
		psprite->frames[i].type = frametype;
		if ( frametype == SPR_SINGLE )
			pframetype = Mod_LoadSpriteFrame( pframetype + 1, &psprite->frames[i].frameptr );
		else
			pframetype = Mod_LoadSpriteGroup( pframetype + 1, &psprite->frames[i].frameptr );
	}
	mod->type = mod_sprite;
}

void Mod_UnloadSpriteTextures( model_t *pModel )
{
	if ( pModel && pModel->type == mod_sprite )
		pModel->needload = NL_NEEDS_LOADED;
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
	}
}
