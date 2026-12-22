#ifndef VGUI_MENU_MESSAGES_INLINE_H
#define VGUI_MENU_MESSAGES_INLINE_H

namespace vgui2
{
inline void Menu::PanelMessageFunc_OnMenuItemSelected::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		Menu::AddToMap( "MenuItemSelected", (MessageFunc_t)&Menu::OnMenuItemSelected,
			1, DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
	}
}
inline Menu::PanelMessageFunc_OnMenuItemSelected::PanelMessageFunc_OnMenuItemSelected() { InitVar(); }
inline void Menu::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		Menu::AddToMap( "ScrollBarSliderMoved", (MessageFunc_t)&Menu::OnSliderMoved,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline Menu::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }
inline void Menu::PanelMessageFunc_OnKeyModeSet::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		Menu::AddToMap( "KeyModeSet", (MessageFunc_t)&Menu::OnKeyModeSet,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline Menu::PanelMessageFunc_OnKeyModeSet::PanelMessageFunc_OnKeyModeSet() { InitVar(); }
inline void Menu::PanelMessageFunc_OnCursorEnteredMenuItem::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		Menu::AddToMap( "CursorEnteredMenuItem", (MessageFunc_t)&Menu::OnCursorEnteredMenuItem,
			1, DATATYPE_INT, "VPanel", DATATYPE_VOID, NULL );
	}
}
inline Menu::PanelMessageFunc_OnCursorEnteredMenuItem::PanelMessageFunc_OnCursorEnteredMenuItem() { InitVar(); }
inline void Menu::PanelMessageFunc_OnCursorExitedMenuItem::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		Menu::AddToMap( "CursorExitedMenuItem", (MessageFunc_t)&Menu::OnCursorExitedMenuItem,
			1, DATATYPE_INT, "VPanel", DATATYPE_VOID, NULL );
	}
}
inline Menu::PanelMessageFunc_OnCursorExitedMenuItem::PanelMessageFunc_OnCursorExitedMenuItem() { InitVar(); }
}

#endif // VGUI_MENU_MESSAGES_INLINE_H
