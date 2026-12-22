#ifndef HL_ENGINE_MODINFO_H
#define HL_ENGINE_MODINFO_H

typedef struct modinfo_s modinfo_t;

typedef enum
{
	BOTH = 0,
	SINGLEPLAYER_ONLY = 1,
	MULTIPLAYER_ONLY = 2,
} MOD_GAMEPLAY_TYPE_E;

struct modinfo_s
{
	qboolean bIsMod;
	char szInfo[256];
	char szDL[256];
	char szHLVersion[32];
	int version;
	int size;
	qboolean svonly;
	qboolean cldll;
	qboolean secure;
	MOD_GAMEPLAY_TYPE_E type;
	int num_edicts;
	qboolean clientcrccheck;
};

#endif // HL_ENGINE_MODINFO_H
