#ifndef GAMEUI_CVARTOGGLECHECKBUTTON_H
#define GAMEUI_CVARTOGGLECHECKBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/CheckButton.h"

class CCvarToggleCheckButton : public vgui2::CheckButton
{
public:
	class CCvarToggleCheckButton_RegisterMap
	{
	public:
		CCvarToggleCheckButton_RegisterMap() { CCvarToggleCheckButton::ChainToMap(); }
	};
private:
	class PanelMessageFunc_OnButtonChecked
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnButtonChecked() { InitVar(); }
	};
public:
	CCvarToggleCheckButton_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnButtonChecked m_OnButtonChecked_register;
	char *m_pszCvarName;
	bool m_bStartValue;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarToggleCheckButton" );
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
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarToggleCheckButton" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
			{
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::CheckButton" );
			}
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CCvarToggleCheckButton" );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "CCvarToggleCheckButton"; }
	static const char *GetPanelBaseClassName() { return "vgui::CheckButton"; }
	CCvarToggleCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *cvarname );
	virtual ~CCvarToggleCheckButton();
	virtual void SetSelected( bool state );
	virtual void Paint();
	void Reset();
	void ApplyChanges();
	bool HasBeenModified();
private:
	virtual void OnButtonChecked();
};

inline void CCvarToggleCheckButton::PanelMessageFunc_OnButtonChecked::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CCvarToggleCheckButton::AddToMap( "CheckButtonChecked", (vgui2::MessageFunc_t)&CCvarToggleCheckButton::OnButtonChecked,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}

#endif // GAMEUI_CVARTOGGLECHECKBUTTON_H
