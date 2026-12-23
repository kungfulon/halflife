#include "OptionsSubAdvanced.h"
#include "../common/compiler.h"
#include "ContentControlDialog.h"
#include "CvarToggleCheckButton.h"
#include "ModInfo.h"
#include "EngineInterface.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

void COptionsSubAdvanced::OnCommand( const char *command )
{
	if ( !stricmp( command, "ContentControl" ) )
	{
		if ( !m_pContentCheckButton->IsSelected() )
		{
			if ( !m_pContentControlDialog->IsPasswordEnabled() )
			{
				m_pContentControlDialog->ResetPassword();
				return;
			}
		}
		OnOpenContentControlDialog();
	}
	else Panel::OnCommand( command );
}

COptionsSubAdvanced::COptionsSubAdvanced( Panel *parent )
	: PropertyPage( parent, NULL, true )
{
	m_pContentCheckButton = new CheckButton( this, "ContentlockButton", "#GameUI_ContentLock" );
	m_pContentCheckButton->Button::SetCommand( "ContentControl" );
	m_pContentControlDialog = new CContentControlDialog( parent );
	m_pContentControlDialog->Panel::AddActionSignalTarget( this );
	int x, y, ww, wt, wide, tall;
	surface()->GetWorkspaceBounds( x, y, ww, wt );
	m_pContentControlDialog->GetSize( wide, tall );
	m_pContentControlDialog->SetPos( x + ( ww - wide ) / 2, y + ( wt - tall ) / 2 );
	m_pContentCheckButton->SetSelected( m_pContentControlDialog->IsPasswordEnabled() );
	int hdmodels, addons_folder, windowed;
	char renderer[128];
	gameuifuncs->GetCurrentRenderer( renderer, sizeof( renderer ), &windowed, &hdmodels, &addons_folder );
	m_pDetailTextures = new CCvarToggleCheckButton( this, "DetailTextures", "#GameUI_DetailTextures", "r_detailtextures" );
	m_pOriginalModels = new CheckButton( this, "OriginalModels", "#GameUI_OriginalModels" );
	if ( m_pOriginalModels ) m_pOriginalModels->CheckButton::SetSelected( !hdmodels );
	m_pAddonsFolder = new CheckButton( this, "AddonsFolder", "#GameUI_AddonsFolder" );
	m_pAddonsFolder->CheckButton::SetSelected( addons_folder != 0 );
	EditablePanel::LoadControlSettings( "Resource\\OptionsSubAdvanced.res", NULL );
	bool detailTexturesSupported = engine->pfnGetCvarFloat( "r_detailtexturessupported" ) > 0.0f;
	if ( !ModInfo().GetDetailedTexture() )
	{
		m_pDetailTextures->SetVisible( false );
	}
	else if ( !detailTexturesSupported ) m_pDetailTextures->SetEnabled( false );
}


COptionsSubAdvanced::~COptionsSubAdvanced() {}

void COptionsSubAdvanced::OnResetData()
{
	m_pContentControlDialog->ResetPassword();
	m_pContentCheckButton->SetSelected( m_pContentControlDialog->IsPasswordEnabled() );
	int hdmodels, addons_folder, windowed;
	char renderer[128];
	gameuifuncs->GetCurrentRenderer( renderer, sizeof( renderer ), &windowed, &hdmodels, &addons_folder );
	if ( m_pOriginalModels ) m_pOriginalModels->SetSelected( !hdmodels );
	m_pAddonsFolder->SetSelected( addons_folder != 0 );
	m_pDetailTextures->Reset();
}

void COptionsSubAdvanced::OnButtonChecked( KeyValues *data )
{
	int state = data->GetInt( "state", 0 );
	Panel *panel = (Panel *)data->GetPtr( "panel", NULL );
	int hdmodels, addons_folder, windowed;
	char renderer[128];
	gameuifuncs->GetCurrentRenderer( renderer, sizeof( renderer ), &windowed, &hdmodels, &addons_folder );
	if ( panel == m_pOriginalModels )
	{
		if ( state != ( hdmodels == 0 ) ) OnDataChanged();
	}
	else if ( panel == m_pAddonsFolder )
	{
		if ( state != addons_folder ) OnDataChanged();
	}
	else if ( panel == m_pDetailTextures ) OnDataChanged();
}

void COptionsSubAdvanced::OnDataChanged() { PostActionSignal( new KeyValues( "ApplyButtonEnable" ) ); }

void COptionsSubAdvanced::OnApplyChanges()
{
	m_pContentControlDialog->ApplyPassword();
	char szCmd[256];
	bool bRestart = false;
	int hdmodels, addons_folder, windowed;
	char renderer[128];
	gameuifuncs->GetCurrentRenderer( renderer, sizeof( renderer ), &windowed, &hdmodels, &addons_folder );
	if ( HLSDK_LIKELY( m_pOriginalModels != NULL ) )
	{
		bool checked = m_pOriginalModels->IsSelected();
		int newval = checked ? 0 : 1;
		if ( newval != hdmodels )
		{
			sprintf( szCmd, "_sethdmodels %d\n", newval );
			bRestart = true;
			engine->pfnClientCmd( szCmd );
		}
	}
	if ( m_pAddonsFolder )
	{
		bool checked = m_pAddonsFolder->IsSelected();
		if ( checked != ( addons_folder == 1 ) )
		{
			sprintf( szCmd, "_setaddons_folder %d\n", checked );
			bRestart = true;
			engine->pfnClientCmd( szCmd );
		}
	}
	if ( m_pDetailTextures ) m_pDetailTextures->ApplyChanges();
	if ( bRestart ) engine->pfnClientCmd( "_restart\n" );
}

void COptionsSubAdvanced::OnContentControlClose()
{
	m_pContentCheckButton->SetSelected( m_pContentControlDialog->IsPasswordEnabledInDialog() );
	bool enabled = m_pContentControlDialog->IsPasswordEnabled();
	if ( m_pContentControlDialog->IsPasswordEnabledInDialog() != enabled ) PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void COptionsSubAdvanced::OnOpenContentControlDialog() { m_pContentControlDialog->Activate(); }
