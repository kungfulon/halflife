#ifndef GAMEUI_OPTIONSSUBVOICE_H
#define GAMEUI_OPTIONSSUBVOICE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
class CCvarSlider;
class CCvarToggleCheckButton;
#include "ivoicetweak.h"
namespace vgui2 { class CheckButton; class ImagePanel; class Button; class Label; class Slider; }

class COptionsSubVoice : public vgui2::PropertyPage
{
public:
	class COptionsSubVoice_RegisterMap { public: COptionsSubVoice_RegisterMap(); };
private:
	class PanelMessageFunc_OnPageHide { public: static void InitVar(); PanelMessageFunc_OnPageHide(); };
	class PanelMessageFunc_OnSliderMoved { public: static void InitVar(); PanelMessageFunc_OnSliderMoved(); };
	class PanelMessageFunc_OnCheckButtonChecked { public: static void InitVar(); PanelMessageFunc_OnCheckButtonChecked(); };
	class PanelMessageFunc_OnControlModified { public: static void InitVar(); PanelMessageFunc_OnControlModified(); };

public:
	COptionsSubVoice_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnPageHide m_OnPageHide_register;
	PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
	PanelMessageFunc_OnCheckButtonChecked m_OnCheckButtonChecked_register;
	PanelMessageFunc_OnControlModified m_OnControlModified_register;
	IVoiceTweak *m_pVoiceTweak;
	vgui2::CheckButton *m_pMicBoost;
	vgui2::ImagePanel *m_pMicMeter;
	vgui2::ImagePanel *m_pMicMeter2;
	vgui2::Button *m_pTestMicrophoneButton;
	vgui2::Label *m_pMicrophoneSliderLabel;
	vgui2::Slider *m_pMicrophoneVolume;
	vgui2::Label *m_pReceiveSliderLabel;
	CCvarSlider *m_pReceiveVolume;
	CCvarToggleCheckButton *m_pVoiceEnableCheckButton;
	int m_nMicVolumeValue;
	bool m_bMicBoostSelected;
	float m_fReceiveVolume;
	int m_nReceiveSliderValue;
	bool m_bVoiceOn;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubVoice" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::PropertyPage" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "COptionsSubVoice" );
		return s_pMap;
	}
	static const char *GetPanelClassName();
	static const char *GetPanelBaseClassName();
	COptionsSubVoice( vgui2::Panel *parent );
	virtual ~COptionsSubVoice();
	virtual void OnResetData();
	virtual void OnApplyChanges();
protected:
	virtual void OnThink();
private:
	virtual void OnCommand( const char *command );
	virtual void OnPageHide();
	virtual void OnSliderMoved( int position );
	virtual void OnCheckButtonChecked( int state );
	virtual void OnControlModified();
	void StartTestMicrophone();
	void EndTestMicrophone();
	void UseCurrentVoiceParameters();
	void ResetVoiceParameters();
};

inline COptionsSubVoice::COptionsSubVoice_RegisterMap::COptionsSubVoice_RegisterMap() { COptionsSubVoice::ChainToMap(); }

inline void COptionsSubVoice::PanelMessageFunc_OnPageHide::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubVoice::AddToMap( "PageHide", (vgui2::MessageFunc_t)&COptionsSubVoice::OnPageHide,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubVoice::PanelMessageFunc_OnPageHide::PanelMessageFunc_OnPageHide() { InitVar(); }

inline void COptionsSubVoice::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubVoice::AddToMap( "SliderMoved", (vgui2::MessageFunc_t)&COptionsSubVoice::OnSliderMoved,
			1, vgui2::DATATYPE_INT, "position", vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubVoice::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }

inline void COptionsSubVoice::PanelMessageFunc_OnCheckButtonChecked::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubVoice::AddToMap( "CheckButtonChecked", (vgui2::MessageFunc_t)&COptionsSubVoice::OnCheckButtonChecked,
			1, vgui2::DATATYPE_INT, "state", vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubVoice::PanelMessageFunc_OnCheckButtonChecked::PanelMessageFunc_OnCheckButtonChecked() { InitVar(); }

inline void COptionsSubVoice::PanelMessageFunc_OnControlModified::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubVoice::AddToMap( "ControlModified", (vgui2::MessageFunc_t)&COptionsSubVoice::OnControlModified,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubVoice::PanelMessageFunc_OnControlModified::PanelMessageFunc_OnControlModified() { InitVar(); }

inline void COptionsSubVoice::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubVoice" );
	vgui2::MessageMapItem_t entry;
	entry.name = scriptname;
	entry.func = function;
	entry.numParams = paramCount;
	entry.firstParamType = (vgui2::DataType_t)p1type;
	entry.firstParamName = p1name;
	entry.secondParamType = (vgui2::DataType_t)p2type;
	entry.secondParamName = p2name;
	entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
	map->entries.AddToTail( entry );
}
inline const char *COptionsSubVoice::GetPanelClassName() { return "COptionsSubVoice"; }
inline const char *COptionsSubVoice::GetPanelBaseClassName() { return "vgui::PropertyPage"; }

#endif // GAMEUI_OPTIONSSUBVOICE_H
