#ifndef CREATEMULTIPLAYERGAMESERVERPAGE_H
#define CREATEMULTIPLAYERGAMESERVERPAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
#include "utlsymbol.h"
#include "utlrbtree.h"
class CCvarToggleCheckButton;
namespace vgui2 { class ComboBox; class CheckButton; class TextEntry; }

class CCreateMultiplayerGameServerPage : public vgui2::PropertyPage
{
public:
	class CCreateMultiplayerGameServerPage_RegisterMap
	{
	public:
		CCreateMultiplayerGameServerPage_RegisterMap(  );
	};
private:
	class PanelMessageFunc_OnCheckButtonChecked
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnCheckButtonChecked(  );
	};
	enum 
	{
		DATA_STR_LENGTH = 64,
	};
public:
	CCreateMultiplayerGameServerPage_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnCheckButtonChecked m_OnCheckButtonChecked_register;
	vgui2::ComboBox * m_pMapList;
	vgui2::TextEntry * m_pBotQuotaCombo;
	vgui2::CheckButton * m_pEnableBotsCheck;
	vgui2::CheckButton * m_pEnableSteamNetworkingCheck;
	CCvarToggleCheckButton * m_pEnableTutorCheck;
	char m_szHostName[64];
	char m_szPassword[64];
	char m_szMapName[64];
	int m_iMaxPlayers;
	CUtlRBTree<CUtlSymbol, short int> m_MapNames;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap(  )
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCreateMultiplayerGameServerPage" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::PropertyPage" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CCreateMultiplayerGameServerPage" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CCreateMultiplayerGameServerPage( vgui2::Panel * arg1, const char * arg2 );
	virtual ~CCreateMultiplayerGameServerPage(  );
	const char * GetMapName(  );
	void SetMap( const char * arg1 );
	bool IsRandomMapSelected(  );
	void SetBotQuota( int arg1 );
	void SetBotsEnabled( bool arg1 );
	int GetBotQuota(  );
	bool GetBotsEnabled(  );
	void SetSteamNetworkingEnabled( bool arg1 );
	bool GetSteamNetworkingEnabled(  );
protected:
	virtual void OnApplyChanges(  );
private:
	void LoadMapList(  );
	void LoadMaps( const char * arg1 );
	virtual void OnCheckButtonChecked(  );
};

inline CCreateMultiplayerGameServerPage::CCreateMultiplayerGameServerPage_RegisterMap::CCreateMultiplayerGameServerPage_RegisterMap() { CCreateMultiplayerGameServerPage::ChainToMap(); }

inline void CCreateMultiplayerGameServerPage::PanelMessageFunc_OnCheckButtonChecked::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CCreateMultiplayerGameServerPage::AddToMap( "CheckButtonChecked", (vgui2::MessageFunc_t)&CCreateMultiplayerGameServerPage::OnCheckButtonChecked,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}
inline CCreateMultiplayerGameServerPage::PanelMessageFunc_OnCheckButtonChecked::PanelMessageFunc_OnCheckButtonChecked() { InitVar(); }

inline void CCreateMultiplayerGameServerPage::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCreateMultiplayerGameServerPage" );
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
inline const char *CCreateMultiplayerGameServerPage::GetPanelClassName() { return "CCreateMultiplayerGameServerPage"; }
inline const char *CCreateMultiplayerGameServerPage::GetPanelBaseClassName() { return "vgui::PropertyPage"; }

#endif // CREATEMULTIPLAYERGAMESERVERPAGE_H
