#ifndef GAMEUI_REFRESHSTEAMLOGIN_H
#define GAMEUI_REFRESHSTEAMLOGIN_H
#ifdef _WIN32
#pragma once
#endif

#include "taskframe.h"
namespace vgui2 { class TextEntry; class CheckButton; class Button; }

class CRefreshSteamLogin : public CTaskFrame
{
public:
	class CRefreshSteamLogin_RegisterMap
	{
	public:
		CRefreshSteamLogin_RegisterMap(  );
	};
	CRefreshSteamLogin_RegisterMap m_RegisterClass;
private:
	vgui2::TextEntry * m_pUserName;
	vgui2::TextEntry * m_pPassword;
	vgui2::CheckButton * m_pSavePassword;
	vgui2::Button * m_pLoginButton;
	bool m_bLoggingIn;
	vgui2::VPANEL m_RestrictedPaintPanel;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CRefreshSteamLogin" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "CTaskFrame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CRefreshSteamLogin" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CRefreshSteamLogin( vgui2::Panel * arg1, const char * arg2 );
	virtual ~CRefreshSteamLogin(  );
	virtual void Activate(  );
private:
	virtual void OnCommand( const char * arg1 );
	virtual void OnClose(  );
	virtual void OnThink(  );
};

inline void CRefreshSteamLogin::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CRefreshSteamLogin" );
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

inline CRefreshSteamLogin::CRefreshSteamLogin_RegisterMap::CRefreshSteamLogin_RegisterMap()
{
	CRefreshSteamLogin::ChainToMap();
}


inline const char *CRefreshSteamLogin::GetPanelClassName()
{
	return "CRefreshSteamLogin";
}

inline const char *CRefreshSteamLogin::GetPanelBaseClassName()
{
	return "CTaskFrame";
}

#endif // GAMEUI_REFRESHSTEAMLOGIN_H
