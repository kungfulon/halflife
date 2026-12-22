#include "GameConsole.h"
#include "GameConsoleDialog.h"
#include "Taskbar.h"
#include "EngineInterface.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

class CLoadingDialog;
CLoadingDialog *LoadingDialog();

CGameConsole g_GameConsole;

CGameConsole::CGameConsole()
{
	m_bInitialized = false;
}

CGameConsole::~CGameConsole() {}

void CGameConsole::Initialize()
{
	m_pConsole = vgui2::SETUP_PANEL( new CGameConsoleDialog );
	m_pConsole->SetParent( g_pTaskbar->GetVPanel() );
	int swide, stall;
	vgui2::surface()->GetScreenSize( swide, stall );
	int offset = m_pConsole->GetProportionalScaledValue( 40 );
	int width = m_pConsole->GetProportionalScaledValue( 560 );
	int height;
	if ( getenv( "SteamDeck" ) )
		height = m_pConsole->GetProportionalScaledValue( 260 );
	else
		height = m_pConsole->GetProportionalScaledValue( 400 );
	m_pConsole->SetBounds( offset, offset,
		width < swide - 2 * offset ? width : swide - 2 * offset,
		height < stall - 2 * offset ? height : stall - 2 * offset );
	m_bInitialized = true;
	gEngfuncs.pfnAddCommand( "condump", OnCmdCondump );
}

void CGameConsole::Activate()
{
	if ( m_bInitialized && !LoadingDialog() )
	{
		vgui2::surface()->RestrictPaintToSinglePanel( 0 );
		m_pConsole->Activate();
	}
}

void CGameConsole::Hide()
{
	if ( m_bInitialized ) m_pConsole->Hide();
}

void CGameConsole::Clear()
{
	if ( m_bInitialized ) m_pConsole->Clear();
}

void CGameConsole::Printf( const char *format, ... )
{
	if ( !m_bInitialized ) return;
	char msg[4096];
	va_list va;
	va_start( va, format );
	vsnprintf( msg, sizeof( msg ), format, va );
	va_end( va );
	msg[sizeof( msg ) - 1] = 0;
	m_pConsole->Print( msg );
}

void CGameConsole::DPrintf( const char *format, ... )
{
	if ( !m_bInitialized ) return;
	char msg[4096];
	va_list va;
	va_start( va, format );
	vsnprintf( msg, sizeof( msg ), format, va );
	va_end( va );
	msg[sizeof( msg ) - 1] = 0;
	m_pConsole->DPrint( msg );
}

bool CGameConsole::IsConsoleVisible()
{
	return m_bInitialized && m_pConsole->IsVisible();
}

void CGameConsole::ActivateDelayed( float time )
{
	if ( m_bInitialized ) m_pConsole->PostMessage( m_pConsole, new KeyValues( "Activate" ), time );
}

void CGameConsole::SetParent( int parent )
{
	if ( m_bInitialized ) m_pConsole->SetParent( parent );
}

void CGameConsole::OnCmdCondump()
{
	g_GameConsole.m_pConsole->DumpConsoleTextToFile();
}

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CGameConsole, IGameConsole, "GameConsole003", g_GameConsole );
