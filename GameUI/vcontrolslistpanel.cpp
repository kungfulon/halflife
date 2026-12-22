#include "vcontrolslistpanel.h"
#include "GameUI_Interface.h"
#include "EngineInterface.h"
#include "vgui_controls/Controls.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/Cursor.h"

using namespace vgui2;

class CInlineEditPanel : public Panel
{
public:
	CInlineEditPanel() : Panel( NULL, "InlineEditPanel" ) {}
	virtual void Paint()
	{
		int wide, tall;
		GetSize( wide, tall );
		surface()->DrawSetColor( 149, 136, 49, 255 );
		surface()->DrawFilledRect( 0, 0, wide, tall );
		surface()->DrawSetColor( 45, 49, 40, 255 );
		surface()->DrawFilledRect( -3, -3, wide + 2, -2 );
		surface()->DrawFilledRect( -2, -2, -3, tall + 3 );
		surface()->DrawSetColor( 150, 159, 142, 255 );
		surface()->DrawFilledRect( -2, tall + 3, wide + 3, tall + 2 );
		surface()->DrawFilledRect( wide + 3, -3, wide + 2, tall + 2 );
	}
	virtual void OnKeyCodeTyped( KeyCode code )
	{
		if ( GetParent() ) GetParent()->OnKeyCodeTyped( code );
	}
	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		Panel::ApplySchemeSettings( pScheme );
		SetBorder( pScheme->GetBorder( "DepressedButtonBorder" ) );
	}
	virtual void OnMousePressed( MouseCode code )
	{
		if ( GetParent() ) GetParent()->OnMousePressed( code );
	}
};





VControlsListPanel::VControlsListPanel( Panel *parent, const char *listName ) : SectionedListPanel( parent, listName )
{
	m_bCaptureMode = false;
	m_nClickRow = 0;
	m_pInlineEditPanel = new CInlineEditPanel;
	m_hFont = 0;
}

VControlsListPanel::~VControlsListPanel() { m_pInlineEditPanel->MarkForDeletion(); }
void VControlsListPanel::SetItemOfInterest( int itemID ) { m_nClickRow = itemID; }
int VControlsListPanel::GetItemOfInterest() { return m_nClickRow; }
bool VControlsListPanel::IsCapturing() { return m_bCaptureMode; }

void VControlsListPanel::OnMouseDoublePressed( MouseCode code )
{
	if ( IsItemIDValid( GetSelectedItem() ) ) OnKeyCodePressed( KEY_ENTER );
	else Panel::OnMouseDoublePressed( code );
}

void VControlsListPanel::OnMousePressed( MouseCode code )
{
	if ( IsCapturing() )
	{
		if ( GetParent() ) GetParent()->OnMousePressed( code );
	}
	else SectionedListPanel::OnMousePressed( code );
}

void VControlsListPanel::StartCaptureMode( HCursor hCursor )
{
	m_bCaptureMode = true;
	EnterEditMode( m_nClickRow, 1, m_pInlineEditPanel );
	input()->SetMouseFocus( m_pInlineEditPanel->GetVPanel() );
	input()->SetMouseCapture( m_pInlineEditPanel->GetVPanel() );
	if ( hCursor )
	{
		m_pInlineEditPanel->SetCursor( hCursor );
		if ( hCursor == dc_none )
		{
			input()->GetCursorPos( m_iMouseX, m_iMouseY );
			if ( gEngfuncs.GetWindowCenterX && gEngfuncs.GetWindowCenterY )
			{
				pfnEngSrc_SetMousePos_t setMousePos = gEngfuncs.pfnSetMousePos;
				int y = gEngfuncs.GetWindowCenterY();
				int x = gEngfuncs.GetWindowCenterX();
				setMousePos( x, y );
			}
		}
	}
	surface()->SetTranslateExtendedKeys( false );
}

void VControlsListPanel::EndCaptureMode( HCursor hCursor )
{
	m_bCaptureMode = false;
	input()->SetMouseCapture( 0 );
	surface()->SetTranslateExtendedKeys( true );
	LeaveEditMode();
	RequestFocus( 0 );
	input()->SetMouseFocus( GetVPanel() );
	if ( hCursor )
	{
		m_pInlineEditPanel->SetCursor( hCursor );
		if ( GameUI().IsGameUIActive() )
		{
			surface()->SetCursor( hCursor );
			if ( hCursor != dc_none ) input()->SetCursorPos( m_iMouseX, m_iMouseY );
		}
	}
}

void VControlsListPanel::ApplySchemeSettings( IScheme *pScheme )
{
	SectionedListPanel::ApplySchemeSettings( pScheme );
	m_hFont = pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() );
}
