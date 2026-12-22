#ifndef HL_ENGINE_SERVER_H
#define HL_ENGINE_SERVER_H

#include "net.h"
#include "progs.h"
#include "custom.h"
#include "consistency.h"
#include "delta_packet.h"
#include "event.h"
#include "userid.h"
#include "server_static.h"

#define MAX_MODELS 512
#define MAX_SOUNDS 512
#define MAX_EVENTS 256
#define MAX_GENERIC 512
#define MAX_CLIENTS 32
#define MAX_LOCALINFO_STRING 32768
#define MAX_SERVERINFO_STRING 512
#define MAX_INFO_STRING 256

typedef struct client_s client_t;

typedef enum
{
	RD_NONE = 0,
	RD_CLIENT = 1,
	RD_PACKET = 2,
} redirect_t;

typedef enum
{
	ss_dead = 0,
	ss_loading = 1,
	ss_active = 2,
} server_state_t;

typedef struct
{
	qboolean active;
	qboolean paused;
	qboolean loadgame;
	double time;
	double oldtime;
	int lastcheck;
	double lastchecktime;
	char name[64];
	char oldname[64];
	char startspot[64];
	char modelname[64];
	struct model_s *worldmodel;
	CRC32_t worldmapCRC;
	unsigned char clientdllmd5[16];
	resource_t resourcelist[1280];
	int num_resources;
	consistency_t consistency_list[512];
	int num_consistency;
	char *model_precache[512];
	struct model_s *models[512];
	unsigned char model_precache_flags[512];
	struct event_s event_precache[256];
	char *sound_precache[512];
	short sound_precache_hashedlookup[1023];
	qboolean sound_precache_hashedlookup_built;
	char *generic_precache[512];
	char generic_precache_names[512][64];
	int num_generic_names;
	char *lightstyles[64];
	int num_edicts;
	int max_edicts;
	edict_t *edicts;
	struct entity_state_s *baselines;
	struct extra_baselines_s *instance_baselines;
	server_state_t state;
	sizebuf_t datagram;
	byte datagram_buf[6000];
	sizebuf_t reliable_datagram;
	byte reliable_datagram_buf[6000];
	sizebuf_t multicast;
	byte multicast_buf[1024];
	sizebuf_t spectator;
	byte spectator_buf[1024];
	sizebuf_t signon;
	byte signon_data[32768];
} server_t;

typedef struct
{
	double senttime;
	float ping_time;
	clientdata_t clientdata;
	weapon_data_t weapondata[64];
	packet_entities_t entities;
} client_frame_t;

struct client_s
{
	qboolean active;
	qboolean spawned;
	qboolean fully_connected;
	qboolean connected;
	qboolean uploading;
	qboolean hasusrmsgs;
	qboolean has_force_unmodified;
	netchan_t netchan;
	int chokecount;
	int delta_sequence;
	qboolean fakeclient;
	qboolean proxy;
	usercmd_t lastcmd;
	double connecttime;
	double cmdtime;
	double ignorecmdtime;
	float latency;
	float packet_loss;
	double localtime;
	double nextping;
	double svtimebase;
	sizebuf_t datagram;
	byte datagram_buf[6000];
	double connection_started;
	double next_messagetime;
	double next_messageinterval;
	qboolean send_message;
	qboolean skip_message;
	client_frame_t *frames;
	event_state_t events;
	edict_t *edict;
	const edict_t *pViewEntity;
	int userid;
	USERID_t network_userid;
	char userinfo[256];
	qboolean sendinfo;
	float sendinfo_time;
	char hashedcdkey[64];
	char name[32];
	int topcolor;
	int bottomcolor;
	int entityId;
	resource_t resourcesonhand;
	resource_t resourcesneeded;
	FileHandle_t upload;
	qboolean uploaddoneregistering;
	customization_t customdata;
	int crcValue;
	int lw;
	int lc;
	char physinfo[256];
	qboolean m_bLoopback;
	uint32 m_VoiceStreams[2];
	double m_lastvoicetime;
	int m_sendrescount;
	qboolean m_bSentNewResponse;
};

typedef enum
{
	sv_packet_nodelta = 0,
	sv_packet_delta = 1,
} sv_delta_t;

enum
{
	SND_ANYPLAYER = 0,
	SND_NOTHOST = 1,
};

#ifdef __cplusplus
extern "C" {
#endif

extern cvar_t sv_voicecodec;
extern cvar_t sv_voiceenable;
extern cvar_t sv_voicequality;
extern cvar_t sv_uploadinterval;
extern cvar_t rcon_password;
extern cvar_t sv_enableoldqueries;
extern cvar_t sv_instancedbaseline;
extern cvar_t sv_contact;
extern cvar_t sv_maxupdaterate;
extern cvar_t sv_minupdaterate;
extern cvar_t sv_filterban;
extern cvar_t sv_minrate;
extern cvar_t sv_maxrate;
extern cvar_t sv_logrelay;
extern cvar_t sv_language;
extern cvar_t violence_hblood;
extern cvar_t violence_ablood;
extern cvar_t violence_hgibs;
extern cvar_t violence_agibs;
extern cvar_t sv_newunit;
extern cvar_t laddermode;
extern cvar_t sv_timeout;
extern cvar_t sv_failuretime;
extern cvar_t sv_cheats;
extern cvar_t sv_password;
extern cvar_t sv_proxies;
extern cvar_t sv_outofdatetime;
extern cvar_t sv_allow_shaders;
extern cvar_t mapchangecfgfile;
extern cvar_t disconcfgfile;
extern cvar_t lservercfgfile;
extern cvar_t logsdir;
extern cvar_t bannedcfgfile;
extern cvar_t _sv_override_scientist_mdl;
extern cvar_t sv_allow_download;
extern cvar_t sv_send_logos;
extern cvar_t sv_send_resources;
extern cvar_t sv_logbans;
extern cvar_t sv_allow_upload;
extern cvar_t sv_max_upload;
extern cvar_t sv_max_upload_count;
extern cvar_t hpk_maxsize;
extern cvar_t sv_skycolor_r;
extern cvar_t sv_skycolor_g;
extern cvar_t sv_skycolor_b;
extern cvar_t sv_skyvec_x;
extern cvar_t sv_skyvec_y;
extern cvar_t sv_skyvec_z;
extern cvar_t sv_visiblemaxplayers;
extern cvar_t max_queries_sec;
extern cvar_t max_queries_sec_global;
extern cvar_t max_queries_window;
extern cvar_t sv_logblocks;
extern cvar_t sv_downloadurl;
extern cvar_t sv_allow_dlfile;
extern cvar_t sv_version;
extern cvar_t ui_cmd_on_connect;
extern cvar_t sv_use_steam_networking;
extern cvar_t sv_rcon_minfailures;
extern cvar_t sv_rcon_maxfailures;
extern cvar_t sv_rcon_minfailuretime;
extern cvar_t sv_rcon_banpenalty;
extern cvar_t sv_bounce;
extern cvar_t sv_spectatormaxspeed;
extern cvar_t sv_zmax;
extern cvar_t sv_wateramp;
extern cvar_t sv_skyname;
extern server_static_t svs;
extern server_t sv;
extern cvar_t skill;
extern cvar_t deathmatch;
extern cvar_t coop;
extern cvar_t sv_lan;
extern cvar_t sv_lan_rate;
extern cvar_t sv_airaccelerate;
extern cvar_t sv_wateraccelerate;
extern cvar_t sv_waterfriction;
extern cvar_t sv_maxvelocity;
extern cvar_t sv_gravity;
extern cvar_t sv_stepsize;
extern cvar_t sv_friction;
extern cvar_t sv_edgefriction;
extern cvar_t sv_stopspeed;
extern cvar_t sv_maxspeed;
extern cvar_t sv_accelerate;
extern cvar_t sv_aim;
extern cvar_t sv_allow_autoaim;
extern cvar_t sv_footsteps;
extern cvar_t sv_rollspeed;
extern cvar_t sv_rollangle;
extern cvar_t sv_unlag;
extern cvar_t sv_maxunlag;
extern cvar_t sv_unlagpush;
extern cvar_t sv_unlagsamples;
extern cvar_t mp_consistency;
extern cvar_t mapcyclefile;
extern cvar_t motdfile;
extern cvar_t servercfgfile;
extern client_t *host_client;
extern edict_t *sv_player;
extern int g_groupmask;
extern int g_groupop;
void SV_Init( void );
void SV_InitEncoders( void );
void SV_SetMaxclients( void );
void SV_SkipUpdates( void );
void SV_ClearFrames( client_frame_t **frames );
void SV_ClearPacketEntities( client_frame_t *frame );
void SV_AllocClientFrames( void );
void SV_InactivateClients( void );
void SV_ExtractFromUserinfo( client_t *cl );
int SV_PointLeafnum( vec_t *p );
void SV_DeallocateDynamicData( void );
void SV_ResetModInfo( void );
void SV_StartParticle( const vec_t *org, const vec_t *dir, int color, int count );
void SV_StartSound( int recipients, edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch );
qboolean SV_BuildSoundMsg( edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch, const float *origin, sizebuf_t *buffer );
void SV_DropClient( client_t *cl, qboolean crash, char *fmt, ... );
void SV_FullClientUpdate( client_t *cl, sizebuf_t *sb );
int SV_CalcPing( client_t *cl );
void SV_CountPlayers( int *clients );
void SV_ClientPrintf( char *fmt, ... );
void SV_BroadcastPrintf( char *fmt, ... );
void SV_Frame( void );
void SV_CheckForRcon( void );
void SV_ClearCaches( void );
void SV_BroadcastCommand( char *fmt, ... );
void SV_Multicast( edict_t *ent, vec_t *origin, int to, qboolean reliable );
qboolean SV_ValidClientMulticast( client_t *client, int soundLeaf, int to );
int SV_SpawnServer( qboolean bIsDemo, char *server, char *startspot );
void SV_ServerShutdown( void );
void SV_LoadEntities( void );
void SV_ClearEntities( void );
void SV_ActivateServer( int runPhysics );
char *SV_GetClientIDString( client_t *client );
char *SV_GetIDString( USERID_t *id );
void SV_ClearResourceLists( client_t *cl );
void SV_RequestMissingResourcesFromClients( void );
void SV_PropagateCustomizations( void );
void SV_MoveToOnHandList( resource_t *pResource );
void SV_RunCmd( usercmd_t *ucmd, int random_seed );
void SV_PreRunCmd( void );
void SV_ExecuteClientMessage( client_t *cl );
void SV_SendConsistencyList( sizebuf_t *msg );
void SV_Physics( void );
void SV_Impact( edict_t *e1, edict_t *e2, trace_t *ptrace );
qboolean SV_CheckBottom( edict_t *ent );
qboolean SV_movestep( edict_t *ent, vec_t *move, qboolean relink );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SERVER_H
