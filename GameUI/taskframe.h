#ifndef GAMEUI_TASKFRAME_H
#define GAMEUI_TASKFRAME_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "Taskbar.h"

class CTaskFrame : public vgui2::Frame
{
public:
	class CTaskFrame_RegisterMap
	{
	public:
		CTaskFrame_RegisterMap() { CTaskFrame::ChainToMap(); }
	};
	CTaskFrame_RegisterMap m_RegisterClass;

	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CTaskFrame" );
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

	static void ChainToMap()
	{
		static bool chained = false;
		vgui2::PanelMessageMap *map;
		if ( !chained )
		{
			chained = true;
			map = vgui2::FindOrAddPanelMessageMap( GetPanelClassName() );
			map->pfnClassName = GetPanelClassName;
			if ( map && GetPanelBaseClassName() )
			{
				map->baseMap = vgui2::FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
	}

	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CTaskFrame" );
		return s_pMap;
	}
	static const char *GetPanelClassName() { return "CTaskFrame"; }
	static const char *GetPanelBaseClassName() { return "vgui::Frame"; }

	CTaskFrame( vgui2::Panel *parent, const char *panelName, bool showTaskbarIcon,
		bool bForceProportional ) : vgui2::Frame( parent, panelName, showTaskbarIcon, bForceProportional )
	{
	}
	virtual ~CTaskFrame() {}

	virtual void SetTitle( const char *title, bool surfaceTitle )
	{
		vgui2::Frame::SetTitle( title, surfaceTitle );
		if ( g_pTaskbar )
		{
			wchar_t w_szTitle[1024];
			wchar_t *pTitle = vgui2::localize()->Find( title );
			if ( !pTitle )
			{
				vgui2::localize()->ConvertANSIToUnicode( title, w_szTitle, sizeof( w_szTitle ) );
				pTitle = w_szTitle;
			}
			g_pTaskbar->SetTitle( GetVPanel(), pTitle );
		}
	}
};

#endif // GAMEUI_TASKFRAME_H
