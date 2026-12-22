#ifndef GAMEUI_OPTIONSSUBADVANCED_H
#define GAMEUI_OPTIONSSUBADVANCED_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
class CCvarToggleCheckButton;
class CContentControlDialog;
namespace vgui2 { class CheckButton; }

class COptionsSubAdvanced : public vgui2::PropertyPage
{
public:
	class COptionsSubAdvanced_RegisterMap { public: COptionsSubAdvanced_RegisterMap(); };
private:
	class PanelMessageFunc_OnButtonChecked { public: static void InitVar(); PanelMessageFunc_OnButtonChecked(); };
	class PanelMessageFunc_OnDataChanged { public: static void InitVar(); PanelMessageFunc_OnDataChanged(); };
	class PanelMessageFunc_OnContentControlClose { public: static void InitVar(); PanelMessageFunc_OnContentControlClose(); };

public:
	COptionsSubAdvanced_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnButtonChecked m_OnButtonChecked_register;
	PanelMessageFunc_OnDataChanged m_OnDataChanged_register;
	PanelMessageFunc_OnContentControlClose m_OnContentControlClose_register;
	CContentControlDialog *m_pContentControlDialog;
	vgui2::CheckButton *m_pContentCheckButton;
	vgui2::CheckButton *m_pOriginalModels;
	vgui2::CheckButton *m_pAddonsFolder;
	CCvarToggleCheckButton *m_pDetailTextures;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubAdvanced" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::PropertyPage" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "COptionsSubAdvanced" );
		return s_pMap;
	}
	static const char *GetPanelClassName();
	static const char *GetPanelBaseClassName();
	COptionsSubAdvanced( vgui2::Panel *parent );
	virtual ~COptionsSubAdvanced();
	virtual void OnResetData();
	virtual void OnApplyChanges();
public:
	virtual void OnCommand( const char *command );
	virtual void OnButtonChecked( KeyValues *data );
	void OnOpenContentControlDialog();
private:
	virtual void OnDataChanged();
	virtual void OnContentControlClose();
};

inline COptionsSubAdvanced::COptionsSubAdvanced_RegisterMap::COptionsSubAdvanced_RegisterMap() { COptionsSubAdvanced::ChainToMap(); }

inline void COptionsSubAdvanced::PanelMessageFunc_OnButtonChecked::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubAdvanced::AddToMap( "CheckButtonChecked", (vgui2::MessageFunc_t)&COptionsSubAdvanced::OnButtonChecked,
			1, vgui2::DATATYPE_KEYVALUES, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubAdvanced::PanelMessageFunc_OnButtonChecked::PanelMessageFunc_OnButtonChecked() { InitVar(); }

inline void COptionsSubAdvanced::PanelMessageFunc_OnDataChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubAdvanced::AddToMap( "ControlModified", (vgui2::MessageFunc_t)&COptionsSubAdvanced::OnDataChanged,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubAdvanced::PanelMessageFunc_OnDataChanged::PanelMessageFunc_OnDataChanged() { InitVar(); }

inline void COptionsSubAdvanced::PanelMessageFunc_OnContentControlClose::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		COptionsSubAdvanced::AddToMap( "ContentControlClose", (vgui2::MessageFunc_t)&COptionsSubAdvanced::OnContentControlClose,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubAdvanced::PanelMessageFunc_OnContentControlClose::PanelMessageFunc_OnContentControlClose() { InitVar(); }

inline void COptionsSubAdvanced::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "COptionsSubAdvanced" );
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
inline const char *COptionsSubAdvanced::GetPanelClassName() { return "COptionsSubAdvanced"; }
inline const char *COptionsSubAdvanced::GetPanelBaseClassName() { return "vgui::PropertyPage"; }

#endif // GAMEUI_OPTIONSSUBADVANCED_H
