#ifndef HL_ENGINE_CL_PARSEFN_H
#define HL_ENGINE_CL_PARSEFN_H

#include "client.h"
#include "event_hook.h"

#ifdef __cplusplus
extern "C" {
#endif

void CL_AdjustClock( void );
void CL_Parse_Time( void );
void CL_Parse_ClientData( void );
void CL_Parse_Disconnect( void );
void CL_Parse_Version( void );
void CL_Set_ServerExtraInfo( void );
void CL_Parse_SetView( void );
void CL_Parse_Print( void );
void CL_Parse_CenterPrint( void );
qboolean AllowedCommand( const char *pCmdString, const char *pBannedString );
qboolean ValidStuffText( const char *cmd );
void CL_Parse_StuffText( void );
void CL_Parse_ServerInfo( void );
void CL_Parse_SetAngle( void );
void CL_Parse_AddAngle( void );
void CL_Parse_CrosshairAngle( void );
void CL_Parse_LightStyle( void );
void CL_Parse_StopSound( void );
void CL_Parse_Particle( void );
void CL_Parse_SpawnBaseline( void );
void CL_Parse_SpawnStatic( void );
void CL_Parse_TempEntity( void );
void CL_Parse_SetPause( void );
void CL_Parse_SignonNum( void );
void CL_Parse_SpawnStaticSound( void );
void CL_Parse_CDTrack( void );
void CL_Parse_Restore( void );
void CL_Parse_WeaponAnim( void );
void CL_Parse_DecalName( void );
void CL_Parse_RoomType( void );
void CL_Parse_NewUserMsg( void );
void CL_Parse_UpdateUserInfo( void );
void CL_Parse_Damage( void );
void CL_Parse_KilledMonster( void );
void CL_Parse_FoundSecret( void );
void CL_Parse_Intermission( void );
void CL_Parse_Finale( void );
void CL_Parse_CutScene( void );
void CL_Parse_PacketEntities( void );
void CL_Parse_DeltaPacketEntities( void );
void CL_Parse_Choke( void );
void CL_Parse_ResourceList( void );
void CL_Parse_ResourceLocation( void );
void CL_Parse_NewMoveVars( void );
void CL_Parse_ResourceRequest( void );
void CL_Parse_Customization( void );
void CL_Parse_SoundFade( void );
void CL_ResetEvent( event_info_t *ei );
void CL_CalcPlayerVelocity( int idx, vec_t *velocity );
void CL_DescribeEvent( int slot, char *eventname );
void CL_FireEvents( void );
event_info_t *CL_FindEmptyEvent( void );
event_info_t *CL_FindUnreliableEvent( void );
void CL_ClientQueueEvent( int flags, int index, int client_index, float delay, event_args_t *pargs );
void CL_QueueEvent( int flags, int index, float delay, event_args_t *pargs );
void CL_ParseEvent( void );
void CL_Parse_ReliableEvent( void );
void CL_Parse_Pings( void );
void CL_Parse_HLTV( void );
void CL_Parse_Director( void );
void CL_Parse_Timescale( void );
void CL_Parse_VoiceInit( void );
void CL_Parse_VoiceData( void );
struct event_hook_s *CL_FindEventHook( char *name );
void CL_HookEvent(char *name, void (*pfnEvent)(struct event_args_s *));
void CL_ParseFileTxferFailed( void );
void CL_Send_CvarValue( void );
void CL_Send_CvarValue2( void );
void CL_Exec( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_PARSEFN_H
