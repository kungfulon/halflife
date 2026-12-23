#ifndef VGUI_SECTIONEDLISTPANEL_H
#define VGUI_SECTIONEDLISTPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "vgui_controls/PHandle.h"
#include "UtlVector.h"
#include "utllinkedlist.h"

namespace vgui2
{
class SectionedListPanel;
class CItemButton;
class CSectionHeader;
class ScrollBar;
class ImageList;
typedef bool (*SectionSortFunc_t)( SectionedListPanel *, int, int );

class SectionedListPanel : public Panel
{
	friend class CItemButton;
public:
	class SectionedListPanel_RegisterMap
	{
	public:
		SectionedListPanel_RegisterMap(  ) { SectionedListPanel::ChainToMap(); }
	};
	enum ColumnFlags_e
	{
		HEADER_IMAGE = 1,
		COLUMN_IMAGE = 2,
		COLUMN_BRIGHT = 4,
		COLUMN_CENTER = 8,
		COLUMN_RIGHT = 16,
	};
private:
	enum 
	{
		SCROLLBAR_SIZE = 18,
	};
	class PanelMessageFunc_OnSliderMoved
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnSliderMoved(  );
	};
	struct column_t
	{
	public:
		char m_szColumnName[32];
		wchar_t m_szColumnText[64];
		int m_iColumnFlags;
		int m_iWidth;
		HFont m_hFallbackFont;
	};
	struct section_t
	{
	public:
		int m_iID;
		bool m_bAlwaysVisible;
		CSectionHeader * m_pHeader;
		CUtlVector<vgui2::SectionedListPanel::column_t> m_Columns;
		SectionSortFunc_t m_pSortFunc;
	};
public:
	SectionedListPanel_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnSliderMoved m_OnSliderMoved_register;
	DHANDLE<vgui2::CItemButton> m_hSelectedItem;
	CUtlVector<vgui2::SectionedListPanel::section_t> m_Sections;
	CUtlLinkedList<vgui2::CItemButton*, int> m_Items;
	CUtlLinkedList<vgui2::CItemButton*, int> m_FreeItems;
	CUtlVector<vgui2::CItemButton*> m_SortedItems;
	PHandle m_hEditModePanel;
	int m_iEditModeItemID;
	int m_iEditModeColumn;
	int m_iScrollbarSize;
	int m_iContentHeight;
	int m_iLineSpacing;
	ScrollBar * m_pScrollBar;
	ImageList * m_pImageList;
	bool m_bDeleteImageListWhenDone;
	bool m_bSortNeeded;
	bool m_bVerticalScrollbarEnabled;
	int m_iLineSpacingOverride;
public:
	static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap(  )
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			PanelMessageMap *map = FindOrAddPanelMessageMap( "SectionedListPanel" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Panel" );
		}
	}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	SectionedListPanel( Panel * arg1, const char * arg2 );
	virtual ~SectionedListPanel(  );
	virtual void AddSection( int arg1, const char * arg2, SectionSortFunc_t arg3 );
	virtual void AddSection( int arg1, const wchar_t * arg2, SectionSortFunc_t arg3 );
	virtual void RemoveAllSections(  );
	virtual void SetSectionFgColor( int arg1, Color arg2 );
	virtual void SetSectionAlwaysVisible( int arg1, bool arg2 );
	virtual bool IsSectionVisible( int arg1 );
	virtual bool AddColumnToSection( int arg1, const char * arg2, const char * arg3, int arg4, int arg5, HFont arg6 );
	virtual bool AddColumnToSection( int arg1, const char * arg2, const wchar_t * arg3, int arg4, int arg5, HFont arg6 );
	virtual bool ModifyColumn( int arg1, const char * arg2, const wchar_t * arg3, int arg4 );
	virtual int AddItem( int arg1, const KeyValues * arg2 );
	virtual bool ModifyItem( int arg1, int arg2, const KeyValues * arg3 );
	virtual bool RemoveItem( int arg1 );
	virtual void RemoveAll(  );
	virtual void DeleteAllItems(  );
	virtual void SetItemFgColor( int arg1, Color arg2 );
	virtual int GetColumnCountBySection( int arg1 );
	virtual const char * GetColumnNameBySection( int arg1, int arg2 );
	virtual const wchar_t * GetColumnTextBySection( int arg1, int arg2 );
	virtual int GetColumnFlagsBySection( int arg1, int arg2 );
	virtual int GetColumnWidthBySection( int arg1, int arg2 );
	virtual HFont GetColumnFallbackFontBySection( int arg1, int arg2 );
	virtual int GetSelectedItem(  );
	virtual void SetSelectedItem( int arg1 );
	virtual KeyValues * GetItemData( int arg1 );
	virtual int GetItemSection( int arg1 );
	virtual void InvalidateItem( int arg1 );
	virtual bool IsItemIDValid( int arg1 );
	virtual int GetHighestItemID(  );
	virtual int GetItemCount(  );
	virtual int GetItemIDFromRow( int arg1 );
	virtual bool GetCellBounds( int arg1, int arg2, int & arg3, int & arg4, int & arg5, int & arg6 );
	virtual void EnterEditMode( int arg1, int arg2, Panel * arg3 );
	virtual void LeaveEditMode(  );
	virtual bool IsInEditMode(  );
	virtual void SetVerticalScrollbar( bool arg1 );
	virtual void GetContentSize( int & arg1, int & arg2 );
	virtual void SetImageList( ImageList * arg1, bool arg2 );
	virtual void ScrollToItem( int arg1 );
	virtual void SetProportional( bool arg1 );
	void OverrideLineSpacing( int arg1 );
protected:
	virtual void PerformLayout(  );
	virtual void ApplySchemeSettings( IScheme * arg1 );
	virtual void ApplySettings( KeyValues * arg1 );
	virtual void OnSizeChanged( int arg1, int arg2 );
	virtual void OnMouseWheeled( int arg1 );
	virtual void OnMousePressed( MouseCode arg1 );
	virtual void OnKeyCodeTyped( KeyCode arg1 );
	virtual void OnSetFocus(  );
private:
	virtual void OnSliderMoved(  );
	void AddSectionHelper( int arg1, CSectionHeader * arg2, SectionSortFunc_t arg3 );
	int GetSectionTall(  );
	void LayoutPanels( int & arg1 );
	int GetNewItemButton(  );
	int GetLineSpacing(  ) const;
	void SetSelectedItem( CItemButton * arg1 );
	int FindSectionIndexByID( int arg1 );
	void ReSortList(  );
};


inline void SectionedListPanel::PanelMessageFunc_OnSliderMoved::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		SectionedListPanel::AddToMap( "ScrollBarSliderMoved", (MessageFunc_t)&SectionedListPanel::OnSliderMoved,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline SectionedListPanel::PanelMessageFunc_OnSliderMoved::PanelMessageFunc_OnSliderMoved() { InitVar(); }

inline void SectionedListPanel::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "SectionedListPanel" );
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
inline const char *SectionedListPanel::GetPanelClassName() { return "SectionedListPanel"; }
inline const char *SectionedListPanel::GetPanelBaseClassName() { return "Panel"; }
inline void SectionedListPanel::RemoveAll() { DeleteAllItems(); }
}


#endif // VGUI_SECTIONEDLISTPANEL_H
