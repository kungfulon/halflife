#ifndef VGUI_BUTTON_H
#define VGUI_BUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "vgui/Dar.h"
#include "vgui_controls/Label.h"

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

	class Button : public Label
	{
	public:
		class Button_RegisterMap
		{
		public:
			Button_RegisterMap() { Button::ChainToMap(); }
		};
		class PanelMessageFunc_DoClick
		{
		public:
			static void InitVar();
			PanelMessageFunc_DoClick() { InitVar(); }
		};
		class PanelMessageFunc_OnHotkey
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnHotkey() { InitVar(); }
		};
		enum ActivationType_t
		{
			ACTIVATE_ONPRESSEDANDRELEASED = 0,
			ACTIVATE_ONPRESSED = 1,
			ACTIVATE_ONRELEASED = 2,
		};
		class PanelMessageFunc_SetAsDefaultButton
		{
		public:
			static void InitVar();
			PanelMessageFunc_SetAsDefaultButton() { InitVar(); }
		};
		class PanelMessageFunc_SetAsCurrentDefaultButton
		{
		public:
			static void InitVar();
			PanelMessageFunc_SetAsCurrentDefaultButton() { InitVar(); }
		};
	protected:
		class PanelMessageFunc_OnSetState
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnSetState() { InitVar(); }
		};
	public:
		Button_RegisterMap m_RegisterClass;
		PanelMessageFunc_DoClick m_DoClick_register;
		PanelMessageFunc_OnHotkey m_OnHotkey_register;
		PanelMessageFunc_SetAsDefaultButton m_SetAsDefaultButton_register;
		PanelMessageFunc_SetAsCurrentDefaultButton m_SetAsCurrentDefaultButton_register;
	protected:
		PanelMessageFunc_OnSetState m_OnSetState_register;
	private:
		bool _armed;
		bool _depressed;
		bool _selected;
		bool _forceDepressed;
		bool _buttonBorderEnabled;
		bool _useCaptureMouse;
		bool _keyDown;
		int _mouseClickMask;
		KeyValues * _actionMessage;
		ActivationType_t _activationType;
		IBorder * _defaultBorder;
		IBorder * _depressedBorder;
		IBorder * _keyFocusBorder;
		Color _defaultFgColor;
		Color _defaultBgColor;
		Color _armedFgColor;
		Color _armedBgColor;
		Color _depressedFgColor;
		Color _depressedBgColor;
		Color _keyboardFocusColor;
		short unsigned int m_sArmedSoundName;
		short unsigned int m_sDepressedSoundName;
		short unsigned int m_sReleasedSoundName;
		bool _defaultButton;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "Button" );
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
				map = FindOrAddPanelMessageMap( "Button" );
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
		static const char *GetPanelClassName() { return "Button"; }
		static const char *GetPanelBaseClassName() { return "Label"; }
		Button( Panel * arg1, const char * arg2, const char * arg3 );
		Button( Panel * arg1, const char * arg2, const wchar_t * arg3 );
		virtual ~Button(  );
	private:
		void Init(  );
	public:
		virtual void SetArmed( bool arg1 );
		virtual bool IsArmed(  );
		virtual bool IsDepressed(  );
		virtual void ForceDepressed( bool arg1 );
		virtual void RecalculateDepressedState(  );
		virtual void SetSelected( bool arg1 );
		virtual bool IsSelected(  );
		virtual void SetUseCaptureMouse( bool arg1 );
		virtual bool IsUseCaptureMouseEnabled(  );
		virtual void DoClick(  );
		virtual void OnHotkey() { DoClick(); }
		virtual void SetMouseClickEnabled( MouseCode arg1, bool arg2 );
		virtual bool IsMouseClickEnabled( MouseCode arg1 );
		virtual void SetButtonActivationType( ActivationType_t arg1 );
		virtual void FireActionSignal(  );
		virtual void PerformLayout(  );
		virtual bool RequestInfo( KeyValues * arg1 );
		virtual bool CanBeDefaultButton(  );
		virtual void SetAsDefaultButton( int arg1 );
		virtual void SetAsCurrentDefaultButton( int arg1 );
		virtual void OnSetFocus(  );
		virtual void OnKillFocus(  );
		virtual void SetButtonBorderEnabled( bool arg1 );
		virtual void SetDefaultColor( Color arg1, Color arg2 );
		virtual void SetArmedColor( Color arg1, Color arg2 );
		virtual void SetDepressedColor( Color arg1, Color arg2 );
		virtual Color GetButtonFgColor(  );
		virtual Color GetButtonBgColor(  );
		virtual void SetDefaultBorder( IBorder * arg1 );
		virtual void SetDepressedBorder( IBorder * arg1 );
		virtual void SetKeyFocusBorder( IBorder * arg1 );
		virtual void SetCommand( const char * arg1 );
		virtual void SetCommand( KeyValues * arg1 );
		void SetArmedSound( const char * arg1 );
		void SetDepressedSound( const char * arg1 );
		void SetReleasedSound( const char * arg1 );
		virtual void OnCursorEntered(  );
		virtual void OnCursorExited(  );
		virtual void SizeToContents(  );
	protected:
		virtual void DrawFocusBorder( int arg1, int arg2, int arg3, int arg4 );
		virtual void Paint(  );
		virtual IBorder * GetBorder( bool arg1, bool arg2, bool arg3, bool arg4 );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void OnSetState( int arg1 );
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnMouseDoublePressed( MouseCode arg1 );
		virtual void OnMouseReleased( MouseCode arg1 );
		virtual void OnKeyCodePressed( KeyCode arg1 );
		virtual void OnKeyCodeReleased( KeyCode arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		bool IsArmed() const { return _armed; }
		bool IsDepressed() const { return _depressed; }
	};
	inline void Button::PanelMessageFunc_DoClick::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Button::AddToMap( "PressButton", (MessageFunc_t)&Button::DoClick, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}
	}
	inline void Button::PanelMessageFunc_OnHotkey::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Button::AddToMap( "Hotkey", (MessageFunc_t)&Button::OnHotkey, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}
	}
	inline void Button::PanelMessageFunc_SetAsDefaultButton::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Button::AddToMap( "SetAsDefaultButton", (MessageFunc_t)&Button::SetAsDefaultButton, 1,
				DATATYPE_INT, "state", DATATYPE_VOID, NULL );
		}
	}
	inline void Button::PanelMessageFunc_SetAsCurrentDefaultButton::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Button::AddToMap( "SetAsCurrentDefaultButton", (MessageFunc_t)&Button::SetAsCurrentDefaultButton, 1,
				DATATYPE_INT, "state", DATATYPE_VOID, NULL );
		}
	}
	inline void Button::PanelMessageFunc_OnSetState::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Button::AddToMap( "SetState", (MessageFunc_t)&Button::OnSetState, 1,
				DATATYPE_INT, "state", DATATYPE_VOID, NULL );
		}
	}

}

#endif // VGUI_BUTTON_H
