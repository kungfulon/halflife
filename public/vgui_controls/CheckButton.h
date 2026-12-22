#ifndef VGUI_CHECKBUTTON_H
#define VGUI_CHECKBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "vgui/Dar.h"
#include "vgui_controls/ToggleButton.h"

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

	class CheckButton : public ToggleButton
	{
	public:
		class CheckButton_RegisterMap
		{
		public:
			CheckButton_RegisterMap() { CheckButton::ChainToMap(); }
		};
	protected:
		class PanelMessageFunc_OnCheckButtonChecked
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnCheckButtonChecked() { InitVar(); }
		};
	public:
		CheckButton_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnCheckButtonChecked m_OnCheckButtonChecked_register;
	private:
		CheckImage * _checkBoxImage;
		bool m_bCheckButtonCheckable;
		Color _selectedFgColor;
		IImage * m_pDefault;
		IImage * m_pSelected;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "CheckButton" );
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
				map = FindOrAddPanelMessageMap( "CheckButton" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "CheckButton" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "CheckButton"; }
		static const char *GetPanelBaseClassName() { return "ToggleButton"; }
		CheckButton( Panel * arg1, const char * arg2, const char * arg3 );
		virtual ~CheckButton(  );
		virtual void SetSelected( bool arg1 );
		virtual void SetCheckButtonCheckable( bool arg1 );
	protected:
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void OnCheckButtonChecked( Panel * arg1 );
		virtual Color GetButtonFgColor(  );
		virtual IBorder * GetBorder( bool arg1, bool arg2, bool arg3, bool arg4 );
	};
	inline void CheckButton::PanelMessageFunc_OnCheckButtonChecked::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			CheckButton::AddToMap( "CheckButtonChecked", (MessageFunc_t)&CheckButton::OnCheckButtonChecked, 1,
				DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
		}
	}
}

#endif // VGUI_CHECKBUTTON_H
