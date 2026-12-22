#ifndef GAMEUI_PLAYERLISTDIALOG_H
#define GAMEUI_PLAYERLISTDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
namespace vgui2 { class ListPanel; class Button; }

class CPlayerListDialog : public vgui2::Frame
{
public:
	class CPlayerListDialog_RegisterMap
	{
	public:
		CPlayerListDialog_RegisterMap(  );
	};
private:
	class PanelMessageFunc_OnItemSelected
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnItemSelected(  );
	};
public:
	CPlayerListDialog_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnItemSelected m_OnItemSelected_register;
	vgui2::ListPanel * m_pPlayerList;
	vgui2::Button * m_pMuteButton;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap(  )
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CPlayerListDialog" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::Frame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CPlayerListDialog" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CPlayerListDialog( vgui2::Panel * arg1 );
	virtual ~CPlayerListDialog(  );
	virtual void Activate(  );
private:
	virtual void OnItemSelected(  );
	virtual void OnCommand( const char * arg1 );
	void ToggleMuteStateOfSelectedUser(  );
	void RefreshPlayerProperties(  );
};

inline void CPlayerListDialog::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CPlayerListDialog" );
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
inline CPlayerListDialog::CPlayerListDialog_RegisterMap::CPlayerListDialog_RegisterMap() { ChainToMap(); }
inline void CPlayerListDialog::PanelMessageFunc_OnItemSelected::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		AddToMap( "ItemSelected", (vgui2::MessageFunc_t)&CPlayerListDialog::OnItemSelected, 0,
			vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline CPlayerListDialog::PanelMessageFunc_OnItemSelected::PanelMessageFunc_OnItemSelected() { InitVar(); }
inline const char *CPlayerListDialog::GetPanelClassName() { return "CPlayerListDialog"; }
inline const char *CPlayerListDialog::GetPanelBaseClassName() { return "vgui::Frame"; }

#endif // GAMEUI_PLAYERLISTDIALOG_H
