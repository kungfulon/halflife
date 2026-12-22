#ifndef GAMEUI_DEMOPLAYERFILEDIALOG_H
#define GAMEUI_DEMOPLAYERFILEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
namespace vgui2 { class ListPanel; }

class CDemoPlayerFileDialog : public vgui2::Frame
{
public:
	class CDemoPlayerFileDialog_RegisterMap
	{
	public:
		CDemoPlayerFileDialog_RegisterMap(  );
	};
protected:
	class PanelMessageFunc_OnItemDoubleClicked
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnItemDoubleClicked(  );
	};
public:
	CDemoPlayerFileDialog_RegisterMap m_RegisterClass;
protected:
	PanelMessageFunc_OnItemDoubleClicked m_OnItemDoubleClicked_register;
private:
	vgui2::ListPanel * m_pDemoList;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoPlayerFileDialog" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::Frame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CDemoPlayerFileDialog" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CDemoPlayerFileDialog( vgui2::Panel * arg1, const char * arg2 );
	virtual ~CDemoPlayerFileDialog(  );
protected:
	virtual void OnClose(  );
	virtual void OnCommand( const char * arg1 );
	virtual void OnItemDoubleClicked(  );
private:
	void LoadDemoList(  );
};

inline void CDemoPlayerFileDialog::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoPlayerFileDialog" );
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
inline CDemoPlayerFileDialog::CDemoPlayerFileDialog_RegisterMap::CDemoPlayerFileDialog_RegisterMap() { ChainToMap(); }
inline void CDemoPlayerFileDialog::PanelMessageFunc_OnItemDoubleClicked::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		AddToMap( "ItemDoubleClicked", (vgui2::MessageFunc_t)&CDemoPlayerFileDialog::OnItemDoubleClicked, 0,
			vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline CDemoPlayerFileDialog::PanelMessageFunc_OnItemDoubleClicked::PanelMessageFunc_OnItemDoubleClicked() { InitVar(); }
inline const char *CDemoPlayerFileDialog::GetPanelClassName() { return "CDemoPlayerFileDialog"; }
inline const char *CDemoPlayerFileDialog::GetPanelBaseClassName() { return "vgui::Frame"; }

#endif // GAMEUI_DEMOPLAYERFILEDIALOG_H
