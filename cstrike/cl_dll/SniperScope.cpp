#include "hud.h"
#include "cl_util.h"
#include "pm_shared.h"
#include "r_studioint.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/VGuiVertex.h"
#include "vgui_controls/Controls.h"

extern engine_studio_api_t IEngineStudio;

int CHudSniperScope::Init( void )
{
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem( this );
	return 1;
}

int CHudSniperScope::VidInit( void )
{
	if ( IEngineStudio.IsHardware() )
	{
		m_iScopeTextureID = vgui2::surface()->CreateNewTextureID( false );
		vgui2::surface()->DrawSetTextureFile( m_iScopeTextureID, "sprites/scope_arc", 1, false );
	}
	else
	{
		m_iScopeNWTextureID = vgui2::surface()->CreateNewTextureID( false );
		m_iScopeNETextureID = vgui2::surface()->CreateNewTextureID( false );
		m_iScopeSWTextureID = vgui2::surface()->CreateNewTextureID( false );
		m_iScopeSETextureID = vgui2::surface()->CreateNewTextureID( false );
		vgui2::surface()->DrawSetTextureFile( m_iScopeNWTextureID, "sprites/scope_arc_nw", 1, false );
		vgui2::surface()->DrawSetTextureFile( m_iScopeNETextureID, "sprites/scope_arc_ne", 1, false );
		vgui2::surface()->DrawSetTextureFile( m_iScopeSWTextureID, "sprites/scope_arc_sw", 1, false );
		vgui2::surface()->DrawSetTextureFile( m_iScopeSETextureID, "sprites/scope_arc", 1, false );
	}
	return 1;
}

void CHudSniperScope::Reset( void )
{
}

CHudSniperScope::~CHudSniperScope()
{
}

int CHudSniperScope::Draw( float flTime )
{
	if ( g_iUser1 && g_iUser1 != OBS_IN_EYE )
		return 1;

	if ( gHUD.m_iFOV > 44 )
		return 1;

	int inset = ScreenHeight / 16;
	int y1 = inset;
	int x1 = (ScreenWidth - ScreenHeight) / 2 + inset;
	int y2 = ScreenHeight - inset;
	int x2 = ScreenWidth - x1;

	int x = ScreenWidth / 2;
	int y = ScreenHeight / 2;

	if ( IEngineStudio.IsHardware() )
	{
		vgui2::surface()->DrawSetTexture( m_iScopeTextureID );
		vgui2::surface()->DrawSetColor( 0, 0, 0, 255 );
		vgui2::VGuiVertex vert[4];

		float uv1 = 1.0f / 512.0f, uv2 = 1.0f - uv1;

		vert[0].SetVertex( x, y, uv1, uv1 );
		vert[1].SetVertex( x2, y, uv2, uv1 );
		vert[2].SetVertex( x2, y2, uv2, uv2 );
		vert[3].SetVertex( x, y2, uv1, uv2 );
		vgui2::surface()->DrawTexturedPolygon( vert, 4 );

		vert[0].SetVertex( x - 1, y1, uv1, uv2 );
		vert[1].SetVertex( x2, y1, uv2, uv2 );
		vert[2].SetVertex( x2, y + 1, uv2, uv1 );
		vert[3].SetVertex( x - 1, y + 1, uv1, uv1 );
		vgui2::surface()->DrawTexturedPolygon( vert, 4 );

		vert[0].SetVertex( x1, y, uv2, uv1 );
		vert[1].SetVertex( x, y, uv1, uv1 );
		vert[2].SetVertex( x, y2, uv1, uv2 );
		vert[3].SetVertex( x1, y2, uv2, uv2 );
		vgui2::surface()->DrawTexturedPolygon( vert, 4 );

		vert[0].SetVertex( x1, y1, uv2, uv2 );
		vert[1].SetVertex( x, y1, uv1, uv2 );
		vert[2].SetVertex( x, y, uv1, uv1 );
		vert[3].SetVertex( x1, y, uv2, uv1 );
		vgui2::surface()->DrawTexturedPolygon( vert, 4 );
	}
	else
	{
		vgui2::surface()->DrawSetColor( 0, 0, 0, 255 );
		vgui2::surface()->DrawSetTexture( m_iScopeNWTextureID );
		vgui2::surface()->DrawTexturedRect( x1, y1, x, y );
		vgui2::surface()->DrawSetTexture( m_iScopeNETextureID );
		vgui2::surface()->DrawTexturedRect( x, y1, x2, y );
		vgui2::surface()->DrawSetTexture( m_iScopeSWTextureID );
		vgui2::surface()->DrawTexturedRect( x1, y, x, y2 );
		vgui2::surface()->DrawSetTexture( m_iScopeSETextureID );
		vgui2::surface()->DrawTexturedRect( x, y, x2, y2 );
	}

	if ( IEngineStudio.IsHardware() == 1 )
	{
		int opening = vgui2::scheme()->GetProportionalScaledValue( 10 );
		vgui2::surface()->DrawFilledRect( x, 0, x + 1, y - opening );
		vgui2::surface()->DrawFilledRect( x, y + opening, x + 1, ScreenHeight );
		vgui2::surface()->DrawFilledRect( 0, y + 1, x - opening, y + 2 );
		vgui2::surface()->DrawFilledRect( x + opening, y + 1, ScreenWidth, y + 2 );
	}
	else if ( IEngineStudio.IsHardware() == 0 )
	{
		int opening = vgui2::scheme()->GetProportionalScaledValue( 10 );
		vgui2::surface()->DrawFilledRect( x - 1, 0, x, y - opening );
		vgui2::surface()->DrawFilledRect( x - 1, y + opening, x, ScreenHeight );
		vgui2::surface()->DrawFilledRect( 0, y + 1, x - opening, y + 2 );
		vgui2::surface()->DrawFilledRect( x + opening, y + 1, ScreenWidth, y + 2 );
	}

	vgui2::surface()->DrawFilledRect( 0, 0, ScreenWidth, y1 + 1 );
	vgui2::surface()->DrawFilledRect( 0, y2 - 1, ScreenWidth, ScreenHeight );
	vgui2::surface()->DrawFilledRect( 0, y1, x1 + 1, ScreenHeight );
	vgui2::surface()->DrawFilledRect( x2 - 1, y1, ScreenWidth, ScreenHeight );
	return 1;
}
