#ifndef HL_ENGINE_HOST_CMD_H
#define HL_ENGINE_HOST_CMD_H

#include "engine_common.h"
#include "cvardef.h"
#include "dll_interface.h"

typedef struct
{
	char mapName[32];
	char comment[80];
	int mapCount;
} GAME_HEADER;

typedef struct
{
	int saveId;
	int version;
	int skillLevel;
	int entityCount;
	int connectionCount;
	int lightStyleCount;
	float time;
	char mapName[32];
	char skyName[32];
	int skyColor_r;
	int skyColor_g;
	int skyColor_b;
	float skyVec_x;
	float skyVec_y;
	float skyVec_z;
} SAVE_HEADER;

typedef struct
{
	int index;
	char style[64];
} SAVELIGHTSTYLE;

#ifdef __cplusplus
extern "C" {
#endif

void CL_Save( const char *name );
int CreateEntityList( SAVERESTOREDATA *pSaveData, int levelMask );
void DirectoryCopy( const char *pPath, FileHandle_t pFile );
int DirectoryCount( const char *pPath );
void DirectoryExtract( FileHandle_t pFile, int fileCount );
int EntityInSolid( edict_t *pent );
void EntityInit( edict_t *pEdict, int className );
void EntityPatchRead( SAVERESTOREDATA *pSaveData, const char *level );
void EntityPatchWrite( SAVERESTOREDATA *pSaveData, const char *level );
int EntryInTable( SAVERESTOREDATA *pSaveData, const char *pMapName, int index );
void FileCopy( FileHandle_t pOutput, FileHandle_t pInput, int fileSize );
int FileSize( FileHandle_t pFile );
int FindPassableSpace( edict_t *pEdict, vec_t *direction, float step );
void GetStatsString( char *buf, int bufSize );
void Host_AutoSave_f( void );
void Host_Career_f( void );
void Host_Changelevel2_f( void );
void Host_Changelevel_f( void );
void Host_ClearGameState( void );
void Host_Crash_f( void );
void Host_Demos_f( void );
const char *Host_FindRecentSave( char *pNameBuf, int nNameBufSize );
void Host_Fly_f( void );
void Host_FullInfo_f( void );
long Host_GetStartTime( void );
void Host_God_f( void );
void Host_InputSet_Game_f( void );
void Host_InputSet_Menu_f( void );
void Host_Interp_f( void );
void Host_KillServer_f( void );
void Host_KillVoice_f( void );
void Host_Kill_f( void );
int Host_Load( const char *pName );
void Host_Loadgame_f( void );
void Host_Map( qboolean bIsDemo, char *mapstring, char *mapName, qboolean loadGame );
void Host_Map_f( void );
void Host_Maps_f( void );
void Host_Motd_Write_f( void );
void Host_Motd_f( void );
void Host_Noclip_f( void );
void Host_Notarget_f( void );
void Host_Pause_f( void );
void Host_Ping_f( void );
void Host_Quit_Restart_f( void );
void Host_Reconnect_f( void );
void Host_Reload_f( void );
void Host_Restart_f( void );
void Host_SaveAgeList( const char *pName, int count );
void Host_SavegameComment( char *pszBuffer, int iSizeBuffer );
void Host_Savegame_f( void );
void Host_Say( qboolean teamonly );
void Host_Say_Team_f( void );
void Host_Say_f( void );
void Host_SetInfo_f( void );
void Host_SetRichPresenceGameMode_f( void );
void Host_SetRichPresenceNiceMap_f( void );
void Host_SetRichPresenceOverride_f( void );
void Host_SetRichPresenceUpdate_f( void );
void Host_ShowOSK_f( void );
void Host_Soundfade_f( void );
void Host_Startdemos_f( void );
void Host_Stats_f( void );
void Host_Status_Formatted_f( void );
void Host_Status_Printf( qboolean conprint, qboolean log, char *fmt, ... );
void Host_Status_f( void );
void Host_Stopdemo_f( void );
void Host_Tell_f( void );
void Host_TogglePause_f( void );
void Host_Unpause_f( void );
int Host_ValidSave( void );
void Host_Version_f( void );
void Host_VoiceRecordStart_f( void );
void Host_VoiceRecordStop_f( void );
void LandmarkOrigin( SAVERESTOREDATA *pSaveData, vec_t *output, const char *pLandmarkName );
void LoadAdjacentEntities( const char *pOldLevel, const char *pLandmarkName );
int LoadGame( const char *pName );
int LoadGamestate( char *level, int createPlayers );
SAVERESTOREDATA *LoadSaveData( const char *level );
void ParseSaveTables( SAVERESTOREDATA *pSaveData, SAVE_HEADER *pHeader, int updateGlobals );
void SV_CheckBlendingInterface( void );
void SV_CheckSaveGameCommentInterface( void );
void SV_GetPlayerHulls( void );
void SaveExit( SAVERESTOREDATA *save );
BOOL SaveGame( const char *pszSlot, const char *pszComment );
BOOL SaveGameSlot( const char *pSaveName, const char *pSaveComment );
SAVERESTOREDATA *SaveGamestate( void );
SAVERESTOREDATA *SaveInit( int size );
void SaveReadComment( FileHandle_t f, char *name );
int SaveReadHeader( FileHandle_t pFile, GAME_HEADER *pHeader, int readGlobalState );
extern qboolean noclip_anglehack;
extern qboolean g_bMajorMapChange;
extern cvar_t voice_recordtofile;
extern cvar_t voice_inputfromfile;
extern cvar_t gHostMap;
extern char *g_pPostRestartCmdLineArgs;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_HOST_CMD_H
