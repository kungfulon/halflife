#ifndef VGUI_BUILDMODEDIALOG_H
#define VGUI_BUILDMODEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "../../common/compiler.h"
#include "UtlVector.h"
#include "vgui/Dar.h"
#include "vgui_controls/Frame.h"

class CheckImage;
class RadioImage;
struct PanelItem_t;

namespace vgui2
{
	class AnimatingImagePanel;
	class BuildGroup;
	class BuildModeDialog;
	class Button;
	class CBitmapImagePanel;
	class CItemButton;
	class CSectionHeader;
	class CheckButton;
	class ClickPanel;
	class ComboBox;
	class ComboBoxButton;
	class Divider;
	class EditablePanel;
	class FastSortListPanelItem;
	class FocusNavGroup;
	class Frame;
	class FrameButton;
	class FrameSystemButton;
	class HTML;
	class IClientPanel;
	class IImage;
	class Image;
	class ImageList;
	class ImagePanel;
	class Label;
	class ListPanel;
	class ListPanelItem;
	class Menu;
	class MenuButton;
	class MenuItem;
	class MessageBox;
	struct MessageMapItem_t;
	class PHandle;
	class PageTab;
	class Panel;
	class PanelHorizListPanel;
	class PanelListPanel;
	struct PanelMap_t;
	struct PanelMessageMap;
	class ProgressBar;
	class PropertyDialog;
	class PropertyPage;
	class PropertySheet;
	class QueryBox;
	class RadioButton;
	class RichText;
	class ScrollBar;
	class ScrollBarSlider;
	class SectionedListPanel;
	class Slider;
	class TestScriptController;
	class TextEntry;
	class TextImage;
	class ToggleButton;
	class Tooltip;
	class URLLabel;
	class VPanelHandle;

	class BuildModeDialog : public Frame
	{
	public:
		class BuildModeDialog_RegisterMap
		{
		public:
			BuildModeDialog_RegisterMap(  ) { BuildModeDialog::ChainToMap(); }
		};
		class PanelMessageFunc_SetActiveControl
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_SetActiveControl(  );
		};
		class PanelMessageFunc_UpdateControlData
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_UpdateControlData(  );
		};
		class PanelMessageFunc_StoreUndoSettings
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_StoreUndoSettings(  );
		};
	private:
		class PanelMessageFunc_ApplyDataToControls
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_ApplyDataToControls(  );
		};
		class PanelMessageFunc_OnTextChanged
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnTextChanged(  );
		};
		class PanelMessageFunc_OnDeletePanel
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnDeletePanel(  );
		};
		class PanelMessageFunc_DoUndo
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_DoUndo(  );
		};
		class PanelMessageFunc_DoCopy
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_DoCopy(  );
		};
		class PanelMessageFunc_DoPaste
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_DoPaste(  );
		};
		class PanelMessageFunc_EnableSaveButton
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_EnableSaveButton(  );
		};
		class PanelMessageFunc_ShutdownBuildMode
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_ShutdownBuildMode(  );
		};
		class PanelMessageFunc_OnPanelMoved
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnPanelMoved(  );
		};
		class PanelMessageFunc_OnSetClipboardText
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnSetClipboardText(  );
		};
		enum 
		{
			TYPE_STRING = 0,
			TYPE_INTEGER = 1,
			TYPE_COLOR = 2,
			TYPE_ALIGNMENT = 3,
			TYPE_AUTORESIZE = 4,
			TYPE_CORNER = 5,
			TYPE_LOCALIZEDSTRING = 6,
		};
		class PanelList;
	public:
		BuildModeDialog_RegisterMap m_RegisterClass;
		PanelMessageFunc_SetActiveControl m_SetActiveControl_register;
		PanelMessageFunc_UpdateControlData m_UpdateControlData_register;
		PanelMessageFunc_StoreUndoSettings m_StoreUndoSettings_register;
	private:
		PanelMessageFunc_ApplyDataToControls m_ApplyDataToControls_register;
		PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
		PanelMessageFunc_OnDeletePanel m_OnDeletePanel_register;
		PanelMessageFunc_DoUndo m_DoUndo_register;
		PanelMessageFunc_DoCopy m_DoCopy_register;
		PanelMessageFunc_DoPaste m_DoPaste_register;
		PanelMessageFunc_EnableSaveButton m_EnableSaveButton_register;
		PanelMessageFunc_ShutdownBuildMode m_ShutdownBuildMode_register;
		PanelMessageFunc_OnPanelMoved m_OnPanelMoved_register;
		PanelMessageFunc_OnSetClipboardText m_OnSetClipboardText_register;
		Panel * m_pCurrentPanel;
		BuildGroup * m_pBuildGroup;
		Label * m_pStatusLabel;
		ComboBox * m_pFileSelectionCombo;
		Divider * m_pDivider;
		PanelList * m_pPanelList;
		Button * m_pSaveButton;
		Button * m_pApplyButton;
		Button * m_pExitButton;
		Button * m_pDeleteButton;
		MenuButton * m_pVarsButton;
		bool _autoUpdate;
		ComboBox * m_pAddNewControlCombo;
		KeyValues * _undoSettings;
		KeyValues * _copySettings;
		char _copyClassName[255];
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap(  )
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( GetPanelClassName() );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual inline PanelMessageMap *GetMessageMap();
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		BuildModeDialog( BuildGroup * arg1 );
		virtual ~BuildModeDialog(  );
		virtual void SetActiveControl( Panel * arg1 );
		virtual void UpdateControlData( Panel * arg1 );
		virtual KeyValues * StoreSettings(  );
		virtual void StoreUndoSettings(  );
	protected:
		virtual void PerformLayout(  );
		virtual void OnClose(  );
		virtual void OnCommand( const char * arg1 );
	private:
		void CreateControls(  );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void ApplyDataToControls(  );
		virtual void OnTextChanged( Panel * arg1 );
		virtual void OnDeletePanel(  );
		void ExitBuildMode(  );
		Panel * OnNewControl( const char * arg1, int arg2, int arg3 );
		virtual void DoUndo(  );
		virtual void DoCopy(  );
		virtual void DoPaste(  );
		virtual void EnableSaveButton(  );
		void RevertToSaved(  );
		void ShowHelp(  );
		virtual void ShutdownBuildMode(  );
		virtual void OnPanelMoved(  );
		virtual void OnSetClipboardText( const char * arg1 );
		void RemoveAllControls(  );
		void UpdateEditControl( PanelItem_t & arg1, const char * arg2 );
	};
}

namespace vgui2
{
inline void BuildModeDialog::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
    int p1type, const char *p1name, int p2type, const char *p2name )
{
    PanelMessageMap *map = FindOrAddPanelMessageMap( GetPanelClassName() );
    MessageMapItem_t entry;
    entry.name = scriptname;
    entry.func = function;
    entry.numParams = paramCount;
    entry.firstParamType = (DataType_t)p1type;
    entry.firstParamName = p1name;
    entry.secondParamType = (DataType_t)p2type;
    entry.secondParamName = p2name;
    entry.nameSymbol = 0;
    entry.firstParamSymbol = 0;
    entry.secondParamSymbol = 0;
    map->entries.AddToTail( entry );
}
HLSDK_NO_REORDER inline const char *BuildModeDialog::GetPanelClassName() { return "BuildModeDialog"; }
inline const char *BuildModeDialog::GetPanelBaseClassName() { return "Frame"; }
}

#ifndef VGUI_BUILDMODEDIALOG_DEFER_MESSAGE_MAP
#include "vgui_controls/BuildModeDialogMessageMapInline.h"
#endif

#endif // VGUI_BUILDMODEDIALOG_H
