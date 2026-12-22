#ifndef HL_ENGINE_CLIENT_H
#define HL_ENGINE_CLIENT_H

#include "net.h"
#include "progs.h"
#include "delta_packet.h"
#include "custom.h"
#include "consistency.h"
#include "event.h"
#include "cl_entity.h"
#include "screenfade.h"
#include "dlight.h"

typedef struct client_static_s client_static_t;
typedef struct player_info_s player_info_t;

typedef struct
{
	usercmd_t cmd;
	float senttime;
	float receivedtime;
	float frame_lerp;
	qboolean processedfuncs;
	qboolean heldback;
	int sendsize;
} cmd_t;

typedef struct
{
	double receivedtime;
	double latency;
	qboolean invalid;
	qboolean choked;
	entity_state_t playerstate[32];
	double time;
	clientdata_t clientdata;
	weapon_data_t weapondata[64];
	packet_entities_t packet_entities;
	unsigned short clientbytes;
	unsigned short playerinfobytes;
	unsigned short packetentitybytes;
	unsigned short tentitybytes;
	unsigned short soundbytes;
	unsigned short eventbytes;
	unsigned short usrbytes;
	unsigned short voicebytes;
	unsigned short msgbytes;
} frame_t;

struct player_info_s
{
	int userid;
	char userinfo[256];
	char name[32];
	int spectator;
	int ping;
	int packet_loss;
	char model[64];
	int topcolor;
	int bottomcolor;
	int renderframe;
	int gaitsequence;
	float gaitframe;
	float gaityaw;
	vec3_t prevgaitorigin;
	customization_t customdata;
	char hashedcdkey[16];
	uint64 m_nSteamID;
};

typedef enum
{
	ca_dedicated = 0,
	ca_disconnected = 1,
	ca_connecting = 2,
	ca_connected = 3,
	ca_uninitialized = 4,
	ca_active = 5,
} cactive_t;

typedef struct
{
	int nStartPercent;
	int nClientSoundFadePercent;
	double soundFadeStartTime;
	int soundFadeOutTime;
	int soundFadeHoldTime;
	int soundFadeInTime;
} soundfade_t;

struct client_static_s
{
	cactive_t state;
	netchan_t netchan;
	sizebuf_t datagram;
	byte datagram_buf[6000];
	double connect_time;
	int connect_retry;
	int challenge;
	byte authprotocol;
	int userid;
	char trueaddress[32];
	float slist_time;
	int signon;
	char servername[260];
	char mapstring[64];
	char spawnparms[2048];
	char userinfo[256];
	float nextcmdtime;
	int lastoutgoingcommand;
	int demonum;
	char demos[32][16];
	qboolean demorecording;
	qboolean demoplayback;
	qboolean timedemo;
	float demostarttime;
	int demostartframe;
	int forcetrack;
	FileHandle_t demofile;
	FileHandle_t demoheader;
	qboolean demowaiting;
	qboolean demoappending;
	char demofilename[260];
	int demoframecount;
	int td_lastframe;
	int td_startframe;
	float td_starttime;
	incomingtransfer_t dl;
	float packet_loss;
	double packet_loss_recalc_time;
	int playerbits;
	soundfade_t soundfade;
	char physinfo[256];
	unsigned char md5_clientdll[16];
	netadr_t game_stream;
	netadr_t connect_stream;
	qboolean passive;
	qboolean spectator;
	qboolean director;
	qboolean fSecureClient;
	qboolean isVAC2Secure;
	long unsigned long GameServerSteamID;
	int build_num;
};

typedef struct
{
	int max_edicts;
	resource_t resourcesonhand;
	resource_t resourcesneeded;
	resource_t resourcelist[1280];
	int num_resources;
	qboolean need_force_consistency_response;
	char serverinfo[512];
	int servercount;
	int validsequence;
	int parsecount;
	int parsecountmod;
	int stats[32];
	int weapons;
	usercmd_t cmd;
	vec3_t viewangles;
	vec3_t punchangle;
	vec3_t crosshairangle;
	vec3_t simorg;
	vec3_t simvel;
	vec3_t simangles;
	vec_t predicted_origins[64][3];
	vec3_t prediction_error;
	float idealpitch;
	vec3_t viewheight;
	screenfade_t sf;
	qboolean paused;
	int onground;
	int moving;
	int waterlevel;
	int usehull;
	float maxspeed;
	int pushmsec;
	int light_level;
	int intermission;
	double mtime[2];
	double time;
	double oldtime;
	frame_t frames[64];
	cmd_t commands[64];
	local_state_t predicted_frames[64];
	int delta_sequence;
	int playernum;
	struct event_s event_precache[256];
	struct model_s *model_precache[512];
	int model_precache_count;
	struct sfx_s *sound_precache[512];
	consistency_t consistency_list[512];
	int num_consistency;
	int highentity;
	char levelname[40];
	int maxclients;
	int gametype;
	int viewentity;
	struct model_s *worldmodel;
	struct efrag_s *free_efrags;
	int num_entities;
	int num_statics;
	cl_entity_t viewent;
	int cdtrack;
	int looptrack;
	CRC32_t serverCRC;
	unsigned char clientdllmd5[16];
	float weaponstarttime;
	int weaponsequence;
	int fPrecaching;
	dlight_t *pLight;
	player_info_t players[32];
	entity_state_t instanced_baseline[64];
	int instanced_baseline_number;
	CRC32_t mapCRC;
	event_state_t events;
	char downloadUrl[128];
} client_state_t;

typedef enum
{
	CAREER_NONE = 0,
	CAREER_LOADING = 1,
	CAREER_PLAYING = 2,
} CareerStateType;

#ifdef __cplusplus
extern "C" {
#endif

extern client_static_t cls;
extern client_state_t cl;
#if defined( HW_ENGINE ) && !defined( HL_ENGINE_CORE_ONLY )
extern cl_entity_t *cl_entities;
#define STAT_HEALTH 0
#define STAT_WEAPON 2
#define MAX_LIGHTSTYLES 64
typedef struct
{
	int length;
	char map[64];
} lightstyle_t;

extern lightstyle_t cl_lightstyle[MAX_LIGHTSTYLES];

#define MAX_DLIGHTS 32
#define MAX_ELIGHTS 64
extern dlight_t cl_dlights[MAX_DLIGHTS];
extern dlight_t cl_elights[MAX_ELIGHTS];
extern int cl_numvisedicts;
#define MAX_VISEDICTS 512
extern cl_entity_t *cl_visedicts[MAX_VISEDICTS];
extern int cl_numbeamentities;
extern cvar_t cl_solid_players;
extern cvar_t cl_needinstanced;
extern cvar_t cl_fixmodelinterpolationartifacts;
extern double parsecounttime;
extern double g_flLatency;

struct model_s *CL_GetModelByIndex( int index );
cl_entity_t *CL_EntityNum( int num );
void CL_SignonReply( void );
void CL_TempEntUpdate( void );
void CL_FireEvents( void );
qboolean CL_EntityTeleported( cl_entity_t *ent );
qboolean CL_CompareTimestamps( float t1, float t2 );
qboolean CL_ParametricMove( cl_entity_t *ent );
void CL_ProcessEntityUpdate( cl_entity_t *ent );
int CL_ParseDeltaHeader( qboolean *remove, qboolean *custom, int *numbase, qboolean *newbl, int *newblindex, qboolean full, int *offset );
void CL_FlushEntityPacket( qboolean needbitencodingframe );
void CL_ClearPacket( packet_entities_t *pPacket );
int CL_InterpolateModel( cl_entity_t *e );
void CL_ResetLatchedState( int pnum, packet_entities_t *pack, cl_entity_t *ent );
void CL_ProcessPlayerState( int playerindex, entity_state_t *state );
void CL_ProcessPacket( frame_t *frame );
qboolean CL_IsPlayerIndex( int index );
void CL_SetPacketFlag( packet_entities_t *pack, int index, int flag );
void CL_ResetFrameStats( frame_t *frame );
void CL_ParseClientdata( void );
void CL_ParsePacketEntities( qboolean delta, int *playerbits );
void CL_PrintEntity( cl_entity_t *ent );
void CL_Particle( vec_t *origin, int color, float life, int zpos, int zvel );
void CL_TouchLight( dlight_t *dl );
void CL_PlayerFlashlight( void );
void CL_AddModelEffects( int keynum, cl_entity_t *ent, struct model_s *model );
void CL_LinkCustomEntity( cl_entity_t *ent, entity_state_t *state );
void CL_LinkPacketEntities( void );
void CL_LinkPlayers( void );
struct physent_s;
void CL_AddStateToEntlist( struct physent_s *pe, entity_state_t *state );
void CL_SetSolidEntities( void );
void CL_SetUpPlayerPrediction( qboolean dopred, qboolean bIncludeLocalClient );
void CL_SetSolidPlayers( int playernum );
void CL_MoveAiments( void );
float CL_LerpPoint( void );
#endif

void CL_UpdateSoundFade( void );
void CL_DecayLights( void );
void CL_Init( void );
void CL_Shutdown( void );
void CL_ClearClientState( void );
void CL_Disconnect( void );
void CL_Disconnect_f( void );
void CL_EmitEntities( void );
qboolean CL_RequestMissingResources( void );
void CL_ShutDownClientStatic( void );
void CL_CheckClientState( void );
void CL_Move( void );
void CL_AdjustClock( void );
void CL_ReadPackets( void );
void CL_CheckForResend( void );
void CL_StopPlayback( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CLIENT_H
