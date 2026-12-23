#include "vgui_controls/Button.h"
#include "../../common/compiler.h"
#include "vgui_controls/Controls.h"
#include "vgui/KeyValues.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/IScheme.h"
#include "vgui/IVGui.h"
#include "utlsymbol.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>

using namespace vgui2;

CUtlSymbolTable g_ButtonSoundNames( 0, 32, false );

Button::Button( Panel *parent, const char *panelName, const char *text )
	: Label( parent, panelName, text )
{
	Init();
}

Button::Button( Panel *parent, const char *panelName, const wchar_t *wszText )
	: Label( parent, panelName, wszText )
{
	Init();
}

void Button::Init()
{
	_armed = false;
	_selected = false;
	_depressed = false;
	_forceDepressed = false;
	_buttonBorderEnabled = true;
	_useCaptureMouse = true;
	_keyDown = false;
	_mouseClickMask = 0;
	_actionMessage = NULL;
	_defaultBorder = NULL;
	_depressedBorder = NULL;
	_keyFocusBorder = NULL;
	_defaultButton = false;
	m_sArmedSoundName = UTL_INVAL_SYMBOL;
	m_sDepressedSoundName = UTL_INVAL_SYMBOL;
	m_sReleasedSoundName = UTL_INVAL_SYMBOL;
	SetTextInset( GetProportionalScaledValue( 6 ), 0 );
	SetMouseClickEnabled( MOUSE_LEFT, true );
	SetButtonActivationType( ACTIVATE_ONPRESSEDANDRELEASED );
	SetTextColorState( CS_LIGHT );
	SetPaintBackgroundEnabled( true );
}

Button::~Button()
{
	if ( _actionMessage )
	{
		_actionMessage->deleteThis();
	}
}

void Button::SetButtonActivationType( ActivationType_t activationType )
{
	_activationType = activationType;
}

void Button::SetButtonBorderEnabled( bool state )
{
	if ( _buttonBorderEnabled != state )
	{
		_buttonBorderEnabled = state;
		InvalidateLayout( false, false );
	}
}

void Button::ForceDepressed( bool state )
{
	if ( _forceDepressed != state )
	{
		_forceDepressed = state;
		RecalculateDepressedState();
		InvalidateLayout( false, false );
	}
}

void Button::SetSelected( bool state )
{
	if ( _selected != state )
	{
		_selected = state;
		RecalculateDepressedState();
		InvalidateLayout( false, false );
	}
}

void Button::RecalculateDepressedState()
{
	bool newState = false;
	if ( IsEnabled() )
	{
		newState = _forceDepressed || (_armed && _selected);
	}
	_depressed = newState;
}

void Button::SetUseCaptureMouse( bool state )
{
	_useCaptureMouse = state;
}

bool Button::IsUseCaptureMouseEnabled()
{
	return _useCaptureMouse;
}

void Button::SetArmed( bool state )
{
	if ( _armed != state )
	{
		_armed = state;
		RecalculateDepressedState();
		InvalidateLayout( false, false );
		if ( _armed && m_sArmedSoundName != UTL_INVAL_SYMBOL )
		{
			surface()->PlaySound( g_ButtonSoundNames.String( m_sArmedSoundName ) );
		}
	}
}

bool Button::IsArmed()
{
	return _armed;
}

void Button::DoClick()
{
	if ( m_sDepressedSoundName != UTL_INVAL_SYMBOL )
	{
		surface()->PlaySound( g_ButtonSoundNames.String( m_sDepressedSoundName ) );
	}
	else if ( m_sReleasedSoundName != UTL_INVAL_SYMBOL )
	{
		surface()->PlaySound( g_ButtonSoundNames.String( m_sReleasedSoundName ) );
	}
	SetSelected( true );
	FireActionSignal();
	SetSelected( false );
}

bool Button::IsSelected()
{
	return _selected;
}

bool Button::IsDepressed()
{
	return _depressed;
}

void Button::Paint()
{
	Label::Paint();
	if ( HasFocus() && IsEnabled() )
	{
		int wide, tall;
		GetSize( wide, tall );
		int x0 = 3, y0 = 3;
		int x1 = wide - 4, y1 = tall - 2;
		DrawFocusBorder( x0, y0, x1, y1 );
	}
}

void Button::PerformLayout()
{
	SetBorder( GetBorder( _depressed, _armed, _selected, HasFocus() ) );
	SetFgColor( GetButtonFgColor() );
	SetBgColor( GetButtonBgColor() );
	Label::PerformLayout();
}

Color Button::GetButtonFgColor()
{
	if ( _depressed )
	{
		return _depressedFgColor;
	}
	if ( _armed )
	{
		return _armedFgColor;
	}
	return _defaultFgColor;
}

Color Button::GetButtonBgColor()
{
	if ( _depressed )
	{
		return _depressedBgColor;
	}
	if ( _armed )
	{
		return _armedBgColor;
	}
	return _defaultBgColor;
}

void Button::OnSetFocus()
{
	InvalidateLayout( false, false );
	Panel::OnSetFocus();
}

void Button::OnKillFocus()
{
	InvalidateLayout( false, false );
	Panel::OnKillFocus();
}

void Button::ApplySchemeSettings( IScheme *pScheme )
{
	Label::ApplySchemeSettings( pScheme );
	_defaultBorder = pScheme->GetBorder( "ButtonBorder" );
	_depressedBorder = pScheme->GetBorder( "ButtonDepressedBorder" );
	_keyFocusBorder = pScheme->GetBorder( "ButtonKeyFocusBorder" );
	_defaultFgColor = GetSchemeColor( "ButtonFgColor", GetFgColor(), pScheme );
	_defaultBgColor = GetSchemeColor( "ButtonBgColor", GetBgColor(), pScheme );
	_armedFgColor = GetSchemeColor( "ButtonArmedFgColor", _defaultFgColor, pScheme );
	_armedBgColor = GetSchemeColor( "ButtonArmedBgColor", _defaultBgColor, pScheme );
	_depressedFgColor = GetSchemeColor( "ButtonDepressedFgColor", _defaultFgColor, pScheme );
	_depressedBgColor = GetSchemeColor( "ButtonDepressedBgColor", _defaultBgColor, pScheme );
	_keyboardFocusColor = GetSchemeColor( "ButtonFocusBorder", Color( 0, 0, 0, 255 ), pScheme );
	InvalidateLayout( false, false );
}

void Button::SetDefaultColor( Color fgColor, Color bgColor )
{
	if ( _defaultFgColor == fgColor && _defaultBgColor == bgColor )
		return;
	_defaultFgColor = fgColor;
	_defaultBgColor = bgColor;
	InvalidateLayout( false, false );
}

void Button::SetArmedColor( Color fgColor, Color bgColor )
{
	if ( _armedFgColor == fgColor && _armedBgColor == bgColor )
		return;
	_armedFgColor = fgColor;
	_armedBgColor = bgColor;
	InvalidateLayout( false, false );
}

void Button::SetDepressedColor( Color fgColor, Color bgColor )
{
	if ( _depressedFgColor == fgColor && _depressedBgColor == bgColor )
		return;
	_depressedFgColor = fgColor;
	_depressedBgColor = bgColor;
	InvalidateLayout( false, false );
}

void Button::SetDefaultBorder( IBorder *border )
{
	_defaultBorder = border;
	InvalidateLayout( false, false );
}

void Button::SetDepressedBorder( IBorder *border )
{
	_depressedBorder = border;
	InvalidateLayout( false, false );
}

void Button::SetKeyFocusBorder( IBorder *border )
{
	_keyFocusBorder = border;
	InvalidateLayout( false, false );
}

IBorder *Button::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
{
	if ( _buttonBorderEnabled )
	{
		if ( depressed )
		{
			return _depressedBorder;
		}
		else if ( keyfocus )
		{
			return _keyFocusBorder;
		}
		else if ( IsEnabled() && _defaultButton )
		{
			return _keyFocusBorder;
		}
		return _defaultBorder;
	}
	else
	{
		if ( depressed )
		{
			return _depressedBorder;
		}
		return _defaultBorder;
	}
}

void Button::SetAsCurrentDefaultButton( int state )
{
	if ( _defaultButton != (state != 0) )
	{
		_defaultButton = state != 0;
		if ( state )
		{
			if ( GetVParent() )
			{
				KeyValues *msg = new KeyValues( "CurrentDefaultButtonSet" );
				msg->SetPtr( "button", this );
				ivgui()->PostMessage( GetVParent(), msg, GetVPanel(), 0.0f );
			}
		}
		InvalidateLayout( false, false );
		Repaint();
	}
}

void Button::SetAsDefaultButton( int state )
{
	if ( _defaultButton != (state != 0) )
	{
		_defaultButton = state != 0;
		if ( state )
		{
			if ( GetVParent() )
			{
				KeyValues *msg = new KeyValues( "DefaultButtonSet" );
				msg->SetPtr( "button", this );
				ivgui()->PostMessage( GetVParent(), msg, GetVPanel(), 0.0f );
			}
		}
		InvalidateLayout( false, false );
		Repaint();
	}
}

void Button::SetArmedSound( const char *sound )
{
	if ( sound ) m_sArmedSoundName = (UtlSymId_t)g_ButtonSoundNames.AddString( sound );
	else m_sArmedSoundName = -1;
}

void Button::SetDepressedSound( const char *sound )
{
	if ( sound ) m_sDepressedSoundName = (UtlSymId_t)g_ButtonSoundNames.AddString( sound );
	else m_sDepressedSoundName = -1;
}

void Button::SetReleasedSound( const char *sound )
{
	if ( sound ) m_sReleasedSoundName = (UtlSymId_t)g_ButtonSoundNames.AddString( sound );
	else m_sReleasedSoundName = -1;
}

void Button::SetMouseClickEnabled( MouseCode code, bool state )
{
	if ( state )
	{
		_mouseClickMask |= 1 << (code + 1);
	}
	else
	{
		_mouseClickMask &= ~(1 << (code + 1));
	}
}

bool Button::IsMouseClickEnabled( MouseCode code )
{
	if ( (_mouseClickMask >> (code + 1)) & 1 )
	{
		return true;
	}
	return false;
}

void Button::SetCommand( const char *command )
{
	SetCommand( new KeyValues( "Command", "command", command ) );
}

void Button::SetCommand( KeyValues *message )
{
	if ( _actionMessage )
	{
		_actionMessage->deleteThis();
	}
	_actionMessage = message;
}

void Button::FireActionSignal()
{
	if ( _actionMessage )
	{
		if ( !strcasecmp( _actionMessage->GetName(), "command" ) )
		{
			if ( !strncasecmp( _actionMessage->GetString( "command", "" ), "url ", 4 ) )
			{
				if ( strstr( _actionMessage->GetString( "command", "" ), "://" ) )
				{
					system()->ShellExecute( "open", _actionMessage->GetString( "command", "      " ) + 4 );
				}
			}
		}
		PostActionSignal( _actionMessage->MakeCopy() );
	}
}

bool Button::RequestInfo( KeyValues *outputData )
{
	if ( !strcasecmp( outputData->GetName(), "CanBeDefaultButton" ) )
	{
default_button_query: HLSDK_HOT_LABEL;
		outputData->SetInt( "result", CanBeDefaultButton() );
		return true;
	}
	if ( !strcasecmp( outputData->GetName(), "GetState" ) )
	{
		outputData->SetInt( "state", IsSelected() );
		return true;
	}
	if ( strcasecmp( outputData->GetName(), "GetCommand" ) )
		return Label::RequestInfo( outputData );
	if ( _actionMessage )
	{
		outputData->SetString( "command", _actionMessage->GetString( "command", "" ) );
	}
	else
	{
		outputData->SetString( "command", "" );
	}
	return true;
}

bool Button::CanBeDefaultButton()
{
	return true;
}

void Button::GetSettings( KeyValues *outResourceData )
{
	Label::GetSettings( outResourceData );
	if ( _actionMessage )
	{
		outResourceData->SetString( "command", _actionMessage->GetString( "command", "" ) );
	}
	outResourceData->SetInt( "default", _defaultButton );
}

void Button::ApplySettings( KeyValues *inResourceData )
{
	Label::ApplySettings( inResourceData );
	SetTextColorState( CS_LIGHT );
	const char *cmd = inResourceData->GetString( "command", "" );
	if ( *cmd )
	{
		SetCommand( cmd );
	}
	int defaultButton = inResourceData->GetInt( "default", 0 );
	if ( defaultButton && CanBeDefaultButton() )
	{
		SetAsDefaultButton( 1 );
	}
}

const char *Button::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string command, int default", Label::GetDescription() );
	return buf;
}

void Button::OnSetState( int state )
{
	SetSelected( state != 0 );
	Repaint();
}

void Button::OnCursorEntered()
{
	if ( IsEnabled() )
	{
		SetArmed( true );
	}
}

void Button::OnCursorExited()
{
	if ( !_keyDown )
	{
		SetArmed( false );
	}
}

void Button::OnMousePressed( MouseCode code )
{
	if ( !IsEnabled() )
	{
		return;
	}
	if ( !IsMouseClickEnabled( code ) )
	{
		return;
	}
	if ( _activationType == ACTIVATE_ONPRESSED )
	{
		DoClick();
	}
	else if ( IsUseCaptureMouseEnabled() && _activationType == ACTIVATE_ONPRESSEDANDRELEASED )
	{
		RequestFocus( 0 );
		SetSelected( true );
		Repaint();
		input()->SetMouseCapture( GetVPanel() );
	}
}

void Button::OnMouseDoublePressed( MouseCode code )
{
	OnMousePressed( code );
}

void Button::OnMouseReleased( MouseCode code )
{
	if ( IsUseCaptureMouseEnabled() )
	{
		input()->SetMouseCapture( 0 );
	}
	if ( _activationType == ACTIVATE_ONPRESSED )
	{
		return;
	}
	if ( !IsMouseClickEnabled( code ) )
	{
		return;
	}
	if ( IsSelected() || _activationType != ACTIVATE_ONPRESSEDANDRELEASED )
	{
		if ( IsEnabled() && (GetVPanel() == input()->GetMouseOver() || _keyDown) )
		{
			DoClick();
		}
		else
		{
			SetSelected( false );
		}
		Repaint();
	}
}

void Button::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_ENTER || code == KEY_SPACE )
	{
		SetArmed( true );
		_keyDown = true;
		OnMousePressed( MOUSE_LEFT );
		if ( IsUseCaptureMouseEnabled() )
		{
			input()->SetMouseCapture( 0 );
		}
	}
	else
	{
		_keyDown = false;
		Panel::OnKeyCodePressed( code );
	}
}

void Button::OnKeyCodeReleased( KeyCode code )
{
	if ( _keyDown && (code == KEY_ENTER || code == KEY_SPACE) )
	{
		SetArmed( true );
		OnMouseReleased( MOUSE_LEFT );
	}
	else
	{
		Panel::OnKeyCodeReleased( code );
	}
	_keyDown = false;
	SetArmed( false );
}

void Button::DrawFocusBorder( int tx0, int ty0, int tx1, int ty1 )
{
	surface()->DrawSetColor( _keyboardFocusColor );
	int onePixelScaled = GetProportionalScaledValue( 1 );
	DrawDashedLine( tx0, ty0, tx1, ty0 + onePixelScaled, onePixelScaled, onePixelScaled );
	DrawDashedLine( tx0, ty0, tx0 + onePixelScaled, ty1, onePixelScaled, onePixelScaled );
	DrawDashedLine( tx0, ty1 - onePixelScaled, tx1, ty1, onePixelScaled, onePixelScaled );
	DrawDashedLine( tx1 - onePixelScaled, ty0, tx1, ty1, onePixelScaled, onePixelScaled );
}

void Button::SizeToContents()
{
	int wide, tall;
	GetContentSize( wide, tall );
	int buffer = GetProportionalScaledValue( Label::Content );
	SetSize( wide + buffer, tall + buffer );
}
