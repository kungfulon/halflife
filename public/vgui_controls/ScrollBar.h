#ifndef VGUI_SCROLLBAR_H
#define VGUI_SCROLLBAR_H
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

	class ScrollBar : public Panel
	{
	public:
		class ScrollBar_RegisterMap
		{
		public:
			ScrollBar_RegisterMap(  ) { ScrollBar::ChainToMap(); }
		};
	protected:
		class PanelMessageFunc_OnSliderMoved
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnSliderMoved(  );
		};
	public:
		ScrollBar_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
	private:
		Button * _button[2];
		ScrollBarSlider * _slider;
		int _buttonPressedScrollValue;
		int _scrollDelay;
		bool _respond;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap(  )
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "ScrollBar" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		ScrollBar( Panel * arg1, const char * arg2, bool arg3 );
		virtual void SetValue( int arg1 );
		virtual int GetValue(  );
		virtual void SetRange( int arg1, int arg2 );
		virtual void GetRange( int & arg1, int & arg2 );
		virtual void SetRangeWindow( int arg1 );
		virtual int GetRangeWindow(  );
		virtual bool IsVertical(  );
		virtual bool HasFullRange(  );
		virtual void SetButton( Button * arg1, int arg2 );
		virtual Button * GetButton( int arg1 );
		virtual void SetSlider( ScrollBarSlider * arg1 );
		virtual ScrollBarSlider * GetSlider(  );
		virtual void SetButtonPressedScrollValue( int arg1 );
		virtual void Validate(  );
		virtual void OnMouseFocusTicked(  );
		virtual void SetPaintBorderEnabled( bool arg1 );
		virtual void SetPaintBackgroundEnabled( bool arg1 );
		virtual void SetPaintEnabled( bool arg1 );
	protected:
		virtual void PerformLayout(  );
		virtual void SendSliderMoveMessage( int arg1 );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual void OnSliderMoved( int arg1 );
		virtual void RespondToScrollArrow( int arg1 );
	};

inline void ScrollBar::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		ScrollBar::AddToMap( "ScrollBarSliderMoved", (MessageFunc_t)&ScrollBar::OnSliderMoved,
			1, DATATYPE_INT, "position", DATATYPE_VOID, NULL );
	}
}
inline ScrollBar::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }
inline void ScrollBar::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "ScrollBar" );
	MessageMapItem_t entry;
	entry.name = scriptname;
	entry.func = function;
	entry.numParams = paramCount;
	entry.firstParamType = (DataType_t)p1type;
	entry.firstParamName = p1name;
	entry.secondParamType = (DataType_t)p2type;
	entry.secondParamName = p2name;
	entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
	map->entries.AddToTail( entry );
}
inline const char *ScrollBar::GetPanelClassName() { return "ScrollBar"; }
inline const char *ScrollBar::GetPanelBaseClassName() { return "Panel"; }

}

#endif // VGUI_SCROLLBAR_H
