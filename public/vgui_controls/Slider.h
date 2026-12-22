#ifndef VGUI_SLIDER_H
#define VGUI_SLIDER_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"

namespace vgui2
{
	class TextImage;
	class Slider : public Panel
	{
	public:
		class Slider_RegisterMap
		{
		public:
			Slider_RegisterMap() { Slider::ChainToMap(); }
		};
		Slider_RegisterMap m_RegisterClass;
	private:
		bool _dragging;
		int _nobPos[2];
		int _nobDragStartPos[2];
		int _dragStartPos[2];
		int _range[2];
		int _value;
		int _buttonOffset;
		IBorder *_sliderBorder;
		IBorder *_insetBorder;
		float _nobSize;
		TextImage *_leftCaption;
		TextImage *_rightCaption;
		int m_nNumTicks;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "Slider" );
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
			if ( !chained )
			{
				chained = true;
				PanelMessageMap *map = FindOrAddPanelMessageMap( "Slider" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( "Panel" );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "Slider" );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "Slider"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		Slider( Panel *parent, const char *panelName );
		virtual void SetValue( int value, bool bTriggerChangeMessage );
		virtual int GetValue();
		virtual void SetRange( int min, int max );
		virtual void GetRange( int &min, int &max );
		virtual void GetNobPos( int &min, int &max );
		virtual void SetButtonOffset( int offset );
		virtual void OnCursorMoved( int x, int y );
		virtual void OnMousePressed( MouseCode code );
		virtual void OnMouseDoublePressed( MouseCode code );
		virtual void OnMouseReleased( MouseCode code );
		virtual void SetTickCaptions( const wchar_t *left, const wchar_t *right );
		virtual void SetTickCaptions( const char *left, const char *right );
		virtual void SetNumTicks( int numTicks );
		virtual void SetThumbWidth( int width );
	protected:
		virtual void OnSizeChanged( int wide, int tall );
		virtual void Paint();
		virtual void PaintBackground();
		virtual void PerformLayout();
		virtual void ApplySchemeSettings( IScheme *pScheme );
		virtual void GetSettings( KeyValues *outResourceData );
		virtual void ApplySettings( KeyValues *inResourceData );
		virtual const char *GetDescription();
		virtual void OnKeyCodeTyped( KeyCode code );
	private:
		virtual void RecomputeNobPosFromValue();
		virtual void RecomputeValueFromNobPos();
		virtual void SendSliderMovedMessage();
		virtual void GetTrackRect( int &x, int &y, int &w, int &h );
		void DrawNob();
		void DrawTicks();
		void DrawTickLabels();
	};
}

#endif // VGUI_SLIDER_H
