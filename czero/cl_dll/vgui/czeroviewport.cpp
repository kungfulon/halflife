#include "hud.h"
#include "czeroviewport.h"
#include "vgui_worldmap.h"

ICzeroViewPort *gCzeroViewPortInterface;

CZEROViewPort::CZEROViewPort()
{
	gCzeroViewPortInterface = this;
}

CZEROViewPort::~CZEROViewPort()
{
}

void CZEROViewPort::Initialize( CreateInterfaceFn *factories, int count )
{
	TeamFortressViewport::Initialize( factories, count );
}

void CZEROViewPort::Start()
{
	TeamFortressViewport::Start();
	m_pWorldMap = new CWorldMap( NULL );
}

void CZEROViewPort::OnLevelChange()
{
	TeamFortressViewport::OnLevelChange();
	HideWorldMap();
}

void CZEROViewPort::UnlockMission( const char *mapName )
{
	if ( m_pWorldMap )
		m_pWorldMap->UnlockMission( mapName );
}

void CZEROViewPort::LockMission( const char *mapName )
{
	if ( m_pWorldMap )
		m_pWorldMap->LockMission( mapName );
}

void CZEROViewPort::CurrentMission( const char *mapName )
{
	if ( m_pWorldMap )
		m_pWorldMap->CurrentMission( mapName );
}

void CZEROViewPort::SetParent( vgui2::VPANEL parent )
{
	TeamFortressViewport::SetParent( parent );
	if ( m_pWorldMap )
		m_pWorldMap->SetParent( parent );
}

int CZEROViewPort::KeyInput( int down, int keynum, const char *pszCurrentBinding )
{
	return 1;
}

void CZEROViewPort::UpdateSpectatorPanel()
{
}

void CZEROViewPort::ShowWorldMap()
{
	if ( m_pWorldMap )
		m_pWorldMap->Open();
}

void CZEROViewPort::ActivateClientUI()
{
	TeamFortressViewport::ActivateClientUI();
	if ( IsWorldMapVisible() )
		gEngfuncs.pfnClientCmd( "setpause\n" );
}

bool CZEROViewPort::IsWorldMapVisible()
{
	if ( m_pWorldMap )
		return m_pWorldMap->IsVisible();
	return false;
}

void CZEROViewPort::HideWorldMap()
{
	if ( m_pWorldMap )
	{
		m_pWorldMap->SetVisible( false );
		gEngfuncs.pfnClientCmd( "unpause\n" );
	}
}

EXPOSE_SINGLE_INTERFACE( CZEROViewPort, IClientVGUI, "VClientVGUI001" );
