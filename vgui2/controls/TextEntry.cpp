#include <algorithm>
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/Cursor.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/ISystem.h"
#include "vgui/ILocalize.h"
#include "vgui/IScheme.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>
#include "../../common/stricmp.h"

using namespace vgui2;

enum
{
	BUFFER_SIZE = 999999,
	SCROLLBAR_SIZE = 18
};

const int DRAW_OFFSET_X = 3, DRAW_OFFSET_Y = 1;

TextEntry::TextEntry( Panel *parent, const char *panelName ) : Panel( parent, panelName ),
	m_bAllowNumericInputOnly( false ), m_bAllowNonAsciiCharacters( false )
{
	_font = 0;
	_cursorPos = 0;
	_currentStartIndex = 0;
	_cursorBlinkRate = 400;
	_vertScrollBar = NULL;
	_maxCharCount = -1;
	m_bAutoProgressOnHittingCharLimit = false;
	m_bUseFallbackFont = false;
	_hideText = false;
	_editable = false;
	_verticalScrollbar = false;
	_horizScrollingAllowed = true;
	_cursorIsAtEnd = false;
	_putCursorAtEnd = false;
	_multiline = false;
	_mouseSelection = false;
	_mouseDragSelection = false;
	_catchEnterKey = false;
	_charCount = 0;
	_wrap = false;
	_sendNewLines = false;
	_drawWidth = 0;
	m_hFallbackFont = 0;
	_select[0] = -1;
	_select[1] = -1;
	m_pEditMenu = NULL;
	ResetCursorBlink();
	Panel::SetCursor( dc_ibeam );
	GotoTextEnd();
	SetEditable( true );
	m_LineBreaks.AddToTail( BUFFER_SIZE );
	_selectAllOnFirstFocus = false;
	_recalculateBreaksIndex = 0;
	if ( Panel::IsProportional() )
	{
		int width, height, sw, sh;
		surface()->GetProportionalBase( width, height );
		surface()->GetScreenSize( sw, sh );
		_scrollBarSize = (int)(float)( (float)sw / width * SCROLLBAR_SIZE );
	}
	else _scrollBarSize = SCROLLBAR_SIZE;
}

TextEntry::~TextEntry() { delete m_pEditMenu; }

void TextEntry::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetFgColor( GetSchemeColor( "WindowFgColor", pScheme ) );
	SetBgColor( GetSchemeColor( "WindowBgColor", pScheme ) );
	_cursorColor = GetSchemeColor( "TextCursorColor", pScheme );
	_disabledFgColor = GetSchemeColor( "WindowDisabledFgColor", pScheme );
	_disabledBgColor = GetSchemeColor( "ControlBG", pScheme );
	_selectionTextColor = GetSchemeColor( "SelectionFgColor", GetFgColor(), pScheme );
	_selectionColor = GetSchemeColor( "SelectionBgColor", pScheme );
	_defaultSelectionBG2Color = GetSchemeColor( "SelectionBG2", pScheme );
	_focusEdgeColor = GetSchemeColor( "BorderSelection", Color( 0, 0, 0, 0 ), pScheme );
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	_font = pScheme->GetFontEx( "Default", IsProportional(), Panel::IsHDProportional() );
	SetFont( _font );
}

void TextEntry::SetDisabledBgColor( Color col ) { _disabledBgColor = col; }

void TextEntry::OnKillFocus()
{
	if ( _dataChanged )
	{
		FireActionSignal();
		_dataChanged = false;
	}
	bool mouseRightDown = input()->WasMousePressed( MOUSE_RIGHT );
	bool mouseRightUp = input()->WasMouseReleased( MOUSE_RIGHT );
	bool mouseRightClicked = input()->IsMouseDown( MOUSE_RIGHT );
	if ( mouseRightDown || mouseRightUp || mouseRightClicked )
	{
		int cursorX, cursorY;
		input()->GetCursorPos( cursorX, cursorY );
		if ( Panel::IsWithin( cursorX, cursorY ) ) return;
	}
	if ( IsEditable() ) SelectNone();
	Panel::OnKillFocus();
}

void TextEntry::OnSizeChanged( int newWide, int newTall )
{
	Panel::OnSizeChanged( newWide, newTall );
	_recalculateBreaksIndex = 0;
	m_LineBreaks.RemoveAll();
	m_LineBreaks.AddToTail( BUFFER_SIZE );
	if ( newWide > _drawWidth ) ScrollLeftForResize();
	_drawWidth = newWide;
	InvalidateLayout( false, false );
}

void TextEntry::SetText( const char *text )
{
	if ( !text ) text = "";
	wchar_t unicode[1024];
	if ( text[0] == '#' )
	{
		wchar_t *wsz = localize()->Find( text );
		if ( wsz )
		{
			SetText( wsz );
			return;
		}
	}
	localize()->ConvertANSIToUnicode( text, unicode, sizeof( unicode ) );
	SetText( unicode );
}

void TextEntry::SetText( const wchar_t *wszText )
{
	if ( !wszText ) wszText = L"";
	int textLen = wcslen( wszText );
	m_TextStream.RemoveAll();
	m_TextStream.EnsureCapacity( textLen );
	int missed_count = 0;
	for ( int i = 0; i < textLen; ++i )
	{
		if ( wszText[i] == '\r' ) ++missed_count;
		else
		{
			m_TextStream.AddToTail( wszText[i] );
			SetCharAt( wszText[i], i - missed_count );
		}
	}
	GotoTextStart();
	SelectNone();
	_recalculateBreaksIndex = 0;
	_dataChanged = false;
	m_LineBreaks.RemoveAll();
	m_LineBreaks.AddToTail( BUFFER_SIZE );
	InvalidateLayout( false, false );
}

void TextEntry::SetCharAt( wchar_t ch, int index )
{
	if ( ch == '\n' || !ch )
	{
		_recalculateBreaksIndex = 0;
		m_LineBreaks.RemoveAll();
		m_LineBreaks.AddToTail( BUFFER_SIZE );
	}
	if ( index < 0 ) return;
	if ( index >= m_TextStream.Count() ) m_TextStream.AddMultipleToTail( index - m_TextStream.Count() + 1 );
	m_TextStream[index] = ch;
	_dataChanged = true;
}

void TextEntry::ResetCursorBlink()
{
	_cursorBlink = false;
	_cursorNextBlinkTime = system()->GetTimeMillis() + _cursorBlinkRate;
}

void TextEntry::SetTextHidden( bool bHideText ) { _hideText = bHideText; Repaint(); }

int getCharWidth( HFont font, wchar_t ch )
{
	if ( iswprint( ch ) )
	{
		int a, b, c;
		surface()->GetCharABCwide( font, ch, a, b, c );
		return a + b + c;
	}
	return 0;
}

void TextEntry::CursorToPixelSpace( int cursorPos, int &cx, int &cy )
{
	int yStart = GetYStart();
	int x = DRAW_OFFSET_X, y = yStart;
	_pixelsIndent = 0;
	int lineBreakIndexIndex = 0;
	for ( int i = GetStartDrawIndex( lineBreakIndexIndex ); i < m_TextStream.Count(); ++i )
	{
		wchar_t ch = m_TextStream[i];
		if ( _hideText ) ch = '*';
		if ( cursorPos == i ) break;
		if ( m_LineBreaks.Count() && lineBreakIndexIndex < m_LineBreaks.Count() &&
			m_LineBreaks[lineBreakIndexIndex] == i )
		{
			AddAnotherLine( x, y );
			++lineBreakIndexIndex;
		}
		x += getCharWidth( _font, ch );
	}
	cx = x;
	cy = y;
}

int TextEntry::PixelToCursorSpace( int cx, int cy )
{
	_putCursorAtEnd = false;
	int fontTall = surface()->GetFontTall( _font );
	int yStart = GetYStart();
	int x = DRAW_OFFSET_X, y = yStart;
	_pixelsIndent = 0;
	int lineBreakIndexIndex = 0;
	int startIndex = GetStartDrawIndex( lineBreakIndexIndex );
	bool onRightLine = false;
	int i;
	for ( i = startIndex; i < m_TextStream.Count(); ++i )
	{
		wchar_t ch = m_TextStream[i];
		if ( _hideText ) ch = '*';
		if ( m_LineBreaks[lineBreakIndexIndex] == i )
		{
			AddAnotherLine( x, y );
			++lineBreakIndexIndex;
			if ( onRightLine )
			{
				_putCursorAtEnd = true;
				return i;
			}
		}
		if ( yStart > cy )
		{
			_putCursorAtEnd = true;
			onRightLine = true;
		}
		else if ( cy >= y && cy <= fontTall + y ) onRightLine = true;
		int wide = getCharWidth( _font, ch );
		if ( onRightLine )
		{
			if ( Panel::GetWide() >= cx )
			{
				if ( cx <= _pixelsIndent + 2 || yStart > cy ) return i;
			}
			if ( cx >= x && cx < x + wide )
				return cx < x + wide * 0.5 ? i : i + 1;
		}
		x += wide;
	}
	return i;
}

int TextEntry::DrawChar( wchar_t ch, HFont font, int index, int x, int y )
{
	int charWide = getCharWidth( font, ch );
	int fontTall = surface()->GetFontTall( font );
	if ( iswprint( ch ) )
	{
		int selection0 = -1, selection1 = -1;
		GetSelectedRange( selection0, selection1 );
		if ( index >= selection0 && index < selection1 )
		{
			VPANEL focus = input()->GetFocus();
			if ( HasFocus() || ( focus && ipanel()->HasParent( focus, GetVPanel() ) ) )
				surface()->DrawSetColor( _selectionColor );
			else surface()->DrawSetColor( _defaultSelectionBG2Color );
			surface()->DrawFilledRect( x, y, x + charWide, y + fontTall + 1 );
			surface()->DrawSetTextColor( _selectionTextColor );
		}
		surface()->DrawSetTextPos( x, y );
		surface()->DrawUnicodeChar( ch );
		return charWide;
	}
	return 0;
}

bool TextEntry::DrawCursor( int x, int y )
{
	if ( !_cursorBlink )
	{
		int cx, cy;
		CursorToPixelSpace( _cursorPos, cx, cy );
		surface()->DrawSetColor( _cursorColor );
		int fontTall = surface()->GetFontTall( _font );
		surface()->DrawFilledRect( cx, cy, cx + 1, cy + fontTall );
		return true;
	}
	return false;
}

bool TextEntry::NeedsEllipses( HFont font, int *pIndex )
{
	*pIndex = -1;
	int wide = 3;
	for ( int i = 0; i < m_TextStream.Count(); ++i )
	{
		wide += getCharWidth( font, m_TextStream[i] );
		if ( wide > _drawWidth )
		{
			*pIndex = i;
			return true;
		}
	}
	return false;
}

void TextEntry::PaintBackground()
{
	Color col = IsEnabled() ? GetBgColor() : _disabledBgColor;
	surface()->DrawSetColor( col );
	int wide, tall;
	Panel::GetSize( wide, tall );
	surface()->DrawFilledRect( 0, 0, wide, tall );
	HFont useFont = _font;
	surface()->DrawSetTextFont( useFont );
	col = IsEnabled() ? GetFgColor() : _disabledFgColor;
	surface()->DrawSetTextColor( col );
	_pixelsIndent = 0;
	int lineBreakIndexIndex = 0;
	int startIndex = GetStartDrawIndex( lineBreakIndexIndex );
	int x = _pixelsIndent + DRAW_OFFSET_X, y = GetYStart();
	if ( !_multiline && !_horizScrollingAllowed )
	{
		int endIndex = m_TextStream.Count();
		if ( ( !HasFocus() && IsEditable() ) || !IsEditable() )
		{
			int i;
			bool addEllipses = NeedsEllipses( useFont, &i );
			if ( addEllipses && !IsEditable() && m_bUseFallbackFont && m_hFallbackFont )
			{
				useFont = m_hFallbackFont;
				surface()->DrawSetTextFont( useFont );
				addEllipses = NeedsEllipses( useFont, &i );
			}
			if ( addEllipses )
			{
				int elipsisWidth = 3 * getCharWidth( useFont, '.' );
				while ( elipsisWidth > 0 && i >= 0 )
				{
					elipsisWidth -= getCharWidth( useFont, m_TextStream[i] );
					--i;
				}
				endIndex = i + 1;
			}
			if ( m_TextStream.Count() - endIndex == 1 || m_TextStream.Count() - endIndex == 2 )
				endIndex = m_TextStream.Count() - 3;
		}
		int i;
		for ( i = startIndex; i < endIndex; ++i )
		{
			wchar_t ch = m_TextStream[i];
			if ( _hideText ) ch = '*';
			x += DrawChar( ch, useFont, i, x, y );
		}
		if ( endIndex < m_TextStream.Count() )
		{
			x += DrawChar( '.', useFont, i, x, y );
			x += DrawChar( '.', useFont, i + 1, x, y );
			x += DrawChar( '.', useFont, i + 2, x, y );
		}
	}
	else
	{
		for ( int i = startIndex; i < m_TextStream.Count(); ++i )
		{
			wchar_t ch = m_TextStream[i];
			if ( _hideText ) ch = '*';
			if ( _multiline && m_LineBreaks[lineBreakIndexIndex] == i )
			{
				AddAnotherLine( x, y );
				++lineBreakIndexIndex;
			}
			x += DrawChar( ch, useFont, i, x, y );
		}
	}
	surface()->DrawSetColor( 50, 50, 50, 255 );
	if ( IsEnabled() && IsEditable() && HasFocus() )
	{
		surface()->DrawSetColor( 0, 0, 0, 255 );
		DrawCursor( x, y );
	}
}

void TextEntry::PerformLayout()
{
	Panel::PerformLayout();
	RecalculateLineBreaks();
	if ( _verticalScrollbar ) LayoutVerticalScrollBarSlider();
	Repaint();
}

void TextEntry::AddAnotherLine( int &cx, int &cy )
{
	cx = _pixelsIndent + DRAW_OFFSET_X;
	cy += surface()->GetFontTall( _font ) + 1;
}

void TextEntry::RecalculateLineBreaks()
{
	if ( !_multiline || _hideText ) return;
	if ( m_TextStream.Count() <= 0 ) return;

	HFont font = _font;
	int wide = Panel::GetWide() - 2;
	if ( _vertScrollBar )
	{
		wide -= _vertScrollBar->Panel::GetWide();
	}

	int charWidth;
	int x = DRAW_OFFSET_X, y = DRAW_OFFSET_Y;
	int wordStartIndex = 0;
	int wordLength = 0;
	bool hasWord = false;
	bool justStartedNewLine = true;
	bool wordStartedOnNewLine = true;
	int startChar;
	if ( _recalculateBreaksIndex <= 0 )
	{
		m_LineBreaks.RemoveAll();
		startChar = 0;
	}
	else
	{
		for ( int i = _recalculateBreaksIndex + 1; i < m_LineBreaks.Count(); )
		{
			m_LineBreaks.Remove( i );
		}
		startChar = m_LineBreaks[_recalculateBreaksIndex];
	}

	if ( m_TextStream[startChar] == '\r' || m_TextStream[startChar] == '\n' )
	{
		++startChar;
	}

	int i;
	for ( i = startChar; i < m_TextStream.Count(); ++i )
	{
		wchar_t ch = m_TextStream[i];
		if ( !iswspace( ch ) )
		{
			if ( !hasWord )
			{
				wordStartIndex = i;
				wordLength = 0;
				wordStartedOnNewLine = justStartedNewLine;
				hasWord = true;
			}
		}
		else
		{
			hasWord = false;
		}

		charWidth = getCharWidth( font, ch );
		if ( iswprint( ch ) )
		{
			justStartedNewLine = false;
		}

		if ( charWidth + x >= wide || ch == '\r' || ch == '\n' )
		{
			AddAnotherLine( x, y );
			justStartedNewLine = true;
			hasWord = false;
			if ( ch == '\r' || ch == '\n' )
			{
				m_LineBreaks.AddToTail( i );
			}
			else if ( wordStartedOnNewLine || iswspace( ch ) )
			{
				m_LineBreaks.AddToTail( i );
			}
			else
			{
				m_LineBreaks.AddToTail( wordStartIndex );
				i = wordStartIndex;
			}
		}
		x += charWidth;
	}

	_charCount = i - 1;
	m_LineBreaks.AddToTail( BUFFER_SIZE );
	LayoutVerticalScrollBarSlider();
}

void TextEntry::LayoutVerticalScrollBarSlider()
{
	if ( _vertScrollBar )
	{
		int wide, tall;
		Panel::GetSize( wide, tall );
		int ileft, iright, itop, ibottom;
		GetInset( ileft, iright, itop, ibottom );
		wide -= iright;
		_vertScrollBar->Panel::SetPos( wide - _scrollBarSize, 0 );
		_vertScrollBar->Panel::SetSize( _scrollBarSize, tall - ibottom - itop );
		int displayLines = tall / ( surface()->GetFontTall( _font ) + 1 );
		int numLines = m_LineBreaks.Count();
		if ( displayLines >= numLines )
		{
			_vertScrollBar->SetEnabled( false );
			_vertScrollBar->SetRange( 0, numLines );
			_vertScrollBar->SetRangeWindow( numLines );
			_vertScrollBar->SetValue( 0 );
		}
		else
		{
			_vertScrollBar->SetRange( 0, numLines );
			_vertScrollBar->SetRangeWindow( displayLines );
			_vertScrollBar->SetEnabled( true );
			_vertScrollBar->SetButtonPressedScrollValue( 1 );
			int val = _vertScrollBar->GetValue();
			int maxval = _vertScrollBar->GetValue() + displayLines;
			if ( val > GetCursorLine() )
			{
				while ( val > GetCursorLine() ) --val;
			}
			else if ( maxval <= GetCursorLine() )
			{
				while ( maxval <= GetCursorLine() ) ++maxval;
				val = maxval - displayLines;
			}
			_vertScrollBar->SetValue( val );
			_vertScrollBar->InvalidateLayout( false, false );
			_vertScrollBar->Repaint();
		}
	}
}

void TextEntry::SetEnabled( bool state ) { Panel::SetEnabled( state ); Repaint(); }

void TextEntry::SetMultiline( bool state ) { _multiline = state; }

void TextEntry::SetCatchEnterKey( bool state ) { _catchEnterKey = state; }

void TextEntry::SetVerticalScrollbar( bool state )
{
	_verticalScrollbar = state;
	if ( state )
	{
		if ( !_vertScrollBar )
		{
			_vertScrollBar = new ScrollBar( this, "ScrollBar", true );
			_vertScrollBar->Panel::AddActionSignalTarget( this );
		}
		_vertScrollBar->SetVisible( true );
	}
	else if ( _vertScrollBar ) _vertScrollBar->SetVisible( false );
	InvalidateLayout( false, false );
}

void TextEntry::SetEditable( bool state ) { _editable = state; }

void TextEntry::CreateEditMenu()
{
	delete m_pEditMenu;
	m_pEditMenu = new Menu( this, "EditMenu" );
	if ( _editable && !_hideText )
		m_pEditMenu->AddMenuItem( "#TextEntry_Cut", new KeyValues( "DoCutSelected" ), this, NULL );
	if ( !_hideText )
		m_pEditMenu->AddMenuItem( "#TextEntry_Copy", new KeyValues( "DoCopySelected" ), this, NULL );
	if ( _editable )
		m_pEditMenu->AddMenuItem( "#TextEntry_Paste", new KeyValues( "DoPaste" ), this, NULL );
	m_pEditMenu->SetVisible( false );
	m_pEditMenu->SetParent( this );
	m_pEditMenu->AddActionSignalTarget( this );
}

bool TextEntry::IsEditable() { return _editable && IsEnabled(); }

void TextEntry::OnMouseFocusTicked()
{
	if ( _mouseDragSelection ) OnCursorMoved( 0, 0 );
}

void TextEntry::OnCursorEntered() { _mouseDragSelection = false; }

void TextEntry::OnCursorExited() { if ( _mouseSelection ) _mouseDragSelection = true; }

void TextEntry::OnCursorMoved( int x, int y )
{
	if ( _mouseSelection )
	{
		int x, y;
		input()->GetCursorPos( x, y );
		Panel::ScreenToLocal( x, y );
		_cursorPos = PixelToCursorSpace( x, y );
		if ( !_cursorPos ) _putCursorAtEnd = false;
		if ( _cursorPos == _currentStartIndex )
		{
			if ( _cursorPos > 0 ) --_cursorPos;
			ScrollLeft();
			_cursorPos = _currentStartIndex;
		}
		if ( _select[1] != _cursorPos )
		{
			_select[1] = _cursorPos;
			Repaint();
		}
	}
}

void TextEntry::OnMousePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT )
	{
		SelectCheck();
		int x, y;
		input()->GetCursorPos( x, y );
		Panel::ScreenToLocal( x, y );
		_cursorIsAtEnd = _putCursorAtEnd;
		_cursorPos = PixelToCursorSpace( x, y );
		if ( !_cursorPos ) _putCursorAtEnd = false;
		input()->SetMouseCapture( GetVPanel() );
		_mouseSelection = true;
		if ( _select[0] < 0 ) _select[0] = _cursorPos;
		_select[1] = _cursorPos;
		ResetCursorBlink();
		RequestFocus( 0 );
		Repaint();
	}
	else if ( code == MOUSE_RIGHT )
	{
		CreateEditMenu();
		OpenEditMenu();
	}
}

void TextEntry::OnMouseReleased( MouseCode code )
{
	_mouseSelection = false;
	input()->SetMouseCapture( 0 );
	int cx0, cx1;
	if ( GetSelectedRange( cx0, cx1 ) && (const unsigned int &)cx1 == (const unsigned int &)cx0 ) _select[0] = -1;
}

void TextEntry::OnMouseDoublePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT )
	{
		OnMousePressed( code );
		GotoWordLeft();
		int selectSpot[2];
		selectSpot[0] = _cursorPos;
		GotoWordRight();
		selectSpot[1] = _cursorPos;
		if ( selectSpot[1] > 0 )
		{
			if ( iswspace( m_TextStream[selectSpot[1] - 1] ) )
			{
				--selectSpot[1];
				_cursorPos = selectSpot[1];
			}
			_select[0] = selectSpot[0];
			_select[1] = selectSpot[1];
			_mouseSelection = true;
		}
	}
}

void TextEntry::OnMouseCaptureLost() { _mouseSelection = false; }

void TextEntry::OnKeyCodeTyped( KeyCode code )
{
	_cursorIsAtEnd = _putCursorAtEnd;
	_putCursorAtEnd = false;
	bool shift = input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT );
	bool ctrl = input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL );
	bool alt = input()->IsKeyDown( KEY_LALT ) || input()->IsKeyDown( KEY_RALT );
	bool winkey = input()->IsKeyDown( KEY_LWIN ) || input()->IsKeyDown( KEY_RWIN );
	bool fallThrough = false;
	bool bUpdateCursorPos = true;
	(void)winkey;

	if ( ctrl )
	{
		switch ( code )
		{
		case KEY_C:
		case KEY_INSERT:
		{
			CopySelected();
			break;
		}
		case KEY_V:
		{
			DeleteSelected();
			Paste();
			break;
		}
		case KEY_X:
		{
			CopySelected();
			DeleteSelected();
			break;
		}
		case KEY_Z:
		{
			Undo();
			break;
		}
		case KEY_Y: // Forward through the common selection and notification path.
		{
			fallThrough = true;
			break;
		}
		case KEY_RIGHT:
		{
			GotoWordRight();
			break;
		}
		case KEY_LEFT:
		{
			GotoWordLeft();
			break;
		}
		case KEY_ENTER:
		{
			// Ctrl+Enter can insert a newline even when Enter goes to the parent.
			if ( _multiline )
			{
				DeleteSelected();
				SaveUndoState();
				InsertChar( '\n' );
			}
			if ( _sendNewLines )
			{
				PostActionSignal( new KeyValues( "TextNewLine" ) );
			}
			break;
		}
		case KEY_HOME:
		{
			GotoTextStart();
			break;
		}
		case KEY_END:
		{
			GotoTextEnd();
			break;
		}
		case KEY_A:
		{
			SelectAllText( false );
			bUpdateCursorPos = false;
			break;
		}
		default:
		{
			fallThrough = true;
			break;
		}
		}
	}
	else if ( alt )
	{
		fallThrough = true;
	}
	else
	{
		switch ( code )
		{
		case KEY_INSERT:
			if ( shift )
			{
				DeleteSelected();
				Paste();
			}
			else fallThrough = true;
			break;
		case KEY_DELETE:
			if ( shift )
			{
				CopySelected();
				DeleteSelected();
			}
			else Delete();
			break;
		case KEY_LEFT: GotoLeft(); break;
		case KEY_RIGHT: GotoRight(); break;
		case KEY_UP:
			if ( _multiline ) GotoUp();
			else fallThrough = true;
			break;
		case KEY_DOWN:
			if ( _multiline ) GotoDown();
			else fallThrough = true;
			break;
		case KEY_HOME:
			if ( _multiline ) GotoFirstOfLine();
			else GotoTextStart();
			break;
		case KEY_END: GotoEndOfLine(); break;
		case KEY_BACKSPACE:
			{
				int x0, x1;
				if ( GetSelectedRange( x0, x1 ) ) DeleteSelected();
				else Backspace();
			}
			break;
		case KEY_ENTER:
			if ( _catchEnterKey )
			{
				if ( _multiline )
				{
					DeleteSelected();
					SaveUndoState();
					InsertChar( '\n' );
				}
				else
				{
					static bool bIsShowing = false;
					bIsShowing = !bIsShowing;
					if ( bIsShowing )
						PostActionSignal( new KeyValues( "Command", "command", "ShowKeyboard" ) );
				}
			}
			else fallThrough = true;
			if ( _sendNewLines ) PostActionSignal( new KeyValues( "TextNewLine" ) );
			break;
		case KEY_PAGEUP:
			{
				int val = 0;
				if ( _vertScrollBar )
					val = _vertScrollBar->GetValue();
				if ( _multiline )
				{
					int displayLines = Panel::GetTall() / ( surface()->GetFontTall( _font ) + 1 );
					for ( int i = 0; i < displayLines; ++i ) GotoUp();
				}
				if ( _vertScrollBar )
				{
					int window = _vertScrollBar->GetRangeWindow();
					int newval = _vertScrollBar->GetValue();
					int linesToMove = window - ( val - newval );
					_vertScrollBar->SetValue( val - linesToMove - 1 );
				}
			}
			break;
		case KEY_PAGEDOWN:
			{
				int val = 0;
				if ( _vertScrollBar )
					val = _vertScrollBar->GetValue();
				if ( _multiline )
				{
					int displayLines = Panel::GetTall() / ( surface()->GetFontTall( _font ) + 1 );
					for ( int i = 0; i < displayLines; ++i ) GotoDown();
				}
				if ( _vertScrollBar )
				{
					int window = _vertScrollBar->GetRangeWindow();
					int newval = _vertScrollBar->GetValue();
					int linesToMove = window + ( val - newval );
					_vertScrollBar->SetValue( val + linesToMove + 1 );
				}
			}
			break;
		case KEY_TAB:
		case KEY_ESCAPE:
		case KEY_LSHIFT:
		case KEY_RSHIFT:
		case KEY_F1:
		case KEY_F2:
		case KEY_F3:
		case KEY_F4:
		case KEY_F5:
		case KEY_F6:
		case KEY_F7:
		case KEY_F8:
		case KEY_F9:
		case KEY_F10:
		case KEY_F11:
		case KEY_F12:
			fallThrough = true;
			break;
		default: return;
		}
	}
	if ( bUpdateCursorPos ) _select[1] = _cursorPos;
	if ( _dataChanged ) FireActionSignal();
	if ( fallThrough )
	{
		_putCursorAtEnd = _cursorIsAtEnd;
		Panel::OnKeyCodeTyped( code );
	}
}

void TextEntry::OnKeyTyped( wchar_t unichar )
{
	_cursorIsAtEnd = _putCursorAtEnd;
	_putCursorAtEnd = false;
	bool fallThrough = false;
	(void)fallThrough;
	if ( !iswprint( unichar ) || unichar == '\t' ) return;
	if ( !IsEditable() )
	{
		Panel::OnKeyTyped( unichar );
		return;
	}
	if ( unichar )
	{
		DeleteSelected();
		SaveUndoState();
		InsertChar( unichar );
	}
	_select[1] = _cursorPos;
	if ( _dataChanged ) FireActionSignal();
}

void TextEntry::OnMouseWheeled( int delta )
{
	if ( _vertScrollBar ) MoveScrollBar( delta );
	else Panel::OnMouseWheeled( delta );
}

void TextEntry::MoveScrollBar( int delta )
{
	if ( _vertScrollBar )
	{
		int val = _vertScrollBar->GetValue();
		val -= 3 * delta;
		_vertScrollBar->SetValue( val );
	}
}

void TextEntry::OnKeyFocusTicked()
{
	int time = system()->GetTimeMillis();
	if ( time > _cursorNextBlinkTime )
	{
		_cursorBlink = !_cursorBlink;
		_cursorNextBlinkTime = _cursorBlinkRate + time;
		Repaint();
	}
}

void TextEntry::SelectCheck()
{
	if ( !( HasFocus() && ( input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT ) ) ) )
		_select[0] = -1;
	else if ( _select[0] == -1 ) _select[0] = _cursorPos;
}

void TextEntry::SetMaximumCharCount( int maxChars ) { _maxCharCount = maxChars; }

int TextEntry::GetMaximumCharCount() { return _maxCharCount; }

void TextEntry::SetAutoProgressOnHittingCharLimit( bool state ) { m_bAutoProgressOnHittingCharLimit = state; }

void TextEntry::SetWrap( bool wrap ) { _wrap = wrap; }

void TextEntry::SendNewLine( bool send ) { _sendNewLines = send; }

bool TextEntry::IsLineBreak( int index )
{
	for ( int i = 0; i < m_LineBreaks.Count(); i++ )
	{
		if ( index == m_LineBreaks[i] ) return true;
	}
	return false;
}

void TextEntry::GotoLeft()
{
	SelectCheck();

	// A wrapped line has two cursor positions at the same index.
	if ( IsLineBreak( _cursorPos ) )
	{
		// Move to the previous line without consuming a character.
		if ( !_cursorIsAtEnd )
			_putCursorAtEnd = true;
	}

	if ( !_putCursorAtEnd && _cursorPos > 0 )
	{
		--_cursorPos;
	}

	ScrollLeft();

	ResetCursorBlink();
	Repaint();
}

void TextEntry::GotoRight()
{
	SelectCheck();
	if ( IsLineBreak( _cursorPos ) )
	{
		if ( _cursorIsAtEnd ) _putCursorAtEnd = false;
		else if ( _cursorPos < m_TextStream.Count() ) ++_cursorPos;
	}
	else
	{
		if ( _cursorPos < m_TextStream.Count() ) ++_cursorPos;
		if ( IsLineBreak( _cursorPos ) && !_cursorIsAtEnd ) _putCursorAtEnd = true;
	}
	ScrollRight();
	ResetCursorBlink();
	Repaint();
}

int TextEntry::GetCursorLine()
{
	int cursorLine;
	for ( cursorLine = 0; cursorLine < m_LineBreaks.Count(); ++cursorLine )
	{
		if ( _cursorPos < m_LineBreaks[cursorLine] )
		{
			break;
		}
	}
	if ( _putCursorAtEnd )
	{
		if ( _cursorPos != m_TextStream.Count() )
		{
			--cursorLine;
		}
	}
	return cursorLine;
}

void TextEntry::GotoDown()
{
	SelectCheck();
	if ( _cursorIsAtEnd )
	{
		--_cursorPos;
		if ( _cursorPos < 0 ) _cursorPos = 0;
	}
	int cx, cy;
	CursorToPixelSpace( _cursorPos, cx, cy );
	MoveCursor( GetCursorLine() + 1, cx );
	if ( !_putCursorAtEnd && _cursorIsAtEnd )
	{
		++_cursorPos;
		if ( _cursorPos > m_TextStream.Count() ) _cursorPos = m_TextStream.Count();
	}
	LayoutVerticalScrollBarSlider();
}

void TextEntry::GotoUp()
{
	SelectCheck();
	if ( _cursorIsAtEnd )
	{
		if ( GetCursorLine() == 1 )
		{
			_putCursorAtEnd = true;
			return;
		}
		--_cursorPos;
	}
	int cx, cy;
	CursorToPixelSpace( _cursorPos, cx, cy );
	MoveCursor( GetCursorLine() - 1, cx );
}

int TextEntry::GetYStart()
{
	if ( _multiline ) return DRAW_OFFSET_Y;
	int fontTall = surface()->GetFontTall( _font );
	return Panel::GetTall() / 2 - fontTall / 2;
}

void TextEntry::MoveCursor( int line, int pixelsAcross )
{
	if ( line < 0 ) line = 0;
	if ( line >= m_LineBreaks.Count() ) line = m_LineBreaks.Count() - 1;
	int yStart = GetYStart();
	int x = DRAW_OFFSET_X, y = yStart;
	_pixelsIndent = 0;
	int lineBreakIndexIndex = 0;
	int i;
	for ( i = 0; i < m_TextStream.Count(); ++i )
	{
		wchar_t ch = m_TextStream[i];
		if ( _hideText ) ch = '*';
		if ( m_LineBreaks[lineBreakIndexIndex] == i )
		{
			if ( line == lineBreakIndexIndex )
			{
				_putCursorAtEnd = true;
				_cursorPos = i;
				break;
			}
			AddAnotherLine( x, y );
			++lineBreakIndexIndex;
		}
		int charWidth = getCharWidth( _font, ch );
		if ( line == lineBreakIndexIndex && x + charWidth / 2 > pixelsAcross )
		{
			_cursorPos = i;
			break;
		}
		x += charWidth;
	}
	if ( i == m_TextStream.Count() ) GotoTextEnd();
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

void TextEntry::SetHorizontalScrolling( bool status ) { _horizScrollingAllowed = status; }

void TextEntry::ScrollLeft()
{
	if ( _multiline )
	{
		return;
	}

	if ( !_horizScrollingAllowed )
	{
		return;
	}

	if ( _cursorPos < _currentStartIndex )
	{
		if ( _cursorPos < 0 )
		{
			_cursorPos = 0;
		}
		_currentStartIndex = _cursorPos;
	}

	LayoutVerticalScrollBarSlider();
}

void TextEntry::ScrollLeftForResize()
{
	if ( !_multiline && _horizScrollingAllowed )
	{
		int nVal;
		while ( _currentStartIndex > 0 )
		{
			nVal = --_currentStartIndex;
			if ( IsCursorOffRightSideOfWindow( _cursorPos ) )
			{
				++_currentStartIndex;
				break;
			}
			if ( _currentStartIndex != nVal ) break;
		}
		LayoutVerticalScrollBarSlider();
	}
}

void TextEntry::ScrollRight()
{
	if ( _horizScrollingAllowed )
	{
		if ( !_multiline )
		{
			if ( IsCursorOffRightSideOfWindow( _cursorPos ) )
			{
				++_currentStartIndex;
				ScrollRight();
			}
		}
		LayoutVerticalScrollBarSlider();
	}
}

bool TextEntry::IsCursorOffRightSideOfWindow( int cursorPos )
{
	int cx, cy;
	CursorToPixelSpace( cursorPos, cx, cy );
	int wx = Panel::GetWide() - 1;
	if ( wx < 0 ) return false;
	return wx <= cx;
}

bool TextEntry::IsCursorOffLeftSideOfWindow( int cursorPos )
{
	int cx, cy;
	CursorToPixelSpace( cursorPos, cx, cy );
	return cx <= 0;
}

void TextEntry::GotoWordRight()
{
	SelectCheck();
	while ( ++_cursorPos < m_TextStream.Count() )
	{
		if ( iswspace( m_TextStream[_cursorPos] ) ) break;
	}
	while ( ++_cursorPos < m_TextStream.Count() )
	{
		if ( !iswspace( m_TextStream[_cursorPos] ) ) break;
	}
	if ( _cursorPos > m_TextStream.Count() ) _cursorPos = m_TextStream.Count();
	ScrollRight();
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

void TextEntry::GotoWordLeft()
{
	SelectCheck();
	if ( _cursorPos <= 0 ) return;
	while ( --_cursorPos >= 0 )
	{
		if ( !iswspace( m_TextStream[_cursorPos] ) ) break;
	}
	while ( --_cursorPos >= 0 )
	{
		if ( iswspace( m_TextStream[_cursorPos] ) ) break;
	}
	++_cursorPos;
	ScrollLeft();
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

void TextEntry::GotoTextStart()
{
	SelectCheck();
	_cursorPos = 0;
	_putCursorAtEnd = false;
	_currentStartIndex = 0;
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

void TextEntry::GotoTextEnd()
{
	SelectCheck();
	_putCursorAtEnd = true;
	_cursorPos = m_TextStream.Count();
	ScrollRight();
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

void TextEntry::GotoFirstOfLine()
{
	SelectCheck();
	_cursorPos = GetCurrentLineStart();
	_putCursorAtEnd = false;
	_currentStartIndex = _cursorPos;
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

int TextEntry::GetCurrentLineStart()
{
	if ( !_multiline ) return _currentStartIndex;
	if ( IsLineBreak( _cursorPos ) )
	{
		int i;
		for ( i = 0; i < m_LineBreaks.Count(); i++ )
			if ( _cursorPos == m_LineBreaks[i] ) break;
		if ( !_cursorIsAtEnd ) return _cursorPos;
		if ( i > 0 ) return m_LineBreaks[i - 1];
		return m_LineBreaks[0];
	}
	for ( int i = 0; i < m_LineBreaks.Count(); i++ )
	{
		if ( _cursorPos < m_LineBreaks[i] )
		{
			return i ? m_LineBreaks[i - 1] : 0;
		}
	}
	return 0;
}

void TextEntry::GotoEndOfLine()
{
	SelectCheck();
	_cursorPos = GetCurrentLineEnd();
	_putCursorAtEnd = true;
	ScrollRight();
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

int TextEntry::GetCurrentLineEnd()
{
	if ( IsLineBreak( _cursorPos ) )
	{
		int i;
		for ( i = 0; i < m_LineBreaks.Count() - 1; i++ )
			if ( _cursorPos == m_LineBreaks[i] ) break;
		if ( _cursorIsAtEnd ) return _cursorPos;
		if ( i == m_LineBreaks.Count() - 2 )
		{
		}
		else return m_LineBreaks[i + 1];
	}
	for ( int i = 0; i < m_LineBreaks.Count() - 1; ++i )
		if ( _cursorPos < m_LineBreaks[i] ) return m_LineBreaks[i];
	return m_TextStream.Count();
}

void TextEntry::InsertChar( wchar_t ch )
{
	if ( ch == '\r' ) return;
	if ( !_multiline && ch == '\n' ) return;
	if ( ch == '\t' ) return;
	if ( m_bAllowNumericInputOnly )
	{
		if ( !iswdigit( ch ) && (char)ch != '.' )
		{
			surface()->PlaySound( "Resource\\warning.wav" );
			return;
		}
	}
	if ( !m_bAllowNonAsciiCharacters )
	{
		if ( ch > 127 ) return;
	}
	if ( _maxCharCount >= 0 && _maxCharCount <= m_TextStream.Count() )
	{
		if ( _maxCharCount > 0 && _multiline && _wrap )
		{
			while ( m_TextStream.Count() > _maxCharCount )
			{
				if ( !_recalculateBreaksIndex ) RecalculateLineBreaks();
				if ( m_LineBreaks[0] > m_TextStream.Count() )
				{
					_recalculateBreaksIndex = -1;
					RecalculateLineBreaks();
				}
				if ( m_LineBreaks[0] + 1 < m_TextStream.Count() )
				{
					m_TextStream.RemoveMultiple( 0, m_LineBreaks[0] );
					if ( _cursorPos > m_TextStream.Count() ) _cursorPos = m_TextStream.Count();
					else
					{
						_cursorPos -= m_LineBreaks[0] + 1;
						if ( _cursorPos < 0 ) _cursorPos = 0;
					}
					if ( _select[0] >= 0 )
					{
						_select[0] -= m_LineBreaks[0] + 1;
						if ( _select[0] <= 0 ) _select[0] = -1;
						_select[1] -= m_LineBreaks[0] + 1;
						if ( _select[1] <= 0 ) _select[1] = -1;
					}
					for ( int i = m_TextStream.Count() - 1; i >= 0; --i )
						SetCharAt( m_TextStream[i], i + 1 );
					_recalculateBreaksIndex = -1;
					RecalculateLineBreaks();
				}
			}
		}
		else
		{
			surface()->PlaySound( "Resource\\warning.wav" );
			return;
		}
	}
	if ( _wrap )
	{
		SetCharAt( ch, m_TextStream.Count() );
		_cursorPos = m_TextStream.Count();
	}
	else
	{
		for ( int i = m_TextStream.Count() - 1; i >= _cursorPos; --i )
			SetCharAt( m_TextStream[i], i + 1 );
		SetCharAt( ch, _cursorPos );
		++_cursorPos;
	}
	if ( ch == '\n' ) RecalculateLineBreaks();
	if ( m_bAutoProgressOnHittingCharLimit && m_TextStream.Count() == _maxCharCount )
		RequestFocusNext( 0 );
	ScrollRight();
	_dataChanged = true;
	CalcBreakIndex();
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

void TextEntry::CalcBreakIndex()
{
	if ( _cursorPos == m_TextStream.Count() ) _recalculateBreaksIndex = m_LineBreaks.Count() - 2;
	else
	{
		_recalculateBreaksIndex = 0;
		while ( _cursorPos > m_LineBreaks[_recalculateBreaksIndex] ) ++_recalculateBreaksIndex;
		--_recalculateBreaksIndex;
	}
}

void TextEntry::InsertString( wchar_t *wszText )
{
	SaveUndoState();
	for ( const wchar_t *ch = wszText; *ch != 0; ++ch )
	{
		InsertChar( *ch );
	}
	if ( _dataChanged ) FireActionSignal();
}

void TextEntry::InsertString( const char *text )
{
	if ( *text == '#' )
	{
		wchar_t *wsz = localize()->Find( text );
		if ( wsz )
		{
			InsertString( wsz );
			return;
		}
	}
	wchar_t unicode[1024];
	localize()->ConvertANSIToUnicode( text, unicode, sizeof( unicode ) );
	InsertString( unicode );
}

void TextEntry::Backspace()
{
	if ( !IsEditable() ) return;
	if ( !_cursorPos ) return;
	if ( !m_TextStream.Count() ) return;
	SaveUndoState();
	for ( int i = _cursorPos; i < m_TextStream.Count(); ++i ) SetCharAt( m_TextStream[i], i - 1 );
	m_TextStream.Remove( m_TextStream.Count() - 1 );
	if ( _currentStartIndex == _cursorPos )
	{
		if ( _cursorPos > 5 ) _currentStartIndex = _cursorPos - 6;
		else _currentStartIndex = 0;
	}
	--_cursorPos;
	_dataChanged = true;
	CalcBreakIndex();
	LayoutVerticalScrollBarSlider();
	ResetCursorBlink();
	Repaint();
}

void TextEntry::DeleteSelected()
{
	if ( !IsEditable() ) return;
	if ( !m_TextStream.Count() ) return;
	int x0, x1;
	if ( !GetSelectedRange( x0, x1 ) ) return;
	SaveUndoState();
	int dif = x1 - x0;
	for ( int i = 0; i < dif; ++i ) m_TextStream.Remove( x0 );
	SelectNone();
	ResetCursorBlink();
	_dataChanged = true;
	_recalculateBreaksIndex = 0;
	m_LineBreaks.RemoveAll();
	_cursorPos = x0;
	m_LineBreaks.AddToTail( BUFFER_SIZE );
	CalcBreakIndex();
	LayoutVerticalScrollBarSlider();
}

void TextEntry::Delete()
{
	if ( !IsEditable() ) return;
	if ( !m_TextStream.Count() ) return;
	int x0, x1;
	if ( !GetSelectedRange( x0, x1 ) )
	{
		x0 = _cursorPos;
		x1 = x0 + 1;
		if ( x0 >= m_TextStream.Count() ) return;
	}
	SaveUndoState();
	int dif = x1 - x0;
	for ( int i = 0; i < dif; ++i ) m_TextStream.Remove( x0 );
	ResetCursorBlink();
	SelectNone();
	_recalculateBreaksIndex = 0;
	_dataChanged = true;
	m_LineBreaks.RemoveAll();
	_cursorPos = x0;
	m_LineBreaks.AddToTail( BUFFER_SIZE );
	CalcBreakIndex();
	LayoutVerticalScrollBarSlider();
}

void TextEntry::SelectNone() { _select[0] = -1; Repaint(); }

bool TextEntry::GetSelectedRange( int &cx0, int &cx1 )
{
	if ( _select[0] == -1 ) return false;
	cx0 = _select[0];
	cx1 = _select[1];
	int temp;
	if ( cx1 < cx0 )
	{
		temp = cx0;
		cx0 = cx1;
		cx1 = temp;
	}
	return true;
}

void TextEntry::OpenEditMenu()
{
	int cursorX, cursorY;
	input()->GetCursorPos( cursorX, cursorY );
	int x0, x1;
	if ( GetSelectedRange( x0, x1 ) )
	{
		m_pEditMenu->SetItemEnabled( "&Cut", true );
		m_pEditMenu->SetItemEnabled( "C&opy", true );
	}
	else
	{
		m_pEditMenu->SetItemEnabled( "&Cut", false );
		m_pEditMenu->SetItemEnabled( "C&opy", false );
	}
	m_pEditMenu->SetVisible( true );
	m_pEditMenu->RequestFocus( 0 );
	m_pEditMenu->InvalidateLayout( true, false );
	int menuWide, menuTall, wide, tall;
	m_pEditMenu->Panel::GetSize( menuWide, menuTall );
	surface()->GetScreenSize( wide, tall );
	if ( wide - menuWide > cursorX )
	{
		if ( tall - menuTall > cursorY )
			m_pEditMenu->Panel::SetPos( cursorX, cursorY );
		else
			m_pEditMenu->Panel::SetPos( cursorX, cursorY - menuTall );
	}
	else
	{
		if ( tall - menuTall > cursorY )
			m_pEditMenu->Panel::SetPos( cursorX - menuWide, cursorY );
		else
			m_pEditMenu->Panel::SetPos( cursorX - menuWide, cursorY - menuTall );
	}
	m_pEditMenu->RequestFocus( 0 );
}

void TextEntry::CutSelected()
{
	CopySelected();
	DeleteSelected();
	RequestFocus( 0 );
	if ( _dataChanged ) FireActionSignal();
}

void TextEntry::CopySelected()
{
	if ( _hideText ) return;
	int x0, x1;
	if ( GetSelectedRange( x0, x1 ) )
	{
		CUtlVector<wchar_t> buf;
		for ( int i = x0; i < x1; ++i )
		{
			if ( m_TextStream[i] == '\n' ) buf.AddToTail( '\r' );
			buf.AddToTail( m_TextStream[i] );
		}
		buf.AddToTail( 0 );
		system()->SetClipboardText( buf.Base(), x1 - x0 );
	}
	RequestFocus( 0 );
	if ( _dataChanged ) FireActionSignal();
}

void TextEntry::Paste()
{
	if ( _hideText ) return;
	if ( !IsEditable() ) return;
	CUtlVector<wchar_t> buf;
	int bufferSize = system()->GetClipboardTextCount();
	if ( !m_bAutoProgressOnHittingCharLimit )
		bufferSize = _maxCharCount > 0 ? _maxCharCount + 1 : system()->GetClipboardTextCount();
	buf.AddMultipleToTail( bufferSize );
	int len = system()->GetClipboardText( 0, buf.Base(), bufferSize * sizeof( wchar_t ) );
	if ( len <= 0 ) return;
	SaveUndoState();
	bool bHaveMovedFocusAwayFromCurrentEntry = false;
#if defined( __GNUC__ ) && !defined( __clang__ ) && !defined( _WIN32 )
	// Preserve the original indirect dispatch and subclass overrides.
	typedef void (*InsertCharFunc_t)( TextEntry *, wchar_t );
#endif
	for ( int i = 0; i < len && buf[i]; ++i )
	{
		if ( m_bAutoProgressOnHittingCharLimit )
			if ( _maxCharCount == m_TextStream.Count() )
			{
				RequestFocusNext( 0 );
				wchar_t *remainingText = &buf[i];
				system()->SetClipboardText( remainingText, len - i - 1 );
				if ( GetVParent() && ipanel()->GetCurrentKeyFocus( GetVParent() ) != GetVPanel() )
				{
					ipanel()->SendMessage( ipanel()->GetCurrentKeyFocus( GetVParent() ),
						new KeyValues( "DoPaste" ), GetVPanel() );
					bHaveMovedFocusAwayFromCurrentEntry = true;
				}
				break;
			}
#if defined( __GNUC__ ) && !defined( __clang__ ) && !defined( _WIN32 )
		((InsertCharFunc_t)(this->*&TextEntry::InsertChar))( this, buf[i] );
#else
		InsertChar( buf[i] );
#endif
	}
	if ( m_bAutoProgressOnHittingCharLimit ) system()->SetClipboardText( buf.Base(), bufferSize );
	_dataChanged = true;
	FireActionSignal();
	if ( !bHaveMovedFocusAwayFromCurrentEntry ) RequestFocus( 0 );
}

void TextEntry::Undo()
{
	_cursorPos = _undoCursorPos;
	m_TextStream.CopyArray( m_UndoTextStream.Base(), m_UndoTextStream.Count() );
	InvalidateLayout( false, false );
	Repaint();
	SelectNone();
}

void TextEntry::SaveUndoState()
{
	_undoCursorPos = _cursorPos;
	m_UndoTextStream.CopyArray( m_TextStream.Base(), m_TextStream.Count() );
}

int TextEntry::GetStartDrawIndex( int &lineBreakIndexIndex )
{
	int startIndex = 0;

	int numLines = m_LineBreaks.Count();
	int startLine = 0;

	// While dragging a selection, keep the cursor visible even if the
	// scrollbar has not moved yet.
	if ( _vertScrollBar && !_mouseDragSelection )
	{
		startLine = _vertScrollBar->GetValue();
	}
	else
	{
		// Font height plus one pixel of line spacing.

		HFont font = _font;
		int displayLines = Panel::GetTall() / ( surface()->GetFontTall( font ) + 1 );
		if ( displayLines < numLines )
		{
			int cursorLine = GetCursorLine();

			startLine = _currentStartLine;

			// Use the scrollbar value after any adjustment.
			if ( startLine > cursorLine )
			{
				startLine = cursorLine;

				if ( _vertScrollBar )
				{
					MoveScrollBar( 1 );
					startLine = _vertScrollBar->GetValue();
				}
			}

			else if ( startLine + displayLines <= cursorLine )
			{
				// Align the cursor with the last visible line.
				startLine = (int)( (unsigned int)cursorLine - displayLines + 1 );
				if ( _vertScrollBar )
				{
					MoveScrollBar( -1 );
					startLine = _vertScrollBar->GetValue();
				}
			}
		}
		else if ( !_multiline )
		{
			// Measure from the left inset to the cursor.

			int x = 3;
			for ( int i = _currentStartIndex; i < m_TextStream.Count(); ++i )
			{
				wchar_t ch = m_TextStream[i];
				if ( _hideText )
				{
					ch = '*';
				}

				// Stop at the insertion point.
				if ( _cursorPos == i )
				{
					break;
				}

				// Include both side bearings in the advance.
				x += getCharWidth( font, ch );
			}

			if ( Panel::GetWide() <= x )
			{
				++_currentStartIndex;
			}
			else if ( x <= 0 )
			{
				// Reveal one more character on the left.
				if ( _currentStartIndex > 0 )
					--_currentStartIndex;
			}
		}
	}

	if ( startLine > 0 )
	{
		lineBreakIndexIndex = startLine;
		if ( lineBreakIndexIndex != 0 && lineBreakIndexIndex < m_LineBreaks.Count() )
		{
			startIndex = m_LineBreaks[lineBreakIndexIndex - 1];
		}
	}

	if ( !_horizScrollingAllowed )
		return 0;

	_currentStartLine = startLine;
	if ( _multiline )
		return startIndex;
	else
		return _currentStartIndex;
}

void TextEntry::GetText( char *buf, int bufLen )
{
	if ( m_TextStream.Count() )
	{
		int nullTerminatorIndex = m_TextStream.AddToTail( 0 );
		localize()->ConvertUnicodeToANSI( m_TextStream.Base(), buf, bufLen );
		m_TextStream.FastRemove( nullTerminatorIndex );
	}
	else
	{
		buf[0] = 0;
	}
}

void TextEntry::GetText( wchar_t *wbuf, int bufLen )
{
	int len = m_TextStream.Count();
	if ( len )
	{
		int terminator = std::min( len, bufLen - 1 );
		wcsncpy( wbuf, m_TextStream.Base(), terminator );
		wbuf[terminator] = 0;
	}
	else wbuf[0] = 0;
}

void TextEntry::FireActionSignal()
{
	PostActionSignal( new KeyValues( "TextChanged" ) );
	_dataChanged = false;
	InvalidateLayout( false, false );
}

void TextEntry::SetFont( HFont font )
{
	_font = font;
	InvalidateLayout( false, false );
	Repaint();
}

void TextEntry::OnSliderMoved() { Repaint(); }

bool TextEntry::RequestInfo( KeyValues *outputData )
{
	if ( !stricmp( outputData->GetName(), "GetText" ) )
	{
		wchar_t wbuf[256];
		GetText( wbuf, 255 );
		outputData->SetWString( "text", wbuf );
		return true;
	}
	if ( !stricmp( outputData->GetName(), "GetState" ) )
	{
		wchar_t wbuf[64];
		GetText( wbuf, sizeof( wbuf ) );
		outputData->SetInt( "state", wcstol( wbuf, NULL, 10 ) );
		return true;
	}
	return Panel::RequestInfo( outputData );
}

void TextEntry::OnSetText( const wchar_t *text ) { SetText( text ); }

void TextEntry::OnSetState( int state )
{
	char buf[64];
	snprintf( buf, sizeof( buf ), "%d", state );
	SetText( buf );
}

void TextEntry::ApplySettings( KeyValues *inResourceData )
{
	Panel::ApplySettings( inResourceData );
	SetTextHidden( inResourceData->GetInt( "textHidden", 0 ) != 0 );
	SetEditable( inResourceData->GetInt( "editable", 1 ) != 0 );
	SetMaximumCharCount( inResourceData->GetInt( "maxchars", -1 ) );
	SetAllowNumericInputOnly( inResourceData->GetInt( "NumericInputOnly", 0 ) != 0 );
	SetAllowNonAsciiCharacters( inResourceData->GetInt( "unicode", 0 ) != 0 );
}

void TextEntry::GetSettings( KeyValues *outResourceData )
{
	Panel::GetSettings( outResourceData );
	outResourceData->SetInt( "textHidden", _hideText );
	outResourceData->SetInt( "editable", IsEditable() );
	outResourceData->SetInt( "maxchars", GetMaximumCharCount() );
	outResourceData->SetInt( "NumericInputOnly", m_bAllowNumericInputOnly );
	outResourceData->SetInt( "unicode", m_bAllowNonAsciiCharacters );
}

const char *TextEntry::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, bool textHidden, bool editable, bool unicode, bool NumericInputOnly, int maxchars",
		Panel::GetDescription() );
	return buf;
}

int TextEntry::GetNumLines() { return m_LineBreaks.Count(); }

void TextEntry::SetToFullHeight()
{
	PerformLayout();
	int wide, tall;
	Panel::GetSize( wide, tall );
	tall = m_LineBreaks.Count() * ( surface()->GetFontTall( _font ) + 1 ) + 3;
	Panel::SetSize( wide, tall );
	PerformLayout();
}

void TextEntry::SelectAllText( bool bResetCursorPos )
{
	if ( bResetCursorPos ) _cursorPos = 0;
	_select[0] = m_TextStream.Count() ? 0 : -1;
	_select[1] = m_TextStream.Count();
}

void TextEntry::SelectNoText() { _select[0] = -1; _select[1] = 0; }

void TextEntry::SetToFullWidth()
{
	if ( _multiline ) return;
	PerformLayout();
	int wide = 6;
	for ( int i = 0; i < m_TextStream.Count(); ++i )
		wide += getCharWidth( _font, m_TextStream[i] );
	int tall = surface()->GetFontTall( _font ) + 4;
	Panel::SetSize( wide, tall );
	PerformLayout();
}

void TextEntry::SelectAllOnFirstFocus( bool status ) { _selectAllOnFirstFocus = status; }

void TextEntry::OnSetFocus()
{
	if ( _selectAllOnFirstFocus )
	{
		_select[0] = 0;
		_select[1] = m_TextStream.Count();
		_selectAllOnFirstFocus = false;
		_cursorPos = m_TextStream.Count();
	}
	else if ( !input()->IsMouseDown( MOUSE_LEFT ) && !input()->IsMouseDown( MOUSE_RIGHT ) )
	{
		GotoTextEnd();
		SelectNone();
	}
	Panel::OnSetFocus();
}

void TextEntry::SetDrawWidth( int width ) { _drawWidth = width; }

int TextEntry::GetDrawWidth() { return _drawWidth; }

void TextEntry::SetAllowNonAsciiCharacters( bool state ) { m_bAllowNonAsciiCharacters = state; }

void TextEntry::SetAllowNumericInputOnly( bool state ) { m_bAllowNumericInputOnly = state; }

void TextEntry::SetUseFallbackFont( bool bState, HFont hFallback )
{
	m_bUseFallbackFont = bState;
	m_hFallbackFont = hFallback;
}

int TextEntry::GetTextLength() const { return m_TextStream.Count(); }
