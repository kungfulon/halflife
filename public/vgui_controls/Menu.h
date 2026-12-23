#ifndef VGUI_MENU_H
#define VGUI_MENU_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "../../common/compiler.h"
#include "UtlVector.h"
#include "vgui/Dar.h"
#include "utllinkedlist.h"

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

	class Menu : public Panel
	{
		friend class MenuItem;
	public:
		class Menu_RegisterMap
		{
		public:
			Menu_RegisterMap(  );
		};
		enum MenuMode
		{
			MOUSE = 0,
			KEYBOARD = 1,
		};
	protected:
		class PanelMessageFunc_OnMenuItemSelected
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnMenuItemSelected(  );
		};
		class PanelMessageFunc_OnSliderMoved
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnSliderMoved(  );
		};
		class PanelMessageFunc_OnKeyModeSet
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnKeyModeSet(  );
		};
		class PanelMessageFunc_OnCursorEnteredMenuItem
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnCursorEnteredMenuItem(  );
		};
		class PanelMessageFunc_OnCursorExitedMenuItem
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnCursorExitedMenuItem(  );
		};
		enum 
		{
			SCROLLBAR_SIZE = 18,
			DEFAULT_MENU_ITEM_HEIGHT = 22,
			UP = -1,
			DOWN = 1,
		};
	public:
		Menu_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnMenuItemSelected m_OnMenuItemSelected_register;
		PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
		PanelMessageFunc_OnKeyModeSet m_OnKeyModeSet_register;
		PanelMessageFunc_OnCursorEnteredMenuItem m_OnCursorEnteredMenuItem_register;
		PanelMessageFunc_OnCursorExitedMenuItem m_OnCursorExitedMenuItem_register;
	private:
		int m_iMenuItemHeight;
		int m_iFixedWidth;
		int m_iMinimumWidth;
		int m_iNumVisibleLines;
		int m_iMenuItemBlurOffset;
		ScrollBar * m_pScroller;
		CUtlLinkedList<vgui2::MenuItem*, int> m_MenuItems;
		CUtlVector<int> m_SortedItems;
		bool _sizedForScrollBar : 1;
		bool m_bUseFallbackFont : 1;
		bool _recalculateWidth : 1;
		int _menuWide;
		int m_iCurrentlySelectedItemID;
		int m_iInputMode;
		int m_iCheckImageWidth;
		int m_iProportionalScrollBarSize;
		Color _borderDark;
		int m_iActivatedItem;
		HFont m_hItemFont;
		HFont m_hFallbackItemFont;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "Menu" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual inline PanelMessageMap *GetMessageMap();
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		Menu( Panel * arg1, const char * arg2 );
		virtual ~Menu(  );
		static void PlaceContextMenu( Panel * arg1, Menu * arg2 );
		virtual int AddMenuItem( const char * arg1, const char * arg2, const char * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddMenuItem( const char * arg1, const wchar_t * arg2, const char * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddMenuItem( const char * arg1, const char * arg2, KeyValues * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddMenuItem( const char * arg1, const wchar_t * arg2, KeyValues * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddMenuItem( const char * arg1, const char * arg2, Panel * arg3, const KeyValues * arg4 );
		virtual int AddMenuItem( const char * arg1, KeyValues * arg2, Panel * arg3, const KeyValues * arg4 );
		virtual int AddMenuItem( const char * arg1, Panel * arg2, const KeyValues * arg3 );
		virtual int AddCheckableMenuItem( const char * arg1, const char * arg2, const char * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddCheckableMenuItem( const char * arg1, const wchar_t * arg2, const char * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddCheckableMenuItem( const char * arg1, const char * arg2, KeyValues * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddCheckableMenuItem( const char * arg1, const wchar_t * arg2, KeyValues * arg3, Panel * arg4, const KeyValues * arg5 );
		virtual int AddCheckableMenuItem( const char * arg1, const char * arg2, Panel * arg3, const KeyValues * arg4 );
		virtual int AddCheckableMenuItem( const char * arg1, KeyValues * arg2, Panel * arg3, const KeyValues * arg4 );
		virtual int AddCheckableMenuItem( const char * arg1, Panel * arg2, const KeyValues * arg3 );
		virtual int AddCascadingMenuItem( const char * arg1, const char * arg2, const char * arg3, Panel * arg4, Menu * arg5, const KeyValues * arg6 );
		virtual int AddCascadingMenuItem( const char * arg1, const wchar_t * arg2, const char * arg3, Panel * arg4, Menu * arg5, const KeyValues * arg6 );
		virtual int AddCascadingMenuItem( const char * arg1, const char * arg2, KeyValues * arg3, Panel * arg4, Menu * arg5, const KeyValues * arg6 );
		virtual int AddCascadingMenuItem( const char * arg1, const wchar_t * arg2, KeyValues * arg3, Panel * arg4, Menu * arg5, const KeyValues * arg6 );
		virtual int AddCascadingMenuItem( const char * arg1, const char * arg2, Panel * arg3, Menu * arg4, const KeyValues * arg5 );
		virtual int AddCascadingMenuItem( const char * arg1, KeyValues * arg2, Panel * arg3, Menu * arg4, const KeyValues * arg5 );
		virtual int AddCascadingMenuItem( const char * arg1, Panel * arg2, Menu * arg3, const KeyValues * arg4 );
		virtual int AddMenuItem( MenuItem * arg1 );
		virtual void UpdateMenuItem( int arg1, const char * arg2, KeyValues * arg3, const KeyValues * arg4 );
		virtual void UpdateMenuItem( int arg1, const wchar_t * arg2, KeyValues * arg3, const KeyValues * arg4 );
		virtual bool IsValidMenuID( int arg1 );
		virtual int GetInvalidMenuID(  );
		virtual KeyValues * GetItemUserData( int arg1 );
		virtual void SetItemEnabled( const char * arg1, bool arg2 );
		virtual void SetItemEnabled( int arg1, bool arg2 );
		virtual void SetItemVisible( const char * arg1, bool arg2 );
		virtual void SetItemVisible( int arg1, bool arg2 );
		virtual void DeleteAllItems(  );
		virtual void SetFixedWidth( int arg1 );
		virtual void SetMenuItemHeight( int arg1 );
		virtual void SetMenuItemBlurOffset( int arg1 );
		virtual void SetNumberOfVisibleItems( int arg1 );
		virtual void PerformLayout(  );
		virtual void SetBorder( IBorder * arg1 );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void OnKeyTyped( wchar_t arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void SetVisible( bool arg1 );
		virtual void ActivateItem( int arg1 );
		virtual void ActivateItemByRow( int arg1 );
		virtual int GetActiveItem(  );
		virtual int GetItemCount(  );
		virtual int GetMenuID( int arg1 );
		int GetCurrentlyVisibleItemsCount(  );
		MenuItem * GetMenuItem( int arg1 );
		int GetMenuItemID( MenuItem * arg1 );
		void CloseOtherMenus( MenuItem * arg1 );
		virtual void OnKillFocus(  );
		int GetMenuMode(  );
		void SetCurrentlyHighlightedItem( int arg1 );
		int GetCurrentlyHighlightedItem(  );
		void ClearCurrentlyHighlightedItem(  );
		void SetMenuItemChecked( int arg1, bool arg2 );
		bool IsChecked( int arg1 );
		void SetMinimumWidth( int arg1 );
		int GetMinimumWidth(  );
		virtual void SetFgColor( Color arg1 );
		virtual void SetBgColor( Color arg1 );
		virtual void SetFont( HFont arg1 );
		void SetUseFallbackFont( bool arg1, HFont arg2 );
	protected:
		int AddMenuItemCharCommand( MenuItem * arg1, const char * arg2, Panel * arg3, const KeyValues * arg4 );
		int AddMenuItemKeyValuesCommand( MenuItem * arg1, KeyValues * arg2, Panel * arg3, const KeyValues * arg4 );
		virtual void OnCommand( const char * arg1 );
		virtual void OnMenuItemSelected( Panel * arg1 );
		virtual void AddScrollBar(  );
		virtual void RemoveScrollBar(  );
		virtual void OnSliderMoved(  );
		virtual void Paint(  );
		virtual void LayoutMenuBorder(  );
		virtual void MakeItemsVisibleInScrollRange(  );
		virtual void OnMouseWheeled( int arg1 );
		void CalculateWidth(  );
		void ForceCalculateWidth(  );
		void LayoutScrollBar(  );
		void PositionCascadingMenu(  );
		void SizeMenuItems(  );
		virtual void OnCursorMoved( int arg1, int arg2 );
		virtual void OnKeyCodePressed( KeyCode arg1 );
		void OnMenuClose(  );
		virtual void OnKeyModeSet(  );
		void SetCurrentlySelectedItem( MenuItem * arg1 );
		void SetCurrentlySelectedItem( int arg1 );
		virtual void OnCursorEnteredMenuItem( int arg1 );
		virtual void OnCursorExitedMenuItem( int arg1 );
		void MoveAlongMenuItemList( int arg1, int arg2 );
	private:
		MenuItem * GetParentMenuItem(  );
	};

inline Menu::Menu_RegisterMap::Menu_RegisterMap() { Menu::ChainToMap(); }
}

#ifndef VGUI_MENU_DEFER_MESSAGE_MAP
#include "vgui_controls/MenuMessagesInline.h"
#endif

namespace vgui2
{
inline void Menu::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "Menu" );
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
HLSDK_NO_REORDER inline const char *Menu::GetPanelClassName() { return "Menu"; }
inline const char *Menu::GetPanelBaseClassName() { return "Panel"; }

}

#ifndef VGUI_MENU_DEFER_MESSAGE_MAP
#include "vgui_controls/MenuMessageMapInline.h"
#endif

#endif // VGUI_MENU_H
