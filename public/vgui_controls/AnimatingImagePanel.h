#ifndef VGUI_ANIMATINGIMAGEPANEL_H
#define VGUI_ANIMATINGIMAGEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "../../common/compiler.h"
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

	class AnimatingImagePanel : public Panel
	{
	public:
		class AnimatingImagePanel_RegisterMap
		{
		public:
			AnimatingImagePanel_RegisterMap() { AnimatingImagePanel::ChainToMap(); }
		};
		AnimatingImagePanel_RegisterMap m_RegisterClass;
	private:
		int m_iCurrentImage;
		int m_iNextFrameTime;
		int m_iFrameTimeMillis;
		CUtlVector<vgui2::IImage*> m_Frames;
		char * m_pImageName;
		bool m_bAnimating;
		bool m_bFiltered;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "AnimatingImagePanel" );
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
				map = FindOrAddPanelMessageMap( "AnimatingImagePanel" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual inline PanelMessageMap *GetMessageMap();
		static HLSDK_NO_REORDER const char *GetPanelClassName() { return "AnimatingImagePanel"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		AnimatingImagePanel( Panel * arg1, const char * arg2 );
		virtual void AddImage( IImage * arg1 );
		virtual void LoadAnimation( const char * arg1, int arg2 );
		virtual void StartAnimation(  );
		virtual void StopAnimation(  );
		virtual void ResetAnimation( int arg1 );
	protected:
		virtual void OnTick(  );
		virtual void PerformLayout(  );
		virtual void PaintBackground(  );
		virtual void GetSettings( KeyValues * arg1 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
	};
}

#ifndef VGUI_ANIMATINGIMAGEPANEL_DEFER_MESSAGE_MAP
#include "vgui_controls/AnimatingImagePanelMessageMapInline.h"
#endif

#endif // VGUI_ANIMATINGIMAGEPANEL_H
