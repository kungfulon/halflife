#ifndef GAMEUI_OPTIONSSUBAUDIO_H
#define GAMEUI_OPTIONSSUBAUDIO_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
class CCvarSlider;
class CLabeledCommandComboBox;

class COptionsSubAudio : public vgui2::PropertyPage
{
public:
	class COptionsSubAudio_RegisterMap { public: COptionsSubAudio_RegisterMap(); };
private:
	class PanelMessageFunc_OnControlModified
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnControlModified();
	};
public:
	COptionsSubAudio_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnControlModified m_OnControlModified_register;
	CCvarSlider *m_pSFXSlider;
	CCvarSlider *m_pHEVSlider;
	CCvarSlider *m_pMP3Slider;
	CLabeledCommandComboBox *m_pSoundQualityCombo;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubAudio" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::PropertyPage" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "COptionsSubAudio" );
		return s_pMap;
	}
	static const char *GetPanelClassName();
	static const char *GetPanelBaseClassName();
	COptionsSubAudio( vgui2::Panel *parent );
	virtual ~COptionsSubAudio();
	virtual void OnResetData();
	virtual void OnApplyChanges();
private:
	virtual void OnControlModified();
};

inline COptionsSubAudio::COptionsSubAudio_RegisterMap::COptionsSubAudio_RegisterMap() { COptionsSubAudio::ChainToMap(); }

inline void COptionsSubAudio::PanelMessageFunc_OnControlModified::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubAudio::AddToMap( "ControlModified", (vgui2::MessageFunc_t)&COptionsSubAudio::OnControlModified,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubAudio::PanelMessageFunc_OnControlModified::PanelMessageFunc_OnControlModified() { InitVar(); }

inline void COptionsSubAudio::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubAudio" );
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
inline const char *COptionsSubAudio::GetPanelClassName() { return "COptionsSubAudio"; }
inline const char *COptionsSubAudio::GetPanelBaseClassName() { return "vgui::PropertyPage"; }

#endif // GAMEUI_OPTIONSSUBAUDIO_H
