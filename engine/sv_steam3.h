#ifndef HL_ENGINE_SV_STEAM3_H
#define HL_ENGINE_SV_STEAM3_H

#include "steam_interfaces.h"

class CSteam3
{
public:
	CSteam3()
	{
		m_bLoggedOn = false;
		m_bLogOnResult = false;
		m_hSteamPipe = 0;
	}
	virtual ~CSteam3() {}
	virtual void Shutdown() = 0;

	void GSSendUserStatusResponse( CSteamID &, int, int );

protected:
	bool InitModule();

	bool m_bLoggedOn;
	bool m_bLogOnResult;
	HSteamPipe m_hSteamPipe;
};

class CSteam3Server : public CSteam3
{
public:
	CSteam3Server();
	void Activate();
	void RunFrame();
	void SetServerType();
	virtual void Shutdown();

	client_t *ClientFindFromSteamID( CSteamID &steamIDFind );
	bool NotifyClientConnect( client_t *client, const void *pvSteam2Key, uint32 ucbSteam2Key );
	void NotifyClientDisconnect( client_t *cl );
	bool NotifyBotConnect( client_t *client );
	void NotifyOfLevelChange( bool bForce );
	void SetSpawnCount( int count );

	uint64 GetSteamID();
	bool BSecure() const { return SteamGameServer()->BSecure(); }
	bool BLanOnly() const { return m_bLanOnly; }
	bool BWantsSecure() const { return m_bWantToBeSecure; }
	bool BLoggedOn() const { return m_bLoggedOn && SteamGameServer()->BLoggedOn(); }

	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnGSClientApprove, GSClientApprove_t, m_CallbackGSClientApprove );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnGSClientDeny, GSClientDeny_t, m_CallbackGSClientDeny );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnGSClientKick, GSClientKick_t, m_CallbackGSClientKick );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnGSPolicyResponse, GSPolicyResponse_t, m_CallbackGSPolicyResponse );

	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnLogonSuccess, SteamServersConnected_t, m_CallbackLogonSuccess );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnLogonFailure, SteamServerConnectFailure_t, m_CallbackLogonFailure );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnFakeIPResult, SteamNetworkingFakeIPResult_t, m_CallbackFakeIPResult );

protected:
	void OnGSClientDenyHelper( client_t *cl, EDenyReason eDenyReason, const char *pchOptionalText );
	void SendUpdatedServerDetails();

	bool m_bHasActivePlayers;
	bool m_bWantToBeSecure;
	bool m_bLanOnly;
	CSteamID m_SteamIDGS;
};

class CSteam3Client : public CSteam3
{
public:
	CSteam3Client()
		: m_CallbackClientGameServerDeny( this, &CSteam3Client::OnClientGameServerDeny ),
		m_CallbackGameServerChangeRequested( this, &CSteam3Client::OnGameServerChangeRequested ),
		m_CallbackGameOverlayActivated( this, &CSteam3Client::OnGameOverlayActivated )
	{
	}
	void InitClient();
	void RunFrame();
	virtual void Shutdown();

	void ActivateInputSet( bool bInMenu );
	void UpdateRichPresence();
	void SetRichPresenceInfo( const char * );
	void SetRichPresenceOverride( const char * );
	void ShowOnScreenKeyboard( int fieldX, int fieldY );
	void SetRichPresenceGameMode( const char * );

	int InitiateGameConnection( void *, int, uint64, uint32, uint16, bool );
	void TerminateConnection();

	STEAM_CALLBACK( CSteam3Client, OnClientGameServerDeny, ClientGameServerDeny_t, m_CallbackClientGameServerDeny );
	STEAM_CALLBACK( CSteam3Client, OnGameServerChangeRequested, GameServerChangeRequested_t, m_CallbackGameServerChangeRequested );
	STEAM_CALLBACK( CSteam3Client, OnGameOverlayActivated, GameOverlayActivated_t, m_CallbackGameOverlayActivated );

	STEAM_CALLBACK( CSteam3Client, OnNewUrlLaunchParameters, NewUrlLaunchParameters_t );
	STEAM_CALLBACK( CSteam3Client, OnGameRichPresenceJoinRequested, GameRichPresenceJoinRequested_t );
};

CSteam3Server *Steam3Server();
CSteam3Client &Steam3Client();

#endif // HL_ENGINE_SV_STEAM3_H
