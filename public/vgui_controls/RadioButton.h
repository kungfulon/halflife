#ifndef VGUI_RADIOBUTTON_H
#define VGUI_RADIOBUTTON_H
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

	class RadioButton : public ToggleButton
	{
	public:
		class RadioButton_RegisterMap
		{
		public:
			RadioButton_RegisterMap() { RadioButton::ChainToMap(); }
		};
	protected:
		class PanelMessageFunc_OnRadioButtonChecked
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnRadioButtonChecked() { InitVar(); }
		};
	public:
		RadioButton_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnRadioButtonChecked m_OnRadioButtonChecked_register;
	private:
		RadioImage * _radioBoxImage;
		int _oldTabPosition;
		Color _selectedFgColor;
		int _subTabPosition;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "RadioButton" );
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
				map = FindOrAddPanelMessageMap( "RadioButton" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "RadioButton" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "RadioButton"; }
		static const char *GetPanelBaseClassName() { return "ToggleButton"; }
		RadioButton( Panel * arg1, const char * arg2, const char * arg3 );
		virtual ~RadioButton(  );
		virtual void SetSelected( bool arg1 );
		virtual int GetSubTabPosition(  );
		virtual void SetSubTabPosition( int arg1 );
		virtual int GetRadioTabPosition(  );
	protected:
		virtual void DoClick(  );
		virtual void Paint(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void OnRadioButtonChecked( int arg1 );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual IBorder * GetBorder( bool arg1, bool arg2, bool arg3, bool arg4 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		virtual void PerformLayout(  );
		RadioButton * FindBestRadioButton( int arg1 );
	};
	inline void RadioButton::PanelMessageFunc_OnRadioButtonChecked::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			RadioButton::AddToMap( "RadioButtonChecked", (MessageFunc_t)&RadioButton::OnRadioButtonChecked, 1,
				DATATYPE_INT, "tabposition", DATATYPE_VOID, NULL );
		}
	}
}

#endif // VGUI_RADIOBUTTON_H
