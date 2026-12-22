#ifndef GAMEUI_DEMOEVENTSDIALOG_H
#define GAMEUI_DEMOEVENTSDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
class IEngineWrapper;
class IDemoPlayer;
class DirectorCmd;
class CDemoEditDialog;
namespace vgui2 { class ListPanel; }

class CDemoEventsDialog : public vgui2::Frame
{
public:
	class CDemoEventsDialog_RegisterMap
	{
	public:
		CDemoEventsDialog_RegisterMap(  );
	};
protected:
	class PanelMessageFunc_OnUpdate
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnUpdate(  );
	};
	class PanelMessageFunc_OnUpdateLastCmd
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnUpdateLastCmd(  );
	};
public:
	CDemoEventsDialog_RegisterMap m_RegisterClass;
protected:
	PanelMessageFunc_OnUpdate m_OnUpdate_register;
	PanelMessageFunc_OnUpdateLastCmd m_OnUpdateLastCmd_register;
	vgui2::ListPanel * m_EventList;
	IEngineWrapper * m_Engine;
	IDemoPlayer * m_DemoPlayer;
	DirectorCmd * m_CurrentCmd;
	CDemoEditDialog * m_EditDialog;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoEventsDialog" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::Frame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CDemoEventsDialog" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CDemoEventsDialog( vgui2::Panel * arg1, const char * arg2, IEngineWrapper * arg3, IDemoPlayer * arg4 );
	virtual ~CDemoEventsDialog(  );
protected:
	virtual void OnCommand( const char * arg1 );
	virtual void OnUpdate(  );
	virtual void OnUpdateLastCmd(  );
	void GetCurrentCmd(  );
	void OnAdd(  );
	void OnGoto(  );
	void OnRemove(  );
	void OnModify(  );
};

inline void CDemoEventsDialog::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoEventsDialog" );
	vgui2::MessageMapItem_t item;
	item.name = scriptname;
	item.func = function;
	item.numParams = paramCount;
	item.firstParamType = (vgui2::DataType_t)p1type;
	item.firstParamName = p1name;
	item.secondParamType = (vgui2::DataType_t)p2type;
	item.secondParamName = p2name;
	item.nameSymbol = 0;
	item.firstParamSymbol = 0;
	item.secondParamSymbol = 0;
	map->entries.AddToTail( item );
}

inline CDemoEventsDialog::CDemoEventsDialog_RegisterMap::CDemoEventsDialog_RegisterMap()
{
	CDemoEventsDialog::ChainToMap();
}


inline const char *CDemoEventsDialog::GetPanelClassName()
{
	return "CDemoEventsDialog";
}

inline const char *CDemoEventsDialog::GetPanelBaseClassName()
{
	return "vgui::Frame";
}

inline void CDemoEventsDialog::PanelMessageFunc_OnUpdate::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CDemoEventsDialog::AddToMap( "UpdateCmdList", (vgui2::MessageFunc_t)&CDemoEventsDialog::OnUpdate, 0, 0, NULL, 0, NULL );
	}
}
inline CDemoEventsDialog::PanelMessageFunc_OnUpdate::PanelMessageFunc_OnUpdate() { InitVar(); }

inline void CDemoEventsDialog::PanelMessageFunc_OnUpdateLastCmd::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CDemoEventsDialog::AddToMap( "UpdateLastCmd", (vgui2::MessageFunc_t)&CDemoEventsDialog::OnUpdateLastCmd, 0, 0, NULL, 0, NULL );
	}
}
inline CDemoEventsDialog::PanelMessageFunc_OnUpdateLastCmd::PanelMessageFunc_OnUpdateLastCmd() { InitVar(); }

inline void CDemoEventsDialog::OnUpdateLastCmd() { OnUpdate(); }

#endif // GAMEUI_DEMOEVENTSDIALOG_H
