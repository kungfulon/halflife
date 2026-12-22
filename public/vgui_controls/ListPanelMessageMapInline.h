#ifndef VGUI_LIST_PANEL_MESSAGE_MAP_INLINE_H
#define VGUI_LIST_PANEL_MESSAGE_MAP_INLINE_H
namespace vgui2
{
inline PanelMessageMap *ListPanel::GetMessageMap()
{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "ListPanel" );
		return s_pMap;
}

inline void ListPanel::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ListPanel::AddToMap( "ScrollBarSliderMoved", (MessageFunc_t)&ListPanel::OnSliderMoved, 0,
			DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}

inline void ListPanel::PanelMessageFunc_OnColumnResized::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ListPanel::AddToMap( "ColumnResized", (MessageFunc_t)&ListPanel::OnColumnResized, 2,
			DATATYPE_INT, "column", DATATYPE_INT, "delta" );
	}
}

inline void ListPanel::PanelMessageFunc_OnSetSortColumn::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ListPanel::AddToMap( "SetSortColumn", (MessageFunc_t)&ListPanel::OnSetSortColumn, 1,
			DATATYPE_INT, "column", DATATYPE_VOID, NULL );
	}
}

inline void ListPanel::PanelMessageFunc_ResizeColumnToContents::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ListPanel::AddToMap( "ResizeColumnToContents", (MessageFunc_t)&ListPanel::ResizeColumnToContents, 1,
			DATATYPE_INT, "column", DATATYPE_VOID, NULL );
	}
}

inline void ListPanel::PanelMessageFunc_OpenColumnChoiceMenu::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ListPanel::AddToMap( "OpenColumnChoiceMenu", (MessageFunc_t)&ListPanel::OpenColumnChoiceMenu, 0,
			DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}

inline void ListPanel::PanelMessageFunc_OnToggleColumnVisible::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ListPanel::AddToMap( "ToggleColumnVisible", (MessageFunc_t)&ListPanel::OnToggleColumnVisible, 1,
			DATATYPE_INT, "col", DATATYPE_VOID, NULL );
	}
}
}
#endif
