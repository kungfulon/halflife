#ifndef VGUI_SCROLLBARSLIDER_H
#define VGUI_SCROLLBARSLIDER_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"

namespace vgui2
{
	class ScrollBarSlider : public Panel
	{
	public:
		class ScrollBarSlider_RegisterMap
		{
		public:
			ScrollBarSlider_RegisterMap() { ScrollBarSlider::ChainToMap(); }
		};
		ScrollBarSlider_RegisterMap m_RegisterClass;
	private:
		bool _vertical;
		bool _dragging;
		int _nobPos[2];
		int _nobDragStartPos[2];
		int _dragStartPos[2];
		int _range[2];
		int _value;
		int _rangeWindow;
		int _buttonOffset;
		IBorder *_ScrollBarSliderBorder;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "ScrollBarSlider" );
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
				map = FindOrAddPanelMessageMap( "ScrollBarSlider" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "ScrollBarSlider" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "ScrollBarSlider"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		ScrollBarSlider( Panel *parent, const char *panelName, bool vertical );
		virtual void SetValue( int value );
		virtual int GetValue();
		virtual bool IsVertical();
		virtual void SetRange( int min, int max );
		virtual void GetRange( int &min, int &max );
		virtual void SetRangeWindow( int rangeWindow );
		virtual int GetRangeWindow();
		virtual void SetSize( int wide, int tall );
		virtual void GetNobPos( int &min, int &max );
		virtual bool HasFullRange();
		virtual void SetButtonOffset( int buttonOffset );
		virtual void OnCursorMoved( int x, int y );
		virtual void OnMousePressed( MouseCode code );
		virtual void OnMouseDoublePressed( MouseCode code );
		virtual void OnMouseReleased( MouseCode code );
	protected:
		virtual void Paint();
		virtual void PaintBackground();
		virtual void PerformLayout();
		virtual void ApplySchemeSettings( IScheme *pScheme );
	private:
		virtual void RecomputeNobPosFromValue();
		virtual void RecomputeValueFromNobPos();
		virtual void SendScrollBarSliderMovedMessage();
	};
}

#endif // VGUI_SCROLLBARSLIDER_H
