#ifndef VGUI_QUERYBOX_MESSAGE_MAP_INLINE_H
#define VGUI_QUERYBOX_MESSAGE_MAP_INLINE_H

namespace vgui2
{
inline PanelMessageMap *QueryBox::GetMessageMap()
{
	static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
	return s_pMap;
}
}

#endif // VGUI_QUERYBOX_MESSAGE_MAP_INLINE_H
