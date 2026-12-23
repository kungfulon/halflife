#ifndef VGUI_ANIMATINGIMAGEPANEL_MESSAGE_MAP_INLINE_H
#define VGUI_ANIMATINGIMAGEPANEL_MESSAGE_MAP_INLINE_H

#include "../../common/compiler.h"

namespace vgui2
{
HLSDK_NO_REORDER inline PanelMessageMap *AnimatingImagePanel::GetMessageMap()
{
	static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "AnimatingImagePanel" );
	return s_pMap;
}
}

#endif // VGUI_ANIMATINGIMAGEPANEL_MESSAGE_MAP_INLINE_H
