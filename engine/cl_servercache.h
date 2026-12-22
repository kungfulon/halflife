#ifndef HL_ENGINE_CL_SERVERCACHE_H
#define HL_ENGINE_CL_SERVERCACHE_H

#include "netadr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CACHED_SERVERS 16

typedef struct
{
	int inuse;
	netadr_t adr;
	netadr_t spec_adr;
	char name[256];
	char spec_name[256];
	char map[256];
	char desc[256];
	int players;
	int maxplayers;
	int bots;
	int has_spectator_address;
	char os;
	char type;
	qboolean is_private;
	qboolean is_vac;
} server_cache_t;

extern int num_servers;
extern server_cache_t cached_servers[MAX_CACHED_SERVERS];

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_SERVERCACHE_H
