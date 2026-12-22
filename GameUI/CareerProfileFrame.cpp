#include "CareerProfileFrame.h"
#include "CareerProfileButton.h"
#include "CareerBox.h"
#include "CareerProfile.h"
#include "CareerDefinitions.h"
#include "Taskbar.h"
#include "DottedLabel.h"
#include "EngineInterface.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/URLLabel.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include <wchar.h>
#include "shared_util.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

class MissionPackComboBox : public ComboBox
{
protected:
	CCareerProfileFrame *m_pParent;
public:
	MissionPackComboBox( CCareerProfileFrame *parent, const char *panelName, int numLines, bool allowEdit )
		: ComboBox( parent, panelName, numLines, allowEdit ), m_pParent( parent ) {}
protected:
	virtual void OnMenuItemSelected();
};

void MissionPackComboBox::OnMenuItemSelected()
{
	ComboBox::OnMenuItemSelected();
	KeyValues *userData = GetActiveItemUserData();
	const char *selectedCareerName = userData->GetString( "MissionPackName", "" );
	if ( !selectedCareerName || !TheCareerDefinitions->GetActiveCareerDefinition() || strcmp( selectedCareerName, TheCareerDefinitions->GetActiveCareerDefinition()->GetCareerName() ) )
		m_pParent->SelectMissionPack( selectedCareerName );
	m_pParent->QueueFocusUpdate( 5 );
}

CCareerProfileFrame::CCareerProfileFrame( Panel *parent ) : CCareerBaseFrame( parent, "CareerProfileFrame", false )
{
	SetHDProportional( HD_PROPORTIONAL_FORCE_DISABLED );
	CCareerGame::Create();
	SetScheme( scheme()->GetScheme( "CareerScheme" ) );
	SetCloseSound( "sound/UI/launch_dnmenu1.wav" );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_NewGame", true );
	m_pProfileSelectionBackground = new CDottedBgLabel( this, "ProfileSelectionBackground", "", 0, 0, 0 );
	m_pProfileSelectionBackground->SetTextInset( 2, 2 );
	m_pProfileList = new CCareerPanelListPanel( this, "ProfileListPanel", true );
	new vgui2::CBitmapImagePanel( this, "TitlePanel", "gfx/career/Logo_CSCZ_Big" );
	new vgui2::CBitmapImagePanel( this, "SelectProfilePanel", "gfx/career/hed_selectprofile" );
	m_buttons.PutElement( new CCareerButton( this, "Cancel", "#Career_Cancel", "gfx/career/icon_cancel", false ) );
	m_pNewButton = new CCareerButton( this, "NewProfile", "#Career_New", "", false );
	m_buttons.PutElement( m_pNewButton );
	m_pResumeButton = new CCareerButton( this, "ResumeProfile", "#Career_Resume", "", false );
	m_buttons.PutElement( m_pResumeButton );
	m_pDeleteButton = new CCareerButton( this, "DeleteProfile", "#Career_Delete", "", false );
	m_buttons.PutElement( m_pDeleteButton );
	m_pMissionPackBackground = new CDottedBgLabel( this, "MissionPackSelectBackground", "", 0, 0, 0 );
	m_pMissionPackBackground->SetTextInset( 2, 2 );
	m_pMissionPackAuthor = new Label( this, "LabelMissionPackAuthor", "" );
	m_pMissionPackDescription = new Label( this, "LabelMissionPackDescription", "" );
	m_pMissionPackURL = new URLLabel( this, "LabelMissionPackURL", "", "" );
	m_pMissionPackLogo = new vgui2::CBitmapImagePanel( this, "ImagePanelMissionPackLogo", "" );
	m_pMissionPackComboBox = new MissionPackComboBox( this, "ComboBoxMissionPack", TheCareerDefinitions->GetNumCareers(), false );
	LoadControlSettings( "resource/CareerProfileFrame.res", NULL );
	ShowPlayerName( false );
	ShowMissionPackName( false );
}

CCareerProfileFrame::~CCareerProfileFrame()
{
}

void CCareerProfileFrame::PerformLayout()
{
	CCareerBaseFrame::PerformLayout();
	PopulateMissionPacks();
}

void CCareerProfileFrame::Activate()
{
	CCareerBaseFrame::Activate();
	ShowPlayerName( false );
	ShowMissionPackName( false );
	const int BufLen = 64;
	char buf[BufLen];
	IImage *image[4][2];
	bool medals[4];
	for ( int i = 0; i < 4; ++i )
	{
		snprintf( buf, BufLen, "gfx/career/medals/Medal.0%d_Inactive", i + 1 );
		image[i][0] = scheme()->GetImage( buf, false );
		snprintf( buf, BufLen, "gfx/career/medals/Medal.0%d_Active", i + 1 );
		image[i][1] = scheme()->GetImage( buf, false );
	}
	PopulateMissionPacks();
	int numProfiles = PopulateProfiles();
	RestoreFocus();
	m_needFocus = 0;
	if ( !numProfiles )
		OnCommand( "NewProfile" );
}

void CCareerProfileFrame::RestoreFocus()
{
	if ( m_pResumeButton->IsEnabled() )
		m_pResumeButton->RequestFocus( 0 );
	else
		m_pNewButton->RequestFocus( 0 );
}

void CCareerProfileFrame::OnThink()
{
	CCareerBaseFrame::OnThink();
	if ( m_needFocus )
	{
		--m_needFocus;
		if ( !m_needFocus )
			RestoreFocus();
	}
}

int CCareerProfileFrame::PopulateProfiles()
{
	const int BufLen = 62;
	char buf[BufLen];
	CProfileButton *pButton;
	m_pProfileList->DeleteAllItems();
	m_profiles.RemoveAll();
	m_name[0] = 0;
	ProfileVector profiles = TheCareerGame->BuildProfileList();
	long latestProfile = 0;
	for ( ProfileVector::iterator it = profiles.begin(); it != profiles.end(); ++it )
	{
		CCareerProfileData *pProfile = *it;
		wchar_t wbuf[BufLen];
		localize()->ConvertANSIToUnicode( pProfile->name.c_str(), wbuf, sizeof( wbuf ) );
		pButton = new CProfileButton( this, "ProfileButton", wbuf, pProfile->medals );
		pButton->SetProfileName( pProfile->name.c_str() );
		snprintf( buf, BufLen, "SelectProfileAndFocus %s", pProfile->name.c_str() );
		pButton->SetCommand( buf );
		pButton->AddActionSignalTarget( this );
		m_pProfileList->AddItem( pButton );
		m_profiles.AddElement( pButton );
		if ( pProfile->filetime >= latestProfile )
		{
			latestProfile = pProfile->filetime;
			strncpy( m_name, pProfile->name.c_str(), sizeof( m_name ) );
			m_name[sizeof( m_name ) - 1] = 0;
		}
		delete pProfile;
	}
	UpdateSelectedProfile( m_name );
	if ( profiles.empty() )
	{
		m_pResumeButton->SetEnabled( false );
		m_pDeleteButton->SetEnabled( false );
	}
	else
	{
		m_pResumeButton->SetEnabled( true );
		m_pDeleteButton->SetEnabled( true );
	}
	m_pProfileList->SetSliderYOffset( 2 );
	return profiles.size();
}

void CCareerProfileFrame::ApplySchemeSettings( IScheme *pScheme )
{
	CCareerBaseFrame::ApplySchemeSettings( pScheme );
	m_pProfileSelectionBackground->SetBgColor( pScheme->GetColor( "ControlDarkBG", Color( 0, 0, 0, 0 ) ) );
	m_pMissionPackBackground->SetBgColor( pScheme->GetColor( "ControlDarkBG", Color( 0, 0, 0, 0 ) ) );
	m_pMissionPackURL->SetBgColor( Color( 0, 0, 0, 0 ) );
	m_pMissionPackURL->SetBorder( NULL );
	PopulateMissionPacks();
	m_pMissionPackURL->SetFgColor( pScheme->GetColor( "MissionPackURL", Color( 255, 255, 255, 255 ) ) );
	m_pMissionPackLogo->SetBorder( pScheme->GetBorder( "BrowserBorder" ) );
	SetBgColor( Color( 0, 0, 0, 0 ) );
}

void CCareerProfileFrame::ChooseDifficulty()
{
	CCareerDifficultyBox *box = new CCareerDifficultyBox( "CareerBoxDifficulty", this );
	box->AddActionSignalTarget( this );
	box->DoModal();
}

void CCareerProfileFrame::UpdateSelectedProfile( const char *profile )
{
	strncpy( m_name, profile, sizeof( m_name ) );
	m_name[sizeof( m_name ) - 1] = 0;
	for ( int i = 0; i < m_profiles.GetCount(); ++i )
	{
		CProfileButton *pProfileButton = m_profiles[i];
		if ( !strcmp( m_name, pProfileButton->GetProfileName() ) )
			pProfileButton->SetActive( true );
		else
			pProfileButton->SetActive( false );
	}
}

bool HandleDifficulty( CareerDifficultyType difficulty )
{
	CCareerGame::Create();
	TheCareerGame->Reset();
	if ( TheCareerGame->LoadProfile( difficulty ) )
	{
		g_pTaskbar->OnOpenResumeCareerGameDialog( difficulty );
		return true;
	}
	return false;
}

void CCareerProfileFrame::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "NewProfile" ) )
	{
		CCareerNewProfileBox *box = new CCareerNewProfileBox( "CareerBoxNewProfile", this );
		box->AddActionSignalTarget( this );
		box->DoModal();
		return;
	}
	if ( !strcasecmp( command, "CreateProfile" ) )
	{
		bool profileExists = false;
		ProfileVector profiles = TheCareerGame->BuildProfileList();
		for ( ProfileVector::iterator it = profiles.begin(); it != profiles.end(); ++it )
		{
			CCareerProfileData *pProfile = *it;
			if ( !strcasecmp( pProfile->name.c_str(), engine->pfnGetCvarString( "name" ) ) )
				profileExists = true;
		}
		if ( profileExists )
		{
			CCareerQueryBox *box = new CCareerQueryBox( "#Career_OverwriteConfirmationTitle",
				"#Career_OverwriteConfirmationText", "CareerBoxOverwrite", this );
			box->SetCancelButtonAsDefault();
			box->AddActionSignalTarget( this );
			box->DoModal();
		}
		else
		{
			TheCareerGame->CreateBlankProfile();
			PopulateProfiles();
			UpdateSelectedProfile( engine->pfnGetCvarString( "name" ) );
			ChooseDifficulty();
		}
		return;
	}
	if ( !strcasecmp( command, "ReallyCreateProfile" ) )
	{
		TheCareerGame->CreateBlankProfile();
		PopulateProfiles();
		UpdateSelectedProfile( engine->pfnGetCvarString( "name" ) );
		ChooseDifficulty();
		return;
	}
	if ( !strncmp( command, "SelectProfile ", 14 ) && strlen( command ) > 14 )
	{
		const char *profile = command + 14;
		UpdateSelectedProfile( profile );
		return;
	}
	if ( !strncmp( command, "SelectProfileAndFocus ", 22 ) && strlen( command ) > 22 )
	{
		const char *profile = command + 22;
		UpdateSelectedProfile( profile );
		RestoreFocus();
		return;
	}
	if ( !strcmp( command, "ResumeProfile" ) && m_name[0] )
	{
		engine->Cvar_Set( "name", m_name );
		ChooseDifficulty();
		return;
	}
	if ( !strcmp( command, "ResumeProfile" ) )
	{
		OnCommand( "NewProfile" );
		return;
	}
	if ( !strcmp( command, "DeleteProfile" ) && m_name[0] )
	{
		const int BufLen = 256;
		wchar_t wbuf[BufLen];
		wchar_t nameBuf[BufLen];
		localize()->ConvertANSIToUnicode( m_name, nameBuf, sizeof( nameBuf ) );
		localize()->ConstructString( wbuf, sizeof( wbuf ), localize()->Find( "#Career_DeleteProfileText" ), 1, nameBuf );
		CCareerQueryBox *box = new CCareerQueryBox( localize()->Find( "#Career_DeleteProfileTitle" ), wbuf, "CareerBoxDelete", this );
		box->SetCancelButtonAsDefault();
		box->SetLabelText( wbuf );
		box->AddActionSignalTarget( this );
		box->DoModal();
		return;
	}
	if ( !strcmp( command, "ReallyDeleteProfile" ) && m_name[0] )
	{
		TheCareerGame->DeleteProfile( m_name );
		m_name[0] = 0;
		PopulateProfiles();
		return;
	}
	if ( !strcmp( command, "ChooseDifficulty0" ) && m_name[0] )
	{
		engine->Cvar_SetValue( "cl_career_difficulty", 0.0f );
		if ( HandleDifficulty( CAREER_DIFFICULTY_EASY ) )
			Close();
		return;
	}
	if ( !strcmp( command, "ChooseDifficulty1" ) && m_name[0] )
	{
		engine->Cvar_SetValue( "cl_career_difficulty", 1.0f );
		if ( HandleDifficulty( CAREER_DIFFICULTY_NORMAL ) )
			Close();
		return;
	}
	if ( !strcmp( command, "ChooseDifficulty2" ) && m_name[0] )
	{
		engine->Cvar_SetValue( "cl_career_difficulty", 2.0f );
		if ( HandleDifficulty( CAREER_DIFFICULTY_HARD ) )
			Close();
		return;
	}
	if ( !strcmp( command, "ChooseDifficulty3" ) && m_name[0] )
	{
		engine->Cvar_SetValue( "cl_career_difficulty", 3.0f );
		if ( HandleDifficulty( CAREER_DIFFICULTY_EXPERT ) )
			Close();
		return;
	}
	Frame::OnCommand( command );
}

void CCareerProfileFrame::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
		OnCommand( "close" );
	else if ( code == KEY_ENTER )
		Frame::OnKeyCodeTyped( KEY_SPACE );
	else
		Frame::OnKeyCodeTyped( code );
}

void CCareerProfileFrame::PopulateMissionPacks()
{
	CareerDefinition *pActiveCareer = TheCareerDefinitions->GetActiveCareerDefinition();
	if ( !pActiveCareer )
		return;
	m_pMissionPackComboBox->DeleteAllItems();
	KeyValues *userData = new KeyValues( "UserData" );
	int activeRow = 0;
	for ( int i = 0; i < TheCareerDefinitions->GetNumCareers(); ++i )
	{
		CareerDefinition *pCareer = TheCareerDefinitions->GetCareer( i );
		userData->SetString( "MissionPackName", pCareer->GetCareerName() );
		const int BufLen = 128;
		wchar_t wbuf[BufLen] = L"";
		int len = BufLen;
		wchar_t *tmp = BufWPrintf( wbuf, len, L"  %S", pCareer->GetTitle() );
		m_pMissionPackComboBox->AddItem( wbuf, userData );
		if ( pCareer == pActiveCareer )
			activeRow = i;
	}
	userData->deleteThis();
	m_pMissionPackComboBox->ActivateItemByRow( activeRow );
	const int BufLen = 256;
	wchar_t wbuf[BufLen] = L"";
	wchar_t *authorFormatString = localize()->Find( "#Career_MissionPackAuthor" );
	if ( !authorFormatString )
		authorFormatString = L"%s1";
	localize()->ConstructString( wbuf, sizeof( wbuf ), authorFormatString, 1, pActiveCareer->GetAuthor() );
	m_pMissionPackAuthor->SetText( wbuf );
	m_pMissionPackDescription->SetText( pActiveCareer->GetDescription() );
	m_pMissionPackURL->SetText( pActiveCareer->GetURL() );
	m_pMissionPackURL->SetURL( pActiveCareer->GetURL() );
	char textureName[4096];
	snprintf( textureName, sizeof( textureName ), "MissionPacks/%s/thumbnail", pActiveCareer->GetCareerName() );
	m_pMissionPackLogo->setTexture( textureName, true );
	m_bgFade.SetFade( pActiveCareer->GetBgStartColor(), pActiveCareer->GetBgEndColor(), 25.0f, ColorFade::down );
}

void CCareerProfileFrame::SelectMissionPack( const char *missionPackName )
{
	TheCareerDefinitions->SetActiveCareerDefinition( missionPackName );
	PopulateMissionPacks();
	PopulateProfiles();
}
