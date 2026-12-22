#ifndef GAMEUI_DEMOEDITDIALOG_H
#define GAMEUI_DEMOEDITDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "../HLTV/common/DirectorCmd.h"
class IEngineWrapper;
class IDemoPlayer;
class CLabeledCommandComboBox;
namespace vgui2 { class TextEntry; class Button; class Label; }

class CDemoEditDialog : public vgui2::Frame
{
public:
	class CDemoEditDialog_RegisterMap
	{
	public:
		CDemoEditDialog_RegisterMap(  );
	};
protected:
	class PanelMessageFunc_OnTypeChanged
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnTypeChanged(  );
	};
public:
	CDemoEditDialog_RegisterMap m_RegisterClass;
protected:
	PanelMessageFunc_OnTypeChanged m_OnTypeChanged_register;
	IEngineWrapper * m_Engine;
	IDemoPlayer * m_DemoPlayer;
	DirectorCmd m_DrcCmd;
	bool m_ChangingData;
	CLabeledCommandComboBox * m_TypeBox;
	vgui2::TextEntry * m_TimeStamp;
	vgui2::Button * m_GetViewButton;
	vgui2::TextEntry * m_DataEntries[8];
	vgui2::Label * m_DataLabels[8];
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoEditDialog" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::Frame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CDemoEditDialog" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CDemoEditDialog( vgui2::Panel * arg1, const char * arg2, IEngineWrapper * arg3, IDemoPlayer * arg4 );
	virtual ~CDemoEditDialog(  );
	void SetCommand( DirectorCmd * arg1 );
protected:
	virtual void OnCommand( const char * arg1 );
	void OnOK(  );
	void OnGetView(  );
	void OnGetTime(  );
	void OnUpdate(  );
	virtual void OnTypeChanged(  );
	void UpdateDrcCmd(  );
	void ClearDataFields(  );
	void SetDataField( int arg1, char * arg2, char * arg3 );
	void SetDataFieldf( int arg1, char * arg2, float arg3 );
	void SetDataFieldi( int arg1, char * arg2, int arg3 );
	char * GetDataFields( int arg1 );
	int GetDataFieldx( int arg1 );
	int GetDataFieldi( int arg1 );
	float GetDataFieldf( int arg1 );
	void GetDataField3f( int arg1, float * arg2, float * arg3, float * arg4 );
	void GetDataField2f( int arg1, float * arg2, float * arg3 );
};

inline void CDemoEditDialog::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoEditDialog" );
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

inline CDemoEditDialog::CDemoEditDialog_RegisterMap::CDemoEditDialog_RegisterMap()
{
	CDemoEditDialog::ChainToMap();
}


inline const char *CDemoEditDialog::GetPanelClassName()
{
	return "CDemoEditDialog";
}

inline const char *CDemoEditDialog::GetPanelBaseClassName()
{
	return "vgui::Frame";
}

inline void CDemoEditDialog::PanelMessageFunc_OnTypeChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CDemoEditDialog::AddToMap( "ControlModified", (vgui2::MessageFunc_t)&CDemoEditDialog::OnTypeChanged, 0, 0, NULL, 0, NULL );
	}
}
inline CDemoEditDialog::PanelMessageFunc_OnTypeChanged::PanelMessageFunc_OnTypeChanged() { InitVar(); }


#endif // GAMEUI_DEMOEDITDIALOG_H
