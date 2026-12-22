#ifndef HL_ENGINE_VGUI_INTWRAP2_H
#define HL_ENGINE_VGUI_INTWRAP2_H

enum EClientConnectProgress
{
	PROGRESS_CLIENT_SENDCONNECTPACKET = 1,
	PROGRESS_CLIENT_CONNECTCLIENT = 2,
	PROGRESS_CLIENT_PARSESERVERINFO = 3,
	PROGRESS_CLIENT_CHECKCRCS = 4,
	PROGRESS_CLIENT_LOADSECURITYMODULE = 5,
	PROGRESS_CLIENT_SENDRESOURCELISTBLOCK = 6,
	PROGRESS_CLIENT_PRECACHE_RESOURCES = 7,
	PROGRESS_CLIENT_REGISTERRESOURCES = 8,
	PROGRESS_CLIENT_PRECACHEBSPMODELS = 9,
	PROGRESS_CLIENT_BEGINUPLOAD = 10,
	PROGRESS_CLIENT_PARSEBASELINE = 11,
	PROGRESS_CLIENT_COMPLETE = 12,
};

enum EServerStartProgress
{
	PROGRESS_SERVER_CHECKAUTHENTICATIONTYPE = 1,
	PROGRESS_SERVER_SETUPMEMORY = 2,
	PROGRESS_SERVER_LOADWORLD = 3,
	PROGRESS_SERVER_CLIENTDLLCRCCHECK = 4,
	PROGRESS_SERVER_LOADSECURITYMODULE = 5,
	PROGRESS_SERVER_MAPCRCCHECK = 6,
	PROGRESS_SERVER_LOADENTITIES = 7,
	PROGRESS_SERVER_ACTIVATESERVER = 8,
	PROGRESS_SERVER_CREATEGENERICRESOURCES = 9,
	PROGRESS_SERVER_RUNPHYSICS = 10,
	PROGRESS_SERVER_MAPLOADCOMPLETE = 11,
	PROGRESS_SERVER_COMPLETE = 12,
};

#ifdef __cplusplus
extern "C" {
#endif

void StartLoadingProgressBar( const char *loadingType, int numProgressPoints );
void ContinueLoadingProgressBar( const char *loadingType, int progressPoint, float progressFraction );
void SetLoadingProgressBarStatusText( const char *statusText );

#ifdef HW_ENGINE
void VGuiWrap2_Startup( void );
void VGuiWrap2_Shutdown( void );
int VGuiWrap2_CallEngineSurfaceAppHandler( void *event, void *userData );
int VGuiWrap2_IsGameUIVisible( void );
int VGuiWrap2_UseVGUI1( void );
void *VGuiWrap2_GetPanel( void );
void VGuiWrap2_ReleaseMouse( void );
void VGuiWrap2_GetMouse( void );
void VGuiWrap2_SetVisible( int state );
int VGuiWrap2_GameUIKeyPressed( void );
int VGuiWrap2_Key_Event( int down, int keynum, const char *pszCurrentBinding );
void VGuiWrap2_Paint( void );
void VGuiWrap2_NotifyOfServerConnect( const char *game, int IP, int port );
void VGuiWrap2_NotifyOfServerDisconnect( void );
void VGuiWrap2_HideGameUI( void );
int VGuiWrap2_IsConsoleVisible( void );
void VGuiWrap2_ShowConsole( void );
void VGuiWrap2_ShowDemoPlayer( void );
void VGuiWrap2_HideConsole( void );
void VGuiWrap2_ClearConsole( void );
void VGuiWrap2_ConPrintf( const char *msg );
void VGuiWrap2_ConDPrintf( const char *msg );
void VGuiWrap2_LoadingStarted( const char *resourceType, const char *resourceName );
void VGuiWrap2_LoadingFinished( const char *resourceType, const char *resourceName );
void StopLoadingProgressBar( void );
void SetSecondaryProgressBar( float progress );
void SetSecondaryProgressBarText( const char *statusText );
void ValidateCDKey( int force, int inConnect );
void VGUI2_OnDisconnectFromServer( int eLoginFailure );
int VGuiWrap2_IsInCareerMatch( void );
void *VguiWrap2_GetCareerUI( void );
int VGuiWrap2_GetLocalizedStringLength( const char *label );
void RegisterTutorMessageShown( int mid );
int GetTimesTutorMessageShown( int mid );
void ProcessTutorMessageDecayBuffer( int *buffer, int bufferLength );
void ConstructTutorMessageDecayBuffer( int *buffer, int bufferLength );
void ResetTutorMessageDecayData( void );
void VguiWrap2_GetMouseDelta( int *x, int *y );
#endif

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VGUI_INTWRAP2_H
