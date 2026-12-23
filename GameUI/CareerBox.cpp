#include "CareerBox.h"
#include "CareerBaseFrame.h"
#include "CareerGame.h"
#include "CareerProfile.h"
#include "CvarTextEntry.h"
#include "CvarToggleCheckButton.h"
#include "EngineInterface.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include "shared_util.h"
#include <stdio.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

CCareerBaseBox::CCareerBaseBox( Panel *parent, const char *panelName, bool loadResources )
	: Frame( parent, panelName, false, false )
{
	SetScheme( "CareerBoxScheme" );
	SetProportional( true );
	SetMoveable( false );
	SetSizeable( false );
	m_bgColor = Color( 0, 0, 0, 0 );
	m_pTopLeftPanel = new vgui2::CBitmapImagePanel( this, "TopLeftPanel", "gfx/career/round_corner_nw" );
	m_pTopRightPanel = new vgui2::CBitmapImagePanel( this, "TopRightPanel", "gfx/career/round_corner_ne" );
	m_pBottomLeftPanel = new vgui2::CBitmapImagePanel( this, "BottomLeftPanel", "gfx/career/round_corner_sw" );
	m_pBottomRightPanel = new vgui2::CBitmapImagePanel( this, "BottomRightPanel", "gfx/career/round_corner_se" );
	m_pTextLabel = new Label( this, "TextLabel", "" );
	m_pOkButton = new CCareerButton( this, "OkButton", "", "", false );
	m_pCancelButton = new CCareerButton( this, "CancelButton", "", "", false );
	m_pOkButton->SetVisible( false );
	m_buttons.PutElement( m_pOkButton );
	m_buttons.PutElement( m_pCancelButton );
	m_cancelFocus = false;
	if ( loadResources )
	{
		char *buf = new char[strlen( panelName ) + 14];
		strcpy( buf, "resource/" );
		strcat( buf, panelName );
		strcat( buf, ".res" );
		LoadControlSettings( buf, NULL );
		delete[] buf;
	}
}

void CCareerBaseBox::SetCancelButtonAsDefault()
{
	m_cancelFocus = true;
}

void CCareerBaseBox::SetLabelText( const wchar_t *text )
{
	m_pTextLabel->SetText( text );
}

void CCareerBaseBox::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	for ( int i = 0; i < m_buttons.GetCount(); ++i )
	{
		m_buttons[i]->SetArmedSound( "sound/UI/buttonrollover.wav" );
		m_buttons[i]->SetDepressedSound( "sound/UI/buttonclick.wav" );
		m_buttons[i]->SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	}
	m_bgColor = GetSchemeColor( "CareerBoxBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	int r, g, b, a;
	m_bgColor.GetColor( r, g, b, a );
	Color imageColor( 255, 255, 255, a );
	m_pTopLeftPanel->setImageColor( imageColor );
	m_pTopRightPanel->setImageColor( imageColor );
	m_pBottomLeftPanel->setImageColor( imageColor );
	m_pBottomRightPanel->setImageColor( imageColor );
	SetBorder( NULL );
}

void CCareerBaseBox::PerformLayout()
{
	Frame::PerformLayout();
	int x, y, w, h;
	GetBounds( x, y, w, h );
	int screenWide, screenTall;
	surface()->GetScreenSize( screenWide, screenTall );
	if ( x + w / 2 != screenWide / 2 )
	{
		SetPos( screenWide / 2 - w / 2, screenTall / 2 - h / 2 );
		GetBounds( x, y, w, h );
	}
	const int cornerSize = 10;
	m_pTopLeftPanel->SetBounds( 0, 0, cornerSize, cornerSize );
	m_pTopRightPanel->SetBounds( w - cornerSize, 0, cornerSize, cornerSize );
	m_pBottomLeftPanel->SetBounds( 0, h - cornerSize, cornerSize, cornerSize );
	m_pBottomRightPanel->SetBounds( w - cornerSize, h - cornerSize, cornerSize, cornerSize );
}

void CCareerBaseBox::PaintBackground()
{
	surface()->DrawSetColor( m_bgColor );
	int x1, x2, y1, y2;
	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomLeftPanel->GetPos( x2, y2 );
	y1 += m_pTopLeftPanel->GetTall();
	x2 += m_pBottomLeftPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2, y2 );
	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	x1 += m_pTopLeftPanel->GetWide();
	y2 += m_pBottomRightPanel->GetTall();
	surface()->DrawFilledRect( x1, y1, x2, y2 );
	m_pTopRightPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	y1 += m_pTopRightPanel->GetTall();
	x2 += m_pBottomRightPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2, y2 );
}

void CCareerBaseBox::ShowWindow()
{
	SetVisible( true );
	SetEnabled( true );
	MoveToFront();
	if ( m_pCancelButton->IsVisible() && m_cancelFocus )
		m_pCancelButton->RequestFocus( 0 );
	else if ( m_pOkButton->IsVisible() )
		m_pOkButton->RequestFocus( 0 );
	else
		RequestFocus( 0 );
	InvalidateLayout( false, false );
}

void CCareerBaseBox::DoModal()
{
	ShowWindow();
	input()->SetAppModalSurface( GetVPanel() );
}

void CCareerBaseBox::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
		OnCommand( "Cancel" );
	else if ( code == KEY_ENTER )
		Frame::OnKeyCodeTyped( KEY_SPACE );
	else
		Frame::OnKeyCodeTyped( code );
}

void CCareerBaseBox::OnCommand( const char *command )
{
	if ( stricmp( command, "close" ) )
		PostActionSignal( new KeyValues( "Command", "command", command ) );
	Frame::OnCommand( command );
	Close();
}

void CCareerBaseBox::AddButton( Button *button )
{
	m_buttons.PutElement( button );
}

CCareerQueryBox::CCareerQueryBox( const char *title, const char *labelText, const char *panelName, Panel *parent )
	: CCareerBaseBox( parent, panelName, true )
{
}

CCareerQueryBox::CCareerQueryBox( const wchar_t *title, const wchar_t *labelText, const char *panelName, Panel *parent )
	: CCareerBaseBox( parent, panelName, true )
{
}

CCareerQueryBox::~CCareerQueryBox()
{
}

CCareerDifficultyBox::CCareerDifficultyBox( const char *panelName, Panel *parent )
	: CCareerBaseBox( parent, panelName, false )
{
	CCareerButton *pDifficultyButton[4];
	pDifficultyButton[0] = new CCareerButton( this, "Difficulty0Button", "", "", false );
	pDifficultyButton[1] = new CCareerButton( this, "Difficulty1Button", "", "", false );
	pDifficultyButton[2] = new CCareerButton( this, "Difficulty2Button", "", "", false );
	pDifficultyButton[3] = new CCareerButton( this, "Difficulty3Button", "", "", false );
	m_pEnableTutorCheck = new CCvarToggleCheckButton( this, "Tutor", "#CStrike_Tutor_Enabled", "tutor_enable" );
	AddButton( pDifficultyButton[0] );
	AddButton( pDifficultyButton[1] );
	AddButton( pDifficultyButton[2] );
	AddButton( pDifficultyButton[3] );
	EditablePanel::LoadControlSettings( "resource/CareerBoxDifficulty.res", NULL );
	const char *profileName = engine->pfnGetCvarString( "name" );
	CCareerProfileData *pProfile = TheCareerGame->GetProfileForName( CCareerGame::GetSaveGamePlayerName( profileName ) );
	if ( profileName )
		SetLabelText( SharedWVarArgs( L"%hs", profileName ) );
	m_pFocusButton = pDifficultyButton[pProfile->lastDifficulty];
	const int BufLen = 64;
	char buf[BufLen];
	wchar_t constructedBuf[BufLen];
	for ( int i = 0; i < 4; ++i )
	{
		snprintf( buf, sizeof( buf ), "#Career_Difficulty%d", i );
		if ( pProfile && pProfile->difficulty[i].played )
		{
			wchar_t *continueStr = localize()->Find( "#Career_ContinueDifficulty" );
			wchar_t *diffStr = localize()->Find( buf );
			localize()->ConstructString( constructedBuf, sizeof( constructedBuf ), L"%s1 (%s2)", 2, diffStr, continueStr );
			pDifficultyButton[i]->SetText( constructedBuf );
		}
		else
			pDifficultyButton[i]->SetText( buf );
	}
	delete pProfile;
}

void CCareerDifficultyBox::OnCommand( const char *command )
{
	if ( strstr( command, "ChooseDifficulty" ) )
		m_pEnableTutorCheck->ApplyChanges();
	CCareerBaseBox::OnCommand( command );
}

CCareerDifficultyBox::~CCareerDifficultyBox()
{
}

void CCareerDifficultyBox::ShowWindow()
{
	SetVisible( true );
	SetEnabled( true );
	MoveToFront();
	m_pFocusButton->RequestFocus( 0 );
	InvalidateLayout( false, false );
}

CCareerNewProfileBox::CCareerNewProfileBox( const char *panelName, Panel *parent )
	: CCareerBaseBox( parent, panelName, false )
{
	m_pEntry = new CCvarTextEntry( this, "ProfileTextEntry", "name" );
	LoadControlSettings( "resource/CareerBoxNewProfile.res", NULL );
	m_pEntry->SetText( engine->pfnGetCvarString( "name" ) );
}

CCareerNewProfileBox::~CCareerNewProfileBox()
{
}

void CCareerNewProfileBox::ShowWindow()
{
	CCareerBaseBox::ShowWindow();
	m_pEntry->RequestFocus( 0 );
	InvalidateLayout( false, false );
}

void CCareerNewProfileBox::OnCommand( const char *command )
{
	if ( !stricmp( command, "Ok" ) )
	{
		m_pEntry->ApplyChanges( true );
		CCareerBaseBox::OnCommand( "CreateProfile" );
	}
	else
		CCareerBaseBox::OnCommand( command );
}

void CCareerNewProfileBox::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
		OnCommand( "Cancel" );
	else if ( code == KEY_ENTER )
		OnCommand( "Ok" );
	else
		CCareerBaseBox::OnKeyCodeTyped( code );
}
