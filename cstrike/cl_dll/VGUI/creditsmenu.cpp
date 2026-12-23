#include <stdio.h>
#include <string.h>
#include "../../../common/stricmp.h"
#include <cctype>
#include "hud.h"
#include "cl_util.h"
#include "creditsmenu.h"
#include "careermenus.h"
#include "GameUI_Interfaces.h"
#include "GameUI/ICareerUI.h"
#include "GameUI/IMusicManager.h"
#include "BaseUI/IBaseUI.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "FileSystem.h"

using namespace vgui2;

const int StyleLen = 64;
class CreditsLabel : public vgui2::Label
{
protected:
	char m_style[StyleLen];

public:
	CreditsLabel(vgui2::Panel *, const char *, const char *);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	void SetStyle(const char *);
};

CreditsLabel::CreditsLabel( Panel *parent, const char *panelName, const char *text )
	: Label( parent, panelName, text )
{
	strcpy( m_style, "Normal" );
}

void CreditsLabel::SetStyle( const char *style )
{
	snprintf( m_style, StyleLen, "%s", style );
}

void CreditsLabel::ApplySchemeSettings( IScheme *pScheme )
{
	Label::ApplySchemeSettings( pScheme );
	const int BufLen = 128;
	char buf[BufLen];
	snprintf( buf, BufLen, "Credits%sFG", m_style );
	SetFgColor( pScheme->GetColor( buf, Color( 255, 255, 255, 255 ) ) );
	snprintf( buf, BufLen, "Credits%sBG", m_style );
	SetBgColor( pScheme->GetColor( buf, Color( 0, 0, 0, 0 ) ) );
	SetBorder( NULL );
	snprintf( buf, BufLen, "Credits%s", m_style );
	SetFont( pScheme->GetFont( buf, true ) );
	SetContentAlignment( Label::a_center );
}

CCSCreditsMenu::CCSCreditsMenu( Panel *parent ) : Frame( parent, "Credits", false, false )
{
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		SetScheme( "CareerClientScheme" );
	else
		SetScheme( "ClientScheme" );
	SetProportional( true );

	int screenW, screenH;
	surface()->GetScreenSize( screenW, screenH );
	SetSize( screenW, screenH );
	m_panel = new Panel( this );
	SetMenuButtonVisible( false );
	SetMinimizeButtonVisible( false );
	SetCloseButtonVisible( false );
	SetTitle( "", false );
	Button *pButton = new Button( this, "Button", "" );
	pButton->SetBounds( 0, 0, screenW, screenH );
	pButton->SetPaintBackgroundEnabled( false );
	pButton->SetPaintBorderEnabled( false );
	pButton->MoveToFront();
	pButton->SetCommand( "Close" );
	pButton->AddActionSignalTarget( this );
	ReadCreditsFile();
}

CCSCreditsMenu::~CCSCreditsMenu()
{
}

void CCSCreditsMenu::ReadCreditsFile()
{
	FileHandle_t file = filesystem()->Open( "credits.txt", "r", NULL );
	if ( !file )
		return;

	char line[256];
	// The original expects a style directive before the first label.
	char style[StyleLen];
	int i = 1;
	while ( filesystem()->ReadLine( line, sizeof( line ) - 1, file ) )
	{
		char labelName[32];
		sprintf( labelName, "CreditsLine%d", i );
		char *end = line + strlen( line ) - 1;
		while ( end > line && end && !std::isprint( *end ) )
		{
			*end = 0;
			--end;
		}

		if ( !strnicmp( line, "@STYLE ", 6 ) && strlen( line ) > 7 )
			snprintf( style, StyleLen, "%s", line + 7 );
		else
		{
			if ( line[0] == '\n' || line[0] == '\r' )
				line[0] = 0;
			CreditsLabel *label = new CreditsLabel( m_panel, labelName, line );
			label->SetStyle( style );
			label->SetParent( m_panel );
			m_labelVector.push_back( label );
			++i;
		}
	}
	filesystem()->Close( file );
}

void CCSCreditsMenu::PerformLayout()
{
	int screenWidth, screenHeight;
	surface()->GetScreenSize( screenWidth, screenHeight );
	int currentHeight = 0;
	for ( LabelVectorIter it = m_labelVector.begin(); it != m_labelVector.end(); ++it )
	{
		Label *pLabel = *it;
		pLabel->SizeToContents();
		int labelWidth, labelHeight;
		pLabel->GetSize( labelWidth, labelHeight );
		currentHeight += 2;
		pLabel->SetPos( screenWidth / 2 - labelWidth / 2, currentHeight );
		currentHeight += labelHeight;
	}
	m_panel->SetSize( screenWidth, currentHeight );
	m_panel->SetVisible( gEngfuncs.GetAbsoluteTime() >= m_startTime );
}

void CCSCreditsMenu::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	SetBgColor( Color( 0, 0, 0, 255 ) );
}

void CCSCreditsMenu::Activate()
{
	Frame::Activate();
	if ( g_pMusicManager->IsPlayingTrack( TRACKTYPE_CREDITS ) )
		return;
	if ( g_pBaseUI )
		g_pBaseUI->HideGameUI();

	int screenWidth, screenHeight;
	surface()->GetScreenSize( screenWidth, screenHeight );
	m_panelSpeed = 0.1f;
	m_panelOffscreenStart = 0;
	m_startTime = gEngfuncs.GetAbsoluteTime() + 1.0;
	m_panelHideTime = 1.0f;
	g_pMusicManager->StartTrack( TRACKTYPE_CREDITS, true );
	gEngfuncs.pfnClientCmd( "setpause\n" );
	gViewPortInterface->CloseTutorTextWindow();
}

void CCSCreditsMenu::OnThink()
{
	int screenWidth, screenHeight;
	surface()->GetScreenSize( screenWidth, screenHeight );
	float elapsedTime = gEngfuncs.GetAbsoluteTime() - m_startTime;
	float elapsedPercent = elapsedTime * m_panelSpeed;

	int panelTop, panelLeft, panelWide, panelTall;
	m_panel->GetBounds( panelLeft, panelTop, panelWide, panelTall );
	panelTop = screenHeight - (int)( screenHeight * elapsedPercent );

	if ( m_panelOffscreenStart && m_panelOffscreenStart + m_panelHideTime < gEngfuncs.GetAbsoluteTime() )
	{
		g_pMusicManager->FadeOutTrack();
		if ( m_shouldDisconnect )
		{
			gEngfuncs.pfnClientCmd( "disconnect\n" );
			g_pCareerUI->OnMatchEndMenuClose( false );
		}
		else
			gEngfuncs.pfnClientCmd( "unpause\n" );
		Close();
	}
	if ( panelTall + panelTop < 0 && !m_panelOffscreenStart )
		m_panelOffscreenStart = gEngfuncs.GetAbsoluteTime();
	m_panel->SetPos( panelLeft, panelTop );
	InvalidateLayout( false, false );
}

void ShowCreditsMenu( bool disconnectAfter )
{
	if ( gViewPortInterface )
	{
		CCSCreditsMenu::SetDisconnect( disconnectAfter );
		gViewPortInterface->ShowVGUIMenu( MENU_CREDITS );
	}
}

bool CCSCreditsMenu::m_shouldDisconnect = false;

void CCSCreditsMenu::SetDisconnect( bool disconnectAfter )
{
	m_shouldDisconnect = disconnectAfter;
}

void CCSCreditsMenu::OnCommand( const char *command )
{
	float elapsedTime = gEngfuncs.GetAbsoluteTime() - m_startTime;
	if ( elapsedTime < 3.0f )
		return;
	g_pMusicManager->FadeOutTrack();
	if ( !stricmp( command, "close" ) )
	{
		if ( m_shouldDisconnect )
		{
			gEngfuncs.pfnClientCmd( "disconnect\n" );
			g_pCareerUI->OnMatchEndMenuClose( false );
		}
		else
			gEngfuncs.pfnClientCmd( "unpause\n" );
		Close();
		OnCommand( "CreditsDone" );
	}
	else
		Frame::OnCommand( command );
}
