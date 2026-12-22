#ifndef IRUNGAMEENGINE_H
#define IRUNGAMEENGINE_H
#ifdef _WIN32
#pragma once
#endif

#include "../public/interface.h"

class IRunGameEngine : public IBaseInterface
{
public:
	virtual bool IsRunning() = 0;
	virtual bool AddTextCommand( const char *text ) = 0;

	enum ERunResult
	{
		k_ERunResultOkay = 0,
		k_ERunResultModNotInstalled,
		k_ERunResultAppNotFound,
		k_ERunResultNotInitialized
	};

	virtual ERunResult RunEngine( int iAppID, const char *gameDir, const char *commandLineParams ) = 0;
	virtual bool IsInGame() = 0;
	virtual bool GetGameInfo( char *infoBuffer, int bufferSize ) = 0;
	virtual void SetTrackerUserID( int trackerID, const char *trackerName ) = 0;
	virtual int GetPlayerCount() = 0;
	virtual unsigned int GetPlayerFriendsID( int playerIndex ) = 0;
	virtual const char *GetPlayerName( int trackerID ) = 0;
	virtual const char *GetPlayerFriendsName( int friendsID ) = 0;
	virtual unsigned int GetEngineBuildNumber() = 0;
	virtual const char *GetProductVersionString() = 0;
};

#define RUNGAMEENGINE_INTERFACE_VERSION "RunGameEngine006"

#endif // IRUNGAMEENGINE_H
