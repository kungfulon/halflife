#ifndef BUYPRESET_LISTBOX_H
#define BUYPRESET_LISTBOX_H

#include <vector>
#include "vgui_controls/Panel.h"
#include "vgui_controls/PanelMessageMap.h"

namespace vgui2 { class ScrollBar; }
#ifndef vgui
namespace vgui = vgui2;
#endif

class BuyPresetListBox : public vgui2::Panel
{
public:
	DECLARE_CLASS_SIMPLE( BuyPresetListBox, vgui::Panel );
	DECLARE_PANEL_MESSAGE( OnSliderMoved, "ScrollBarSliderMoved", 1, DATATYPE_INT, "position", DATATYPE_VOID, NULL );

private:
	enum
	{
		SCROLLBAR_SIZE = 18,
		DEFAULT_HEIGHT = 24,
		PANELBUFFER = 5
	};
	typedef struct dataitem_s
	{
		vgui2::Panel *panel;
		void *userData;
	} DataItem;

	std::vector<DataItem> m_items;
	vgui2::ScrollBar *m_vbar;
	vgui2::Panel *m_pPanelEmbedded;
	int m_iScrollbarSize;
	int m_iDefaultHeight;
	int m_iPanelBuffer;
	int m_visibleIndex;
	int m_lastSize;

public:
	BuyPresetListBox(vgui2::Panel *, const char *);
	virtual ~BuyPresetListBox( void );
	virtual int AddItem(vgui2::Panel *, void *);
	virtual int GetItemCount( void ) const;
	void SwapItems(int, int);
	void MakeItemVisible(int);
	vgui2::Panel *GetItemPanel(int) const;
	void *GetItemUserData(int);
	void SetItemUserData(int, void *);
	virtual void RemoveItem(int);
	virtual void DeleteAllItems( void );
	virtual void OnSizeChanged(int, int);
	virtual void OnSliderMoved(int);
	virtual void OnMouseWheeled(int);
	virtual void MoveScrollBarToTop( void );

protected:
	virtual int computeVPixelsNeeded( void );
	virtual void PerformLayout( void );
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void OnCommand(const char *);
};

#endif // BUYPRESET_LISTBOX_H
