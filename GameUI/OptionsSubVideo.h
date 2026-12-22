#ifndef GAMEUI_OPTIONSSUBVIDEO_H
#define GAMEUI_OPTIONSSUBVIDEO_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
class CCvarSlider;
class CCvarToggleCheckButton;
namespace vgui2 { class ComboBox; class CheckButton; }

class COptionsSubVideo : public vgui2::PropertyPage
{
public:
	class COptionsSubVideo_RegisterMap { public: COptionsSubVideo_RegisterMap(); };
private:
	struct CVidSettings
	{
		int w;
		int h;
		int bpp;
		int windowed;
		char renderer[128];
	};
	class PanelMessageFunc_OnDataChanged { public: static void InitVar(); PanelMessageFunc_OnDataChanged(); };
	class PanelMessageFunc_OnButtonChecked { public: static void InitVar(); PanelMessageFunc_OnButtonChecked(); };
	class PanelMessageFunc_OnTextChanged { public: static void InitVar(); PanelMessageFunc_OnTextChanged(); };

public:
	COptionsSubVideo_RegisterMap m_RegisterClass;
private:
	CVidSettings m_OrigSettings;
	CVidSettings m_CurrentSettings;
	PanelMessageFunc_OnDataChanged m_OnDataChanged_register;
	PanelMessageFunc_OnButtonChecked m_OnButtonChecked_register;
	PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
	vgui2::ComboBox *m_pMode;
	vgui2::ComboBox *m_pRenderer;
	vgui2::CheckButton *m_pWindowed;
	vgui2::ComboBox *m_pAspectRatio;
	CCvarToggleCheckButton *m_pVsync;
	CCvarToggleCheckButton *m_pWidescreenFOV;
	CCvarToggleCheckButton *m_pTextureFiltering;
	CCvarToggleCheckButton *m_pUseShaders;
	CCvarSlider *m_pBrightnessSlider;
	CCvarSlider *m_pGammaSlider;
	char m_pszRenderNames[3][32];
	char m_pszAspectName[2][32];
	int m_iStartRenderer;
	int m_iStartResolution;
	bool m_bStartWidescreen;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name );
	static void ChainToMap()
	{
		vgui2::PanelMessageMap *map;
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			map = vgui2::FindOrAddPanelMessageMap( "COptionsSubVideo" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::PropertyPage" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "COptionsSubVideo" );
		return s_pMap;
	}
	static const char *GetPanelClassName();
	static const char *GetPanelBaseClassName();
	COptionsSubVideo( vgui2::Panel *parent );
	virtual ~COptionsSubVideo();
	virtual void OnResetData();
	virtual void OnApplyChanges();
private:
	void GetVidSettings();
	void RevertVidSettings();
	void ApplyVidSettings( bool bForceRefresh );
	void SetCurrentRendererComboItem();
	void SetCurrentResolutionComboItem();
	virtual void OnDataChanged();
	virtual void OnButtonChecked( KeyValues *data );
	virtual void OnTextChanged( vgui2::Panel *pPanel, const char *pszText );
	void SetRendererComboItem();
	void PrepareResolutionList( bool bDisallowBadResolutions );
};

inline COptionsSubVideo::COptionsSubVideo_RegisterMap::COptionsSubVideo_RegisterMap() { COptionsSubVideo::ChainToMap(); }

inline void COptionsSubVideo::PanelMessageFunc_OnDataChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubVideo::AddToMap( "ControlModified", (vgui2::MessageFunc_t)&COptionsSubVideo::OnDataChanged,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubVideo::PanelMessageFunc_OnDataChanged::PanelMessageFunc_OnDataChanged() { InitVar(); }

inline void COptionsSubVideo::PanelMessageFunc_OnButtonChecked::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubVideo::AddToMap( "CheckButtonChecked", (vgui2::MessageFunc_t)&COptionsSubVideo::OnButtonChecked,
			1, vgui2::DATATYPE_KEYVALUES, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubVideo::PanelMessageFunc_OnButtonChecked::PanelMessageFunc_OnButtonChecked() { InitVar(); }

inline void COptionsSubVideo::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubVideo::AddToMap( "TextChanged", (vgui2::MessageFunc_t)&COptionsSubVideo::OnTextChanged,
			2, vgui2::DATATYPE_PTR, "panel", vgui2::DATATYPE_CONSTCHARPTR, "text" );
	}
}
inline COptionsSubVideo::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }

inline void COptionsSubVideo::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubVideo" );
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
inline const char *COptionsSubVideo::GetPanelClassName() { return "COptionsSubVideo"; }
inline const char *COptionsSubVideo::GetPanelBaseClassName() { return "vgui::PropertyPage"; }

#endif // GAMEUI_OPTIONSSUBVIDEO_H
