#ifndef Z_BSPSTUFF_H
#define Z_BSPSTUFF_H

#define LUMP_TEXTURES 2
#define HEADER_LUMPS 15
#define MAX_DESIRED_MATERIALS 512

typedef struct
{
	int fileofs;
	int filelen;
} lump_t;

typedef struct
{
	int version;
	lump_t lumps[HEADER_LUMPS];
} dheader_t;

typedef struct miptex_s
{
	char name[16];
	unsigned int width;
	unsigned int height;
	unsigned int offsets[4];
} miptex_t;

typedef struct
{
	int nummiptex;
	int dataofs[4];
} dmiptexlump_t;

bool TextureNameInList( char *pTextureName );
void LoadTextureLump( char *map );
extern char g_szDesiredMaterialNames[MAX_DESIRED_MATERIALS][64];
extern int g_iDesiredMaterials;

#endif // Z_BSPSTUFF_H
