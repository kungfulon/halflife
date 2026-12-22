#ifndef VGUI_PANELHORIZLISTPANEL_H
#define VGUI_PANELHORIZLISTPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "vgui/Dar.h"

namespace vgui2
{
class ScrollBar;
class PanelHorizListPanel : public Panel
{
public:
	struct dataitem_s
	{
	public:
		Panel * panel;
	};
	static PanelMap_t m_PanelMap;
	static MessageMapItem_t m_MessageMap[1];
private:
	typedef dataitem_s DATAITEM;
	Dar<vgui2::PanelHorizListPanel::dataitem_s*> _dataItems;
	ScrollBar * _hbar;
	Panel * _embedded;
	int m_itemPad;
	int _tableStartX;
	int _tableStartY;
public:
	PanelHorizListPanel( Panel * arg1, const char * arg2 );
	virtual ~PanelHorizListPanel(  );
	virtual int computeHPixelsNeeded(  );
	virtual int AddItem( Panel * arg1 );
	virtual int GetItemCount(  );
	virtual Panel * GetItem( int arg1 );
	virtual void RemoveItem( int arg1 );
	virtual void DeleteAllItems(  );
	virtual Panel * GetCellRenderer( int arg1 );
	virtual void OnSliderMoved( int arg1 );
	void GetSliderRange( int & arg1, int & arg2 );
	int GetSliderPosition(  );
	void SetSliderPosition( int arg1 );
	virtual PanelMap_t * GetPanelMap(  );
	virtual void ApplySchemeSettings( IScheme * arg1 );
	Panel * GetEmbedded(  );
	ScrollBar * GetScrollBar(  );
protected:
	DATAITEM * GetDataItem( int arg1 );
	virtual void PerformLayout(  );
	virtual void PaintBackground(  );
	virtual void OnMouseWheeled( int arg1 );
};
inline Panel *PanelHorizListPanel::GetEmbedded() { return _embedded; }
inline ScrollBar *PanelHorizListPanel::GetScrollBar() { return _hbar; }
}

#endif // VGUI_PANELHORIZLISTPANEL_H
