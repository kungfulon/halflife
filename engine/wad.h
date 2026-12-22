#ifndef HL_ENGINE_WAD_H
#define HL_ENGINE_WAD_H

typedef struct qpic_s qpic_t;
typedef struct lumpinfo_s lumpinfo_t;

struct qpic_s
{
	int width;
	int height;
	byte data[4];
};

typedef struct
{
	char identification[4];
	int numlumps;
	int infotableofs;
} wadinfo_t;

struct lumpinfo_s
{
	int filepos;
	int disksize;
	int size;
	char type;
	char compression;
	char pad1;
	char pad2;
	char name[16];
};

#ifdef SW_ENGINE
#ifdef __cplusplus
extern "C"
#endif
void *W_GetLumpName( int wad, char *name );
#endif

#endif // HL_ENGINE_WAD_H
