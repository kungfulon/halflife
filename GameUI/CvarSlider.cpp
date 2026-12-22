#include "CvarSlider.h"
#include "EngineInterface.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <string.h>

CCvarSlider::CCvarSlider( vgui2::Panel *parent, const char *panelName, const char *caption,
	float minValue, float maxValue, const char *cvarname, bool bAllowOutOfRange )
	: vgui2::Slider( parent, panelName )
{
	vgui2::Panel::AddActionSignalTarget( this );
	vgui2::Slider::SetRange( (int)( minValue * 100.0f ), (int)( maxValue * 100.0f ) );
	char szMin[32], szMax[32];
	sprintf( szMin, "%.2f", minValue );
	sprintf( szMax, "%.2f", maxValue );
	vgui2::Slider::SetTickCaptions( szMin, szMax );
	strcpy( m_szCvarName, cvarname );
	m_bModifiedOnce = false;
	m_bAllowOutOfRange = bAllowOutOfRange;
	m_fStartValue = engine->pfnGetCvarFloat( m_szCvarName );
	m_fCurrentValue = m_fStartValue;
	vgui2::Slider::SetValue( (int)( m_fStartValue * 100.0f ), true );
	m_iStartValue = vgui2::Slider::GetValue();
	m_iLastSliderValue = m_iStartValue;
}

CCvarSlider::~CCvarSlider() {}

void CCvarSlider::Paint()
{
	float value = engine->pfnGetCvarFloat( m_szCvarName );
	if ( value != m_fStartValue )
	{
		m_fStartValue = value;
		m_fCurrentValue = value;
		SetValue( (int)( value * 100.0f ), true );
		m_iStartValue = GetValue();
	}
	vgui2::Slider::Paint();
}

void CCvarSlider::OnSliderMoved()
{
	if ( HasBeenModified() )
	{
		if ( m_iLastSliderValue != GetValue() )
		{
			m_iLastSliderValue = GetValue();
			m_fCurrentValue = m_iLastSliderValue / 100.0f;
		}
		PostActionSignal( new KeyValues( "ControlModified" ) );
	}
}

void CCvarSlider::ApplyChanges()
{
	if ( m_bModifiedOnce )
	{
		m_iStartValue = GetValue();
		if ( m_bAllowOutOfRange ) m_fStartValue = m_fCurrentValue;
		else m_fStartValue = m_iStartValue / 100.0f;
		engine->Cvar_SetValue( m_szCvarName, m_fStartValue );
	}
}

float CCvarSlider::GetSliderValue()
{
	if ( m_bAllowOutOfRange ) return m_fCurrentValue;
	return GetValue() / 100.0f;
}

void CCvarSlider::SetSliderValue( float fValue )
{
	SetValue( (int)( fValue * 100.0f ), false );
	m_iLastSliderValue = GetValue();
	if ( fValue != m_fCurrentValue )
	{
		m_bModifiedOnce = true;
		m_fCurrentValue = fValue;
	}
}

void CCvarSlider::Reset()
{
	m_fStartValue = engine->pfnGetCvarFloat( m_szCvarName );
	m_fCurrentValue = m_fStartValue;
	SetValue( (int)( m_fStartValue * 100.0f ), true );
	m_iStartValue = GetValue();
	m_iLastSliderValue = m_iStartValue;
}

bool CCvarSlider::HasBeenModified()
{
	if ( GetValue() == m_iStartValue ) return m_bModifiedOnce;
	m_bModifiedOnce = true;
	return true;
}
