#include "OptionsDialog.h"
#include "OptionsSubAudio.h"
#include "OptionsSubVideo.h"
#include "OptionsSubMouse.h"
#include "OptionsSubKeyboard.h"
#include "OptionsSubVoice.h"
#include "OptionsSubAdvanced.h"
#include "OptionsSubMultiplayer.h"
#include "MultiplayerAdvancedDialog.h"
#include "ModInfo.h"
#include "Taskbar.h"
#include "vgui_controls/PropertySheet.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "../common/stricmp.h"

using namespace vgui2;

COptionsDialog::COptionsDialog( Panel *parent ) : PropertyDialog( parent, "OptionsDialog" )
{
	SetHDProportional( true );
	SetBounds( 0, 0, GetProportionalScaledValue( 522 ), GetProportionalScaledValue( 444 ) );
	SetCloseSound( "sound/UI/launch_dnmenu1.wav" );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_Options", true );
	if ( ModInfo().IsMultiplayerOnly() && !ModInfo().IsSinglePlayerOnly() )
		AddPage( new COptionsSubMultiplayer( this ), "#GameUI_Multiplayer" );
	AddPage( new COptionsSubAudio( this ), "#GameUI_Audio" );
	AddPage( new COptionsSubVideo( this ), "#GameUI_Video" );
	AddPage( new COptionsSubMouse( this ), "#GameUI_Mouse" );
	AddPage( new COptionsSubKeyboard( this ), "#GameUI_Keyboard" );
	if ( !ModInfo().IsSinglePlayerOnly() || !stricmp( ModInfo().GetGameDescription(), "Half-Life" ) )
		AddPage( new COptionsSubVoice( this ), "#GameUI_Voice" );
	AddPage( new COptionsSubAdvanced( this ), "#GameUI_Content" );
	if ( ModInfo().IsSinglePlayerOnly() && stricmp( ModInfo().GetGameDescription(), "Half-Life" ) )
		AddPage( new CMultiplayerAdvancedPage( this ), "#GameUI_AdvancedNoEllipsis" );
	if ( ( !ModInfo().IsMultiplayerOnly() && !ModInfo().IsSinglePlayerOnly() ) || !stricmp( ModInfo().GetGameDescription(), "Half-Life" ) )
		AddPage( new COptionsSubMultiplayer( this ), "#GameUI_Multiplayer" );
	SetApplyButtonVisible( true );
	GetPropertySheet()->SetTabWidth( GetProportionalScaledValue( 72 ) );
}

COptionsDialog::~COptionsDialog() {}

void COptionsDialog::SetTitle( const char *title, bool surfaceTitle )
{
	Frame::SetTitle( title, surfaceTitle );
	if ( g_pTaskbar )
	{
		wchar_t w_szTitle[1024];
		wchar_t *localized = localize()->Find( title );
		if ( !localized )
		{
			localize()->ConvertANSIToUnicode( title, w_szTitle, sizeof( w_szTitle ) );
			localized = w_szTitle;
		}
		g_pTaskbar->SetTitle( GetVPanel(), localized );
	}
}

void COptionsDialog::Activate()
{
	Frame::Activate();
	EnableApplyButton( false );
}

void COptionsDialog::Run()
{
	SetTitle( "#GameUI_Options", true );
	Activate();
}

void COptionsDialog::OnClose()
{
	Frame::OnClose();
	MarkForDeletion();
}
