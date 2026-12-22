#include <algorithm>
#include <string>
#include <vector>
#include <mutex>
#include <arpa/inet.h>
#include <unistd.h>
#include "steam_interfaces.h"
#include "quakedef.h"
#include "iengine.h"
#include "sv_steam3.h"
#ifdef HW_ENGINE
#include "GameUI/IGameUI.h"
extern IGameUI *staticGameUIFuncs;
extern "C" cvar_t password;
#endif

uint32 g_nFakeIP;
uint16 g_arFakePorts[1];

void CSteam3Server::OnGSPolicyResponse( GSPolicyResponse_t *pPolicyResponse )
{
	if ( BSecure() )
		Con_Printf( "   VAC secure mode is activated.\n" );
	else
		Con_Printf( "   VAC secure mode disabled.\n" );
}

void CSteam3Server::OnLogonSuccess( SteamServersConnected_t *pLogonSuccess )
{
	if ( !m_bLogOnResult )
	{
		m_bLogOnResult = true;
		if ( !m_bLanOnly )
			Con_Printf( "Connection to Steam servers successful.\n" );
	}
	else if ( !m_bLanOnly )
		Con_Printf( "Reconnected to Steam servers.\n" );

	m_SteamIDGS = SteamGameServer()->GetSteamID();
	SendUpdatedServerDetails();
}

uint64 CSteam3Server::GetSteamID()
{
	if ( !m_bLanOnly )
		return m_SteamIDGS.ConvertToUint64();
	else
		return k_steamIDLanModeGS.ConvertToUint64();
}

void CSteam3Server::OnLogonFailure( SteamServerConnectFailure_t *pLogonFailure )
{
	if ( !m_bLogOnResult )
	{
		if ( pLogonFailure->m_eResult == k_EResultServiceUnavailable )
		{
			if ( !m_bLanOnly )
			{
				Con_Printf( "Connection to Steam servers successful (SU).\n" );
				if ( m_bWantToBeSecure )
					Con_Printf( "   VAC secure mode not available.\n" );
			}
		}
		else if ( !m_bLanOnly )
			Con_Printf( "Could not establish connection to Steam servers.\n" );
	}
	m_bLogOnResult = true;
}

ISteamNetworkingFakeUDPPort *ip_fakeudpports[3];

void NET_NetAdr_SetIP( netadr_t *addr, unsigned int ip )
{
	*(unsigned int *)addr->ip = BigLong( ip );
}

void NET_NetAdr_SetPort( netadr_t *addr, unsigned short port )
{
	addr->port = BigShort( port );
}

unsigned short NET_NetAdr_GetPort( netadr_t *addr )
{
	return BigShort( addr->port );
}

unsigned int NET_NetAdr_GetIPNetworkByteOrder( netadr_t *addr )
{
	return *(unsigned int *)addr->ip;
}

unsigned int NET_NetAdr_GetIPHostByteOrder( netadr_t *addr )
{
	return BigLong( NET_NetAdr_GetIPNetworkByteOrder( addr ) );
}

void NET_CheckCleanupFakeIPConnection( netsrc_t socketnumber, netadr_t *remote_address )
{
	if ( socketnumber > NS_MULTICAST )
		return;
	ISteamNetworkingFakeUDPPort *pFakeUDPPort = ip_fakeudpports[socketnumber];
	if ( !pFakeUDPPort || remote_address->type != NA_IP )
		return;
	ISteamNetworkingUtils *pSteamNetworkingUtils = SteamNetworkingUtils();
	if ( !pSteamNetworkingUtils )
		return;
	if ( !pSteamNetworkingUtils->IsFakeIPv4( NET_NetAdr_GetIPHostByteOrder( remote_address ) ) )
		return;
	SteamNetworkingIPAddr addr;
	addr.SetIPv4( NET_NetAdr_GetIPHostByteOrder( remote_address ), NET_NetAdr_GetPort( remote_address ) );
	pFakeUDPPort->ScheduleCleanup( addr );
}

qboolean NET_IsSteamFakeIP( netsrc_t socketnumber, const sockaddr *to )
{
	ISteamNetworkingFakeUDPPort *pFakeUDPPort = ip_fakeudpports[socketnumber];
	ISteamNetworkingUtils *pSteamNetworkingUtils = SteamNetworkingUtils();
	if ( pSteamNetworkingUtils && to->sa_family == AF_INET )
	{
		const sockaddr_in *to_addr_ipv4 = (const sockaddr_in *)to;
		uint32 nIPv4 = ntohl( to_addr_ipv4->sin_addr.s_addr );
		if ( pSteamNetworkingUtils->IsFakeIPv4( nIPv4 ) )
		{
			if ( !pFakeUDPPort )
				return false;
			return true;
		}
	}
	return false;
}

int NET_SteamFakeIPSendTo( netsrc_t socketnumber, int s, char *packet, int len, int flags, const sockaddr *to, int tolen )
{
	ISteamNetworkingFakeUDPPort *pFakeUDPPort = ip_fakeudpports[socketnumber];
	const sockaddr_in *to_addr_ipv4 = (const sockaddr_in *)to;
	uint32 nIPv4 = ntohl( to_addr_ipv4->sin_addr.s_addr );

	SteamNetworkingIPAddr addrSteamNetworking;
	addrSteamNetworking.SetIPv4( nIPv4, ntohs( to_addr_ipv4->sin_port ) );
	EResult r = pFakeUDPPort->SendMessageToFakeIP( addrSteamNetworking, packet, len, k_nSteamNetworkingSend_UnreliableNoNagle );
	if ( r != k_EResultOK )
	{
		Con_Printf( "SendMessageToFakeIP to %s returned %d\n", SteamNetworkingIPAddrRender( addrSteamNetworking ).c_str(), r );
	}
	return len;
}

int NET_SteamFakeIPRecvFrom( netsrc_t socketnumber, char *packet, int max_len, int flags, int ret, sockaddr *from, socklen_t *fromlen )
{
	ISteamNetworkingFakeUDPPort *pFakeUDPPort = ip_fakeudpports[socketnumber];
	if ( pFakeUDPPort )
	{
		SteamNetworkingMessage_t *pMsg;
		if ( pFakeUDPPort->ReceiveMessages( &pMsg, 1 ) == 1 )
		{
			if ( pMsg->m_identityPeer.m_eType != k_ESteamNetworkingIdentityType_IPAddress )
			{
				Con_Printf( "Ignoring message on FakeUDP port %d from %s -- not a fakeUDP identity?\n",
					g_arFakePorts[0], SteamNetworkingIdentityRender( pMsg->m_identityPeer ).c_str() );
			}
			else if ( pMsg->m_cbSize > max_len )
			{
				Con_Printf( "Ignoring message of size %d on FakeUDP port %d from %s\n",
					pMsg->m_cbSize, g_arFakePorts[0], SteamNetworkingIPAddrRender( pMsg->m_identityPeer.m_ip ).c_str() );
			}
			else
			{
				ret = pMsg->m_cbSize;
				if ( from )
				{
					sockaddr_in *from_ipv4 = (sockaddr_in *)from;
					from_ipv4->sin_family = AF_INET;
					from_ipv4->sin_addr.s_addr = htonl( pMsg->m_identityPeer.m_ip.GetIPv4() );
					from_ipv4->sin_port = htons( pMsg->m_identityPeer.m_ip.m_port );
				}
				memcpy( packet, pMsg->m_pData, ret );
			}
			pMsg->Release();
		}
	}
	return ret;
}

void NET_SteamFakeIPDestroySocket( netsrc_t socketnumber )
{
	if ( socketnumber > NS_MULTICAST )
		return;
	if ( ip_fakeudpports[socketnumber] )
	{
		ip_fakeudpports[socketnumber]->DestroyFakeUDPPort();
		ip_fakeudpports[socketnumber] = NULL;
	}
}

static void NET_InternalOpenOrCloseFakeUDPPort( ISteamNetworkingSockets *pSteamNetworkingSockets, bool bOpen, int nModule, int idxFakePort )
{
	// Steam reserves -1 for a client and nonnegative indices for a server.
	// This check is inferred. Both callers supply constants and Scout
	// eliminates it when inlining the helper.
	if ( idxFakePort < -1 )
		return;

	if ( bOpen )
	{
		if ( !ip_fakeudpports[nModule] )
		{
			ip_fakeudpports[nModule] = pSteamNetworkingSockets->CreateFakeUDPPort( idxFakePort );
			if ( !ip_fakeudpports[nModule] )
				Con_Printf( "Failed to create fake UDP port, module %d fake port idx %d", nModule, idxFakePort );
		}
	}
	else if ( ip_fakeudpports[nModule] )
	{
		ip_fakeudpports[nModule]->DestroyFakeUDPPort();
		ip_fakeudpports[nModule] = NULL;
	}
}

static void NET_InternalOpenOrCloseFakeUDPPorts( bool bClient, bool bOpen )
{
	ISteamNetworkingSockets *pSteamNetworkingSockets = bClient ? SteamNetworkingSockets() : SteamGameServerNetworkingSockets();
	if ( !pSteamNetworkingSockets )
		return;
	if ( bClient )
		NET_InternalOpenOrCloseFakeUDPPort( pSteamNetworkingSockets, bOpen, NS_CLIENT, -1 );
	else if ( NET_ShouldUseSteamFakeIP() || !bOpen )
		NET_InternalOpenOrCloseFakeUDPPort( pSteamNetworkingSockets, bOpen, NS_SERVER, 0 );
}

void Net_CheckOpenFakeUDPPorts( qboolean bClient )
{
	NET_InternalOpenOrCloseFakeUDPPorts( bClient, true );
}

extern "C" void Net_CloseFakeUDPPorts( qboolean bClient )
{
	NET_InternalOpenOrCloseFakeUDPPorts( bClient, false );
}

void CSteam3Server::OnFakeIPResult( SteamNetworkingFakeIPResult_t *pResult )
{
	NET_GetLocalAddress();
}

void Net_PollSteamFakeIPResult( void )
{
	ISteamNetworkingSockets *pSteamNetworkingSockets = SteamGameServerNetworkingSockets();
	if ( g_nFakeIP || !pSteamNetworkingSockets )
		return;

	SteamNetworkingFakeIPResult_t result;
	pSteamNetworkingSockets->GetFakeIP( 0, &result );
	if ( result.m_eResult == k_EResultBusy || result.m_eResult == k_EResultNoMatch )
		return;
	if ( result.m_eResult != k_EResultOK )
		Sys_Error( "FakeIP allocation failed with error code %d", result.m_eResult );

	g_nFakeIP = result.m_unIP;
	netadr_t adr;
	adr.type = NA_IP;
	NET_NetAdr_SetIP( &adr, result.m_unIP );
	NET_NetAdr_SetPort( &adr, result.m_unPorts[0] );
	Con_Printf( "FakeIP allocation succeeded: %s", NET_AdrToString( adr ) );
	Log_Printf( "FakeIP allocation succeeded: %s", NET_AdrToString( adr ) );
	for ( int i = 0; i < sizeof( g_arFakePorts ) / sizeof( g_arFakePorts[0] ); i++ )
		g_arFakePorts[i] = result.m_unPorts[i];

	Con_Printf( "\n" );
	Log_Printf( "\n" );
}

void CSteam3Server::OnGSClientDeny( GSClientDeny_t *pGSClientDeny )
{
	client_t *cl = ClientFindFromSteamID( pGSClientDeny->m_SteamID );
	if ( cl )
		OnGSClientDenyHelper( cl, pGSClientDeny->m_eDenyReason, pGSClientDeny->m_rgchOptionalText );
}

void CSteam3Server::OnGSClientDenyHelper( client_t *cl, EDenyReason eDenyReason, const char *pchOptionalText )
{
	switch ( eDenyReason )
	{
	case k_EDenyInvalidVersion:
		Con_Printf( "Client %s DENY REASON: k_EDenyInvalidVersion\n", cl->name );
		SV_DropClient( cl, false, "Client version incompatible with server. \nPlease exit and restart" );
		return;

	case k_EDenyNotLoggedOn:
		Con_Printf( "Client %s DENY REASON: k_EDenyNotLoggedOn\n", cl->name );
		if ( m_bLanOnly )
			return;
		SV_DropClient( cl, false, "No Steam logon\n" );
		return;

	case k_EDenyLoggedInElseWhere:
		Con_Printf( "Client %s DENY REASON: k_EDenyLoggedInElseWhere\n", cl->name );
		if ( m_bLanOnly )
			return;
		SV_DropClient( cl, false, "This Steam account is being used in another location\n" );
		return;

	case k_EDenyNoLicense:
		Con_Printf( "Client %s DENY REASON: k_EDenyNoLicense\n", cl->name );
		SV_DropClient( cl, false, "This Steam account does not own this game. \nPlease login to the correct Steam account." );
		return;

	case k_EDenyCheater:
		Con_Printf( "Client %s DENY REASON: k_EDenyCheater\n", cl->name );
		SV_DropClient( cl, false, "VAC banned from secure server\n" );
		return;

	case k_EDenyUnknownText:
		Con_Printf( "Client %s DENY REASON: k_EDenyUnknownText\n", cl->name );
		if ( pchOptionalText && pchOptionalText[0] )
			SV_DropClient( cl, false, (char *)pchOptionalText );
		else
			SV_DropClient( cl, false, "Client dropped by server" );
		return;

	case k_EDenyIncompatibleAnticheat:
		Con_Printf( "Client %s DENY REASON: k_EDenyIncompatibleAnticheat\n", cl->name );
		SV_DropClient( cl, false, "You are running an external tool that is incompatible with Secure servers." );
		return;

	case k_EDenyMemoryCorruption:
		Con_Printf( "Client %s DENY REASON: k_EDenyMemoryCorruption\n", cl->name );
		SV_DropClient( cl, false, "Memory corruption detected." );
		return;

	case k_EDenyIncompatibleSoftware:
		Con_Printf( "Client %s DENY REASON: k_EDenyIncompatibleSoftware\n", cl->name );
		SV_DropClient( cl, false, "You are running software that is not compatible with Secure servers." );
		return;

	case k_EDenySteamConnectionLost:
		Con_Printf( "Client %s DENY REASON: k_EDenySteamConnectionLost\n", cl->name );
		if ( m_bLanOnly )
			return;
		SV_DropClient( cl, false, "Steam connection lost\n" );
		return;

	case k_EDenySteamConnectionError:
		Con_Printf( "Client %s DENY REASON: k_EDenySteamConnectionError\n", cl->name );
		if ( !m_bLanOnly )
			Con_Printf( "Steam auth rejected client '%s' (%llu) with reason SteamConnectionError, but we're ignoring that\n",
				cl->name, cl->network_userid.m_SteamID );
		return;

	case k_EDenySteamResponseTimedOut:
		Con_Printf( "Client %s DENY REASON: k_EDenySteamResponseTimedOut\n", cl->name );
		SV_DropClient( cl, false, "Client timed out while answering challenge.\n"
			"---> Please make sure that you have opened the appropriate ports on any firewall you are connected behind.\n"
			"---> See http://support.steampowered.com for help with firewall configuration." );
		return;

	case k_EDenySteamValidationStalled:
		Con_Printf( "Client %s DENY REASON: k_EDenySteamValidationStalled\n", cl->name );
		if ( m_bLanOnly )
			cl->network_userid.m_SteamID = 1;
		return;

	case k_EDenyGeneric:
		Con_Printf( "Client %s DENY REASON: k_EDenyGeneric\n", cl->name );
		// Fall through
	default:
		SV_DropClient( cl, false, "Client dropped by server" );
		return;
	}
}

void CSteam3Server::OnGSClientKick( GSClientKick_t *pGSClientKick )
{
	client_t *cl = ClientFindFromSteamID( pGSClientKick->m_SteamID );
	if ( cl )
		OnGSClientDenyHelper( cl, pGSClientKick->m_eDenyReason, NULL );
}

void CSteam3Server::OnGSClientApprove( GSClientApprove_t *pGSClientSteam2Accept )
{
	client_t *cl = ClientFindFromSteamID( pGSClientSteam2Accept->m_SteamID );
	if ( !cl )
		return;
	if ( SV_FilterUser( &cl->network_userid ) )
	{
		char msg[256];
		sprintf( msg, "You have been banned from this server\n" );
		SV_RejectConnection( &cl->netchan.remote_address, msg );
		SV_DropClient( cl, false, "STEAM UserID %s is in server ban list\n", SV_GetClientIDString( cl ) );
	}
	else if ( SV_CheckForDuplicateSteamID( cl ) != -1 )
	{
		char msg[256];
		sprintf( msg, "Your UserID is already in use on this server.\n" );
		SV_RejectConnection( &cl->netchan.remote_address, msg );
		SV_DropClient( cl, false, "STEAM UserID %s is already\nin use on this server\n", SV_GetClientIDString( cl ) );
	}
	else
	{
		char msg[512];
		snprintf( msg, sizeof( msg ), "\"%s<%i><%s><>\" STEAM USERID validated\n", cl->name, cl->userid, SV_GetClientIDString( cl ) );
		Con_DPrintf( "%s", msg );
		Log_Printf( "%s", msg );
	}
}

struct SteamDebugOutput_t
{
	ESteamNetworkingSocketsDebugOutputType m_nType;
	std::string m_sMsg;
};

std::vector<SteamDebugOutput_t> g_SteamDebugOutputQueue;
std::mutex g_SteamDebugOutputMutex;

static void SteamNetworkingSocketsDebugOutput( ESteamNetworkingSocketsDebugOutputType nType, const char *pszMsg )
{
	g_SteamDebugOutputMutex.lock();
	SteamDebugOutput_t debugOutput;
	debugOutput.m_nType = nType;
	debugOutput.m_sMsg = pszMsg;
	g_SteamDebugOutputQueue.push_back( debugOutput );
	g_SteamDebugOutputMutex.unlock();
}

void SetSteamNetworkingSocketsDebugOutputFunction( void )
{
	if ( SteamNetworkingUtils() )
		SteamNetworkingUtils()->SetDebugOutputFunction( k_ESteamNetworkingSocketsDebugOutputType_Msg, SteamNetworkingSocketsDebugOutput );
}

client_t *CSteam3Server::ClientFindFromSteamID( CSteamID &steamIDFind )
{
	client_t *cl;
	int i;
	for ( i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++ )
	{
		if ( !cl->connected && !cl->active && !cl->spawned )
			continue;
		if ( cl->network_userid.idtype != AUTH_IDTYPE_STEAM )
			continue;
		if ( cl->network_userid.m_SteamID == steamIDFind.ConvertToUint64() )
			return cl;
	}
	return NULL;
}

CSteam3Server::CSteam3Server()
	: m_CallbackGSClientApprove( this, &CSteam3Server::OnGSClientApprove ),
	m_CallbackGSClientDeny( this, &CSteam3Server::OnGSClientDeny ),
	m_CallbackGSClientKick( this, &CSteam3Server::OnGSClientKick ),
	m_CallbackGSPolicyResponse( this, &CSteam3Server::OnGSPolicyResponse ),
	m_CallbackLogonSuccess( this, &CSteam3Server::OnLogonSuccess ),
	m_CallbackLogonFailure( this, &CSteam3Server::OnLogonFailure ),
	m_CallbackFakeIPResult( this, &CSteam3Server::OnFakeIPResult )
{
	m_bHasActivePlayers = false;
	m_bWantToBeSecure = false;
	m_bLanOnly = false;
	m_SteamIDGS = k_steamIDNotInitYetGS;
}

qboolean NET_ShouldUseSteamFakeIP( void )
{
	bool bLanOnly = sv_lan.value > 0;
	if ( bLanOnly )
		return false;
	if ( PF_IsDedicatedServer() )
		return false;
	return (qboolean)( sv_use_steam_networking.value > 0 );
}

void CSteam3Server::Activate( void )
{
	if ( m_bLoggedOn )
	{
		bool bLanOnly = sv_lan.value != 0;
		if ( bLanOnly != m_bLanOnly )
		{
			m_bLanOnly = bLanOnly;
			m_bWantToBeSecure = !COM_CheckParm( "-insecure" ) && !bLanOnly;
		}
		return;
	}
	m_bLoggedOn = true;

	uint32 unIP = 0;
	if ( net_local_adr.type == NA_IP )
		unIP = ntohl( NET_NetAdr_GetIPNetworkByteOrder( &net_local_adr ) );
	m_bLanOnly = sv_lan.value > 0;
	m_bWantToBeSecure = !COM_CheckParm( "-insecure" ) && !m_bLanOnly;

	char gamedir[260];
	COM_FileBase( com_gamedir, gamedir );
	EServerMode eSMode = eServerModeAuthenticationAndSecure;
	if ( !m_bWantToBeSecure )
		eSMode = eServerModeAuthentication;
	if ( m_bLanOnly )
		eSMode = eServerModeNoAuthentication;
	int uPort = (int)iphostport.value;
	if ( !uPort )
		uPort = (int)hostport.value;

	int nAppID = GetGameAppID();
	if ( nAppID > 0 && cls.state == ca_dedicated )
	{
		FILE *f = fopen( "steam_appid.txt", "w+" );
		if ( f )
		{
			fprintf( f, "%d\n", nAppID );
			fclose( f );
		}
	}

	if ( !SteamGameServer_Init( unIP, uPort, 0xffff, eSMode, gpszVersionString ) )
	{
		Sys_Error( "Unable to initialize Steam." );
		return;
	}

	SteamGameServer()->SetProduct( gpszProductString );
	SteamGameServer()->SetModDir( gamedir );
	SteamGameServer()->SetDedicatedServer( cls.state == ca_dedicated );
	SteamGameServer()->SetGameDescription( gEntityInterface.pfnGetGameDescription() );

	if ( NET_ShouldUseSteamFakeIP() )
	{
		SetSteamNetworkingSocketsDebugOutputFunction();
		Con_Printf( "FakeIP enabled! Requesting a fake IP.\n" );
		SteamGameServerNetworkingSockets()->BeginAsyncRequestFakeIP( 1 );
	}

	SteamGameServer()->LogOnAnonymous();
	m_bLogOnResult = false;

	if ( COM_CheckParm( "-nomaster" ) )
	{
		Con_Printf( "Master server communication disabled.\n" );
		gfNoMasterServer = true;
		return;
	}

	// Distinguish single-player from a server with no slots. The spelling
	// is inferred. Scout folds both cases into one comparison against 1.
	if ( gfNoMasterServer || svs.maxclients == 1 || svs.maxclients < 1 )
		return;

	SteamGameServer()->SetAdvertiseServerActive( true );
	if ( NET_ShouldUseSteamFakeIP() )
		Net_CheckOpenFakeUDPPorts( false );

	bool iHasPW = sv_password.string[0] && Q_stricmp( sv_password.string, "none" );
	NotifyOfLevelChange( true );
}

void CSteam3Server::Shutdown( void )
{
	if ( !m_bLoggedOn )
		return;

	Net_CloseFakeUDPPorts( false );
	SteamGameServer()->SetAdvertiseServerActive( false );
	SteamGameServer()->LogOff();
	SteamGameServer_Shutdown();

	m_bLoggedOn = false;
	g_nFakeIP = 0;
	for ( int i = 0; i < sizeof( g_arFakePorts ) / sizeof( g_arFakePorts[0] ); i++ )
		g_arFakePorts[i] = 0;
	if ( ip_sockets[NS_SERVER] )
		NET_GetLocalAddress();
}

void CSteam3Client::Shutdown( void )
{
	if ( !m_bLoggedOn )
		return;

	Net_CloseFakeUDPPorts( true );
	if ( SteamInput() )
		SteamInput()->Shutdown();
	if ( eng->GetQuitting() == IEngine::QUIT_TODESKTOP )
		SteamAPI_Shutdown();
	m_bLoggedOn = false;
}

bool CSteam3Server::NotifyClientConnect( client_t *client, const void *pvSteam2Key, uint32 ucbSteam2Key )
{
	if ( !client || !m_bLoggedOn )
		return false;

	client->network_userid.idtype = AUTH_IDTYPE_STEAM;
	CSteamID steamIDClient;
	bool bRet = SteamGameServer()->SendUserConnectAndAuthenticate_DEPRECATED(
		ntohl( client->network_userid.clientip ), pvSteam2Key, ucbSteam2Key, &steamIDClient );
	client->network_userid.m_SteamID = steamIDClient.ConvertToUint64();
	return bRet;
}

extern "C" uint64 ISteamGameServer_CreateUnauthenticatedUserConnection()
{
	if ( !SteamGameServer() )
		return 0;
	return SteamGameServer()->CreateUnauthenticatedUserConnection().ConvertToUint64();
}

extern "C" bool ISteamGameServer_BUpdateUserData( uint64 steamid, const char *netname, uint32 score )
{
	if ( !SteamGameServer() )
		return false;
	return SteamGameServer()->BUpdateUserData( CSteamID( steamid ), netname, score );
}

extern "C" bool ISteamApps_BIsSubscribedApp( uint32 appid )
{
	if ( !SteamApps() )
		return false;
	return SteamApps()->BIsSubscribedApp( appid );
}

bool CSteam3Server::NotifyBotConnect( client_t *client )
{
	if ( !client || !m_bLoggedOn )
		return false;
	client->network_userid.idtype = AUTH_IDTYPE_LOCAL;
	client->network_userid.m_SteamID = SteamGameServer()->CreateUnauthenticatedUserConnection().ConvertToUint64();
	return true;
}

void CSteam3Server::NotifyClientDisconnect( client_t *cl )
{
	if ( !cl || !m_bLoggedOn )
		return;
	if ( cl->network_userid.idtype == AUTH_IDTYPE_STEAM || cl->network_userid.idtype == AUTH_IDTYPE_LOCAL )
		SteamGameServer()->SendUserDisconnect_DEPRECATED( CSteamID( cl->network_userid.m_SteamID ) );
}

void CSteam3Server::NotifyOfLevelChange( bool bForce )
{
	SendUpdatedServerDetails();
	int maxplayers = (int)sv_visiblemaxplayers.value;
	if ( maxplayers < 0 )
		maxplayers = svs.maxclients;

	bool iHasPW = sv_password.string[0] && Q_stricmp( sv_password.string, "none" );
	SteamGameServer()->SetPasswordProtected( iHasPW );
	SteamGameServer()->ClearAllKeyValues();
	for ( cvar_t *var = cvar_vars; var; var = var->next )
	{
		const char *szVal;
		if ( !( var->flags & FCVAR_SERVER ) )
			continue;

		if ( var->flags & FCVAR_PROTECTED )
		{
			if ( Q_strlen( var->string ) > 0 && Q_stricmp( var->string, "none" ) )
				szVal = "1";
			else
				szVal = "0";
		}
		else
			szVal = var->string;

		SteamGameServer()->SetKeyValue( var->name, szVal );
	}
}

void CSteam3Server::RunFrame( void )
{
	if ( svs.maxclients <= 1 )
		return;

	double fCurTime = Sys_FloatTime();
	static double s_fLastRunFragsUpdate;
	if ( fCurTime - s_fLastRunFragsUpdate > 1.0 )
	{
		s_fLastRunFragsUpdate = fCurTime;
		bool bHasPlayers = false;
		int i;
		for ( i = 0; i < svs.maxclients; i++ )
		{
			if ( svs.clients[i].active || svs.clients[i].spawned || svs.clients[i].connected )
			{
				bHasPlayers = true;
				break;
			}
		}
		m_bHasActivePlayers = bHasPlayers;

		SendUpdatedServerDetails();

		int maxplayers = (int)sv_visiblemaxplayers.value;
		if ( maxplayers < 0 )
			maxplayers = svs.maxclients;

		bool iHasPW = sv_password.string[0] && Q_stricmp( sv_password.string, "none" );
		SteamGameServer()->SetPasswordProtected( iHasPW );
		for ( i = 0; i < svs.maxclients; i++ )
		{
			if ( svs.clients[i].active )
				SteamGameServer()->BUpdateUserData( CSteamID( svs.clients[i].network_userid.m_SteamID ),
					svs.clients[i].name, svs.clients[i].edict->v.frags );
		}

		if ( SteamGameServer()->WasRestartRequested() )
		{
			Con_Printf( "%cMasterRequestRestart\n", 3 );
#ifdef HW_ENGINE
			if ( COM_CheckParm( "-steam" ) )
			{
				Con_Printf( "Your server needs to be restarted in order to receive the latest update.\n" );
				Log_Printf( "Your server needs to be restarted in order to receive the latest update.\n" );
			}
			else
				Con_Printf( "Your server is out of date.  Please update and restart.\n" );
#else
			if ( COM_CheckParm( "-autoupdate" ) )
			{
				Con_Printf( "Your server will be restarted on map change.\n" );
				Log_Printf( "Your server will be restarted on map change.\n" );
				g_bOutOfDateRestart = true;
			}
			else
			{
				Con_Printf( "Your server needs to be restarted in order to receive the latest update.\n" );
				Log_Printf( "Your server needs to be restarted in order to receive the latest update.\n" );
			}
#endif
		}
	}

	static double s_fLastRunCallback;
	if ( fCurTime - s_fLastRunCallback > 0.1 )
	{
		SteamGameServer_RunCallbacks();
		s_fLastRunCallback = fCurTime;
	}

	static double s_fLastRunSendPackets;
	if ( fCurTime - s_fLastRunSendPackets > 0.01 )
	{
		s_fLastRunSendPackets = fCurTime;
		uint16 port;
		uint32 ip;
		char szOutBuf[4096];
		int iLen = SteamGameServer()->GetNextOutgoingPacket( szOutBuf, sizeof( szOutBuf ), &ip, &port );
		while ( iLen > 0 )
		{
			ip = htonl( ip );
			netadr_t netAdr;
			*(uint32 *)netAdr.ip = ip;
			netAdr.port = htons( port );
			netAdr.type = NA_IP;
			NET_SendPacket( NS_SERVER, iLen, szOutBuf, netAdr );
			iLen = SteamGameServer()->GetNextOutgoingPacket( szOutBuf, sizeof( szOutBuf ), &ip, &port );
		}
	}
}

void CSteam3Server::SendUpdatedServerDetails( void )
{
	int count = 0, bot = 0;
	for ( int i = 0; i < svs.maxclients; i++ )
	{
		if ( svs.clients[i].active || svs.clients[i].spawned || svs.clients[i].connected )
		{
			count++;
			if ( svs.clients[i].fakeclient )
				bot++;
		}
	}
	int maxplayers = (int)sv_visiblemaxplayers.value;
	if ( maxplayers < 0 )
		maxplayers = svs.maxclients;
	SteamGameServer()->SetMaxPlayerCount( maxplayers );
	SteamGameServer()->SetBotPlayerCount( bot );
	SteamGameServer()->SetServerName( Cvar_VariableString( "hostname" ) );
	SteamGameServer()->SetMapName( sv.name );
}

extern "C" const char *Steam_GetCommunityName( void )
{
	if ( !SteamFriends() )
		return NULL;
	return SteamFriends()->GetPersonaName();
}

static bool BHelperCheckSafeUserCmdString( const char *ipconnect )
{
	bool bConnectValid = true;
	while ( *ipconnect )
	{
		if ( ( *ipconnect >= '0' && *ipconnect <= '9' ) || *ipconnect == ':' )
			bConnectValid = true;
		else if ( ( *ipconnect >= 'a' && *ipconnect <= 'z' ) || ( *ipconnect >= 'A' && *ipconnect <= 'Z' ) ||
				*ipconnect == '_' || *ipconnect == '-' || *ipconnect == '.' )
			bConnectValid = true;
		else
		{
			bConnectValid = false;
			break;
		}
		ipconnect++;
	}
	return bConnectValid;
}

static void UnsafeCmdLineProcessor( const char *pchUnsafeCmdLine, int cubSize )
{
	const char szPrefix[] = "+connect ";
	size_t nPrefixLen = sizeof( szPrefix ) - 1;
	if ( !Q_strncmp( pchUnsafeCmdLine, szPrefix, nPrefixLen ) && pchUnsafeCmdLine[nPrefixLen] )
	{
		const char *pchAddress = pchUnsafeCmdLine + nPrefixLen;
		if ( !BHelperCheckSafeUserCmdString( pchAddress ) )
		{
			Con_Printf( "Rejecting unsafe cmdline\n" );
			return;
		}

		netadr_t address = {};
		if ( NET_StringToAdr( (char *)pchAddress, &address ) )
		{
			char szSanitizedConnect[256];
			snprintf( szSanitizedConnect, sizeof( szSanitizedConnect ), "\nconnect %s\n", NET_AdrToString( address ) );
			szSanitizedConnect[sizeof( szSanitizedConnect ) - 1] = 0;
			Cbuf_AddText( szSanitizedConnect );
			Cbuf_AddText( "\ncl_skipvid 1\n" );
		}
		else
			Con_Printf( "Invalid address to connect to from unsafe location! Ignoring.\n" );
	}
}

void CSteam3Client::OnNewUrlLaunchParameters( NewUrlLaunchParameters_t * )
{
	Con_Printf( "OnNewUrlLaunchParameters\n" );
	int nBytes = SteamApps()->GetLaunchCommandLine( NULL, 0 );
	char *szCmdLine = (char *)Mem_ZeroMalloc( nBytes );
	if ( !szCmdLine )
		return;
	int nBytesWritten = SteamApps()->GetLaunchCommandLine( szCmdLine, nBytes );
	UnsafeCmdLineProcessor( szCmdLine, nBytesWritten );
	Mem_Free( szCmdLine );
}

void CSteam3Client::OnGameRichPresenceJoinRequested( GameRichPresenceJoinRequested_t *pCallback )
{
	Con_Printf( "OnGameRichPresenceJoinRequested\n" );
	if ( !pCallback )
		return;
	const char *szConCommand = pCallback->m_rgchConnect;
	if ( szConCommand[0] )
		UnsafeCmdLineProcessor( szConCommand, sizeof( pCallback->m_rgchConnect ) );
}

static uint32 g_nCurrentGameConnectionIP;
static uint16 g_nCurrentGameConnectionPort;
static uint64 g_currentGameConnectionSteamID;

static char g_szRichPresenceOverride[128];

void CSteam3Client::SetRichPresenceOverride( const char *pszString )
{
	g_szRichPresenceOverride[0] = 0;
	if ( pszString && pszString[0] )
		Q_strncpy_s( g_szRichPresenceOverride, pszString, sizeof( g_szRichPresenceOverride ) );
}

static char g_szRichPresenceGameMode[32];

void CSteam3Client::SetRichPresenceGameMode( const char *pszString )
{
	g_szRichPresenceGameMode[0] = 0;
	if ( pszString && pszString[0] )
		Q_strncpy_s( g_szRichPresenceGameMode, pszString, sizeof( g_szRichPresenceGameMode ) );
}

static char g_szRichPresenceNiceMap[32];

void CSteam3Client::SetRichPresenceInfo( const char *pszNiceMapName )
{
	g_szRichPresenceNiceMap[0] = 0;
	if ( pszNiceMapName && pszNiceMapName[0] )
		Q_strncpy_s( g_szRichPresenceNiceMap, pszNiceMapName, sizeof( g_szRichPresenceNiceMap ) );
}

void CSteam3Client::UpdateRichPresence( void )
{
	char connect_string[128];
	char group_name[64];
	char mapname[256];

	connect_string[0] = 0;
	connect_string[sizeof( connect_string ) - 1] = 0;
	group_name[0] = 0;
	group_name[sizeof( group_name ) - 1] = 0;
	mapname[sizeof( mapname ) - 1] = 0;
	mapname[0] = 0;
	if ( cls.state == ca_dedicated )
		return;

	bool bInLevel = cl.levelname[0] != 0;
	if ( bInLevel )
	{
		if ( sscanf( cl.levelname, "maps/%s.bsp", mapname ) == 1 )
		{
			mapname[sizeof( mapname ) - 1] = 0;
			char *bsp = strstr( mapname, ".bsp" );
			if ( bsp )
				*bsp = 0;
		}
		else
			mapname[0] = 0;
	}

	int nMaxPlayerCount = cl.maxclients > 0 ? cl.maxclients : 0;
	int nPlayerCount = 0;
	for ( int i = 0; i < MAX_CLIENTS; i++ )
	{
		if ( cl.players[i].name && cl.players[i].name[0] )
			nPlayerCount++;
	}

	char szCurrentPlayerCount[32];
	char szMaxPlayerCount[32];
	snprintf( szCurrentPlayerCount, sizeof( szCurrentPlayerCount ), "%d", nPlayerCount );
	snprintf( szMaxPlayerCount, sizeof( szMaxPlayerCount ), "%d", nMaxPlayerCount );

	if ( !Host_IsSinglePlayerGame() )
	{
		if ( g_nCurrentGameConnectionIP && g_nCurrentGameConnectionPort )
		{
			netadr_t server_adr;
			server_adr.type = NA_IP;
			NET_NetAdr_SetIP( &server_adr, g_nCurrentGameConnectionIP );
			NET_NetAdr_SetPort( &server_adr, g_nCurrentGameConnectionPort );
			if ( g_nFakeIP && NET_IsLocalAddress( server_adr ) )
			{
				NET_NetAdr_SetIP( &server_adr, g_nFakeIP );
				NET_NetAdr_SetPort( &server_adr, g_arFakePorts[0] );
			}
			if ( !NET_IsReservedAdr( server_adr ) && !NET_IsLocalAddress( server_adr ) )
			{
				snprintf( group_name, sizeof( group_name ), "%x%x", g_nCurrentGameConnectionIP, g_nCurrentGameConnectionPort );
				snprintf( connect_string, sizeof( connect_string ), "+connect %s", NET_AdrToString( server_adr ) );
			}
		}
	}

	bool bPaused = Host_IsServerActive() && sv.paused;
	const char *pszPauseState = bPaused ? "#HL_RP_Paused" : "#HL_RP_Unpaused";

	bool bIsCustom = false;
	const char *pszNiceMapName = g_szRichPresenceNiceMap;
	if ( !pszNiceMapName[0] )
	{
		pszNiceMapName = CL_MapLocalizationString( mapname );
		if ( pszNiceMapName == mapname )
			bIsCustom = true;
	}

	const char *pszKnown = bIsCustom ? "Unknown" : "Known";
	char szGameState[64] = "#HL_RP_MainMenu";
	char szStatusState[64] = "#HL_Status_MainMenu";
	if ( bInLevel )
	{
		const char *pszGameMode;
		if ( g_szRichPresenceGameMode[0] )
			pszGameMode = g_szRichPresenceGameMode;
		else if ( cl.gametype == 1 )
			pszGameMode = "Deathmatch";
		else
			pszGameMode = "Singleplayer";
		snprintf( szGameState, sizeof( szGameState ), "#HL_RP_%s%s", pszGameMode, pszKnown );
		snprintf( szStatusState, sizeof( szStatusState ), "#HL_Status_%s%s", pszGameMode, pszKnown );
	}

	if ( SteamFriends() )
	{
		SteamFriends()->SetRichPresence( "steam_display", g_szRichPresenceOverride[0] ? g_szRichPresenceOverride : szGameState );
		SteamFriends()->SetRichPresence( "status", g_szRichPresenceOverride[0] ? g_szRichPresenceOverride : szStatusState );
		SteamFriends()->SetRichPresence( "steam_player_group", group_name );
		SteamFriends()->SetRichPresence( "steam_player_group_size", szCurrentPlayerCount );
		if ( strlen( connect_string ) > 1 )
			SteamFriends()->SetRichPresence( "connect", connect_string );
		else
			SteamFriends()->SetRichPresence( "connect", "" );
		SteamFriends()->SetRichPresence( "game:raw_map_name", mapname );
		SteamFriends()->SetRichPresence( "game:map_name", g_szRichPresenceNiceMap[0] ? g_szRichPresenceNiceMap : pszNiceMapName );
		SteamFriends()->SetRichPresence( "game:current_player_count", szCurrentPlayerCount );
		SteamFriends()->SetRichPresence( "game:max_player_count", szMaxPlayerCount );
		SteamFriends()->SetRichPresence( "game:server_name", Cvar_VariableString( "hostname" ) );
		SteamFriends()->SetRichPresence( "game:pause_state", pszPauseState );
	}
}

void CSteam3Client::ActivateInputSet( bool bInMenu )
{
#ifdef HW_ENGINE
	if ( SteamUtils() )
	{
		bool bIsRunningOnDeck = SteamUtils()->IsSteamRunningOnSteamDeck();
		staticGameUIFuncs->SetIsRunningOnSteamDeck( bIsRunningOnDeck );
	}
#endif
	if ( SteamInput() )
	{
		SteamInput()->DeactivateAllActionSetLayers( STEAM_INPUT_HANDLE_ALL_CONTROLLERS );
		const char *pszHandleName;
		if ( bInMenu )
			pszHandleName = "HL_MenuDefault";
		else
			pszHandleName = "HL_GameDefault";
		InputActionSetHandle_t nHandle = SteamInput()->GetActionSetHandle( pszHandleName );
		SteamInput()->ActivateActionSet( STEAM_INPUT_HANDLE_ALL_CONTROLLERS, nHandle );

		bool bIsMultiplayer = Host_GetMaxClients() > 1;
		if ( bIsMultiplayer && !bInMenu )
		{
			InputActionSetHandle_t nLayerHandle = SteamInput()->GetActionSetHandle( "HL_LayerMultiplayer" );
			SteamInput()->ActivateActionSetLayer( STEAM_INPUT_HANDLE_ALL_CONTROLLERS, nLayerHandle );
		}
	}
}

void CSteam3Client::ShowOnScreenKeyboard( int fieldX, int fieldY )
{
	if ( SteamUtils() )
	{
		int nWidth = 1280;
		int nHeight = fieldY + 36;
		fieldX = 0;
		fieldY = 0;
		SteamUtils()->ShowFloatingGamepadTextInput( k_EFloatingGamepadTextInputModeModeSingleLine, fieldX, fieldY, nWidth, nHeight );
	}
}

int CSteam3Client::InitiateGameConnection( void *pData, int cbMaxData, uint64 steamID, uint32 unIPServer, uint16 usPortServer, bool bSecure )
{
	static char g_currentGameConnectionBlob[1024];
	static int g_cbCurrentGameConnectionBlob;
	static bool g_currentGameConnectionSecure;

	unIPServer = ntohl( unIPServer );
	usPortServer = ntohs( usPortServer );

	netadr_t server_adr;
	server_adr.type = NA_IP;
	NET_NetAdr_SetIP( &server_adr, unIPServer );
	NET_NetAdr_SetPort( &server_adr, usPortServer );

	if ( g_nFakeIP && NET_IsLocalAddress( server_adr ) )
	{
		unIPServer = g_nFakeIP;
		usPortServer = g_arFakePorts[0];
	}

	if ( g_nCurrentGameConnectionIP != unIPServer ||
		g_nCurrentGameConnectionPort != usPortServer ||
		g_currentGameConnectionSteamID != steamID ||
		g_currentGameConnectionSecure != bSecure )
	{
		if ( g_nCurrentGameConnectionIP || g_nCurrentGameConnectionPort )
			SteamUser()->TerminateGameConnection_DEPRECATED( g_nCurrentGameConnectionIP, g_nCurrentGameConnectionPort );

		g_nCurrentGameConnectionIP = unIPServer;
		g_nCurrentGameConnectionPort = usPortServer;
		g_currentGameConnectionSteamID = steamID;
		g_currentGameConnectionSecure = bSecure;
		g_cbCurrentGameConnectionBlob = SteamUser()->InitiateGameConnection_DEPRECATED( g_currentGameConnectionBlob,
			sizeof( g_currentGameConnectionBlob ), CSteamID( g_currentGameConnectionSteamID ),
			g_nCurrentGameConnectionIP, g_nCurrentGameConnectionPort, g_currentGameConnectionSecure );
	}

	if ( g_cbCurrentGameConnectionBlob > cbMaxData )
		return 0;

	memcpy( pData, g_currentGameConnectionBlob, g_cbCurrentGameConnectionBlob );
	return g_cbCurrentGameConnectionBlob;
}

void CSteam3Client::TerminateConnection( void )
{
	if ( g_nCurrentGameConnectionIP )
	{
		SteamUser()->TerminateGameConnection_DEPRECATED( g_nCurrentGameConnectionIP, g_nCurrentGameConnectionPort );
		g_nCurrentGameConnectionIP = 0;
		g_nCurrentGameConnectionPort = 0;
		g_currentGameConnectionSteamID = 0;
	}
	SteamUser()->AdvertiseGame( CSteamID(), 0, 0 );
	SetRichPresenceInfo( NULL );
	SetRichPresenceOverride( NULL );
	SetRichPresenceGameMode( NULL );
}

void CSteam3Client::InitClient( void )
{
	if ( m_bLoggedOn )
		return;

	m_bLoggedOn = true;
	unlink( "steam_appid.txt" );
	if ( !getenv( "SteamAppId" ) )
	{
		int nAppID = GetGameAppID();
		if ( nAppID > 0 )
		{
			FILE *f = fopen( "steam_appid.txt", "w+" );
			if ( f )
			{
				fprintf( f, "%d\n", nAppID );
				fclose( f );
			}
		}
	}
	if ( !SteamAPI_Init() )
	{
		Sys_Error( "Failed to initalize authentication interface. Exiting...\n" );
		return;
	}

	if ( SteamInput() )
		SteamInput()->Init( false );
	m_bLogOnResult = false;
}

void CSteam3Client::OnClientGameServerDeny( ClientGameServerDeny_t *pClientGameServerDeny )
{
	COM_ExplainDisconnection( true, "Invalid server version, unable to connect." );
	CL_Disconnect();
}

void CSteam3Client::OnGameServerChangeRequested( GameServerChangeRequested_t *pGameServerChangeRequested )
{
#ifdef HW_ENGINE
	char buf[128];
	Cvar_DirectSet( &password, pGameServerChangeRequested->m_rgchPassword );
	Con_Printf( "Connecting to %s\n", pGameServerChangeRequested->m_rgchServer );
	Q_strncpy_s( buf, pGameServerChangeRequested->m_rgchServer, sizeof( buf ) );
	buf[strcspn( buf, ";\n" )] = 0;
	Cbuf_AddText( va( "connect %s\n", buf ) );
#endif
}

void CSteam3Client::OnGameOverlayActivated( GameOverlayActivated_t *pGameOverlayActivated )
{
#ifdef HW_ENGINE
	if ( Host_IsSinglePlayerGame() )
	{
		if ( pGameOverlayActivated->m_bActive )
			Cbuf_AddText( "setpause;" );
		else if ( !staticGameUIFuncs->IsGameUIActive() )
			Cbuf_AddText( "unpause;" );
	}
#endif
}

void CSteam3Client::RunFrame( void )
{
	SteamAPI_RunCallbacks();
}

static CSteam3Server *s_Steam3Server;

extern "C" qboolean Steam_NotifyClientConnect( client_t *cl, const void *pvSteam2Key, unsigned int ucbSteam2Key )
{
	if ( !s_Steam3Server )
		return false;
	return (qboolean)s_Steam3Server->NotifyClientConnect( cl, pvSteam2Key, ucbSteam2Key );
}

extern "C" qboolean Steam_NotifyBotConnect( client_t *cl )
{
	if ( !s_Steam3Server )
		return false;
	return (qboolean)s_Steam3Server->NotifyBotConnect( cl );
}

extern "C" void Steam_NotifyClientDisconnect( client_t *cl )
{
	if ( s_Steam3Server )
		s_Steam3Server->NotifyClientDisconnect( cl );
}

extern "C" void Steam_NotifyOfLevelChange( void )
{
	if ( s_Steam3Server )
		s_Steam3Server->NotifyOfLevelChange( false );
}

extern "C" void Steam_Shutdown( void )
{
	if ( s_Steam3Server )
	{
		s_Steam3Server->Shutdown();
		delete s_Steam3Server;
		s_Steam3Server = NULL;
	}
}

extern "C" void Steam_Activate( void )
{
	if ( !s_Steam3Server )
		s_Steam3Server = new CSteam3Server;
	s_Steam3Server->Activate();
}

extern "C" void Steam_RunFrame( void )
{
	g_SteamDebugOutputMutex.lock();
	for ( auto &debugOutput : g_SteamDebugOutputQueue )
	{
		switch ( debugOutput.m_nType )
		{
		case k_ESteamNetworkingSocketsDebugOutputType_Bug:
		case k_ESteamNetworkingSocketsDebugOutputType_Error:
		case k_ESteamNetworkingSocketsDebugOutputType_Warning:
			Con_Printf( "[SteamNetworkingSockets] %s\n", debugOutput.m_sMsg.c_str() );
			Log_Printf( "[SteamNetworkingSockets] %s\n", debugOutput.m_sMsg.c_str() );
			break;
		case k_ESteamNetworkingSocketsDebugOutputType_Important:
		case k_ESteamNetworkingSocketsDebugOutputType_Msg:
		case k_ESteamNetworkingSocketsDebugOutputType_Verbose:
		case k_ESteamNetworkingSocketsDebugOutputType_Debug:
		case k_ESteamNetworkingSocketsDebugOutputType_Everything:
			Con_DPrintf( "[SteamNetworkingSockets] %s\n", debugOutput.m_sMsg.c_str() );
			break;
		}
	}
	g_SteamDebugOutputQueue.clear();
	g_SteamDebugOutputMutex.unlock();

	if ( s_Steam3Server )
		s_Steam3Server->RunFrame();
}

extern "C" void Steam_SetCVar( const char *pchKey, const char *pchValue )
{
	if ( s_Steam3Server )
		SteamGameServer()->SetKeyValue( pchKey, pchValue );
}

extern "C" void Steam_ClientRunFrame( void )
{
	Steam3Client().RunFrame();
}

extern "C" void Steam_InitClient( void )
{
	Steam3Client().InitClient();
}

extern "C" int Steam_GSInitiateGameConnection( void *pData, int cbMaxData, uint64 steamID, uint32 unIPServer, uint16 usPortServer, qboolean bSecure )
{
	return Steam3Client().InitiateGameConnection( pData, cbMaxData, steamID, unIPServer, usPortServer, bSecure );
}

extern "C" void Steam_GSTerminateGameConnection( void )
{
	Steam3Client().TerminateConnection();
}

extern "C" void Steam_ShutdownClient( void )
{
	Steam3Client().Shutdown();
}

extern "C" void Steam_ActivateInputSet( bool bInMenu )
{
	Steam3Client().ActivateInputSet( bInMenu );
}

extern "C" void Steam_UpdateRichPresence( void )
{
	Steam3Client().UpdateRichPresence();
}

extern "C" void Steam_SetRichPresenceInfo( const char *pszNiceMapName )
{
	Steam3Client().SetRichPresenceInfo( pszNiceMapName );
}

extern "C" void Steam_SetRichPresenceOverride( const char *pszString )
{
	Steam3Client().SetRichPresenceOverride( pszString );
}

extern "C" void Steam_SetRichPresenceGameMode( const char *pszString )
{
	Steam3Client().SetRichPresenceGameMode( pszString );
}

extern "C" void Steam_ShowOnScreenKeyboard( int fieldX, int fieldY )
{
	Steam3Client().ShowOnScreenKeyboard( fieldX, fieldY );
}

extern "C" uint64 Steam_GSGetSteamID()
{
	return Steam3Server()->GetSteamID();
}

extern "C" qboolean Steam_GSBSecure( void )
{
	return (qboolean)Steam3Server()->BSecure();
}

extern "C" qboolean Steam_GSBLoggedOn( void )
{
	return (qboolean)Steam3Server()->BLoggedOn();
}

extern "C" qboolean Steam_GSBSecurePreference( void )
{
	return (qboolean)Steam3Server()->BWantsSecure();
}

extern "C" TSteamGlobalUserID Steam_Steam3IDtoSteam2( uint64 unSteamID )
{
	CSteamID steamID( unSteamID );
	return SteamIDToSteam2UserID( steamID );
}

extern "C" uint64 Steam_StringToSteamID( const char *pStr )
{
	CSteamID steamID;
	if ( !s_Steam3Server )
		SteamIDFromSteam2String( pStr, k_EUniversePublic, &steamID );
	else
		SteamIDFromSteam2String( pStr, CSteamID( s_Steam3Server->GetSteamID() ).GetEUniverse(), &steamID );
	return steamID.ConvertToUint64();
}

extern "C" qboolean Steam_GSSteamIDIsValidOrLAN( uint64 uSteamId )
{
	CSteamID steamId( uSteamId );
	if ( steamId.IsValid() )
		return true;
	return (qboolean)( steamId == k_steamIDLanModeGS );
}

extern "C" const char *Steam_GetGSUniverse( void )
{
	CSteamID steamID( Steam3Server()->GetSteamID() );
	switch ( steamID.GetEUniverse() )
	{
	case k_EUniversePublic:
		return "";
	case k_EUniverseBeta:
		return "(beta)";
	case k_EUniverseInternal:
		return "(internal)";
	default:
		return "(u)";
	}
}

extern "C" void Steam_ProcessInsecureLaunchParameters( void )
{
	static bool s_bProcessedCommandLine;
	if ( cls.state != ca_dedicated && !s_bProcessedCommandLine )
	{
		s_bProcessedCommandLine = true;
		Steam3Client().OnNewUrlLaunchParameters( NULL );
	}
}

CSteam3Server *Steam3Server( void )
{
	return s_Steam3Server;
}

static CSteam3Client s_Steam3Client;

CSteam3Client &Steam3Client( void )
{
	return s_Steam3Client;
}

extern "C" void Master_SetMaster_f( void )
{
	int i = Cmd_Argc();
	int ipPort = 0;
	char *pszCmd;
	if ( !s_Steam3Server )
	{
		Con_Printf( "Usage:\nSetmaster unavailable, start a server first.\n" );
		return;
	}
	if ( i < 2 || i > 5 )
	{
		Con_Printf( "Usage:\nSetmaster <enable | disable>\n" );
		return;
	}
	pszCmd = Cmd_Argv( 1 );
	if ( !pszCmd || !*pszCmd )
		return;

	if ( !Q_stricmp( pszCmd, "disable" ) && !gfNoMasterServer )
	{
		gfNoMasterServer = true;
		SteamGameServer()->SetAdvertiseServerActive( gfNoMasterServer );
	}
	else if ( !Q_stricmp( pszCmd, "enable" ) && gfNoMasterServer )
	{
		gfNoMasterServer = false;
		SteamGameServer()->SetAdvertiseServerActive( gfNoMasterServer );
	}
}

extern "C" void Steam_HandleIncomingPacket( byte *data, int len, int fromip, uint16 port )
{
	SteamGameServer()->HandleIncomingPacket( data, len, fromip, port );
}
