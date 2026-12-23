#include "LoadingDialog.h"
#include "EngineInterface.h"
#include "GameUI_Interface.h"
#include "CareerGame.h"
#include "ModInfo.h"
#include "BitmapImagePanel.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/ProgressBar.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/RichText.h"
#include "vgui_controls/PHandle.h"
#include "vgui/ILocalize.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include <stdio.h>
#include <string.h>
#include "../common/stricmp.h"
#include <wchar.h>

using namespace vgui2;

class CareerRichText : public RichText
{
public:
	CareerRichText( Panel *parent, const char *panelName ) : RichText( parent, panelName, true )
	{
		m_fontHeight = 0;
		m_addedScrollbar = false;
	}
	virtual ~CareerRichText() {}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		RichText::ApplySchemeSettings( pScheme );
		HFont font = pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() );
		m_fontHeight = surface()->GetFontTall( font );
		m_addedScrollbar = false;
	}
	bool IsFullHeight()
	{
		int wide, tall;
		GetSize( wide, tall );
		int numLines = GetNumLines();
		int fullTall = ( m_fontHeight + 1 ) * numLines + 3;
		return fullTall > tall;
	}
	virtual void PerformLayout()
	{
		RichText::PerformLayout();
		if ( IsFullHeight() && !m_addedScrollbar )
		{
			SetVerticalScrollbar( true );
			m_addedScrollbar = true;
			InsertString( L"" );
		}
	}

private:
	int m_fontHeight;
	bool m_addedScrollbar;
};




CLoadingDialog::CLoadingDialog( Panel *parent ) : Frame( parent, "LoadingDialog", true, true )
{
	SetHDProportional( true );
	SetSize( GetProportionalScaledValue( 416 ), GetProportionalScaledValue( 100 ) );
	SetTitle( "#GameUI_Loading", true );
	m_bShowingSecondaryProgress = false;
	m_flSecondaryProgress = 0.0f;
	m_flLastSecondaryProgressUpdateTime = 0.0f;
	m_flSecondaryProgressStartTime = 0.0f;
	m_isCareerLoadingDialog = false;
	m_switchTime = 0.0f;
	m_flProgress = 0.0f;
	m_isHttpDownloadDialog = false;
	m_bShowingVACInfo = false;
	m_bShowingVACError = false;
	m_szUserName[0] = 0;
	m_pCareerMapImagePanel = NULL;
	m_pProgress = new ProgressBar( this, "Progress" );
	m_pProgress2 = new ProgressBar( this, "Progress2" );
	m_pInfoLabel = new Label( this, "InfoLabel", "" );
	m_pCancelButton = new Button( this, "CancelButton", "#GameUI_Cancel" );
	m_pTimeRemainingLabel = new Label( this, "TimeRemainingLabel", "" );
	m_pCancelButton->SetCommand( "Cancel" );
	m_pCareerMapDescLabel = NULL;
	m_pInfoLabel->SetBounds( GetProportionalScaledValue( 20 ), GetProportionalScaledValue( 32 ),
		GetProportionalScaledValue( 392 ), GetProportionalScaledValue( 24 ) );
	m_pProgress->SetBounds( GetProportionalScaledValue( 20 ), GetProportionalScaledValue( 64 ),
		GetProportionalScaledValue( 300 ), GetProportionalScaledValue( 24 ) );
	m_pCancelButton->SetBounds( GetProportionalScaledValue( 330 ), GetProportionalScaledValue( 64 ),
		GetProportionalScaledValue( 72 ), GetProportionalScaledValue( 24 ) );
	m_pInfoLabel->SetTextColorState( Label::CS_DULL );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );
	SetCloseButtonVisible( false );
	SetSizeable( false );
	SetMoveable( false );
	m_pProgress2->SetVisible( false );
	if ( TheCareerGame && TheCareerGame->IsPlayingMatch() )
	{
		m_pCareerMapDescLabel = new CareerRichText( this, "CareerInfo" );
		m_isCareerLoadingDialog = true;
		char buf[128];
		buf[127] = 0;
		sprintf( buf, "gfx/thumbnails/maps/%s", TheCareerGame->GetLastMap() );
		m_pCareerMapImagePanel = new ::CBitmapImagePanel( this, "CareerMapImage", NULL );
		m_pCareerMapImagePanel->AddActionSignalTarget( this );
		m_pCareerMapImagePanel->setTexture( buf );
		m_pCareerMapLabel = new Label( this, "CareerMapTitle", "" );
		snprintf( buf, sizeof( buf ), "#Career_Map_%s", TheCareerGame->GetLastMap() );
		buf[127] = 0;
		if ( !localize()->Find( buf ) )
			snprintf( buf, sizeof( buf ), "%s", TheCareerGame->GetLastMap() );
		m_pCareerMapLabel->SetText( buf );
		m_pCareerScenarioInfo = new Label( this, "CareerScenarioInfo", "" );
		if ( TheCareerGame->PlayAsCT() )
		{
			if ( !strncmp( "de_", TheCareerGame->GetLastMap(), 3 ) )
				m_pCareerScenarioInfo->SetText( "#Career_BombDefusalCT" );
			else
				m_pCareerScenarioInfo->SetText( "#Career_HostageRescueCT" );
		}
		else
		{
			if ( !strncmp( "de_", TheCareerGame->GetLastMap(), 3 ) )
				m_pCareerScenarioInfo->SetText( "#Career_BombDefusalT" );
			else
				m_pCareerScenarioInfo->SetText( "#Career_HostageRescueT" );
		}
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		Color normalColor = pScheme->GetColor( "ControlText", Color( 255, 255, 255, 255 ) );
		Color friendlyFireColor = pScheme->GetColor( "BrightControlText", Color( 255, 242, 0, 255 ) );
		ShowCareerMapDescription( m_pCareerMapDescLabel, TheCareerGame->GetLastMapPtr(), normalColor, friendlyFireColor );
		LoadControlSettings( "Resource/CareerLoadingDialog.res", NULL );
		m_pCareerMapDescLabel->SetVerticalScrollbar( false );
	}
	else if ( engine->CheckParm( "-steam", NULL ) || engine->CheckParm( "-showplatform", NULL ) )
	{
		if ( gameuifuncs->IsConnectedToVACSecureServer() )
		{
			LoadControlSettings( "Resource/LoadingDialogVAC.res", NULL );
			m_bShowingVACInfo = true;
		}
		else
		{
			LoadControlSettings( "Resource/LoadingDialog.res", NULL );
		}
	}
	else
	{
		if ( ModInfo().BShowSimpleLoadingDialog() )
			LoadControlSettings( "Resource/LoadingDialogNoBannerSingle.res", NULL );
		else
			LoadControlSettings( "Resource/LoadingDialogNoBanner.res", NULL );
	}
}

CLoadingDialog::~CLoadingDialog()
{
}

void CLoadingDialog::DisplayProgressBar( const char *resourceType, const char *resourceName )
{
	SetTitle( "#GameUI_Loading", true );
	surface()->RestrictPaintToSinglePanel( GetVPanel() );
	Frame::Activate();
	m_pProgress->SetVisible( true );
	if ( !ModInfo().BShowSimpleLoadingDialog() )
		m_pInfoLabel->SetVisible( true );
	m_pInfoLabel->SetText( "" );
	m_pCancelButton->SetText( "#GameUI_Cancel" );
	m_pCancelButton->SetCommand( "Cancel" );
}

void CLoadingDialog::SetupControlSettingsForErrorDisplay( const char *settingsFile )
{
	SetTitle( "#GameUI_Disconnected", true );
	LoadControlSettings( settingsFile, NULL );
	surface()->RestrictPaintToSinglePanel( GetVPanel() );
	Frame::Activate();
	m_pProgress->SetVisible( false );
	m_pInfoLabel->SetVisible( true );
	m_pCancelButton->SetText( "#GameUI_Close" );
	m_pCancelButton->SetCommand( "Close" );
	m_pInfoLabel->SetText( "" );
	m_pCancelButton->RequestFocus( 0 );
	if ( m_pCareerMapDescLabel )
	{
		m_pCareerMapDescLabel->SetVisible( false );
		m_pCareerMapDescLabel->SetVisible( false );
		m_pCareerMapLabel->SetVisible( false );
		m_pCareerScenarioInfo->SetVisible( false );
		m_pCareerMapImagePanel->SetVisible( false );
	}
}

void CLoadingDialog::DisplayGenericError( const char *failureReason, const char *extendedReason )
{
	if ( m_bShowingVACError )
	{
		m_bShowingVACError = false;
		return;
	}
	SetupControlSettingsForErrorDisplay( "Resource/LoadingDialogError.res" );
	if ( extendedReason && *extendedReason )
	{
		wchar_t compositeReason[256];
		wchar_t formatStr[256];
		wchar_t finalMsg[512];
		wchar_t *localized = NULL;
		if ( *extendedReason == '#' )
			localized = localize()->Find( extendedReason );
		if ( localized )
			wcsncpy( compositeReason, localized, 256 );
		else
			localize()->ConvertANSIToUnicode( extendedReason, compositeReason, sizeof( compositeReason ) );
		localized = NULL;
		if ( *failureReason == '#' )
			localized = localize()->Find( failureReason );
		if ( localized )
			wcsncpy( formatStr, localized, 256 );
		else
			localize()->ConvertANSIToUnicode( failureReason, formatStr, sizeof( formatStr ) );
		localize()->ConstructString( finalMsg, sizeof( finalMsg ), formatStr, 1, compositeReason );
		m_pInfoLabel->SetText( finalMsg );
	}
	else
	{
		m_pInfoLabel->SetText( failureReason );
	}
}

void CLoadingDialog::DisplayVACBannedError()
{
	SetupControlSettingsForErrorDisplay( "Resource/LoadingDialogErrorVACBanned.res" );
	SetTitle( "#VAC_ConnectionRefusedTitle", true );
	m_bShowingVACError = true;
}

void CLoadingDialog::DisplayNoSteamConnectionError()
{
	SetupControlSettingsForErrorDisplay( "Resource/LoadingDialogErrorNoSteamConnection.res" );
	m_bShowingVACError = true;
}

void CLoadingDialog::DisplaySteamConnectionError( const char *username, ESteamLoginFailure steamLoginFailure )
{
	switch ( steamLoginFailure )
	{
	case STEAMLOGINFAILURE_LOGGED_IN_ELSEWHERE:
		SetupControlSettingsForErrorDisplay( "Resource/LoadingDialogErrorLoggedInElsewhere.res" );
		break;
	case STEAMLOGINFAILURE_CONNECTIONLOST:
		SetupControlSettingsForErrorDisplay( "Resource/LoadingDialogConnectionLost.res" );
		break;
	case STEAMLOGINFAILURE_NOCONNECTION:
		SetupControlSettingsForErrorDisplay( "Resource/LoadingDialogErrorNoSteamConnection.res" );
		break;
	default:
		break;
	}
	m_bShowingVACError = true;
	m_pCancelButton->SetText( "#GameUI_Close" );
	m_pCancelButton->SetCommand( "close" );
	strncpy( m_szUserName, username, sizeof( m_szUserName ) );
	m_szUserName[63] = 0;
}

void CLoadingDialog::SetStatusText( const char *statusText )
{
	m_pInfoLabel->SetText( statusText );
}

void CLoadingDialog::SetProgressPoint( int progressPoint )
{
	if ( !m_bShowingVACInfo && gameuifuncs->IsConnectedToVACSecureServer() )
	{
		LoadControlSettings( "Resource/LoadingDialogVAC.res", NULL );
		m_bShowingVACInfo = true;
	}
	m_flProgress = (float)progressPoint / ( m_iRangeMax - m_iRangeMin );
	m_pProgress->SetProgress( m_flProgress );
}

void CLoadingDialog::SetProgressRange( int min, int max )
{
	m_iRangeMin = min;
	m_iRangeMax = max;
}

void CLoadingDialog::SetSecondaryProgress( float progress )
{
	if ( !m_bShowingSecondaryProgress && progress > 0.99f )
		return;
	if ( !m_bShowingSecondaryProgress )
	{
		if ( m_bShowingVACInfo || gameuifuncs->IsConnectedToVACSecureServer() )
		{
			LoadControlSettings( "Resource/LoadingDialogDualProgressVAC.res", NULL );
			m_bShowingVACInfo = true;
		}
		else
		{
			LoadControlSettings( "Resource/LoadingDialogDualProgress.res", NULL );
		}
		m_bShowingSecondaryProgress = true;
		m_pProgress->SetProgress( m_flProgress );
		m_pProgress2->SetVisible( true );
		m_flSecondaryProgressStartTime = system()->GetFrameTime();
	}
	if ( progress > m_flSecondaryProgress )
	{
		m_pProgress2->SetProgress( progress );
		m_flSecondaryProgress = progress;
		m_flLastSecondaryProgressUpdateTime = system()->GetFrameTime();
	}
	if ( m_flSecondaryProgress > progress )
	{
		m_pProgress2->SetProgress( progress );
		m_flSecondaryProgress = progress;
		m_flLastSecondaryProgressUpdateTime = system()->GetFrameTime();
		m_flSecondaryProgressStartTime = system()->GetFrameTime();
	}
}

void CLoadingDialog::SetSecondaryProgressText( const char *statusText )
{
	SetControlString( "SecondaryProgressLabel", statusText );
}

void CLoadingDialog::SwitchToHttpDownloadDialog( const char *url )
{
	m_isHttpDownloadDialog = true;
	LoadControlSettings( "Resource/LoadingDialog.res", NULL );
}

void CLoadingDialog::SwitchToPausedCareerDialog()
{
	if ( m_isCareerLoadingDialog )
	{
		m_switchTime = system()->GetFrameTime() + 1.5;
	}
	else
	{
		GameUI().FinishCareerLoad();
		Close();
	}
}

void CLoadingDialog::CompleteSwitchToPausedCareerDialog()
{
	if ( !m_isCareerLoadingDialog )
		return;
	m_switchTime = 0.0f;
	m_pCancelButton->SetText( "#Career_Start" );
	m_pCancelButton->SetCommand( "StartCareer" );
	int pX, pY, pW, pH;
	int bX, bY, bW, bH;
	int iX, iY, iW, iH;
	m_pCancelButton->GetBounds( bX, bY, bW, bH );
	m_pProgress->GetBounds( pX, pY, pW, pH );
	m_pInfoLabel->GetBounds( iX, iY, iW, iH );
	bX = GetWide() / 2 - bW;
	bY = iY + ( pY - iY + pH ) / 2 - bH / 2;
	m_pProgress->SetVisible( false );
	m_pInfoLabel->SetVisible( false );
	m_pCancelButton->SetBounds( bX, bY, 2 * bW, bH );
	m_pCancelButton->SetContentAlignment( Label::a_center );
	m_pCancelButton->RequestFocus( 0 );
}

void CLoadingDialog::OnThink()
{
	Panel::OnThink();
	if ( m_bShowingSecondaryProgress )
	{
		if ( m_flSecondaryProgress >= 1.0f )
		{
			m_pTimeRemainingLabel->SetText( "complete" );
		}
		else
		{
			wchar_t unicode[512];
			if ( ProgressBar::ConstructTimeRemainingString( unicode, sizeof( unicode ),
				m_flSecondaryProgressStartTime, system()->GetFrameTime(), m_flSecondaryProgress,
				m_flLastSecondaryProgressUpdateTime, true ) )
				m_pTimeRemainingLabel->SetText( unicode );
			else
				m_pTimeRemainingLabel->SetText( "" );
		}
	}
	if ( m_switchTime != 0.0f && m_switchTime < system()->GetFrameTime() )
		CompleteSwitchToPausedCareerDialog();
}

void CLoadingDialog::PerformLayout()
{
	MoveToCenterOfScreen();
	Frame::PerformLayout();
}

void CLoadingDialog::OnClose()
{
	surface()->RestrictPaintToSinglePanel( 0 );
	Frame::OnClose();
	MarkForDeletion();
}

void CLoadingDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "Cancel" ) )
	{
		if ( m_isHttpDownloadDialog )
		{
			engine->pfnClientCmd( "httpstop\n" );
		}
		else
		{
			if ( TheCareerGame && TheCareerGame->IsPlayingMatch() && !m_pProgress->IsVisible() )
				GameUI().FinishCareerLoad();
			engine->pfnClientCmd( "disconnect\n" );
		}
		Close();
	}
	else if ( !stricmp( command, "StartCareer" ) )
	{
		GameUI().FinishCareerLoad();
		Close();
	}
	else
	{
		Frame::OnCommand( command );
	}
}

void CLoadingDialog::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_ESCAPE )
		OnCommand( "Cancel" );
	else
		Frame::OnKeyCodePressed( code );
}

void CLoadingDialog::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	if ( m_pCareerMapImagePanel )
		m_pCareerMapImagePanel->SetBorder( pScheme->GetBorder( "InsetBorder" ) );
}

extern DHANDLE<CLoadingDialog> g_hLoadingDialog;

CLoadingDialog *LoadingDialog()
{
	return g_hLoadingDialog.Get();
}
