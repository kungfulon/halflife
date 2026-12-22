#ifndef GAMEUI_LABELEDCOMMANDCOMBOBOX_H
#define GAMEUI_LABELEDCOMMANDCOMBOBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/ComboBox.h"
#include "UtlVector.h"

class CLabeledCommandComboBox : public vgui2::ComboBox
{
public:
	class CLabeledCommandComboBox_RegisterMap { public: CLabeledCommandComboBox_RegisterMap() { CLabeledCommandComboBox::ChainToMap(); } };
private:
	class PanelMessageFunc_OnTextChanged
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnTextChanged();
	};
public:
	CLabeledCommandComboBox_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnTextChanged m_OnTextChanged_register;
	enum { MAX_NAME_LEN = 256, MAX_COMMAND_LEN = 256 };
	struct COMMANDITEM
	{
		char name[MAX_NAME_LEN];
		char command[MAX_COMMAND_LEN];
		int comboBoxID;
	};
	CUtlVector<COMMANDITEM> m_Items;
	int m_iCurrentSelection;
	int m_iStartSelection;
public:
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CLabeledCommandComboBox" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::ComboBox" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CLabeledCommandComboBox" );
		return s_pMap;
	}
	static const char *GetPanelClassName();
	static const char *GetPanelBaseClassName();
	CLabeledCommandComboBox( vgui2::Panel *parent, const char *panelName );
	virtual ~CLabeledCommandComboBox();
	virtual void DeleteAllItems();
	virtual bool HasItem( const char *text ) const;
	virtual void AddItem( const char *text, const char *engineCommand );
	virtual void ActivateItem( int index );
	const char *GetActiveItemCommand();
	void SetInitialItem( int index );
	void ApplyChanges();
	void Reset();
	bool HasBeenModified();
private:
	virtual void OnTextChanged( const char *text );
};

inline void CLabeledCommandComboBox::PanelMessageFunc_OnTextChanged::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CLabeledCommandComboBox::AddToMap( "TextChanged", (vgui2::MessageFunc_t)&CLabeledCommandComboBox::OnTextChanged,
			1, vgui2::DATATYPE_CONSTCHARPTR, "text", vgui2::DATATYPE_VOID, NULL );
	}
}
inline CLabeledCommandComboBox::PanelMessageFunc_OnTextChanged::PanelMessageFunc_OnTextChanged() { InitVar(); }

inline void CLabeledCommandComboBox::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CLabeledCommandComboBox" );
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
inline const char *CLabeledCommandComboBox::GetPanelClassName() { return "CLabeledCommandComboBox"; }
inline const char *CLabeledCommandComboBox::GetPanelBaseClassName() { return "vgui::ComboBox"; }

#endif // GAMEUI_LABELEDCOMMANDCOMBOBOX_H
