#ifndef GAMEUI_CDKEYENTRYDIALOG_H
#define GAMEUI_CDKEYENTRYDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "taskframe.h"
namespace vgui2 { class TextEntry; class Button; }

class CCDKeyEntryDialog : public CTaskFrame
{
public:
	class CCDKeyEntryDialog_RegisterMap
	{
	public:
		CCDKeyEntryDialog_RegisterMap(  );
	};
private:
	enum
	{
		MAX_CDKEY_ERRORS = 5,
	};
	class PanelMessageFunc_OnTextChanged
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnTextChanged(  );
	};
public:
	CCDKeyEntryDialog_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
	vgui2::Button * m_pOK;
	vgui2::Button * m_pQuitGame;
	vgui2::TextEntry * m_pEntry1;
	vgui2::TextEntry * m_pEntry2;
	vgui2::TextEntry * m_pEntry3;
	vgui2::TextEntry * m_pEntry4;
	vgui2::TextEntry * m_pEntry5;
	bool m_bIsValveCDKey;
	bool m_bInConnect;
	int m_iErrCount;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCDKeyEntryDialog" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "CTaskFrame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CCDKeyEntryDialog" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CCDKeyEntryDialog( vgui2::Panel * parent, bool inConnect );
	virtual ~CCDKeyEntryDialog(  );
	virtual void Activate(  );
private:
	virtual void OnCommand( const char * command );
	virtual void OnClose();
	virtual void OnThink();
	virtual void OnTextChanged( vgui2::Panel *entry );
	bool IsEnteredKeyValid();
};

inline void CCDKeyEntryDialog::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CCDKeyEntryDialog" );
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
inline CCDKeyEntryDialog::CCDKeyEntryDialog_RegisterMap::CCDKeyEntryDialog_RegisterMap() { ChainToMap(); }
inline void CCDKeyEntryDialog::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		AddToMap( "TextChanged", (vgui2::MessageFunc_t)&CCDKeyEntryDialog::OnTextChanged, 1,
			vgui2::DATATYPE_PTR, "panel", vgui2::DATATYPE_VOID, NULL );
	}
}
inline CCDKeyEntryDialog::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }
inline const char *CCDKeyEntryDialog::GetPanelClassName() { return "CCDKeyEntryDialog"; }
inline const char *CCDKeyEntryDialog::GetPanelBaseClassName() { return "CTaskFrame"; }

#endif // GAMEUI_CDKEYENTRYDIALOG_H
