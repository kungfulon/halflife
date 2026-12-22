#ifndef GAMEUI_CVARTEXTENTRY_H
#define GAMEUI_CVARTEXTENTRY_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/TextEntry.h"

class CCvarTextEntry : public vgui2::TextEntry
{
public:
	class CCvarTextEntry_RegisterMap
	{
	public:
		CCvarTextEntry_RegisterMap(  ) { CCvarTextEntry::ChainToMap(); }
	};
	class PanelMessageFunc_OnTextChanged
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnTextChanged(  );
	};
	CCvarTextEntry_RegisterMap m_RegisterClass;
	PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
private:
	char * m_pszCvarName;
	char m_pszStartValue[64];
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap(  )
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarTextEntry" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::TextEntry" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CCvarTextEntry" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CCvarTextEntry( vgui2::Panel * arg1, const char * arg2, const char * arg3 );
	virtual ~CCvarTextEntry(  );
	virtual void OnTextChanged(  );
	void ApplyChanges( bool arg1 );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	void Reset(  );
	bool HasBeenModified(  );
};

inline CCvarTextEntry::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }

inline void CCvarTextEntry::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCvarTextEntry" );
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
inline void CCvarTextEntry::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CCvarTextEntry::AddToMap( "TextChanged", (vgui2::MessageFunc_t)&CCvarTextEntry::OnTextChanged,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline const char *CCvarTextEntry::GetPanelClassName() { return "CCvarTextEntry"; }
inline const char *CCvarTextEntry::GetPanelBaseClassName() { return "vgui::TextEntry"; }


#endif // GAMEUI_CVARTEXTENTRY_H
