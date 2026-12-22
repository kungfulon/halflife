#ifndef BASEPANEL_H
#define BASEPANEL_H

#include "vgui_controls/EditablePanel.h"
#include "vgui/Cursor.h"

class CEnginePanel : public vgui2::EditablePanel
{
	bool m_bCanFocus;

public:
	CEnginePanel( vgui2::Panel *pParent, const char *pName ) : vgui2::EditablePanel( pParent, pName )
	{
		m_bCanFocus = true;
		Color col = GetBgColor();
		SetBgColor( Color( col[0], col[1], col[2], 255 ) );
	}
	void EnableMouseFocus( bool state ) { m_bCanFocus = state; }
	virtual vgui2::VPANEL IsWithinTraverse( int x, int y, bool traversePopups )
	{
		if ( !m_bCanFocus )
			return 0;
		vgui2::VPANEL retval = vgui2::EditablePanel::IsWithinTraverse( x, y, traversePopups );
		return retval == GetVPanel() ? 0 : retval;
	}
};

extern CEnginePanel *staticClientDLLPanel;
extern CEnginePanel *staticGameUIPanel;

class CStaticPanel : public vgui2::Panel
{
public:
	CStaticPanel( vgui2::Panel *pParent, const char *pName ) : vgui2::Panel( pParent, pName )
	{
		SetCursor( vgui2::dc_none );
		Color col = GetBgColor();
		SetBgColor( Color( col[0], col[1], col[2], 255 ) );
	}
	virtual vgui2::VPANEL GetCurrentKeyFocus() { return staticClientDLLPanel->GetCurrentKeyFocus(); }
	virtual vgui2::VPANEL IsWithinTraverse( int x, int y, bool traversePopups )
	{
		vgui2::VPANEL retval = vgui2::Panel::IsWithinTraverse( x, y, traversePopups );
		return retval == GetVPanel() ? 0 : retval;
	}
};

static_assert( sizeof( CEnginePanel ) == 172 && sizeof( CStaticPanel ) == 116, "Base UI panels" );

#endif // BASEPANEL_H
