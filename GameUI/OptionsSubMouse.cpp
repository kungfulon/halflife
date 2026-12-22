#include "OptionsSubMouse.h"
#include "CvarNegateCheckButton.h"
#include "CvarToggleCheckButton.h"
#include "CvarSlider.h"
#include "EngineInterface.h"
#include "vgui_controls/TextEntry.h"
#include "vgui/IScheme.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <stdlib.h>

using namespace vgui2;

COptionsSubMouse::COptionsSubMouse( Panel *parent )
	: PropertyPage( parent, NULL, true )
{
	m_pReverseMouseCheckBox = new CCvarNegateCheckButton( this, "ReverseMouse", "#GameUI_ReverseMouse", "m_pitch" );
	m_pLowLatencyCheckBox = new CCvarToggleCheckButton( this, "LowLatency", "#GameUI_LowLatency", "gl_lowlatency" );
	m_pMouseFilterCheckBox = new CCvarToggleCheckButton( this, "MouseFilter", "#GameUI_MouseFilter", "m_filter" );
	m_pMouseSensitivitySlider = new CCvarSlider( this, "Slider", "#GameUI_MouseSensitivity", 0.2f, 20.0f, "sensitivity", true );
	m_pMouseRawInputCheckBox = new CCvarToggleCheckButton( this, "RawInput", "#GameUI_RawInput", "m_rawinput" );
	m_pMouseSensitivityLabel = new TextEntry( this, "SensitivityLabel" );
	m_pMouseSensitivityLabel->AddActionSignalTarget( this );
	m_pAutoAimCheckBox = new CCvarToggleCheckButton( this, "Auto-Aim", "#GameUI_AutoAim", "sv_aim" );
	EditablePanel::LoadControlSettings( "Resource\\OptionsSubMouse.res", NULL );
	float sensitivity = engine->pfnGetCvarFloat( "sensitivity" );
	char buf[64];
	snprintf( buf, sizeof( buf ) - 1, " %.1f", sensitivity );
	buf[sizeof( buf ) - 1] = 0;
	m_pMouseSensitivityLabel->SetText( buf );
}

COptionsSubMouse::~COptionsSubMouse() {}

void COptionsSubMouse::OnResetData()
{
	m_pReverseMouseCheckBox->Reset();
	if ( m_pLowLatencyCheckBox ) m_pLowLatencyCheckBox->Reset();
	m_pMouseFilterCheckBox->Reset();
	m_pMouseSensitivitySlider->Reset();
	m_pMouseRawInputCheckBox->Reset();
	m_pAutoAimCheckBox->Reset();
}

void COptionsSubMouse::OnApplyChanges()
{
	m_pReverseMouseCheckBox->ApplyChanges();
	if ( m_pLowLatencyCheckBox ) m_pLowLatencyCheckBox->ApplyChanges();
	m_pMouseFilterCheckBox->ApplyChanges();
	m_pMouseSensitivitySlider->ApplyChanges();
	m_pAutoAimCheckBox->ApplyChanges();
	m_pMouseRawInputCheckBox->ApplyChanges();
}

void COptionsSubMouse::OnTextChanged( Panel *panel )
{
	if ( panel == m_pMouseSensitivityLabel )
	{
		char buf[64];
		m_pMouseSensitivityLabel->GetText( buf, sizeof( buf ) );
		float fValue = atof( buf );
		if ( fValue >= 1.0f )
		{
			m_pMouseSensitivitySlider->SetSliderValue( fValue );
			PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
		}
	}
}

void COptionsSubMouse::OnControlModified( Panel *panel )
{
	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	if ( panel == m_pMouseSensitivitySlider && m_pMouseSensitivitySlider->HasBeenModified() )
	{
		char buf[64];
		sprintf( buf, " %.1f", m_pMouseSensitivitySlider->GetSliderValue() );
		m_pMouseSensitivityLabel->SetText( buf );
	}
}

void COptionsSubMouse::UpdateSensitivityLabel()
{
	char buf[64];
	sprintf( buf, " %.1f", m_pMouseSensitivitySlider->GetSliderValue() );
	m_pMouseSensitivityLabel->SetText( buf );
}

void COptionsSubMouse::ApplySchemeSettings( IScheme *pScheme )
{
	PropertyPage::ApplySchemeSettings( pScheme );
	m_pMouseSensitivityLabel->SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
}
