#include "quakedef.h"
#include "info.h"
struct net_response_s;
#include "net_api.h"
#include "net_api_proto.h"

#define NET_RESPONSE_SIZE 2048

extern cvar_t rate;

typedef struct net_api_query_s
{
	struct net_api_query_s *next;
	int context;
	int type;
	int flags;
	double requesttime;
	double timeout;
	netadr_t request;
	net_api_response_func_t callback;
} net_api_query_t;

static net_api_query_t *g_queries;

void Net_APIClearQueries( void )
{
	net_api_query_t *p, *n;
	for ( p = g_queries; p; p = n )
	{
		n = p->next;
		Mem_Free( p );
	}
	g_queries = NULL;
}

static net_adrlist_t *g_addresses;

void Net_KillServerList( void )
{
	net_adrlist_t *p, *n;
	for ( p = g_addresses; p; p = n )
	{
		n = p->next;
		Mem_Free( p );
	}
	g_addresses = NULL;
}

void Net_APIInit( void )
{
	g_queries = NULL;
	g_addresses = NULL;
}

void Net_APIShutDown( void )
{
	Net_APIClearQueries();
	Net_KillServerList();
}

net_api_query_t *Net_APIFind( int type, netadr_t *remote )
{
	net_api_query_t *p;
	for ( p = g_queries; p; p = p->next )
	{
		if ( p->type != type )
			continue;
		if ( p->request.type == NA_BROADCAST )
		{
			if ( remote->type == NA_IP || remote->type == NA_BROADCAST )
				return p;
		}
		if ( NET_CompareAdr( *remote, p->request ) )
			return p;
	}
	return NULL;
}

net_api_query_t *Net_APIFindContext( int context )
{
	net_api_query_t *p;
	for ( p = g_queries; p; p = p->next )
	{
		if ( p->context == context )
			return p;
	}
	return NULL;
}

void Net_APIFailed( net_api_query_t *p )
{
	net_response_t r;
	if ( p->callback )
	{
		r.context = p->context;
		r.type = p->type;
		r.error = NET_ERROR_TIMEOUT;
		r.remote_address = p->request;
		r.response = NULL;
		r.ping = realtime - p->requesttime;
		p->callback( &r );
	}
}

void Net_APIKill( net_api_query_t *kill )
{
	net_api_query_t *p, *n, *newlist;
	if ( !kill )
		return;
	newlist = NULL;
	for ( p = g_queries; p; p = n )
	{
		n = p->next;
		if ( p == kill )
		{
			Mem_Free( p );
			continue;
		}
		p->next = newlist;
		newlist = p;
	}
	g_queries = newlist;
}

void Net_APICheckTimeouts( void )
{
	net_api_query_t *p, *n, *newlist;
	newlist = NULL;
	for ( p = g_queries; p; p = n )
	{
		n = p->next;
		if ( realtime > p->requesttime + p->timeout )
		{
			Net_APIFailed( p );
			Mem_Free( p );
			continue;
		}
		p->next = newlist;
		newlist = p;
	}
	g_queries = newlist;
}

void Net_GetBatchServerList( sizebuf_t *msg, int batch )
{
	MSG_WriteByte( msg, 'e' );
	MSG_WriteLong( msg, batch );
}

void Net_SendRequest( int context, int request, int flags, double timeout, struct netadr_s *remote_address, net_api_response_func_t response )
{
	unsigned char data[1024];
	sizebuf_t msg;
	net_api_query_t *q;

	Q_memset( &msg, 0, sizeof( msg ) );
	msg.buffername = "Net_SendRequest";
	msg.data = data;
	msg.cursize = 0;
	msg.maxsize = sizeof( data );

	q = Mem_ZeroMalloc( sizeof( *q ) );
	q->context = context;
	q->type = request;
	q->flags = flags;
	q->requesttime = realtime;
	q->timeout = timeout;
	q->request = *remote_address;
	q->callback = response;
	q->next = g_queries;
	g_queries = q;

	switch ( request )
	{
	case NETAPI_REQUEST_SERVERLIST:
		Net_KillServerList();
		Net_GetBatchServerList( &msg, 0 );
		break;
	case NETAPI_REQUEST_PING:
		MSG_WriteLong( &msg, -1 );
		MSG_WriteString( &msg, "ping\n" );
		break;
	case NETAPI_REQUEST_RULES:
		MSG_WriteLong( &msg, -1 );
		MSG_WriteString( &msg, "rules\n" );
		break;
	case NETAPI_REQUEST_PLAYERS:
		MSG_WriteLong( &msg, -1 );
		MSG_WriteString( &msg, "players\n" );
		break;
	case NETAPI_REQUEST_DETAILS:
		MSG_WriteLong( &msg, -1 );
		MSG_WriteString( &msg, "details\n" );
		break;
	default:
		Con_Printf( "Unknown request type:  %i\n", request );
		break;
	}
	if ( msg.cursize > 0 )
		NET_SendPacket( NS_CLIENT, msg.cursize, msg.data, q->request );
}

void NET_ParsePlayersResponse( char *returninfo )
{
	int i, n;
	char *s;
	int index, frags;
	float time;
	char sz[256];

	returninfo[0] = 0;
	MSG_BeginReading();
	MSG_ReadLong();
	MSG_ReadByte();

	n = MSG_ReadByte();
	Info_SetValueForKey( returninfo, "players", va( "%i", n ), NET_RESPONSE_SIZE );
	for ( i = 0; i < n; i++ )
	{
		index = MSG_ReadByte();
		s = MSG_ReadString();
		if ( !s )
			break;
		snprintf( sz, sizeof( sz ), "%s", s );
		Info_SetValueForKey( returninfo, va( "p%iname", index ), sz, NET_RESPONSE_SIZE );

		frags = MSG_ReadLong();
		snprintf( sz, sizeof( sz ), "%i", frags );
		Info_SetValueForKey( returninfo, va( "p%ifrags", index ), sz, NET_RESPONSE_SIZE );

		time = MSG_ReadFloat();
		snprintf( sz, sizeof( sz ), "%.2f", time );
		Info_SetValueForKey( returninfo, va( "p%itime", index ), sz, NET_RESPONSE_SIZE );
	}
}

void NET_ParseRulesResponse( char *returninfo )
{
	int n, i;
	char *key, *val;
	char szkey[64], szval[1024];

	returninfo[0] = 0;
	MSG_BeginReading();
	MSG_ReadLong();
	MSG_ReadByte();

	n = MSG_ReadShort();
	Info_SetValueForKey( returninfo, "rules", va( "%i", n ), NET_RESPONSE_SIZE );
	for ( i = 0; i < n; ++i )
	{
		key = MSG_ReadString();
		if ( !key || !*key )
			break;
		Q_strncpy( szkey, key, sizeof( szkey ) - 1 );
		szkey[sizeof( szkey ) - 1] = 0;

		val = MSG_ReadString();
		if ( !val )
			break;
		Q_strncpy( szval, val, sizeof( szval ) - 1 );
		szval[sizeof( szval ) - 1] = 0;
		Info_SetValueForKey( returninfo, szkey, szval, NET_RESPONSE_SIZE );
	}
}

void NET_ParseServerInfoResponse( char *returninfo )
{
	char *s;
	int n;
	char c;

	returninfo[0] = 0;
	MSG_BeginReading();
	MSG_ReadLong();
	MSG_ReadByte();
	MSG_ReadString();

	s = MSG_ReadString();
	Info_SetValueForKey( returninfo, "hostname", s, NET_RESPONSE_SIZE );

	s = MSG_ReadString();
	Info_SetValueForKey( returninfo, "map", s, NET_RESPONSE_SIZE );

	s = MSG_ReadString();
	Info_SetValueForKey( returninfo, "gamedir", s, NET_RESPONSE_SIZE );

	s = MSG_ReadString();
	Info_SetValueForKey( returninfo, "gamedesc", s, NET_RESPONSE_SIZE );

	n = MSG_ReadLong();
	Info_SetValueForKey( returninfo, "current", va( "%i", n ), NET_RESPONSE_SIZE );

	n = MSG_ReadLong();
	Info_SetValueForKey( returninfo, "max", va( "%i", n ), NET_RESPONSE_SIZE );

	n = MSG_ReadByte();
	Info_SetValueForKey( returninfo, "protocol", va( "%i", n ), NET_RESPONSE_SIZE );

	c = MSG_ReadByte();
	Info_SetValueForKey( returninfo, "type", va( "%c", c ), NET_RESPONSE_SIZE );

	c = MSG_ReadByte();
	Info_SetValueForKey( returninfo, "os", va( "%c", c ), NET_RESPONSE_SIZE );

	n = MSG_ReadByte();
	Info_SetValueForKey( returninfo, "pw", n ? "Y" : "N", NET_RESPONSE_SIZE );

	n = MSG_ReadByte();
	Info_SetValueForKey( returninfo, "secure", n ? "1" : "0", NET_RESPONSE_SIZE );

	n = MSG_ReadByte();
	Info_SetValueForKey( returninfo, "mod", n ? "Y" : "N", NET_RESPONSE_SIZE );

	if ( n )
	{
		s = MSG_ReadString();
		Info_SetValueForKey( returninfo, "mod_url", s, NET_RESPONSE_SIZE );

		s = MSG_ReadString();
		Info_SetValueForKey( returninfo, "mod_dl", s, NET_RESPONSE_SIZE );
		MSG_ReadString();

		n = MSG_ReadLong();
		Info_SetValueForKey( returninfo, "mod_ver", va( "%i", n ), NET_RESPONSE_SIZE );

		n = MSG_ReadLong();
		Info_SetValueForKey( returninfo, "mod_size", va( "%i", n ), NET_RESPONSE_SIZE );

		n = MSG_ReadByte();
		Info_SetValueForKey( returninfo, "svonly", n ? "Y" : "N", NET_RESPONSE_SIZE );

		n = MSG_ReadByte();
		Info_SetValueForKey( returninfo, "cldll", n ? "Y" : "N", NET_RESPONSE_SIZE );
	}
}

int NET_ParseServerList( void )
{
	net_adrlist_t *p;
	netadr_t adr;
	char szadr[128] = "";
	unsigned char ip[4];
	unsigned short port;
	int nNumAddresses, unique;

	MSG_BeginReading();
	MSG_ReadLong();
	MSG_ReadByte();
	MSG_ReadByte();
	unique = MSG_ReadLong();

	nNumAddresses = (net_message.cursize - msg_readcount) / 6;
	while ( nNumAddresses-- > 0 )
	{
		Q_memset( szadr, 0, sizeof( szadr ) );
		ip[0] = MSG_ReadByte();
		ip[1] = MSG_ReadByte();
		ip[2] = MSG_ReadByte();
		ip[3] = MSG_ReadByte();
		port = BigShort( MSG_ReadShort() );

		snprintf( szadr, sizeof( szadr ), "%i.%i.%i.%i:%i", ip[0], ip[1], ip[2], ip[3], port );
		if ( !NET_StringToAdr( szadr, &adr ) )
			continue;

		p = Mem_ZeroMalloc( sizeof( *p ) );
		p->remote_address = adr;
		p->next = g_addresses;
		g_addresses = p;
	}

	if ( unique )
	{
		unsigned char data[1024];
		sizebuf_t msg;

		Q_memset( &msg, 0, sizeof( msg ) );
		msg.buffername = "NET_ParseServerList";
		msg.data = data;
		msg.cursize = 0;
		msg.maxsize = sizeof( data );

		Net_GetBatchServerList( &msg, unique );
		if ( msg.cursize )
			NET_SendPacket( NS_CLIENT, msg.cursize, msg.data, net_from );
		return 0;
	}
	return 1;
}

int Net_APIProcess( void )
{
	int iret = 0;
	char c;
	net_api_query_t *p;
	net_response_t r;
	char returninfo[NET_RESPONSE_SIZE];

	returninfo[0] = 0;
	MSG_BeginReading();
	MSG_ReadLong();
	c = MSG_ReadByte();

	switch ( c )
	{
	case 'f':
		if ( NET_ParseServerList() )
		{
			p = Net_APIFind( NETAPI_REQUEST_SERVERLIST, &net_from );
			if ( p )
			{
				if ( p->callback )
				{
					Q_memset( &r, 0, sizeof( r ) );
					r.context = p->context;
					r.type = p->type;
					r.error = NET_SUCCESS;
					r.response = g_addresses;
					r.ping = realtime - p->requesttime;
					p->callback( &r );
				}
				if ( !(p->flags & FNETAPI_MULTIPLE_RESPONSE) )
					Net_APIKill( p );
				iret = 1;
			}
			Net_KillServerList();
		}
		break;

	case 'm':
		p = Net_APIFind( NETAPI_REQUEST_DETAILS, &net_from );
		if ( p )
		{
			if ( p->callback )
			{
				NET_ParseServerInfoResponse( returninfo );
				r.context = p->context;
				r.type = p->type;
				r.error = NET_SUCCESS;
				r.remote_address = net_from;
				r.response = returninfo;
				r.ping = realtime - p->requesttime;
				p->callback( &r );
			}
			if ( !(p->flags & FNETAPI_MULTIPLE_RESPONSE) )
				Net_APIKill( p );
			iret = 1;
		}
		break;

	case 'j':
		p = Net_APIFind( NETAPI_REQUEST_PING, &net_from );
		if ( p )
		{
			if ( p->callback )
			{
				r.context = p->context;
				r.type = p->type;
				r.error = NET_SUCCESS;
				r.remote_address = net_from;
				r.response = returninfo;
				r.ping = realtime - p->requesttime;
				p->callback( &r );
			}
			if ( !(p->flags & FNETAPI_MULTIPLE_RESPONSE) )
				Net_APIKill( p );
			iret = 1;
		}
		break;

	case 'D':
		p = Net_APIFind( NETAPI_REQUEST_PLAYERS, &net_from );
		if ( p )
		{
			if ( p->callback )
			{
				NET_ParsePlayersResponse( returninfo );
				r.context = p->context;
				r.type = p->type;
				r.error = NET_SUCCESS;
				r.remote_address = net_from;
				r.response = returninfo;
				r.ping = realtime - p->requesttime;
				p->callback( &r );
			}
			if ( !(p->flags & FNETAPI_MULTIPLE_RESPONSE) )
				Net_APIKill( p );
			iret = 1;
		}
		break;

	case 'E':
		p = Net_APIFind( NETAPI_REQUEST_RULES, &net_from );
		if ( p )
		{
			if ( p->callback )
			{
				NET_ParseRulesResponse( returninfo );
				r.context = p->context;
				r.type = p->type;
				r.error = NET_SUCCESS;
				r.remote_address = net_from;
				r.response = returninfo;
				r.ping = realtime - p->requesttime;
				p->callback( &r );
			}
			if ( !(p->flags & FNETAPI_MULTIPLE_RESPONSE) )
				Net_APIKill( p );
			iret = 1;
		}
		break;

	default:
		Con_Printf( "Net_APIProcess: Unknown message type %i\n", c );
		break;
	}
	return iret;
}

char *Net_AdrToString( struct netadr_s *a )
{
	return NET_AdrToString( *a );
}

int Net_StringToAdr( char *s, struct netadr_s *a )
{
	return NET_StringToAdr( s, a );
}

void Net_InitNetworking( void )
{
	NET_Config( true );
}

int Net_CompareAdr( struct netadr_s *a, struct netadr_s *b )
{
	return NET_CompareAdr( *a, *b );
}

int Net_GetPacketLoss( void )
{
	int packet_loss = 0;
	if ( cls.state == ca_active )
	{
		packet_loss = (int)cls.packet_loss;
		if ( packet_loss < 0 )
			packet_loss = 0;
		packet_loss = packet_loss > 100 ? 100 : packet_loss;
	}
	return packet_loss;
}

void Net_Status( struct net_status_s *status )
{
	int connected;
	if ( !status )
		return;
	connected = cls.state != ca_disconnected;
	status->connected = connected;
	status->local_address = net_local_adr;
	status->remote_address = cls.netchan.remote_address;
	status->packet_loss = connected ? Net_GetPacketLoss() : 0;
	status->latency = connected ? g_flLatency : 0;
	status->connection_time = connected ? realtime - cls.netchan.connect_time : 0;
	status->rate = rate.value;
}

void Net_CancelRequest( int context )
{
	net_api_query_t *p;
	p = Net_APIFindContext( context );
	if ( p )
		Net_APIKill( p );
}

void Net_CancelAllRequests( void )
{
	Net_APIClearQueries();
}


net_api_t netapi =
{
	Net_InitNetworking,
	Net_Status,
	Net_SendRequest,
	Net_CancelRequest,
	Net_CancelAllRequests,
	Net_AdrToString,
	Net_CompareAdr,
	Net_StringToAdr,
	Info_ValueForKey,
	Info_RemoveKey,
	Info_SetValueForStarKey
};
