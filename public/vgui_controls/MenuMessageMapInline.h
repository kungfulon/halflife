#ifndef VGUI_MENU_MESSAGE_MAP_INLINE_H
#define VGUI_MENU_MESSAGE_MAP_INLINE_H

#include "../../common/compiler.h"

namespace vgui2
{
// Taskbar emits its own copy. Only constrain the order in Menu.cpp.
#ifdef VGUI_MENU_DEFER_MESSAGE_MAP
HLSDK_NO_REORDER
#endif
inline PanelMessageMap *Menu::GetMessageMap()
{
	static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
	return s_pMap;
}
}

#endif // VGUI_MENU_MESSAGE_MAP_INLINE_H
