#ifndef VGUI_BUILDMODEDIALOG_MESSAGE_MAP_INLINE_H
#define VGUI_BUILDMODEDIALOG_MESSAGE_MAP_INLINE_H
#include "../../common/compiler.h"
namespace vgui2
{
#ifdef VGUI_BUILDMODEDIALOG_DEFER_MESSAGE_MAP
HLSDK_USED
#endif
inline PanelMessageMap *BuildModeDialog::GetMessageMap()
{
	static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
	return s_pMap;
}

inline void BuildModeDialog::PanelMessageFunc_SetActiveControl::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "SetActiveControl", (MessageFunc_t)&BuildModeDialog::SetActiveControl, 1, DATATYPE_PTR, "panelPtr", DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_SetActiveControl::PanelMessageFunc_SetActiveControl() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_UpdateControlData::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "UpdateControlData", (MessageFunc_t)&BuildModeDialog::UpdateControlData, 1, DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_UpdateControlData::PanelMessageFunc_UpdateControlData() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_StoreUndoSettings::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "StoreUndo", (MessageFunc_t)&BuildModeDialog::StoreUndoSettings, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_StoreUndoSettings::PanelMessageFunc_StoreUndoSettings() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_ApplyDataToControls::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "ApplyDataToControls", (MessageFunc_t)&BuildModeDialog::ApplyDataToControls, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_ApplyDataToControls::PanelMessageFunc_ApplyDataToControls() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "TextChanged", (MessageFunc_t)&BuildModeDialog::OnTextChanged, 1, DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_OnDeletePanel::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "DeletePanel", (MessageFunc_t)&BuildModeDialog::OnDeletePanel, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_OnDeletePanel::PanelMessageFunc_OnDeletePanel() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_DoUndo::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "Undo", (MessageFunc_t)&BuildModeDialog::DoUndo, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_DoUndo::PanelMessageFunc_DoUndo() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_DoCopy::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "Copy", (MessageFunc_t)&BuildModeDialog::DoCopy, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_DoCopy::PanelMessageFunc_DoCopy() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_DoPaste::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "Paste", (MessageFunc_t)&BuildModeDialog::DoPaste, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_DoPaste::PanelMessageFunc_DoPaste() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_EnableSaveButton::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "EnableSaveButton", (MessageFunc_t)&BuildModeDialog::EnableSaveButton, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_EnableSaveButton::PanelMessageFunc_EnableSaveButton() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_ShutdownBuildMode::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "Close", (MessageFunc_t)&BuildModeDialog::ShutdownBuildMode, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_ShutdownBuildMode::PanelMessageFunc_ShutdownBuildMode() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_OnPanelMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "PanelMoved", (MessageFunc_t)&BuildModeDialog::OnPanelMoved, 0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_OnPanelMoved::PanelMessageFunc_OnPanelMoved() { InitVar(); }
inline void BuildModeDialog::PanelMessageFunc_OnSetClipboardText::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		BuildModeDialog::AddToMap( "SetClipboardText", (MessageFunc_t)&BuildModeDialog::OnSetClipboardText, 1, DATATYPE_CONSTCHARPTR, "text", DATATYPE_VOID, NULL );
	}
}
inline BuildModeDialog::PanelMessageFunc_OnSetClipboardText::PanelMessageFunc_OnSetClipboardText() { InitVar(); }
}

#endif // VGUI_BUILDMODEDIALOG_MESSAGE_MAP_INLINE_H
