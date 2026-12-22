#ifndef VGUI_HTML_H
#define VGUI_HTML_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/PHandle.h"
#include "UtlVector.h"
#include "tier1/utlstring.h"
#include "html/ihtmlserializer_hl.h"
#include "archtypes.h"

class HTMLComboBoxHost;

namespace vgui2
{
	class Menu;
	class ScrollBar;
	class FileOpenDialog;

	class HTML : public Panel, public IHTMLResponses_HL1
	{
	public:
		class HTML_RegisterMap
		{
		public:
			HTML_RegisterMap() { HTML::ChainToMap(); }
		};
		HTML_RegisterMap m_RegisterClass;
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "HTML" );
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
				map = FindOrAddPanelMessageMap( "HTML" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "HTML"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		HTML( Panel * arg1, const char * arg2, bool arg3, bool arg4 );
		virtual ~HTML(  );
		virtual void OpenURL( const char * arg1, const char * arg2, bool arg3 );
		virtual bool StopLoading(  );
		virtual bool Refresh(  );
		virtual void OnMove(  );
		virtual void RunJavascript( const char * arg1 );
		virtual void GoBack(  );
		virtual void GoForward(  );
		virtual bool BCanGoBack(  );
		virtual bool BCanGoFoward(  );
		virtual bool OnStartRequest( const char * arg1, const char * arg2, const char * arg3, bool arg4 );
		virtual void OnFinishRequest( const char *url, const char *pageTitle )
		{
		}
		virtual void OnSetHTMLTitle( const char *pchTitle )
		{
		}
		virtual void OnLinkAtPosition( const char *pchURL )
		{
		}
		virtual void OnURLChanged( const char *url, const char *pchPostData, bool bIsRedirect )
		{
		}
		virtual bool OnOpenNewTab( const char *pchURL, bool bForeground )
		{
			return false;
		}
		virtual void SetScrollbarsEnabled( bool arg1 );
		virtual void SetContextMenuEnabled( bool arg1 );
		virtual void SetViewSourceEnabled( bool arg1 );
		virtual void NewWindowsOnly( bool arg1 );
		bool IsScrolledToBottom(  );
		bool IsScrollbarVisible(  );
		virtual void AddCustomURLHandler( const char * arg1, Panel * arg2 );
		virtual void Paint(  );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnMouseReleased( MouseCode arg1 );
		virtual void OnCursorMoved( int arg1, int arg2 );
		virtual void OnMouseDoublePressed( MouseCode arg1 );
		virtual void OnKeyTyped( wchar_t arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void OnKeyCodeReleased( KeyCode arg1 );
		virtual void PerformLayout(  );
		virtual void OnMouseWheeled( int arg1 );
		virtual void PostChildPaint(  );
		class PanelMessageFunc_OnSetCursorVGUI
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					HTML::AddToMap( "SetCursor", (MessageFunc_t)&HTML::OnSetCursorVGUI, 1,
						DATATYPE_INT, "cursor", DATATYPE_VOID, NULL );
				}
			}
			PanelMessageFunc_OnSetCursorVGUI() { InitVar(); }
		};
		PanelMessageFunc_OnSetCursorVGUI m_OnSetCursorVGUI_register;
		virtual void OnSetCursorVGUI( int arg1 );
		virtual void OnCommand( const char * arg1 );
		void AddHeader( const char * arg1, const char * arg2 );
		virtual void OnKillFocus(  );
		virtual void OnSetFocus(  );
		void Find( const char * arg1 );
		void StopFind(  );
		void FindNext(  );
		void FindPrevious(  );
		void ShowFindDialog(  );
		void HideFindDialog(  );
		bool FindDialogVisible(  );
		int HorizontalScrollMax(  );
		int VerticalScrollMax(  );
		void GetLinkAtPosition( int arg1, int arg2 );
		void HidePopup(  );
		void PaintComboBox(  );
		int BrowserGetIndex(  );
		IHTMLSerializer * m_Serializer;
	protected:
		virtual void ApplySchemeSettings( IScheme * arg1 );
		Menu * m_pContextMenu;
	private:
		virtual void BrowserReady(  );
		virtual void BrowserNeedsPaint( int arg1, int arg2, int arg3, const unsigned char * arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10, const unsigned char * arg11 );
		virtual void BrowserStartRequest( const char * arg1, const char * arg2, const char * arg3, bool arg4 );
		virtual void BrowserURLChanged( const char * arg1, const char * arg2, bool arg3 );
		virtual void BrowserFinishedRequest( const char * arg1, const char * arg2 );
		virtual void BrowserShowPopup(  );
		virtual void BrowserHidePopup(  );
		virtual void BrowserSizePopup( int arg1, int arg2, int arg3, int arg4 );
		virtual void BrowserHorizontalScrollBarSizeResponse( int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, float arg7 );
		virtual void BrowserVerticalScrollBarSizeResponse( int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, float arg7 );
		virtual void BrowserGetZoomResponse( float arg1 );
		virtual void BrowserCanGoBackandForward( bool arg1, bool arg2 );
		virtual void BrowserJSAlert( const char * arg1 );
		virtual void BrowserJSConfirm( const char * arg1 );
		virtual void BrowserPopupHTMLWindow( const char * arg1, int arg2, int arg3, int arg4, int arg5 );
		virtual void BrowserSetHTMLTitle( const char * arg1 );
		virtual void BrowserLoadingResource(  );
		virtual void BrowserStatusText( const char * arg1 );
		virtual void BrowserSetCursor( int arg1 );
		virtual void BrowserFileLoadDialog(  );
		virtual void BrowserShowToolTip( const char * arg1 );
		virtual void BrowserUpdateToolTip( const char * arg1 );
		virtual void BrowserHideToolTip(  );
		virtual void BrowserClose(  );
		virtual void BrowserLinkAtPositionResponse( const char * arg1, int arg2, int arg3 );
		void PostURL( const char * arg1, const char * arg2, bool arg3 );
		virtual void BrowserResize(  );
		virtual void CalcScrollBars( int arg1, int arg2 );
		void UpdateSizeAndScrollBars(  );
		class PanelMessageFunc_OnSliderMoved
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					HTML::AddToMap( "ScrollBarSliderMoved", (MessageFunc_t)&HTML::OnSliderMoved, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}
			}
			PanelMessageFunc_OnSliderMoved() { InitVar(); }
		};
		PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
		virtual void OnSliderMoved(  );
		class PanelMessageFunc_OnFileSelected
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					HTML::AddToMap( "FileSelected", (MessageFunc_t)&HTML::OnFileSelected, 1,
						DATATYPE_CONSTCHARPTR, "fullpath", DATATYPE_VOID, NULL );
				}
			}
			PanelMessageFunc_OnFileSelected() { InitVar(); }
		};
		PanelMessageFunc_OnFileSelected m_OnFileSelected_register;
		virtual void OnFileSelected( const char * arg1 );
		class PanelMessageFunc_OnFileSelectionCancelled
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					HTML::AddToMap( "FileSelectionCancelled", (MessageFunc_t)&HTML::OnFileSelectionCancelled, 0,
						DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
				}
			}
			PanelMessageFunc_OnFileSelectionCancelled() { InitVar(); }
		};
		PanelMessageFunc_OnFileSelectionCancelled m_OnFileSelectionCancelled_register;
		virtual void OnFileSelectionCancelled(  );
		class PanelMessageFunc_OnTextChanged
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					HTML::AddToMap( "TextChanged", (MessageFunc_t)&HTML::OnTextChanged, 1,
						DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
				}
			}
			PanelMessageFunc_OnTextChanged() { InitVar(); }
		};
		PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
		virtual void OnTextChanged( Panel * arg1 );
		class PanelMessageFunc_OnEditNewLine
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					HTML::AddToMap( "TextNewLine", (MessageFunc_t)&HTML::OnEditNewLine, 1,
						DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
				}
			}
			PanelMessageFunc_OnEditNewLine() { InitVar(); }
		};
		PanelMessageFunc_OnEditNewLine m_OnEditNewLine_register;
		virtual void OnEditNewLine( Panel * arg1 );
		class PanelMessageFunc_DismissJSDialog
		{
		public:
			static void InitVar()
			{
				static bool bAdded = false;
				if ( !bAdded )
				{
					bAdded = true;
					HTML::AddToMap( "DismissJSDialog", (MessageFunc_t)&HTML::DismissJSDialog, 1,
						DATATYPE_INT, "result", DATATYPE_VOID, NULL );
				}
			}
			PanelMessageFunc_DismissJSDialog() { InitVar(); }
		};
		PanelMessageFunc_DismissJSDialog m_DismissJSDialog_register;
		virtual void DismissJSDialog( int arg1 );
		void UpdateCachedHTMLValues(  );
		Panel * m_pInteriorPanel;
		ScrollBar * _hbar;
		ScrollBar * _vbar;
		DHANDLE<vgui2::FileOpenDialog> m_hFileOpenDialog;
		class CHTMLFindBar : public EditablePanel
		{
		public:
			class CHTMLFindBar_RegisterMap
			{
			public:
				CHTMLFindBar_RegisterMap() { CHTMLFindBar::ChainToMap(); }
			};
			CHTMLFindBar_RegisterMap m_RegisterClass;
		private:
			TextEntry * m_pFindBar;
			HTML * m_pParent;
			Label * m_pFindCountLabel;
			bool m_bHidden;
		public:
			static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "CHTMLFindBar" );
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
				map = FindOrAddPanelMessageMap( "CHTMLFindBar" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
			virtual PanelMessageMap *GetMessageMap()
			{
				static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
				return s_pMap;
			}
			static const char *GetPanelClassName() { return "CHTMLFindBar"; }
			static const char *GetPanelBaseClassName() { return "EditablePanel"; }
			CHTMLFindBar( HTML * arg1 );
			void SetText( const char * pchText ) { m_pFindBar->SetText( pchText ); }
			void GetText( char *pText, int ccText ) { m_pFindBar->GetText( pText, ccText ); }
			virtual void OnCommand( const char * arg1 );
			void ShowCountLabel(  );
			void HideCountLabel(  ) { m_pFindCountLabel->SetVisible( false ); }
			void SetHidden( bool bState ) { m_bHidden = bState; }
			bool BIsHidden(  ) { return m_bHidden; }
		};
		CHTMLFindBar * m_pFindBar;
		HTMLComboBoxHost * m_pComboBoxHost;
		int m_iMouseX;
		int m_iMouseY;
		int m_iScrollBorderX;
		int m_iScrollBorderY;
		int m_iWideLastHTMLSize;
		int m_iTalLastHTMLSize;
		int m_iCopyLinkMenuItemID;
		bool m_bScrollBarEnabled;
		bool m_bContextMenuEnabled;
		int m_iScrollbarSize;
		bool m_bNewWindowsOnly;
		int m_nViewSourceAllowedIndex;
		CUtlString m_sDragURL;
		int m_iDragStartX;
		int m_iDragStartY;
		struct CustomURLHandler_t
		{
		public:
			PHandle hPanel;
			char url[32];
		};
		CUtlVector<vgui2::HTML::CustomURLHandler_t> m_CustomURLHandlers;
		int m_iBrowser;
		int m_iHTMLTextureID;
		int m_allocedTextureWidth;
		int m_allocedTextureHeight;
		int m_iComboBoxTextureID;
		int m_allocedComboBoxWidth;
		int m_allocedComboBoxHeight;
		CUtlString m_sCurrentURL;
		bool m_bInFind;
		CUtlString m_sLastSearchString;
		bool m_bCanGoBack;
		bool m_bCanGoForward;
		struct LinkAtPos_t
		{
		public:
			uint32 m_nX;
			uint32 m_nY;
			CUtlString m_sURL;
			LinkAtPos_t() { m_nX = m_nY = 0; }
		};
		LinkAtPos_t m_LinkAtPos;
		bool m_bRequestingDragURL;
		bool m_bRequestingCopyLink;
		struct ScrollData_t
		{
		public:
			bool m_bVisible;
			int m_nX;
			int m_nY;
			int m_nWide;
			int m_nTall;
			int m_nMax;
			int m_nScroll;
			float m_flZoom;
			ScrollData_t()
			{
				m_bVisible = false;
				m_nX = m_nY = m_nWide = m_nTall = m_nMax = m_nScroll = 0;
			}
			bool operator==( const ScrollData_t &src ) const
			{
				return m_bVisible == src.m_bVisible
					&& m_nX == src.m_nX && m_nY == src.m_nY
					&& m_nWide == src.m_nWide && m_nTall == src.m_nTall
					&& m_nMax == src.m_nMax && m_nScroll == src.m_nScroll;
			}
			bool operator!=( const ScrollData_t &src ) const
			{
				return !( *this == src );
			}
		};
		ScrollData_t m_scrollHorizontal;
		ScrollData_t m_scrollVertical;
		float m_flZoom;
		CUtlString m_sPendingURLLoad;
		CUtlString m_sPendingPostData;
	};
}

#endif // VGUI_HTML_H
