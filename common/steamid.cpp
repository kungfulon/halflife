#include <stdio.h>
#include <string.h>
#include "SteamCommon.h"
#include "../public/steam/steamclientpublic.h"
#include "stricmp.h"

CSteamID::CSteamID( const char *pchSteamID, EUniverse eDefaultUniverse )
{
	SetFromString( pchSteamID, eDefaultUniverse );
}

void CSteamID::SetFromString( const char *pchSteamID, EUniverse eDefaultUniverse )
{
	uint32 nAccountID = 0;
	uint32 nInstance = k_unSteamUserDefaultInstance;
	EUniverse eUniverse = eDefaultUniverse;
	EAccountType eAccountType = k_EAccountTypeIndividual;
	if ( *pchSteamID == '[' )
		++pchSteamID;

	if ( *pchSteamID == 'A' )
	{
		eAccountType = k_EAccountTypeAnonGameServer;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;

		if ( strchr( pchSteamID, '(' ) )
			sscanf( strchr( pchSteamID, '(' ), "(%u)", &nInstance );
		const char *pchColon = strchr( pchSteamID, ':' );
		if ( pchColon && *pchColon && strchr( pchColon + 1, ':' ) )
		{
			sscanf( pchSteamID, "%u:%u:%u", (unsigned int *)&eUniverse, &nAccountID, &nInstance );
		}
		else if ( pchColon )
		{
			sscanf( pchSteamID, "%u:%u", (unsigned int *)&eUniverse, &nAccountID );
		}
		else
		{
			sscanf( pchSteamID, "%u", &nAccountID );
		}

		if ( nAccountID == 0 )
		{
			CreateBlankAnonLogon( eUniverse );
		}
		else
		{
			InstancedSet( nAccountID, nInstance, eUniverse, eAccountType );
		}
		return;
	}
	else if ( *pchSteamID == 'G' )
	{
		eAccountType = k_EAccountTypeGameServer;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}
	else if ( *pchSteamID == 'C' )
	{
		eAccountType = k_EAccountTypeContentServer;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}
	else if ( *pchSteamID == 'g' )
	{
		eAccountType = k_EAccountTypeClan;
		nInstance = 0;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}
	else if ( *pchSteamID == 'c' )
	{
		eAccountType = k_EAccountTypeChat;
		nInstance = k_EChatInstanceFlagClan;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}
	else if ( *pchSteamID == 'L' )
	{
		eAccountType = k_EAccountTypeChat;
		nInstance = k_EChatInstanceFlagLobby;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}
	else if ( *pchSteamID == 'T' )
	{
		eAccountType = k_EAccountTypeChat;
		nInstance = 0;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}
	else if ( *pchSteamID == 'U' )
	{
		eAccountType = k_EAccountTypeIndividual;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}
	else if ( *pchSteamID == 'i' )
	{
		eAccountType = k_EAccountTypeInvalid;
		++pchSteamID;
		if ( *pchSteamID == '-' || *pchSteamID == ':' )
			++pchSteamID;
	}

	if ( strchr( pchSteamID, ':' ) )
	{
		if ( *pchSteamID == '[' )
			++pchSteamID;
		sscanf( pchSteamID, "%u:%u", (unsigned int *)&eUniverse, &nAccountID );
		if ( eUniverse == k_EUniverseInvalid )
			eUniverse = eDefaultUniverse;
	}
	else
	{
		sscanf( pchSteamID, "%u", &nAccountID );
	}

	InstancedSet( nAccountID, nInstance, eUniverse, eAccountType );
}

const char *CSteamID::Render() const
{
	const int k_cBufLen = 37;
	const int k_cBufs = 4;
	static char rgchBuf[k_cBufs][k_cBufLen];
	static int nBuf = 0;
	char *pchBuf = rgchBuf[nBuf];

	nBuf = ( nBuf + 1 ) % k_cBufs;

	if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeAnonGameServer )
	{
		snprintf( pchBuf, k_cBufLen, "[A:%u:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID, m_steamid.m_comp.m_unAccountInstance );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeGameServer )
	{
		snprintf( pchBuf, k_cBufLen, "[G:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeMultiseat )
	{
		snprintf( pchBuf, k_cBufLen, "[M:%u:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID, m_steamid.m_comp.m_unAccountInstance );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypePending )
	{
		snprintf( pchBuf, k_cBufLen, "[P:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeContentServer )
	{
		snprintf( pchBuf, k_cBufLen, "[C:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeClan )
	{
		snprintf( pchBuf, k_cBufLen, "[g:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeChat )
	{
		if ( m_steamid.m_comp.m_unAccountInstance & k_EChatInstanceFlagClan )
		{
			snprintf( pchBuf, k_cBufLen, "[c:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
		}
		else if ( m_steamid.m_comp.m_unAccountInstance & k_EChatInstanceFlagLobby )
		{
			snprintf( pchBuf, k_cBufLen, "[L:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
		}
		else
		{
			snprintf( pchBuf, k_cBufLen, "[T:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
		}
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeInvalid )
	{
		snprintf( pchBuf, k_cBufLen, "[I:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeIndividual )
	{
		snprintf( pchBuf, k_cBufLen, "[U:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	else if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypeAnonUser )
	{
		snprintf( pchBuf, k_cBufLen, "[a:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	else
	{
		snprintf( pchBuf, k_cBufLen, "[i:%u:%u]", m_steamid.m_comp.m_EUniverse, m_steamid.m_comp.m_unAccountID );
	}
	return pchBuf;
}

const char *CSteamID::Render( uint64 ulSteamID )
{
	CSteamID steamID( ulSteamID );
	return steamID.Render();
}

bool CSteamID::BValidExternalSteamID() const
{
	if ( m_steamid.m_comp.m_EAccountType == k_EAccountTypePending )
		return false;
	if ( m_steamid.m_comp.m_EAccountType != k_EAccountTypeAnonGameServer &&
		 m_steamid.m_comp.m_EAccountType != k_EAccountTypeContentServer &&
		 m_steamid.m_comp.m_EAccountType != k_EAccountTypeAnonUser )
	{
		if ( m_steamid.m_comp.m_unAccountID == 0 && m_steamid.m_comp.m_unAccountInstance == 0 )
			return false;
	}

	return true;
}

bool SteamIDFromSteam2String( const char *pchSteam2ID, EUniverse eUniverse, CSteamID *pSteamIDOut )
{
	TSteamGlobalUserID steam2ID;
	steam2ID.m_SteamInstanceID = 0;
	steam2ID.m_SteamLocalUserID.Split.High32bits = 0;
	steam2ID.m_SteamLocalUserID.Split.Low32bits = 0;

	const char *pchTSteam2ID = pchSteam2ID;
	const char *pchOptionalLeadString = "STEAM_";
	if ( !strnicmp( pchTSteam2ID, pchOptionalLeadString, strlen( pchOptionalLeadString ) ) )
		pchTSteam2ID += strlen( pchOptionalLeadString );

	char cExtraCharCheck = 0;
	int cFieldConverted = sscanf( pchTSteam2ID, "%hu:%u:%u%c", &steam2ID.m_SteamInstanceID,
		&steam2ID.m_SteamLocalUserID.Split.High32bits, &steam2ID.m_SteamLocalUserID.Split.Low32bits, &cExtraCharCheck );

	if ( cExtraCharCheck || ( cFieldConverted < 2 || ( cFieldConverted < 3 && steam2ID.m_SteamInstanceID != 1 ) ) )
		return false;

	*pSteamIDOut = SteamIDFromSteam2UserID( &steam2ID, eUniverse );
	return true;
}
