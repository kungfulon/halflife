#ifndef IGAMESERVERDATA_H
#define IGAMESERVERDATA_H

#include "tier1/interface.h"

#define GAMESERVERDATA_INTERFACE_VERSION "GameServerData001"

class IGameServerData : public IBaseInterface
{
public:
	virtual void WriteDataRequest( const void *buffer, int bufferSize ) = 0;
	virtual int ReadDataResponse( void *buffer, int bufferSize ) = 0;
};

enum ServerDataRequestType_t
{
	SERVERDATA_REQUESTVALUE = 0,
	SERVERDATA_SETVALUE,
	SERVERDATA_EXECCOMMAND
};

enum ServerDataResponseType_t
{
	SERVERDATA_RESPONSE_VALUE = 0,
	SERVERDATA_UPDATE
};

#endif // IGAMESERVERDATA_H
