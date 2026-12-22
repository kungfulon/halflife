#ifndef HL_ENGINE_MODELGEN_H
#define HL_ENGINE_MODELGEN_H

typedef struct dtriangle_s dtriangle_t;

typedef enum
{
	ST_SYNC = 0,
	ST_RAND = 1,
} synctype_t;

#ifndef HL_ENGINE_BRUSH_ONLY
typedef enum
{
	ALIAS_SINGLE = 0,
	ALIAS_GROUP = 1,
} aliasframetype_t;

typedef enum
{
	ALIAS_SKIN_SINGLE = 0,
	ALIAS_SKIN_GROUP = 1,
} aliasskintype_t;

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
} mdl_t;

typedef struct
{
	int onseam;
	int s;
	int t;
} stvert_t;

struct dtriangle_s
{
	int facesfront;
	int vertindex[3];
};

typedef struct
{
	byte v[3];
	byte lightnormalindex;
} trivertx_t;

typedef struct
{
	trivertx_t bboxmin;
	trivertx_t bboxmax;
	char name[16];
} daliasframe_t;

typedef struct
{
	int numframes;
	trivertx_t bboxmin;
	trivertx_t bboxmax;
} daliasgroup_t;

typedef struct
{
	int numskins;
} daliasskingroup_t;

typedef struct
{
	float interval;
} daliasinterval_t;

typedef struct
{
	float interval;
} daliasskininterval_t;

typedef struct
{
	aliasframetype_t type;
} daliasframetype_t;

typedef struct
{
	aliasskintype_t type;
} daliasskintype_t;

#endif // HL_ENGINE_BRUSH_ONLY

#endif // HL_ENGINE_MODELGEN_H
