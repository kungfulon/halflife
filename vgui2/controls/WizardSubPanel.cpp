#include "vgui_controls/WizardSubPanel.h"
#include "vgui_controls/WizardPanel.h"
#include "vgui/KeyValues.h"
#include <stdio.h>

using namespace vgui2;

WizardSubPanel::WizardSubPanel( Panel *parent, const char *panelName ) : EditablePanel( parent, panelName )
{
	_wizardPanel = NULL;
	SetVisible( false );
	m_iDesiredWide = 0;
	m_iDesiredTall = 0;
	SetBuildGroup( GetBuildGroup() );
}

WizardSubPanel::~WizardSubPanel()
{
}

void WizardSubPanel::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	SetBgColor( GetSchemeColor( "SubPanelBgColor", pScheme ) );
}

void WizardSubPanel::GetSettings( KeyValues *outResourceData )
{
	BaseClass::GetSettings( outResourceData );
	outResourceData->SetInt( "WizardWide", m_iDesiredWide );
	outResourceData->SetInt( "WizardTall", m_iDesiredTall );
}

void WizardSubPanel::ApplySettings( KeyValues *inResourceData )
{
	bool visible = IsVisible();
	BaseClass::ApplySettings( inResourceData );
	m_iDesiredWide = inResourceData->GetInt( "WizardWide", 0 );
	m_iDesiredTall = inResourceData->GetInt( "WizardTall", 0 );
	if ( GetWizardPanel() && m_iDesiredWide && m_iDesiredTall )
		GetWizardPanel()->SetSize( m_iDesiredWide, m_iDesiredTall );
	SetVisible( visible );
}

const char *WizardSubPanel::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof(buf), "%s, int WizardWide, int WizardTall", BaseClass::GetDescription() );
	return buf;
}

bool WizardSubPanel::GetDesiredSize( int &wide, int &tall )
{
	wide = m_iDesiredWide;
	tall = m_iDesiredTall;
	return m_iDesiredWide && m_iDesiredTall;
}

KeyValues *WizardSubPanel::GetWizardData()
{
	return GetWizardPanel()->GetWizardData();
}

WizardSubPanel *WizardSubPanel::GetSiblingSubPanelByName( const char *pageName )
{
	return GetWizardPanel()->GetSubPanelByName( pageName );
}
