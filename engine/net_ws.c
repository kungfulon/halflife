#define HL_SOFTWARE_MODEL

#include "server_internal.h"
#include "cmd.h"
#include "client_api.h"
#ifndef HW_ENGINE
#include "pmove.h"
#else
#include "basetypes.h"
#ifdef SW_ENGINE
#include "draw.h"
extern viddef_t vid;
#else
#include "pm_movevars.h"
#include "r_shared.h"
#include "vid.h"
#endif
#include "client.h"
extern cvar_t cl_cmdrate;
extern cvar_t cl_updaterate;
extern cvar_t cl_showfps;
extern cvar_t scr_graphheight;
kbutton_t *ClientDLL_FindKey( const char *name );
void NET_InitColors( void );
#endif

#include <sys/time.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>

int use_thread = 0;
static qboolean net_thread_initialized;
static cvar_t net_address = { "net_address", "" };
static cvar_t ipname = { "ip", "localhost" };
cvar_t iphostport = { "ip_hostport", "0" };
cvar_t hostport = { "hostport", "0" };
static cvar_t defport = { "port", "27015" };
static cvar_t ip_clientport = { "ip_clientport", "0" };
static cvar_t clientport = { "clientport", "27005" };
cvar_t clockwindow = { "clockwindow", "0.5" };
cvar_t multicastport = { "multicastport", "27025" };

extern cvar_t sys_ticrate;

cvar_t fakelag = { "fakelag", "0.0" };
cvar_t fakeloss = { "fakeloss", "0.0" };
cvar_t net_graph = { "net_graph", "0", FCVAR_ARCHIVE };
cvar_t net_graphwidth = { "net_graphwidth", "150" };
cvar_t net_scale = { "net_scale", "5", FCVAR_ARCHIVE };
cvar_t net_graphpos = { "net_graphpos", "1", FCVAR_ARCHIVE };

#ifndef SW_ENGINE
extern cvar_t net_showpackets;
#endif
extern cvar_t sv_cheats;

qboolean noip = false;
netadr_t net_local_adr;
netadr_t net_from;
byte net_message_buffer[65536];
sizebuf_t net_message;
byte in_message_buf[65536];
sizebuf_t in_message;
netadr_t in_from;
int ip_sockets[3] = { 0 };
static int net_sleepforever = 1;

#define MAX_LOOPBACK 4
#define MAX_UDP_PACKET 6037

typedef struct
{
	byte data[MAX_UDP_PACKET];
	int datalen;
} loopmsg_t;

typedef struct
{
	loopmsg_t msgs[MAX_LOOPBACK];
	int get;
	int send;
} loopback_t;

static loopback_t loopbacks[2];

typedef struct packetlag_s
{
	unsigned char *pPacketData;
	int nSize;
	netadr_t net_from;
	float receivedTime;
	struct packetlag_s *pNext;
	struct packetlag_s *pPrev;
} packetlag_t;

static packetlag_t g_pLagData[3];

void NET_ThreadLock( void )
{
}

void NET_ThreadUnlock( void )
{
}

unsigned short Q_ntohs( unsigned short us_in )
{
	return ntohs( us_in );
}

void NetadrToSockadr( netadr_t *a, struct sockaddr *s )
{
	Q_memset( s, 0, sizeof( *s ) );
	if ( a->type == NA_BROADCAST )
	{
		s->sa_family = AF_INET;
		( (struct sockaddr_in *)s )->sin_port = a->port;
		( (struct sockaddr_in *)s )->sin_addr.s_addr = INADDR_BROADCAST;
	}
	else if ( a->type == NA_IP )
	{
		s->sa_family = AF_INET;
		( (struct sockaddr_in *)s )->sin_addr.s_addr = *(unsigned int *)a->ip;
		( (struct sockaddr_in *)s )->sin_port = a->port;
	}
}

void SockadrToNetadr( struct sockaddr *s, netadr_t *a )
{
	if ( s->sa_family == AF_INET )
	{
		a->type = NA_IP;
		*(int *)a->ip = *(int *)&( (struct sockaddr_in *)s )->sin_addr;
		a->port = ( (struct sockaddr_in *)s )->sin_port;
	}
}

unsigned short NET_HostToNetShort( unsigned short us_in )
{
	return htons( us_in );
}

qboolean NET_CompareAdr( netadr_t a, netadr_t b )
{
	if ( a.type != b.type )
		return false;
	if ( a.type == NA_LOOPBACK )
		return true;
	if ( a.type == NA_IP )
		return *(unsigned int *)a.ip == *(unsigned int *)b.ip && a.port == b.port;
	return false;
}

qboolean NET_CompareClassBAdr( netadr_t a, netadr_t b )
{
	if ( a.type != b.type )
		return false;
	if ( a.type == NA_LOOPBACK )
		return true;
	if ( a.type == NA_IP )
		return *(unsigned short *)a.ip == *(unsigned short *)b.ip;
	return false;
}

qboolean NET_IsReservedAdr( netadr_t a )
{
	if ( a.type == NA_LOOPBACK )
		return true;
	if ( a.type != NA_IP )
		return false;
	if ( a.ip[0] == 10 || a.ip[0] == 127 )
		return true;
	if ( a.ip[0] == 172 && a.ip[1] >= 16 && a.ip[1] <= 31 )
		return true;
	if ( a.ip[0] == 192 && a.ip[1] >= 168 )
		return true;
	return false;
}

qboolean NET_CompareBaseAdr( netadr_t a, netadr_t b )
{
	if ( a.type != b.type )
		return false;
	if ( a.type == NA_LOOPBACK )
		return true;
	if ( a.type == NA_IP )
		return *(unsigned int *)a.ip == *(unsigned int *)b.ip;
	return false;
}

char *NET_AdrToString( netadr_t a )
{
	static char s[64];

	Q_memset( s, 0, sizeof( s ) );
	if ( a.type == NA_LOOPBACK )
		snprintf( s, sizeof( s ), "loopback" );
	else if ( a.type == NA_IP )
		snprintf( s, sizeof( s ), "%i.%i.%i.%i:%i", a.ip[0], a.ip[1], a.ip[2], a.ip[3], ntohs( a.port ) );
	return s;
}

char *NET_BaseAdrToString( netadr_t a )
{
	static char s[64];

	Q_memset( s, 0, sizeof( s ) );
	if ( a.type == NA_LOOPBACK )
		snprintf( s, sizeof( s ), "loopback" );
	else if ( a.type == NA_IP )
		snprintf( s, sizeof( s ), "%i.%i.%i.%i", a.ip[0], a.ip[1], a.ip[2], a.ip[3] );
	return s;
}

qboolean NET_StringToSockaddr( char *s, struct sockaddr *sadr )
{
	struct hostent *h;
	char *colon;
	int val;
	char copy[128];

	Q_memset( sadr, 0, sizeof( *sadr ) );
	sadr->sa_family = AF_INET;
	( (struct sockaddr_in *)sadr )->sin_port = 0;

	Q_strncpy( copy, s, sizeof( copy ) - 1 );
	copy[sizeof( copy ) - 1] = 0;
	for ( colon = copy; *colon; colon++ )
	{
		if ( *colon == ':' )
		{
			*colon = 0;
			val = atoi( colon + 1 );
			( (struct sockaddr_in *)sadr )->sin_port = htons( val );
		}
	}

	( (struct sockaddr_in *)sadr )->sin_addr.s_addr = inet_addr( copy );
	if ( ( (struct sockaddr_in *)sadr )->sin_addr.s_addr == INADDR_NONE )
	{
		h = gethostbyname( copy );
		if ( !h )
			return false;
		( (struct sockaddr_in *)sadr )->sin_addr.s_addr = *(unsigned int *)h->h_addr;
	}
	return true;
}

qboolean NET_StringToAdr( char *s, netadr_t *a )
{
	struct sockaddr sadr;
	if ( !Q_strcmp( s, "localhost" ) || !Q_strcmp( s, "127.0.0.1" ) )
	{
		Q_memset( a, 0, sizeof( *a ) );
		a->type = NA_LOOPBACK;
		return true;
	}
	if ( !NET_StringToSockaddr( s, &sadr ) )
		return false;
	SockadrToNetadr( &sadr, a );
	return true;
}

qboolean NET_IsLocalAddress( netadr_t adr )
{
	if ( adr.type == NA_LOOPBACK )
		return true;
	return adr.type == NA_IP && adr.ip[0] == 127 && !adr.ip[1] && !adr.ip[2] && adr.ip[3] == 1;
}

char *NET_ErrorString( int code )
{
	return strerror( code );
}

void NET_TransferRawData( sizebuf_t *msg, unsigned char *pStart, int nSize )
{
	Q_memcpy( msg->data, pStart, nSize );
	msg->cursize = nSize;
}

qboolean NET_GetLoopPacket( netsrc_t sock, netadr_t *in_from, sizebuf_t *msg )
{
	int i;
	loopback_t *loop;

	loop = &loopbacks[sock];
	if ( loop->send - loop->get > MAX_LOOPBACK )
		loop->get = loop->send - MAX_LOOPBACK;
	if ( loop->get >= loop->send )
		return false;

	i = loop->get & ( MAX_LOOPBACK - 1 );
	loop->get++;
	NET_TransferRawData( msg, loop->msgs[i].data, loop->msgs[i].datalen );
	Q_memset( in_from, 0, sizeof( *in_from ) );
	in_from->type = NA_LOOPBACK;
	return true;
}

void NET_SendLoopPacket( netsrc_t sock, int length, void *data, netadr_t to )
{
	int i;
	loopback_t *loop;

	loop = &loopbacks[sock ^ 1];
	i = loop->send & ( MAX_LOOPBACK - 1 );
	loop->send++;
	Q_memcpy( loop->msgs[i].data, data, length );
	loop->msgs[i].datalen = length;
}

void NET_RemoveFromPacketList( packetlag_t *pPacket )
{
	pPacket->pPrev->pNext = pPacket->pNext;
	pPacket->pNext->pPrev = pPacket->pPrev;
	pPacket->pNext = pPacket->pPrev = NULL;
}

int NET_CountLaggedList( packetlag_t *pList )
{
	int c = 0;
	packetlag_t *p;

	for ( p = pList->pNext; p && p != pList; p = p->pNext )
		c++;
	return c;
}

void NET_ClearLaggedList( packetlag_t *pList )
{
	packetlag_t *p, *n;

	for ( p = pList->pNext; p && p != pList; p = n )
	{
		n = p->pNext;
		NET_RemoveFromPacketList( p );
		if ( p->pPacketData )
		{
			Mem_Free( p->pPacketData );
			p->pPacketData = NULL;
		}
		Mem_Free( p );
	}
	pList->pNext = pList->pPrev = pList;
}

void NET_AddToLagged( netsrc_t sock, packetlag_t *pList, packetlag_t *pPacket, netadr_t *net_from, sizebuf_t messagedata, float timestamp )
{
	unsigned char *pStart;

	if ( pPacket->pPrev || pPacket->pNext )
	{
		Con_Printf( "Packet already linked\n" );
		return;
	}
	pPacket->pPrev = pList->pPrev;
	pList->pPrev->pNext = pPacket;
	pList->pPrev = pPacket;
	pPacket->pNext = pList;

	pStart = messagedata.data;
	pPacket->pPacketData = Mem_Malloc( messagedata.cursize );
	Q_memcpy( pPacket->pPacketData, pStart, messagedata.cursize );
	pPacket->nSize = messagedata.cursize;
	pPacket->receivedTime = timestamp;
	pPacket->net_from = *net_from;
}

static float gFakeLag;

void NET_AdjustLag( void )
{
	static double lasttime;
	double dt;
	float diff, converge;

	dt = realtime - lasttime;
	if ( dt < 0 )
		dt = 0;
	if ( dt > 0.1 )
		dt = 0.1;
	lasttime = realtime;

	if ( !sv_cheats.value && fakelag.value )
	{
		Con_Printf( "Server must enable cheats to activate fakelag\n" );
		Cvar_SetValue( "fakelag", 0 );
		gFakeLag = 0;
		return;
	}
	if ( fakelag.value != gFakeLag )
	{
		diff = fakelag.value - gFakeLag;
		converge = dt * 200;
		if ( converge > fabs( diff ) )
			converge = fabs( diff );

		if ( diff < 0 )
			converge = -converge;
		gFakeLag += converge;
	}
}

qboolean NET_LagPacket( qboolean newdata, netsrc_t sock, netadr_t *from, sizebuf_t *data )
{
	packetlag_t *pNewPacketLag, *pPacket;
	static int losscount[3];
	float curtime;

	if ( gFakeLag <= 0 )
	{
		NET_ClearLagData( true, true );
		return newdata;
	}
	curtime = realtime;
	if ( newdata )
	{
		if ( fakeloss.value )
		{
			if ( !sv_cheats.value )
				Cvar_SetValue( "fakeloss", 0 );
			else
			{
				losscount[sock]++;
				if ( fakeloss.value > 0 )
				{
					if ( RandomLong( 0, 100 ) <= (int)fakeloss.value )
						return false;
				}
				else
				{
					int ninterval = (int)fabs( fakeloss.value );
					ninterval = ninterval >= 2 ? ninterval : 2;
					if ( !( losscount[sock] % ninterval ) )
						return false;
				}
			}
		}
		pNewPacketLag = Mem_ZeroMalloc( sizeof( packetlag_t ) );
		NET_AddToLagged( sock, &g_pLagData[sock], pNewPacketLag, from, *data, curtime );
	}

	pPacket = g_pLagData[sock].pNext;
	while ( pPacket != &g_pLagData[sock] )
	{
		if ( pPacket->receivedTime <= curtime - gFakeLag / 1000.0 )
		{
			NET_RemoveFromPacketList( pPacket );
			NET_TransferRawData( &in_message, pPacket->pPacketData, pPacket->nSize );
			in_from = pPacket->net_from;
			if ( pPacket->pPacketData )
				free( pPacket->pPacketData );
			Mem_Free( pPacket );
			return true;
		}
		pPacket = pPacket->pNext;
	}
	return false;
}

void NET_FlushSocket( netsrc_t sock )
{
	struct sockaddr from;
	int fromlen, net_socket;
	unsigned char buf[6010];

	net_socket = ip_sockets[sock];
	if ( !net_socket )
		return;

	fromlen = sizeof( from );
	while ( recvfrom( net_socket, buf, sizeof( buf ), 0, &from, (socklen_t *)&fromlen ) > 0 )
		;
	while ( NET_SteamFakeIPRecvFrom( sock, (char *)buf, sizeof( buf ), 0, 0, &from, (socklen_t *)&fromlen ) > 0 )
		;
}

typedef struct
{
	int currentSequence;
	int splitCount;
	int totalSize;
	char buffer[6010];
} LONGPACKET;

#pragma pack(push, 1)
typedef struct
{
	int netID;
	int sequenceNumber;
	byte packetID;
} SPLITPACKET;
#pragma pack(pop)

#define MAX_ROUTEABLE_PACKET 1400
#define SPLIT_SIZE ( MAX_ROUTEABLE_PACKET - sizeof( SPLITPACKET ) )
#define MAX_SPLIT_PACKETS ( sizeof( gNetSplit.buffer ) / SPLIT_SIZE + 1 )

LONGPACKET gNetSplit;

qboolean NET_GetLong( byte *pData, int size, int *outSize )
{
	int packetNumber, packetCount, sequenceNumber, offset;
	byte packetID;
	SPLITPACKET *pHeader;
	static int gNetSplitFlags[MAX_SPLIT_PACKETS] = { -1, -1, -1, -1, -1 };

	pHeader = (SPLITPACKET *)pData;
	sequenceNumber = pHeader->sequenceNumber;
	packetID = pHeader->packetID;
	packetNumber = packetID >> 4;
	packetCount = packetID & 15;

	if ( packetNumber >= MAX_SPLIT_PACKETS || packetCount > MAX_SPLIT_PACKETS )
	{
		Con_Printf( "Malformed packet number (%i)\n", packetNumber );
		return false;
	}

	if ( gNetSplit.currentSequence == -1 || sequenceNumber != gNetSplit.currentSequence )
	{
		gNetSplit.currentSequence = sequenceNumber;
		gNetSplit.splitCount = packetCount;
		if ( net_showpackets.value == 4 )
			Con_Printf( "<-- Split packet restart %i count %i seq\n", packetCount, sequenceNumber );
	}

	size -= sizeof( SPLITPACKET );
	if ( gNetSplitFlags[packetNumber] != sequenceNumber )
	{
		if ( packetNumber == packetCount - 1 )
			gNetSplit.totalSize = packetNumber * SPLIT_SIZE + size;

		gNetSplit.splitCount--;
		gNetSplitFlags[packetNumber] = sequenceNumber;
		if ( net_showpackets.value == 4 )
			Con_Printf( "<-- Split packet %i of %i, %i bytes %i seq\n",
				packetNumber + 1, packetCount, size, sequenceNumber );

		offset = packetNumber * SPLIT_SIZE;
		if ( offset + size > sizeof( gNetSplit.buffer ) )
		{
			Con_Printf( "Malformed packet size (%i, %i)\n", offset, size );
			return false;
		}
		memcpy( gNetSplit.buffer + offset, pData + sizeof( SPLITPACKET ), size );
	}
	else
		Con_Printf( "NET_GetLong:  Ignoring duplicated split packet %i of %i ( %i bytes )\n",
			packetNumber + 1, packetCount, size );

	if ( gNetSplit.splitCount <= 0 )
	{
		int i;
		for ( i = 0; i < packetCount; i++ )
		{
			if ( gNetSplitFlags[i] != gNetSplit.currentSequence )
			{
				Con_Printf( "Split packet without all %i parts, part %i had wrong sequence %i/%i\n",
					packetCount, i + 1, gNetSplitFlags[i], gNetSplit.currentSequence );
				return false;
			}
		}
		gNetSplit.currentSequence = -1;
		if ( gNetSplit.totalSize > sizeof( gNetSplit.buffer ) )
		{
			Con_Printf( "Split packet too large! %d bytes\n", gNetSplit.totalSize );
			return false;
		}
		memcpy( pData, gNetSplit.buffer, gNetSplit.totalSize );
		*outSize = gNetSplit.totalSize;
		return true;
	}
	return false;
}

qboolean NET_QueuePacket( netsrc_t sock )
{
	int ret;
	struct sockaddr from;
	int fromlen;
	int net_socket;
	int protocol;
	int err;
	unsigned char buf[6010];

	for ( protocol = 0; protocol < 1; protocol++ )
	{
		net_socket = ip_sockets[sock];
		if ( !net_socket )
			continue;

		fromlen = sizeof( from );
		ret = recvfrom( net_socket, buf, sizeof( buf ), 0, &from, (socklen_t *)&fromlen );
		if ( ret <= 0 )
			ret = NET_SteamFakeIPRecvFrom( sock, (char *)buf, sizeof( buf ), 0, ret, &from, (socklen_t *)&fromlen );
		if ( ret == -1 )
		{
			err = errno;
			if ( err == EWOULDBLOCK || err == ECONNRESET || err == ECONNREFUSED )
				continue;
			if ( err == EMSGSIZE )
				Con_DPrintf( "NET_QueuePacket:  Ignoring oversized network message\n" );
			else if ( cls.state == ca_dedicated )
				Con_Printf( "NET_QueuePacket: %s\n", NET_ErrorString( err ) );
			else
				Sys_Error( "NET_QueuePacket: %s", NET_ErrorString( err ) );
			continue;
		}
		SockadrToNetadr( &from, &in_from );
		if ( ret == sizeof( buf ) )
		{
			Con_Printf( "NET_QueuePacket:  Oversize packet from %s\n", NET_AdrToString( in_from ) );
			continue;
		}

		NET_TransferRawData( &in_message, buf, ret );
		if ( *(int *)in_message.data == -2 )
		{
			if ( ret < sizeof( SPLITPACKET ) )
			{
				Con_Printf( "Invalid split packet length %i\n", ret );
				return false;
			}
			return NET_GetLong( in_message.data, ret, &in_message.cursize );
		}
		return NET_LagPacket( true, sock, &in_from, &in_message );
	}

	return NET_LagPacket( false, sock, NULL, NULL );
}

typedef struct net_messages_s
{
	struct net_messages_s *next;
	qboolean preallocated;
	unsigned char *buffer;
	netadr_t from;
	int buffersize;
} net_messages_t;

net_messages_t *NET_AllocMsg( int size );

net_messages_t *messages[3] = { 0 };
net_messages_t *normalqueue = NULL;
void *hNetThread = NULL;
int32 dwNetThreadId;

int NET_Sleep_Timeout( void )
{
	fd_set fdset;
	int i, sock;
	struct timeval tv;
	int number;
	int fps = (int)sys_ticrate.value;
	static int32 lasttime;
	static int numFrames, staggerFrames;
	int32 curtime = (int32)Sys_FloatTime();

	if ( !lasttime )
		lasttime = curtime;
	else if ( curtime - lasttime > 1 )
	{
		lasttime = curtime;
		numFrames = fps;
		staggerFrames = fps / 100 + 1;
	}

	FD_ZERO( &fdset );
	sock = 0;
	for ( i = 0; i < 3; i++ )
	{
		if ( ip_sockets[i] )
		{
			FD_SET( ip_sockets[i], &fdset );
			if ( sock < ip_sockets[i] )
				sock = ip_sockets[i];
		}
	}
	tv.tv_sec = 0;
	tv.tv_usec = ( 1000 / fps ) * 1000;
	if ( tv.tv_usec <= 0 )
		tv.tv_usec = 1;

	if ( numFrames > 0 && numFrames % staggerFrames )
		number = select( sock + 1, &fdset, NULL, NULL, &tv );
	else
		number = select( 0, NULL, NULL, NULL, &tv );
	numFrames--;
	return number;
}

int NET_Sleep( void )
{
	fd_set fdset;
	int i, sock;
	struct timeval tv;
	int number;

	FD_ZERO( &fdset );
	sock = 0;
	for ( i = 0; i < 3; i++ )
	{
		if ( ip_sockets[i] )
		{
			FD_SET( ip_sockets[i], &fdset );
			if ( sock < ip_sockets[i] )
				sock = ip_sockets[i];
		}
	}
	tv.tv_sec = 0;
	tv.tv_usec = 20000;
	number = select( sock + 1, &fdset, NULL, NULL, net_sleepforever ? NULL : &tv );
	return number;
}

void NET_StartThread( void )
{
	if ( use_thread && !net_thread_initialized )
		net_thread_initialized = true;
}

void NET_StopThread( void )
{
	if ( use_thread && net_thread_initialized )
		net_thread_initialized = false;
}

void *net_malloc( size_t size )
{
	unsigned char *pbuffer = Mem_ZeroMalloc( size );
	return pbuffer;
}

net_messages_t *NET_AllocMsg( int size )
{
	net_messages_t *pmsg;

	if ( size > 1536 || !normalqueue )
	{
		pmsg = net_malloc( sizeof( net_messages_t ) );
		pmsg->buffer = net_malloc( size );
		pmsg->buffersize = size;
		pmsg->preallocated = false;
		return pmsg;
	}
	pmsg = normalqueue;
	normalqueue = pmsg->next;
	pmsg->buffersize = size;
	return pmsg;
}

void NET_FreeMsg( net_messages_t *pmsg )
{
	if ( pmsg->preallocated )
	{
		pmsg->next = normalqueue;
		normalqueue = pmsg;
	}
	else
	{
		Mem_Free( pmsg->buffer );
		Mem_Free( pmsg );
	}
}

qboolean NET_GetPacket( netsrc_t sock )
{
	net_messages_t *pmsg;
	qboolean bret = false;

	NET_AdjustLag();
	if ( NET_GetLoopPacket( sock, &in_from, &in_message ) )
		bret = NET_LagPacket( true, sock, &in_from, &in_message );
	else
	{
		if ( !use_thread )
			bret = NET_QueuePacket( sock );
		if ( !bret )
			bret = NET_LagPacket( false, sock, NULL, NULL );
	}

	if ( bret )
	{
		Q_memcpy( net_message.data, in_message.data, in_message.cursize );
		net_message.cursize = in_message.cursize;
		net_from = in_from;
		return bret;
	}

	NET_ThreadLock();
	pmsg = messages[sock];
	if ( pmsg )
	{
		messages[sock] = pmsg->next;
		net_message.cursize = pmsg->buffersize;
		Q_memcpy( net_message.data, pmsg->buffer, net_message.cursize );
		net_from = pmsg->from;
		msg_readcount = 0;
		NET_FreeMsg( pmsg );
		bret = true;
	}
	NET_ThreadUnlock();
	return bret;
}

void NET_AllocateQueues( void )
{
	int i;
	net_messages_t *p;
	for ( i = 0; i < 40; i++ )
	{
		p = Mem_ZeroMalloc( sizeof( net_messages_t ) );
		p->buffer = Mem_ZeroMalloc( 1536 );
		p->preallocated = true;
		p->next = normalqueue;
		normalqueue = p;
	}
	NET_StartThread();
}

void NET_FlushQueues( void )
{
	int i;
	net_messages_t *p, *n;

	NET_StopThread();
	for ( i = 0; i < 3; i++ )
	{
		for ( p = messages[i]; p; p = n )
		{
			n = p->next;
			Mem_Free( p->buffer );
			Mem_Free( p );
		}
		messages[i] = NULL;
	}
	for ( p = normalqueue; p; p = n )
	{
		n = p->next;
		Mem_Free( p->buffer );
		Mem_Free( p );
	}
	normalqueue = NULL;
}

int NET_SendToImpl( netsrc_t sock, int s, char *packet, int len, int flags, const struct sockaddr *to, int tolen )
{
	if ( NET_IsSteamFakeIP( sock, to ) )
		return NET_SteamFakeIPSendTo( sock, s, packet, len, flags, to, tolen );
	return sendto( s, packet, len, flags, to, tolen );
}

int NET_SendLong( netsrc_t sock, int s, const char *buf, int len, int flags, const struct sockaddr *to, int tolen )
{
	static int32 gSequenceNumber = 1;

	if ( sock == NS_SERVER && len > MAX_ROUTEABLE_PACKET )
	{
		char packet[MAX_ROUTEABLE_PACKET];
		int totalSent, ret, size, packetCount, packetNumber;
		SPLITPACKET *pPacket;

		gSequenceNumber = (int32)( (unsigned int)gSequenceNumber + 1 );
		if ( gSequenceNumber < 0 )
			gSequenceNumber = 1;

		pPacket = (SPLITPACKET *)packet;
		pPacket->netID = -2;
		pPacket->sequenceNumber = gSequenceNumber;
		totalSent = 0;
		packetNumber = 0;
		packetCount = ( len + SPLIT_SIZE - 1 ) / SPLIT_SIZE;

		while ( len > 0 )
		{
			size = len <= SPLIT_SIZE ? len : SPLIT_SIZE;
			pPacket->packetID = ( packetNumber << 4 ) + packetCount;
			memcpy( packet + sizeof( SPLITPACKET ), buf + packetNumber * SPLIT_SIZE, size );

			if ( net_showpackets.value == 4 )
			{
				netadr_t adr;
				SockadrToNetadr( (struct sockaddr *)to, &adr );
				Con_DPrintf( "Sending split %i of %i with %i bytes and seq %i to %s\n",
					packetNumber + 1, packetCount, size, gSequenceNumber, NET_AdrToString( adr ) );
			}

			ret = NET_SendToImpl( sock, s, packet, size + sizeof( SPLITPACKET ), flags, to, tolen );
			if ( ret < 0 )
				return ret;
			if ( ret >= size )
				totalSent += size;
			len -= size;
			packetNumber++;
		}
		return totalSent;
	}
	else
	{
		int nSend = 0;
		nSend = NET_SendToImpl( sock, s, (char *)buf, len, flags, to, tolen );
		return nSend;
	}
}

void NET_SendPacket( netsrc_t sock, int length, void *data, netadr_t to )
{
	int ret;
	struct sockaddr addr;
	int net_socket;

	if ( to.type == NA_LOOPBACK )
	{
		NET_SendLoopPacket( sock, length, data, to );
		return;
	}

	if ( to.type == NA_BROADCAST )
	{
		net_socket = ip_sockets[sock];
		if ( !net_socket )
			return;
	}
	else if ( to.type == NA_IP )
	{
		net_socket = ip_sockets[sock];
		if ( !net_socket )
			return;
	}
	else
		Sys_Error( "NET_SendPacket: bad address type" );

	NetadrToSockadr( &to, &addr );
	ret = NET_SendLong( sock, net_socket, data, length, 0, &addr, sizeof( addr ) );
	if ( ret == -1 )
	{
		int err;

		err = errno;

		if ( err == EWOULDBLOCK )
			return;
		if ( err == ECONNREFUSED )
			return;
		if ( err == ECONNRESET )
			return;

		if ( to.type == NA_BROADCAST && err == EADDRNOTAVAIL )
			return;

		if ( cls.state == ca_dedicated )
			Con_Printf( "NET_SendPacket ERROR: %s\n", NET_ErrorString( err ) );
		else if ( err == ENOBUFS || err == EADDRNOTAVAIL )
			Con_DPrintf( "NET_SendPacket Warning: %s : %s\n", NET_ErrorString( err ), NET_AdrToString( to ) );
		else
			Sys_Error( "NET_SendPacket ERROR: %s\n", NET_ErrorString( err ) );
	}
}

int NET_IPSocket( char *net_interface, int port, qboolean multicast )
{
	int newsocket;
	struct sockaddr_in address;
	qboolean _true = true;
	int i = 1;
	int err;

	newsocket = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	if ( newsocket == -1 )
	{
		err = errno;
		if ( err != EAFNOSUPPORT )
			Con_Printf( "WARNING: UDP_OpenSocket: port: %d socket: %s", port, NET_ErrorString( err ) );
		return 0;
	}
	if ( ioctl( newsocket, FIONBIO, &_true ) == -1 )
	{
		Con_Printf( "WARNING: UDP_OpenSocket: port: %d  ioctl FIONBIO: %s\n", port, NET_ErrorString( errno ) );
		return 0;
	}
	if ( setsockopt( newsocket, SOL_SOCKET, SO_BROADCAST, &i, sizeof( i ) ) == -1 )
	{
		Con_Printf( "WARNING: UDP_OpenSocket: port: %d  setsockopt SO_BROADCAST: %s\n", port, NET_ErrorString( errno ) );
		return 0;
	}
	if ( COM_CheckParm( "-reuse" ) || multicast )
	{
		if ( setsockopt( newsocket, SOL_SOCKET, SO_REUSEADDR, &_true, sizeof( _true ) ) == -1 )
		{
			Con_Printf( "WARNING: UDP_OpenSocket: port: %d  setsockopt SO_REUSEADDR: %s\n", port, NET_ErrorString( errno ) );
			return 0;
		}
	}
	if ( COM_CheckParm( "-tos" ) )
	{
		int tos = IPTOS_LOWDELAY;
		Con_Printf( "Enabling LOWDELAY TOS option\n" );
		if ( setsockopt( newsocket, IPPROTO_IP, IP_TOS, &tos, sizeof( tos ) ) < 0 )
		{
			err = errno;
			if ( err != ENOPROTOOPT )
			{
				Con_Printf( "WARNING: UDP_OpenSocket: port: %d  setsockopt IP_TOS: %s\n", port, NET_ErrorString( err ) );
				return 0;
			}
		}
	}

	if ( !net_interface || !net_interface[0] || !Q_stricmp( net_interface, "localhost" ) )
		address.sin_addr.s_addr = INADDR_ANY;
	else
		NET_StringToSockaddr( net_interface, (struct sockaddr *)&address );

	if ( port == -1 )
		address.sin_port = 0;
	else
		address.sin_port = htons( port );
	address.sin_family = AF_INET;
	if ( bind( newsocket, (struct sockaddr *)&address, sizeof( address ) ) == -1 )
	{
		Con_Printf( "WARNING: UDP_OpenSocket: port: %d  bind: %s\n", port, NET_ErrorString( errno ) );
		close( newsocket );
		return 0;
	}

	i = COM_CheckParm( "-loopback" ) != 0;
	if ( setsockopt( newsocket, IPPROTO_IP, IP_MULTICAST_LOOP, &i, sizeof( i ) ) == -1 )
		Con_DPrintf( "WARNING: UDP_OpenSocket: port %d setsockopt IP_MULTICAST_LOOP: %s\n", port, NET_ErrorString( errno ) );
	return newsocket;
}

void NET_OpenIP( void )
{
	cvar_t *ip = &ipname;
	int port;
	int dedicated = cls.state == ca_dedicated;
	int sv_port = 0, cl_port = 0, mc_port = 0;
	static qboolean bFirst = true;

	if ( !ip_sockets[NS_SERVER] )
	{
		port = (int)iphostport.value;
		if ( !port )
		{
			port = (int)hostport.value;
			if ( !port )
			{
				hostport.value = defport.value;
				port = (int)hostport.value;
			}
		}

		sv_port = port;
		ip_sockets[NS_SERVER] = NET_IPSocket( ip->string, port, false );
		if ( !ip_sockets[NS_SERVER] && dedicated )
			Sys_Error( "Couldn't allocate dedicated server IP port %d.", port );
	}

	if ( cls.state == ca_dedicated )
		return;

	if ( !ip_sockets[NS_CLIENT] )
	{
		port = (int)ip_clientport.value;
		if ( !port )
		{
			port = (int)clientport.value;
			if ( !port )
				port = -1;
		}
		cl_port = port;
		ip_sockets[NS_CLIENT] = NET_IPSocket( ip->string, port, false );
		if ( !ip_sockets[NS_CLIENT] )
			ip_sockets[NS_CLIENT] = NET_IPSocket( ip->string, -1, false );
	}

	if ( !ip_sockets[NS_MULTICAST] )
	{
		mc_port = (int)multicastport.value;
		ip_sockets[NS_MULTICAST] = NET_IPSocket( ip->string, mc_port, true );
		if ( !ip_sockets[NS_MULTICAST] && !dedicated )
			Con_Printf( "Warning! Couldn't allocate multicast IP port.\n" );
	}

	Net_CheckOpenFakeUDPPorts( true );
	Net_CheckOpenFakeUDPPorts( false );
	if ( bFirst )
	{
		bFirst = false;
		Con_Printf( "NET Ports:  server %i, client %i\n", sv_port, cl_port );
	}
}

extern uint32 g_nFakeIP;
extern uint16 g_arFakePorts[1];
void Steam_UpdateRichPresence( void );

void NET_GetLocalAddress( void )
{
	char buff[512];
	struct sockaddr_in address;
	int namelen;
	int net_error = 0;

	if ( noip )
	{
		Con_Printf( "TCP/IP Disabled.\n" );
		Q_memset( &net_local_adr, 0, sizeof( net_local_adr ) );
	}
	else if ( NET_ShouldUseSteamFakeIP() )
	{
		if ( !g_nFakeIP )
			Net_PollSteamFakeIPResult();

		if ( g_nFakeIP )
		{
			if ( net_local_adr.type != NA_IP || NET_NetAdr_GetIPHostByteOrder( &net_local_adr ) != g_nFakeIP ||
				 NET_NetAdr_GetPort( &net_local_adr ) != g_arFakePorts[0] )
			{
				net_local_adr.type = NA_IP;
				NET_NetAdr_SetIP( &net_local_adr, g_nFakeIP );
				NET_NetAdr_SetPort( &net_local_adr, g_arFakePorts[0] );

				Con_Printf( "Using FakeIP\n" );
				Con_Printf( "Server IP address %s\n", NET_AdrToString( net_local_adr ) );
				Cvar_Set( "net_address", va( "%s", NET_AdrToString( net_local_adr ) ) );
				Steam_UpdateRichPresence();
			}
		}
		else
		{
			Q_memset( &net_local_adr, 0, sizeof( net_local_adr ) );
			return;
		}
	}
	else
	{
		if ( Q_strcmp( ipname.string, "localhost" ) )
			Q_strncpy( buff, ipname.string, sizeof( buff ) - 1 );
		else
			gethostname( buff, sizeof( buff ) );
		buff[sizeof( buff ) - 1] = 0;
		Q_memset( &net_local_adr, 0, sizeof( net_local_adr ) );
		NET_StringToAdr( buff, &net_local_adr );

		namelen = sizeof( address );
		if ( getsockname( ip_sockets[NS_SERVER], (struct sockaddr *)&address, (socklen_t *)&namelen ) )
		{
			net_error = errno;
			noip = true;
			Con_Printf( "Could not get TCP/IP address, TCP/IP disabled\nReason:  %s\n", NET_ErrorString( net_error ) );
		}
		else
		{
			net_local_adr.port = address.sin_port;
			Con_Printf( "Server IP address %s\n", NET_AdrToString( net_local_adr ) );
			Cvar_Set( "net_address", va( "%s", NET_AdrToString( net_local_adr ) ) );
		}
	}
}

static int net_configured;

int NET_IsConfigured( void )
{
	return net_configured;
}

void NET_Config( qboolean multiplayer )
{
	int i;
	static qboolean old_config;
	static qboolean bFirst = true;
	if ( old_config == multiplayer )
		return;
	old_config = multiplayer;
	if ( !multiplayer )
	{
		for ( i = 0; i < 3; i++ )
		{
			if ( ip_sockets[i] )
			{
				close( ip_sockets[i] );
				ip_sockets[i] = 0;
			}
			NET_SteamFakeIPDestroySocket( i );
		}
	}
	else
	{
		if ( !noip )
			NET_OpenIP();
		if ( bFirst && !NET_ShouldUseSteamFakeIP() )
		{
			bFirst = false;
			NET_GetLocalAddress();
		}
	}
	net_configured = multiplayer != false;
}

static void MaxPlayers_f( void )
{
	int n;
	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "\"maxplayers\" is \"%u\"\n", svs.maxclients );
		return;
	}
	if ( sv.active )
	{
		Con_Printf( "maxplayers cannot be changed while a server is running.\n" );
		return;
	}
	n = Q_atoi( Cmd_Argv( 1 ) );
	if ( n < 1 )
		n = 1;
	if ( n > svs.maxclientslimit )
	{
		n = svs.maxclientslimit;
		Con_Printf( "\"maxplayers\" set to \"%u\"\n", n );
	}

	svs.maxclients = n;
	if ( n == 1 )
		Cvar_Set( "deathmatch", "0" );
	else
		Cvar_Set( "deathmatch", "1" );
}

void NET_Init( void )
{
	int i;
#ifdef HW_ENGINE
	NET_InitColors();
#endif
	Cmd_AddCommand( "maxplayers", MaxPlayers_f );
	Cvar_RegisterVariable( &net_address );
	Cvar_RegisterVariable( &ipname );
	Cvar_RegisterVariable( &iphostport );
	Cvar_RegisterVariable( &hostport );
	Cvar_RegisterVariable( &defport );
	Cvar_RegisterVariable( &ip_clientport );
	Cvar_RegisterVariable( &clientport );
	Cvar_RegisterVariable( &clockwindow );
	Cvar_RegisterVariable( &multicastport );
	Cvar_RegisterVariable( &fakelag );
	Cvar_RegisterVariable( &fakeloss );
	Cvar_RegisterVariable( &net_graph );
	Cvar_RegisterVariable( &net_graphwidth );
	Cvar_RegisterVariable( &net_scale );
	Cvar_RegisterVariable( &net_graphpos );

	if ( COM_CheckParm( "-netsleep" ) )
		net_sleepforever = 0;
	if ( COM_CheckParm( "-noip" ) )
		noip = true;
	i = COM_CheckParm( "-port" );
	if ( i )
		Cvar_SetValue( "hostport", atof( com_argv[i + 1] ) );
	i = COM_CheckParm( "-clockwindow" );
	if ( i )
		Cvar_SetValue( "clockwindow", atof( com_argv[i + 1] ) );

	net_message.maxsize = sizeof( net_message_buffer );
	net_message.data = net_message_buffer;
	net_message.flags = 0;
	net_message.buffername = "net_message";

	in_message.maxsize = sizeof( in_message_buf );
	in_message.data = in_message_buf;
	in_message.flags = 0;
	in_message.buffername = "in_message";

	i = 0;
	do
	{
		g_pLagData[i].pNext = g_pLagData[i].pPrev = &g_pLagData[i];
		i++;
	} while ( i < 3 );
	NET_AllocateQueues();
	Con_DPrintf( "Base networking initialized.\n" );
}

void NET_ClearLagData( qboolean bClient, qboolean bServer )
{
	if ( bClient )
	{
		NET_ClearLaggedList( &g_pLagData[NS_CLIENT] );
		NET_ClearLaggedList( &g_pLagData[NS_MULTICAST] );
	}
	if ( bServer )
		NET_ClearLaggedList( &g_pLagData[NS_SERVER] );
}

void NET_Shutdown( void )
{
	NET_ClearLaggedList( &g_pLagData[NS_CLIENT] );
	NET_ClearLaggedList( &g_pLagData[NS_SERVER] );
	NET_Config( false );
	NET_FlushQueues();
}

qboolean NET_JoinGroup( netsrc_t sock, netadr_t addr )
{
	int net_socket;
	int err;
	struct ip_mreq mreq;

	net_socket = ip_sockets[sock];
	mreq.imr_multiaddr.s_addr = *(unsigned int *)addr.ip;
	mreq.imr_interface.s_addr = INADDR_ANY;
	if ( setsockopt( net_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof( mreq ) ) == -1 )
	{
		err = errno;
		if ( err != EAFNOSUPPORT )
			Con_Printf( "WARNING: NET_JoinGroup: IP_ADD_MEMBERSHIP: %s", NET_ErrorString( err ) );
		return false;
	}
	return true;
}

qboolean NET_LeaveGroup( netsrc_t sock, netadr_t addr )
{
	int net_socket;
	int err;
	struct ip_mreq mreq;

	net_socket = ip_sockets[sock];
	mreq.imr_multiaddr.s_addr = *(unsigned int *)addr.ip;
	mreq.imr_interface.s_addr = INADDR_ANY;
	if ( setsockopt( net_socket, IPPROTO_IP, IP_DROP_MEMBERSHIP, &mreq, sizeof( mreq ) ) == -1 )
	{
		err = errno;
		if ( err != EAFNOSUPPORT )
			return false;
	}
	return true;
}

#ifdef HW_ENGINE

#define NET_TIMINGS 1024
#define NET_TIMINGSMASK (NET_TIMINGS - 1)
#define LERP_HEIGHT 24

typedef struct
{
	unsigned short client, players, entities, tentities;
	unsigned short sound, event, usr, msgbytes, voicebytes;
} netbandwidthgraph_t;

void NET_FillRect( vrect_t *rect, unsigned char *color, unsigned char alpha )
{
	Draw_FillRGBA( rect->x, rect->y, rect->width, rect->height,
		color[0], color[1], color[2], alpha );
}

void NET_DrawString( int x, int y, int font, float r, float g, float b, char *fmt, ... )
{
	va_list argptr;
	static char string[1024];

	va_start( argptr, fmt );
	vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );

	Draw_SetTextColor( r, g, b );
	Draw_String( x, y, string );
}

typedef struct
{
	int latency;
	int choked;
} packet_latency_t;

typedef struct
{
	byte color[3];
	byte alpha;
} netcolor_t;

static netcolor_t netcolors[] =
{
	{ { 255, 0, 0 }, 255 },
	{ { 0, 0, 255 }, 255 },
	{ { 240, 127, 63 }, 255 },
	{ { 255, 255, 0 }, 255 },
	{ { 63, 255, 63 }, 150 }
};

void NET_GetColorValues( int color, byte *cv, byte *alpha )
{
	int i;
	netcolor_t *pc = &netcolors[color];
	for ( i = 0; i < 3; ++i )
		cv[i] = pc->color[i];
	*alpha = pc->alpha;
}

void NET_ColorForHeight( packet_latency_t *packet, byte *color, int *ping, byte *alpha )
{
	int h = packet->latency;
	*ping = 0;
	switch ( h )
	{
	case 9999:
		NET_GetColorValues( 0, color, alpha );
		break;
	case 9998:
		NET_GetColorValues( 1, color, alpha );
		break;
	case 9997:
		NET_GetColorValues( 2, color, alpha );
		break;
	default:
		*ping = 1;
		NET_GetColorValues( packet->choked ? 3 : 4, color, alpha );
		break;
	}
}

typedef struct
{
	float cmd_lerp;
	int size;
	qboolean sent;
} cmdinfo_t;

static byte colors[LERP_HEIGHT][3];

// Present as a constant in the original debug data.
static byte sendcolor[3] = { 0, 192, 255 };
static byte holdcolor[3] = { 255, 0, 0 };
static byte extrap_base_color[3] = { 255, 255, 255 };

void NET_InitColors( void )
{
	int i, j;
	byte mincolor[2][3] = { { 63, 0, 100 }, { 255, 127, 0 } };
	byte maxcolor[2][3] = { { 0, 63, 255 }, { 250, 0, 0 } };
	float dc[2][3];
	int hfrac = LERP_HEIGHT / 3;
	float f;

	for ( i = 0; i < 3; ++i )
	{
		dc[0][i] = maxcolor[0][i] - mincolor[0][i];
		dc[1][i] = maxcolor[1][i] - mincolor[1][i];
	}

	for ( i = 0; i < LERP_HEIGHT; ++i )
	{
		if ( i < hfrac )
		{
			f = (float)i / hfrac;
			for ( j = 0; j < 3; ++j )
				colors[i][j] = mincolor[0][j] + f * dc[0][j];
		}
		else
		{
			f = (float)( i - hfrac ) / ( LERP_HEIGHT - hfrac );
			for ( j = 0; j < 3; ++j )
				colors[i][j] = mincolor[1][j] + f * dc[1][j];
		}
	}
}

qboolean NET_AtEdge( int x, int width )
{
	if ( x < 4 )
		return true;

	if ( x >= width - 4 )
		return true;

	return false;
}

void NET_DrawTimes( vrect_t vrect, cmdinfo_t *cmdinfo, int x, int w )
{
	int i, j;
	int extrap_point = LERP_HEIGHT / 3;
	int a, h;
	vrect_t rcFill;
	int ptx, pty;

	ptx = max( x + w - 26, 1 );
	pty = max( vrect.y + vrect.height - LERP_HEIGHT - 3, 1 );
	NET_DrawString( ptx, pty, 1, 0.9f, 0.9f, 0.7f, "%i/s", (int)cl_cmdrate.value );

	for ( a = 0; a < w; a++ )
	{
		i = ( cls.netchan.outgoing_sequence - a ) & NET_TIMINGSMASK;
		h = min( cmdinfo[i].cmd_lerp / 3.0 * LERP_HEIGHT, LERP_HEIGHT );

		rcFill.x = x + w - 1 - a;
		rcFill.width = rcFill.height = 1;
		if ( h >= extrap_point )
		{
			int start;

			h -= extrap_point;
			start = h - 1;

			for ( j = start; j < h; j++ )
			{
				rcFill.y = vrect.y + vrect.height - 4 - extrap_point - j;
				NET_FillRect( &rcFill, colors[j + extrap_point], 255 );
			}
		}
		else
		{
			int start = 0;
			int oldh = h;

			rcFill.y = vrect.y + vrect.height - 4;
			h = 1;
			for ( j = start; j < h; j++ )
			{
				rcFill.y -= oldh + j;
				NET_FillRect( &rcFill, colors[oldh + j], 255 );
			}
		}

		rcFill.y = vrect.y + vrect.height - 4 - extrap_point;
		if ( NET_AtEdge( a, w ) )
		{
			NET_FillRect( &rcFill, extrap_base_color, 255 );
		}

		rcFill.y = vrect.y + vrect.height - 3;
		if ( !cmdinfo[i].sent )
		{
			NET_FillRect( &rcFill, holdcolor, 200 );
		}
	}
}

void NET_GetFrameData( packet_latency_t *packet_latency, netbandwidthgraph_t *graph, int *choke_count, int *loss_count, int *biggest_message, float *latency, int *latency_count )
{
	int i, frm;
	frame_t *frame;
	float frame_latency;

	*choke_count = 0;
	*loss_count = 0;
	*biggest_message = 0;
	*latency = 0;
	*latency_count = 0;
	for ( i = cls.netchan.incoming_sequence - CL_UPDATE_BACKUP + 1; i <= cls.netchan.incoming_sequence; ++i )
	{
		frm = i & NET_TIMINGSMASK;
		frame = &cl.frames[i & CL_UPDATE_MASK];
		packet_latency[frm].choked = frame->choked;
		if ( frame->choked )
			++*choke_count;
		if ( frame->invalid )
			packet_latency[frm].latency = 9998;
		else if ( frame->receivedtime == -1 )
		{
			packet_latency[frm].latency = 9999;
			++*loss_count;
		}
		else if ( frame->receivedtime == -3 )
			packet_latency[frm].latency = 9997;
		else
		{
			frame_latency = frame->latency > 1.0 ? 1.0 : frame->latency;
			packet_latency[frm].latency = (int)( ( frame_latency + 0.1 ) / 1.1 * ( scr_graphheight.value - LERP_HEIGHT - 2 ) );
			if ( i >= cls.netchan.incoming_sequence - 7 )
			{
				*latency += 1000.0 * frame->latency;
				++*latency_count;
			}
		}

		graph[frm].client = frame->clientbytes;
		graph[frm].players = frame->playerinfobytes;
		graph[frm].entities = frame->packetentitybytes;
		graph[frm].tentities = frame->tentitybytes;
		graph[frm].sound = frame->soundbytes;
		graph[frm].event = frame->eventbytes;
		graph[frm].usr = frame->usrbytes;
		graph[frm].msgbytes = frame->msgbytes;
		graph[frm].voicebytes = frame->voicebytes;
		if ( frame->msgbytes > *biggest_message )
			*biggest_message = frame->msgbytes;
	}
	if ( *biggest_message > 1000 )
		*biggest_message = 1000;
}

void NET_GetCommandInfo( cmdinfo_t *cmdinfo )
{
	int i;
	cmd_t *cmd;

	for ( i = cls.netchan.outgoing_sequence - CL_UPDATE_BACKUP + 1; i <= cls.netchan.outgoing_sequence; ++i )
	{
		cmd = &cl.commands[i & CL_UPDATE_MASK];
		cmdinfo[i & NET_TIMINGSMASK].cmd_lerp = cmd->frame_lerp;
		cmdinfo[i & NET_TIMINGSMASK].sent = !cmd->heldback;
		cmdinfo[i & NET_TIMINGSMASK].size = cmd->sendsize;
	}
}


void NET_DrawTextFields( int graphvalue, int x, int y, netbandwidthgraph_t *graph, cmdinfo_t *cmdinfo, int count, float avg, float *framerate, int packet_loss, int packet_choke )
{
	static int lastout;
	char sz[256];
	int out;

	if ( count > 0 )
	{
		avg = avg / count - host_frametime * 0.5;
		if ( cl_updaterate.value > 0 )
			avg -= (int)( 1000.0f / cl_updaterate.value );
		if ( avg < 0 )
			avg = 0;
	}
	else
		avg = 0;

	*framerate = 0.5 * *framerate + 0.5 * host_frametime;
	if ( *framerate > 0 )
	{
		y -= scr_graphheight.value;
		snprintf( sz, sizeof( sz ), "%.1f fps", 1.0 / *framerate );
		NET_DrawString( x, y, 1, 0.9f, 0.9f, 0.7f, sz );
		if ( avg > 1 )
		{
			snprintf( sz, sizeof( sz ), "%i ms ", (int)avg );
			NET_DrawString( x + 75, y, 1, 0.9f, 0.9f, 0.7f, sz );
		}

		y += 15;
		out = cmdinfo[( cls.netchan.outgoing_sequence - 1 ) & NET_TIMINGSMASK].size;
		if ( !out )
			out = lastout;
		else
			lastout = out;

		snprintf( sz, sizeof( sz ), "in :  %i %.2f k/s",
			graph[cls.netchan.incoming_sequence & NET_TIMINGSMASK].msgbytes, cls.netchan.flow[1].avgkbytespersec );
		NET_DrawString( x, y, 1, 0.9f, 0.9f, 0.7f, sz );
		y += 15;
		snprintf( sz, sizeof( sz ), "out:  %i %.2f k/s", out, cls.netchan.flow[0].avgkbytespersec );
		NET_DrawString( x, y, 1, 0.9f, 0.9f, 0.7f, sz );
		if ( graphvalue > 2 )
		{
			y += 15;
			snprintf( sz, sizeof( sz ), "loss: %i choke:  %i", (int)( packet_loss + 0.49 ), (int)( packet_choke + 0.49 ) );
			NET_DrawString( x, y, 1, 0.9f, 0.9f, 0.7f, sz );
		}
	}
}

int NET_GraphValue( void )
{
	int graphtype;
	kbutton_t *pgraphkey;

	graphtype = (int)net_graph.value;
	pgraphkey = ClientDLL_FindKey( "in_graph" );

	if ( !graphtype && ( !pgraphkey || !( pgraphkey->state & 1 ) ) )
		return 0;

	if ( !graphtype )
		graphtype = 2;

	return graphtype;
}

void NET_GraphGetXY( vrect_t *rect, int width, int *x, int *y )
{
	*x = rect->x + 5;
	switch ( (int)net_graphpos.value )
	{
	case 0:
		break;
	case 1:
		*x = rect->x + rect->width - 5 - width;
		break;
	case 2:
		*x = rect->x + ( rect->width - 10 - width ) / 2;
		break;
	}
	*y = rect->y + rect->height - LERP_HEIGHT - 5;
}

void NET_DrawHatches( int x, int y, int maxmsgbytes )
{
	int starty = y;
	int ystep = (int)( 10.0 / net_scale.value );
	vrect_t rcHatch;
	byte colorminor[3] = { 63, 63, 0 };
	byte color[3] = { 0, 200, 0 };

	ystep = max( 1, ystep );
	rcHatch.x = x;
	rcHatch.width = 3;
	rcHatch.height = 1;
	for ( ; y > 0 && ( starty - y ) * net_scale.value < maxmsgbytes + 50; y -= ystep )
	{
		rcHatch.y = y;
		if ( (int)( ( starty - y ) * net_scale.value ) % 50 == 0 )
			NET_FillRect( &rcHatch, color, 255 );
		else if ( ystep > 5 )
			NET_FillRect( &rcHatch, colorminor, 200 );
	}
}

void NET_DrawUpdateRate( int x, int y )
{
	NET_DrawString( x, y, 1, 0.9f, 0.9f, 0.7f, "%i/s", (int)cl_updaterate.value );
}

int NET_DrawDataSegment( vrect_t *rcFill, int bytes, byte r, byte g, byte b, byte alpha )
{
	int h = (int)( bytes / net_scale.value );
	byte color[3] = { r, g, b };
	rcFill->height = 1;
	rcFill->y -= h;
	if ( rcFill->y <= 1 )
		return 0;
	NET_FillRect( rcFill, color, alpha );
	return 1;
}


static packet_latency_t packet_latency[NET_TIMINGS];
static cmdinfo_t cmdinfo[NET_TIMINGS];
static netbandwidthgraph_t graph[NET_TIMINGS];

static float framerate;
static float packet_loss;
static float packet_choke;

void SCR_NetGraph( void )
{
	int graphtype;
	int a, x, y, w, h, i;
	byte color[3], alpha;
	vrect_t rcFill, vrect;
	int lastvalidh = 0;
	int ping;
	int maxmsgbytes = 0;
	float loss = 0;
	float choke = 0;
	int loss_count = 0, choke_count = 0;
	float avg_ping = 0;
	int ping_count = 0;

	graphtype = NET_GraphValue();
	if ( !graphtype )
		return;
	if ( net_scale.value <= 0 )
		net_scale.value = 1;

	vrect.x = 0;
	vrect.y = 0;
	vrect.width = vid.width;
	vrect.height = vid.height;
	w = min( (int)net_graphwidth.value, NET_TIMINGS );
	if ( vrect.width < w + 10 )
		w = vrect.width - 10;

	NET_GetFrameData( packet_latency, graph, &choke_count, &loss_count, &maxmsgbytes, &avg_ping, &ping_count );
	loss = (float)loss_count * 100.0 / (float)CL_UPDATE_BACKUP;
	packet_loss = 0.5 * packet_loss + 0.5 * loss;
	choke = (float)choke_count * 100.0 / (float)CL_UPDATE_BACKUP;
	packet_choke = 0.5 * packet_choke + 0.5 * choke;
	NET_GetCommandInfo( cmdinfo );
	NET_GraphGetXY( &vrect, w, &x, &y );

	if ( graphtype <= 2 )
	{
		for ( a = 0; a < w; a++ )
		{
			i = ( cls.netchan.incoming_sequence - a ) & NET_TIMINGSMASK;
			h = packet_latency[i].latency;
			NET_ColorForHeight( &packet_latency[i], color, &ping, &alpha );
			if ( ping )
				lastvalidh = h;
			else
				h = lastvalidh;
			if ( h > scr_graphheight.value - LERP_HEIGHT - 2 )
				h = scr_graphheight.value - LERP_HEIGHT - 2;
			rcFill.x = x + w - a - 1;
			rcFill.y = y - h;
			rcFill.width = 1;
			if ( ping )
			{
				rcFill.height = 1;
				NET_FillRect( &rcFill, color, alpha );
			}
			else
			{
				rcFill.height = h;
				if ( h <= 3 )
					NET_FillRect( &rcFill, color, alpha );
				else
				{
					rcFill.height = 2;
					NET_FillRect( &rcFill, color, alpha );
					rcFill.y += h - 2;
					NET_FillRect( &rcFill, color, alpha );
				}
			}

			rcFill.y = y;
			rcFill.height = 1;
			color[0] = 0;
			color[1] = 255;
			color[2] = 0;
			if ( NET_AtEdge( a, w ) )
				NET_FillRect( &rcFill, color, 160 );

			if ( graphtype < 2 )
				continue;
			rcFill.y = y - scr_graphheight.value - 1;
			rcFill.height = 1;
			color[0] = 255;
			color[1] = 255;
			color[2] = 255;
			if ( NET_AtEdge( a, w ) )
				NET_FillRect( &rcFill, color, 255 );
			rcFill.y--;
			if ( packet_latency[i].latency >= 9996 )
				continue;

			if ( !NET_DrawDataSegment( &rcFill, graph[i].client, 255, 0, 0, 128 ) )
				continue;
			if ( !NET_DrawDataSegment( &rcFill, graph[i].players, 255, 255, 0, 128 ) )
				continue;
			if ( !NET_DrawDataSegment( &rcFill, graph[i].entities, 255, 0, 255, 128 ) )
				continue;
			if ( !NET_DrawDataSegment( &rcFill, graph[i].tentities, 0, 0, 255, 128 ) )
				continue;
			if ( !NET_DrawDataSegment( &rcFill, graph[i].sound, 0, 255, 0, 128 ) )
				continue;
			if ( !NET_DrawDataSegment( &rcFill, graph[i].event, 0, 255, 255, 128 ) )
				continue;
			if ( !NET_DrawDataSegment( &rcFill, graph[i].usr, 200, 200, 200, 128 ) )
				continue;
			if ( !NET_DrawDataSegment( &rcFill, graph[i].voicebytes, 255, 255, 255, 255 ) )
				continue;

			h = (int)( graph[i].msgbytes / net_scale.value );
			color[0] = color[1] = color[2] = 240;
			rcFill.height = 1;
			rcFill.y = y - scr_graphheight.value - 1 - h;
			if ( rcFill.y > 1 )
				NET_FillRect( &rcFill, color, 128 );
		}
		if ( graphtype >= 2 )
			NET_DrawHatches( x, y - scr_graphheight.value - 1, maxmsgbytes );
		NET_DrawUpdateRate( max( 1, rcFill.x + w - 25 ), max( 1, y - scr_graphheight.value ) );
		NET_DrawTimes( vrect, cmdinfo, x, w );
	}
	NET_DrawTextFields( graphtype, x, y, graph, cmdinfo, ping_count, avg_ping, &framerate, packet_loss, packet_choke );
}


static double rolling_fps;

void SCR_DrawFPS( void )
{
	if ( !cl_showfps.value || host_frametime <= 0 )
		return;
	rolling_fps = 0.6 * rolling_fps + 0.4 * host_frametime;
	NET_DrawString( 2, 2, 0, 1, 1, 1, "%d fps", (int)floor( 1.0 / rolling_fps ) );
}


#endif // HW_ENGINE
