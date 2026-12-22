#ifndef VGUI_FRAME_H
#define VGUI_FRAME_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"

namespace vgui2
{
	class Panel;
	class BuildGroup;
	class TextImage;
	class IImage;
	class Menu;
	class Button;
	class Label;
	class FrameButton;
	class FrameSystemButton;

	class Frame : public EditablePanel
	{
	public:
		class Frame_RegisterMap
		{
		public:
			Frame_RegisterMap() { Frame::ChainToMap(); }
		};
		class PanelMessageFunc_Close
		{
		public:
			static void InitVar();
			PanelMessageFunc_Close() { InitVar(); }
		};
		class PanelMessageFunc_CloseModal
		{
		public:
			static void InitVar();
			PanelMessageFunc_CloseModal() { InitVar(); }
		};
	protected:
		class PanelMessageFunc_OnMinimize
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnMinimize() { InitVar(); }
		};
		class PanelMessageFunc_OnCloseFrameButtonPressed
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnCloseFrameButtonPressed() { InitVar(); }
		};
	private:
		class PanelMessageFunc_InternalSetTitle
		{
		public:
			static void InitVar();
			PanelMessageFunc_InternalSetTitle() { InitVar(); }
		};
		class PanelMessageFunc_InternalFlashWindow
		{
		public:
			static void InitVar();
			PanelMessageFunc_InternalFlashWindow() { InitVar(); }
		};
		class PanelMessageFunc_OnDialogVariablesChanged
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnDialogVariablesChanged() { InitVar(); }
		};
	public:
		Frame_RegisterMap m_RegisterClass;
		PanelMessageFunc_Close m_Close_register;
		PanelMessageFunc_CloseModal m_CloseModal_register;
	protected:
		PanelMessageFunc_OnMinimize m_OnMinimize_register;
		PanelMessageFunc_OnCloseFrameButtonPressed m_OnCloseFrameButtonPressed_register;
	private:
		PanelMessageFunc_InternalSetTitle m_InternalSetTitle_register;
		PanelMessageFunc_InternalFlashWindow m_InternalFlashWindow_register;
		PanelMessageFunc_OnDialogVariablesChanged m_OnDialogVariablesChanged_register;
		Color _titleBarBgColor;
		Color _titleBarDisabledBgColor;
		Color _titleBarFgColor;
		Color _titleBarDisabledFgColor;
		TextImage * _title;
		bool _sizeable;
		bool _moveable;
		bool _hasFocus;
		Panel * _topGrip;
		Panel * _bottomGrip;
		Panel * _leftGrip;
		Panel * _rightGrip;
		Panel * _topLeftGrip;
		Panel * _topRightGrip;
		Panel * _bottomLeftGrip;
		Panel * _bottomRightGrip;
		Panel * _captionGrip;
		FrameButton * _minimizeButton;
		FrameButton * _maximizeButton;
		FrameButton * _minimizeToSysTrayButton;
		FrameButton * _closeButton;
		FrameSystemButton * _menuButton;
		Frame * _resizeable;
		bool _flashWindow;
		bool _nextFlashState;
		bool _drawTitleBar;
		bool m_bDeleteSelfOnClose;
		Menu * _sysMenu;
		VPANEL m_hPreviousModal;
		short unsigned int m_sOpenSoundName;
		short unsigned int m_sCloseSoundName;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "Frame" );
			MessageMapItem_t entry;
			entry.name = scriptname;
			entry.func = function;
			entry.numParams = paramCount;
			entry.firstParamType = (DataType_t)p1type;
			entry.firstParamName = p1name;
			entry.secondParamType = (DataType_t)p2type;
			entry.secondParamName = p2name;
			entry.nameSymbol = 0;
			entry.firstParamSymbol = 0;
			entry.secondParamSymbol = 0;
			map->entries.AddToTail( entry );
		}
		static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "Frame" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "Frame"; }
		static const char *GetPanelBaseClassName() { return "EditablePanel"; }
		Frame( Panel * arg1, const char * arg2, bool arg3, bool arg4 );
		virtual ~Frame(  );
		virtual void SetTitle( const char * arg1, bool arg2 );
		virtual void SetTitle( const wchar_t * arg1, bool arg2 );
		virtual void Activate(  );
		virtual void ActivateMinimized(  );
		virtual void Close(  );
		virtual void CloseModal(  );
		void SetOpenSound( const char * arg1 );
		void SetCloseSound( const char * arg1 );
		virtual void MoveToCenterOfScreen(  );
		virtual void SetMoveable( bool arg1 );
		virtual bool IsMoveable(  );
		virtual void SetSizeable( bool arg1 );
		virtual bool IsSizeable(  );
		virtual void SetMenuButtonVisible( bool arg1 );
		void SetMenuButtonResponsive( bool arg1 );
		virtual void SetMinimizeButtonVisible( bool arg1 );
		virtual void SetMaximizeButtonVisible( bool arg1 );
		virtual void SetMinimizeToSysTrayButtonVisible( bool arg1 );
		virtual void SetCloseButtonVisible( bool arg1 );
		virtual bool IsMinimized(  );
		virtual void FlashWindow(  );
		virtual void FlashWindowStop(  );
		virtual void OnCommand( const char * arg1 );
		virtual Menu * GetSysMenu(  );
		virtual void SetSysMenu( Menu * arg1 );
		virtual void SetTitleBarVisible( bool arg1 );
		virtual void SetDeleteSelfOnClose( bool arg1 );
		virtual void DoModal(  );
	protected:
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnKeyCodePressed( KeyCode arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void OnKeyTyped( wchar_t arg1 );
		virtual void OnKeyCodeReleased( KeyCode arg1 );
		virtual void OnKeyFocusTicked(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void PerformLayout(  );
		virtual void OnClose(  );
		virtual void OnMinimize(  );
		virtual void OnMinimizeToSysTray(  );
		virtual void OnCloseFrameButtonPressed(  );
		virtual void OnChildAdded( VPANEL arg1 );
		virtual void LoadControlSettings( const char * arg1, const char * arg2 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		virtual bool GetDefaultScreenPosition( int & arg1, int & arg2, int & arg3, int & arg4 );
		virtual void PaintBackground(  );
		virtual void GetClientArea( int & arg1, int & arg2, int & arg3, int & arg4 );
		virtual void ApplyUserConfigSettings( KeyValues * arg1 );
		virtual void GetUserConfigSettings( KeyValues * arg1 );
		virtual bool HasUserConfigSettings(  );
	private:
		virtual void InternalSetTitle( const char * arg1 );
		virtual void InternalFlashWindow(  );
		virtual void OnDialogVariablesChanged( KeyValues * arg1 );
		void SetupResizeCursors(  );
		void LayoutProportional( FrameButton * arg1 );
	};
	inline void Frame::PanelMessageFunc_Close::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Frame::AddToMap( "Close", (MessageFunc_t)&Frame::Close, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void Frame::PanelMessageFunc_CloseModal::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Frame::AddToMap( "CloseModal", (MessageFunc_t)&Frame::CloseModal, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void Frame::PanelMessageFunc_OnMinimize::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Frame::AddToMap( "Minimize", (MessageFunc_t)&Frame::OnMinimize, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void Frame::PanelMessageFunc_OnCloseFrameButtonPressed::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Frame::AddToMap( "CloseFrameButtonPressed", (MessageFunc_t)&Frame::OnCloseFrameButtonPressed, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void Frame::PanelMessageFunc_InternalSetTitle::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Frame::AddToMap( "SetTitle", (MessageFunc_t)&Frame::InternalSetTitle, 1,
				DATATYPE_CONSTCHARPTR, "text", DATATYPE_VOID, NULL );
		}

	}
	inline void Frame::PanelMessageFunc_InternalFlashWindow::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Frame::AddToMap( "FlashWindow", (MessageFunc_t)&Frame::InternalFlashWindow, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void Frame::PanelMessageFunc_OnDialogVariablesChanged::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Frame::AddToMap( "DialogVariables", (MessageFunc_t)&Frame::OnDialogVariablesChanged, 1,
				DATATYPE_KEYVALUES, NULL, DATATYPE_VOID, NULL );
		}

	}

}

#endif // VGUI_FRAME_H
