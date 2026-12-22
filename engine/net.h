#ifndef HL_ENGINE_NET_H
#define HL_ENGINE_NET_H

#include "engine_common.h"
#include <sys/socket.h>
#include "netadr.h"
#include "enums.h"
#include "cvardef.h"



#define svc_nop 1
#define svc_disconnect 2
#define svc_event 3
#define svc_version 4
#define svc_setview 5
#define svc_sound 6
#define svc_time 7
#define svc_print 8
#define svc_stufftext 9
#define svc_setangle 10
#define svc_serverinfo 11
#define svc_lightstyle 12
#define svc_updateuserinfo 13
#define svc_deltadescription 14
#define svc_clientdata 15
#define svc_pings 17
#define svc_particle 18
#define svc_damage 19
#define svc_spawnstatic 20
#define svc_event_reliable 21
#define svc_spawnbaseline 22
#define svc_tempentity 23
#define svc_setpause 24
#define svc_signonnum 25
#define svc_centerprint 26
#define svc_spawnstaticsound 29
#define svc_cdtrack 32
#define svc_restore 33
#define svc_weaponanim 35
#define svc_addangle 38
#define svc_newusermsg 39
#define svc_packetentities 40
#define svc_deltapacketentities 41
#define svc_chokecount 42
#define svc_resourcelist 43
#define svc_newmovevars 44
#define svc_resourcerequest 45
#define svc_customization 46
#define svc_crosshairangle 47
#define svc_soundfade 48
#define svc_filetxferfailed 49
#define svc_voiceinit 52
#define svc_voicedata 53
#define svc_sendextrainfo 54
#define svc_resourcelocation 56
#define svc_sendcvarvalue 57
#define svc_sendcvarvalue2 58
#define svc_endoflist 59

#define MAX_USER_MSG_DATA 192
#define SND_FL_VOLUME      (1 << 0)
#define SND_FL_ATTENUATION (1 << 1)
#define SND_FL_LARGE_INDEX (1 << 2)
#define SND_FL_PITCH       (1 << 3)
#define SND_FL_SENTENCE    (1 << 4)
#define SND_STOP           (1 << 5)
#define SND_CHANGE_VOL     (1 << 6)
#define SND_CHANGE_PITCH   (1 << 7)
#define SND_SPAWNING       (1 << 8)

#define MULTICAST_ALL 1
#define MULTICAST_PVS 2
#define MULTICAST_PAS 4
#define MULTICAST_NOTHOST 128

#define PROTOCOL_VERSION 48
#define PROTOCOL_HASHEDCDKEY 2
#define PROTOCOL_STEAM 3
#define S2A_LOGSTRING 'S'
#define S2A_PRINT 'l'

typedef struct netchan_s netchan_t;
typedef struct fragbuf_s fragbuf_t;
typedef struct fragbufwaiting_s fragbufwaiting_t;

typedef struct
{
	int size;
	double time;
} flowstats_t;

typedef struct
{
	flowstats_t stats[32];
	int current;
	double nextcompute;
	float kbytespersec;
	float avgkbytespersec;
} flow_t;

struct fragbuf_s
{
	struct fragbuf_s *next;
	int bufferid;
	sizebuf_t frag_message;
	byte frag_message_buf[1400];
	qboolean isfile;
	qboolean isbuffer;
	qboolean iscompressed;
	char filename[260];
	int foffset;
	int size;
};

struct fragbufwaiting_s
{
	struct fragbufwaiting_s *next;
	int fragbufcount;
	fragbuf_t *fragbufs;
};

struct netchan_s
{
	netsrc_t sock;
	netadr_t remote_address;
	int player_slot;
	float last_received;
	float connect_time;
	double rate;
	double cleartime;
	int incoming_sequence;
	int incoming_acknowledged;
	int incoming_reliable_acknowledged;
	int incoming_reliable_sequence;
	int outgoing_sequence;
	int reliable_sequence;
	int last_reliable_sequence;
	void *connection_status;
	int (*pfnNetchan_Blocksize)(void *);
	sizebuf_t message;
	byte message_buf[5990];
	int reliable_length;
	byte reliable_buf[5990];
	fragbufwaiting_t *waitlist[2];
	int reliable_fragment[2];
	unsigned int reliable_fragid[2];
	fragbuf_t *fragbufs[2];
	int fragbufcount[2];
	short frag_startpos[2];
	short frag_length[2];
	fragbuf_t *incomingbufs[2];
	qboolean incomingready[2];
	char incomingfilename[260];
	void *tempbuffer;
	int tempbuffersize;
	flow_t flow[2];
};

#ifdef __cplusplus
extern "C" {
#endif

void NetadrToSockadr( netadr_t *a, struct sockaddr *s );
void SockadrToNetadr( struct sockaddr *s, netadr_t *a );
void NET_TransferRawData( sizebuf_t *msg, unsigned char *pStart, int nSize );
void NET_ThreadUnlock( void );
void NET_ThreadLock( void );
void NET_AdjustLag( void );
void NET_StartThread( void );
void NET_StopThread( void );
void *net_malloc( size_t size );
void NET_SendLoopPacket( netsrc_t sock, int length, void *data, netadr_t to );
char *NET_ErrorString( int code );
unsigned short NET_HostToNetShort( unsigned short us_in );
qboolean NET_StringToSockaddr( char *s, struct sockaddr *sadr );
qboolean NET_GetLoopPacket( netsrc_t sock, netadr_t *in_from, sizebuf_t *msg );
qboolean NET_LagPacket( qboolean newdata, netsrc_t sock, netadr_t *from, sizebuf_t *data );
void NET_FlushSocket( netsrc_t sock );
qboolean NET_GetLong( byte *pData, int size, int *outSize );
qboolean NET_QueuePacket( netsrc_t sock );
int NET_Sleep_Timeout( void );
int NET_Sleep( void );
void NET_AllocateQueues( void );
void NET_FlushQueues( void );
int NET_SendToImpl( netsrc_t sock, int s, char *packet, int len, int flags, const struct sockaddr *to, int tolen );
int NET_SendLong( netsrc_t sock, int s, const char *buf, int len, int flags, const struct sockaddr *to, int tolen );
int NET_IPSocket( char *net_interface, int port, qboolean multicast );
void NET_OpenIP( void );
qboolean NET_JoinGroup( netsrc_t sock, netadr_t addr );
qboolean NET_LeaveGroup( netsrc_t sock, netadr_t addr );
extern int use_thread;
extern cvar_t iphostport;
extern cvar_t hostport;
extern cvar_t multicastport;
extern cvar_t fakelag;
extern cvar_t fakeloss;
extern cvar_t net_graph;
extern cvar_t net_graphwidth;
extern cvar_t net_scale;
extern cvar_t net_graphpos;
extern byte net_message_buffer[65536];
extern byte in_message_buf[65536];
extern sizebuf_t in_message;
extern netadr_t in_from;
extern int ip_sockets[3];
extern void *hNetThread;
extern netadr_t net_local_adr;
extern netadr_t net_from;
extern sizebuf_t net_message;
extern qboolean noip;
void NET_Init( void );
void NET_Shutdown( void );
qboolean NET_GetPacket( netsrc_t sock );
void NET_SendPacket( netsrc_t sock, int length, void *data, netadr_t to );
void NET_Config( qboolean multiplayer );
int NET_IsConfigured( void );
qboolean NET_CompareAdr( netadr_t a, netadr_t b );
qboolean NET_CompareClassBAdr( netadr_t a, netadr_t b );
qboolean NET_IsReservedAdr( netadr_t a );
qboolean NET_IsLocalAddress( netadr_t adr );
qboolean NET_CompareBaseAdr( netadr_t a, netadr_t b );
char *NET_AdrToString( netadr_t a );
char *NET_BaseAdrToString( netadr_t a );
qboolean NET_StringToAdr( char *s, netadr_t *a );
void NET_ClearLagData( qboolean bClient, qboolean bServer );
extern int net_drop;
void Netchan_Init( void );
void Netchan_Clear( netchan_t *chan );
void Netchan_Setup(netsrc_t socketnumber, netchan_t *chan, netadr_t adr, int player_slot, void *connection_status, qboolean (*pfnNetchan_Blocksize)(void *));
void Netchan_Transmit( netchan_t *chan, int length, byte *data );
void Netchan_OutOfBandPrint( netsrc_t sock, netadr_t adr, char *format, ... );
void Netchan_CreateFragments( qboolean server, netchan_t *chan, sizebuf_t *msg );
int Netchan_CreateFileFragments( qboolean server, netchan_t *chan, char *filename );
void Netchan_CreateFileFragmentsFromBuffer( qboolean server, netchan_t *chan, char *filename, unsigned char *uncompressed_pbuf, int uncompressed_size );
void Netchan_FragSend( netchan_t *chan );
qboolean Netchan_CanPacket( netchan_t *chan );
qboolean Netchan_Process( netchan_t *chan );
qboolean Netchan_CopyNormalFragments( netchan_t *chan );
qboolean Netchan_CopyFileFragments( netchan_t *chan );
qboolean Netchan_IncomingReady( netchan_t *chan );
extern cvar_t clockwindow;
void NET_GetLocalAddress( void );
qboolean NET_ShouldUseSteamFakeIP( void );
void NET_CheckCleanupFakeIPConnection( netsrc_t socketnumber, netadr_t *remote_address );
int NET_SteamFakeIPSendTo( netsrc_t socketnumber, int s, char *packet, int len, int flags, const struct sockaddr *to, int tolen );
int NET_SteamFakeIPRecvFrom( netsrc_t socketnumber, char *packet, int max_len, int flags, int ret, struct sockaddr *from, socklen_t *fromlen );
void NET_SteamFakeIPDestroySocket( netsrc_t socketnumber );
qboolean NET_IsSteamFakeIP( netsrc_t socketnumber, const struct sockaddr *to );
void Net_CheckOpenFakeUDPPorts( qboolean bClient );
void Net_PollSteamFakeIPResult( void );
void NET_NetAdr_SetIP( netadr_t *addr, unsigned int ip );
void NET_NetAdr_SetPort( netadr_t *addr, unsigned short port );
unsigned short NET_NetAdr_GetPort( netadr_t *addr );
unsigned int NET_NetAdr_GetIPNetworkByteOrder( netadr_t *addr );
unsigned int NET_NetAdr_GetIPHostByteOrder( netadr_t *addr );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_NET_H
