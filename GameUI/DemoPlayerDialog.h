#ifndef DEMOPLAYERDIALOG_H
#define DEMOPLAYERDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "vgui_controls/PHandle.h"
#include "BaseSystemModule.h"
class IEngineWrapper;
class IDemoPlayer;
class IWorld;
namespace vgui2 { class Label; class Slider; class ToggleButton; class Button; }

class CDemoPlayerDialog : public vgui2::Frame, public BaseSystemModule
{
public:
	class CDemoPlayerDialog_RegisterMap
	{
	public:
		CDemoPlayerDialog_RegisterMap(  );
	};
	class PanelMessageFunc_OnLoadDemo
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnLoadDemo(  );
	};
	CDemoPlayerDialog_RegisterMap m_RegisterClass;
	PanelMessageFunc_OnLoadDemo m_OnLoadDemo_register;
protected:
	vgui2::Label * m_pLableTimeCode;
	vgui2::Slider * m_pTimeSlider;
	vgui2::ToggleButton * m_MasterButton;
	vgui2::Button * m_pButtonPlay;
	vgui2::Button * m_pButtonStepF;
	vgui2::Button * m_pButtonFaster;
	vgui2::Button * m_pButtonSlower;
	vgui2::Button * m_pButtonStepB;
	vgui2::Button * m_pButtonPause;
	vgui2::Button * m_pButtonStart;
	vgui2::Button * m_pButtonEnd;
	vgui2::Button * m_pButtonLoad;
	vgui2::Button * m_pButtonStop;
	vgui2::DHANDLE<vgui2::Frame> m_hDemoPlayerFileDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hDemoEventsDialog;
	IEngineWrapper * m_Engine;
	IDemoPlayer * m_DemoPlayer;
	IBaseSystem * m_System;
	IWorld * m_World;
	float m_NextTimeScale;
	int m_lastSliderTime;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoPlayerDialog" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::Frame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CDemoPlayerDialog" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CDemoPlayerDialog( vgui2::Panel * arg1 );
	virtual ~CDemoPlayerDialog(  );
	virtual void OnLoadDemo( const char * arg1 );
protected:
	virtual void OnThink(  );
	virtual void OnClose(  );
	virtual void OnCommand( const char * arg1 );
	virtual void ReceiveSignal( ISystemModule * arg1, unsigned int arg2, void * arg3 );
	void Update(  );
	bool LoadModules(  );
	void OnPause(  );
	void OnPlay(  );
	void OnStart(  );
	void OnEnd(  );
	void OnSlower(  );
	void OnFaster(  );
	void OnLoad(  );
	void OnStop(  );
	void OnNextFrame( int arg1 );
	void OnEvents(  );
	void OnSave(  );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
};

inline void CDemoPlayerDialog::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CDemoPlayerDialog" );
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

inline CDemoPlayerDialog::CDemoPlayerDialog_RegisterMap::CDemoPlayerDialog_RegisterMap()
{
	CDemoPlayerDialog::ChainToMap();
}


inline const char *CDemoPlayerDialog::GetPanelClassName()
{
	return "CDemoPlayerDialog";
}

inline const char *CDemoPlayerDialog::GetPanelBaseClassName()
{
	return "vgui::Frame";
}

inline void CDemoPlayerDialog::PanelMessageFunc_OnLoadDemo::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CDemoPlayerDialog::AddToMap( "DemoSelected", (vgui2::MessageFunc_t)&CDemoPlayerDialog::OnLoadDemo, 1, vgui2::DATATYPE_CONSTCHARPTR, "demoname", vgui2::DATATYPE_VOID, NULL );
	}
}
inline CDemoPlayerDialog::PanelMessageFunc_OnLoadDemo::PanelMessageFunc_OnLoadDemo() { InitVar(); }


#endif // DEMOPLAYERDIALOG_H
