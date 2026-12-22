#ifndef GAMEUI_CVARSLIDER_H
#define GAMEUI_CVARSLIDER_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Slider.h"

class CCvarSlider : public vgui2::Slider
{
public:
	class CCvarSlider_RegisterMap
	{
	public:
		CCvarSlider_RegisterMap() { CCvarSlider::ChainToMap(); }
	};
private:
	class PanelMessageFunc_OnSliderMoved
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnSliderMoved() { InitVar(); }
	};
public:
	CCvarSlider_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
	bool m_bAllowOutOfRange;
	bool m_bModifiedOnce;
	float m_fStartValue;
	int m_iStartValue;
	int m_iLastSliderValue;
	float m_fCurrentValue;
	char m_szCvarName[64];
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarSlider" );
		vgui2::MessageMapItem_t entry;
		entry.name = scriptname;
		entry.func = function;
		entry.numParams = paramCount;
		entry.firstParamType = (vgui2::DataType_t)p1type;
		entry.firstParamName = p1name;
		entry.secondParamType = (vgui2::DataType_t)p2type;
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
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarSlider" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
			{
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::Slider" );
			}
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CCvarSlider" );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "CCvarSlider"; }
	static const char *GetPanelBaseClassName() { return "vgui::Slider"; }
	CCvarSlider( vgui2::Panel *parent, const char *panelName, const char *caption, float minValue, float maxValue, const char *cvarname, bool bAllowOutOfRange );
	virtual ~CCvarSlider();
	virtual void Paint();
	void Reset();
	void ApplyChanges();
	float GetSliderValue();
	void SetSliderValue( float fValue );
	bool HasBeenModified();
private:
	virtual void OnSliderMoved();
};

inline void CCvarSlider::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CCvarSlider::AddToMap( "SliderMoved", (vgui2::MessageFunc_t)&CCvarSlider::OnSliderMoved,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}

#endif // GAMEUI_CVARSLIDER_H
