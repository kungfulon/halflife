#ifndef HL_ENGINE_SPRITEGN_H
#define HL_ENGINE_SPRITEGN_H

#ifdef HW_ENGINE
#define SPR_VP_PARALLEL_UPRIGHT		0
#define SPR_FACING_UPRIGHT			1
#define SPR_VP_PARALLEL				2
#define SPR_ORIENTED				3
#define SPR_VP_PARALLEL_ORIENTED	4
#define SPR_NORMAL					0
#define SPR_ADDITIVE				1
#define SPR_INDEXALPHA				2
#define SPR_ALPHTEST				3
#endif

typedef struct
{
	int ident;
	int version;
	int type;
	int texFormat;
	float boundingradius;
	int width;
	int height;
	int numframes;
	float beamlength;
	synctype_t synctype;
} dsprite_t;

typedef struct
{
	int origin[2];
	int width;
	int height;
} dspriteframe_t;

typedef struct
{
	int numframes;
} dspritegroup_t;

typedef struct
{
	float interval;
} dspriteinterval_t;

typedef enum
{
	SPR_SINGLE = 0,
	SPR_GROUP = 1,
} spriteframetype_t;

typedef struct
{
	spriteframetype_t type;
} dspriteframetype_t;

#endif // HL_ENGINE_SPRITEGN_H
