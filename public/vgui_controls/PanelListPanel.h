#ifndef VGUI_PANELLISTPANEL_H
#define VGUI_PANELLISTPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "UtlLinkedList.h"

namespace vgui2
{
class ScrollBar;
class PanelListPanel : public Panel
{
public:
	class PanelListPanel_RegisterMap
	{
	public:
		PanelListPanel_RegisterMap(  );
	};
	class PanelMessageFunc_OnSliderMoved
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnSliderMoved(  );
	};
private:
	enum 
	{
		SCROLLBAR_SIZE = 18,
		DEFAULT_HEIGHT = 24,
		PANELBUFFER = 5,
	};
	struct dataitem_s
	{
	public:
		Panel * panel;
		Panel * labelPanel;
	};
public:
	PanelListPanel_RegisterMap m_RegisterClass;
	PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
private:
	typedef dataitem_s DATAITEM;
	CUtlLinkedList<vgui2::PanelListPanel::dataitem_s*, int> m_DataItems;
	CUtlVector<int> m_SortedItems;
	ScrollBar * m_vbar;
	Panel * m_pPanelEmbedded;
	int m_iFirstColumnWidth;
	int m_iScrollbarSize;
	int m_iDefaultHeight;
	int m_iPanelBuffer;
public:
	static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		vgui2::PanelMessageMap *map;
		if ( !chained )
		{
			chained = true;
			map = vgui2::FindOrAddPanelMessageMap( "PanelListPanel" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( GetPanelBaseClassName() );
		}
	}
	virtual PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "PanelListPanel" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	PanelListPanel( Panel * arg1, const char * arg2 );
	virtual ~PanelListPanel(  );
	virtual int computeVPixelsNeeded(  );
	virtual int AddItem( Panel * arg1, Panel * arg2 );
	virtual int GetItemCount(  );
	virtual Panel * GetItemLabel( int arg1 );
	virtual Panel * GetItemPanel( int arg1 );
	virtual void RemoveItem( int arg1 );
	virtual void DeleteAllItems(  );
	void RemoveAll(  );
	virtual Panel * GetCellRenderer( int arg1 );
	virtual void OnSizeChanged( int arg1, int arg2 );
	virtual void OnSliderMoved( int arg1 );
	virtual void MoveScrollBarToTop(  );
	void SetFirstColumnWidth( int arg1 );
	int GetFirstColumnWidth(  );
protected:
	virtual void PerformLayout(  );
	virtual void PaintBackground(  );
	virtual void ApplySchemeSettings( IScheme * arg1 );
};

inline PanelListPanel::PanelListPanel_RegisterMap::PanelListPanel_RegisterMap() { PanelListPanel::ChainToMap(); }

inline void PanelListPanel::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		PanelListPanel::AddToMap( "ScrollBarSliderMoved", (vgui2::MessageFunc_t)&PanelListPanel::OnSliderMoved,
			1, vgui2::DATATYPE_INT, "position", vgui2::DATATYPE_VOID, NULL );
	}
}
inline PanelListPanel::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }

inline void PanelListPanel::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "PanelListPanel" );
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
inline const char *PanelListPanel::GetPanelClassName() { return "PanelListPanel"; }
inline const char *PanelListPanel::GetPanelBaseClassName() { return "Panel"; }
}

#endif // VGUI_PANELLISTPANEL_H
