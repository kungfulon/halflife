#ifndef GAMEUI_OPTIONSSUBKEYBOARD_H
#define GAMEUI_OPTIONSSUBKEYBOARD_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
#include "UtlVector.h"
#include "utlsymbol.h"

class VControlsListPanel;
namespace vgui2 { class Button; }

class COptionsSubKeyboard : public vgui2::PropertyPage
{
public:
	class COptionsSubKeyboard_RegisterMap
	{
	public:
		COptionsSubKeyboard_RegisterMap(  );
	};
	class PanelMessageFunc_ItemSelected
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_ItemSelected(  );
	};
	COptionsSubKeyboard_RegisterMap m_RegisterClass;
	PanelMessageFunc_ItemSelected m_ItemSelected_register;
private:
	typedef struct
	{
		char *binding;
	} KeyBinding;

	VControlsListPanel * m_pKeyBindList;
	vgui2::Button * m_pSetBindingButton;
	vgui2::Button * m_pClearBindingButton;
	KeyBinding m_Bindings[256];
	CUtlVector<CUtlSymbol> m_KeysToUnbind;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( GetPanelClassName() );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( GetPanelBaseClassName() );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( GetPanelClassName() );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	COptionsSubKeyboard( vgui2::Panel * arg1 );
	virtual ~COptionsSubKeyboard(  );
	virtual void OnResetData(  );
	virtual void OnApplyChanges(  );
	virtual void OnKeyCodePressed( vgui2::KeyCode arg1 );
	virtual void Finish( int arg1, int arg2, const char * arg3 );
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
	virtual void OnKeyTyped( wchar_t arg1 );
	virtual void OnMousePressed( vgui2::MouseCode arg1 );
	virtual void OnMouseDoublePressed( vgui2::MouseCode arg1 );
	virtual void OnMouseWheeled( int arg1 );
	virtual void ItemSelected( int arg1 );
private:
	void CreateKeyBindingList(  );
	virtual void OnCommand( const char * arg1 );
	void BindKey( const char * arg1, const char * arg2 );
	void UnbindKey( const char * arg1 );
	const char * GetKeyName( int arg1 );
	int FindKeyForName( const char * arg1 );
	void SaveCurrentBindings(  );
	void DeleteSavedBindings(  );
	void ParseActionDescriptions(  );
	void FillInCurrentBindings(  );
	void ClearBindItems(  );
	void FillInDefaultBindings(  );
	void ApplyAllBindings(  );
	void AddBinding( KeyValues * arg1, const char * arg2, const char * arg3 );
	void RemoveKeyFromBindItems( const char * arg1 );
	KeyValues * GetItemForBinding( const char * arg1 );
};

inline void COptionsSubKeyboard::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( GetPanelClassName() );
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
inline COptionsSubKeyboard::COptionsSubKeyboard_RegisterMap::COptionsSubKeyboard_RegisterMap() { ChainToMap(); }
inline void COptionsSubKeyboard::PanelMessageFunc_ItemSelected::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		AddToMap( "ItemSelected", (vgui2::MessageFunc_t)&COptionsSubKeyboard::ItemSelected, 1,
			vgui2::DATATYPE_INT, "itemID", vgui2::DATATYPE_VOID, NULL );
	}
}
inline COptionsSubKeyboard::PanelMessageFunc_ItemSelected::PanelMessageFunc_ItemSelected() { InitVar(); }
inline const char *COptionsSubKeyboard::GetPanelClassName() { return "COptionsSubKeyboard"; }
inline const char *COptionsSubKeyboard::GetPanelBaseClassName() { return "vgui::PropertyPage"; }

#endif // GAMEUI_OPTIONSSUBKEYBOARD_H
