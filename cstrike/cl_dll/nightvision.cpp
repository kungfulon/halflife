#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"

void EV_HLDM_CreateLight( float *origin, float radius, int r, int g, int b, float time );

DECLARE_MESSAGE( m_NightVision, NVGToggle );
DECLARE_COMMAND( m_NightVision, NVGAdjustUp );
DECLARE_COMMAND( m_NightVision, NVGAdjustDown );

int CHudNightVision::Init( void )
{
	m_fOn = 0;
	m_iAlpha = 110;
	HOOK_MESSAGE( NVGToggle );
	HOOK_COMMAND( "+nvgadjust", NVGAdjustUp );
	HOOK_COMMAND( "-nvgadjust", NVGAdjustDown );
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem( this );
	return 1;
}

void CHudNightVision::Reset( void )
{
	m_fOn = 0;
	m_iAlpha = 110;
}

CHudNightVision::~CHudNightVision()
{
}

int CHudNightVision::VidInit( void )
{
	return 1;
}

int CHudNightVision::MsgFunc_NVGToggle( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_fOn = READ_BYTE();
	return 1;
}

void CHudNightVision::UserCmd_NVGAdjustUp( void )
{
	m_iAlpha += 10;
	if ( m_iAlpha > 220 )
		m_iAlpha = 220;
}

void CHudNightVision::UserCmd_NVGAdjustDown( void )
{
	m_iAlpha -= 10;
	if ( m_iAlpha < 30 )
		m_iAlpha = 30;
}

int CHudNightVision::Draw( float flTime )
{
	if ( !m_fOn || gEngfuncs.IsSpectateOnly() )
		return 1;

	FillRGBA( 0, 0, ScreenWidth, ScreenHeight, 50, 225, 50, m_iAlpha );
	int iRand = gEngfuncs.pfnRandomLong( 0, 50 );
	EV_HLDM_CreateLight( gHUD.m_vecOrigin, 750 + iRand, 1, 20, 1, 0.1f );
	return 1;
}
