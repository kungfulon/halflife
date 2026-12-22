#include "hud.h"
#include "cl_util.h"
#include "cdll_dll.h"
#include "parsemsg.h"

#define MIN_ALPHA 100

DECLARE_MESSAGE( m_scenarioStatus, Scenario );

int CHudScenarioStatus::Init( void )
{
	HOOK_MESSAGE( Scenario );
	m_iFlags = 0;
	gHUD.AddHudElem( this );
	return 1;
}

int CHudScenarioStatus::VidInit( void )
{
	m_alpha = MIN_ALPHA;
	m_hSprite = 0;
	return 1;
}

int CHudScenarioStatus::Draw( float fTime )
{
	if ( (gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH) || g_iUser1 || gEngfuncs.IsSpectateOnly() || !m_hSprite )
		return 1;

	int sprHeight = m_rect.bottom - m_rect.top;

	if ( m_iFlags & HUD_ACTIVE )
	{
		int r, g, b, x, y;
		x = gHUD.m_roundTimer.GetClosestRight();
		y = ScreenHeight - 3 * gHUD.m_iFontHeight / 2 - (sprHeight - gHUD.m_iFontHeight) / 2;
		UnpackRGB( r, g, b, RGB_YELLOWISH );
		ScaleColors( r, g, b, m_alpha );
		if ( m_alpha > MIN_ALPHA )
			m_alpha *= 0.9f;

		SPR_Set( m_hSprite, r, g, b );
		SPR_DrawAdditive( 0, x, y, &m_rect );
	}

	if ( m_flashInterval && fTime >= m_nextFlash )
	{
		m_nextFlash = fTime + m_flashInterval;
		m_alpha = m_flashAlpha;
	}
	return 1;
}

int CHudScenarioStatus::MsgFunc_Scenario( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	bool wasActive = (m_iFlags & HUD_ACTIVE) != 0;
	int val = READ_BYTE();
	if ( val )
		m_iFlags |= HUD_ACTIVE;
	else
		m_iFlags &= ~HUD_ACTIVE;

	if ( !val )
		return 1;

	const char *spriteName = READ_STRING();
	int sprIndex = gHUD.GetSpriteIndex( spriteName );
	m_hSprite = gHUD.GetSprite( sprIndex );
	m_rect = gHUD.GetSpriteRect( sprIndex );
	int alpha = READ_BYTE();
	m_flashAlpha = alpha < MIN_ALPHA ? MIN_ALPHA : alpha;
	if ( !wasActive )
		m_alpha = alpha;

	if ( m_alpha != MIN_ALPHA )
	{
		m_flashInterval = READ_SHORT() * 0.01f;
		if ( !m_nextFlash )
			m_nextFlash = gHUD.m_flTime;
		m_nextFlash += READ_SHORT() * 0.01f;
	}
	return 1;
}

void CHudScenarioStatus::Reset( void )
{
	m_iFlags &= ~HUD_ACTIVE;
	m_hSprite = 0;
	m_nextFlash = 0;
}
