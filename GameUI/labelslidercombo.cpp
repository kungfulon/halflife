#include "labelslidercombo.h"
#include "vgui_controls/TextEntry.h"
#include "vgui/KeyValues.h"
#include <wchar.h>

using namespace vgui2;

LabelSliderCombo::LabelSliderCombo( Panel *parent, const char *sliderName, const char *textEntryName )
	: Slider( parent, sliderName )
{
	m_pTextEntry = new TextEntry( parent, textEntryName );
	m_pTextEntry->TextEntry::SetEnabled( false );
	SetValue( 0, true );
}

LabelSliderCombo::~LabelSliderCombo() {}

void LabelSliderCombo::OnCursorMoved( int x, int y )
{
	Slider::OnCursorMoved( x, y );
	UpdateTextEntry( true );
}

void LabelSliderCombo::SetValue( int value, bool bTriggerChangeMessage )
{
	Slider::SetValue( value, bTriggerChangeMessage );
	UpdateTextEntry( bTriggerChangeMessage );
}

void LabelSliderCombo::SetVisible( bool state )
{
	Panel::SetVisible( state );
	if ( m_pTextEntry ) m_pTextEntry->SetVisible( state );
}

void LabelSliderCombo::UpdateTextEntry( bool bTriggerChangeMessage )
{
	int value = GetValue();
	if ( value != m_currentValueShown )
	{
		if ( bTriggerChangeMessage ) PostActionSignal( new KeyValues( "ControlModified" ) );
		wchar_t scratch[64];
		swprintf( scratch, 64, L"%d", value );
		if ( m_pTextEntry )
		{
			m_pTextEntry->SetText( scratch );
			m_currentValueShown = value;
		}
	}
}
