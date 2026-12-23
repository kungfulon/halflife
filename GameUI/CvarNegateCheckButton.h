#ifndef GAMEUI_CVARNEGATECHECKBUTTON_H
#define GAMEUI_CVARNEGATECHECKBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/CheckButton.h"
#include "../common/compiler.h"

class CCvarNegateCheckButton : public vgui2::CheckButton
{
public:
	class CCvarNegateCheckButton_RegisterMap
	{
	public:
		CCvarNegateCheckButton_RegisterMap() { CCvarNegateCheckButton::ChainToMap(); }
	};
private:
	class PanelMessageFunc_OnButtonChecked
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnButtonChecked() { InitVar(); }
	};
public:
	CCvarNegateCheckButton_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnButtonChecked m_OnButtonChecked_register;
	char *m_pszCvarName;
	bool m_bStartState;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarNegateCheckButton" );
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
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarNegateCheckButton" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
			{
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::CheckButton" );
			}
		}
	}
	virtual inline vgui2::PanelMessageMap *GetMessageMap();
	static HLSDK_NO_REORDER const char *GetPanelClassName() { return "CCvarNegateCheckButton"; }
	static const char *GetPanelBaseClassName() { return "vgui::CheckButton"; }
	CCvarNegateCheckButton( vgui2::Panel *parent, const char *panelName, const char *text, const char *cvarname );
	virtual ~CCvarNegateCheckButton();
	virtual void SetSelected( bool state );
	virtual void Paint();
	void Reset();
	void ApplyChanges();
	bool HasBeenModified();
private:
	virtual void OnButtonChecked();
};

#ifndef GAMEUI_CVARNEGATECHECKBUTTON_DEFER_MESSAGE_MAP
#include "CvarNegateCheckButtonMessageMapInline.h"
#endif

#endif // GAMEUI_CVARNEGATECHECKBUTTON_H
