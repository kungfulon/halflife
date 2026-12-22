#ifndef IWORLD_H
#define IWORLD_H
#ifdef _WIN32
#pragma once
#endif

#include "crc.h"

class IBaseSystem;
class ISystemModule;
class NetAddress;
class IBSPModel;
class InfoString;
class IDirector;
class BitBuffer;
struct _UserMsg;
typedef struct _UserMsg UserMsg;
struct movevars_s;
typedef struct movevars_s movevars_t;
struct clientdata_s;
typedef struct clientdata_s clientdata_t;
struct entity_state_s;
typedef struct entity_state_s entity_state_t;

struct serverinfo_s
{
public:
	char address[64];
	char name[80];
	char map[16];
	char gamedir[256];
	char description[256];
	int activePlayers;
	int maxPlayers;
	char type;
	char os;
	char pw;
	bool mod;
	char url_info[256];
	char url_dl[256];
	char hlversion[256];
	int ver;
	int size;
	bool svonly;
	bool cldll;
	unsigned char protocol;
};
typedef struct serverinfo_s serverinfo_t;

struct frame_s
{
public:
	float time;
	unsigned int seqnr;
	unsigned char * data;
	void * entities;
	unsigned int entitiesSize;
	unsigned int entitynum;
	void * clientData;
	unsigned int clientDataSize;
	unsigned char * events;
	unsigned int eventsSize;
	unsigned int eventnum;
	unsigned char * reliableData;
	unsigned int reliableDataSize;
	unsigned char * unreliableData;
	unsigned int unreliableDataSize;
	unsigned char * userMessages;
	unsigned int userMessagesSize;
	unsigned char * voiceData;
	unsigned int voiceDataSize;
	unsigned char * demoData;
	unsigned int demoDataSize;
	void * demoInfo;
	unsigned int delta;
};
typedef struct frame_s frame_t;

typedef enum
{
	t_sound = 0,
	t_skin = 1,
	t_model = 2,
	t_decal = 3,
	t_generic = 4,
	t_eventscript = 5,
} resourcetype_t;

struct resource_s
{
public:
	char szFileName[260];
	resourcetype_t type;
	int nIndex;
	int nDownloadSize;
	unsigned char ucFlags;
	unsigned char rgucMD5_hash[16];
	unsigned char playernum;
	unsigned char rguc_reserved[32];
	resource_s * pNext;
	unsigned char * data;
};
typedef struct resource_s resource_t;

class IWorld
{
public:
	virtual ~IWorld(  );
	virtual bool Init( IBaseSystem * arg1, int arg2, char * arg3 );
	virtual void RunFrame( double arg1 );
	virtual void ReceiveSignal( ISystemModule * arg1, unsigned int arg2, void * arg3 );
	virtual void ExecuteCommand( int arg1, char * arg2 );
	virtual void RegisterListener( ISystemModule * arg1 );
	virtual void RemoveListener( ISystemModule * arg1 );
	virtual IBaseSystem * GetSystem(  );
	virtual int GetSerial(  );
	virtual char * GetStatusLine(  );
	virtual char * GetType(  );
	virtual char * GetName(  );
	virtual int GetState(  );
	virtual int GetVersion(  );
	virtual void ShutDown(  );
	virtual double GetTime(  );
	virtual NetAddress * GetGameServerAddress(  );
	virtual char * GetLevelName(  );
	virtual char * GetGameDir(  );
	virtual frame_t * GetFrameByTime( double arg1 );
	virtual frame_t * GetFrameBySeqNr( unsigned int arg1 );
	virtual frame_t * GetLastFrame(  );
	virtual frame_t * GetFirstFrame(  );
	virtual int GetServerCount(  );
	virtual int GetSlotNumber(  );
	virtual int GetMaxClients(  );
	virtual int GetNumPlayers(  );
	virtual IBSPModel * GetWorldModel(  );
	virtual InfoString * GetServerInfoString(  );
	virtual bool GetPlayerInfoString( int arg1, InfoString * arg2 );
	virtual UserMsg * GetUserMsg( int arg1 );
	virtual char * GetHostName(  );
	virtual serverinfo_t * GetServerInfo(  );
	virtual bool IsPlayerIndex( int arg1 );
	virtual bool IsVoiceEnabled(  );
	virtual bool IsActive(  );
	virtual bool IsPaused(  );
	virtual bool IsComplete(  );
	virtual bool IsHLTV(  );
	virtual void Reset(  );
	virtual void SetServerInfo( int arg1, CRC32_t arg2, unsigned char * arg3, int arg4, int arg5, int arg6, char * arg7, char * arg8, char * arg9 );
	virtual void SetServerInfoString( char * arg1 );
	virtual void SetServerInfo( serverinfo_t * arg1 );
	virtual void UpdateServerInfo(  );
	virtual void SetPaused( bool arg1 );
	virtual void SetTime( double arg1 );
	virtual void SetBufferSize( float arg1 );
	virtual void SetVoiceEnabled( bool arg1 );
	virtual void SetMoveVars( movevars_t * arg1 );
	virtual void SetCDInfo( int arg1, int arg2 );
	virtual void SetHLTV( bool arg1 );
	virtual void SetExtraInfo( char * arg1, int arg2 );
	virtual void SetViewEntity( int arg1 );
	virtual void SetGameServerAddress( NetAddress * arg1 );
	virtual void SetHostName( char * arg1 );
	virtual void NewGame( int arg1 );
	virtual void FinishGame(  );
	virtual bool SaveAsDemo( char * arg1, IDirector * arg2 );
	virtual void StopGame(  );
	virtual int FindUserMsgByName( char * arg1 );
	virtual void ParseDeltaDescription( BitBuffer * arg1 );
	virtual void ParseBaseline( BitBuffer * arg1 );
	virtual void ParseEvent( BitBuffer * arg1 );
	virtual void ParseClientData( BitBuffer * arg1, unsigned int arg2, BitBuffer * arg3, clientdata_t * arg4 );
	virtual bool GetUncompressedFrame( unsigned int arg1, frame_t * arg2 );
	virtual bool UncompressEntitiesFromStream( frame_t * arg1, BitBuffer * arg2 );
	virtual bool UncompressEntitiesFromStream( frame_t * arg1, BitBuffer * arg2, unsigned int arg3 );
	virtual bool GetClientData( unsigned int arg1, clientdata_t * arg2 );
	virtual bool GetClientData( frame_t * arg1, clientdata_t * arg2 );
	virtual int AddFrame( frame_t * arg1 );
	virtual bool AddResource( resource_t * arg1 );
	virtual void AddLightStyle( int arg1, char * arg2 );
	virtual bool AddSignonData( unsigned char arg1, unsigned char * arg2, int arg3 );
	virtual bool AddUserMessage( int arg1, int arg2, char * arg3 );
	virtual void AddBaselineEntity( int arg1, entity_state_t * arg2 );
	virtual void AddInstancedBaselineEntity( int arg1, entity_state_t * arg2 );
	virtual void UpdatePlayer( int arg1, int arg2, char * arg3, char * arg4 );
	virtual void WriteFrame( frame_t * arg1, unsigned int arg2, BitBuffer * arg3, BitBuffer * arg4, unsigned int arg5, unsigned int arg6, bool arg7 );
	virtual void WriteNewData( BitBuffer * arg1 );
	virtual void WriteClientUpdate( BitBuffer * arg1, int arg2 );
	virtual void WriteMovevars( BitBuffer * arg1 );
	virtual void WriteSigonData( BitBuffer * arg1 );
	virtual void WriteLightStyles( BitBuffer * arg1 );
	virtual int RemoveFrames( unsigned int arg1, unsigned int arg2 );
	virtual int DuplicateFrames( unsigned int arg1, unsigned int arg2 );
	virtual int MoveFrames( unsigned int arg1, unsigned int arg2, double arg3 );
	virtual int RevertFrames( unsigned int arg1, unsigned int arg2 );
};

#endif // IWORLD_H
