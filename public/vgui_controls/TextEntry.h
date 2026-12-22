#ifndef VGUI_TEXTENTRY_H
#define VGUI_TEXTENTRY_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"

namespace vgui2
{
	class Menu;
	class ScrollBar;

	class TextEntry : public Panel
	{
	public:
		class TextEntry_RegisterMap
		{
		public:
			TextEntry_RegisterMap() { TextEntry::ChainToMap(); }
		};
	public:
		class PanelMessageFunc_CutSelected
		{
		public:
			static void InitVar();
			PanelMessageFunc_CutSelected();
		};
	public:
		class PanelMessageFunc_CopySelected
		{
		public:
			static void InitVar();
			PanelMessageFunc_CopySelected();
		};
	public:
		class PanelMessageFunc_Paste
		{
		public:
			static void InitVar();
			PanelMessageFunc_Paste();
		};
	protected:
		class PanelMessageFunc_OnSetText
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnSetText();
		};
	protected:
		class PanelMessageFunc_OnSliderMoved
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnSliderMoved();
		};
	private:
		class PanelMessageFunc_OnSetState
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnSetState();
		};
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap(  )
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "TextEntry" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Panel" );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		TextEntry( Panel * arg1, const char * arg2 );
		virtual ~TextEntry(  );
		virtual void SetText( const wchar_t * arg1 );
		virtual void SetText( const char * arg1 );
		virtual void GetText( char * arg1, int arg2 );
		virtual void GetText( wchar_t * arg1, int arg2 );
		virtual void GotoLeft(  );
		virtual void GotoRight(  );
		virtual void GotoUp(  );
		virtual void GotoDown(  );
		virtual void GotoWordRight(  );
		virtual void GotoWordLeft(  );
		virtual void GotoFirstOfLine(  );
		virtual void GotoEndOfLine(  );
		virtual void GotoTextStart(  );
		virtual void GotoTextEnd(  );
		virtual void InsertChar( wchar_t arg1 );
		virtual void InsertString( const char * arg1 );
		virtual void InsertString( wchar_t * arg1 );
		virtual void Backspace(  );
		virtual void Delete(  );
		virtual void SelectNone(  );
		virtual void OpenEditMenu(  );
		virtual void CutSelected(  );
		virtual void CopySelected(  );
		virtual void Paste(  );
		virtual void DeleteSelected(  );
		virtual void Undo(  );
		virtual void SaveUndoState(  );
		virtual void SetFont( HFont arg1 );
		virtual void SetTextHidden( bool arg1 );
		virtual void SetEditable( bool arg1 );
		virtual bool IsEditable(  );
		virtual void SetEnabled( bool arg1 );
		virtual void MoveCursor( int arg1, int arg2 );
		virtual void SetDisabledBgColor( Color arg1 );
		virtual void SetMultiline( bool arg1 );
		virtual void SetVerticalScrollbar( bool arg1 );
		virtual void SetCatchEnterKey( bool arg1 );
		virtual void SendNewLine( bool arg1 );
		virtual void SetMaximumCharCount( int arg1 );
		virtual int GetMaximumCharCount(  );
		virtual void SetAutoProgressOnHittingCharLimit( bool arg1 );
		virtual void SetWrap( bool arg1 );
		virtual void RecalculateLineBreaks(  );
		virtual void LayoutVerticalScrollBarSlider(  );
		virtual bool RequestInfo( KeyValues * arg1 );
		void SetToFullHeight(  );
		void SetToFullWidth(  );
		int GetNumLines(  );
		int GetTextLength(  ) const;
		void SelectAllText( bool arg1 );
		void SelectNoText(  );
		void SelectAllOnFirstFocus( bool arg1 );
		void SetDrawWidth( int arg1 );
		int GetDrawWidth(  );
		void SetHorizontalScrolling( bool arg1 );
		void SetAllowNonAsciiCharacters( bool arg1 );
		void SetAllowNumericInputOnly( bool arg1 );
		void SetUseFallbackFont( bool arg1, HFont arg2 );
	protected:
		virtual void ResetCursorBlink(  );
		virtual void PerformLayout(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void PaintBackground(  );
		virtual int DrawChar( wchar_t arg1, HFont arg2, int arg3, int arg4, int arg5 );
		virtual bool DrawCursor( int arg1, int arg2 );
		virtual void SetCharAt( wchar_t arg1, int arg2 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		virtual void FireActionSignal(  );
		virtual bool GetSelectedRange( int & arg1, int & arg2 );
		virtual void CursorToPixelSpace( int arg1, int & arg2, int & arg3 );
		virtual int PixelToCursorSpace( int arg1, int arg2 );
		virtual void AddAnotherLine( int & arg1, int & arg2 );
		virtual int GetYStart(  );
		virtual void SelectCheck(  );
		virtual void OnSetText( const wchar_t * arg1 );
		virtual void OnSliderMoved(  );
		virtual void OnKillFocus(  );
		virtual void OnMouseWheeled( int arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void OnKeyTyped( wchar_t arg1 );
		virtual void OnCursorMoved( int arg1, int arg2 );
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnMouseDoublePressed( MouseCode arg1 );
		virtual void OnMouseReleased( MouseCode arg1 );
		virtual void OnKeyFocusTicked(  );
		virtual void OnMouseFocusTicked(  );
		virtual void OnCursorEntered(  );
		virtual void OnCursorExited(  );
		virtual void OnMouseCaptureLost(  );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual int GetStartDrawIndex( int & arg1 );
		void ScrollRight(  );
		void ScrollLeft(  );
		bool IsCursorOffRightSideOfWindow( int arg1 );
		bool IsCursorOffLeftSideOfWindow( int arg1 );
		void ScrollLeftForResize(  );
		virtual void OnSetFocus(  );
		bool NeedsEllipses( HFont arg1, int * arg2 );
	private:
		virtual void OnSetState( int arg1 );
		int GetCurrentLineStart(  );
		int GetCurrentLineEnd(  );
		bool IsLineBreak( int arg1 );
		int GetCursorLine(  );
		void MoveScrollBar( int arg1 );
		void CalcBreakIndex(  );
		void CreateEditMenu(  );

	public:
		TextEntry_RegisterMap m_RegisterClass;
		PanelMessageFunc_CutSelected m_CutSelected_register;
		PanelMessageFunc_CopySelected m_CopySelected_register;
		PanelMessageFunc_Paste m_Paste_register;
	protected:
		PanelMessageFunc_OnSetText m_OnSetText_register;
		PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
	private:
		PanelMessageFunc_OnSetState m_OnSetState_register;
		CUtlVector<wchar_t> m_TextStream;
		CUtlVector<wchar_t> m_UndoTextStream;
		CUtlVector<int> m_LineBreaks;
		int _cursorPos;
		bool _cursorIsAtEnd;
		bool _putCursorAtEnd;
		int _undoCursorPos;
		bool _cursorBlink;
		bool _hideText;
		bool _editable;
		bool _mouseSelection;
		bool _mouseDragSelection;
		int _mouseSelectCursorStart;
		long int _cursorNextBlinkTime;
		int _cursorBlinkRate;
		int _select[2];
		int _pixelsIndent;
		int _charCount;
		int _maxCharCount;
		HFont _font;
		bool _dataChanged;
		bool _multiline;
		bool _verticalScrollbar;
		ScrollBar * _vertScrollBar;
		Color _cursorColor;
		Color _disabledFgColor;
		Color _disabledBgColor;
		Color _selectionColor;
		Color _selectionTextColor;
		Color _defaultSelectionBG2Color;
		int _currentStartLine;
		int _currentStartIndex;
		bool _horizScrollingAllowed;
		Color _focusEdgeColor;
		bool _catchEnterKey;
		bool _wrap;
		bool _sendNewLines;
		int _drawWidth;
		int _scrollBarSize;
		Menu * m_pEditMenu;
		int _recalculateBreaksIndex;
		bool _selectAllOnFirstFocus : 1;
		bool _firstFocusStatus : 1;
		bool m_bAllowNumericInputOnly : 1;
		bool m_bAllowNonAsciiCharacters : 1;
		bool m_bAutoProgressOnHittingCharLimit : 1;
		bool m_bUseFallbackFont : 1;
		HFont m_hFallbackFont;
	};


inline void TextEntry::PanelMessageFunc_CutSelected::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		TextEntry::AddToMap( "DoCutSelected", (MessageFunc_t)&TextEntry::CutSelected,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline TextEntry::PanelMessageFunc_CutSelected::PanelMessageFunc_CutSelected() { InitVar(); }

inline void TextEntry::PanelMessageFunc_CopySelected::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		TextEntry::AddToMap( "DoCopySelected", (MessageFunc_t)&TextEntry::CopySelected,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline TextEntry::PanelMessageFunc_CopySelected::PanelMessageFunc_CopySelected() { InitVar(); }

inline void TextEntry::PanelMessageFunc_Paste::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		TextEntry::AddToMap( "DoPaste", (MessageFunc_t)&TextEntry::Paste,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline TextEntry::PanelMessageFunc_Paste::PanelMessageFunc_Paste() { InitVar(); }

inline void TextEntry::PanelMessageFunc_OnSetText::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		TextEntry::AddToMap( "SetText", (MessageFunc_t)&TextEntry::OnSetText,
			1, DATATYPE_CONSTWCHARPTR, "text", DATATYPE_VOID, NULL );
	}
}
inline TextEntry::PanelMessageFunc_OnSetText::PanelMessageFunc_OnSetText() { InitVar(); }

inline void TextEntry::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		TextEntry::AddToMap( "ScrollBarSliderMoved", (MessageFunc_t)&TextEntry::OnSliderMoved,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline TextEntry::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }

inline void TextEntry::PanelMessageFunc_OnSetState::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		TextEntry::AddToMap( "SetState", (MessageFunc_t)&TextEntry::OnSetState,
			1, DATATYPE_INT, "state", DATATYPE_VOID, NULL );
	}
}
inline TextEntry::PanelMessageFunc_OnSetState::PanelMessageFunc_OnSetState() { InitVar(); }

inline void TextEntry::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "TextEntry" );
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
inline const char *TextEntry::GetPanelClassName() { return "TextEntry"; }
inline const char *TextEntry::GetPanelBaseClassName() { return "Panel"; }

}

#endif // VGUI_TEXTENTRY_H
