#ifndef VGUI_PROGRESSBAR_H
#define VGUI_PROGRESSBAR_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "vgui/Dar.h"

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

	class ProgressBar : public Panel
	{
	public:
		class ProgressBar_RegisterMap
		{
		public:
			ProgressBar_RegisterMap() { ProgressBar::ChainToMap(); }
		};
		class PanelMessageFunc_SetProgress
		{
		public:
			static void InitVar();
			PanelMessageFunc_SetProgress() { InitVar(); }
		};
	protected:
		class PanelMessageFunc_OnDialogVariablesChanged
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnDialogVariablesChanged() { InitVar(); }
		};
	public:
		ProgressBar_RegisterMap m_RegisterClass;
		PanelMessageFunc_SetProgress m_SetProgress_register;
	protected:
		PanelMessageFunc_OnDialogVariablesChanged m_OnDialogVariablesChanged_register;
	private:
		int _segmentCount;
		float _progress;
		int _segmentGap;
		int _segmentWide;
		int m_iBarInset;
		char * m_pszDialogVar;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "ProgressBar" );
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
		static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "ProgressBar" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "ProgressBar" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "ProgressBar"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		ProgressBar( Panel * arg1, const char * arg2 );
		virtual ~ProgressBar(  );
		virtual void SetProgress( float arg1 );
		float GetProgress(  );
		virtual void SetSegmentInfo( int arg1, int arg2 );
		static bool ConstructTimeRemainingString( wchar_t * arg1, int arg2, float arg3, float arg4, float arg5, float arg6, bool arg7 );
		void SetBarInset( int arg1 );
		int GetBarInset(  );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
	protected:
		virtual void PaintBackground(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void OnDialogVariablesChanged( KeyValues * arg1 );
	};

	inline void ProgressBar::PanelMessageFunc_SetProgress::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			ProgressBar::AddToMap( "SetProgress", (MessageFunc_t)&ProgressBar::SetProgress, 1,
				DATATYPE_FLOAT, "progress", DATATYPE_VOID, NULL );
		}
	}

	inline void ProgressBar::PanelMessageFunc_OnDialogVariablesChanged::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			ProgressBar::AddToMap( "DialogVariables", (MessageFunc_t)&ProgressBar::OnDialogVariablesChanged, 1,
				DATATYPE_KEYVALUES, NULL, DATATYPE_VOID, NULL );
		}
	}
}

#endif // VGUI_PROGRESSBAR_H
