#ifndef GAMEUI_PANELLISTPANEL_H
#define GAMEUI_PANELLISTPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "vgui/Dar.h"

namespace vgui2 { class ScrollBar; }

class CPanelListPanel : public vgui2::Panel
{
public:
	class CPanelListPanel_RegisterMap
	{
	public:
		CPanelListPanel_RegisterMap(  );
	};
	struct dataitem_s
	{
	public:
		vgui2::Panel * panel;
	};
	typedef dataitem_s DATAITEM;
	class PanelMessageFunc_OnSliderMoved
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnSliderMoved(  );
	};
	CPanelListPanel_RegisterMap m_RegisterClass;
	PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
private:
	vgui2::Dar<CPanelListPanel::dataitem_s*> _dataItems;
	vgui2::ScrollBar * _vbar;
	vgui2::Panel * _embedded;
	int _tableStartX;
	int _tableStartY;
	int _sliderYOffset;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CPanelListPanel" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::Panel" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( GetPanelClassName() );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CPanelListPanel( vgui2::Panel * arg1, const char * arg2, bool arg3 );
	virtual ~CPanelListPanel(  );
	virtual int computeVPixelsNeeded(  );
	virtual int AddItem( vgui2::Panel * arg1 );
	virtual int GetItemCount(  );
	virtual vgui2::Panel * GetItem( int arg1 );
	virtual void RemoveItem( int arg1 );
	virtual void DeleteAllItems(  );
	void SetSliderYOffset( int arg1 );
	virtual vgui2::Panel * GetCellRenderer( int arg1 );
	virtual void OnSliderMoved( int arg1 );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	vgui2::Panel * GetEmbedded(  );
protected:
	DATAITEM * GetDataItem( int arg1 );
	virtual void PerformLayout(  );
	virtual void PaintBackground(  );
	virtual void OnMouseWheeled( int arg1 );
	vgui2::ScrollBar *GetScrollbar() { return _vbar; }
};

inline CPanelListPanel::CPanelListPanel_RegisterMap::CPanelListPanel_RegisterMap() { CPanelListPanel::ChainToMap(); }

inline void CPanelListPanel::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CPanelListPanel::AddToMap( "ScrollBarSliderMoved", (vgui2::MessageFunc_t)&CPanelListPanel::OnSliderMoved,
			1, vgui2::DATATYPE_INT, "position", vgui2::DATATYPE_VOID, NULL );
	}
}
inline CPanelListPanel::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }

inline void CPanelListPanel::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CPanelListPanel" );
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
inline const char *CPanelListPanel::GetPanelClassName() { return "CPanelListPanel"; }
inline const char *CPanelListPanel::GetPanelBaseClassName() { return "vgui::Panel"; }


#endif // GAMEUI_PANELLISTPANEL_H
