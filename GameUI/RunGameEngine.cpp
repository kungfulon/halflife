#include "IRunGameEngine.h"
#include "EngineInterface.h"
#include <stdio.h>
#include <string.h>

class CRunGameEngine : public IRunGameEngine
{
public:
	virtual bool IsRunning()
	{
		return true;
	}

	virtual bool AddTextCommand( const char *text )
	{
		engine->pfnClientCmd( (char *)text );
		return true;
	}

	virtual ERunResult RunEngine( int iAppID, const char *gameDir, const char *commandLineParams )
	{
		return k_ERunResultNotInitialized;
	}

	virtual bool IsInGame()
	{
		return engine->pfnGetLevelName() && engine->pfnGetLevelName()[0];
	}

	virtual bool GetGameInfo( char *infoBuffer, int bufferSize )
	{
		return false;
	}

	virtual void SetTrackerUserID( int trackerID, const char *trackerName )
	{
		char buf[32];
		sprintf( buf, "%d", trackerID );
		engine->PlayerInfo_SetValueForKey( "*fid", buf );
		engine->PlayerInfo_SetValueForKey( "*fname", trackerName );
		const char *name = engine->pfnGetCvarString( "name" );
		if ( name && trackerName && trackerName[0] && !strcmp( name, "Player" ) )
		{
			engine->Cvar_Set( "name", (char *)trackerName );
		}
	}

	virtual int GetPlayerCount()
	{
		return engine->GetMaxClients();
	}

	virtual unsigned int GetPlayerUserID( int playerIndex )
	{
		int trackerID = engine->GetTrackerIDForPlayer( playerIndex );
		if ( trackerID > 0 ) return trackerID;
		return 0;
	}

	virtual const char *GetPlayerName( int trackerID )
	{
		int playerIndex = engine->GetPlayerForTrackerID( trackerID );
		if ( !playerIndex )
		{
			return NULL;
		}
		hud_player_info_t playerInfo;
		engine->pfnGetPlayerInfo( playerIndex, &playerInfo );
		return playerInfo.name;
	}

	virtual unsigned int GetEngineBuildNumber()
	{
		return 0;
	}

	virtual const char *GetProductVersionString()
	{
		return NULL;
	}

	virtual const char *GetPlayerFriendsName( int friendsID )
	{
		return NULL;
	}

	virtual unsigned int GetPlayerFriendsID( int playerIndex )
	{
		return 0;
	}
};

EXPOSE_SINGLE_INTERFACE( CRunGameEngine, IRunGameEngine, RUNGAMEENGINE_INTERFACE_VERSION );
