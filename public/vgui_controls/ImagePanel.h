#ifndef VGUI_IMAGEPANEL_H
#define VGUI_IMAGEPANEL_H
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

	class ImagePanel : public Panel
	{
	public:
		class ImagePanel_RegisterMap
		{
		public:
			ImagePanel_RegisterMap() { ImagePanel::ChainToMap(); }
		};
		ImagePanel_RegisterMap m_RegisterClass;
	private:
		IImage * m_pImage;
		char * m_pszImageName;
		char * m_pszColorName;
		bool m_bScaleImage;
		Color m_FillColor;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "ImagePanel" );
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
				map = FindOrAddPanelMessageMap( "ImagePanel" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "ImagePanel" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "ImagePanel"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		ImagePanel( Panel * arg1, const char * arg2 );
		virtual ~ImagePanel(  );
		void SetImage( IImage * arg1, bool arg2 );
		virtual void SetImage( IImage * arg1 );
		virtual IImage * GetImage(  );
		void GetImageSize( int & arg1, int & arg2 );
		void SetImageSize( int arg1, int arg2 );
	protected:
		virtual void PaintBackground(  );
		virtual void GetSettings( KeyValues * arg1 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual void ApplySchemeSettings( IScheme * arg1 );
	};
}

#endif // VGUI_IMAGEPANEL_H
