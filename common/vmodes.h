#ifndef HL_ENGINE_VMODES_H
#define HL_ENGINE_VMODES_H

typedef struct viddef_s viddef_t;
typedef unsigned char pixel_t;
typedef struct rect_s wrect_t;

typedef enum
{
	VT_None = 0,
	VT_Software = 1,
	VT_OpenGL = 2,
	VT_Direct3D = 3,
} VidTypes;

struct viddef_s
{
	pixel_t *buffer;
	pixel_t *colormap;
	unsigned short *colormap16;
	int fullbright;
	int bits;
	int is15bit;
	unsigned int rowbytes;
	unsigned int width;
	unsigned int height;
	float aspect;
	int numpages;
	int recalc_refdef;
	pixel_t *conbuffer;
	int conrowbytes;
	unsigned int conwidth;
	unsigned int conheight;
	unsigned int maxwarpwidth;
	unsigned int maxwarpheight;
	pixel_t *direct;
	VidTypes vidtype;
};

struct rect_s
{
	int left;
	int right;
	int top;
	int bottom;
};

#endif // HL_ENGINE_VMODES_H
