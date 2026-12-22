#ifndef GAMEUI_GAMECONSOLEDIALOG_H
#define GAMEUI_GAMECONSOLEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "taskframe.h"
#include "UtlVector.h"
#include <stdio.h>
#include <string.h>
class CNoKeyboardInputRichText;
class TabCatchingTextEntry;
struct cvar_s;
namespace vgui2 { class Button; class Menu; }

class CHistoryItem
{
private:
	char * m_text;
	char * m_extraText;
	bool m_bHasExtra;
public:
	CHistoryItem(  );
	CHistoryItem( const char * arg1, const char * arg2 );
	CHistoryItem( const CHistoryItem & arg1 );
	~CHistoryItem(  );
	const char * GetText(  ) const;
	const char * GetExtra(  ) const;
	void SetText( const char * arg1, const char * arg2 );
	bool HasExtra(  );
};

class CGameConsoleDialog : public CTaskFrame
{
public:
	class CGameConsoleDialog_RegisterMap
	{
	public:
		CGameConsoleDialog_RegisterMap(  );
	};
	class PanelMessageFunc_Activate
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_Activate(  );
	};
private:
	enum 
	{
		MAX_HISTORY_ITEMS = 100,
	};
	class PanelMessageFunc_OnTextChanged
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnTextChanged(  );
	};
	class PanelMessageFunc_CloseCompletionList
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_CloseCompletionList(  );
	};
	class PanelMessageFunc_OnMenuItemSelected
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnMenuItemSelected(  );
	};
	struct cmdnode_t
	{
	public:
		unsigned int cmd;
		cvar_s * cvar;
	};
	class CompletionItem
	{
	public:
		bool iscommand;
		cmdnode_t cmd;
		CHistoryItem * m_text;
		CompletionItem(  );
		CompletionItem( const CompletionItem & arg1 );
		CompletionItem & operator=( const CompletionItem & arg1 );
		~CompletionItem(  );
		const char * GetItemText(  );
		const char * GetCommand(  );
	};
public:
	CGameConsoleDialog_RegisterMap m_RegisterClass;
	PanelMessageFunc_Activate m_Activate_register;
private:
	PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
	PanelMessageFunc_CloseCompletionList m_CloseCompletionList_register;
	PanelMessageFunc_OnMenuItemSelected m_OnMenuItemSelected_register;
	CNoKeyboardInputRichText * m_pHistory;
	TabCatchingTextEntry * m_pEntry;
	vgui2::Button * m_pSubmit;
	vgui2::Menu * m_pCompletionList;
	Color m_PrintColor;
	Color m_DPrintColor;
	bool m_bAutoCompleteMode;
	int m_iNextCompletion;
	char m_szPartialText[256];
	CUtlVector<CGameConsoleDialog::CompletionItem> m_CompletionList;
	CUtlVector<CHistoryItem> m_CommandHistory;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap(  )
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CGameConsoleDialog" );
			map->pfnClassName = GetPanelClassName;
			if ( map )
				map->baseMap = vgui2::FindOrAddPanelMessageMap( "CTaskFrame" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CGameConsoleDialog" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CGameConsoleDialog(  );
	virtual ~CGameConsoleDialog(  );
	virtual void Activate(  );
	void Print( const char * arg1 );
	void DPrint( const char * arg1 );
	void Clear(  );
	void Hide(  );
	void DumpConsoleTextToFile(  );
private:
	void OnAutoComplete( bool arg1 );
	virtual void OnTextChanged( vgui2::Panel * arg1 );
	void RebuildCompletionList( const char * arg1 );
	void UpdateCompletionListPosition(  );
	virtual void CloseCompletionList(  );
	virtual void OnMenuItemSelected( const char * arg1 );
	void AddToHistory( const char * arg1, const char * arg2 );
	virtual void PerformLayout(  );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	virtual void OnCommand( const char * arg1 );
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
};


inline bool CHistoryItem::HasExtra()
{
	return m_bHasExtra;
}

inline CGameConsoleDialog::CompletionItem::CompletionItem()
{
	iscommand = true;
	cmd.cmd = 0;
	cmd.cvar = NULL;
	m_text = NULL;
}

inline CGameConsoleDialog::CompletionItem::~CompletionItem()
{
	if ( m_text )
		delete m_text;
}

inline void CGameConsoleDialog::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CGameConsoleDialog" );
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

inline CGameConsoleDialog::CGameConsoleDialog_RegisterMap::CGameConsoleDialog_RegisterMap()
{
	CGameConsoleDialog::ChainToMap();
}


inline const char *CGameConsoleDialog::GetPanelClassName()
{
	return "CGameConsoleDialog";
}

inline const char *CGameConsoleDialog::GetPanelBaseClassName()
{
	return "CTaskFrame";
}

inline void CGameConsoleDialog::PanelMessageFunc_Activate::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CGameConsoleDialog::AddToMap( "Activate", (vgui2::MessageFunc_t)&CGameConsoleDialog::Activate, 0,
			0, NULL, 0, NULL );
	}
}

inline CGameConsoleDialog::PanelMessageFunc_Activate::PanelMessageFunc_Activate()
{
	InitVar();
}

inline void CGameConsoleDialog::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CGameConsoleDialog::AddToMap( "TextChanged", (vgui2::MessageFunc_t)&CGameConsoleDialog::OnTextChanged, 1,
			4, "panel", 0, NULL );
	}
}

inline CGameConsoleDialog::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged()
{
	InitVar();
}

inline void CGameConsoleDialog::PanelMessageFunc_CloseCompletionList::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CGameConsoleDialog::AddToMap( "CloseCompletionList", (vgui2::MessageFunc_t)&CGameConsoleDialog::CloseCompletionList, 0,
			0, NULL, 0, NULL );
	}
}

inline CGameConsoleDialog::PanelMessageFunc_CloseCompletionList::PanelMessageFunc_CloseCompletionList()
{
	InitVar();
}

inline void CGameConsoleDialog::PanelMessageFunc_OnMenuItemSelected::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CGameConsoleDialog::AddToMap( "CompletionCommand", (vgui2::MessageFunc_t)&CGameConsoleDialog::OnMenuItemSelected, 1,
			1, "command", 0, NULL );
	}
}

inline CGameConsoleDialog::PanelMessageFunc_OnMenuItemSelected::PanelMessageFunc_OnMenuItemSelected()
{
	InitVar();
}

inline const char *CGameConsoleDialog::CompletionItem::GetItemText()
{
	static char text[256];
	text[0] = 0;
	if ( m_text )
	{
		if ( m_text->HasExtra() )
			snprintf( text, sizeof( text ), "%s %s", m_text->GetText(), m_text->GetExtra() );
		else
			strcpy( text, m_text->GetText() );
	}
	return text;
}

inline const char *CGameConsoleDialog::CompletionItem::GetCommand()
{
	static char text[256];
	text[0] = 0;
	if ( m_text )
		strcpy( text, m_text->GetText() );
	return text;
}

#endif // GAMEUI_GAMECONSOLEDIALOG_H
