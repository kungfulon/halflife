#ifndef VGUI_MENU_MESSAGE_MAP_INLINE_H
#define VGUI_MENU_MESSAGE_MAP_INLINE_H

namespace vgui2
{
// Taskbar emits its own copy. Only constrain the order in Menu.cpp.
#ifdef VGUI_MENU_DEFER_MESSAGE_MAP
__attribute__((no_reorder))
#endif
inline PanelMessageMap *Menu::GetMessageMap()
{
	static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
	return s_pMap;
}
}

#endif // VGUI_MENU_MESSAGE_MAP_INLINE_H
