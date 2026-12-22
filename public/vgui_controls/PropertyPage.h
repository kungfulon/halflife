#ifndef VGUI_PROPERTYPAGE_H
#define VGUI_PROPERTYPAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"

namespace vgui2
{
class PropertyPage : public EditablePanel
{
public:
	class PropertyPage_RegisterMap { public: PropertyPage_RegisterMap() { PropertyPage::ChainToMap(); } };
	class PanelMessageFunc_OnResetData
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnResetData();
	};
	class PanelMessageFunc_OnApplyChanges
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnApplyChanges();
	};
	class PanelMessageFunc_OnPageShow
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnPageShow();
	};
	class PanelMessageFunc_OnPageHide
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnPageHide();
	};
protected:
	class PanelMessageFunc_OnPageTabActivated
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnPageTabActivated();
	};
public:
	PropertyPage_RegisterMap m_RegisterClass;
	PanelMessageFunc_OnResetData m_OnResetData_register;
	PanelMessageFunc_OnApplyChanges m_OnApplyChanges_register;
	PanelMessageFunc_OnPageShow m_OnPageShow_register;
	PanelMessageFunc_OnPageHide m_OnPageHide_register;
protected:
	PanelMessageFunc_OnPageTabActivated m_OnPageTabActivated_register;
public:
	static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			PanelMessageMap *map = FindOrAddPanelMessageMap( "PropertyPage" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = FindOrAddPanelMessageMap( "EditablePanel" );
		}
	}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "PropertyPage" );
		return s_pMap;
	}
	static const char *GetPanelClassName();
	static const char *GetPanelBaseClassName();
	PropertyPage( Panel *parent, const char *panelName, bool PaintBorder );
	virtual ~PropertyPage();
	virtual void OnResetData();
	virtual void OnApplyChanges();
	virtual void OnPageShow();
	virtual void OnPageHide();
	virtual void SetPaintBorder( bool state ) { _paintRaised = state; }
	virtual void OnKeyCodeTyped( KeyCode code );
protected:
	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PaintBorder();
	virtual void SetVisible( bool state );
	virtual void OnPageTabActivated( Panel *pageTab );
private:
	PHandle _pageTab;
	bool _paintRaised;
};

inline void PropertyPage::PanelMessageFunc_OnResetData::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		PropertyPage::AddToMap( "ResetData", (MessageFunc_t)&PropertyPage::OnResetData,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline PropertyPage::PanelMessageFunc_OnResetData::PanelMessageFunc_OnResetData() { InitVar(); }

inline void PropertyPage::PanelMessageFunc_OnApplyChanges::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		PropertyPage::AddToMap( "ApplyChanges", (MessageFunc_t)&PropertyPage::OnApplyChanges,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline PropertyPage::PanelMessageFunc_OnApplyChanges::PanelMessageFunc_OnApplyChanges() { InitVar(); }

inline void PropertyPage::PanelMessageFunc_OnPageShow::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		PropertyPage::AddToMap( "PageShow", (MessageFunc_t)&PropertyPage::OnPageShow,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline PropertyPage::PanelMessageFunc_OnPageShow::PanelMessageFunc_OnPageShow() { InitVar(); }

inline void PropertyPage::PanelMessageFunc_OnPageHide::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		PropertyPage::AddToMap( "PageHide", (MessageFunc_t)&PropertyPage::OnPageHide,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline PropertyPage::PanelMessageFunc_OnPageHide::PanelMessageFunc_OnPageHide() { InitVar(); }

inline void PropertyPage::PanelMessageFunc_OnPageTabActivated::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		PropertyPage::AddToMap( "PageTabActivated", (MessageFunc_t)&PropertyPage::OnPageTabActivated,
			1, DATATYPE_PTR, "panel", DATATYPE_VOID, NULL );
	}
}
inline PropertyPage::PanelMessageFunc_OnPageTabActivated::PanelMessageFunc_OnPageTabActivated() { InitVar(); }

inline void PropertyPage::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "PropertyPage" );
	MessageMapItem_t entry;
	entry.name = scriptname;
	entry.func = function;
	entry.numParams = paramCount;
	entry.firstParamType = (DataType_t)p1type;
	entry.firstParamName = p1name;
	entry.secondParamType = (DataType_t)p2type;
	entry.secondParamName = p2name;
	entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
	map->entries.AddToTail( entry );
}
inline const char *PropertyPage::GetPanelClassName() { return "PropertyPage"; }
inline const char *PropertyPage::GetPanelBaseClassName() { return "EditablePanel"; }

}

#endif // VGUI_PROPERTYPAGE_H
