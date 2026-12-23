#include "vgui_controls/SectionedListPanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/ImageList.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include <string.h>
#include "../../common/stricmp.h"
#include <wchar.h>

namespace vgui2
{
class CSectionHeader : public Label
{
public:
	class CSectionHeader_RegisterMap
	{
	public:
		CSectionHeader_RegisterMap(  ) { CSectionHeader::ChainToMap(); }
	};
	CSectionHeader_RegisterMap m_RegisterClass;
public:
	static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		PanelMessageMap *map = FindOrAddPanelMessageMap( "CSectionHeader" );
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
	static void ChainToMap(  )
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			PanelMessageMap *map = FindOrAddPanelMessageMap( "CSectionHeader" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Label" );
		}
	}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "CSectionHeader" );
		return s_pMap;
	}
	static const char * GetPanelClassName() { return "CSectionHeader"; }
	static const char * GetPanelBaseClassName() { return "Label"; }
	CSectionHeader( SectionedListPanel *list, const char *name, int sectionID ) : Label( list, name, "" )
	{
		m_pListPanel = list;
		m_iSectionID = sectionID;
		Label::SetTextImageIndex( -1 );
		Label::SetProportionalScaleImages( false );
		Label::ClearImages();
		Panel::SetPaintBackgroundEnabled( false );
	}
	CSectionHeader( SectionedListPanel *list, const wchar_t *name, int sectionID ) : Label( list, "SectionHeader", "" )
	{
		Label::SetText( name );
		Panel::SetVisible( false );
		m_pListPanel = list;
		m_iSectionID = sectionID;
		Label::SetTextImageIndex( -1 );
		Label::ClearImages();
	}
	virtual void ApplySchemeSettings( IScheme *scheme )
	{
		Label::ApplySchemeSettings( scheme );
		SetFgColor( GetSchemeColor( "SectionTextColor", scheme ) );
		m_SectionDividerColor = GetSchemeColor( "SectionDividerColor", scheme );
		SetBgColor( GetSchemeColor( "BuddyListBgColor", GetBgColor(), scheme ) );
		SetFont( scheme->GetFontEx( "DefaultVerySmall", IsProportional(), IsHDProportional() ) );
	}
	virtual void Paint()
	{
		Label::Paint();
		int x, y, wide, tall;
		GetBounds( x, y, wide, tall );
		y = tall - 2;
		surface()->DrawSetColor( m_SectionDividerColor );
		surface()->DrawFilledRect( 1, y, GetWide() - 2, y + 1 );
	}
	void SetColor( Color color ) { m_SectionDividerColor = color; SetFgColor( color ); }
	virtual void PerformLayout()
	{
		Label::PerformLayout();
		int colCount = m_pListPanel->GetColumnCountBySection( m_iSectionID );
		if ( colCount != GetImageCount() )
		{
			for ( int i = 0; i < colCount; ++i )
			{
				int columnFlags = m_pListPanel->GetColumnFlagsBySection( m_iSectionID, i );
				IImage *image = NULL;
				if ( !( columnFlags & SectionedListPanel::HEADER_IMAGE ) )
				{
					TextImage *textImage = new TextImage( "" );
					textImage->SetFont( GetFont() );
					HFont fallback = m_pListPanel->GetColumnFallbackFontBySection( m_iSectionID, i );
					if ( fallback ) textImage->SetUseFallbackFont( true, fallback );
					textImage->SetColor( GetFgColor() );
					image = textImage;
				}
				SetImageAtIndex( i, image, 0 );
			}
		}
		for ( int repeat = 0; repeat < 2; ++repeat )
		{
			int xpos = 0;
			for ( int i = 0; i < colCount; ++i )
			{
				int columnFlags = m_pListPanel->GetColumnFlagsBySection( m_iSectionID, i );
				int columnWidth = m_pListPanel->GetColumnWidthBySection( m_iSectionID, i );
				int maxWidth = columnWidth;
				IImage *image = GetImageAtIndex( i );
				if ( !image ) { xpos += columnWidth; continue; }
				int contentWide;
				int wide, tall;
				image->GetContentSize( wide, tall );
				contentWide = wide;
				if ( !( columnFlags & SectionedListPanel::COLUMN_RIGHT ) )
				{
					for ( int j = i + 1; j < colCount; ++j )
					{
						int iwide = 0, itall = 0;
						if ( GetImageAtIndex( j ) ) GetImageAtIndex( j )->GetContentSize( iwide, itall );
						if ( !iwide ) maxWidth += m_pListPanel->GetColumnWidthBySection( m_iSectionID, j );
					}
				}
				if ( maxWidth >= 0 ) wide = maxWidth;
				if ( columnFlags & SectionedListPanel::COLUMN_CENTER )
				{
					int offSet = wide / 2 - contentWide / 2;
					SetImageBounds( i, xpos + offSet, wide - contentWide - 2 );
				}
				else if ( columnFlags & SectionedListPanel::COLUMN_RIGHT ) SetImageBounds( i, xpos + wide - contentWide, contentWide - 2 );
				else SetImageBounds( i, xpos, wide - 2 );
				xpos += columnWidth;
				if ( !( columnFlags & SectionedListPanel::HEADER_IMAGE ) )
				{
					TextImage *textImage = (TextImage *)image;
					textImage->SetText( m_pListPanel->GetColumnTextBySection( m_iSectionID, i ) );
					textImage->ResizeImageToContentMaxWidth( maxWidth );
				}
			}
		}
	}
private:
	int m_iSectionID;
	Color m_SectionDividerColor;
	SectionedListPanel * m_pListPanel;
};

class CItemButton : public Label
{
public:
	class CItemButton_RegisterMap
	{
	public:
		CItemButton_RegisterMap(  ) { CItemButton::ChainToMap(); }
	};
	CItemButton_RegisterMap m_RegisterClass;
public:
	static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		PanelMessageMap *map = FindOrAddPanelMessageMap( "CItemButton" );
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
	static void ChainToMap(  )
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			PanelMessageMap *map = FindOrAddPanelMessageMap( "CItemButton" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Label" );
		}
	}
	virtual PanelMessageMap *GetMessageMap()
	{
		static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "CItemButton" );
		return s_pMap;
	}
	static const char * GetPanelClassName() { return "CItemButton"; }
	static const char * GetPanelBaseClassName() { return "Label"; }
	CItemButton( SectionedListPanel *list, int id ) : Label( list, NULL, "< item >" )
	{
		m_pListPanel = list;
		m_pData = NULL;
		m_iID = id;
		Label::SetProportionalScaleImages( false );
		Clear();
	}
	virtual ~CItemButton()
	{
		if ( m_pData ) m_pData->deleteThis();
		SetSectionID( -1 );
	}
	void Clear()
	{
		m_bSelected = false;
		m_bOverrideColors = false;
		m_iSectionID = -1;
		SetPaintBackgroundEnabled( false );
		SetTextImageIndex( -1 );
		ClearImages();
	}
	int GetID() { return m_iID; }
	void SetID( int id ) { m_iID = id; }
	int GetSectionID() { return m_iSectionID; }
	void SetSectionID( int sectionID )
	{
		if ( m_iSectionID != sectionID )
		{
			ClearImages();
			for ( int i = 0; i < m_TextImages.Count(); ++i ) delete m_TextImages[i];
			m_TextImages.RemoveAll();
			InvalidateLayout( false, false );
		}
		m_iSectionID = sectionID;
	}
	void SetData( const KeyValues *data )
	{
		if ( m_pData ) m_pData->deleteThis();
		m_pData = data->MakeCopy();
		InvalidateLayout( false, false );
	}
	KeyValues *GetData() { return m_pData; }
	virtual void PerformLayout()
	{
		int colCount = m_pListPanel->GetColumnCountBySection( m_iSectionID );
		if ( !m_pData || colCount <= 0 ) SetText( "< unset >" );
		else
		{
			if ( colCount != GetImageCount() )
			{
				for ( int i = 0; i < colCount; ++i )
				{
					int columnFlags = m_pListPanel->GetColumnFlagsBySection( m_iSectionID, i );
					if ( !( columnFlags & SectionedListPanel::COLUMN_IMAGE ) )
					{
						TextImage *image = new TextImage( "" );
						m_TextImages.AddToTail( image );
						image->SetFont( GetFont() );
						HFont fallback = m_pListPanel->GetColumnFallbackFontBySection( m_iSectionID, i );
						if ( fallback ) image->SetUseFallbackFont( true, fallback );
						SetImageAtIndex( i, image, 0 );
					}
				}
				for ( int i = GetImageCount(); i < colCount; ++i ) AddImage( NULL, 0 );
			}
			int xpos = 0;
			for ( int i = 0; i < colCount; ++i )
			{
				const char *keyname = m_pListPanel->GetColumnNameBySection( m_iSectionID, i );
				int columnFlags = m_pListPanel->GetColumnFlagsBySection( m_iSectionID, i );
				int maxWidth = m_pListPanel->GetColumnWidthBySection( m_iSectionID, i );
				IImage *image = NULL;
				if ( columnFlags & SectionedListPanel::COLUMN_IMAGE )
				{
					if ( m_pListPanel->m_pImageList )
					{
						int imageIndex = m_pData->GetInt( keyname, 0 );
						if ( m_pListPanel->m_pImageList->IsValidIndex( imageIndex ) )
						{
							image = m_pListPanel->m_pImageList->GetImage( imageIndex );
							SetImageAtIndex( i, image, 0 );
						}
					}
				}
				else
				{
					TextImage *textImage = (TextImage *)GetImageAtIndex( i );
					image = textImage;
					if ( textImage )
					{
						textImage->SetText( m_pData->GetString( keyname, "" ) );
						textImage->ResizeImageToContentMaxWidth( maxWidth );
						VPANEL focus = input()->GetFocus();
						if ( !m_bOverrideColors )
						{
							if ( m_bSelected && ( HasFocus() || ( focus && ipanel()->HasParent( focus, GetVParent() ) ) ) ) textImage->SetColor( m_ArmedFgColor2 );
							else if ( columnFlags & SectionedListPanel::COLUMN_BRIGHT ) textImage->SetColor( m_ArmedFgColor1 );
							else textImage->SetColor( m_FgColor2 );
						}
						else
						{
							if ( m_bSelected && ( HasFocus() || ( focus && ipanel()->HasParent( focus, GetVParent() ) ) ) ) textImage->SetColor( m_ArmedFgColor2 );
							else textImage->SetColor( GetFgColor() );
						}
					}
				}
				int imageWide = 0, tall = 0;
				if ( image ) image->GetContentSize( imageWide, tall );
				int wide = maxWidth;
				if ( wide < 0 ) wide = imageWide;
				if ( !i && !( columnFlags & SectionedListPanel::COLUMN_IMAGE ) ) SetImageBounds( 0, xpos + 6, wide - 8 );
				else if ( columnFlags & SectionedListPanel::COLUMN_CENTER )
				{
					int offSet = wide / 2 - imageWide / 2;
					SetImageBounds( i, xpos + offSet, wide - offSet - 2 );
				}
				else if ( columnFlags & SectionedListPanel::COLUMN_RIGHT ) SetImageBounds( i, xpos + wide - imageWide, wide - 2 );
				else SetImageBounds( i, xpos, wide - 2 );
				xpos += wide;
			}
		}
		Label::PerformLayout();
	}
	virtual void ApplySchemeSettings( IScheme *scheme )
	{
		Label::ApplySchemeSettings( scheme );
		m_ArmedFgColor1 = GetSchemeColor( "BuddyButton/ArmedFgColor1", scheme );
		m_ArmedFgColor2 = GetSchemeColor( "BuddyButton/ArmedFgColor2", scheme );
		m_ArmedBgColor = GetSchemeColor( "BuddyButton/ArmedBgColor", scheme );
		m_FgColor1 = GetSchemeColor( "BuddyButton/FgColor1", scheme );
		m_FgColor2 = GetSchemeColor( "BuddyButton/FgColor2", scheme );
		m_BgColor = GetSchemeColor( "BuddyListBgColor", GetBgColor(), scheme );
		m_SelectionBG2Color = GetSchemeColor( "SelectionBG2", scheme );
	}
	virtual void PaintBackground()
	{
		int wide, tall;
		GetSize( wide, tall );
		if ( !m_bSelected || m_pListPanel->IsInEditMode() ) surface()->DrawSetColor( GetBgColor() );
		else
		{
			VPANEL focus = input()->GetFocus();
			if ( HasFocus() || ( focus && ipanel()->HasParent( focus, GetVParent() ) ) ) surface()->DrawSetColor( m_ArmedBgColor );
			else surface()->DrawSetColor( m_SelectionBG2Color );
		}
		surface()->DrawFilledRect( 0, 0, wide, tall );
	}
	virtual void OnMousePressed( MouseCode code )
	{
		if ( code == MOUSE_LEFT )
		{
			m_pListPanel->PostActionSignal( new KeyValues( "ItemLeftClick", "itemID", m_iID ) );
		}
		if ( code == MOUSE_RIGHT )
		{
			KeyValues *msg = new KeyValues( "ItemContextMenu", "itemID", m_iID );
			msg->SetPtr( "SubPanel", this );
			m_pListPanel->PostActionSignal( msg );
		}
		m_pListPanel->SetSelectedItem( this );
	}
	void SetSelected( bool selected )
	{
		if ( selected == m_bSelected ) return;
		if ( selected ) RequestFocus( 0 );
		m_bSelected = selected;
		SetPaintBackgroundEnabled( selected );
		InvalidateLayout( false, false );
		Repaint();
	}
	bool IsSelected() { return m_bSelected; }
	virtual void OnSetFocus() { InvalidateLayout( false, false ); Panel::OnSetFocus(); }
	virtual void OnKillFocus() { InvalidateLayout( false, false ); Panel::OnSetFocus(); }
	virtual void OnMouseDoublePressed( MouseCode code )
	{
		if ( code == MOUSE_LEFT )
		{
			m_pListPanel->PostActionSignal( new KeyValues( "ItemDoubleLeftClick", "itemID", m_iID ) );
			m_pListPanel->OnKeyCodeTyped( KEY_ENTER );
		}
		else OnMousePressed( code );
		m_pListPanel->SetSelectedItem( this );
	}
	void GetCellBounds( int column, int &xpos, int &columnWide )
	{
		xpos = 0;
		columnWide = 0;
		int colCount = m_pListPanel->GetColumnCountBySection( m_iSectionID );
		for ( int i = 0; i < colCount; ++i )
		{
			int maxWidth = m_pListPanel->GetColumnWidthBySection( m_iSectionID, i );
			IImage *image = GetImageAtIndex( i );
			if ( !image ) continue;
			int wide, tall;
			image->GetContentSize( wide, tall );
			if ( maxWidth >= 0 ) wide = maxWidth;
			if ( column == i ) { columnWide = wide; return; }
			xpos += wide;
		}
	}
	virtual void SetOverrideColors( bool state ) { m_bOverrideColors = state; }
private:
	SectionedListPanel * m_pListPanel;
	int m_iID;
	int m_iSectionID;
	KeyValues * m_pData;
	Color m_FgColor1;
	Color m_FgColor2;
	Color m_BgColor;
	Color m_ArmedFgColor1;
	Color m_ArmedFgColor2;
	Color m_ArmedBgColor;
	Color m_SelectionBG2Color;
	CUtlVector<vgui2::TextImage*> m_TextImages;
	bool m_bSelected;
	bool m_bOverrideColors;
};



SectionedListPanel::~SectionedListPanel() {}

void SectionedListPanel::ReSortList()
{
	m_SortedItems.RemoveAll();
	int sectionStart = 0;
	for ( int sectionIndex = 0; sectionIndex < m_Sections.Count(); ++sectionIndex )
	{
		sectionStart = m_SortedItems.Count();
		section_t &section = m_Sections[sectionIndex];
		for ( int i = m_Items.Head(); i != m_Items.InvalidIndex(); i = m_Items.Next( i ) )
		{
			if ( m_Sections[sectionIndex].m_iID == m_Items[i]->GetSectionID() )
			{
				if ( section.m_pSortFunc )
				{
					int insertionPoint = sectionStart;
					for ( ; insertionPoint < m_SortedItems.Count(); ++insertionPoint )
					{
						if ( section.m_pSortFunc( this, i, m_SortedItems[insertionPoint]->GetID() ) ) break;
					}
					m_SortedItems.InsertBefore( insertionPoint, m_Items[i] );
				}
				else m_SortedItems.AddToTail( m_Items[i] );
			}
		}
	}
}

SectionedListPanel::SectionedListPanel( Panel *parent, const char *name ) : Panel( parent, name ), m_Items( 0, 0 ), m_FreeItems( 0, 0 )
{
	m_pScrollBar = new ScrollBar( this, "SectionedScrollBar", true );
	m_pScrollBar->Panel::SetVisible( false );
	m_pScrollBar->AddActionSignalTarget( this );
	m_iEditModeItemID = 0;
	m_iEditModeColumn = 0;
	m_bSortNeeded = false;
	m_bVerticalScrollbarEnabled = true;
	m_iLineSpacing = 20;
	m_iLineSpacingOverride = 0;
	m_pImageList = NULL;
	m_bDeleteImageListWhenDone = false;
	if ( Panel::IsProportional() )
	{
		int width, height;
		int sw, sh;
		GetProportionalBase( width, height );
		surface()->GetScreenSize( sw, sh );
		m_iScrollbarSize = (int)( (float)sw / (float)width * 18.0f );
	}
	else m_iScrollbarSize = 18;
}

void SectionedListPanel::PerformLayout()
{
	if ( m_bSortNeeded ) { ReSortList(); m_bSortNeeded = false; }
	Panel::PerformLayout();
	LayoutPanels( m_iContentHeight );
	int x, y, wide, tall;
	GetBounds( x, y, wide, tall );
	if ( m_iContentHeight > tall && m_bVerticalScrollbarEnabled )
	{
		m_pScrollBar->SetVisible( true );
		m_pScrollBar->MoveToFront();
		m_pScrollBar->Panel::SetPos( wide - m_iScrollbarSize - 2, 0 );
		m_pScrollBar->Panel::SetSize( m_iScrollbarSize, tall - 2 );
		m_pScrollBar->SetRangeWindow( tall );
		m_pScrollBar->SetRange( 0, m_iContentHeight );
		m_pScrollBar->InvalidateLayout( false, false );
		m_pScrollBar->Repaint();
		LayoutPanels( m_iContentHeight );
	}
	else
	{
		m_pScrollBar->SetValue( 0 );
		m_pScrollBar->SetVisible( false );
	}
}

void SectionedListPanel::LayoutPanels( int &contentTall )
{
	int tall = GetSectionTall();
	int x = 5;
	int wide = GetWide() - 10;
	int y = 5;
	int iStart, iEnd;
	if ( m_pScrollBar->IsVisible() )
	{
		y -= m_pScrollBar->GetValue();
		wide -= m_pScrollBar->GetWide();
	}
	for ( int sectionIndex = 0; sectionIndex < m_Sections.Count(); ++sectionIndex )
	{
		section_t &section = m_Sections[sectionIndex];
		iStart = -1;
		iEnd = -1;
		for ( int i = 0; i < m_SortedItems.Count(); ++i )
		{
			if ( m_SortedItems[i]->GetSectionID() == section.m_iID )
			{
				iEnd = i;
				if ( iStart == -1 ) iStart = i;
			}
		}
		if ( iStart == -1 && !section.m_bAlwaysVisible )
		{
			section.m_pHeader->SetVisible( false );
			continue;
		}
		section.m_pHeader->Panel::SetBounds( x, y, wide, tall );
		section.m_pHeader->SetVisible( true );
		y += tall;
		if ( iStart != -1 || !section.m_bAlwaysVisible )
		{
			for ( int i = iStart; i <= iEnd; ++i )
			{
				CItemButton *item = m_SortedItems[i];
				item->Panel::SetBounds( x, y, wide, GetLineSpacing() );
				if ( m_hEditModePanel.Get() && m_iEditModeItemID == item->GetID() )
				{
					int cx, cwide;
					item->GetCellBounds( 1, cx, cwide );
					m_hEditModePanel->SetBounds( cx, y, cwide, tall );
				}
				y += GetLineSpacing();
			}
		}
		y += 8;
	}
	contentTall = y;
	if ( m_pScrollBar->IsVisible() ) contentTall += m_pScrollBar->GetValue();
}

void SectionedListPanel::ScrollToItem( int iItem )
{
	int tall = GetSectionTall();
	int itemX, itemY;
	int nCurrentValue = m_pScrollBar->GetValue();
	m_Items[iItem]->GetPos( itemX, itemY );
	itemY += nCurrentValue;
	int cx, cy, cwide, ctall;
	GetBounds( cx, cy, cwide, ctall );
	if ( m_iContentHeight > ctall )
	{
		if ( nCurrentValue > itemY ) m_pScrollBar->SetValue( itemY );
		else if ( itemY > ctall + nCurrentValue - tall ) m_pScrollBar->SetValue( itemY - ctall + tall );
	}
	else
	{
		m_pScrollBar->SetValue( 0 );
	}
	Repaint();
}

void SectionedListPanel::ApplySchemeSettings( IScheme *scheme )
{
	Panel::ApplySchemeSettings( scheme );
	SetBgColor( GetSchemeColor( "BuddyListBgColor", GetBgColor(), scheme ) );
	SetBorder( scheme->GetBorder( "ButtonDepressedBorder" ) );
}

void SectionedListPanel::ApplySettings( KeyValues *settings )
{
	Panel::ApplySettings( settings );
	m_iLineSpacing = settings->GetInt( "linespacing", 0 );
	if ( !m_iLineSpacing ) m_iLineSpacing = 20;
	if ( IsProportional() ) m_iLineSpacing = GetProportionalScaledValue( m_iLineSpacing );
}

void SectionedListPanel::SetProportional( bool state )
{
	Panel::SetProportional( state );
	for ( int i = 0; i < m_Sections.Count(); ++i ) m_Sections[i].m_pHeader->SetProportional( state );
	for ( int i = m_Items.Head(); i != m_Items.InvalidIndex(); i = m_Items.Next( i ) ) m_Items[i]->SetProportional( state );
}

void SectionedListPanel::SetVerticalScrollbar( bool state ) { m_bVerticalScrollbarEnabled = state; }

void SectionedListPanel::AddSection( int sectionID, const char *name, SectionSortFunc_t sortFunc )
{
	CSectionHeader *header = SETUP_PANEL( new CSectionHeader( this, name, sectionID ) );
	AddSectionHelper( sectionID, header, sortFunc );
}

void SectionedListPanel::AddSection( int sectionID, const wchar_t *name, SectionSortFunc_t sortFunc )
{
	CSectionHeader *header = SETUP_PANEL( new CSectionHeader( this, name, sectionID ) );
	AddSectionHelper( sectionID, header, sortFunc );
}

void SectionedListPanel::AddSectionHelper( int sectionID, CSectionHeader *header, SectionSortFunc_t sortFunc )
{
	int index = m_Sections.AddToTail();
	m_Sections[index].m_iID = sectionID;
	m_Sections[index].m_pHeader = header;
	m_Sections[index].m_pSortFunc = sortFunc;
	m_Sections[index].m_bAlwaysVisible = false;
}

void SectionedListPanel::RemoveAllSections()
{
	for ( int i = 0; i < m_Sections.Count(); ++i )
	{
		if ( !m_Sections.IsValidIndex( i ) ) continue;
		m_Sections[i].m_pHeader->SetVisible( false );
		m_Sections[i].m_pHeader->MarkForDeletion();
	}
	m_Sections.RemoveAll();
	m_Sections.Purge();
	m_SortedItems.RemoveAll();
	InvalidateLayout( false, false );
	ReSortList();
}

bool SectionedListPanel::AddColumnToSection( int sectionID, const char *columnName, const char *columnText, int columnFlags, int width, HFont fallbackFont )
{
	wchar_t wtext[64];
	wchar_t *pwtext = localize()->Find( columnText );
	if ( !pwtext )
	{
		localize()->ConvertANSIToUnicode( columnText, wtext, sizeof( wtext ) );
		pwtext = wtext;
	}
	return AddColumnToSection( sectionID, columnName, pwtext, columnFlags, width, fallbackFont );
}

bool SectionedListPanel::AddColumnToSection( int sectionID, const char *columnName, const wchar_t *columnText, int columnFlags, int width, HFont fallbackFont )
{
	int index = FindSectionIndexByID( sectionID );
	if ( index < 0 ) return false;
	section_t &section = m_Sections[index];
	column_t &column = section.m_Columns[section.m_Columns.AddToTail()];
	strncpy( column.m_szColumnName, columnName, sizeof( column.m_szColumnName ) );
	column.m_szColumnName[31] = 0;
	wcsncpy( column.m_szColumnText, columnText, 64 );
	column.m_szColumnText[63] = 0;
	column.m_iColumnFlags = columnFlags;
	column.m_iWidth = width;
	column.m_hFallbackFont = fallbackFont;
	return true;
}

bool SectionedListPanel::ModifyColumn( int sectionID, const char *columnName, const wchar_t *columnText, int width )
{
	int index = FindSectionIndexByID( sectionID );
	if ( index < 0 ) return false;
	section_t &section = m_Sections[index];
	int columnIndex;
	for ( columnIndex = 0; columnIndex < section.m_Columns.Count(); ++columnIndex )
	{
		if ( !stricmp( section.m_Columns[columnIndex].m_szColumnName, columnName ) ) break;
	}
	if ( !section.m_Columns.IsValidIndex( columnIndex ) ) return false;
	column_t &column = section.m_Columns[columnIndex];
	if ( !columnText && column.m_iWidth == width ) return true;
	if ( width >= 0 ) column.m_iWidth = width;
	if ( columnText )
	{
		wcsncpy( column.m_szColumnText, columnText, 64 );
		column.m_szColumnText[63] = 0;
	}
	section.m_pHeader->InvalidateLayout( false, false );
	return true;
}

int SectionedListPanel::AddItem( int sectionID, const KeyValues *data )
{
	int itemID = GetNewItemButton();
	ModifyItem( itemID, sectionID, data );
	m_SortedItems.AddToTail( m_Items[itemID] );
	m_bSortNeeded = true;
	return itemID;
}

bool SectionedListPanel::ModifyItem( int itemID, int sectionID, const KeyValues *data )
{
	if ( !m_Items.IsValidIndex( itemID ) ) return false;
	InvalidateLayout( false, false );
	m_Items[itemID]->SetSectionID( sectionID );
	m_Items[itemID]->SetData( data );
	m_Items[itemID]->InvalidateLayout( false, false );
	m_bSortNeeded = true;
	return true;
}

void SectionedListPanel::SetItemFgColor( int itemID, Color color )
{
	if ( !m_Items.IsValidIndex( itemID ) ) return;
	m_Items[itemID]->SetFgColor( color );
	m_Items[itemID]->SetOverrideColors( true );
	m_Items[itemID]->InvalidateLayout( false, false );
}

void SectionedListPanel::SetSectionFgColor( int sectionID, Color color )
{
	if ( m_Sections.IsValidIndex( sectionID ) ) m_Sections[sectionID].m_pHeader->SetColor( color );
}

void SectionedListPanel::SetSectionAlwaysVisible( int sectionID, bool visible )
{
	if ( m_Sections.IsValidIndex( sectionID ) ) m_Sections[sectionID].m_bAlwaysVisible = visible;
}

bool SectionedListPanel::RemoveItem( int itemID )
{
	if ( !m_Items.IsValidIndex( itemID ) ) return false;
	m_SortedItems.FindAndRemove( m_Items[itemID] );
	m_bSortNeeded = true;
	m_Items[itemID]->MarkForDeletion();
	m_Items.Remove( itemID );
	InvalidateLayout( false, false );
	return true;
}

int SectionedListPanel::GetColumnCountBySection( int sectionID )
{
	int index = FindSectionIndexByID( sectionID );
	return index < 0 ? 0 : m_Sections[index].m_Columns.Size();
}

const char *SectionedListPanel::GetColumnNameBySection( int sectionID, int columnIndex )
{
	int index = FindSectionIndexByID( sectionID );
	if ( index < 0 || columnIndex >= m_Sections[index].m_Columns.Count() ) return NULL;
	return m_Sections[index].m_Columns[columnIndex].m_szColumnName;
}

const wchar_t *SectionedListPanel::GetColumnTextBySection( int sectionID, int columnIndex )
{
	int index = FindSectionIndexByID( sectionID );
	if ( index < 0 || columnIndex >= m_Sections[index].m_Columns.Count() ) return NULL;
	return m_Sections[index].m_Columns[columnIndex].m_szColumnText;
}

int SectionedListPanel::GetColumnFlagsBySection( int sectionID, int columnIndex )
{
	int index = FindSectionIndexByID( sectionID );
	if ( index >= 0 )
	{
		if ( columnIndex < m_Sections[index].m_Columns.Count() )
		{
			return m_Sections[index].m_Columns[columnIndex].m_iColumnFlags;
		}
	}
	return 0;
}
int SectionedListPanel::GetColumnWidthBySection( int sectionID, int columnIndex )
{
	int index = FindSectionIndexByID( sectionID );
	if ( index >= 0 )
	{
		if ( columnIndex < m_Sections[index].m_Columns.Count() )
		{
			return m_Sections[index].m_Columns[columnIndex].m_iWidth;
		}
	}
	return 0;
}
int SectionedListPanel::FindSectionIndexByID( int sectionID )
{
	for ( int i = 0; i < m_Sections.Count(); ++i ) if ( m_Sections[i].m_iID == sectionID ) return i;
	return -1;
}

void SectionedListPanel::OnSliderMoved() { InvalidateLayout( false, false ); Repaint(); }

void SectionedListPanel::OnMouseWheeled( int delta )
{
	if ( m_hEditModePanel.Get() )
	{
		Panel::CallParentFunction( new KeyValues( "MouseWheeled", "delta", delta ) );
		return;
	}
	int val = m_pScrollBar->GetValue() - 60 * delta;
	m_pScrollBar->SetValue( val );
}

void SectionedListPanel::OnSizeChanged( int wide, int tall )
{
	Panel::OnSizeChanged( wide, tall );
	m_pScrollBar->SetValue( 0 );
	InvalidateLayout( false, false );
	Repaint();
}

void SectionedListPanel::OnMousePressed( MouseCode code ) { SetSelectedItem( (CItemButton *)NULL ); }

void SectionedListPanel::OnKeyCodeTyped( KeyCode code )
{
	if ( m_hEditModePanel.Get() )
	{
		// Pass edit keys up to the parent.

		Panel::CallParentFunction( new KeyValues( "KeyCodeTyped", "code", (int)code ) );
		return;
	}

	int buttonTall = GetSectionTall();

	if ( code == KEY_DOWN )
	{
		int itemID = GetSelectedItem();

		// Skip the search in an empty list.
		if ( !m_SortedItems.Count() )
			return;

		int i;
		for ( i = 0; i < m_SortedItems.Count(); i++ )
		{
			if ( m_SortedItems[i]->GetID() == itemID )
			{
				break;
			}
		}

		// Stop at the last item.
		if ( i == m_SortedItems.Count() - 1 )
			return;

		int newItemID = m_SortedItems[i + 1]->GetID();
		SetSelectedItem( m_Items[newItemID] );
		ScrollToItem( newItemID );
	}

	else if ( code == KEY_UP )
	{
		int itemID = GetSelectedItem();

		// Skip the search in an empty list.
		if ( !m_SortedItems.Count() )
			return;

		int i;
		for ( i = 0; i < m_SortedItems.Count(); i++ )
		{
			if ( m_SortedItems[i]->GetID() == itemID )
			{
				break;
			}
		}

		// Stop at the first item.
		if ( i == 0 )
			return;

		int newItemID = m_SortedItems[i - 1]->GetID();
		SetSelectedItem( m_Items[newItemID] );
		ScrollToItem( newItemID );
	}

	else if ( code == KEY_PAGEDOWN )
	{
		// Calculate how many rows will fit in one page.
		int cx, cy, cwide, ctall;
		GetBounds( cx, cy, cwide, ctall );

		int rowsperpage = ctall / buttonTall;

		int itemID = GetSelectedItem();
		int lastValidItem = itemID;
		int secID = m_Items[itemID]->GetSectionID();
		int i = 0;
		int row = m_SortedItems.Find( m_Items[itemID] );

		while ( i < rowsperpage )
		{
			if ( m_SortedItems.IsValidIndex( ++row ) )
			{
				itemID = m_SortedItems[row]->GetID();
				lastValidItem = itemID;
				i++;

				// Count the section header as well.
				if ( secID != m_Items[itemID]->GetSectionID() )
				{
					i++;
					secID = m_Items[itemID]->GetSectionID();
				}
			}
			else
			{
				break;
			}
		}

		SetSelectedItem( m_Items[lastValidItem] );
		ScrollToItem( lastValidItem );
	}
	else if ( code == KEY_PAGEUP )
	{
		// Calculate how many rows will fit in one page.
		int cx, cy, cwide, ctall;
		GetBounds( cx, cy, cwide, ctall );
		int rowsperpage = ctall / buttonTall;

		int itemID = GetSelectedItem();
		int lastValidItem = itemID;
		int secID = m_Items[itemID]->GetSectionID();
		int i = 0;
		int row = m_SortedItems.Find( m_Items[itemID] );
		while ( i < rowsperpage )
		{
			if ( m_SortedItems.IsValidIndex( --row ) )
			{
				itemID = m_SortedItems[row]->GetID();
				lastValidItem = itemID;
				i++;

				// Count the section header as well.
				if ( secID != m_Items[itemID]->GetSectionID() )
				{
					i++;
					secID = m_Items[itemID]->GetSectionID();
				}
			}
			else
			{
				SetSelectedItem( m_Items[lastValidItem] );
				m_pScrollBar->SetValue( 0 );
				return;
			}
		}
		SetSelectedItem( m_Items[lastValidItem] );
		ScrollToItem( lastValidItem );
	}
	else if ( code == KEY_LEFT || code == KEY_RIGHT )
	{
	}
	else
	{
		Panel::OnKeyCodeTyped( code );
	}
}

void SectionedListPanel::DeleteAllItems()
{
	for ( int i = m_Items.Head(); i != m_Items.InvalidIndex(); i = m_Items.Next( i ) )
	{
		m_Items[i]->SetVisible( false );
		m_Items[i]->Clear();
		int index = m_FreeItems.AddToTail();
		m_FreeItems[index] = m_Items[i];
	}
	m_Items.RemoveAll();
	m_SortedItems.RemoveAll();
	m_hSelectedItem.Set( NULL );
	InvalidateLayout( false, false );
	m_bSortNeeded = true;
}

void SectionedListPanel::SetSelectedItem( CItemButton *item )
{
	if ( item == m_hSelectedItem.Get() ) return;
	if ( m_hSelectedItem.Get() ) m_hSelectedItem.Get()->SetSelected( false );
	m_hSelectedItem.Set( item );
	if ( m_hSelectedItem.Get() ) m_hSelectedItem.Get()->SetSelected( true );
	Repaint();
	PostActionSignal( new KeyValues( "ItemSelected", "itemID", m_hSelectedItem.Get() ? m_hSelectedItem.Get()->GetID() : -1 ) );
}

int SectionedListPanel::GetSelectedItem()
{
	return m_hSelectedItem.Get() ? m_hSelectedItem->GetID() : -1;
}

void SectionedListPanel::SetSelectedItem( int itemID )
{
	if ( m_Items.IsValidIndex( itemID ) ) SetSelectedItem( m_Items[itemID] );
}

KeyValues *SectionedListPanel::GetItemData( int itemID ) { return m_Items.IsValidIndex( itemID ) ? m_Items[itemID]->GetData() : NULL; }

int SectionedListPanel::GetItemSection( int itemID ) { return m_Items.IsValidIndex( itemID ) ? m_Items[itemID]->GetSectionID() : -1; }

bool SectionedListPanel::IsItemIDValid( int itemID ) { return m_Items.IsValidIndex( itemID ); }

int SectionedListPanel::GetHighestItemID() { return m_Items.MaxElementIndex(); }

int SectionedListPanel::GetItemCount() { return m_SortedItems.Count(); }

int SectionedListPanel::GetItemIDFromRow( int row )
{
	if ( !m_SortedItems.IsValidIndex( row ) ) return -1;
	return m_SortedItems[row]->GetID();
}

bool SectionedListPanel::GetCellBounds( int itemID, int column, int &x, int &y, int &wide, int &tall )
{
	x = y = wide = tall = 0;
	if ( !IsItemIDValid( itemID ) ) return false;
	CItemButton *item = m_Items[itemID];
	if ( !item->IsVisible() ) return false;
	item->GetBounds( x, y, wide, tall );
	item->GetCellBounds( column, x, wide );
	return true;
}

void SectionedListPanel::InvalidateItem( int itemID )
{
	if ( !IsItemIDValid( itemID ) ) return;
	m_Items[itemID]->InvalidateLayout( false, false );
	m_Items[itemID]->Repaint();
}

void SectionedListPanel::EnterEditMode( int itemID, int column, Panel *editPanel )
{
	m_hEditModePanel = editPanel;
	m_iEditModeItemID = itemID;
	m_iEditModeColumn = column;
	editPanel->SetParent( this );
	editPanel->SetVisible( true );
	editPanel->RequestFocus( 0 );
	editPanel->MoveToFront();
	InvalidateLayout( false, false );
}

void SectionedListPanel::LeaveEditMode()
{
	if ( m_hEditModePanel.Get() )
	{
		InvalidateItem( m_iEditModeItemID );
		m_hEditModePanel.Get()->SetVisible( false );
		m_hEditModePanel.Get()->SetParent( (Panel *)NULL );
		m_hEditModePanel = (Panel *)NULL;
	}
}

bool SectionedListPanel::IsInEditMode() { return m_hEditModePanel.Get() != NULL; }

void SectionedListPanel::SetImageList( ImageList *images, bool deleteWhenDone )
{
	m_bDeleteImageListWhenDone = deleteWhenDone;
	m_pImageList = images;
}

void SectionedListPanel::OnSetFocus()
{
	if ( m_hSelectedItem.Get() ) m_hSelectedItem.Get()->RequestFocus( 0 );
	else Panel::OnSetFocus();
}

int SectionedListPanel::GetSectionTall()
{
	if ( m_Sections.Count() )
	{
		HFont font = m_Sections[0].m_pHeader->GetFont();
		if ( font )
		{
			return surface()->GetFontTall( font ) + 7;
		}
	}
	return 20;
}

void SectionedListPanel::GetContentSize( int &wide, int &tall )
{
	if ( IsLayoutInvalid() )
	{
		if ( m_bSortNeeded ) { ReSortList(); m_bSortNeeded = false; }
		LayoutPanels( m_iContentHeight );
	}
	wide = GetWide();
	tall = m_iContentHeight;
}

int SectionedListPanel::GetNewItemButton()
{
	int itemID = m_Items.AddToTail();
	if ( m_FreeItems.Count() )
	{
		m_Items[itemID] = m_FreeItems[m_FreeItems.Head()];
		m_Items[itemID]->SetID( itemID );
		m_Items[itemID]->SetVisible( true );
		m_FreeItems.Remove( m_FreeItems.Head() );
	}
	else
	{
		m_Items[itemID] = SETUP_PANEL( new CItemButton( this, itemID ) );
	}
	return itemID;
}

bool SectionedListPanel::IsSectionVisible( int sectionID )
{
	int section = FindSectionIndexByID( sectionID );
	return section < 0 ? false : m_Sections[section].m_pHeader->IsVisible();
}

HFont SectionedListPanel::GetColumnFallbackFontBySection( int sectionID, int columnIndex )
{
	int index = FindSectionIndexByID( sectionID );
	if ( index >= 0 )
	{
		if ( columnIndex < m_Sections[index].m_Columns.Count() )
		{
			return m_Sections[index].m_Columns[columnIndex].m_hFallbackFont;
		}
	}
	return 0;
}

void SectionedListPanel::OverrideLineSpacing( int spacing )
{
	if ( IsProportional() ) spacing = GetProportionalScaledValue( spacing );
	if ( spacing == m_iLineSpacingOverride ) return;
	m_iLineSpacingOverride = spacing;
	PerformLayout();
}

int SectionedListPanel::GetLineSpacing() const { return m_iLineSpacingOverride ? m_iLineSpacingOverride : m_iLineSpacing; }

} // namespace vgui2
