#ifndef HL_ENGINE_R_SHARED_H
#define HL_ENGINE_R_SHARED_H

#include "model.h"

#if defined( SW_ENGINE ) && defined( HL_ENGINE_NO_DRAW )
// The span and edge interfaces can also be used without the 2D drawing API.
#include "vmodes.h"
#elif defined( HW_ENGINE )
#include "draw.h"
#else
typedef struct cachepic_s cachepic_t;
#define cacheentry_t cachepic_t
typedef struct cachewad_s cachewad_t;
typedef void (*PFNCACHE)(cachewad_t *, byte *);

struct cachepic_s
{
	char name[64];
	cache_user_t cache;
};

struct cachewad_s
{
	char *name;
	cachepic_t *cache;
	int cacheCount;
	int cacheMax;
	struct lumpinfo_s *lumps;
	int lumpCount;
	int cacheExtra;
	PFNCACHE pfnCacheBuild;
	int numpaths;
	char **basedirs;
	int *lumppathindices;
};

#endif

typedef struct espan_s espan_t;
struct espan_s
{
	int u;
	int v;
	int count;
	struct espan_s *pnext;
};

typedef struct surf_s surf_t;
struct surf_s
{
	struct surf_s *next;
	struct surf_s *prev;
	struct espan_s *spans;
	int key;
	int last_u;
	int spanstate;
	int flags;
	void *data;
	struct cl_entity_s *entity;
	float nearzi;
	qboolean insubmodel;
	float d_ziorigin;
	float d_zistepu;
	float d_zistepv;
	int pad[2];
};

typedef struct edge_s edge_t;
struct edge_s
{
	fixed16_t u;
	fixed16_t u_step;
	struct edge_s *prev;
	struct edge_s *next;
	unsigned short surfs[2];
	struct edge_s *nextremove;
	float nearzi;
	medge_t *owner;
};

#ifdef SW_ENGINE
#ifdef __cplusplus
extern "C" {
#endif
extern int cachewidth;
extern pixel_t *cacheblock;
extern int screenwidth;
extern float pixelAspect;
extern int r_drawnpolycount;
extern vec3_t base_vup;
extern vec3_t vup;
extern vec3_t base_vpn;
extern vec3_t vpn;
extern vec3_t base_vright;
extern vec3_t vright;
extern struct cl_entity_s *currententity;

extern surf_t *surf_max;
extern surf_t *surface_p;
extern surf_t *surfaces;

extern vec3_t base_modelorg;
extern vec3_t modelorg;
extern float xcenter;
extern float ycenter;
extern float xscale;
extern float yscale;
extern float xscaleinv;
extern float yscaleinv;
extern float xscaleshrink;
extern float yscaleshrink;
extern int d_lightstylevalue[256];
void TransformVector( vec_t *in, vec_t *out );
#ifdef __cplusplus
}
#endif
#endif

#endif // HL_ENGINE_R_SHARED_H
