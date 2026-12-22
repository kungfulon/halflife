#ifndef GAMEUI_OPTIONSSUBMULTIPLAYER_H
#define GAMEUI_OPTIONSSUBMULTIPLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
#include "vgui_controls/PHandle.h"

class CBitmapImagePanel;
class CLabeledCommandComboBox;
class CCvarTextEntry;
class CCvarSlider;
class CCvarToggleCheckButton;
class CMultiplayerAdvancedDialog;
class CrosshairImagePanel;
namespace vgui2 { class ComboBox; }

class COptionsSubMultiplayer : public vgui2::PropertyPage
{
public:
	class COptionsSubMultiplayer_RegisterMap
	{
	public:
		COptionsSubMultiplayer_RegisterMap(  );
	};
private:
	class PanelMessageFunc_OnTextChanged
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnTextChanged(  );
	};
	class PanelMessageFunc_OnSliderMoved
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnSliderMoved(  );
	};
	class PanelMessageFunc_OnApplyButtonEnable
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnApplyButtonEnable(  );
	};
public:
	COptionsSubMultiplayer_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
	PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
	PanelMessageFunc_OnApplyButtonEnable m_OnApplyButtonEnable_register;
	CBitmapImagePanel * m_pModelImage;
	CLabeledCommandComboBox * m_pModelList;
	CBitmapImagePanel * m_pLogoImage;
	CLabeledCommandComboBox * m_pLogoList;
	char m_LogoName[32];
	CLabeledCommandComboBox * m_pCrosshairSize;
	CCvarToggleCheckButton * m_pCrosshairTranslucencyCheckbox;
	vgui2::ComboBox * m_pCrosshairColorComboBox;
	int m_displayedCrosshairColorRed;
	int m_displayedCrosshairColorGreen;
	int m_displayedCrosshairColorBlue;
	CLabeledCommandComboBox * m_pColorList;
	CCvarTextEntry * m_pNameTextEntry;
	CCvarSlider * m_pPrimaryColorSlider;
	CCvarSlider * m_pSecondaryColorSlider;
	CCvarToggleCheckButton * m_pHighQualityModelCheckBox;
	CrosshairImagePanel * m_pCrosshairImage;
	int m_nTopColor;
	int m_nBottomColor;
	int m_nLogoR;
	int m_nLogoG;
	int m_nLogoB;
	vgui2::DHANDLE<CMultiplayerAdvancedDialog> m_hMultiplayerAdvancedDialog;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		vgui2::PanelMessageMap *map;
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			map = vgui2::FindOrAddPanelMessageMap( "COptionsSubMultiplayer" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::PropertyPage" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "COptionsSubMultiplayer" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	COptionsSubMultiplayer( vgui2::Panel * arg1 );
	virtual ~COptionsSubMultiplayer(  );
protected:
	virtual void OnCommand( const char * arg1 );
	virtual void OnResetData(  );
	virtual void OnApplyChanges(  );
	void RedrawCrosshairImage(  );
private:
	void InitModelList( CLabeledCommandComboBox * arg1 );
	void InitLogoList( CLabeledCommandComboBox * arg1 );
	void RemapModel(  );
	void RemapLogo(  );
	virtual void OnTextChanged( vgui2::Panel * arg1 );
	virtual void OnSliderMoved( KeyValues * arg1 );
	virtual void OnApplyButtonEnable(  );
	void RemapPalette( char * arg1, int arg2, int arg3 );
	void RemapLogoPalette( char * arg1, int arg2, int arg3, int arg4 );
	void ColorForName( const char * arg1, int & arg2, int & arg3, int & arg4 );
	void InitCrosshairSizeList( CLabeledCommandComboBox * arg1 );
	void InitCrosshairColorEntries(  );
	void ApplyCrosshairColorChanges(  );
	void DrawCrosshairForBlockAt( int arg1, int arg2, int arg3, int arg4 );
};

inline void COptionsSubMultiplayer::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
    int p1type, const char *p1name, int p2type, const char *p2name )
{
    vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubMultiplayer" );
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
inline COptionsSubMultiplayer::COptionsSubMultiplayer_RegisterMap::COptionsSubMultiplayer_RegisterMap() { COptionsSubMultiplayer::ChainToMap(); }
inline const char *COptionsSubMultiplayer::GetPanelClassName() { return "COptionsSubMultiplayer"; }
inline const char *COptionsSubMultiplayer::GetPanelBaseClassName() { return "vgui::PropertyPage"; }
inline void COptionsSubMultiplayer::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubMultiplayer::AddToMap( "TextChanged", (vgui2::MessageFunc_t)&COptionsSubMultiplayer::OnTextChanged,
			1, vgui2::DATATYPE_PTR, "panel", vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubMultiplayer::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }
inline void COptionsSubMultiplayer::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubMultiplayer::AddToMap( "SliderMoved", (vgui2::MessageFunc_t)&COptionsSubMultiplayer::OnSliderMoved,
			1, vgui2::DATATYPE_KEYVALUES, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubMultiplayer::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }
inline void COptionsSubMultiplayer::PanelMessageFunc_OnApplyButtonEnable::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubMultiplayer::AddToMap( "ControlModified", (vgui2::MessageFunc_t)&COptionsSubMultiplayer::OnApplyButtonEnable,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubMultiplayer::PanelMessageFunc_OnApplyButtonEnable::PanelMessageFunc_OnApplyButtonEnable() { InitVar(); }

#endif // GAMEUI_OPTIONSSUBMULTIPLAYER_H
