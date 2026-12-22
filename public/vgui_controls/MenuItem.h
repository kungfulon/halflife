#ifndef VGUI_MENUITEM_H
#define VGUI_MENUITEM_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "vgui/Dar.h"
#include "vgui_controls/Button.h"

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

	class MenuItem : public Button
	{
	public:
		class MenuItem_RegisterMap
		{
		public:
			MenuItem_RegisterMap(  );
		};
		class PanelMessageFunc_OnKillFocus
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnKillFocus(  );
		};
		class PanelMessageFunc_ArmItem
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_ArmItem(  );
		};
		class PanelMessageFunc_DisarmItem
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_DisarmItem(  );
		};
	protected:
		class PanelMessageFunc_OnKeyModeSet
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnKeyModeSet(  );
		};
	private:
		enum 
		{
			CHECK_INSET = 6,
		};
	public:
		MenuItem_RegisterMap m_RegisterClass;
		PanelMessageFunc_OnKillFocus m_OnKillFocus_register;
		PanelMessageFunc_ArmItem m_ArmItem_register;
		PanelMessageFunc_DisarmItem m_DisarmItem_register;
	protected:
		PanelMessageFunc_OnKeyModeSet m_OnKeyModeSet_register;
	private:
		Menu * m_pCascadeMenu;
		bool m_bCheckable;
		bool m_bChecked;
		TextImage * m_pCascadeArrow;
		Image * m_pCheck;
		TextImage * m_pBlankCheck;
		KeyValues * m_pUserData;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "MenuItem" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		MenuItem( Menu * arg1, const char * arg2, const char * arg3, Menu * arg4, bool arg5 );
		MenuItem( Menu * arg1, const char * arg2, const wchar_t * arg3, Menu * arg4, bool arg5 );
		virtual ~MenuItem(  );
		virtual void FireActionSignal(  );
		virtual bool CanBeDefaultButton(  );
		virtual void OnCursorEntered(  );
		virtual void OnCursorExited(  );
		void CloseCascadeMenu(  );
		virtual void OnKillFocus(  );
		bool HasMenu(  );
		void SetTextImageSize( int arg1, int arg2 );
		void GetTextImageSize( int & arg1, int & arg2 );
		void GetArrowImageSize( int & arg1, int & arg2 );
		void GetCheckImageSize( int & arg1, int & arg2 );
		Menu * GetMenu(  );
		virtual void PerformLayout(  );
		virtual void OnCursorMoved( int arg1, int arg2 );
		virtual void ArmItem(  );
		virtual void DisarmItem(  );
		virtual void OnArmed(  );
		virtual void OnDisarmed(  );
		bool IsItemArmed(  );
		void OpenCascadeMenu(  );
		bool IsCheckable(  );
		bool IsChecked(  );
		void SetChecked( bool arg1 );
		KeyValues * GetUserData(  );
		void SetUserData( const KeyValues * arg1 );
		int GetActiveItem(  );
		Menu * GetParentMenu(  );
	protected:
		virtual void OnKeyCodeReleased( KeyCode arg1 );
		void OnMenuClose(  );
		virtual void OnKeyModeSet(  );
		virtual void Init(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual IBorder * GetBorder( bool arg1, bool arg2, bool arg3, bool arg4 );
	};

inline MenuItem::MenuItem_RegisterMap::MenuItem_RegisterMap() { MenuItem::ChainToMap(); }
inline void MenuItem::PanelMessageFunc_OnKillFocus::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		MenuItem::AddToMap( "MenuClose", (MessageFunc_t)&MenuItem::OnKillFocus,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline MenuItem::PanelMessageFunc_OnKillFocus::PanelMessageFunc_OnKillFocus() { InitVar(); }
inline void MenuItem::PanelMessageFunc_ArmItem::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		MenuItem::AddToMap( "ArmItem", (MessageFunc_t)&MenuItem::ArmItem,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline MenuItem::PanelMessageFunc_ArmItem::PanelMessageFunc_ArmItem() { InitVar(); }
inline void MenuItem::PanelMessageFunc_DisarmItem::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		MenuItem::AddToMap( "DisarmItem", (MessageFunc_t)&MenuItem::DisarmItem,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline MenuItem::PanelMessageFunc_DisarmItem::PanelMessageFunc_DisarmItem() { InitVar(); }
inline void MenuItem::PanelMessageFunc_OnKeyModeSet::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		MenuItem::AddToMap( "KeyModeSet", (MessageFunc_t)&MenuItem::OnKeyModeSet,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline MenuItem::PanelMessageFunc_OnKeyModeSet::PanelMessageFunc_OnKeyModeSet() { InitVar(); }
inline void MenuItem::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "MenuItem" );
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
inline const char *MenuItem::GetPanelClassName() { return "MenuItem"; }
inline const char *MenuItem::GetPanelBaseClassName() { return "Button"; }
inline void MenuItem::OnArmed() {}
inline void MenuItem::OnDisarmed() {}

}

#endif // VGUI_MENUITEM_H
