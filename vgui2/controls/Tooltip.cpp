#include "vgui_controls/Tooltip.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISystem.h"
#include <string.h>
#include <math.h>

using namespace vgui2;

static TextEntry *s_pTooltipWindow = NULL;
static int s_iTooltipWindowCount = 0;

Tooltip::Tooltip( Panel *parent, const char *text )
{
	if ( !s_pTooltipWindow )
	{
		s_pTooltipWindow = new TextEntry( NULL, "tooltip" );
	}
	s_iTooltipWindowCount++;
	s_pTooltipWindow->MakePopup( false, true );
	SetText( text );
	s_pTooltipWindow->SetText( m_Text.Base() );
	s_pTooltipWindow->SetEditable( false );
	s_pTooltipWindow->SetMultiline( true );
	s_pTooltipWindow->SetVisible( false );
	_displayOnOneLine = false;
	_makeVisible = false;
	m_bInvalidLayout = true;
	_tooltipDelay = 500;
	_delay = 0;
}

Tooltip::~Tooltip()
{
	if ( --s_iTooltipWindowCount <= 0 )
	{
		delete s_pTooltipWindow;
		s_pTooltipWindow = NULL;
	}
}

const char *Tooltip::GetText()
{
	return m_Text.Base();
}

void Tooltip::SetText( const char *text )
{
	if ( !text )
	{
		text = "";
	}
	if ( m_Text.Size() > 0 )
		m_Text.RemoveAll();
	for ( unsigned int i = 0; i < strlen( text ); i++ )
	{
		m_Text.AddToTail( text[i] );
	}
	m_Text.AddToTail( '\0' );
	if ( s_pTooltipWindow )
	{
		s_pTooltipWindow->SetText( m_Text.Base() );
	}
}

void Tooltip::ApplySchemeSettings( IScheme *pScheme )
{
	s_pTooltipWindow->SetFont( pScheme->GetFontEx( "DefaultSmall", s_pTooltipWindow->IsProportional(), s_pTooltipWindow->IsHDProportional() ) );
}

void Tooltip::ResetDelay()
{
	_delay = system()->GetTimeMillis() + _tooltipDelay;
}

void Tooltip::SetTooltipDelay( int tooltipDelay )
{
	_tooltipDelay = tooltipDelay;
}

int Tooltip::GetTooltipDelay()
{
	return _tooltipDelay;
}

void Tooltip::ShowTooltip( Panel *currentPanel )
{
	s_pTooltipWindow->SetText( m_Text.Base() );
	s_pTooltipWindow->SetParent( currentPanel );
	_makeVisible = true;
	PerformLayout();
}

void Tooltip::InvalidateLayout()
{
	m_bInvalidLayout = true;
}

void Tooltip::PerformLayout()
{
	if ( !m_bInvalidLayout || !_makeVisible )
	{
		return;
	}
	if ( _delay > system()->GetTimeMillis() )
	{
		return;
	}
	m_bInvalidLayout = false;
	s_pTooltipWindow->SetVisible( true );
	IScheme *pScheme = scheme()->GetIScheme( s_pTooltipWindow->GetScheme() );
	s_pTooltipWindow->SetBgColor( s_pTooltipWindow->GetSchemeColor( "SelectionBG", s_pTooltipWindow->GetBgColor(), pScheme ) );
	s_pTooltipWindow->SetFgColor( s_pTooltipWindow->GetSchemeColor( "BorderSelection", s_pTooltipWindow->GetFgColor(), pScheme ) );
	s_pTooltipWindow->SetBorder( pScheme->GetBorder( "ToolTipBorder" ) );
	int cursorX, cursorY;
	input()->GetCursorPos( cursorX, cursorY );
	SizeTextWindow();
	int menuWide, menuTall;
	s_pTooltipWindow->GetSize( menuWide, menuTall );
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	if ( wide - menuWide > cursorX )
	{
		cursorY += 20;
		if ( cursorY < tall - menuTall )
		{
			s_pTooltipWindow->SetPos( cursorX, cursorY );
		}
		else
		{
			s_pTooltipWindow->SetPos( cursorX, cursorY - menuTall - 20 );
		}
	}
	else
	{
		if ( cursorY < tall - menuTall )
		{
			s_pTooltipWindow->SetPos( cursorX - menuWide, cursorY );
		}
		else
		{
			s_pTooltipWindow->SetPos( cursorX - menuWide, cursorY - menuTall - 20 );
		}
	}
}

void Tooltip::SizeTextWindow()
{
	if ( _displayOnOneLine )
	{
		s_pTooltipWindow->SetMultiline( false );
		s_pTooltipWindow->SetToFullWidth();
	}
	else
	{
		s_pTooltipWindow->SetMultiline( false );
		s_pTooltipWindow->SetToFullWidth();
		int wide, tall;
		s_pTooltipWindow->GetSize( wide, tall );
		double newWide = sqrt( (double)wide * 2.0 * (double)tall );
		double newTall = newWide * 0.0;
		s_pTooltipWindow->SetMultiline( true );
		s_pTooltipWindow->SetSize( (int)newWide, (int)newTall );
		s_pTooltipWindow->SetToFullHeight();
		s_pTooltipWindow->GetSize( wide, tall );
		if ( wide < 100 && s_pTooltipWindow->GetNumLines() == 2 )
		{
			s_pTooltipWindow->SetMultiline( false );
			s_pTooltipWindow->SetToFullWidth();
		}
		else
		{
			while ( (double)wide / (double)tall < 2.0 )
			{
				s_pTooltipWindow->SetSize( wide + 1, tall );
				s_pTooltipWindow->SetToFullHeight();
				s_pTooltipWindow->GetSize( wide, tall );
			}
		}
		s_pTooltipWindow->GetSize( wide, tall );
	}
}

void Tooltip::SetTooltipFormatToSingleLine()
{
	_displayOnOneLine = true;
}

void Tooltip::SetTooltipFormatToMultiLine()
{
	_displayOnOneLine = false;
}

void Tooltip::HideTooltip()
{
	s_pTooltipWindow->SetVisible( false );
	_makeVisible = false;
}
