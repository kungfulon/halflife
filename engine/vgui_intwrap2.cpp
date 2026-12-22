#include "SteamCommon.h"
#include <algorithm>
#include <SDL2/SDL_video.h>
#include <wchar.h>
#include "vgui2/BaseUISurface.h"
#include "BaseUI/IBaseUI.h"
#include "GameUI/IGameConsole.h"
#include "GameUI/IGameUI.h"
#include "iclientvgui.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"
#include "quakedef.h"
#include "port.h"
#include "ivideomode.h"
#include "vgui_intwrap.h"
#include "vgui_intwrap2.h"
#include "fogdefs.h"
#include "steamloginfailure.h"

class ICareerUI;
extern IGameUI *staticGameUIFuncs;
extern IGameConsole *staticGameConsole;
extern IClientVGUI *staticClient;
extern ICareerUI *staticCareerUI;
extern HWND *pmainwindow;
extern CreateInterfaceFn g_FileSystemFactory;
void ClearIOStates( void );

extern "C"
{
extern CareerStateType g_careerState;
extern cl_enginefunc_t cl_enginefuncs;
void SCR_UpdateScreen( void );
}

CUtlVector<char> g_TempConsoleBuffer( 0, 1024 );
static qboolean staticExclusiveInputShadow;
IBaseUI *staticUIFuncs;

void VGuiWrap2_Startup( void )
{
	if ( staticUIFuncs )
		return;

	CreateInterfaceFn factories[2];
	factories[0] = Sys_GetFactoryThis();
	factories[1] = g_FileSystemFactory;
	staticUIFuncs = (IBaseUI *)Sys_GetFactoryThis()( "BaseUI001", NULL );
	staticUIFuncs->Initialize( (BaseUIFactory::CreateInterfaceFn *)factories, 2 );
	staticUIFuncs->Start( &cl_enginefuncs, 7 );

	g_TempConsoleBuffer.AddToTail( '\0' );
	VGuiWrap2_ConPrintf( &g_TempConsoleBuffer[0] );
	g_TempConsoleBuffer.Purge();
}

void VGuiWrap2_Shutdown( void )
{
	if ( staticUIFuncs )
	{
		staticUIFuncs->Shutdown();
		staticUIFuncs = NULL;
	}
}

int VGuiWrap2_CallEngineSurfaceAppHandler( void *event, void *userData )
{
	if ( staticUIFuncs )
		staticUIFuncs->CallEngineSurfaceAppHandler( event, userData );
	return 0;
}

int VGuiWrap2_IsGameUIVisible( void )
{
	if ( staticGameUIFuncs )
		return staticGameUIFuncs->HasExclusiveInput();
	return 0;
}

int VGuiWrap2_UseVGUI1( void )
{
	if ( staticClient )
		return staticClient->UseVGUI1();
	return 1;
}

void *VGuiWrap2_GetPanel( void )
{
	return NULL;
}

void VGuiWrap2_ReleaseMouse( void )
{
}

void VGuiWrap2_GetMouse( void )
{
}

void VGuiWrap2_SetVisible( int state )
{
}

int VGuiWrap2_GameUIKeyPressed( void )
{
	if ( !staticGameUIFuncs )
		return 0;
	if ( staticGameUIFuncs->HasExclusiveInput() )
	{
		if ( cl.levelname[0] )
			staticUIFuncs->HideGameUI();
	}
	else
		staticUIFuncs->ActivateGameUI();
	return 1;
}

int VGuiWrap2_Key_Event( int down, int keynum, const char *pszCurrentBinding )
{
	if ( staticUIFuncs )
		return !staticUIFuncs->Key_Event( down, keynum, pszCurrentBinding );
	return 1;
}

void VGuiWrap2_Paint( void )
{
	if ( !staticGameUIFuncs )
		return;

	POINT pnt;
	RECT rect;
	pnt.x = 0;
	pnt.y = 0;
	rect.left = rect.top = 0;
	if ( VideoMode_IsWindowed() )
	{
		SDL_GetWindowPosition( (SDL_Window *)*pmainwindow, &pnt.x, &pnt.y );
		SDL_GetWindowSize( (SDL_Window *)*pmainwindow, &rect.right, &rect.bottom );
	}
	else
	{
		pnt.x = pnt.y = 0;
		VideoMode_GetCurrentVideoMode( &rect.right, &rect.bottom, NULL );
	}
	rect.right += rect.left;
	rect.bottom += rect.top;
	AllowFog( 0 );
	staticUIFuncs->Paint( pnt.x, pnt.y, rect.right, rect.bottom );
	if ( VGuiWrap2_UseVGUI1() )
	{
		qboolean excl = (qboolean)staticGameUIFuncs->HasExclusiveInput();
		if ( excl != staticExclusiveInputShadow )
		{
			if ( excl )
				VGuiWrap_ReleaseMouse();
			else
			{
				VGuiWrap_GetMouse();
				ClearIOStates();
			}
		}
		staticExclusiveInputShadow = excl;
	}
	AllowFog( 1 );
}

void VGuiWrap2_NotifyOfServerConnect( const char *game, int IP, int port )
{
	if ( staticGameUIFuncs )
	{
		gfExtendedError = false;
		gszDisconnectReason[0] = 0;
		gszExtendedDisconnectReason[0] = 0;
		StopLoadingProgressBar();
		staticGameUIFuncs->ConnectToServer( game, IP, port );
	}
}

void VGuiWrap2_NotifyOfServerDisconnect( void )
{
	if ( staticGameUIFuncs )
		staticGameUIFuncs->DisconnectFromServer();
}

void VGuiWrap2_HideGameUI( void )
{
	if ( staticUIFuncs )
		staticUIFuncs->HideGameUI();
}

int VGuiWrap2_IsConsoleVisible( void )
{
	if ( staticGameConsole )
		return staticGameConsole->IsConsoleVisible();
	return 0;
}

void VGuiWrap2_ShowConsole( void )
{
	if ( staticUIFuncs )
		staticUIFuncs->ActivateGameUI();
	if ( staticUIFuncs )
		staticUIFuncs->ShowConsole();
}

void VGuiWrap2_ShowDemoPlayer( void )
{
	if ( staticUIFuncs )
		staticUIFuncs->ActivateGameUI();
	if ( staticGameUIFuncs )
		staticGameUIFuncs->ActivateDemoUI();
}

void VGuiWrap2_HideConsole( void )
{
	if ( staticUIFuncs )
		staticUIFuncs->HideConsole();
}

void VGuiWrap2_ClearConsole( void )
{
	if ( staticGameConsole )
		staticGameConsole->Clear();
}

void VGuiWrap2_ConPrintf( const char *msg )
{
	if ( staticGameConsole )
		staticGameConsole->Printf( "%s", msg );
	else
	{
		int len = strlen( msg );
		int pos = g_TempConsoleBuffer.AddMultipleToTail( len );
		memcpy( g_TempConsoleBuffer.Base() + pos, msg, len );
	}
}

void VGuiWrap2_ConDPrintf( const char *msg )
{
	if ( staticGameConsole )
		staticGameConsole->DPrintf( "%s", msg );
	else
	{
		int len = strlen( msg );
		int pos = g_TempConsoleBuffer.AddMultipleToTail( len );
		memcpy( g_TempConsoleBuffer.Base() + pos, msg, len );
	}
}

void VGuiWrap2_LoadingStarted( const char *resourceType, const char *resourceName )
{
	if ( staticGameUIFuncs )
		staticGameUIFuncs->LoadingStarted( resourceType, resourceName );
}

void VGuiWrap2_LoadingFinished( const char *resourceType, const char *resourceName )
{
	if ( staticGameUIFuncs )
		staticGameUIFuncs->LoadingFinished( resourceType, resourceName );
}

void StartLoadingProgressBar( const char *loadingType, int numProgressPoints )
{
	if ( Host_IsSinglePlayerGame() )
		return;
	if ( staticUIFuncs )
		staticUIFuncs->ActivateGameUI();
	if ( staticGameUIFuncs )
	{
		staticGameUIFuncs->StartProgressBar( loadingType, numProgressPoints );
		SCR_UpdateScreen();
	}
}

void ContinueLoadingProgressBar( const char *loadingType, int progressPoint, float progressFraction )
{
	if ( staticGameUIFuncs )
	{
		if ( staticGameUIFuncs->ContinueProgressBar( progressPoint, progressFraction ) )
			SCR_UpdateScreen();
	}
}

void SetLoadingProgressBarStatusText( const char *statusText )
{
	if ( staticGameUIFuncs )
	{
		if ( staticGameUIFuncs->SetProgressBarStatusText( statusText ) )
			SCR_UpdateScreen();
	}
}

void StopLoadingProgressBar( void )
{
	if ( cls.state != ca_active && staticUIFuncs )
	{
		if ( staticClient )
		{
			staticClient->HideAllVGUIMenu();
		}
		staticUIFuncs->ActivateGameUI();
	}
	else if ( staticUIFuncs )
	{
		staticUIFuncs->HideGameUI();
	}
	if ( staticGameUIFuncs )
		staticGameUIFuncs->StopProgressBar( gfExtendedError != false, gszDisconnectReason, gszExtendedDisconnectReason );

	gfExtendedError = false;
	gszDisconnectReason[0] = 0;
	gszExtendedDisconnectReason[0] = 0;
}

void SetSecondaryProgressBar( float progress )
{
	if ( staticGameUIFuncs )
		staticGameUIFuncs->SetSecondaryProgressBar( progress );
}

void SetSecondaryProgressBarText( const char *statusText )
{
	if ( staticGameUIFuncs )
		staticGameUIFuncs->SetSecondaryProgressBarText( statusText );
}

void ValidateCDKey( int force, int inConnect )
{
	if ( staticGameUIFuncs )
		staticGameUIFuncs->ValidateCDKey( force != 0, inConnect != 0 );
}

void VGUI2_OnDisconnectFromServer( int eLoginFailure )
{
	static_assert( STEAMLOGINFAILURE_NONE == 0 && STEAMLOGINFAILURE_NOCONNECTION == 6,
		"Steam disconnect reason IDs" );
	if ( staticGameUIFuncs )
		staticGameUIFuncs->OnDisconnectFromServer( eLoginFailure, "" );
}

int VGuiWrap2_IsInCareerMatch( void )
{
	if ( staticCareerUI )
		return g_careerState;
	return CAREER_NONE;
}

void *VguiWrap2_GetCareerUI( void )
{
	return staticCareerUI;
}

int VGuiWrap2_GetLocalizedStringLength( const char *label )
{
	wchar_t *str;

	if ( label )
	{
		str = vgui2::localize()->Find( label );
		if ( str )
			return wcslen( str );
	}
	return 0;
}

static int s_tutorMessageDecayData[256];

void RegisterTutorMessageShown( int mid )
{
	if ( mid >= 0 && mid < 256 )
		s_tutorMessageDecayData[mid]++;
}

int GetTimesTutorMessageShown( int mid )
{
	if ( mid < 0 || mid >= 256 )
		return -1;
	return s_tutorMessageDecayData[mid];
}

void ProcessTutorMessageDecayBuffer( int *buffer, int bufferLength )
{
	ResetTutorMessageDecayData();
	int amountToCopy = std::min( bufferLength, 256 );
	if ( amountToCopy > 0 )
		memcpy( s_tutorMessageDecayData, buffer, amountToCopy * sizeof( int ) );
}

void ConstructTutorMessageDecayBuffer( int *buffer, int bufferLength )
{
	if ( !buffer )
		return;
	memset( buffer, 0, bufferLength * sizeof( int ) );
	int amountToCopy = std::min( 256, bufferLength );
	if ( amountToCopy > 0 )
		memcpy( buffer, s_tutorMessageDecayData, amountToCopy * sizeof( int ) );
}

void ResetTutorMessageDecayData( void )
{
	memset( s_tutorMessageDecayData, 0, sizeof( s_tutorMessageDecayData ) );
}

void VguiWrap2_GetMouseDelta( int *x, int *y )
{
	g_BaseUISurface.GetMouseDelta( x, y );
}
