#include "../../common/compiler.h"
#include "vgui_controls/RichText.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/ILocalize.h"
#include "vgui/ISystem.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include "vgui/Cursor.h"
#include <stdio.h>
#include "../../common/stricmp.h"
#include <wctype.h>
#include <wchar.h>
#include HLSDK_ALLOCA_HEADER

using namespace vgui2;

enum
{
	MAX_BUFFER_SIZE = 999999,
	SCROLLBAR_SIZE = 18,
	DRAW_OFFSET_X = 3,
	DRAW_OFFSET_Y = 1
};

namespace vgui2
{
class ClickPanel : public Panel
{
public:
	class ClickPanel_RegisterMap
	{
	public:
		ClickPanel_RegisterMap() { ClickPanel::ChainToMap(); }
	};
	ClickPanel_RegisterMap m_RegisterClass;
private:
	int _textIndex;
public:
	static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		PanelMessageMap *map = FindOrAddPanelMessageMap( GetPanelClassName() );
		MessageMapItem_t entry;
		entry.name = scriptname;
		entry.func = function;
		entry.numParams = paramCount;
		entry.firstParamType = (DataType_t)p1type;
		entry.firstParamName = p1name;
		entry.secondParamType = (DataType_t)p2type;
		entry.secondParamName = p2name;
		entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
		map->entries.AddToTail( entry );
	}
	static void ChainToMap()
	{
		static bool chained = false;
		if ( chained )
			return;

		chained = true;
		PanelMessageMap *map = FindOrAddPanelMessageMap( GetPanelClassName() );
		map->pfnClassName = GetPanelClassName;
		if ( map && GetPanelBaseClassName() )
		{
			map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
		}
	}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "ClickPanel"; }
	static const char *GetPanelBaseClassName() { return "Panel"; }
	ClickPanel( Panel *parent );
	void SetTextIndex( int index ) { _textIndex = index; }
	int GetTextIndex() { return _textIndex; }
	virtual void OnMousePressed( MouseCode code )
	{
		if ( code == MOUSE_LEFT )
		{
			PostActionSignal( new KeyValues( "ClickPanel", "index", _textIndex ) );
		}
	}
};
}


RichText::RichText( Panel *parent, const char *panelName, bool bTrustedInput ) : Panel( parent, panelName )
{
	m_TextStream.SetGrowSize( 128 );
	_font = 0;
	m_bTrustInput = bTrustedInput;
	m_bRecalcLineBreaks = true;
	m_pszInitialText = NULL;
	_cursorPos = 0;
	_mouseSelection = false;
	_mouseDragSelection = false;
	_vertScrollBar = new ScrollBar( this, "ScrollBar", true );
	_vertScrollBar->AddActionSignalTarget( this );
	_recalcSavedRenderState = true;
	_maxCharCount = 65536;
	AddActionSignalTarget( this );
	_select[0] = -1;
	_select[1] = -1;
	m_pEditMenu = NULL;
	SetCursor( dc_ibeam );
	GotoTextEnd();
	_defaultTextColor = Color( 0, 0, 0, 0 );
	InvalidateLineBreakStream();
	if ( IsProportional() )
	{
		int width, height, sw, sh;
		GetProportionalBase( width, height );
		surface()->GetScreenSize( sw, sh );
		_scrollBarSize = (int)(float)( SCROLLBAR_SIZE * ( (float)sw / (float)width ) );
		_drawOffsetX = (int)(float)( DRAW_OFFSET_X * ( (float)sw / (float)width ) );
		_drawOffsetY = (int)(float)( DRAW_OFFSET_Y * ( (float)sw / (float)width ) );
	}
	else
	{
		_scrollBarSize = SCROLLBAR_SIZE;
		_drawOffsetX = DRAW_OFFSET_X;
		_drawOffsetY = DRAW_OFFSET_Y;
	}
	TFormatStream stream;
	stream.color = Color( 0, 0, 0, 0 );
	stream.pixelsIndent = 0;
	stream.textStreamIndex = 0;
	stream.textClickable = false;
	m_FormatStream.AddToTail( stream );
}

RichText::~RichText()
{
	delete [] m_pszInitialText;
	delete m_pEditMenu;
}

void RichText::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	_font = pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() );
	SetFgColor( GetSchemeColor( "WindowFgColor", pScheme ) );
	SetBgColor( GetSchemeColor( "WindowBgColor", pScheme ) );
	_disabledFgColor = GetSchemeColor( "WindowDisabledFgColor", pScheme );
	_selectionTextColor = GetSchemeColor( "SelectionFgColor", GetFgColor(), pScheme );
	_selectionColor = GetSchemeColor( "SelectionBgColor", pScheme );
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
}

void RichText::SetFgColor( Color color )
{
	Panel::SetFgColor( color );
	if ( m_FormatStream.Count() == 1 && m_FormatStream[0].color == _defaultTextColor )
		m_FormatStream[0].color = color;
}

void RichText::OnKillFocus()
{
	bool mouseRightClicked = input()->WasMousePressed( MOUSE_RIGHT );
	bool mouseRightUp = input()->WasMouseReleased( MOUSE_RIGHT );
	bool mouseRightDown = input()->IsMouseDown( MOUSE_RIGHT );
	if ( mouseRightClicked || mouseRightUp || mouseRightDown )
	{
		int start, end;
		if ( GetSelectedRange( start, end ) )
		{
			int startX, startY;
			CursorToPixelSpace( start, startX, startY );
			int endX, endY;
			CursorToPixelSpace( end, endX, endY );
			int cursorX, cursorY;
			input()->GetCursorPos( cursorX, cursorY );
			ScreenToLocal( cursorX, cursorY );
			int fontTall = surface()->GetFontTall( _font );
			endY += fontTall;
			if ( startY < cursorY && endY > cursorY ) return;
		}
	}
	SelectNone();
	Panel::OnKillFocus();
}

void RichText::OnSizeChanged( int newWide, int newTall )
{
	Panel::OnSizeChanged( newWide, newTall );
	_invalidateVerticalScrollbarSlider = true;
	InvalidateLineBreakStream();
	InvalidateLayout( false, false );
}

void RichText::SetText( const char *text )
{
	if ( !text ) text = "";
	if ( text[0] == '#' )
	{
		wchar_t *wsz = localize()->Find( text );
		if ( wsz )
		{
			SetText( wsz );
			return;
		}
	}
	wchar_t unicode[1024];
	localize()->ConvertANSIToUnicode( text, unicode, sizeof( unicode ) );
	SetText( unicode );
}

void RichText::SetText( const wchar_t *text )
{
	m_FormatStream.RemoveAll();
	TFormatStream stream;
	stream.color = GetFgColor();
	stream.pixelsIndent = 0;
	stream.textClickable = false;
	stream.textStreamIndex = 0;
	m_FormatStream.AddToTail( stream );
	m_TextStream.RemoveAll();
	if ( text )
	{
		int textLen = wcslen( text );
		m_TextStream.EnsureCapacity( textLen );
		for ( int i = 0; i < textLen; ++i )
		{
			m_TextStream.AddToTail( text[i] );
		}
	}
	GotoTextStart();
	SelectNone();
	InvalidateLineBreakStream();
	InvalidateLayout( false, false );
}

void RichText::CursorToPixelSpace( int cursorPos, int &cx, int &cy )
{
	_pixelsIndent = 0;
	int yStart = _drawOffsetY;
	int x = _drawOffsetX, y = yStart;
	int lineBreakIndexIndex;
	for ( int i = GetStartDrawIndex( lineBreakIndexIndex ); i < m_TextStream.Count(); ++i )
	{
		wchar_t ch = m_TextStream[i];
		if ( cursorPos == i )
		{
			if ( m_LineBreaks[lineBreakIndexIndex] == i ) AddAnotherLine( x, y );
			break;
		}
		if ( m_LineBreaks[lineBreakIndexIndex] == i )
		{
			AddAnotherLine( x, y );
			lineBreakIndexIndex++;
		}
		x += surface()->GetCharacterWidth( _font, ch );
	}
	cx = x;
	cy = y;
}

int RichText::PixelToCursorSpace( int cx, int cy )
{
	int fontTall = surface()->GetFontTall( _font );
	int yStart = _drawOffsetY;
	int x = _drawOffsetX, y = yStart;
	_pixelsIndent = 0;
	int lineBreakIndexIndex;
	int startIndex = GetStartDrawIndex( lineBreakIndexIndex );
	if ( _recalcSavedRenderState ) RecalculateDefaultState( startIndex );
	_pixelsIndent = m_CachedRenderState.pixelsIndent;
	_currentTextClickable = m_CachedRenderState.textClickable;
	bool onRightLine = false;
	int i;
	for ( i = startIndex; i < m_TextStream.Count(); ++i )
	{
		wchar_t ch = m_TextStream[i];
		if ( m_LineBreaks[lineBreakIndexIndex] == i )
		{
			AddAnotherLine( x, y );
			lineBreakIndexIndex++;
			if ( onRightLine ) return i;
		}
		if ( cy < yStart ) onRightLine = true;
		else if ( cy >= y && cy < y + fontTall + _drawOffsetY ) onRightLine = true;
		int wide = surface()->GetCharacterWidth( _font, ch );
		if ( onRightLine )
		{
			if ( cx <= GetWide() )
			{
				if ( cx < _drawOffsetX + _pixelsIndent || cy < yStart ) return i;
			}
			if ( cx >= x && cx < x + wide )
			{
				if ( cx < x + wide * 0.5f ) return i;
				return i + 1;
			}
		}
		x += wide;
	}
	return i;
}

int RichText::DrawChar( wchar_t ch, TRenderState &renderState, HFont font, int index )
{
	if ( iswprint( ch ) )
	{
		int charWide = surface()->GetCharacterWidth( font, ch );
		int fontTall = surface()->GetFontTall( font );
		int selection0 = -1, selection1 = -1;
		GetSelectedRange( selection0, selection1 );
		if ( index >= selection0 && index < selection1 )
		{
			surface()->DrawSetColor( _selectionColor );
			surface()->DrawFilledRect( renderState.x, renderState.y, renderState.x + charWide, renderState.y + fontTall + 1 );
			surface()->DrawSetTextColor( _selectionTextColor );
		}
		else
		{
			surface()->DrawSetTextColor( renderState.textColor );
		}
		surface()->DrawSetTextPos( renderState.x, renderState.y );
		surface()->DrawUnicodeChar( ch );
		return charWide;
	}
	return 0;
}

void RichText::FinishingURL( int x, int y )
{
	ClickPanel *clickPanel = _clickableTextPanels[_clickableTextIndex];
	if ( clickPanel )
	{
		int px, py;
		clickPanel->GetPos( px, py );
		int fontTall = surface()->GetFontTall( _font );
		clickPanel->SetSize( x - px, y - py + fontTall );
		clickPanel->SetVisible( true );
	}
}

void RichText::PaintBackground()
{
	Color col = GetBgColor();
	surface()->DrawSetColor( col );
	int wide, tall;
	GetSize( wide, tall );
	surface()->DrawFilledRect( 0, 0, wide, tall );
	surface()->DrawSetTextFont( _font );
	for ( int j = 0; j < _clickableTextPanels.GetCount(); ++j )
		_clickableTextPanels[j]->SetVisible( false );
	if ( !m_TextStream.Count() ) return;

	int lineBreakIndexIndex;
	int startIndex = GetStartDrawIndex( lineBreakIndexIndex );
	_currentTextClickable = false;
	_clickableTextIndex = GetClickableTextIndexStart( startIndex );
	if ( _recalcSavedRenderState ) RecalculateDefaultState( startIndex );
	TRenderState renderState = m_CachedRenderState;
	_pixelsIndent = m_CachedRenderState.pixelsIndent;
	_currentTextClickable = m_CachedRenderState.textClickable;
	renderState.textClickable = _currentTextClickable;
	renderState.textColor = m_FormatStream[renderState.formatStreamIndex++].color;
	if ( renderState.textClickable ) _clickableTextIndex = startIndex;
	renderState.x = _drawOffsetX + _pixelsIndent;
	renderState.y = _drawOffsetY;
	for ( int i = startIndex; i < m_TextStream.Count() && renderState.y < tall; ++i )
	{
		wchar_t ch = m_TextStream[i];
		if ( UpdateRenderState( i, renderState ) )
		{
			if ( _currentTextClickable != renderState.textClickable )
			{
				if ( renderState.textClickable )
				{
					++_clickableTextIndex;
					ClickPanel *clickPanel = _clickableTextPanels[_clickableTextIndex];
					if ( clickPanel ) clickPanel->SetPos( renderState.x, renderState.y );
				}
				else
				{
					FinishingURL( renderState.x, renderState.y );
				}
				_currentTextClickable = renderState.textClickable;
			}
		}
		if ( m_LineBreaks[lineBreakIndexIndex] == i )
		{
			if ( _currentTextClickable ) FinishingURL( renderState.x, renderState.y );
			AddAnotherLine( renderState.x, renderState.y );
			++lineBreakIndexIndex;
			if ( renderState.textClickable )
			{
				++_clickableTextIndex;
				ClickPanel *clickPanel = _clickableTextPanels[_clickableTextIndex];
				if ( clickPanel ) clickPanel->SetPos( renderState.x, renderState.y );
			}
		}
		renderState.x += DrawChar( ch, renderState, _font, i );
	}
	if ( renderState.textClickable ) FinishingURL( renderState.x, renderState.y );
}

int RichText::GetClickableTextIndexStart( int startIndex )
{
	for ( int i = 0; i < _clickableTextPanels.GetCount(); ++i )
	{
		if ( _clickableTextPanels[i]->GetTextIndex() > startIndex ) return i - 1;
	}
	return -1;
}

void RichText::RecalculateDefaultState( int startIndex )
{
	if ( !m_TextStream.Count() ) return;
	m_CachedRenderState.textColor = GetFgColor();
	_pixelsIndent = 0;
	_currentTextClickable = false;
	_clickableTextIndex = GetClickableTextIndexStart( startIndex );
	GenerateRenderStateForTextStreamIndex( startIndex, m_CachedRenderState );
	_recalcSavedRenderState = false;
}

bool RichText::UpdateRenderState( int textStreamPos, TRenderState &renderState )
{
	if ( m_FormatStream.IsValidIndex( renderState.formatStreamIndex ) &&
		m_FormatStream[renderState.formatStreamIndex].textStreamIndex == textStreamPos )
	{
		renderState.textColor = m_FormatStream[renderState.formatStreamIndex].color;
		renderState.textClickable = m_FormatStream[renderState.formatStreamIndex].textClickable;
		int indentChange = m_FormatStream[renderState.formatStreamIndex].pixelsIndent - renderState.pixelsIndent;
		renderState.pixelsIndent = m_FormatStream[renderState.formatStreamIndex].pixelsIndent;
		if ( indentChange ) renderState.x = renderState.pixelsIndent + _drawOffsetX;
		_pixelsIndent = renderState.pixelsIndent;
		++renderState.formatStreamIndex;
		return true;
	}
	return false;
}

int RichText::FindFormatStreamIndexForTextStreamPos( int textStreamIndex )
{
	int formatStreamIndex = 0;
	while ( m_FormatStream.IsValidIndex( formatStreamIndex ) )
	{
		if ( m_FormatStream.Element( formatStreamIndex ).textStreamIndex > textStreamIndex ) break;
		++formatStreamIndex;
	}
	--formatStreamIndex;
	if ( !m_FormatStream.IsValidIndex( formatStreamIndex ) ) formatStreamIndex = 0;
	return formatStreamIndex;
}

void RichText::GenerateRenderStateForTextStreamIndex( int textStreamIndex, TRenderState &renderState )
{
	renderState.formatStreamIndex = FindFormatStreamIndexForTextStreamPos( textStreamIndex );
	renderState.textColor = m_FormatStream[renderState.formatStreamIndex].color;
	renderState.pixelsIndent = m_FormatStream[renderState.formatStreamIndex].pixelsIndent;
	renderState.textClickable = m_FormatStream[renderState.formatStreamIndex].textClickable;
}

void RichText::OnThink()
{
	if ( m_bRecalcLineBreaks )
	{
		_recalcSavedRenderState = true;
		RecalculateLineBreaks();
		if ( _invalidateVerticalScrollbarSlider ) LayoutVerticalScrollBarSlider();
	}
}

void RichText::PerformLayout()
{
	Panel::PerformLayout();
	Repaint();
}

void RichText::InsertColorChange( Color col )
{
	TFormatStream &prevItem = m_FormatStream[m_FormatStream.Count() - 1];
	if ( prevItem.color == col ) return;
	if ( prevItem.textStreamIndex == m_TextStream.Count() )
	{
		prevItem.color = col;
	}
	else
	{
		TFormatStream streamItem = prevItem;
		streamItem.color = col;
		streamItem.textStreamIndex = m_TextStream.Count();
		m_FormatStream.AddToTail( streamItem );
	}
}

void RichText::InsertIndentChange( int pixelsIndent )
{
	pixelsIndent = pixelsIndent > 255 ? 255 : pixelsIndent;
	if ( pixelsIndent < 0 ) pixelsIndent = 0;
	TFormatStream &prevItem = m_FormatStream[m_FormatStream.Count() - 1];
	if ( prevItem.pixelsIndent == pixelsIndent ) return;
	if ( prevItem.textStreamIndex == m_TextStream.Count() )
	{
		prevItem.pixelsIndent = pixelsIndent;
	}
	else
	{
		TFormatStream streamItem = prevItem;
		streamItem.textStreamIndex = m_TextStream.Count();
		streamItem.pixelsIndent = pixelsIndent;
		m_FormatStream.AddToTail( streamItem );
	}
}

void RichText::InsertClickableTextStart( const char *pchClickAction )
{
	TFormatStream &prevItem = m_FormatStream[m_FormatStream.Count() - 1];
	if ( !prevItem.textClickable )
	{
		if ( prevItem.textStreamIndex == m_TextStream.Count() )
		{
			prevItem.textClickable = true;
		}
		else
		{
			TFormatStream streamItem = prevItem;
			streamItem.textClickable = true;
			streamItem.textStreamIndex = m_TextStream.Count();
			m_FormatStream.AddToTail( streamItem );
		}
	}
	InvalidateLineBreakStream();
	InvalidateLayout( false, false );
}

void RichText::InsertClickableTextEnd()
{
	TFormatStream &prevItem = m_FormatStream[m_FormatStream.Count() - 1];
	if ( !prevItem.textClickable ) return;
	if ( prevItem.textStreamIndex == m_TextStream.Count() )
	{
		prevItem.textClickable = false;
	}
	else
	{
		TFormatStream streamItem = prevItem;
		streamItem.textStreamIndex = m_TextStream.Count();
		streamItem.textClickable = false;
		m_FormatStream.AddToTail( streamItem );
	}
}

void RichText::AddAnotherLine( int &cx, int &cy )
{
	cx = _drawOffsetX + _pixelsIndent;
	cy += surface()->GetFontTall( _font ) + _drawOffsetY;
}

void RichText::RecalculateLineBreaks()
{
	m_bRecalcLineBreaks = false;
	_recalcSavedRenderState = true;
	if ( !m_TextStream.Count() ) return;

	HFont font = _font;
	int wide = GetWide();
	if ( _vertScrollBar->IsVisible() ) wide -= _vertScrollBar->GetWide();
	int charWidth;
	int x = _drawOffsetX, y = _drawOffsetY;
	int wordStartIndex = 0;
	int wordLength = 0;
	bool hasWord = false;
	bool justStartedNewLine = true;
	bool wordStartedOnNewLine = true;
	int startChar = 0;
	if ( _recalculateBreaksIndex <= 0 )
	{
		m_LineBreaks.RemoveAll();
	}
	else
	{
		for ( int i = _recalculateBreaksIndex + 1; i < m_LineBreaks.Count(); )
			m_LineBreaks.Remove( i );
		startChar = m_LineBreaks[_recalculateBreaksIndex];
	}
	if ( m_TextStream[startChar] == '\r' || m_TextStream[startChar] == '\n' ) ++startChar;
	int clickableTextNum = GetClickableTextIndexStart( startChar ) + 1;
	TRenderState renderState;
	GenerateRenderStateForTextStreamIndex( startChar, renderState );
	_currentTextClickable = false;
	for ( int i = startChar; i < m_TextStream.Count(); ++i )
	{
		wchar_t ch = m_TextStream[i];
		renderState.x = x;
		if ( UpdateRenderState( i, renderState ) )
		{
			x = renderState.x;
			int preI = i;
			if ( _currentTextClickable != renderState.textClickable )
			{
				if ( renderState.textClickable )
				{
					if ( clickableTextNum >= _clickableTextPanels.GetCount() )
						_clickableTextPanels.AddElement( new ClickPanel( this ) );
					ClickPanel *clickPanel = _clickableTextPanels[clickableTextNum++];
					clickPanel->SetTextIndex( preI );
				}
				_currentTextClickable = renderState.textClickable;
			}
		}
		if ( !iswspace( ch ) )
		{
			if ( !hasWord )
			{
				wordStartIndex = i;
				wordLength = 0;
				wordStartedOnNewLine = justStartedNewLine;
				hasWord = true;
			}
			++wordLength;
		}
		else
		{
			hasWord = false;
		}
		charWidth = surface()->GetCharacterWidth( font, ch );
		if ( iswprint( ch ) ) justStartedNewLine = false;
		if ( x + charWidth >= wide || ch == '\r' || ch == '\n' )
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
				if ( renderState.textClickable )
				{
					int oldIndex = _clickableTextPanels[clickableTextNum-1]->GetTextIndex();
					if ( clickableTextNum >= _clickableTextPanels.GetCount() )
						_clickableTextPanels.AddElement( new ClickPanel( this ) );
					ClickPanel *clickPanel = _clickableTextPanels[clickableTextNum++];
					clickPanel->SetTextIndex( oldIndex );
				}
			}
			else
			{
				m_LineBreaks.AddToTail( wordStartIndex );
				i = wordStartIndex;
			}
		}
		x += charWidth;
	}
	m_LineBreaks.AddToTail( MAX_BUFFER_SIZE );
	_invalidateVerticalScrollbarSlider = true;
}

void RichText::LayoutVerticalScrollBarSlider()
{
	_invalidateVerticalScrollbarSlider = false;
	if ( !_vertScrollBar->IsVisible() ) return;
	int previousValue = _vertScrollBar->GetValue();
	bool bCurrentlyAtEnd = false;
	int rmin, rmax;
	_vertScrollBar->GetRange( rmin, rmax );
	if ( rmax && rmin + previousValue + _vertScrollBar->GetRangeWindow() == rmax )
	{
		bCurrentlyAtEnd = true;
	}
	int wide, tall, ileft, iright, itop, ibottom;
	GetSize( wide, tall );
	GetInset( ileft, iright, itop, ibottom );
	wide -= iright;
	_vertScrollBar->SetPos( wide - _scrollBarSize - 1, 0 );
	_vertScrollBar->SetSize( _scrollBarSize, tall - ibottom - itop );
	int displayLines = tall / ( surface()->GetFontTall( _font ) + _drawOffsetY );
	int numLines = m_LineBreaks.Count();
	if ( !( displayLines < numLines && displayLines != 0 ) )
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
		if ( bCurrentlyAtEnd ) _vertScrollBar->SetValue( numLines - displayLines );
		_vertScrollBar->InvalidateLayout( false, false );
		_vertScrollBar->Repaint();
	}
}

void RichText::SetVerticalScrollbar( bool state )
{
	if ( _vertScrollBar->IsVisible() != state )
	{
		_vertScrollBar->SetVisible( state );
		InvalidateLayout( false, false );
	}
}

void RichText::CreateEditMenu()
{
	delete m_pEditMenu;
	m_pEditMenu = new Menu( this, "EditMenu" );
	m_pEditMenu->AddMenuItem( "C&opy", new KeyValues( "DoCopySelected" ), this, NULL );
	m_pEditMenu->SetVisible( false );
	m_pEditMenu->SetParent( this );
	m_pEditMenu->AddActionSignalTarget( this );
}

void RichText::OnMouseFocusTicked()
{
	if ( _mouseDragSelection ) OnCursorMoved( 0, 0 );
}

void RichText::OnCursorEntered()
{
	_mouseDragSelection = false;
}

void RichText::OnCursorExited()
{
	if ( _mouseSelection ) _mouseDragSelection = true;
}

void RichText::OnCursorMoved( int x, int y )
{
	if ( _mouseSelection )
	{
		int x, y;
		input()->GetCursorPos( x, y );
		ScreenToLocal( x, y );
		_cursorPos = PixelToCursorSpace( x, y );
		if ( _select[1] != _cursorPos )
		{
			_select[1] = _cursorPos;
			Repaint();
		}
	}
}

void RichText::OnMousePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT )
	{
		SelectNone();
		int x, y;
		input()->GetCursorPos( x, y );
		ScreenToLocal( x, y );
		_cursorPos = PixelToCursorSpace( x, y );
		input()->SetMouseCapture( GetVPanel() );
		_mouseSelection = true;
		if ( _select[0] < 0 ) _select[0] = _cursorPos;
		_select[1] = _cursorPos;
		RequestFocus( 0 );
		Repaint();
	}
	else if ( code == MOUSE_RIGHT )
	{
		CreateEditMenu();
		OpenEditMenu();
	}
}

void RichText::OnMouseReleased( MouseCode code )
{
	_mouseSelection = false;
	input()->SetMouseCapture( 0 );
	int cx0, cx1;
	if ( GetSelectedRange( cx0, cx1 ) && cx0 == cx1 ) _select[0] = -1;
}

void RichText::OnMouseDoublePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT )
	{
		// Preserve the virtual call through the original mouse-press slot.
		( this->*&RichText::OnMousePressed )( code );
		int selectSpot[2];
		GotoWordLeft();
		selectSpot[0] = _cursorPos;
		GotoWordRight();
		if ( _cursorPos > 0 && _cursorPos <= m_TextStream.Count() && iswspace( m_TextStream[_cursorPos - 1] ) )
		{
			_cursorPos--;
		}
		selectSpot[1] = _cursorPos;
		_select[0] = selectSpot[0];
		_select[1] = selectSpot[1];
		_mouseSelection = true;
	}
}

void RichText::OnMouseCaptureLost()
{
	_mouseSelection = false;
}

void RichText::OnKeyCodeTyped( KeyCode code )
{
	bool shift = input()->IsKeyDown( KEY_LSHIFT ) || input()->IsKeyDown( KEY_RSHIFT );
	bool ctrl = input()->IsKeyDown( KEY_LCONTROL ) || input()->IsKeyDown( KEY_RCONTROL );
	bool alt = input()->IsKeyDown( KEY_LALT ) || input()->IsKeyDown( KEY_RALT );
	bool winkey = input()->IsKeyDown( KEY_LWIN ) || input()->IsKeyDown( KEY_RWIN );
	bool fallThrough = false;
	if ( ctrl )
	{
		switch ( code )
		{
		case KEY_C:
		case KEY_X:
		case KEY_INSERT:
			CopySelected();
			break;
		case KEY_HOME:
		case KEY_PAGEUP:
			GotoTextStart();
			break;
		case KEY_END:
		case KEY_PAGEDOWN:
			GotoTextEnd();
			break;
		default:
			fallThrough = true;
			break;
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
		case KEY_ENTER:
		case KEY_TAB:
		case KEY_ESCAPE:
		case KEY_LSHIFT:
		case KEY_RSHIFT:
			fallThrough = true;
			break;
		case KEY_DELETE:
			if ( shift ) CopySelected();
			break;
		case KEY_HOME:
			GotoTextStart();
			break;
		case KEY_END:
			GotoTextEnd();
			break;
		case KEY_PAGEUP:
			if ( _vertScrollBar->IsVisible() )
			{
				int window = _vertScrollBar->GetRangeWindow();
				int newval = _vertScrollBar->GetValue() - window - 1;
				_vertScrollBar->SetValue( newval );
			}
			break;
		case KEY_PAGEDOWN:
			if ( _vertScrollBar->IsVisible() )
			{
				int window = _vertScrollBar->GetRangeWindow();
				int newval = _vertScrollBar->GetValue() + window + 1;
				_vertScrollBar->SetValue( newval );
			}
			break;
		default:
			return;
		}
	}
	_select[1] = _cursorPos;
	if ( fallThrough ) Panel::OnKeyCodeTyped( code );
}

void RichText::OnMouseWheeled( int delta )
{
	MoveScrollBar( delta );
}

void RichText::MoveScrollBar( int delta )
{
	if ( _vertScrollBar->IsVisible() )
	{
		int val = _vertScrollBar->GetValue();
		_vertScrollBar->SetValue( val - 3 * delta );
		_recalcSavedRenderState = true;
	}
}

void RichText::SetMaximumCharCount( int maxChars )
{
	_maxCharCount = maxChars;
}

int RichText::GetCursorLine()
{
	int pos = m_LineBreaks[m_LineBreaks.Count() - 1];
	return pos;
}

void RichText::GotoWordRight()
{
	while ( ++_cursorPos < m_TextStream.Count() )
	{
		if ( iswspace( m_TextStream[_cursorPos] ) ) break;
	}
	while ( ++_cursorPos < m_TextStream.Count() )
	{
		if ( !iswspace( m_TextStream[_cursorPos] ) ) break;
	}
	if ( _cursorPos > m_TextStream.Size() )
		_cursorPos = m_TextStream.Size();
	Repaint();
}

void RichText::GotoWordLeft()
{
	if ( _cursorPos > 0 )
	{
		while ( --_cursorPos >= 0 )
		{
			if ( !iswspace( m_TextStream[_cursorPos] ) ) break;
		}
		while ( --_cursorPos >= 0 )
		{
			if ( iswspace( m_TextStream[_cursorPos] ) ) break;
		}
		++_cursorPos;
		Repaint();
	}
}

void RichText::GotoTextStart()
{
	_cursorPos = 0;
	_invalidateVerticalScrollbarSlider = true;
	_vertScrollBar->SetValue( 0 );
	Repaint();
}

void RichText::GotoTextEnd()
{
	_cursorPos = m_TextStream.Count();
	_invalidateVerticalScrollbarSlider = true;
	int min, max;
	_vertScrollBar->GetRange( min, max );
	_vertScrollBar->SetValue( max );
	Repaint();
}

void RichText::TruncateTextStream()
{
	if ( _maxCharCount <= 0 )
		return;

	// Cull half the limit at a time to leave room for more text.
	int cullPos = _maxCharCount / 2;

	// Format positions still refer to the original text.
	m_TextStream.RemoveMultiple( 0, cullPos );

	// Find the format in effect at the first remaining character.
	int formatIndex = FindFormatStreamIndexForTextStreamPos( cullPos );
	if ( formatIndex > 0 )
	{
		// Keep the active format as the new initial state.
		m_FormatStream[0] = m_FormatStream[formatIndex];
		m_FormatStream[0].textStreamIndex = 0;

		m_FormatStream.RemoveMultiple( 1, formatIndex );
	}

	// The first entry already starts at zero.
	for ( int i = 1; i < m_FormatStream.Count(); ++i )
	{
		// Shift later format changes with the text.
		m_FormatStream[i].textStreamIndex -= cullPos;
	}

	// Defer line wrapping and scrollbar updates to layout.
	InvalidateLineBreakStream();
	InvalidateLayout( false, false );
	_invalidateVerticalScrollbarSlider = true;
}

void RichText::InsertChar( wchar_t ch )
{
	if ( (char)ch == '\r' ) return;
	if ( _maxCharCount > 0 && _maxCharCount < m_TextStream.Count() ) TruncateTextStream();
	m_TextStream.AddToTail( ch );
	_recalculateBreaksIndex = m_LineBreaks.Count() - 2;
	Repaint();
}

void RichText::InsertString( const char *text )
{
	if ( text[0] == '#' )
	{
		wchar_t *wsz = localize()->Find( text );
		if ( wsz )
		{
			InsertString( wsz );
			return;
		}
	}
	int len = strlen( text );
	wchar_t *unicode = (wchar_t *)HLSDK_ALLOCA( ( len + 1 ) * sizeof( wchar_t ) );
	localize()->ConvertANSIToUnicode( text, unicode, ( len + 1 ) * sizeof( wchar_t ) );
	InsertString( unicode );
}

void RichText::InsertString( const wchar_t *wszText )
{
	for ( const wchar_t *ch = wszText; *ch; ++ch ) InsertChar( *ch );
	InvalidateLayout( false, false );
	m_bRecalcLineBreaks = true;
	Repaint();
}

void RichText::SelectNone()
{
	_select[0] = -1;
	Repaint();
}

bool RichText::GetSelectedRange( int &cx0, int &cx1 )
{
	if ( _select[0] == -1 ) return false;
	cx0 = _select[0];
	cx1 = _select[1];
	if ( cx1 < cx0 )
	{
		int temp = cx0;
		cx0 = cx1;
		cx1 = temp;
	}
	return true;
}

void RichText::OpenEditMenu()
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
	m_pEditMenu->GetSize( menuWide, menuTall );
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

void RichText::CutSelected()
{
	CopySelected();
	RequestFocus( 0 );
}

void RichText::CopySelected()
{
	int x0, x1;
	if ( GetSelectedRange( x0, x1 ) )
	{
		CUtlVector<wchar_t> buf;
		int iExtraChars = 0;
		for ( int i = x0; i < x1; ++i )
		{
			if ( m_TextStream[i] == L'\n' )
			{
				buf.AddToTail( L'\r' );
				++iExtraChars;
			}
			buf.AddToTail( m_TextStream[i] );
		}
		buf.AddToTail( L'\0' );
		system()->SetClipboardText( buf.Base(), x1 - x0 + iExtraChars );
	}
	RequestFocus( 0 );
}

int RichText::GetStartDrawIndex( int &lineBreakIndexIndex )
{
	int startIndex = 0;
	int startLine = _vertScrollBar->GetValue();
	if ( startLine >= m_LineBreaks.Count() ) startLine = m_LineBreaks.Count() - 1;
	lineBreakIndexIndex = startLine;
	if ( startLine != 0 && startLine < m_LineBreaks.Count() ) startIndex = m_LineBreaks[startLine - 1];
	return startIndex;
}

void RichText::GetText( int offset, wchar_t *buf, int bufLenInBytes )
{
	if ( !buf ) return;
	int bufLen = bufLenInBytes / sizeof( wchar_t );
	int i;
	for ( i = offset; i < offset + bufLen - 1; ++i )
	{
		if ( i >= m_TextStream.Count() ) break;
		buf[i - offset] = m_TextStream[i];
	}
	buf[i - offset] = 0;
	buf[bufLen - 1] = 0;
}

void RichText::GetText( int offset, char *pch, int bufLenInBytes )
{
	wchar_t rgwchT[4096];
	GetText( offset, rgwchT, sizeof( rgwchT ) );
	localize()->ConvertUnicodeToANSI( rgwchT, pch, bufLenInBytes );
}

void RichText::SetFont( HFont font )
{
	_font = font;
	InvalidateLayout( false, false );
	m_bRecalcLineBreaks = true;
	Repaint();
}

void RichText::OnSliderMoved()
{
	_recalcSavedRenderState = true;
	Repaint();
}

bool RichText::RequestInfo( KeyValues *outputData )
{
	if ( !stricmp( outputData->GetName(), "GetText" ) )
	{
		wchar_t wbuf[512];
		GetText( 0, wbuf, sizeof( wbuf ) );
		outputData->SetWString( "text", wbuf );
		return true;
	}
	return Panel::RequestInfo( outputData );
}

void RichText::OnSetText( const wchar_t *text )
{
	SetText( text );
}

void RichText::OnClickPanel( int index )
{
	_currentTextClickable = true;
	wchar_t wBuf[512];
	int outIndex = 0;
	TRenderState renderState;
	GenerateRenderStateForTextStreamIndex( index, renderState );
	for ( int i = index; i < sizeof( wBuf ) - 1 && i < m_TextStream.Count(); ++i )
	{
		UpdateRenderState( i, renderState );
		if ( !renderState.textClickable ) break;
		wBuf[outIndex++] = m_TextStream[i];
	}
	wBuf[outIndex] = 0;
	PostActionSignal( new KeyValues( "TextClicked", "text", wBuf ) );
	OnTextClicked( wBuf );
}

void RichText::ApplySettings( KeyValues *inResourceData )
{
	Panel::ApplySettings( inResourceData );
	SetMaximumCharCount( inResourceData->GetInt( "maxchars", -1 ) );
	const char *text = inResourceData->GetString( "text", "" );
	if ( text[0] )
	{
		delete [] m_pszInitialText;
		m_pszInitialText = new char[strlen( text ) + 1];
		strcpy( m_pszInitialText, text );
		SetText( text );
	}
}

void RichText::GetSettings( KeyValues *outResourceData )
{
	Panel::GetSettings( outResourceData );
	outResourceData->SetInt( "maxchars", _maxCharCount );
	if ( m_pszInitialText ) outResourceData->SetString( "text", m_pszInitialText );
}

const char *RichText::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string text", Panel::GetDescription() );
	return buf;
}

int RichText::GetNumLines()
{
	return m_LineBreaks.Count();
}

void RichText::SetToFullHeight()
{
	PerformLayout();
	int wide, tall;
	GetSize( wide, tall );
	tall = GetNumLines() * ( surface()->GetFontTall( _font ) + _drawOffsetY ) + _drawOffsetY + GetProportionalScaledValue( 2 );
	SetSize( wide, tall );
	PerformLayout();
}

void RichText::SelectAllText()
{
	_cursorPos = 0;
	_select[0] = 0;
	_select[1] = m_TextStream.Count();
}

void RichText::SelectNoText()
{
	_select[0] = 0;
	_select[1] = 0;
}

void RichText::OnSetFocus()
{
	Panel::OnSetFocus();
}

void RichText::InvalidateLineBreakStream()
{
	m_LineBreaks.RemoveAll();
	m_LineBreaks.AddToTail( MAX_BUFFER_SIZE );
	_recalculateBreaksIndex = 0;
	m_bRecalcLineBreaks = true;
}

void RichText::InsertPossibleURLString( const char *text, Color URLTextColor, Color normalTextColor )
{
	InsertColorChange( normalTextColor );
	int len = strlen( text ), pos = 0;
	bool clickable = false;
	char *resultBuf = (char *)HLSDK_ALLOCA( len + 1 );
	while ( pos < len )
	{
		pos = ParseTextStringForUrls( text, pos, resultBuf, len, clickable );
		if ( clickable )
		{
			InsertClickableTextStart( NULL );
			InsertColorChange( URLTextColor );
		}
		InsertString( resultBuf );
		if ( clickable )
		{
			InsertColorChange( normalTextColor );
			InsertClickableTextEnd();
		}
	}
}

int RichText::ParseTextStringForUrls( const char *text, int startPos, char *resultBuffer, int resultBufferSize, bool &clickable )
{
	// Look for the next link.
	int i = startPos;
	while ( text[i] )
	{
		bool bURLFound = false;

		if ( !strnicmp( text + i, "www.", 4 ) )
		{
			// The original scan tests the pointer, even after a NUL.
			bool bPeriodFound = false;
			for ( const char *ch = text + i + 5; ch; ++ch )
			{
				if ( *ch == '.' )
				{
					bPeriodFound = true;
					break;
				}
			}

			// Only the second period confirms a www link.
			if ( bPeriodFound )
			{
				bURLFound = true;
			}
		}
		else if ( !strnicmp( text + i, "http://", 7 ) )
		{
			bURLFound = true;
		}
		else if ( !strnicmp( text + i, "ftp://", 6 ) )
		{
			bURLFound = true;
		}
		else if ( !strnicmp( text + i, "mailto:", 7 ) )
		{
			bURLFound = true;
		}
		else if ( m_bTrustInput && !strnicmp( text + i, "\\\\", 2 ) )
		{
			bURLFound = true;
		}

		if ( bURLFound )
		{
			if ( i == startPos )
			{
				// Copy the link up to the next whitespace.
				clickable = true;
				int outIndex = 0;
				while ( text[i] && !iswspace( text[i] ) )
				{
					resultBuffer[outIndex++] = text[i++];
				}
				resultBuffer[outIndex] = 0;

				return i;
			}
			else
			{
				// Return the prefix and leave the link for the next call.
				break;
			}
		}

		i++;
	}

	// Copy the plain text up to the link or end of string.
	// Only the plain text path checks resultBufferSize.
	clickable = false;
	int outIndex = 0;
	int fromIndex = startPos;
	while ( fromIndex < i && outIndex < resultBufferSize )
	{
		resultBuffer[outIndex++] = text[fromIndex++];
	}
	resultBuffer[outIndex] = 0;
	return i;
}

void RichText::OnTextClicked( const wchar_t *wszText )
{
	char ansi[512];
	localize()->ConvertUnicodeToANSI( wszText, ansi, sizeof( ansi ) );
	system()->ShellExecute( "open", ansi );
}

inline ClickPanel::ClickPanel( Panel *parent )
{
	_textIndex = 0;
	SetParent( parent );
	AddActionSignalTarget( parent );
	SetCursor( dc_hand );
	SetPaintBackgroundEnabled( false );
	SetPaintEnabled( false );
	SetPaintBorderEnabled( false );
}
