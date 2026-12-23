#ifndef VGUI_COMBOBOX_H
#define VGUI_COMBOBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "vgui/Dar.h"
#include "vgui_controls/TextEntry.h"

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

	class ComboBox : public TextEntry
	{
	public:
		class ComboBox_RegisterMap
		{
		public:
			ComboBox_RegisterMap(  ) { ComboBox::ChainToMap(); }
		};
		class PanelMessageFunc_ActivateItem
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_ActivateItem(  );
		};
		class PanelMessageFunc_OnMenuClose
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnMenuClose(  );
		};
		enum MenuDirection_e
		{
			LEFT = 0,
			RIGHT = 1,
			UP = 2,
			DOWN = 3,
			CURSOR = 4,
			ALIGN_WITH_PARENT = 5,
		};
	protected:
		class PanelMessageFunc_OnMenuItemSelected
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnMenuItemSelected(  );
		};
		class PanelMessageFunc_OnSetText
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnSetText(  );
		};
	public:
		ComboBox_RegisterMap m_RegisterClass;
		PanelMessageFunc_ActivateItem m_ActivateItem_register;
		PanelMessageFunc_OnMenuClose m_OnMenuClose_register;
	protected:
		PanelMessageFunc_OnMenuItemSelected m_OnMenuItemSelected_register;
		PanelMessageFunc_OnSetText m_OnSetText_register;
	private:
		Menu * m_pDropDown;
		ComboBoxButton * m_pButton;
		bool m_bAllowEdit;
		bool m_bHighlight;
		MenuDirection_e m_iDirection;
		int m_iOpenOffsetY;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap(  )
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "ComboBox" );
				map->pfnClassName = GetPanelClassName;
				if ( map && GetPanelBaseClassName() )
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		ComboBox( Panel * arg1, const char * arg2, int arg3, bool arg4 );
		virtual ~ComboBox(  );
		virtual void OnShowMenu( Menu * arg1 );
		virtual void OnHideMenu( Menu * arg1 );
		virtual void SetNumberOfEditLines( int arg1 );
		virtual int AddItem( const char * arg1, const KeyValues * arg2 );
		virtual int AddItem( const wchar_t * arg1, const KeyValues * arg2 );
		virtual int GetItemCount(  );
		virtual bool UpdateItem( int arg1, const char * arg2, const KeyValues * arg3 );
		virtual bool UpdateItem( int arg1, const wchar_t * arg2, const KeyValues * arg3 );
		virtual bool IsItemIDValid( int arg1 );
		virtual void SetItemEnabled( const char * arg1, bool arg2 );
		virtual void SetItemEnabled( int arg1, bool arg2 );
		virtual void DeleteAllItems(  );
		virtual void SortItems(  );
		virtual void SetDropdownButtonVisible( bool arg1 );
		virtual bool IsDropdownVisible(  );
		virtual void ActivateItem( int arg1 );
		virtual void ActivateItemByRow( int arg1 );
		virtual int GetActiveItem(  );
		virtual KeyValues * GetActiveItemUserData(  );
		virtual KeyValues * GetItemUserData( int arg1 );
		virtual void SetMenu( Menu * arg1 );
		virtual Menu * GetMenu(  );
		virtual void PerformLayout(  );
		virtual void ShowMenu(  );
		virtual void HideMenu(  );
		virtual void OnKillFocus(  );
		virtual void OnMenuClose(  );
		virtual void DoClick(  );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual void SetOpenDirection( MenuDirection_e arg1 );
		virtual void SetUseFallbackFont( bool arg1, HFont arg2 );
	protected:
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnMouseDoublePressed( MouseCode arg1 );
		virtual void OnMenuItemSelected(  );
		virtual void OnCommand( const char * arg1 );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void OnCursorEntered(  );
		virtual void OnCursorExited(  );
		virtual void OnSetText( const wchar_t * arg1 );
		virtual void OnSetFocus(  );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		void MoveAlongMenuItemList( int arg1 );
		virtual void OnKeyTyped( wchar_t arg1 );
	private:
		void DoMenuLayout(  );
	};

inline void ComboBox::PanelMessageFunc_ActivateItem::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ComboBox::AddToMap( "ActivateItem", (MessageFunc_t)&ComboBox::ActivateItem,
			1, DATATYPE_INT, "itemID", DATATYPE_VOID, NULL );
	}
}
inline ComboBox::PanelMessageFunc_ActivateItem::PanelMessageFunc_ActivateItem() { InitVar(); }

inline void ComboBox::PanelMessageFunc_OnMenuClose::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ComboBox::AddToMap( "MenuClose", (MessageFunc_t)&ComboBox::OnMenuClose,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline ComboBox::PanelMessageFunc_OnMenuClose::PanelMessageFunc_OnMenuClose() { InitVar(); }

inline void ComboBox::PanelMessageFunc_OnMenuItemSelected::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ComboBox::AddToMap( "MenuItemSelected", (MessageFunc_t)&ComboBox::OnMenuItemSelected,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline ComboBox::PanelMessageFunc_OnMenuItemSelected::PanelMessageFunc_OnMenuItemSelected() { InitVar(); }

inline void ComboBox::PanelMessageFunc_OnSetText::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ComboBox::AddToMap( "SetText", (MessageFunc_t)&ComboBox::OnSetText,
			1, DATATYPE_CONSTWCHARPTR, "text", DATATYPE_VOID, NULL );
	}
}
inline ComboBox::PanelMessageFunc_OnSetText::PanelMessageFunc_OnSetText() { InitVar(); }

inline void ComboBox::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "ComboBox" );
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
inline const char *ComboBox::GetPanelClassName() { return "ComboBox"; }
inline const char *ComboBox::GetPanelBaseClassName() { return "TextEntry"; }

inline void ComboBox::OnShowMenu( Menu *menu ) {}
inline void ComboBox::OnHideMenu( Menu *menu ) {}
inline Menu *ComboBox::GetMenu() { return m_pDropDown; }

}

#endif // VGUI_COMBOBOX_H
