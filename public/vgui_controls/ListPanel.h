#ifndef VGUI_LISTPANEL_H
#define VGUI_LISTPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"
#include "UtlLinkedListByteIndex.h"
#include "utlrbtree.h"

namespace vgui2
{
class ListPanel;
class ListPanelItem;
class Button;
class TextImage;
class ImagePanel;
class Label;
class ScrollBar;
class ImageList;
typedef int SortFunc( ListPanel *, const ListPanelItem &, const ListPanelItem & );
class ListPanelItem
{
public:
	KeyValues * kv;
	unsigned int userData;
};

class ListPanel : public Panel
{
public:
	class ListPanel_RegisterMap
	{
	public:
		ListPanel_RegisterMap() { ListPanel::ChainToMap(); }
	};
	enum ColumnFlags_e
	{
		COLUMN_FIXEDSIZE = 1,
		COLUMN_RESIZEWITHWINDOW = 2,
		COLUMN_IMAGE = 4,
		COLUMN_HIDDEN = 8,
		COLUMN_UNHIDABLE = 16,
		COLUMN_URL = 32,
		COLUMN_CUSTOMCOLOR = 64,
	};
protected:
	class PanelMessageFunc_OnSliderMoved
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnSliderMoved() { InitVar(); }
	};
	class PanelMessageFunc_OnColumnResized
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnColumnResized() { InitVar(); }
	};
	class PanelMessageFunc_OnSetSortColumn
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnSetSortColumn() { InitVar(); }
	};
	class PanelMessageFunc_ResizeColumnToContents
	{
	public:
		static void InitVar();
		PanelMessageFunc_ResizeColumnToContents() { InitVar(); }
	};
	class PanelMessageFunc_OpenColumnChoiceMenu
	{
	public:
		static void InitVar();
		PanelMessageFunc_OpenColumnChoiceMenu() { InitVar(); }
	};
	class PanelMessageFunc_OnToggleColumnVisible
	{
	public:
		static void InitVar();
		PanelMessageFunc_OnToggleColumnVisible() { InitVar(); }
	};
private:
	struct IndexItem_t
	{
	public:
		ListPanelItem * dataItem;
		int duplicateIndex;
	};
	typedef CUtlRBTree<vgui2::ListPanel::IndexItem_t, int> IndexRBTree_t;
	struct column_t
	{
	public:
		Button * m_pHeader;
		int m_iMinWidth;
		int m_iMaxWidth;
		int m_iDesiredWidth;
		bool m_bResizesWithWindow;
		Panel * m_pResizer;
		SortFunc * m_pSortFunc;
		bool m_bTypeIsText;
		bool m_bHidden;
		bool m_bUnhidable;
		IndexRBTree_t m_SortedTree;
	};
public:
	ListPanel_RegisterMap m_RegisterClass;
protected:
	PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
	PanelMessageFunc_OnColumnResized m_OnColumnResized_register;
	PanelMessageFunc_OnSetSortColumn m_OnSetSortColumn_register;
	PanelMessageFunc_ResizeColumnToContents m_ResizeColumnToContents_register;
	PanelMessageFunc_OpenColumnChoiceMenu m_OpenColumnChoiceMenu_register;
	PanelMessageFunc_OnToggleColumnVisible m_OnToggleColumnVisible_register;
private:
	CUtlLinkedList<vgui2::ListPanel::column_t, unsigned char> m_ColumnsData;
	CUtlVector<unsigned char> m_ColumnsHistory;
	CUtlVector<unsigned char> m_CurrentColumns;
	int m_iColumnDraggerMoved;
	int m_lastBarWidth;
	CUtlLinkedList<vgui2::ListPanelItem*, int> m_DataItems;
	CUtlVector<int> m_VisibleItems;
	bool m_bNeedsSort;
	int m_iSortColumn;
	int m_iSortColumnSecondary;
	bool m_bSortAscending;
	bool m_bSortAscendingSecondary;
	TextImage * m_pTextImage;
	ImagePanel * m_pImagePanel;
	Label * m_pLabel;
	ScrollBar * m_hbar;
	ScrollBar * m_vbar;
	bool m_bCanSelectIndividualCells;
	int m_iSelectedColumn;
	bool m_bShiftHeldDown;
	int m_iHeaderHeight;
	int m_iRowHeight;
	CUtlVector<int> m_SelectedItems;
	int m_LastItemSelected;
	int m_iTableStartX;
	int m_iTableStartY;
	Color m_LabelFgColor;
	Color m_SelectionFgColor;
	bool m_bAllowUserAddDeleteColumns;
	bool m_bDeleteImageListWhenDone;
	ImageList * m_pImageList;
	TextImage * m_pEmptyListText;
public:
	static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		PanelMessageMap *map = FindOrAddPanelMessageMap( "ListPanel" );
		MessageMapItem_t entry;
		entry.name = scriptname;
		entry.func = function;
		entry.numParams = paramCount;
		entry.firstParamType = (DataType_t)p1type;
		entry.firstParamName = p1name;
		entry.secondParamType = (DataType_t)p2type;
		entry.secondParamName = p2name;
		entry.nameSymbol = 0;
		entry.firstParamSymbol = 0;
		entry.secondParamSymbol = 0;
		map->entries.AddToTail( entry );
	}
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			PanelMessageMap *map = FindOrAddPanelMessageMap( "ListPanel" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Panel" );
		}
	}
	virtual inline PanelMessageMap *GetMessageMap();
	static const char *GetPanelClassName() { return "ListPanel"; }
	static const char *GetPanelBaseClassName() { return "Panel"; }
	ListPanel( Panel * arg1, const char * arg2 );
	virtual ~ListPanel(  );
	virtual void AddColumnHeader( int arg1, const char * arg2, const char * arg3, int arg4, int arg5, int arg6, int arg7 );
	virtual void AddColumnHeader( int arg1, const char * arg2, const char * arg3, int arg4, int arg5 );
	virtual void RemoveColumn( int arg1 );
	virtual int FindColumn( const char * arg1 );
	virtual void SetColumnHeaderHeight( int arg1 );
	virtual void SetColumnHeaderText( int arg1, const char * arg2 );
	virtual void SetColumnHeaderText( int arg1, wchar_t * arg2 );
	virtual void SetColumnHeaderImage( int arg1, int arg2 );
	virtual void SetColumnHeaderTooltip( int arg1, const char * arg2 );
	virtual int GetNumColumnHeaders(  ) const;
	virtual bool GetColumnHeaderText( int arg1, char * arg2, int arg3 );
	virtual void SetSortFunc( int arg1, SortFunc * arg2 );
	virtual void SetSortColumn( int arg1 );
	virtual void SortList(  );
	virtual void SetColumnSortable( int arg1, bool arg2 );
	virtual void SetColumnVisible( int arg1, bool arg2 );
	virtual void SetAllowUserModificationOfColumns( bool arg1 );
	virtual int AddItem( const KeyValues * arg1, unsigned int arg2, bool arg3, bool arg4 );
	virtual int GetItemCount(  );
	virtual int GetItem( const char * arg1 );
	virtual KeyValues * GetItem( int arg1 );
	virtual int GetItemCurrentRow( int arg1 );
	virtual int GetItemIDFromRow( int arg1 );
	virtual unsigned int GetItemUserData( int arg1 );
	virtual ListPanelItem * GetItemData( int arg1 );
	virtual void SetUserData( int arg1, unsigned int arg2 );
	virtual int GetItemIDFromUserData( unsigned int arg1 );
	virtual void ApplyItemChanges( int arg1 );
	virtual void RemoveItem( int arg1 );
	virtual void RereadAllItems(  );
	virtual void RemoveAll() { DeleteAllItems(); }
	virtual void DeleteAllItems(  );
	bool GetCellText( int arg1, int arg2, wchar_t * arg3, int arg4 );
	virtual IImage * GetCellImage( int arg1, int arg2 );
	virtual int FirstItem(  ) const;
	virtual int NextItem( int arg1 ) const;
	virtual int InvalidItemID(  ) const;
	virtual bool IsValidItemID( int arg1 );
	virtual void SetItemVisible( int arg1, bool arg2 );
	virtual void SetItemDisabled( int arg1, bool arg2 );
	virtual void SetFont( HFont arg1 );
	virtual void SetImageList( ImageList * arg1, bool arg2 );
	virtual int GetSelectedItemsCount(  );
	virtual int GetSelectedItem( int arg1 );
	virtual void ClearSelectedItems(  );
	virtual void AddSelectedItem( int arg1 );
	virtual void SetSingleSelectedItem( int arg1 );
	virtual int GetSelectedColumn(  );
	virtual void SetSelectIndividualCells( bool arg1 );
	void SetMultiSelectEnabled( bool arg1 );
	virtual void SetSelectedCell( int arg1, int arg2 );
	virtual bool GetCellAtPos( int arg1, int arg2, int & arg3, int & arg4 );
	virtual bool GetCellBounds( int arg1, int arg2, int & arg3, int & arg4, int & arg5, int & arg6 );
	void SaveSelectionState(  );
	void RestoreSelectionState(  );
	virtual void SetEmptyListText( const char * arg1 );
	virtual void SetEmptyListText( const wchar_t * arg1 );
	void ResetScrollBar(  );
	bool IsScrollbarVisible(  );
	void SetIgnoreDoubleClick( bool arg1 );
	void ScrollToItem( int arg1 );
protected:
	virtual Panel * GetCellRenderer( int arg1, int arg2 );
	virtual void OnMouseWheeled( int arg1 );
	virtual void OnSizeChanged( int arg1, int arg2 );
	virtual void PerformLayout(  );
	virtual void Paint(  );
	virtual void PaintBackground(  );
	virtual void ApplySchemeSettings( IScheme * arg1 );
	virtual void OnMousePressed( MouseCode arg1 );
	virtual void OnMouseDoublePressed( MouseCode arg1 );
	virtual void OnKeyCodeTyped( KeyCode arg1 );
	virtual void OnSliderMoved(  );
	virtual void OnColumnResized( int arg1, int arg2 );
	virtual void OnSetSortColumn( int arg1 );
	virtual void ResizeColumnToContents( int arg1 );
	virtual void OpenColumnChoiceMenu(  );
	virtual void OnToggleColumnVisible( int arg1 );
	virtual float GetRowsPerPage(  );
	virtual int GetStartItem(  );
	virtual void ApplyUserConfigSettings( KeyValues * arg1 );
	virtual void GetUserConfigSettings( KeyValues * arg1 );
	virtual bool HasUserConfigSettings(  );
private:
	void IndexItem( int arg1 );
	void ResortColumnRBTree( int arg1 );
	static bool RBTreeLessFunc( IndexItem_t & arg1, IndexItem_t & arg2 );
	void ResetColumnHeaderCommands(  );
};

}

#ifndef VGUI_LIST_PANEL_DEFER_INLINE_BODIES
#include "vgui_controls/ListPanelMessageMapInline.h"
#endif

#endif // VGUI_LISTPANEL_H
