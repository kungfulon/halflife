#ifndef VGUI_PROPERTYSHEET_H
#define VGUI_PROPERTYSHEET_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "../../common/compiler.h"
#include "vgui/Dar.h"

namespace vgui2
{
	class ComboBox;
	class PageTab;

	class PropertySheet : public Panel
	{
	public:
		class PropertySheet_RegisterMap
		{
		public:
			PropertySheet_RegisterMap(  );
		};
	protected:
		class PanelMessageFunc_OnTabPressed
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnTabPressed(  );
		};
		class PanelMessageFunc_OnTextChanged
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnTextChanged(  );
		};
		class PanelMessageFunc_OnOpenContextMenu
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnOpenContextMenu(  );
		};
		class PanelMessageFunc_OnApplyButtonEnable
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnApplyButtonEnable(  );
		};
		class PanelMessageFunc_OnDefaultButtonSet
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnDefaultButtonSet(  );
		};
		class PanelMessageFunc_OnCurrentDefaultButtonSet
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnCurrentDefaultButtonSet(  );
		};
		class PanelMessageFunc_OnFindDefaultButton
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnFindDefaultButton(  );
		};
	public:
		PropertySheet_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnTabPressed m_OnTabPressed_register;
		PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
		PanelMessageFunc_OnOpenContextMenu m_OnOpenContextMenu_register;
		PanelMessageFunc_OnApplyButtonEnable m_OnApplyButtonEnable_register;
		PanelMessageFunc_OnDefaultButtonSet m_OnDefaultButtonSet_register;
		PanelMessageFunc_OnCurrentDefaultButtonSet m_OnCurrentDefaultButtonSet_register;
		PanelMessageFunc_OnFindDefaultButton m_OnFindDefaultButton_register;
	private:
		Dar<vgui2::Panel*> _pages;
		Dar<vgui2::PageTab*> _pageTabs;
		Panel * _activePage;
		PageTab * _activeTab;
		int _tabHeight;
		int _tabWidth;
		int _activeTabIndex;
		bool _showTabs;
		ComboBox * _combo;
		bool _tabFocus;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap()
		{
			static bool chained = false;
			if ( !chained )
			{
				chained = true;
				PanelMessageMap *map = FindOrAddPanelMessageMap( "PropertySheet" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Panel" );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "PropertySheet" );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		PropertySheet( Panel * arg1, const char * arg2 );
		PropertySheet( Panel * arg1, const char * arg2, ComboBox * arg3 );
		virtual ~PropertySheet(  );
		virtual void AddPage( Panel * arg1, const char * arg2 );
		virtual void SetActivePage( Panel * arg1 );
		virtual void SetTabWidth( int arg1 );
		virtual Panel * GetActivePage(  );
		virtual void ResetAllData(  );
		virtual void ApplyChanges(  );
		virtual void RequestFocus( int arg1 );
		virtual bool RequestFocusPrev( VPANEL arg1 );
		virtual bool RequestFocusNext( VPANEL arg1 );
		virtual Panel * GetPage( int arg1 );
		virtual void DeletePage( Panel * arg1 );
		virtual Panel * GetActiveTab(  );
		virtual void GetActiveTabTitle( char * arg1, int arg2 );
		virtual bool GetTabTitle( int arg1, char * arg2, int arg3 );
		virtual int GetActivePageNum(  );
		virtual int GetNumPages(  );
		virtual void DisablePage( const char * arg1 );
		virtual void EnablePage( const char * arg1 );
		void RemoveAllPages(  );
	protected:
		virtual void PerformLayout(  );
		virtual Panel * HasHotkey( wchar_t arg1 );
		virtual void ChangeActiveTab( int arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void OnCommand( const char * arg1 );
		virtual void OnTabPressed( Panel * arg1 );
		virtual void OnTextChanged( Panel * arg1, const wchar_t * arg2 );
		virtual void OnOpenContextMenu(  );
		virtual void OnApplyButtonEnable(  );
		virtual void OnDefaultButtonSet( Panel * arg1 );
		virtual void OnCurrentDefaultButtonSet( Panel * arg1 );
		virtual void OnFindDefaultButton(  );
	private:
		virtual void EnDisPage( const char * arg1, bool arg2 );
	};
	
	inline PropertySheet::PropertySheet_RegisterMap::PropertySheet_RegisterMap() { PropertySheet::ChainToMap(); }
	
	inline void PropertySheet::PanelMessageFunc_OnTabPressed::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertySheet::AddToMap( "TabPressed", (MessageFunc_t)&PropertySheet::OnTabPressed,
				1, DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
		}
	}
	inline PropertySheet::PanelMessageFunc_OnTabPressed::PanelMessageFunc_OnTabPressed() { InitVar(); }
	
	inline void PropertySheet::PanelMessageFunc_OnTextChanged::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertySheet::AddToMap( "TextChanged", (MessageFunc_t)&PropertySheet::OnTextChanged,
				2, DATATYPE_PTR, "panel", DATATYPE_CONSTWCHARPTR, "text" );
		}
	}
	inline PropertySheet::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }
	
	inline void PropertySheet::PanelMessageFunc_OnOpenContextMenu::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertySheet::AddToMap( "OpenContextMenu", (MessageFunc_t)&PropertySheet::OnOpenContextMenu,
				0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}
	}
	inline PropertySheet::PanelMessageFunc_OnOpenContextMenu::PanelMessageFunc_OnOpenContextMenu() { InitVar(); }
	
	inline void PropertySheet::PanelMessageFunc_OnApplyButtonEnable::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertySheet::AddToMap( "ApplyButtonEnable", (MessageFunc_t)&PropertySheet::OnApplyButtonEnable,
				0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}
	}
	inline PropertySheet::PanelMessageFunc_OnApplyButtonEnable::PanelMessageFunc_OnApplyButtonEnable() { InitVar(); }
	
	inline void PropertySheet::PanelMessageFunc_OnDefaultButtonSet::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertySheet::AddToMap( "DefaultButtonSet", (MessageFunc_t)&PropertySheet::OnDefaultButtonSet,
				1, DATATYPE_PTR, "button", DATATYPE_VOID, NULL );
		}
	}
	inline PropertySheet::PanelMessageFunc_OnDefaultButtonSet::PanelMessageFunc_OnDefaultButtonSet() { InitVar(); }
	
	inline void PropertySheet::PanelMessageFunc_OnCurrentDefaultButtonSet::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertySheet::AddToMap( "CurrentDefaultButtonSet", (MessageFunc_t)&PropertySheet::OnCurrentDefaultButtonSet,
				1, DATATYPE_PTR, "button", DATATYPE_VOID, NULL );
		}
	}
	inline PropertySheet::PanelMessageFunc_OnCurrentDefaultButtonSet::PanelMessageFunc_OnCurrentDefaultButtonSet() { InitVar(); }
	
	inline void PropertySheet::PanelMessageFunc_OnFindDefaultButton::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertySheet::AddToMap( "FindDefaultButton", (MessageFunc_t)&PropertySheet::OnFindDefaultButton,
				0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}
	}
	inline PropertySheet::PanelMessageFunc_OnFindDefaultButton::PanelMessageFunc_OnFindDefaultButton() { InitVar(); }
	
	inline void PropertySheet::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		PanelMessageMap *map = FindOrAddPanelMessageMap( "PropertySheet" );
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
	HLSDK_NO_REORDER inline const char *PropertySheet::GetPanelClassName() { return "PropertySheet"; }
	inline const char *PropertySheet::GetPanelBaseClassName() { return "Panel"; }
}

#endif // VGUI_PROPERTYSHEET_H
