#ifndef VGUI_MENUBUTTON_H
#define VGUI_MENUBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Button.h"

namespace vgui2
{
	class Menu;
	class MenuButton : public Button
	{
	public:
		class MenuButton_RegisterMap
		{
		public:
			MenuButton_RegisterMap() { MenuButton::ChainToMap(); }
		};
		class PanelMessageFunc_OnMenuClose
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnMenuClose() { InitVar(); }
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
		MenuButton_RegisterMap m_RegisterClass;
		PanelMessageFunc_OnMenuClose m_OnMenuClose_register;
	private:
		Menu * m_pMenu;
		MenuDirection_e m_iDirection;
		int _openOffsetY;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "MenuButton" );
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
				map = FindOrAddPanelMessageMap( "MenuButton" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "MenuButton" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "MenuButton"; }
		static const char *GetPanelBaseClassName() { return "Button"; }
		MenuButton( Panel * arg1, const char * arg2, const char * arg3 );
		virtual ~MenuButton(  );
		virtual void OnShowMenu( Menu *menu ) {}
		virtual void OnHideMenu( Menu *menu ) {}
		virtual void SetMenu( Menu * arg1 );
		virtual void HideMenu(  );
		virtual void OnKillFocus(  );
		virtual void DrawFocusBorder( int arg1, int arg2, int arg3, int arg4 );
		virtual void OnMenuClose(  );
		virtual void DoClick(  );
		virtual void SetOpenOffsetY( int arg1 );
		virtual bool CanBeDefaultButton(  );
		virtual void SetOpenDirection( MenuDirection_e arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void OnCursorEntered(  );
	};

	inline void MenuButton::PanelMessageFunc_OnMenuClose::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			MenuButton::AddToMap( "MenuClose", (MessageFunc_t)&MenuButton::OnMenuClose, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}
	}
}

#endif // VGUI_MENUBUTTON_H
