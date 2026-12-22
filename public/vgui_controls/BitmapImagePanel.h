#ifndef VGUI_CBITMAPIMAGEPANEL_H
#define VGUI_CBITMAPIMAGEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "vgui/Dar.h"
#include "vgui_controls/Label.h"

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

	class CBitmapImagePanel : public Panel
	{
	private:
		Label::Alignment m_contentAlignment;
		bool m_preserveAspectRatio;
		bool m_hardwareFiltered;
		IImage * m_pImage;
		Color m_bgColor;
		char * m_pszImageName;
		char * m_pszColorName;
	public:
		CBitmapImagePanel( Panel * arg1, const char * arg2, const char * arg3 );
		virtual void PaintBackground(  );
		virtual void setTexture( const char * arg1, bool arg2 );
		void setImageColor( Color color ) { m_bgColor = color; }
		virtual void SetContentAlignment( Label::Alignment arg1 );
	protected:
		virtual void GetSettings( KeyValues * arg1 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void PaintBorder(  );
	private:
		virtual void ComputeImagePosition( int & arg1, int & arg2, int & arg3, int & arg4 );
	};
}

#endif // VGUI_CBITMAPIMAGEPANEL_H
