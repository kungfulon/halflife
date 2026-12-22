#ifndef GAMEUI_OPTIONSSUBMOUSE_H
#define GAMEUI_OPTIONSSUBMOUSE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
class CCvarSlider;
class CCvarNegateCheckButton;
class CCvarToggleCheckButton;
namespace vgui2 { class TextEntry; }

class COptionsSubMouse : public vgui2::PropertyPage
{
public:
	class COptionsSubMouse_RegisterMap { public: COptionsSubMouse_RegisterMap(); };
private:
	class PanelMessageFunc_OnControlModified
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnControlModified();
	};
	class PanelMessageFunc_OnTextChanged
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnTextChanged();
	};
public:
	COptionsSubMouse_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnControlModified m_OnControlModified_register;
	PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
	CCvarNegateCheckButton *m_pReverseMouseCheckBox;
	CCvarToggleCheckButton *m_pLowLatencyCheckBox;
	CCvarToggleCheckButton *m_pMouseFilterCheckBox;
	CCvarToggleCheckButton *m_pMouseRawInputCheckBox;
	CCvarSlider *m_pMouseSensitivitySlider;
	vgui2::TextEntry *m_pMouseSensitivityLabel;
	CCvarToggleCheckButton *m_pAutoAimCheckBox;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubMouse" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::PropertyPage" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "COptionsSubMouse" );
		return s_pMap;
	}
	static const char *GetPanelClassName();
	static const char *GetPanelBaseClassName();
	COptionsSubMouse( vgui2::Panel *parent );
	virtual ~COptionsSubMouse();
	virtual void OnResetData();
	virtual void OnApplyChanges();
protected:
	virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
private:
	virtual void OnControlModified( vgui2::Panel *panel );
	virtual void OnTextChanged( vgui2::Panel *panel );
	void UpdateSensitivityLabel();
};

inline COptionsSubMouse::COptionsSubMouse_RegisterMap::COptionsSubMouse_RegisterMap() { COptionsSubMouse::ChainToMap(); }

inline void COptionsSubMouse::PanelMessageFunc_OnControlModified::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubMouse::AddToMap( "ControlModified", (vgui2::MessageFunc_t)&COptionsSubMouse::OnControlModified,
			1, vgui2::DATATYPE_PTR, "panel", vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubMouse::PanelMessageFunc_OnControlModified::PanelMessageFunc_OnControlModified() { InitVar(); }

inline void COptionsSubMouse::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubMouse::AddToMap( "TextChanged", (vgui2::MessageFunc_t)&COptionsSubMouse::OnTextChanged,
			1, vgui2::DATATYPE_PTR, "panel", vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubMouse::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }

inline void COptionsSubMouse::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubMouse" );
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
inline const char *COptionsSubMouse::GetPanelClassName() { return "COptionsSubMouse"; }
inline const char *COptionsSubMouse::GetPanelBaseClassName() { return "vgui::PropertyPage"; }

#endif // GAMEUI_OPTIONSSUBMOUSE_H
