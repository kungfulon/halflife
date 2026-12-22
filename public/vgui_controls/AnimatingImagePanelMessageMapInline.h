#ifndef VGUI_ANIMATINGIMAGEPANEL_MESSAGE_MAP_INLINE_H
#define VGUI_ANIMATINGIMAGEPANEL_MESSAGE_MAP_INLINE_H

namespace vgui2
{
__attribute__((no_reorder)) inline PanelMessageMap *AnimatingImagePanel::GetMessageMap()
{
	static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "AnimatingImagePanel" );
	return s_pMap;
}
}

#endif // VGUI_ANIMATINGIMAGEPANEL_MESSAGE_MAP_INLINE_H
