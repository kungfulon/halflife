#ifndef HL_ENGINE_SERVER_STATIC_H
#define HL_ENGINE_SERVER_STATIC_H

typedef struct server_static_s server_static_t;

typedef struct
{
	qboolean active;
	qboolean net_log;
	netadr_t net_address;
	void *file;
} server_log_t;

typedef struct
{
	int num_samples;
	int at_capacity;
	int at_empty;
	float capacity_percent;
	float empty_percent;
	int minusers;
	int maxusers;
	float cumulative_occupancy;
	float occupancy;
	int num_sessions;
	float cumulative_sessiontime;
	float average_session_len;
	float cumulative_latency;
	float average_latency;
} server_stats_t;

struct server_static_s
{
	qboolean dll_initialized;
	struct client_s *clients;
	int maxclients;
	int maxclientslimit;
	int spawncount;
	int serverflags;
	server_log_t log;
	double next_cleartime;
	double next_sampletime;
	server_stats_t stats;
	qboolean isSecure;
};

#endif // HL_ENGINE_SERVER_STATIC_H
