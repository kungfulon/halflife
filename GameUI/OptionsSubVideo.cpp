#include "OptionsSubVideo.h"
#include "CvarSlider.h"
#include "CvarToggleCheckButton.h"
#include "EngineInterface.h"
#include "modes.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/CheckButton.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

inline bool IsWideScreen( int width, int height )
{
	if ( width * 3 == height * 4 )
	{
		return false;
	}
	return true;
}

COptionsSubVideo::COptionsSubVideo( Panel *parent )
	: PropertyPage( parent, NULL, true )
{
	memset( &m_OrigSettings, 0, sizeof( m_OrigSettings ) );
	memset( &m_CurrentSettings, 0, sizeof( m_CurrentSettings ) );
	m_pBrightnessSlider = new CCvarSlider( this, "Brightness", "#GameUI_Brightness", 0.0f, 2.0f, "brightness", false );
	m_pGammaSlider = new CCvarSlider( this, "Gamma", "#GameUI_Gamma", 1.0f, 3.0f, "gamma", false );
	GetVidSettings();
	m_pMode = new ComboBox( this, "Resolution", 6, false );
	m_pAspectRatio = new ComboBox( this, "AspectRatio", 2, false );
	m_pVsync = new CCvarToggleCheckButton( this, "Vsync", "#GameUI_VSync", "gl_vsync" );
	wchar_t *unicodeText = localize()->Find( "#GameUI_AspectNormal" );
	localize()->ConvertUnicodeToANSI( unicodeText, m_pszAspectName[0], sizeof( m_pszAspectName[0] ) );
	unicodeText = localize()->Find( "#GameUI_AspectWide" );
	localize()->ConvertUnicodeToANSI( unicodeText, m_pszAspectName[1], sizeof( m_pszAspectName[1] ) );
	int iNormalItemID = m_pAspectRatio->AddItem( m_pszAspectName[0], NULL );
	int iWideItemID = m_pAspectRatio->AddItem( m_pszAspectName[1], NULL );
	if ( IsWideScreen( m_CurrentSettings.w, m_CurrentSettings.h ) )
	{
		m_bStartWidescreen = true;
		m_pAspectRatio->ActivateItem( iWideItemID );
	}
	else
	{
		m_bStartWidescreen = false;
		m_pAspectRatio->ActivateItem( iNormalItemID );
	}
	unicodeText = localize()->Find( "#GameUI_Software" );
	localize()->ConvertUnicodeToANSI( unicodeText, m_pszRenderNames[0], sizeof( m_pszRenderNames[0] ) );
	unicodeText = localize()->Find( "#GameUI_OpenGL" );
	localize()->ConvertUnicodeToANSI( unicodeText, m_pszRenderNames[1], sizeof( m_pszRenderNames[1] ) );
	int nRenders = 2;
	m_pRenderer = new ComboBox( this, "Renderer", nRenders, false );
	int i;
	for ( i = 0; i < nRenders; i++ ) m_pRenderer->AddItem( m_pszRenderNames[i], NULL );
	SetCurrentRendererComboItem();
	m_pWindowed = new CheckButton( this, "Windowed", "#GameUI_Windowed" );
	m_pWindowed->CheckButton::SetSelected( m_CurrentSettings.windowed != 0 );
	m_pWidescreenFOV = new CCvarToggleCheckButton( this, "WidescreenFOV", "#GameUI_WidescreenFOV", "gl_widescreen_yfov" );
	m_pWidescreenFOV->Label::SetEnabled( false );
	m_pWidescreenFOV->SetVisible( false );
	m_pTextureFiltering = new CCvarToggleCheckButton( this, "TextureFiltering", "#GameUI_TextureFiltering", "r_prefertexturefiltering" );
	m_pUseShaders = new CCvarToggleCheckButton( this, "UseShaders", "#GameUI_UseShaders", "gl_use_shaders" );
	EditablePanel::LoadControlSettings( "Resource\\OptionsSubVideo.res", NULL );
	PrepareResolutionList( true );
}

void COptionsSubVideo::PrepareResolutionList( bool bDisallowBadResolutions )
{
	vmode_t *plist = NULL;
	int count = 0;
	bool bFoundWidescreen = false;
	int nItemsAdded = 0;
	gameuifuncs->GetVideoModes( &plist, &count );
	m_pMode->DeleteAllItems();
	char sz[256];
	m_pRenderer->GetText( sz, sizeof( sz ) );
	bool bSoftwareRenderer = !stricmp( sz, "software" );
	int selectedItemID = -1;
	for ( int i = 0; i < count; ++i, ++plist )
	{
		sprintf( sz, "%i x %i", plist->width, plist->height );
		if ( bDisallowBadResolutions && count > 1 )
		{
			if ( plist->width < 640 || plist->height < 480 ) continue;
			if ( bSoftwareRenderer && ( plist->width >= 1600 || plist->height >= 1200 ) ) continue;
		}
		int itemID = -1;
		if ( IsWideScreen( plist->width, plist->height ) )
		{
			bFoundWidescreen = true;
			if ( m_bStartWidescreen )
			{
				itemID = m_pMode->AddItem( sz, NULL );
				++nItemsAdded;
			}
		}
		else
		{
			if ( !m_bStartWidescreen )
			{
				itemID = m_pMode->AddItem( sz, NULL );
				++nItemsAdded;
			}
		}
		if ( plist->width == m_CurrentSettings.w && plist->height == m_CurrentSettings.h ) selectedItemID = itemID;
	}
	m_pAspectRatio->SetEnabled( bFoundWidescreen );
	if ( selectedItemID != -1 )
		m_pMode->ActivateItem( selectedItemID );
	else
		m_pMode->ActivateItem( 0 );
	if ( nItemsAdded == 0 && count != 0 )
	{
		m_bStartWidescreen = !m_bStartWidescreen;
		int iItem = ( m_pAspectRatio->GetActiveItem() + 1 ) % 2;
		m_pAspectRatio->ActivateItem( iItem );
		PrepareResolutionList( false );
	}
}

COptionsSubVideo::~COptionsSubVideo() {}

void COptionsSubVideo::OnResetData()
{
	RevertVidSettings();
	m_pBrightnessSlider->Reset();
	m_pGammaSlider->Reset();
	m_pWindowed->SetSelected( m_CurrentSettings.windowed != 0 );
	m_pTextureFiltering->Reset();
	m_pVsync->Reset();
	m_pUseShaders->Reset();
	SetCurrentRendererComboItem();
	SetCurrentResolutionComboItem();
}

void COptionsSubVideo::SetCurrentRendererComboItem()
{
	switch ( stricmp( m_CurrentSettings.renderer, "software" ) )
	{
	case 0: m_iStartRenderer = 0; break;
	default: m_iStartRenderer = 1; break;
	}
	m_pRenderer->ActivateItemByRow( m_iStartRenderer );
}

void COptionsSubVideo::SetCurrentResolutionComboItem()
{
	vmode_t *plist = NULL;
	int count = 0;
	gameuifuncs->GetVideoModes( &plist, &count );
	int resolution = -1;
	for ( int i = 0; i < count; ++i, ++plist )
	{
		if ( plist->width == m_CurrentSettings.w && plist->height == m_CurrentSettings.h )
		{
			resolution = i;
			break;
		}
	}
	if ( resolution != -1 )
	{
		char sz[256];
		sprintf( sz, "%i x %i", plist->width, plist->height );
		m_pMode->SetText( sz );
	}
}

void COptionsSubVideo::OnApplyChanges()
{
	bool bChanged = m_pGammaSlider->HasBeenModified();
	m_pBrightnessSlider->ApplyChanges();
	m_pGammaSlider->ApplyChanges();
	m_pWidescreenFOV->ApplyChanges();
	m_pTextureFiltering->ApplyChanges();
	m_pUseShaders->ApplyChanges();
	ApplyVidSettings( bChanged );
}

void COptionsSubVideo::GetVidSettings()
{
	CVidSettings *p = &m_OrigSettings;
	gameuifuncs->GetCurrentVideoMode( &p->w, &p->h, &p->bpp );
	int hdmodels, addons_folder;
	gameuifuncs->GetCurrentRenderer( p->renderer, sizeof( p->renderer ), &p->windowed, &hdmodels, &addons_folder );
	m_CurrentSettings = m_OrigSettings;
}

void COptionsSubVideo::RevertVidSettings() { m_CurrentSettings = m_OrigSettings; }

void COptionsSubVideo::ApplyVidSettings( bool bForceRefresh )
{
	if ( m_pMode )
	{
		char sz[256];
		m_pMode->GetText( sz, sizeof( sz ) );
		int w, h;
		sscanf( sz, "%i x %i", &w, &h );
		m_CurrentSettings.w = w;
		m_CurrentSettings.h = h;
		m_CurrentSettings.bpp = 32;
	}
	if ( m_pRenderer )
	{
		char sz[256];
		m_pRenderer->GetText( sz, sizeof( sz ) );
		if ( !stricmp( sz, m_pszRenderNames[0] ) ) strcpy( m_CurrentSettings.renderer, "software" );
		else if ( !stricmp( sz, m_pszRenderNames[1] ) ) strcpy( m_CurrentSettings.renderer, "gl" );
		if ( !stricmp( m_CurrentSettings.renderer, m_OrigSettings.renderer ) && m_OrigSettings.bpp == 16 ) m_CurrentSettings.bpp = 16;
	}
	if ( m_pWindowed ) m_CurrentSettings.windowed = m_pWindowed->IsSelected();
	if ( m_pVsync ) m_pVsync->ApplyChanges();
	if ( memcmp( &m_OrigSettings, &m_CurrentSettings, sizeof( CVidSettings ) ) || bForceRefresh )
	{
		CVidSettings *p = &m_CurrentSettings;
		char szCmd[256];
		sprintf( szCmd, "_setvideomode %i %i %i\n", p->w, p->h, p->bpp );
		engine->pfnClientCmd( szCmd );
		sprintf( szCmd, "_setrenderer %s %s\n", p->renderer, p->windowed ? "windowed" : "fullscreen" );
		engine->pfnClientCmd( szCmd );
		engine->pfnClientCmd( "_restart\n" );
	}
}

void COptionsSubVideo::OnButtonChecked( KeyValues *data )
{
	int state = data->GetInt( "state", 0 );
	Panel *panel = (Panel *)data->GetPtr( "panel", NULL );
	if ( panel == m_pWindowed )
	{
		if ( state != m_CurrentSettings.windowed ) OnDataChanged();
	}
	else if ( panel == m_pVsync ) OnDataChanged();
}

void COptionsSubVideo::OnTextChanged( Panel *pPanel, const char *pszText )
{
	if ( pPanel == m_pMode )
	{
		char sz[256];
		sprintf( sz, "%i x %i", m_CurrentSettings.w, m_CurrentSettings.h );
		if ( strcmp( pszText, sz ) ) OnDataChanged();
	}
	else if ( pPanel == m_pRenderer )
	{
		PrepareResolutionList( true );
		if ( strcmp( pszText, m_pszRenderNames[m_iStartRenderer] ) ) OnDataChanged();
	}
	else if ( pPanel == m_pAspectRatio )
	{
		if ( strcmp( pszText, m_pszAspectName[m_bStartWidescreen] ) )
		{
			m_bStartWidescreen = !m_bStartWidescreen;
			PrepareResolutionList( true );
		}
	}
}

void COptionsSubVideo::OnDataChanged() { PostActionSignal( new KeyValues( "ApplyButtonEnable" ) ); }
