#include "SteamCommon.h"
#include "quakedef.h"
#include "IGameServerData.h"
#include "UtlBuffer.h"
#include "utllinkedlist.h"

extern "C"
{
void GetStatsString( char *buf, int bufSize );
long Host_GetStartTime( void );
}

class CServerRemoteAccess : public IGameServerData
{
public:
	CServerRemoteAccess();
	virtual void WriteDataRequest( const void *buffer, int bufferSize );
	virtual int ReadDataResponse( void *buffer, int bufferSize );
	void SendMessageToAdminUI( const char *message );

private:
	void RequestValue( int requestID, const char *variable );
	void SetValue( const char *variable, const char *value );
	void ExecCommand( const char *cmdString );
	bool LookupValue( const char *variable, CUtlBuffer &value );
	const char *LookupStringValue( const char *variable );
	void GetUserBanList( CUtlBuffer &value );
	void GetPlayerList( CUtlBuffer &value );
	void GetMapList( CUtlBuffer &value );

	struct DataResponse_t
	{
		CUtlBuffer packet;
	};
	CUtlLinkedList< DataResponse_t, int > m_ResponsePackets;
	int m_iBytesSent;
	int m_iBytesReceived;
};

CServerRemoteAccess g_ServerRemoteAccess;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CServerRemoteAccess, IGameServerData, GAMESERVERDATA_INTERFACE_VERSION, g_ServerRemoteAccess );

CServerRemoteAccess::CServerRemoteAccess() : m_ResponsePackets( 0, 0 )
{
	m_iBytesSent = 0;
	m_iBytesReceived = 0;
}

void CServerRemoteAccess::WriteDataRequest( const void *buffer, int bufferSize )
{
	m_iBytesReceived += bufferSize;
	CUtlBuffer cmd( buffer, bufferSize );
	int requestID = cmd.GetInt();
	int requestType = cmd.GetInt();
	switch ( requestType )
	{
	case SERVERDATA_REQUESTVALUE:
		{
			char variable[256];
			cmd.GetString( variable );
			RequestValue( requestID, variable );
		}
		break;
	case SERVERDATA_SETVALUE:
		{
			char variable[256], value[256];
			cmd.GetString( variable );
			cmd.GetString( value );
			SetValue( variable, value );
		}
		break;
	case SERVERDATA_EXECCOMMAND:
		{
			char command[512];
			cmd.GetString( command );
			ExecCommand( command );
		}
		break;
	}
}

int CServerRemoteAccess::ReadDataResponse( void *buffer, int bufferSize )
{
	int i = m_ResponsePackets.Head();
	if ( m_ResponsePackets.IsValidIndex( i ) )
	{
		CUtlBuffer &response = m_ResponsePackets[i].packet;
		int bytesToCopy = response.TellPut();
		if ( bytesToCopy > bufferSize )
			bytesToCopy = 0;
		else
			memcpy( buffer, response.Base(), bytesToCopy );

		m_iBytesSent += bytesToCopy;
		m_ResponsePackets.Remove( i );
		return bytesToCopy;
	}
	return 0;
}

void CServerRemoteAccess::RequestValue( int requestID, const char *variable )
{
	CUtlBuffer value( 0, 256, true );
	LookupValue( variable, value );

	int i = m_ResponsePackets.AddToTail();
	CUtlBuffer &response = m_ResponsePackets[i].packet;
	response.PutInt( requestID );
	response.PutInt( SERVERDATA_RESPONSE_VALUE );
	response.PutString( variable );
	response.PutInt( value.TellPut() );
	if ( value.TellPut() )
		response.Put( value.Base(), value.TellPut() );
}

void CServerRemoteAccess::SetValue( const char *variable, const char *value )
{
	if ( !strcasecmp( variable, "map" ) )
	{
		Cbuf_AddText( "changelevel " );
		Cbuf_AddText( (char *)value );
		Cbuf_AddText( "\n" );
		Cbuf_Execute();
	}
	else if ( !strcasecmp( variable, "mapcycle" ) )
	{
		FileHandle_t f = FS_Open( mapcyclefile.string, "wt" );
		if ( !f )
		{
			Con_Printf( "Couldn't write to read-only file %s, using file _dev_mapcycle.txt instead.\n", mapcyclefile.string );
			Cvar_DirectSet( &mapcyclefile, "_temp_mapcycle.txt" );
			f = FS_Open( mapcyclefile.string, "wt" );
		}
		if ( f )
		{
			FS_Write( value, strlen( value ) + 1, 1, f );
			FS_Close( f );
		}
	}
	else
	{
		cvar_t *var = Cvar_FindVar( variable );
		if ( var )
			Cvar_DirectSet( var, (char *)value );
	}
}

void CServerRemoteAccess::ExecCommand( const char *cmdString )
{
	Cbuf_AddText( (char *)cmdString );
	Cbuf_AddText( "\n" );
	Cbuf_Execute();
}

bool CServerRemoteAccess::LookupValue( const char *variable, CUtlBuffer &value )
{
	const char *strval = LookupStringValue( variable );
	if ( strval )
	{
		value.PutString( strval );
		value.PutChar( 0 );
	}
	else if ( !strcasecmp( variable, "stats" ) )
	{
		char stats[512];
		GetStatsString( stats, sizeof( stats ) );
		value.PutString( stats );
		value.PutChar( 0 );
	}
	else if ( !strcasecmp( variable, "banlist" ) )
	{
		GetUserBanList( value );
	}
	else if ( !strcasecmp( variable, "playerlist" ) )
	{
		GetPlayerList( value );
	}
	else if ( !strcasecmp( variable, "maplist" ) )
	{
		GetMapList( value );
	}
	else if ( !strcasecmp( variable, "uptime" ) )
	{
		int timeSeconds = Sys_FloatTime() - Host_GetStartTime();
		value.PutInt( timeSeconds );
		value.PutChar( 0 );
	}
	else if ( !strcasecmp( variable, "ipaddress" ) )
	{
		value.PutString( NET_AdrToString( net_local_adr ) );
		value.PutChar( 0 );
	}
	else if ( !strcasecmp( variable, "mapcycle" ) )
	{
		int len = 0;
		void *mapcyclelist = COM_LoadFileForMe( mapcyclefile.string, &len );
		if ( mapcyclelist && len )
		{
			value.PutString( (const char *)mapcyclelist );
			value.PutChar( 0 );
			COM_FreeFile( mapcyclelist );
		}
	}
	else
	{
		value.PutChar( 0 );
		return false;
	}
	return true;
}

const char *CServerRemoteAccess::LookupStringValue( const char *variable )
{
	static char s_ReturnBuf[32];

	cvar_t *var = Cvar_FindVar( variable );
	if ( var )
		return var->string;

	if ( !strcasecmp( variable, "map" ) )
		return sv.name;

	if ( !strcasecmp( variable, "playercount" ) )
	{
		int count = 0;
		for ( int i = 0; i < svs.maxclients; i++ )
		{
			if ( svs.clients[i].active || svs.clients[i].spawned || svs.clients[i].connected )
				count++;
		}
		snprintf( s_ReturnBuf, sizeof( s_ReturnBuf ) - 1, "%d", count );
		return s_ReturnBuf;
	}

	if ( !strcasecmp( variable, "maxplayers" ) )
	{
		snprintf( s_ReturnBuf, sizeof( s_ReturnBuf ) - 1, "%d", svs.maxclients );
		return s_ReturnBuf;
	}

	if ( !strcasecmp( variable, "gamedescription" ) )
		return gEntityInterface.pfnGetGameDescription();

	return NULL;
}

void CServerRemoteAccess::GetUserBanList( CUtlBuffer &value )
{
	int i;
	for ( i = 0; i < numuserfilters; i++ )
		value.Printf( "%i %s : %.3f min\n", i + 1, SV_GetIDString( &userfilters[i].userid ), userfilters[i].banTime );

	for ( i = 0; i < numipfilters; i++ )
	{
		char b[4];
		*(unsigned int *)b = ipfilters[i].compare;
		value.Printf( "%i %i.%i.%i.%i : %.3f min\n", i + 1 + numuserfilters,
			b[0], b[1], b[2], b[3], ipfilters[i].banTime );
	}
	value.PutChar( 0 );
}

void CServerRemoteAccess::GetPlayerList( CUtlBuffer &value )
{
	client_t *client;
	client = svs.clients;
	for ( int i = 0; i < svs.maxclients; i++, client++ )
	{
		if ( !client->active || !client->name[0] )
			continue;

		value.Printf( "\"%s\" %s %s %d %d %d %d\n", client->name, SV_GetIDString( &client->network_userid ),
			NET_AdrToString( client->netchan.remote_address ), (int)( client->latency * 1000 ),
			(int)client->packet_loss, (int)client->edict->v.frags, (int)( realtime - client->netchan.connect_time ) );
	}
	value.PutChar( 0 );
}

void CServerRemoteAccess::GetMapList( CUtlBuffer &value )
{
	char mapwild[64];
	strcpy( mapwild, "maps/*.bsp" );
	const char *findfn = Sys_FindFirst( mapwild, NULL );
	while ( findfn )
	{
		char curDir[4096];
		snprintf( curDir, sizeof( curDir ), "maps/%s", findfn );
		FS_GetLocalPath( curDir, curDir, sizeof( curDir ) );
		if ( strstr( curDir, com_gamedir ) )
		{
			char mapName[4096];
			strcpy( mapName, findfn );
			char *extension = strstr( mapName, ".bsp" );
			if ( extension )
				*extension = 0;
			value.PutString( mapName );
			value.PutString( "\n" );
		}
		findfn = Sys_FindNext( NULL );
	}
	Sys_FindClose();
	value.PutChar( 0 );
}

void CServerRemoteAccess::SendMessageToAdminUI( const char *message )
{
	int i = m_ResponsePackets.AddToTail();
	CUtlBuffer &response = m_ResponsePackets[i].packet;
	response.PutInt( 0 );
	response.PutInt( SERVERDATA_UPDATE );
	response.PutString( message );
}

extern "C" void NotifyDedicatedServerUI( const char *message )
{
	g_ServerRemoteAccess.SendMessageToAdminUI( message );
}
