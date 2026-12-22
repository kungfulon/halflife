#ifndef HL_ENGINE_MODEL_H
#include "model.h"
#elif !defined( HL_ENGINE_GL_MODEL_H )
#define HL_ENGINE_GL_MODEL_H

// Hardware renderer model layouts. The software renderer and the
// dedicated server have smaller surface, node and sprite records.

#define EF_ROCKET (1 << 0)
#define EF_GRENADE (1 << 1)
#define EF_GIB (1 << 2)
#define EF_ROTATE (1 << 3)
#define EF_TRACER (1 << 4)
#define EF_ZOMGIB (1 << 5)
#define EF_TRACER2 (1 << 6)
#define EF_TRACER3 (1 << 7)

typedef struct decal_s decal_t;
typedef struct model_s model_t;
typedef struct texture_s texture_t;
#ifndef HL_ENGINE_BRUSH_ONLY
typedef struct mspriteframe_s mspriteframe_t;
typedef struct msprite_s msprite_t;
typedef struct mtriangle_s mtriangle_t;
#endif
typedef struct mnode_s mnode_t;
typedef struct mplane_s mplane_t;
typedef struct hull_s hull_t;
typedef struct mleaf_s mleaf_t;
typedef struct msurface_s msurface_t;
typedef struct glpoly_s glpoly_t;
typedef struct mdisplaylist_s mdisplaylist_t;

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
	int gl_texturenum;
	struct msurface_s *texturechain;
	int anim_total;
	int anim_min;
	int anim_max;
	struct texture_s *anim_next;
	struct texture_s *alternate_anims;
	unsigned int offsets[4];
	byte *pPal;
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

struct glpoly_s
{
	struct glpoly_s *next;
	struct glpoly_s *chain;
	int numverts;
	int flags;
	float verts[4][7];
};

struct decal_s
{
	struct decal_s *pnext;
	struct msurface_s *psurface;
	float dx;
	float dy;
	float scale;
	short texture;
	short flags;
	short entityIndex;
};

struct mdisplaylist_s
{
	unsigned int gl_displaylist;
	int rendermode;
	float scrolloffset;
	int renderDetailTexture;
};

struct msurface_s
{
	int visframe;
	mplane_t *plane;
	int flags;
	int firstedge;
	int numedges;
	short texturemins[2];
	short extents[2];
	int light_s;
	int light_t;
	glpoly_t *polys;
	struct msurface_s *texturechain;
	mtexinfo_t *texinfo;
	int dlightframe;
	int dlightbits;
	int lightmaptexturenum;
	byte styles[4];
	int cached_light[4];
	qboolean cached_dlight;
	color24 *samples;
	decal_t *pdecals;
	mdisplaylist_t displaylist;
};

struct mnode_s
{
	int contents;
	int visframe;
	float minmaxs[6];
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
	float minmaxs[6];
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

#ifndef HL_ENGINE_CORE_ONLY
struct mspriteframe_s
{
	int width;
	int height;
	float up;
	float down;
	float left;
	float right;
	int gl_texturenum;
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
#endif

#ifndef HL_ENGINE_BRUSH_ONLY
typedef struct
{
	int firstpose;
	int numposes;
	float interval;
	trivertx_t bboxmin;
	trivertx_t bboxmax;
	int frame;
	char name[16];
} maliasframedesc_t;

struct mtriangle_s
{
	int facesfront;
	int vertindex[3];
};

typedef struct
{
	int ident;
	int version;
	vec3_t scale;
	vec3_t scale_origin;
	float boundingradius;
	vec3_t eyeposition;
	int numskins;
	int skinwidth;
	int skinheight;
	int numverts;
	int numtris;
	int numframes;
	synctype_t synctype;
	int flags;
	float size;
	int numposes;
	int poseverts;
	int posedata;
	int commands;
	int gl_texturenum[32];
	maliasframedesc_t frames[1];
} aliashdr_t;
#endif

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
	mleaf_t *leafs;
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

typedef struct
{
	char *name;
	short entityIndex;
	byte depth;
	byte flags;
	vec3_t position;
} DECALLIST;

#ifndef HL_ENGINE_BRUSH_ONLY
extern aliashdr_t *pheader;
#endif

#endif // HL_ENGINE_GL_MODEL_H
