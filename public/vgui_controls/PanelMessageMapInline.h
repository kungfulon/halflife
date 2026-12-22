#ifndef VGUI_PANEL_MESSAGE_MAP_INLINE_H
#define VGUI_PANEL_MESSAGE_MAP_INLINE_H

namespace vgui2
{
inline PanelMessageMap *Panel::GetMessageMap()
{
	static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
	return s_pMap;
}
}

#endif // VGUI_PANEL_MESSAGE_MAP_INLINE_H
