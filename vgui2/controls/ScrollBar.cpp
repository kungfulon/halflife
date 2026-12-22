#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/ScrollBarSlider.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Controls.h"
#include "vgui/IImage.h"
#include "vgui/IInput.h"
#include "vgui/IScheme.h"
#include "vgui/ISystem.h"
#include "vgui/KeyValues.h"

using namespace vgui2;

namespace
{
	enum
	{
		SCROLL_BAR_DELAY = 400,
		SCROLL_BAR_SPEED = 50
	};

	class ScrollBarButton : public Button
	{
	private:
		IImage *m_pImage;
	public:
		ScrollBarButton( Panel *parent, const char *panelName, const char *text )
			: Button( parent, panelName, "" )
		{
			Button::SetButtonActivationType( Button::ACTIVATE_ONPRESSED );
			m_pImage = scheme()->GetImage( text, true );
		}
		virtual void OnMouseFocusTicked()
		{
			Panel::CallParentFunction( new KeyValues( "MouseFocusTicked" ) );
		}
		virtual void OnMousePressed( MouseCode code )
		{
			if ( Panel::IsEnabled() && Button::IsMouseClickEnabled( code ) && Button::IsUseCaptureMouseEnabled() )
			{
				Button::SetSelected( true );
				Panel::Repaint();
				input()->SetMouseCapture( GetVPanel() );
			}
		}
		virtual void OnMouseReleased( MouseCode code )
		{
			if ( Panel::IsEnabled() && Button::IsMouseClickEnabled( code ) && Button::IsUseCaptureMouseEnabled() )
			{
				Button::SetSelected( false );
				Panel::Repaint();
				input()->SetMouseCapture( 0 );
			}
		}
		virtual void ApplySchemeSettings( IScheme *pScheme )
		{
			Button::ApplySchemeSettings( pScheme );
			Button::SetDefaultBorder( pScheme->GetBorder( "ScrollBarButtonBorder" ) );
			Button::SetDepressedBorder( pScheme->GetBorder( "ScrollBarButtonDepressedBorder" ) );
			Button::SetArmedColor( Label::GetFgColor(), Panel::GetBgColor() );
			Button::SetDepressedColor( Label::GetFgColor(), Panel::GetBgColor() );
			Button::SetDefaultColor( Panel::GetSchemeColor( "DimBaseText", pScheme ), Panel::GetBgColor() );
			Label::SetContentAlignment( Label::a_center );
			if ( m_pImage ) Label::AddImage( m_pImage, 0 );
		}
	};
}

ScrollBar::ScrollBar( Panel *parent, const char *panelName, bool vertical )
	: Panel( parent, panelName )
{
	_slider = NULL;
	_button[0] = NULL;
	_button[1] = NULL;
	_scrollDelay = SCROLL_BAR_DELAY;
	_respond = true;
	if ( vertical )
	{
		SetSlider( new ScrollBarSlider( NULL, NULL, true ) );
		SetButton( new ScrollBarButton( NULL, NULL, "resource/icon_up" ), 0 );
		SetButton( new ScrollBarButton( NULL, NULL, "resource/icon_down" ), 1 );
		_button[0]->SetTextInset( GetProportionalScaledValue( -8 ), 0 );
		_button[1]->SetTextInset( GetProportionalScaledValue( -8 ), 0 );
	}
	else
	{
		SetSlider( new ScrollBarSlider( NULL, NULL, false ) );
		SetButton( new ScrollBarButton( NULL, NULL, "resource/icon_left" ), 0 );
		SetButton( new ScrollBarButton( NULL, NULL, "resource/icon_right" ), 1 );
	}
	Panel::SetPaintBorderEnabled( true );
	Panel::SetPaintBackgroundEnabled( false );
	Panel::SetPaintEnabled( true );
	SetButtonPressedScrollValue( 20 );
	Validate();
}

void ScrollBar::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetBgColor( GetSchemeColor( "ScrollBar/BgColor", pScheme ) );
}
void ScrollBar::SetPaintBorderEnabled( bool state ) { if ( _slider ) _slider->SetPaintBorderEnabled( state ); }
void ScrollBar::SetPaintBackgroundEnabled( bool state ) { if ( _slider ) _slider->SetPaintBackgroundEnabled( state ); }
void ScrollBar::SetPaintEnabled( bool state ) { if ( _slider ) _slider->SetPaintEnabled( state ); }
void ScrollBar::PerformLayout()
{
	if ( _slider )
	{
		int wide, tall;
		GetPaintSize( wide, tall );
		if ( _slider->IsVertical() )
		{
			_slider->SetBounds( 0, wide, wide, tall - 2 * wide + 1 );
			_button[0]->SetBounds( 0, 0, wide - 1, wide );
			_button[1]->SetBounds( 0, tall - wide, wide - 1, wide );
		}
		else
		{
			_slider->SetBounds( tall, -1, wide - 2 * tall + 1, tall + 1 );
			_button[0]->SetBounds( 0, 0, tall, tall );
			_button[1]->SetBounds( wide - tall, 0, tall, tall );
		}
		_slider->InvalidateLayout( false, false );
	}
	Panel::PerformLayout();
}
void ScrollBar::SetValue( int value ) { _slider->SetValue( value ); }
int ScrollBar::GetValue() { return _slider->GetValue(); }
void ScrollBar::SetRange( int min, int max ) { _slider->SetRange( min, max ); }
void ScrollBar::GetRange( int &min, int &max ) { _slider->GetRange( min, max ); }
void ScrollBar::SendSliderMoveMessage( int value )
{
	PostActionSignal( new KeyValues( "ScrollBarSliderMoved", "position", value ) );
}
void ScrollBar::OnSliderMoved( int value ) { SendSliderMoveMessage( value ); }
bool ScrollBar::IsVertical() { return _slider->IsVertical(); }
bool ScrollBar::HasFullRange() { return _slider->HasFullRange(); }
void ScrollBar::SetButton( Button *button, int index )
{
	if ( _button[index] ) _button[index]->SetParent( (Panel *)NULL );
	_button[index] = button;
	button->SetParent( this );
	_button[index]->AddActionSignalTarget( this );
	_button[index]->SetCommand( new KeyValues( "ScrollButtonPressed", "index", index ) );
	Validate();
}

Button *ScrollBar::GetButton( int index ) { return _button[index]; }

void ScrollBar::SetSlider( ScrollBarSlider *slider )
{
	if ( _slider ) _slider->SetParent( (Panel *)NULL );
	_slider = slider;
	slider->AddActionSignalTarget( this );
	_slider->SetParent( this );
	Validate();
}

ScrollBarSlider *ScrollBar::GetSlider() { return _slider; }

void ScrollBar::OnMouseFocusTicked()
{
	int direction = 0;
	if ( _button[0]->IsDepressed() ) direction = -1;
	else if ( _button[1]->IsDepressed() ) direction = 1;
	if ( !direction )
	{
		_scrollDelay = system()->GetTimeMillis() + SCROLL_BAR_DELAY;
		_respond = true;
		return;
	}
	RespondToScrollArrow( direction );
	if ( _scrollDelay < system()->GetTimeMillis() )
	{
		_scrollDelay = system()->GetTimeMillis() + SCROLL_BAR_SPEED;
		_respond = true;
	}
	else _respond = false;
}

void ScrollBar::RespondToScrollArrow( const int direction )
{
	if ( _respond )
	{
		int newValue = _slider->GetValue() + _buttonPressedScrollValue * direction;
		_slider->SetValue( newValue );
		SendSliderMoveMessage( newValue );
	}
}

void ScrollBar::OnSizeChanged( int wide, int tall )
{
	InvalidateLayout( false, false );
	_slider->InvalidateLayout( false, false );
}

void ScrollBar::SetButtonPressedScrollValue( int value ) { _buttonPressedScrollValue = value; }

void ScrollBar::SetRangeWindow( int rangeWindow ) { _slider->SetRangeWindow( rangeWindow ); }

int ScrollBar::GetRangeWindow() { return _slider->GetRangeWindow(); }

void ScrollBar::Validate()
{
	if ( _slider )
	{
		int buttonOffset = 0;
		for ( int i = 0; i < 2; i++ )
		{
			if ( !_button[i] ) continue;
			if ( !_button[i]->IsVisible() ) continue;
			if ( _slider->IsVertical() ) buttonOffset += _button[i]->GetTall();
			else buttonOffset += _button[i]->GetWide();
		}
		_slider->SetButtonOffset( buttonOffset );
	}
}
