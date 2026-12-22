#ifndef HL_ENGINE_BSPFILE_H
#define HL_ENGINE_BSPFILE_H
#define BSPVERSION 30
#define MAX_MAP_HULLS 4
#define MAXLIGHTMAPS 4
#define TEX_SPECIAL 1

#define NUM_AMBIENTS 4
#define LUMP_ENTITIES         0
#define LUMP_PLANES           1
#define LUMP_TEXTURES         2
#define LUMP_VERTEXES         3
#define LUMP_VISIBILITY       4
#define LUMP_NODES            5
#define LUMP_TEXINFO          6
#define LUMP_FACES            7
#define LUMP_LIGHTING         8
#define LUMP_CLIPNODES        9
#define LUMP_LEAFS            10
#define LUMP_MARKSURFACES     11
#define LUMP_EDGES            12
#define LUMP_SURFEDGES        13
#define LUMP_MODELS           14

#define PLANE_X    0
#define PLANE_Y    1
#define PLANE_Z    2
#define PLANE_ANYX 3
#define PLANE_ANYY 4
#define PLANE_ANYZ 5

#define CONTENTS_ORIGIN       -7
#define CONTENTS_CLIP         -8
#define CONTENTS_CURRENT_0    -9
#define CONTENTS_CURRENT_90  -10
#define CONTENTS_CURRENT_180 -11
#define CONTENTS_CURRENT_270 -12
#define CONTENTS_CURRENT_UP  -13
#define CONTENTS_CURRENT_DOWN -14
#define CONTENTS_TRANSLUCENT -15

typedef struct miptex_s miptex_t;
#ifndef HL_ENGINE_NO_BSP_TEXTURES
typedef struct texinfo_s texinfo_t;
#endif

typedef struct
{
	int fileofs;
	int filelen;
} lump_t;

typedef struct
{
	float mins[3];
	float maxs[3];
	float origin[3];
	int headnode[4];
	int visleafs;
	int firstface;
	int numfaces;
} dmodel_t;

typedef struct
{
	int version;
	lump_t lumps[15];
} dheader_t;

#ifndef HL_ENGINE_NO_BSP_TEXTURES
typedef struct
{
	int nummiptex;
	int dataofs[4];
} dmiptexlump_t;

struct miptex_s
{
	char name[16];
	unsigned int width;
	unsigned int height;
	unsigned int offsets[4];
};

typedef struct
{
	float point[3];
} dvertex_t;
#endif

#ifndef HL_BSP_HEADER_ONLY
typedef struct
{
	float normal[3];
	float dist;
	int type;
} dplane_t;

typedef struct
{
	int planenum;
	short children[2];
	short mins[3];
	short maxs[3];
	unsigned short firstface;
	unsigned short numfaces;
} dnode_t;
#endif

typedef struct
{
	int planenum;
	short children[2];
} dclipnode_t;

#ifndef HL_ENGINE_NO_BSP_TEXTURES
struct texinfo_s
{
	float vecs[2][4];
	int miptex;
	int flags;
};

typedef struct
{
	unsigned short v[2];
} dedge_t;

typedef struct
{
	short planenum;
	short side;
	int firstedge;
	short numedges;
	short texinfo;
	byte styles[4];
	int lightofs;
} dface_t;
#endif

#ifndef HL_BSP_HEADER_ONLY
typedef struct
{
	int contents;
	int visofs;
	short mins[3];
	short maxs[3];
	unsigned short firstmarksurface;
	unsigned short nummarksurfaces;
	byte ambient_level[4];
} dleaf_t;
#endif

#endif // HL_ENGINE_BSPFILE_H
