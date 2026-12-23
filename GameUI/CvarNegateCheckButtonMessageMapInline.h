#ifndef GAMEUI_CVARNEGATECHECKBUTTON_MESSAGE_MAP_INLINE_H
#define GAMEUI_CVARNEGATECHECKBUTTON_MESSAGE_MAP_INLINE_H

#include "../common/compiler.h"

HLSDK_NO_REORDER inline vgui2::PanelMessageMap *CCvarNegateCheckButton::GetMessageMap()
{
	static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CCvarNegateCheckButton" );
	return s_pMap;
}

inline void CCvarNegateCheckButton::PanelMessageFunc_OnButtonChecked::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CCvarNegateCheckButton::AddToMap( "CheckButtonChecked", (vgui2::MessageFunc_t)&CCvarNegateCheckButton::OnButtonChecked,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}

#endif // GAMEUI_CVARNEGATECHECKBUTTON_MESSAGE_MAP_INLINE_H
