#ifndef HL_ENGINE_MODEL_H
#define HL_ENGINE_MODEL_H

#include "engine_common.h"
#include "zone.h"
#include "bspfile.h"
#include "modelgen.h"
#ifndef HL_ENGINE_BRUSH_ONLY
#include "spritegn.h"
#endif
#include "crc.h"

#define SURF_PLANEBACK  2
#define SURF_DRAWSKY    4
#define SURF_DRAWTURB   0x10
#define SURF_DRAWTILED  0x20
#ifdef SW_ENGINE
#define SURF_DRAWBACKGROUND 0x40
#endif

#define SURF_UNDERWATER 0x80

#define NL_PRESENT       0
#define NL_NEEDS_LOADED  1
#define NL_UNREFERENCED  2
#define NL_CLIENT        3
#define MAX_KNOWN_MODELS 1024

// The network graph, console and HUD retain the common model types.
// The renderer needs the larger hardware surface and node structures.
#if defined( HW_ENGINE ) && !defined( HL_SOFTWARE_MODEL ) && !defined( SW_ENGINE )
#include "GL_MODEL.H"
#else

#ifdef SW_ENGINE
#define EF_ROCKET (1 << 0)
#define EF_GRENADE (1 << 1)
#define EF_GIB (1 << 2)
#define EF_ROTATE (1 << 3)
#define EF_TRACER (1 << 4)
#define EF_ZOMGIB (1 << 5)
#define EF_TRACER2 (1 << 6)
#define EF_TRACER3 (1 << 7)
#endif

typedef struct decal_s decal_t;
typedef struct model_s model_t;
typedef struct mspriteframe_s mspriteframe_t;
typedef struct texture_s texture_t;
typedef struct msprite_s msprite_t;
typedef struct mtriangle_s mtriangle_t;
typedef struct mnode_s mnode_t;
typedef struct mplane_s mplane_t;
typedef struct hull_s hull_t;
typedef struct mleaf_s mleaf_t;
typedef struct msurface_s msurface_t;

typedef struct
{
	vec3_t position;
} mvertex_t;

struct mplane_s
{
	vec3_t normal;
	float dist;
	byte type;
	byte signbits;
	byte pad[2];
};

struct texture_s
{
	char name[16];
	unsigned int width;
	unsigned int height;
	int anim_total;
	int anim_min;
	int anim_max;
	struct texture_s *anim_next;
	struct texture_s *alternate_anims;
	unsigned int offsets[4];
	unsigned int paloffset;
};

typedef struct
{
	unsigned short v[2];
	unsigned int cachededgeoffset;
} medge_t;

typedef struct
{
	float vecs[2][4];
	float mipadjust;
	texture_t *texture;
	int flags;
} mtexinfo_t;

struct decal_s
{
	decal_t *pnext;
	msurface_t *psurface;
	short dx;
	short dy;
	short texture;
	byte scale;
	byte flags;
	short entityIndex;
};

struct msurface_s
{
	int visframe;
	int dlightframe;
	int dlightbits;
	mplane_t *plane;
	int flags;
	int firstedge;
	int numedges;
	struct surfcache_s *cachespots[4];
	short texturemins[2];
	short extents[2];
	mtexinfo_t *texinfo;
	byte styles[4];
	color24 *samples;
	decal_t *pdecals;
};

struct mnode_s
{
	int contents;
	int visframe;
	short minmaxs[6];
	struct mnode_s *parent;
	mplane_t *plane;
	struct mnode_s *children[2];
	unsigned short firstsurface;
	unsigned short numsurfaces;
};

struct mleaf_s
{
	int contents;
	int visframe;
	short minmaxs[6];
	struct mnode_s *parent;
	byte *compressed_vis;
	struct efrag_s *efrags;
	msurface_t **firstmarksurface;
	int nummarksurfaces;
	int key;
	byte ambient_sound_level[4];
};

struct hull_s
{
	dclipnode_t *clipnodes;
	mplane_t *planes;
	int firstclipnode;
	int lastclipnode;
	vec3_t clip_mins;
	vec3_t clip_maxs;
};

#ifndef HL_ENGINE_BRUSH_ONLY
struct mspriteframe_s
{
	int width;
	int height;
	void *pcachespot;
	float up;
	float down;
	float left;
	float right;
	byte pixels[4];
};

typedef struct
{
	int numframes;
	float *intervals;
	mspriteframe_t *frames[1];
} mspritegroup_t;

typedef struct
{
	spriteframetype_t type;
	mspriteframe_t *frameptr;
} mspriteframedesc_t;

struct msprite_s
{
	short type;
	short texFormat;
	int maxwidth;
	int maxheight;
	int numframes;
	int paloffset;
	float beamlength;
	void *cachespot;
	mspriteframedesc_t frames[1];
};

typedef struct
{
	aliasframetype_t type;
	trivertx_t bboxmin;
	trivertx_t bboxmax;
	int frame;
	char name[16];
} maliasframedesc_t;

typedef struct
{
	aliasskintype_t type;
	void *pcachespot;
	int skin;
} maliasskindesc_t;

typedef struct
{
	trivertx_t bboxmin;
	trivertx_t bboxmax;
	int frame;
} maliasgroupframedesc_t;

typedef struct
{
	int numframes;
	int intervals;
	maliasgroupframedesc_t frames[1];
} maliasgroup_t;

typedef struct
{
	int numskins;
	int intervals;
	maliasskindesc_t skindescs[1];
} maliasskingroup_t;

struct mtriangle_s
{
	int facesfront;
	int vertindex[3];
};

typedef struct
{
	int model;
	int stverts;
	int skindesc;
	int triangles;
	int palette;
	maliasframedesc_t frames[1];
} aliashdr_t;
#endif // HL_ENGINE_BRUSH_ONLY

typedef enum
{
	mod_brush = 0,
	mod_sprite = 1,
	mod_alias = 2,
	mod_studio = 3,
} modtype_t;

struct model_s
{
	char name[64];
	qboolean needload;
	modtype_t type;
	int numframes;
	synctype_t synctype;
	int flags;
	vec3_t mins;
	vec3_t maxs;
	float radius;
	int firstmodelsurface;
	int nummodelsurfaces;
	int numsubmodels;
	dmodel_t *submodels;
	int numplanes;
	mplane_t *planes;
	int numleafs;
	struct mleaf_s *leafs;
	int numvertexes;
	mvertex_t *vertexes;
	int numedges;
	medge_t *edges;
	int numnodes;
	mnode_t *nodes;
	int numtexinfo;
	mtexinfo_t *texinfo;
	int numsurfaces;
	msurface_t *surfaces;
	int numsurfedges;
	int *surfedges;
	int numclipnodes;
	dclipnode_t *clipnodes;
	int nummarksurfaces;
	msurface_t **marksurfaces;
	hull_t hulls[4];
	int numtextures;
	texture_t **textures;
	byte *visdata;
	color24 *lightdata;
	char *entities;
	cache_user_t cache;
};

#if defined( SW_ENGINE ) && !defined( HL_ENGINE_CORE_ONLY )
typedef struct
{
	char *name;
	short entityIndex;
	byte depth;
	byte flags;
	vec3_t position;
} DECALLIST;
#endif

#endif // hardware model

#ifdef __cplusplus
extern "C" {
#endif

extern model_t *loadmodel;
extern model_t mod_known[1024];
extern int mod_numknown;
#ifndef HL_ENGINE_NO_BSP_TEXTURES
extern char *wadpath;
#endif
model_t *Mod_LoadModel( model_t *mod, qboolean crash, qboolean trackCRC );
model_t *Mod_FindName( qboolean trackCRC, const char *name );
qboolean Mod_ValidateCRC( const char *name, CRC32_t crc );
void Mod_NeedCRC( const char *name, qboolean needCRC );
void Mod_MarkClient( model_t *pModel );
void Mod_Print( void );
void Mod_ChangeGame( void );
void Mod_LoadStudioModel( model_t *mod, void *buffer );
void Mod_LoadBrushModel( model_t *mod, void *buffer );
void Mod_LoadAliasModel( model_t *mod, void *buffer );
void Mod_LoadSpriteModel( model_t *mod, void *buffer );
void Mod_UnloadSpriteTextures( model_t *pModel );
void Mod_ClearAll( void );
model_t *Mod_ForName( const char *name, qboolean crash, qboolean trackCRC );
void *Mod_Extradata( model_t *mod );
mleaf_t *Mod_PointInLeaf( vec_t *p, model_t *model );
byte *Mod_LeafPVS( mleaf_t *leaf, model_t *model );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_MODEL_H
