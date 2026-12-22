#ifndef VGUI_RICHTEXT_H
#define VGUI_RICHTEXT_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "vgui/Dar.h"

class CheckImage;
class RadioImage;
struct PanelItem_t;

namespace vgui2
{
	class AnimatingImagePanel;
	class BuildGroup;
	class BuildModeDialog;
	class Button;
	class CBitmapImagePanel;
	class CItemButton;
	class CSectionHeader;
	class CheckButton;
	class ClickPanel;
	class ComboBox;
	class ComboBoxButton;
	class Divider;
	class EditablePanel;
	class FastSortListPanelItem;
	class FocusNavGroup;
	class Frame;
	class FrameButton;
	class FrameSystemButton;
	class HTML;
	class IClientPanel;
	class IImage;
	class Image;
	class ImageList;
	class ImagePanel;
	class Label;
	class ListPanel;
	class ListPanelItem;
	class Menu;
	class MenuButton;
	class MenuItem;
	class MessageBox;
	struct MessageMapItem_t;
	class PHandle;
	class PageTab;
	class Panel;
	class PanelHorizListPanel;
	class PanelListPanel;
	struct PanelMap_t;
	struct PanelMessageMap;
	class ProgressBar;
	class PropertyDialog;
	class PropertyPage;
	class PropertySheet;
	class QueryBox;
	class RadioButton;
	class RichText;
	class ScrollBar;
	class ScrollBarSlider;
	class SectionedListPanel;
	class Slider;
	class TestScriptController;
	class TextEntry;
	class TextImage;
	class ToggleButton;
	class Tooltip;
	class URLLabel;
	class VPanelHandle;

	class RichText : public Panel
	{
	public:
		class RichText_RegisterMap
		{
		public:
			RichText_RegisterMap() { RichText::ChainToMap(); }
		};
		class PanelMessageFunc_CutSelected
		{
		public:
			static void InitVar();
			PanelMessageFunc_CutSelected() { InitVar(); }
		};
		class PanelMessageFunc_CopySelected
		{
		public:
			static void InitVar();
			PanelMessageFunc_CopySelected() { InitVar(); }
		};
	protected:
		class PanelMessageFunc_OnSetText
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnSetText() { InitVar(); }
		};
		class PanelMessageFunc_OnSliderMoved
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnSliderMoved() { InitVar(); }
		};
		class PanelMessageFunc_OnClickPanel
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnClickPanel() { InitVar(); }
		};
	private:
		struct TFormatStream
		{
		public:
			Color color;
			int pixelsIndent;
			bool textClickable;
			int textStreamIndex;
		};
		struct TRenderState
		{
		public:
			int x;
			int y;
			Color textColor;
			int pixelsIndent;
			bool textClickable;
			int formatStreamIndex;
		};
	public:
		RichText_RegisterMap m_RegisterClass;
		PanelMessageFunc_CutSelected m_CutSelected_register;
		PanelMessageFunc_CopySelected m_CopySelected_register;
	protected:
		PanelMessageFunc_OnSetText m_OnSetText_register;
		PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
		PanelMessageFunc_OnClickPanel m_OnClickPanel_register;
	private:
		CUtlVector<wchar_t> m_TextStream;
		CUtlVector<int> m_LineBreaks;
		CUtlVector<vgui2::RichText::TFormatStream> m_FormatStream;
		bool m_bRecalcLineBreaks;
		int _recalculateBreaksIndex;
		bool _invalidateVerticalScrollbarSlider;
		int _cursorPos;
		bool _mouseSelection;
		bool _mouseDragSelection;
		int _select[2];
		int _pixelsIndent;
		int _maxCharCount;
		HFont _font;
		Color _disabledFgColor;
		Color _selectionColor;
		Color _selectionTextColor;
		bool _currentTextClickable;
		Dar<vgui2::ClickPanel*> _clickableTextPanels;
		int _clickableTextIndex;
		Color _defaultTextColor;
		int _scrollBarSize;
		int _drawOffsetX;
		int _drawOffsetY;
		ScrollBar * _vertScrollBar;
		Menu * m_pEditMenu;
		char * m_pszInitialText;
		bool _recalcSavedRenderState;
		TRenderState m_CachedRenderState;
		bool m_bTrustInput;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "RichText" );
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
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "RichText" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Panel" );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "RichText"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		RichText( Panel * arg1, const char * arg2, bool arg3 );
		virtual ~RichText(  );
		void SetText( const char * arg1 );
		void SetText( const wchar_t * arg1 );
		void GetText( int arg1, wchar_t * arg2, int arg3 );
		void GetText( int arg1, char * arg2, int arg3 );
		void SetFont( HFont arg1 );
		void InsertChar( wchar_t arg1 );
		void InsertString( const char * arg1 );
		void InsertString( const wchar_t * arg1 );
		void SelectNone(  );
		void SelectAllText(  );
		void SelectNoText(  );
		virtual void CutSelected(  );
		virtual void CopySelected(  );
		void GotoTextStart(  );
		void GotoTextEnd(  );
		void SetVerticalScrollbar( bool arg1 );
		void SetMaximumCharCount( int arg1 );
		void InsertColorChange( Color arg1 );
		void InsertIndentChange( int arg1 );
		void InsertClickableTextStart( const char * arg1 );
		void InsertClickableTextEnd(  );
		void InsertPossibleURLString( const char * arg1, Color arg2, Color arg3 );
		void SetToFullHeight(  );
		int GetNumLines(  );
		virtual bool RequestInfo( KeyValues * arg1 );
		virtual void SetFgColor( Color arg1 );
	protected:
		virtual void OnThink(  );
		virtual void PerformLayout(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void PaintBackground(  );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		virtual void OnSetText( const wchar_t * arg1 );
		virtual void OnSliderMoved(  );
		virtual void OnKillFocus(  );
		virtual void OnMouseWheeled( int arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void OnClickPanel( int arg1 );
		virtual void OnCursorMoved( int arg1, int arg2 );
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnMouseDoublePressed( MouseCode arg1 );
		virtual void OnMouseReleased( MouseCode arg1 );
		virtual void OnMouseFocusTicked(  );
		virtual void OnCursorEntered(  );
		virtual void OnCursorExited(  );
		virtual void OnMouseCaptureLost(  );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual void OnSetFocus(  );
		int ParseTextStringForUrls( const char * arg1, int arg2, char * arg3, int arg4, bool & arg5 );
		virtual void OnTextClicked( const wchar_t * arg1 );
	private:
		void GotoWordRight(  );
		void GotoWordLeft(  );
		void TruncateTextStream(  );
		bool GetSelectedRange( int & arg1, int & arg2 );
		void CursorToPixelSpace( int arg1, int & arg2, int & arg3 );
		int PixelToCursorSpace( int arg1, int arg2 );
		void AddAnotherLine( int & arg1, int & arg2 );
		void RecalculateDefaultState( int arg1 );
		void LayoutVerticalScrollBarSlider(  );
		void OpenEditMenu(  );
		void FinishingURL( int arg1, int arg2 );
		int GetStartDrawIndex( int & arg1 );
		int GetCursorLine(  );
		void MoveScrollBar( int arg1 );
		int GetClickableTextIndexStart( int arg1 );
		void CreateEditMenu(  );
		void InvalidateLineBreakStream(  );
		void RecalculateLineBreaks(  );
		bool UpdateRenderState( int arg1, TRenderState & arg2 );
		void GenerateRenderStateForTextStreamIndex( int arg1, TRenderState & arg2 );
		int FindFormatStreamIndexForTextStreamPos( int arg1 );
		int DrawChar( wchar_t arg1, TRenderState & arg2, HFont arg3, int arg4 );
	};
	inline void RichText::PanelMessageFunc_CutSelected::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			RichText::AddToMap( "DoCutSelected", (MessageFunc_t)&RichText::CutSelected, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void RichText::PanelMessageFunc_CopySelected::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			RichText::AddToMap( "DoCopySelected", (MessageFunc_t)&RichText::CopySelected, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void RichText::PanelMessageFunc_OnSetText::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			RichText::AddToMap( "SetText", (MessageFunc_t)&RichText::OnSetText, 1,
				DATATYPE_CONSTWCHARPTR, "text", DATATYPE_VOID, NULL );
		}

	}
	inline void RichText::PanelMessageFunc_OnSliderMoved::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			RichText::AddToMap( "ScrollBarSliderMoved", (MessageFunc_t)&RichText::OnSliderMoved, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void RichText::PanelMessageFunc_OnClickPanel::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			RichText::AddToMap( "ClickPanel", (MessageFunc_t)&RichText::OnClickPanel, 1,
				DATATYPE_INT, "index", DATATYPE_VOID, NULL );
		}

	}

}

#endif // VGUI_RICHTEXT_H
