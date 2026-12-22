#ifndef HL_ENGINE_PR_DLLS_H
#define HL_ENGINE_PR_DLLS_H

#include "server.h"
#include "model.h"
#include "dll_interface.h"
#include "modinfo.h"

#define MAX_EXT_DLLS 50

typedef void (*PFN_GiveFnptrsToDll)(enginefuncs_t *, globalvars_t *);
typedef struct extensiondll_s extensiondll_t;
typedef void (*DISPATCHFUNCTION)(struct entvars_s *, void *);
typedef void (*ENTITYINIT)(struct entvars_s *);
typedef void (*FIELDIOFUNCTION)(SAVERESTOREDATA *, const char *, void *, TYPEDESCRIPTION *, int);

typedef struct
{
	uint32 pFunction;
	char *pFunctionName;
} functiontable_t;

struct extensiondll_s
{
	void *lDLLHandle;
	functiontable_t *functionTable;
	int functionCount;
};

#ifdef __cplusplus
extern "C" {
#endif

void SV_SetLogAddress_f( void );
void SV_AddLogAddress_f( void );
void SV_DelLogAddress_f( void );
void SV_ServerLog_f( void );
void DLL_SetModKey( modinfo_t *pinfo, char *pkey, char *pvalue );
int PF_precache_model_I( char *s );
int PF_precache_sound_I( char *s );
void PF_setmodel_I( edict_t *e, const char *m );
int PF_modelindex( const char *pstr );
int ModelFrames( int modelIndex );
void PF_setsize_I( edict_t *e, const float *rgflMin, const float *rgflMax );
void PF_changelevel_I( char *s1, char *s2 );
void PF_setspawnparms_I( edict_t *ent );
float PF_vectoyaw_I( const float *rgflVector );
void PF_vectoangles_I( const float *rgflVectorIn, float *rgflVectorOut );
void SV_MoveToOrigin_I( edict_t *ent, const float *pflGoal, float dist, int iStrafe );
void PF_changeyaw_I( edict_t *ent );
void PF_changepitch_I( edict_t *ent );
edict_t *FindEntityByString( edict_t *pEdictStartSearchAfter, const char *pszField, const char *pszValue );
int GetEntityIllum( edict_t *pEnt );
edict_t *FindEntityInSphere( edict_t *pEdictStartSearchAfter, const float *org, float rad );
edict_t *PF_checkclient_I( edict_t *pEdict );
edict_t *PVSFindEntities( edict_t *pplayer );
void PF_makevectors_I( const float *rgflVector );
edict_t *PF_Spawn_I( void );
void PF_Remove_I( edict_t *ed );
void PF_makestatic_I( edict_t *ent );
int PF_checkbottom_I( edict_t *pEdict );
int PF_droptofloor_I( edict_t *ent );
int PF_walkmove_I( edict_t *ent, float yaw, float dist, int iMode );
void PF_setorigin_I( edict_t *e, const float *org );
void PF_sound_I( edict_t *entity, int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch );
void PF_ambientsound_I( edict_t *entity, float *pos, const char *samp, float vol, float attenuation, int fFlags, int pitch );
void PF_traceline_DLL( const float *v1, const float *v2, int fNoMonsters, edict_t *pentToSkip, TraceResult *ptr );
void PF_TraceToss_DLL( edict_t *pent, edict_t *pentToIgnore, TraceResult *ptr );
int TraceMonsterHull( edict_t *pEdict, const float *v1, const float *v2, int fNoMonsters, edict_t *pentToSkip, TraceResult *ptr );
void TraceHull( const float *v1, const float *v2, int fNoMonsters, int hullNumber, edict_t *pentToSkip, TraceResult *ptr );
void TraceModel( const float *v1, const float *v2, int hullNumber, edict_t *pent, TraceResult *ptr );
void TraceSphere( const float *v1, const float *v2, int fNoMonsters, float radius, edict_t *pentToSkip, TraceResult *ptr );
void PF_aim_I( edict_t *ent, float speed, float *rgflReturn );
void PF_localcmd_I( char *str );
void PF_localexec_I( void );
void PF_stuffcmd_I( edict_t *pEdict, char *szFmt, ... );
void PF_particle_I( const float *org, const float *dir, float color, float count );
void PF_lightstyle_I( int style, char *val );
int PF_DecalIndex( const char *name );
int PF_pointcontents_I( const float *rgflVector );
void PF_WriteChar_I( int iValue );
void PF_WriteShort_I( int iValue );
void PF_WriteLong_I( int iValue );
void PF_WriteAngle_I( float flValue );
void PF_WriteCoord_I( float flValue );
void PF_WriteEntity_I( int iValue );
void EngineFprintf( void *pfile, char *szFmt, ... );
uint32 FunctionFromName( const char *pName );
const char *NameForFunction( uint32 function );
void ClientPrintf( edict_t *pEdict, PRINT_TYPE ptype, const char *szMsg );
void ServerPrint( const char *szMsg );
void CRC32_ProcessByte( CRC32_t *pulCRC, unsigned char ch );
void PF_setview_I( const edict_t *clientent, const edict_t *viewent );
float PF_Time( void );
void PF_crosshairangle_I( const edict_t *clientent, float pitch, float yaw );
void Host_EndSection( const char *pszSection );
void PF_FadeVolume( const edict_t *clientent, int fadePercent, int fadeOutSeconds, int holdTime, int fadeInSeconds );
void PF_SetClientMaxspeed( const edict_t *clientent, float fNewMaxspeed );
edict_t *PF_CreateFakeClient_I( const char *netname );
void PF_RunPlayerMove_I( edict_t *fakeclient, const float *viewangles, float forwardmove, float sidemove, float upmove, unsigned short buttons, byte impulse, byte msec );
int PF_NumberOfEntities_I( void );
char *PF_GetInfoKeyBuffer_I( edict_t *e );
char *PF_InfoKeyValue_I( char *infobuffer, char *key );
void PF_SetKeyValue_I( char *infobuffer, char *key, char *value );
void PF_SetClientKeyValue_I( int clientIndex, char *infobuffer, char *key, char *value );
void PF_StaticDecal( const float *origin, int decalIndex, int entityIndex, int modelIndex );
int PF_GetPlayerUserId( edict_t *e );
void PF_BuildSoundMsg_I( edict_t *entity, int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch, int msg_dest, int msg_type, const float *pOrigin, edict_t *ed );
unsigned int PF_GetPlayerWONId( edict_t *e );
void PF_RemoveKey_I( char *s, const char *key );
const char *PF_GetPhysicsKeyValue( const edict_t *pClient, const char *key );
void PF_SetPhysicsKeyValue( const edict_t *pClient, const char *key, const char *value );
const char *PF_GetPhysicsInfoString( const edict_t *pClient );
unsigned short EV_Precache( int type, const char *psz );
void EV_Playback( int flags, const edict_t *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 );
byte *SV_FatPVS( float *org );
byte *SV_FatPAS( float *org );
int SV_CheckVisibility( const struct edict_s *entity, unsigned char *pset );
void DELTA_SetField( struct delta_s *pFields, const char *fieldname );
void DELTA_UnsetField( struct delta_s *pFields, const char *fieldname );
void DELTA_AddEncoder(char *name, void (*conditionalencode)(struct delta_s *, const unsigned char *, const unsigned char *));
int PF_GetCurrentPlayer( void );
int PF_CanSkipPlayer( const edict_t *pClient );
int DELTA_FindFieldIndex( struct delta_s *pFields, const char *fieldname );
void DELTA_SetFieldByIndex( struct delta_s *pFields, int fieldNumber );
void DELTA_UnsetFieldByIndex( struct delta_s *pFields, int fieldNumber );
void PF_SetGroupMask( int mask, int op );
int PF_CreateInstancedBaseline( int classname, struct entity_state_s *baseline );
void PF_Cvar_DirectSet( struct cvar_s *var, char *value );
void PF_ForceUnmodified( FORCE_TYPE type, float *mins, float *maxs, const char *filename );
void PF_GetPlayerStats( const edict_t *pClient, int *ping, int *packet_loss );
qboolean Voice_GetClientListening( int iReceiver, int iSender );
qboolean Voice_SetClientListening( int iReceiver, int iSender, qboolean bListen );
const char *PF_GetPlayerAuthId( edict_t *e );
int VGuiWrap2_IsInCareerMatch( void );
int VGuiWrap2_GetLocalizedStringLength( const char *label );
void RegisterTutorMessageShown( int mid );
int GetTimesTutorMessageShown( int id );
void ProcessTutorMessageDecayBuffer( int *buffer, int bufferLength );
void ConstructTutorMessageDecayBuffer( int *buffer, int bufferLength );
void ResetTutorMessageDecayData( void );
int EngCheckParm( const char *pchCmdLineToken, char **pchNextVal );
void LoadThisDll( char *szDllFilename );
void EV_SV_Playback( int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 );
void EV_PlayReliableEvent( client_t *cl, int entindex, unsigned short eventindex, float delay, event_args_t *pargs );
mnode_t *PVSNode( mnode_t *node, vec_t *emins, vec_t *emaxs );
void PVSMark( model_t *pmodel, byte *ppvs );
msurface_t *SurfaceAtPoint( model_t *pModel, mnode_t *node, vec_t *start, vec_t *end );
qboolean ValidCmd( const char *pCmd );
int PF_newcheckclient( int check );
void QueryClientCvarValueCmd( void );
void QueryClientCvarValueCmd2( void );
ENTITYINIT GetEntityInit( char *pClassName );
extern extensiondll_t g_rgextdll[50];
extern int g_iextdllMac;
edict_t *CreateNamedEntity( int className );
int PF_IsMapValid_I( char *mapname );
const char *TraceTexture( edict_t *pTextureEntity, const float *v1, const float *v2 );
void PF_MessageBegin_I( int msg_dest, int msg_type, const float *pOrigin, edict_t *ed );
void PF_MessageEnd_I( void );
void PF_WriteByte_I( int iValue );
void PF_WriteString_I( const char *sz );
void AlertMessage( ALERT_TYPE atype, char *szFmt, ... );
int IndexOfEdict( const edict_t *pEdict );
void CRC32_Init( CRC32_t *pulCRC );
void CRC32_ProcessBuffer( CRC32_t *pulCRC, void *pBuffer, int nBuffer );
CRC32_t CRC32_Final( CRC32_t pulCRC );
float RandomFloat( float flLow, float flHigh );
int32 RandomLong( int32 lLow, int32 lHigh );
byte *COM_LoadFileForMe( char *filename, int *pLength );
void COM_FreeFile( void *buffer );
void Cvar_RegisterVariable( cvar_t *variable );
int PF_precache_generic_I( char *s );
int PF_IsDedicatedServer( void );
void LoadEntityDLLs( char *szBaseDir );
void ReleaseEntityDlls( void );
void InitEntityDLLFields( edict_t *pEdict );
void ReleaseEntityDLLFields( edict_t *pEdict );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_PR_DLLS_H
