#define HL_KEY_COMMANDS

#include "quakedef.h"
#include "port.h"
#include "entity_types.h"
#include "event_flags.h"
#include "cl_draw.h"
#include "cl_spectator.h"
#include "con_nprint.h"
#include "triangleapi.h"
#include "demo_api.h"
struct net_response_s;
#include "net_api.h"
#include "net_api_proto.h"
#include "event_api.h"
#include "ivoicetweak.h"
#include "r_efx.h"
#include <dlfcn.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_video.h>

#define clc_stringcmd 3

extern HWND *pmainwindow;
void CL_QueueEvent( int flags, int index, float delay, event_args_t *pargs );
extern cmdalias_t *cmd_alias;
void FreeBlob( BlobFootprint_t *pblobfootprint );
void *NLoadBlobFile( const char *pstFileName, BlobFootprint_t *pblobfootprint, void *pv, char fLoadAsDll );
void CL_GetPlayerHulls( void );
void CL_ShutDownUsrMessages( void );
int VGui_Key_Event( int down, int keynum, const char *pszCurrentBinding );
extern cvar_t *cl_righthand;
extern r_studio_interface_t *pStudioAPI;
void CL_WriteDLLUpdate( client_data_t *cdata );
int V_ScreenShake( const char *pszName, int iSize, void *pbuf );
int V_ScreenFade( const char *pszName, int iSize, void *pbuf );
pfnUserMsgHook HookServerMsg( const char *pszName, pfnUserMsgHook pfn );
mnode_t *PVSNode( mnode_t *node, vec_t *emins, vec_t *emaxs );
extern engine_studio_api_t engine_studio_api;
extern playermove_t g_clmove;
int VGuiWrap2_IsGameUIVisible( void );
void *FS_LoadLibrary( const char *dllName );
int CL_IsDevOverviewMode( void );
void CL_DemoAnim( int anim, int body );
void CL_DemoEvent( int flags, int idx, float delay, event_args_t *pargs );
struct cmd_function_s *Cmd_GetFirstCmd( void );
model_t *CL_GetModelByIndex( int index );
extern int window_center_x;
extern int window_center_y;
extern cvar_t sv_gravity;
int VideoMode_IsWindowed( void );
void VideoMode_GetCurrentVideoMode( int *wide, int *tall, int *bpp );
float GetXMouseAspectRatioAdjustment( void );
float GetYMouseAspectRatioAdjustment( void );
extern float scr_fov_value;
void R_ResetStudio( void );
extern int cl_numbeamentities;
extern cl_entity_t *cl_beamentities[64];
void Cvar_RemoveHudCvars( void );
void Cmd_RemoveHudCmds( void );
void COM_AddAppDirectory( char *pszBaseDir, const char *appName );
extern cvar_t *cvar_vars;
void Draw_FillRGBA( int x, int y, int w, int h, int r, int g, int b, int a );
int hudGetScreenInfo( SCREENINFO *pscrinfo );
struct cvar_s *hudRegisterVariable( char *szName, char *szValue, int flags );
float hudGetCvarFloat( char *szName );
char *hudGetCvarString( char *szName );
int hudAddCommand( char *cmd_name, void (*function)( void ) );
int hudHookUserMsg( char *szMsgName, pfnUserMsgHook pfn );
int hudServerCmd( char *pszCmdString );
int hudClientCmd( char *pszCmdString );
void hudGetPlayerInfo( int ent_num, hud_player_info_t *pinfo );
void hudPlaySoundByName( char *szSound, float volume );
void hudPlaySoundByIndex( int iSound, float volume );
void AngleVectors( const vec_t *angles, vec_t *forward, vec_t *right, vec_t *up );
client_textmessage_t *TextMessageGet( const char *pName );
int TextMessageDrawCharacter( int x, int y, int number, int r, int g, int b );
int Draw_String( int x, int y, char *str );
void Draw_SetTextColor( float r, float g, float b );
void hudDrawConsoleStringLen( const char *string, int *width, int *height );
void hudConsolePrint( const char *string );
void hudCenterPrint( const char *string );
void Cvar_SetValue( char *var_name, float value );
int Cmd_Argc( void );
char *Cmd_Argv( int arg );
void Con_Printf( char *fmt, ... );
void Con_DPrintf( char *fmt, ... );
void Con_NPrintf( int idx, char *fmt, ... );
void Con_NXPrintf( struct con_nprint_s *info, char *fmt, ... );
int hudCheckParm( char *parm, char **ppnext );
void V_CalcShake( void );
void V_ApplyShake( float *origin, float *angles, float factor );
int PM_PointContents( vec_t *p, int *truecontents );
int PM_WaterEntity( vec_t *p );
struct pmtrace_s *PM_TraceLine( float *start, float *end, int flags, int usehull, int ignore_pe );
void hudPlaySoundByNameAtLocation( char *szSound, float volume, float *origin );
float RandomFloat( float flLow, float flHigh );
int32 RandomLong( int32 lLow, int32 lHigh );
void CL_HookEvent(char *name, void (*pfnEvent)(struct event_args_s *));
int Con_IsVisible( void );
cvar_t *Cvar_FindVar( const char *var_name );
const char *Key_NameForBinding( const char *pBinding );
void *VGuiWrap_GetPanel( void );
void VGui_ViewportPaintBackground( int *extents );
byte *COM_LoadFile( char *path, int usehunk, int *pLength );
void COM_FreeFile( void *buffer );
extern triangleapi_t tri;
extern efx_api_t efx;
extern event_api_t eventapi;
extern demo_api_t demoapi;
extern net_api_t netapi;
extern IVoiceTweak g_VoiceTweakAPI;
int CL_IsSpectateOnly( void );
model_t *R_LoadMapSprite( const char *szFilename );
int hudServerCmdUnreliable( char *pszCmdString );
void SetMouseEnable( qboolean fEnable );
int VGUI2_DrawStringClient( int x, int y, const char *str, int r, int g, int b );
int VGUI2_DrawStringReverseClient( int x, int y, const char *str, int r, int g, int b );
int VGUI2_Draw_Character( int x, int y, int ch, unsigned int font );
int VGUI2_Draw_CharacterAdd( int x, int y, int ch, int r, int g, int b, unsigned int font );
unsigned int COM_GetApproxWavePlayLength( const char *filepath );
void *VguiWrap2_GetCareerUI( void );
void Cvar_Set( char *var_name, char *value );
int VGuiWrap2_IsInCareerMatch( void );
void hudPlaySoundVoiceByName( char *szSound, float volume, int pitch );
void PrimeMusicStream( char *filename, int looping );
double Sys_FloatTime( void );
void ProcessTutorMessageDecayBuffer( int *buffer, int bufferLength );
void ConstructTutorMessageDecayBuffer( int *buffer, int bufferLength );
void ResetTutorMessageDecayData( void );
void hudPlaySoundByNameAtPitch( char *szSound, float volume, int pitch );
void Draw_FillRGBABlend( int x, int y, int w, int h, int r, int g, int b, int a );
int GetGameAppID( void );
void VguiWrap2_GetMouseDelta( int *x, int *y );
int hudFilteredClientCmd( char *pszCmdString );

cmdalias_t *GetAliasesList( void );
int LoadSecureClient( char *pszDllName );
void LoadInsecureClient( char *pszFullPathClientDLLName );
char *COM_ParseFile( char *data, char *token );
client_sprite_t *SPR_GetList( char *psz, int *piCount );
int hudCenterX( void );
int hudCenterY( void );
void hudGetViewAngles( float *va );
void hudSetViewAngles( float *va );
int hudGetMaxClients( void );
const char *hudPhysInfo_ValueForKey( const char *key );
const char *hudServerInfo_ValueForKey( const char *key );
void hudGetMousePosition( int *mx, int *my );
void SDL_GetMousePos( POINT *ppt );
void SDL_SetMousePos( int x, int y );
int hudIsNoClipping( void );
struct cl_entity_s *hudGetLocalPlayer( void );
struct cl_entity_s *hudGetViewModel( void );
struct cl_entity_s *hudGetEntityByIndex( int idx );
float hudGetClientTime( void );
float hudGetClientOldTime( void );
float hudGetServerGravityValue( void );
struct model_s *hudGetModelByIndex( const int index );
struct model_s *CL_LoadModel( const char *modelname, int *index );
int CL_CreateVisibleEntity( int type, struct cl_entity_s *ent );
const struct model_s *hudGetSpritePointer( HANDLE_SPRITE hSprite );
unsigned short hudPrecacheEvent( int type, const char *psz );
void hudPlaybackEvent( int flags, const struct edict_s *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 );
void hudWeaponAnim( int iAnim, int body );
float hudGetClientMaxspeed( void );
const char *hudGetGameDir( void );
const char *hudGetLevelName( void );
void hudGetScreenFade( struct screenfade_s *fade );
void hudSetScreenFade( struct screenfade_s *fade );
void ClientDLL_CheckStudioInterface( HINSTANCE hClientDLL );
void COM_AddAppDirectoryToSearchPath( const char *pszBaseDir, const char *appName );
int ClientDLL_ExpandFileName( const char *fileName, char *nameOutBuffer, int nameOutBufferSize );
const char *PlayerInfo_ValueForKey( int playerNum, const char *key );
const char *LocalPlayerInfo_ValueForKey( const char *key );
void PlayerInfo_SetValueForKey( const char *key, const char *value );
qboolean GetPlayerUniqueID( int iPlayer, char *playerID );
int GetTrackerIDForPlayer( int playerSlot );
int GetPlayerForTrackerID( int trackerID );
struct cvar_s *GetFirstCVarPtr( void );
unsigned int GetFirstCmdFunctionHandle( void );
unsigned int GetNextCmdFunctionHandle( unsigned int cmdhandle );
const char *GetCmdFunctionName( unsigned int cmdhandle );

char fClientLoaded = 0;
HINSTANCE hClientDLL = NULL;
cvar_t *joy_supported;
cvar_t *joy_forwardsensitivity;
cvar_t *joy_sidesensitivity;
cvar_t *joy_pitchsensitivity;
cvar_t *joy_yawsensitivity;
cl_enginefunc_t cl_enginefuncs =
{
	SPR_Load,
	SPR_Frames,
	SPR_Height,
	SPR_Width,
	SPR_Set,
	SPR_Draw,
	SPR_DrawHoles,
	SPR_DrawAdditive,
	SPR_EnableScissor,
	SPR_DisableScissor,
	SPR_GetList,
	Draw_FillRGBA,
	hudGetScreenInfo,
	SetCrosshair,
	hudRegisterVariable,
	hudGetCvarFloat,
	hudGetCvarString,
	hudAddCommand,
	hudHookUserMsg,
	hudServerCmd,
	hudClientCmd,
	hudGetPlayerInfo,
	hudPlaySoundByName,
	hudPlaySoundByIndex,
	AngleVectors,
	TextMessageGet,
	TextMessageDrawCharacter,
	Draw_String,
	Draw_SetTextColor,
	hudDrawConsoleStringLen,
	hudConsolePrint,
	hudCenterPrint,
	hudCenterX,
	hudCenterY,
	hudGetViewAngles,
	hudSetViewAngles,
	hudGetMaxClients,
	Cvar_SetValue,
	Cmd_Argc,
	Cmd_Argv,
	Con_Printf,
	Con_DPrintf,
	Con_NPrintf,
	Con_NXPrintf,
	hudPhysInfo_ValueForKey,
	hudServerInfo_ValueForKey,
	hudGetClientMaxspeed,
	hudCheckParm,
	(pfnEngSrc_Key_Event_t)Key_Event,
	hudGetMousePosition,
	hudIsNoClipping,
	hudGetLocalPlayer,
	hudGetViewModel,
	hudGetEntityByIndex,
	hudGetClientTime,
	V_CalcShake,
	V_ApplyShake,
	PM_PointContents,
	PM_WaterEntity,
	PM_TraceLine,
	CL_LoadModel,
	CL_CreateVisibleEntity,
	hudGetSpritePointer,
	hudPlaySoundByNameAtLocation,
	hudPrecacheEvent,
	hudPlaybackEvent,
	hudWeaponAnim,
	RandomFloat,
	RandomLong,
	CL_HookEvent,
	Con_IsVisible,
	hudGetGameDir,
	Cvar_FindVar,
	Key_NameForBinding,
	hudGetLevelName,
	hudGetScreenFade,
	hudSetScreenFade,
	VGuiWrap_GetPanel,
	VGui_ViewportPaintBackground,
	COM_LoadFile,
	COM_ParseFile,
	COM_FreeFile,
	&tri,
	&efx,
	&eventapi,
	&demoapi,
	&netapi,
	&g_VoiceTweakAPI,
	CL_IsSpectateOnly,
	R_LoadMapSprite,
	COM_AddAppDirectoryToSearchPath,
	ClientDLL_ExpandFileName,
	PlayerInfo_ValueForKey,
	PlayerInfo_SetValueForKey,
	GetPlayerUniqueID,
	GetTrackerIDForPlayer,
	GetPlayerForTrackerID,
	hudServerCmdUnreliable,
	(pfnEngSrc_GetMousePos_t)SDL_GetMousePos,
	SDL_SetMousePos,
	SetMouseEnable,
	GetFirstCVarPtr,
	GetFirstCmdFunctionHandle,
	GetNextCmdFunctionHandle,
	GetCmdFunctionName,
	hudGetClientOldTime,
	hudGetServerGravityValue,
	hudGetModelByIndex,
	SetFilterMode,
	SetFilterColor,
	SetFilterBrightness,
	SequenceGet,
	SPR_DrawGeneric,
	SequencePickSentence,
	VGUI2_DrawStringClient,
	VGUI2_DrawStringReverseClient,
	LocalPlayerInfo_ValueForKey,
	VGUI2_Draw_Character,
	VGUI2_Draw_CharacterAdd,
	COM_GetApproxWavePlayLength,
	VguiWrap2_GetCareerUI,
	Cvar_Set,
	VGuiWrap2_IsInCareerMatch,
	hudPlaySoundVoiceByName,
	PrimeMusicStream,
	Sys_FloatTime,
	ProcessTutorMessageDecayBuffer,
	ConstructTutorMessageDecayBuffer,
	ResetTutorMessageDecayData,
	hudPlaySoundByNameAtPitch,
	Draw_FillRGBABlend,
	GetGameAppID,
	GetAliasesList,
	VguiWrap2_GetMouseDelta,
	hudFilteredClientCmd
};
cldll_func_t cl_funcs;
cldll_func_dst_t g_cldstAddrs = k_cldstNull;

// Recorded at file scope and discarded by the optimizer.
static int iDataSize = 4;
static byte *pData = NULL;

int g_nCompensator = 0;
char g_szfullClientName[512];
BlobFootprint_t g_blobfootprintClient;

cmdalias_t *GetAliasesList( void )
{
	return cmd_alias;
}

void ClientDLL_Init( void )
{
	char szDllName[512];

	snprintf( szDllName, sizeof( szDllName ), "cl_dlls/client.so" );
	if ( fClientLoaded )
		ClientDLL_Shutdown();
	COM_FixSlashes( szDllName );
	strcpy( g_szfullClientName, szDllName );
	COM_ExpandFilename( g_szfullClientName );
	COM_FixSlashes( g_szfullClientName );
	cls.fSecureClient = false;
	LoadSecureClient( g_szfullClientName );
	if ( !fClientLoaded )
		LoadInsecureClient( g_szfullClientName );

	HookServerMsg( "ScreenShake", V_ScreenShake );
	HookServerMsg( "ScreenFade", V_ScreenFade );
	cl_funcs.pInitFunc( &cl_enginefuncs, CLDLL_INTERFACE_VERSION );
	ClientDLL_ClientMoveInit( &g_clmove );
	CL_GetPlayerHulls();
}

int LoadSecureClient( char *pszDllName )
{
	cl_funcs.pInitFunc = (INITIALIZE_FUNC)&g_modfuncs;
	cl_funcs.pHudVidInitFunc = (HUD_VIDINIT_FUNC)&g_cldstAddrs;
	void *ret = NLoadBlobFile( pszDllName, &g_blobfootprintClient, &cl_funcs, true );
	if ( ret )
	{
		hClientDLL = ret;
		fClientLoaded = true;
	}
	return ret != NULL;
}



#define LINK_CLIENT( field, type, name ) \
	cl_funcs.field = (type)dlsym( hClientDLL, #name ); \
	if ( !cl_funcs.field ) Sys_Error( "could not link client.dll function " #name "\n" )

void LoadInsecureClient( char *pszFullPathClientDLLName )
{
	hClientDLL = FS_LoadLibrary( pszFullPathClientDLLName );
	if ( !hClientDLL )
		Sys_Error( "could not load library %s", pszFullPathClientDLLName );
	fClientLoaded = true;

	LINK_CLIENT( pInitFunc, INITIALIZE_FUNC, Initialize );
	LINK_CLIENT( pHudVidInitFunc, HUD_VIDINIT_FUNC, HUD_VidInit );
	LINK_CLIENT( pHudInitFunc, HUD_INIT_FUNC, HUD_Init );
	LINK_CLIENT( pHudRedrawFunc, HUD_REDRAW_FUNC, HUD_Redraw );
	LINK_CLIENT( pHudUpdateClientDataFunc, HUD_UPDATECLIENTDATA_FUNC, HUD_UpdateClientData );
	LINK_CLIENT( pHudResetFunc, HUD_RESET_FUNC, HUD_Reset );
	LINK_CLIENT( pClientMove, HUD_CLIENTMOVE_FUNC, HUD_PlayerMove );
	LINK_CLIENT( pClientMoveInit, HUD_CLIENTMOVEINIT_FUNC, HUD_PlayerMoveInit );
	LINK_CLIENT( pClientTextureType, HUD_TEXTURETYPE_FUNC, HUD_PlayerMoveTexture );
	LINK_CLIENT( pIN_ActivateMouse, HUD_IN_ACTIVATEMOUSE_FUNC, IN_ActivateMouse );
	LINK_CLIENT( pIN_DeactivateMouse, HUD_IN_DEACTIVATEMOUSE_FUNC, IN_DeactivateMouse );
	LINK_CLIENT( pIN_MouseEvent, HUD_IN_MOUSEEVENT_FUNC, IN_MouseEvent );
	LINK_CLIENT( pIN_ClearStates, HUD_IN_CLEARSTATES_FUNC, IN_ClearStates );
	LINK_CLIENT( pIN_Accumulate, HUD_IN_ACCUMULATE_FUNC, IN_Accumulate );
	LINK_CLIENT( pCL_CreateMove, HUD_CL_CREATEMOVE_FUNC, CL_CreateMove );
	LINK_CLIENT( pCL_IsThirdPerson, HUD_CL_ISTHIRDPERSON_FUNC, CL_IsThirdPerson );
	LINK_CLIENT( pCL_GetCameraOffsets, HUD_CL_GETCAMERAOFFSETS_FUNC, CL_CameraOffset );
	LINK_CLIENT( pCamThink, HUD_CAMTHINK_FUNC, CAM_Think );
	LINK_CLIENT( pFindKey, HUD_KB_FIND_FUNC, KB_Find );
	LINK_CLIENT( pCalcRefdef, HUD_CALCREF_FUNC, V_CalcRefdef );
	LINK_CLIENT( pAddEntity, HUD_ADDENTITY_FUNC, HUD_AddEntity );
	LINK_CLIENT( pCreateEntities, HUD_CREATEENTITIES_FUNC, HUD_CreateEntities );
	LINK_CLIENT( pDrawNormalTriangles, HUD_DRAWNORMALTRIS_FUNC, HUD_DrawNormalTriangles );
	LINK_CLIENT( pDrawTransparentTriangles, HUD_DRAWTRANSTRIS_FUNC, HUD_DrawTransparentTriangles );
	LINK_CLIENT( pStudioEvent, HUD_STUDIOEVENT_FUNC, HUD_StudioEvent );
	LINK_CLIENT( pShutdown, HUD_SHUTDOWN_FUNC, HUD_Shutdown );
	LINK_CLIENT( pTxferLocalOverrides, HUD_TXFERLOCALOVERRIDES_FUNC, HUD_TxferLocalOverrides );
	LINK_CLIENT( pProcessPlayerState, HUD_PROCESSPLAYERSTATE_FUNC, HUD_ProcessPlayerState );
	LINK_CLIENT( pTxferPredictionData, HUD_TXFERPREDICTIONDATA_FUNC, HUD_TxferPredictionData );
	LINK_CLIENT( pReadDemoBuffer, HUD_DEMOREAD_FUNC, Demo_ReadBuffer );
	LINK_CLIENT( pConnectionlessPacket, HUD_CONNECTIONLESS_FUNC, HUD_ConnectionlessPacket );
	LINK_CLIENT( pGetHullBounds, HUD_GETHULLBOUNDS_FUNC, HUD_GetHullBounds );
	LINK_CLIENT( pHudFrame, HUD_FRAME_FUNC, HUD_Frame );
	LINK_CLIENT( pKeyEvent, HUD_KEY_EVENT_FUNC, HUD_Key_Event );
	LINK_CLIENT( pPostRunCmd, HUD_POSTRUNCMD_FUNC, HUD_PostRunCmd );
	LINK_CLIENT( pTempEntUpdate, HUD_TEMPENTUPDATE_FUNC, HUD_TempEntUpdate );
	LINK_CLIENT( pGetUserEntity, HUD_GETUSERENTITY_FUNC, HUD_GetUserEntity );
	cl_funcs.pVoiceStatus = (HUD_VOICESTATUS_FUNC)dlsym( hClientDLL, "HUD_VoiceStatus" );
	cl_funcs.pDirectorMessage = (HUD_DIRECTORMESSAGE_FUNC)dlsym( hClientDLL, "HUD_DirectorMessage" );
	cl_funcs.pStudioInterface = (HUD_STUDIO_INTERFACE_FUNC)dlsym( hClientDLL, "HUD_GetStudioModelInterface" );
	cl_funcs.pChatInputPosition = (HUD_CHATINPUTPOSITION_FUNC)dlsym( hClientDLL, "HUD_ChatInputPosition" );
	cl_funcs.pClientFactory = (CLIENTFACTORY)dlsym( hClientDLL, "ClientFactory" );
	cl_funcs.pGetPlayerTeam = (HUD_GETPLAYERTEAM)dlsym( hClientDLL, "HUD_GetPlayerTeam" );
}



#undef LINK_CLIENT

int NCallDummy( int ijump, int cnArg, ... )
{
	return 0;
}



cl_entity_t *ClientDLL_GetUserEntity( int index )
{
	if ( cl_funcs.pGetUserEntity )
		return cl_funcs.pGetUserEntity( index );
	return NULL;
}



void ClientDLL_VoiceStatus( int entindex, qboolean bTalking )
{
	if ( cl_funcs.pVoiceStatus )
		cl_funcs.pVoiceStatus( entindex, bTalking );
}



void ClientDLL_ChatInputPosition( int *x, int *y )
{
	if ( cl_funcs.pChatInputPosition )
		cl_funcs.pChatInputPosition( x, y );
}



void ClientDLL_TempEntUpdate(double ft, double ct, double grav, struct tempent_s **ppFreeTE, struct tempent_s **ppActiveTE, int (*addTEntity)(struct cl_entity_s *), void (*playTESound)(struct tempent_s *, float))
{
	if ( cl_funcs.pTempEntUpdate )
		cl_funcs.pTempEntUpdate( ft, ct, grav, ppFreeTE, ppActiveTE, addTEntity, playTESound );
}



void ClientDLL_DirectorMessage( int iSize, void *pbuf )
{
	if ( cl_funcs.pDirectorMessage )
		cl_funcs.pDirectorMessage( iSize, pbuf );
}



int ClientDLL_Key_Event( int down, int keynum, const char *pszCurrentBinding )
{
	if ( !VGui_Key_Event( down, keynum, pszCurrentBinding ) )
		return 0;
	if ( cl_funcs.pKeyEvent )
		return cl_funcs.pKeyEvent( down, keynum, pszCurrentBinding );
	return 1;
}



int ClientDLL_GetHullBounds( int hullnumber, float *mins, float *maxs )
{
	if ( cl_funcs.pGetHullBounds )
		return cl_funcs.pGetHullBounds( hullnumber, mins, maxs );
	return 0;
}



int ClientDLL_ConnectionlessPacket( const struct netadr_s *net_from, const char *args, char *response_buffer, int *response_buffer_size )
{
	if ( cl_funcs.pConnectionlessPacket )
		return cl_funcs.pConnectionlessPacket( net_from, args, response_buffer, response_buffer_size );
	return 0;
}



void ClientDLL_PostRunCmd( struct local_state_s *from, struct local_state_s *to, struct usercmd_s *cmd, int runfuncs, double time, unsigned int random_seed )
{
	if ( cl_funcs.pPostRunCmd )
		cl_funcs.pPostRunCmd( from, to, cmd, runfuncs, time, random_seed );
	else
	{
		extern cvar_t cl_lw;
		if ( cl_lw.value )
			Cvar_SetValue( "cl_lw", 0 );
	}
}



void ClientDLL_StudioEvent( const struct mstudioevent_s *event, const struct cl_entity_s *entity )
{
	if ( cl_funcs.pStudioEvent )
		cl_funcs.pStudioEvent( event, entity );
}



void ClientDLL_DrawNormalTriangles( void )
{
	if ( cl_funcs.pDrawNormalTriangles )
		cl_funcs.pDrawNormalTriangles();
	tri.RenderMode( kRenderNormal );
}



void ClientDLL_DrawTransparentTriangles( void )
{
	if ( cl_funcs.pDrawTransparentTriangles )
		cl_funcs.pDrawTransparentTriangles();
	tri.RenderMode( kRenderNormal );
}



void ClientDLL_CreateEntities( void )
{
	if ( cl_funcs.pCreateEntities )
		cl_funcs.pCreateEntities();
}



int ClientDLL_AddEntity( int type, struct cl_entity_s *ent )
{
	int i;

	if ( !cl_funcs.pAddEntity || !cl_funcs.pAddEntity( type, ent, ent->model ? ent->model->name : "" ) )
		return 0;

	if ( CL_IsSpectateOnly() && !CL_IsDevOverviewMode() &&
		type != ET_TEMPENTITY && type != ET_BEAM && ent->curstate.movetype != MOVETYPE_FOLLOW )
	{
		vec3_t mins, maxs;
		for ( i = 0; i < 3; ++i )
		{
			mins[i] = ent->model->mins[i] + ent->origin[i];
			maxs[i] = ent->model->maxs[i] + ent->origin[i];
		}
		if ( !PVSNode( cl.worldmodel->nodes, mins, maxs ) )
			return 0;
	}

	switch ( type )
	{
	case ET_BEAM:
		if ( cl_numbeamentities < 64 )
			cl_beamentities[cl_numbeamentities++] = ent;
		else
			return 0;
		break;
	default:
		if ( cl_numvisedicts < MAX_VISEDICTS )
			cl_visedicts[cl_numvisedicts++] = ent;
		else
			return 0;
		break;
	}
	return 1;
}



void ClientDLL_CalcRefdef( struct ref_params_s *pparams )
{
	if ( cl_funcs.pCalcRefdef )
		cl_funcs.pCalcRefdef( pparams );
}



void ClientDLL_CAM_Think( void )
{
	if ( cls.state > ca_disconnected && cl_funcs.pCamThink )
		cl_funcs.pCamThink();
}



struct kbutton_s *ClientDLL_FindKey( const char *name )
{
	if ( cl_funcs.pFindKey )
		return cl_funcs.pFindKey( name );
	return NULL;
}



void ClientDLL_GetCameraOffsets( float *ofs )
{
	if ( cl_funcs.pCL_GetCameraOffsets )
		cl_funcs.pCL_GetCameraOffsets( ofs );
}



int ClientDLL_IsThirdPerson( void )
{
	if ( cl_funcs.pCL_IsThirdPerson )
		return cl_funcs.pCL_IsThirdPerson();
	return 0;
}



void ClientDLL_CreateMove( float frametime, struct usercmd_s *cmd, int active )
{
	if ( !joy_supported || !joy_supported->value )
	{
		if ( joy_forwardsensitivity && joy_forwardsensitivity->value )
			Cvar_Set( "joyforwardsensitivity", "0" );
		if ( joy_sidesensitivity && joy_sidesensitivity->value )
			Cvar_Set( "joysidesensitivity", "0" );
		if ( joy_pitchsensitivity && joy_pitchsensitivity->value )
			Cvar_Set( "joypitchsensitivity", "0" );
		if ( joy_yawsensitivity && joy_yawsensitivity->value )
			Cvar_Set( "joyyawsensitivity", "0" );
	}
	if ( cl_funcs.pCL_CreateMove )
		cl_funcs.pCL_CreateMove( frametime, cmd, active );
}



void ClientDLL_ActivateMouse( void )
{
	if ( fClientLoaded && cl_funcs.pIN_ActivateMouse )
		cl_funcs.pIN_ActivateMouse();
}



void ClientDLL_DeactivateMouse( void )
{
	if ( fClientLoaded && cl_funcs.pIN_DeactivateMouse )
		cl_funcs.pIN_DeactivateMouse();
}



void ClientDLL_MouseEvent( int mstate )
{
	if ( fClientLoaded && cl_funcs.pIN_MouseEvent )
		cl_funcs.pIN_MouseEvent( mstate );
}



void ClientDLL_ClearStates( void )
{
	if ( fClientLoaded && cl_funcs.pIN_ClearStates )
		cl_funcs.pIN_ClearStates();
}



void ClientDLL_IN_Accumulate( void )
{
	if ( fClientLoaded && cl_funcs.pIN_Accumulate )
		cl_funcs.pIN_Accumulate();
}



void ClientDLL_ClientMoveInit( struct playermove_s *ppmove )
{
	if ( cl_funcs.pClientMoveInit )
		cl_funcs.pClientMoveInit( ppmove );
}



char ClientDLL_ClientTextureType( char *name )
{
	if ( cl_funcs.pClientTextureType )
		return cl_funcs.pClientTextureType( name );
	return 0;
}



void ClientDLL_MoveClient( struct playermove_s *ppmove )
{
	if ( cl_funcs.pClientMove )
		cl_funcs.pClientMove( ppmove, false );
}



void ClientDLL_Shutdown( void )
{
	Net_APIShutDown();
	SPR_Shutdown();
	if ( cl_funcs.pShutdown )
		cl_funcs.pShutdown();
	if ( cls.fSecureClient )
		FreeBlob( &g_blobfootprintClient );
	else
	{
		dlclose( hClientDLL );
		hClientDLL = NULL;
	}

	Q_memset( &cl_funcs, 0, sizeof( cl_funcs ) );
	Cvar_RemoveHudCvars();
	Cmd_RemoveHudCmds();
	CL_ShutDownUsrMessages();
	fClientLoaded = false;

	if ( hClientDLL )
		dlclose( hClientDLL );
	hClientDLL = NULL;
}

void ClientDLL_HudVidInit( void )
{
	if ( !cl_funcs.pHudVidInitFunc )
		Sys_Error( "../engine/cdll_int.c, line %d: could not link client DLL for HUD Vid initialization", 1107 );
	SPR_Init();
	cl_funcs.pHudVidInitFunc();
}

void ClientDLL_HudInit( void )
{
	if ( !cl_funcs.pHudInitFunc )
		Sys_Error( "../engine/cdll_int.c, line %d: could not link client DLL for HUD initialization", 1126 );
	cl_funcs.pHudInitFunc();
	ClientDLL_CheckStudioInterface( hClientDLL );

	cl_righthand = Cvar_FindVar( "cl_righthand" );
	joy_supported = Cvar_FindVar( "joysupported" );
	joy_forwardsensitivity = Cvar_FindVar( "joyforwardsensitivity" );
	joy_sidesensitivity = Cvar_FindVar( "joysidesensitivity" );
	joy_pitchsensitivity = Cvar_FindVar( "joypitchsensitivity" );
	joy_yawsensitivity = Cvar_FindVar( "joyyawsensitivity" );
}

void ClientDLL_HudRedraw( int intermission )
{
	if ( !VGuiWrap2_IsGameUIVisible() && cl_funcs.pHudRedrawFunc )
		cl_funcs.pHudRedrawFunc( cl.time, intermission );
}

void ClientDLL_Frame( double time )
{
	if ( fClientLoaded && cl_funcs.pHudFrame )
		cl_funcs.pHudFrame( time );
}

void ClientDLL_UpdateClientData( void )
{
	client_data_t cdat, oldcdat;
	if ( cls.state != ca_active || cls.demoplayback )
		return;

	Q_memset( &cdat, 0, sizeof( cdat ) );
	VectorCopy( cl.viewangles, cdat.viewangles );
	VectorCopy( cl_entities[cl.viewentity].origin, cdat.origin );
	cdat.fov = scr_fov_value;
	cdat.iWeaponBits = cl.weapons;
	if ( cls.demorecording )
		oldcdat = cdat;

	if ( cl_funcs.pHudUpdateClientDataFunc && cl_funcs.pHudUpdateClientDataFunc( &cdat, cl.time ) )
	{
		VectorCopy( cdat.viewangles, cl.viewangles );
		scr_fov_value = cdat.fov;
	}

	if ( cls.demorecording )
		CL_WriteDLLUpdate( &oldcdat );
}

void ClientDLL_DemoUpdateClientData( client_data_t *cdat )
{
	if ( cl_funcs.pHudUpdateClientDataFunc && cl_funcs.pHudUpdateClientDataFunc( cdat, cl.time ) && !cls.spectator )
	{
		VectorCopy( cdat->viewangles, cl.viewangles );
		scr_fov_value = cdat->fov;
	}
}

char *COM_ParseFile( char *data, char *token )
{
	RecEngCOM_ParseFile( data, token );
	char *return_data = COM_Parse( data );
	Q_strncpy( token, com_token, 1024 );
	return return_data;
}



void ClientDLL_TxferLocalOverrides( struct entity_state_s *state, const struct clientdata_s *client )
{
	if ( cl_funcs.pTxferLocalOverrides )
		cl_funcs.pTxferLocalOverrides( state, client );
}



void ClientDLL_ProcessPlayerState( struct entity_state_s *dst, const struct entity_state_s *src )
{
	if ( cl_funcs.pProcessPlayerState )
		cl_funcs.pProcessPlayerState( dst, src );
}



void ClientDLL_TxferPredictionData( struct entity_state_s *ps, const struct entity_state_s *pps, struct clientdata_s *pcd, const struct clientdata_s *ppcd, struct weapon_data_s *wd, const struct weapon_data_s *pwd )
{
	if ( cl_funcs.pTxferPredictionData )
		cl_funcs.pTxferPredictionData( ps, pps, pcd, ppcd, wd, pwd );
}



void ClientDLL_ReadDemoBuffer( int size, unsigned char *buffer )
{
	if ( cl_funcs.pReadDemoBuffer )
		cl_funcs.pReadDemoBuffer( size, buffer );
}



client_sprite_t *SPR_GetList( char *psz, int *piCount )
{
	int i;

	RecEngSPR_GetList( psz, piCount );
	char *pfile = (char *)COM_LoadFile( psz, 2, NULL );
	if ( !pfile )
		return NULL;
	pfile = COM_Parse( pfile );
	int iCount = atoi( com_token );
	if ( !iCount )
		return NULL;

	client_sprite_t *pret = calloc( sizeof( client_sprite_t ) * iCount, 1 );
	if ( !pret )
		return NULL;
	client_sprite_t *ps = pret;
	for ( i = 0; i < iCount; ++i, ++ps )
	{
		pfile = COM_Parse( pfile );
		Q_strncpy( ps->szName, com_token, sizeof( ps->szName ) - 1 );
		ps->szName[sizeof( ps->szName ) - 1] = 0;
		pfile = COM_Parse( pfile );
		ps->iRes = atoi( com_token );
		pfile = COM_Parse( pfile );
		Q_strncpy( ps->szSprite, com_token, sizeof( ps->szSprite ) - 1 );
		ps->szSprite[sizeof( ps->szSprite ) - 1] = 0;
		pfile = COM_Parse( pfile );
		ps->rc.left = atoi( com_token );
		pfile = COM_Parse( pfile );
		ps->rc.top = atoi( com_token );
		pfile = COM_Parse( pfile );
		ps->rc.right = atoi( com_token ) + ps->rc.left;
		pfile = COM_Parse( pfile );
		ps->rc.bottom = atoi( com_token ) + ps->rc.top;
	}
	if ( piCount )
		*piCount = iCount;
	return pret;
}

int hudCenterX( void )
{
	RecEnghudCenterX();
	return window_center_x;
}

int hudCenterY( void )
{
	RecEnghudCenterY();
	return window_center_y;
}

void hudGetViewAngles( float *va )
{
	RecEnghudGetViewAngles( va );
	VectorCopy( cl.viewangles, va );
}

void hudSetViewAngles( float *va )
{
	RecEnghudSetViewAngles( va );
	VectorCopy( va, cl.viewangles );
}

int hudGetMaxClients( void )
{
	RecEnghudGetMaxClients();
	return cl.maxclients;
}

const char *hudPhysInfo_ValueForKey( const char *key )
{
	RecEnghudPhysInfo_ValueForKey( key );
	return Info_ValueForKey( cls.physinfo, key );
}

const char *hudServerInfo_ValueForKey( const char *key )
{
	RecEnghudServerInfo_ValueForKey( key );
	return Info_ValueForKey( cl.serverinfo, key );
}



void hudGetMousePosition( int *mx, int *my )
{
	RecEnghudGetMousePosition( mx, my );
	SDL_GetMouseState( mx, my );
	if ( !VideoMode_IsWindowed() )
	{
		int wW, wT, vW, vT;
		SDL_GetWindowSize( (SDL_Window *)*pmainwindow, &wW, &wT );
		VideoMode_GetCurrentVideoMode( &vW, &vT, NULL );
		*mx = (float)vW / wW * *mx;
		*my = (float)vT / wT * *my;
		float fXCenterDelta = *mx - vW / 2;
		*mx += fXCenterDelta * ( GetXMouseAspectRatioAdjustment() - 1.0 );
		float fYCenterDelta = *my - vT / 2;
		*my += fYCenterDelta * ( GetYMouseAspectRatioAdjustment() - 1.0 );
	}
}

void SDL_GetMousePos( POINT *ppt )
{
	g_engdstAddrs.pfnGetMousePos( (struct tagPOINT **)&ppt );
	SDL_GetMouseState( &ppt->x, &ppt->y );
	if ( !VideoMode_IsWindowed() )
	{
		int wW, wT, vW, vT;
		SDL_GetWindowSize( (SDL_Window *)*pmainwindow, &wW, &wT );
		VideoMode_GetCurrentVideoMode( &vW, &vT, NULL );
		ppt->x = (float)vW / wW * ppt->x;
		ppt->y = (float)vT / wT * ppt->y;
		float fXCenterDelta = ppt->x - vW / 2;
		ppt->x += fXCenterDelta * ( GetXMouseAspectRatioAdjustment() - 1.0 );
		float fYCenterDelta = ppt->y - vT / 2;
		ppt->y += fYCenterDelta * ( GetYMouseAspectRatioAdjustment() - 1.0 );
	}
}

void SDL_SetMousePos( int x, int y )
{
	SDL_WarpMouseInWindow( (SDL_Window *)*pmainwindow, x, y );
}

int hudIsNoClipping( void )
{
	RecEnghudIsNoClipping();
	return cl.frames[cl.parsecountmod].playerstate[cl.playernum].movetype == MOVETYPE_NOCLIP;
}

struct cl_entity_s *hudGetLocalPlayer( void )
{
	RecEnghudGetLocalPlayer();
	return &cl_entities[cl.playernum + 1];
}

struct cl_entity_s *hudGetViewModel( void )
{
	RecEnghudGetViewModel();
	return &cl.viewent;
}

struct cl_entity_s *hudGetEntityByIndex( int idx )
{
	RecEnghudGetEntityByIndex( idx );
	if ( idx < 0 || idx >= cl.max_edicts )
		return NULL;
	return &cl_entities[idx];
}

float hudGetClientTime( void )
{
	RecEnghudGetClientTime();
	return cl.time;
}

float hudGetClientOldTime( void )
{
	return cl.oldtime;
}

float hudGetServerGravityValue( void )
{
	return sv_gravity.value;
}

struct model_s *hudGetModelByIndex( const int index )
{
	return CL_GetModelByIndex( index );
}

struct model_s *CL_LoadModel( const char *modelname, int *index )
{
	int i;

	RecEngCL_LoadModel( modelname, index );
	for ( i = 1; cl.model_precache[i]; ++i )
	{
		if ( !Q_stricmp( modelname, cl.model_precache[i]->name ) )
		{
			model_t *mod = CL_GetModelByIndex( i );
			if ( index )
				*index = i;
			return mod;
		}
	}
	if ( index )
		*index = -1;
	return NULL;
}

int CL_CreateVisibleEntity( int type, struct cl_entity_s *ent )
{
	int iret = 0;

	RecEngCL_CreateVisibleEntity( type, ent );
	switch ( type )
	{
	case ET_BEAM:
		if ( cl_numbeamentities < 64 )
		{
			cl_beamentities[cl_numbeamentities++] = ent;
			iret = 1;
		}
		break;
	default:
		if ( cl_numvisedicts < MAX_VISEDICTS )
		{
			cl_visedicts[cl_numvisedicts++] = ent;
			iret = 1;
		}
		break;
	}
	return iret;
}



const struct model_s *hudGetSpritePointer( HANDLE_SPRITE hSprite )
{
	RecEnghudGetSpritePointer( hSprite );
	return SPR_GetModelPointer( hSprite );
}

unsigned short hudPrecacheEvent( int type, const char *psz )
{
	int i;

	RecEnghudPrecacheEvent( type, psz );
	for ( i = 1; cl.event_precache[i].filename; ++i )
	{
		if ( !Q_stricmp( cl.event_precache[i].filename, psz ) )
			return i;
	}
	return 0;
}

void hudPlaybackEvent( int flags, const struct edict_s *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 )
{
	RecEnghudPlaybackEvent( flags, pInvoker, eventindex, delay, origin, angles, fparam1, fparam2, iparam1, iparam2, bparam1, bparam2 );
	if ( flags & FEV_SERVER )
		return;

	event_args_t eargs;
	Q_memset( &eargs, 0, sizeof( eargs ) );
	VectorCopy( origin, eargs.origin );
	VectorCopy( angles, eargs.angles );
	VectorCopy( cl.simvel, eargs.velocity );
	eargs.fparam1 = fparam1;
	eargs.fparam2 = fparam2;
	eargs.iparam1 = iparam1;
	eargs.iparam2 = iparam2;
	eargs.bparam1 = bparam1;
	eargs.bparam2 = bparam2;
	eargs.entindex = cl.playernum + 1;
	eargs.ducking = cl.usehull == 1;
	CL_QueueEvent( flags, eventindex, delay, &eargs );
	if ( cls.demorecording )
		CL_DemoEvent( flags, eventindex, delay, &eargs );
}

void hudWeaponAnim( int iAnim, int body )
{
	RecEnghudWeaponAnim( iAnim, body );
	cl.weaponstarttime = 0;
	cl.weaponsequence = iAnim;
	cl.viewent.curstate.body = body;
	if ( cls.demorecording )
		CL_DemoAnim( iAnim, body );
}

float hudGetClientMaxspeed( void )
{
	RecEnghudGetClientMaxspeed();
	return cl.maxspeed;
}

const char *hudGetGameDir( void )
{
	RecEnghudGetGameDir();
	return com_gamedir;
}

const char *hudGetLevelName( void )
{
	RecEnghudGetLevelName();
	return cls.state > ca_connecting ? cl.levelname : "";
}

void hudGetScreenFade( struct screenfade_s *fade )
{
	RecEnghudGetScreenFade( fade );
	*fade = cl.sf;
}

void hudSetScreenFade( struct screenfade_s *fade )
{
	RecEnghudSetScreenFade( fade );
	cl.sf = *fade;
}

void ClientDLL_CheckStudioInterface( HINSTANCE hClientDLL )
{
	R_ResetStudio();
	if ( !fClientLoaded )
		return;

	HUD_STUDIO_INTERFACE_FUNC studio_interface = (HUD_STUDIO_INTERFACE_FUNC)dlsym( hClientDLL, "HUD_GetStudioModelInterface" );
	if ( cl_funcs.pStudioInterface && !cl_funcs.pStudioInterface( STUDIO_INTERFACE_VERSION, &pStudioAPI, &engine_studio_api ) )
	{
		Con_DPrintf( "Couldn't get client .dll studio model rendering interface.  Version mismatch?\n" );
		R_ResetStudio();
	}
}

void COM_AddAppDirectoryToSearchPath( const char *pszBaseDir, const char *appName )
{
	RecEngCOM_AddAppDirectoryToSearchPath( pszBaseDir, appName );
	COM_AddAppDirectory( (char *)pszBaseDir, appName );
}

int ClientDLL_ExpandFileName( const char *fileName, char *nameOutBuffer, int nameOutBufferSize )
{
	char buf[512];
	RecEngClientDLL_ExpandFileName( fileName, nameOutBuffer, nameOutBufferSize );
	Q_strncpy( buf, fileName, sizeof( buf ) - 1 );
	buf[sizeof( buf ) - 1] = 0;
	if ( !COM_ExpandFilename( buf ) )
		return 0;
	COM_FixSlashes( buf );
	Q_strncpy( nameOutBuffer, buf, nameOutBufferSize );
	nameOutBuffer[nameOutBufferSize - 1] = 0;
	return 1;
}

const char *PlayerInfo_ValueForKey( int playerNum, const char *key )
{
	RecEngPlayerInfo_ValueForKey( playerNum, key );
	if ( playerNum > cl.maxclients || playerNum <= 0 )
		return NULL;
	if ( !cl.players[playerNum - 1].name || !cl.players[playerNum - 1].name[0] )
		return NULL;
	return Info_ValueForKey( cl.players[playerNum - 1].userinfo, key );
}

const char *LocalPlayerInfo_ValueForKey( const char *key )
{
	RecEngLocalPlayerInfo_ValueForKey( key );
	return Info_ValueForKey( cls.userinfo, key );
}

void PlayerInfo_SetValueForKey( const char *key, const char *value )
{
	if ( !strcmp( Info_ValueForKey( cls.userinfo, key ), value ) )
		return;
	RecEngPlayerInfo_SetValueForKey( key, value );
	Info_SetValueForStarKey( cls.userinfo, key, value, sizeof( cls.userinfo ) );
	if ( cls.state > ca_connecting )
	{
		MSG_WriteByte( &cls.netchan.message, clc_stringcmd );
		SZ_Print( &cls.netchan.message, va( "setinfo \"%s\" \"%s\"\n", key, value ) );
	}
}

qboolean GetPlayerUniqueID( int iPlayer, char *playerID )
{
	RecEngGetPlayerUniqueID( iPlayer, playerID );
	--iPlayer;
	if ( iPlayer < 0 || iPlayer >= cl.maxclients )
		return false;
	if ( !cl.players[iPlayer].userinfo[0] || !cl.players[iPlayer].name[0] )
		return false;
	memcpy( playerID, cl.players[iPlayer].hashedcdkey, sizeof( cl.players[iPlayer].hashedcdkey ) );
	return true;
}

int GetTrackerIDForPlayer( int playerSlot )
{
	RecEngGetTrackerIDForPlayer( playerSlot );
	return 0;
}

int GetPlayerForTrackerID( int trackerID )
{
	RecEngGetPlayerForTrackerID( trackerID );
	return 0;
}

struct cvar_s *GetFirstCVarPtr( void )
{
	return cvar_vars;
}

unsigned int GetFirstCmdFunctionHandle( void )
{
	return (unsigned int)Cmd_GetFirstCmd();
}

unsigned int GetNextCmdFunctionHandle( unsigned int cmdhandle )
{
	cmd_function_t *cmd = (cmd_function_t *)cmdhandle;
	return (unsigned int)cmd->next;
}

const char *GetCmdFunctionName( unsigned int cmdhandle )
{
	cmd_function_t *cmd = (cmd_function_t *)cmdhandle;
	return cmd->name;
}
