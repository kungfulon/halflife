/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//
// Health.cpp
//
// implementation of CHudHealth class
//

#include "stdio.h"
#include "stdlib.h"
#include "math.h"

#include <algorithm>
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include <string.h>


#include "game_controls/iviewport.h"
#include "GameUI/ICareerUI.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"

extern ICareerUI *g_pCareerUI;
bool IsBombPlanted( void );

#define HIDEHUD_TIMER (1 << 4)

cvar_t *cl_radartype;
float g_LocationColor[3] = { 0, 0.8f, 0 };

DECLARE_COMMAND(m_Health, TrackPlayer);
DECLARE_COMMAND(m_Health, ClearPlayers);
DECLARE_COMMAND(m_Health, DrawRadar);
DECLARE_COMMAND(m_Health, HideRadar);

DECLARE_MESSAGE(m_Health, Health);
DECLARE_MESSAGE(m_Health, Damage);
DECLARE_MESSAGE(m_Health, ScoreAttrib);

DECLARE_MESSAGE(m_Health, Radar);
DECLARE_MESSAGE(m_Health, Account);
DECLARE_MESSAGE(m_Health, HealthInfo);

DECLARE_MESSAGE(m_Health, ClCorpse);
DECLARE_MESSAGE(m_Health, ReceiveW);

#define PAIN_NAME "sprites/%d_pain.spr"
#define DAMAGE_NAME "sprites/%d_dmg.spr"

int giDmgHeight, giDmgWidth;

int giDmgFlags[NUM_DMG_TYPES] = 
{
	DMG_POISON,
	DMG_ACID,
	DMG_FREEZE|DMG_SLOWFREEZE,
	DMG_DROWN,
	DMG_BURN|DMG_SLOWBURN,
	DMG_NERVEGAS, 
	DMG_RADIATION,
	DMG_SHOCK,
	DMG_CALTROP,
	DMG_TRANQ,
	DMG_CONCUSS,
	DMG_HALLUC
};

int CHudHealth::Init(void)
{
	HOOK_MESSAGE(Health);
	HOOK_MESSAGE(Damage);
	HOOK_MESSAGE(Radar);
	HOOK_MESSAGE(Account);
	HOOK_MESSAGE(HealthInfo);
	HOOK_MESSAGE(ScoreAttrib);
	HOOK_MESSAGE(ClCorpse);

	HOOK_COMMAND("trackplayer", TrackPlayer);
	HOOK_COMMAND("clearplayers", ClearPlayers);
	HOOK_COMMAND("drawradar", DrawRadar);
	HOOK_COMMAND("hideradar", HideRadar);
	HOOK_MESSAGE(ReceiveW);
	m_iHealth = 100;
	m_fFade = 0;
	m_iFlags = 0;
	m_bitsDamage = 0;
	m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 0;
	giDmgHeight = 0;
	giDmgWidth = 0;

	memset(m_dmg, 0, sizeof(DAMAGE_IMAGE) * NUM_DMG_TYPES);


	for (int i = 0; i <= MAX_PLAYERS; i++)
		m_bTrackArray[i] = false;

	m_iPlayerLastPointedAt = 0;
	m_iPlayerNum = 0;
	m_bDrawRadar = true;

	gHUD.AddHudElem(this);
	return 1;
}

void CHudHealth::Reset( void )
{
	// make sure the pain compass is cleared when the player respawns
	m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 0;


	// force all the flashing damage icons to expire
	m_bitsDamage = 0;
	for ( int i = 0; i < NUM_DMG_TYPES; i++ )
	{
		m_dmg[i].fExpire = 0;
	}
}

int CHudHealth::VidInit(void)
{
	m_hSprite = 0;

	m_HUD_dmg_bio = gHUD.GetSpriteIndex( "dmg_bio" ) + 1;
	m_HUD_cross = gHUD.GetSpriteIndex( "cross" );

	giDmgHeight = gHUD.GetSpriteRect(m_HUD_dmg_bio).right - gHUD.GetSpriteRect(m_HUD_dmg_bio).left;
	giDmgWidth = gHUD.GetSpriteRect(m_HUD_dmg_bio).bottom - gHUD.GetSpriteRect(m_HUD_dmg_bio).top;
	int HUD_radar = gHUD.GetSpriteIndex("radar");
	int HUD_radaropaque = gHUD.GetSpriteIndex("radaropaque");

	m_hrad = &gHUD.GetSpriteRect(HUD_radar);
	m_hrad->left = 0; m_hrad->top = 0; m_hrad->right = 128; m_hrad->bottom = 128;
	m_hradopaque = &gHUD.GetSpriteRect(HUD_radaropaque);
	m_hradopaque->left = 0; m_hradopaque->top = 0; m_hradopaque->right = 128; m_hradopaque->bottom = 128;

	m_hRadar = gHUD.GetSprite(HUD_radar);
	m_hRadaropaque = gHUD.GetSprite(HUD_radaropaque);
	return 1;
}

int CHudHealth::MsgFunc_Health(const char *pszName,  int iSize, void *pbuf )
{
	// TODO: update local health data
	BEGIN_READ( pbuf, iSize );
	int x = READ_BYTE();

	m_iFlags |= HUD_ACTIVE;

	// Only update the fade if we've changed health
	if (x != m_iHealth)
	{
		m_fFade = FADE_TIME;
		m_iHealth = x;
	}

	return 1;
}


int CHudHealth::MsgFunc_Damage(const char *pszName,  int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	int armor = READ_BYTE();	// armor
	int damageTaken = READ_BYTE();	// health
	long bitsDamage = READ_LONG(); // damage bits

	vec3_t vecFrom;

	for ( int i = 0 ; i < 3 ; i++)
		vecFrom[i] = READ_COORD();

	UpdateTiles(gHUD.m_flTime, bitsDamage);

	// Actually took damage?
	if ( damageTaken > 0 || armor > 0 )
		CalcDamageDirection(vecFrom);

	return 1;
}


// Returns back a color from the
// Green <-> Yellow <-> Red ramp
void CHudHealth::GetPainColor( int &r, int &g, int &b )
{
	int iHealth = m_iHealth;

	if (iHealth > 25)
		iHealth -= 25;
	else if ( iHealth < 0 )
		iHealth = 0;
#if 0
	g = iHealth * 255 / 100;
	r = 255 - g;
	b = 0;
#else
	if (m_iHealth > 25)
	{
		UnpackRGB(r,g,b, RGB_YELLOWISH);
	}
	else
	{
		r = 250;
		g = 0;
		b = 0;
	}
#endif 
}

int CHudHealth::Draw(float flTime)
{
	int r, g, b;
	int a = 0, x, y;
	int HealthWidth;

	GetAllPlayersInfo();

	if ( (gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH) || g_iUser1 )
		return 1;

	if ( !gHUD.m_fPlayerDead && m_bDrawRadar )
		DrawRadar(flTime);

	if ( !m_hSprite )
		m_hSprite = LoadSprite(PAIN_NAME);
	
	// Has health changed? Flash the health #
	if (m_fFade)
	{
		m_fFade -= (gHUD.m_flTimeDelta * 20);
		if (m_fFade <= 0)
		{
			a = MIN_ALPHA;
			m_fFade = 0;
		}

		// Fade the health number back to dim

		a = MIN_ALPHA +  (m_fFade/FADE_TIME) * 128;

	}
	else
		a = MIN_ALPHA;

	// If health is getting low, make it bright red
	if (m_iHealth <= 15)
		a = 255;
		
	GetPainColor( r, g, b );
	ScaleColors(r, g, b, a );

	// Only draw health if we have the suit.
	if (gHUD.m_iWeaponBits & (1<<(WEAPON_SUIT)))
	{
		HealthWidth = gHUD.GetSpriteRect(gHUD.m_HUD_number_0).right - gHUD.GetSpriteRect(gHUD.m_HUD_number_0).left;
		int CrossWidth = gHUD.GetSpriteRect(m_HUD_cross).right - gHUD.GetSpriteRect(m_HUD_cross).left;

		y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;
		x = CrossWidth /2;

		SPR_Set(gHUD.GetSprite(m_HUD_cross), r, g, b);
		SPR_DrawAdditive(0, x, y, &gHUD.GetSpriteRect(m_HUD_cross));

		x = CrossWidth + HealthWidth / 2;

		x = gHUD.DrawHudNumber(x, y, DHN_3DIGITS | DHN_DRAWZERO, m_iHealth, r, g, b);


	}

	DrawDamage(flTime);
	return DrawPain(flTime);
}

void CHudHealth::CalcDamageDirection(vec3_t vecFrom)
{
	vec3_t	forward, right, up;
	float	side, front;
	vec3_t vecOrigin, vecAngles;

	if (!vecFrom[0] && !vecFrom[1] && !vecFrom[2])
	{
		m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 0;
		return;
	}


	memcpy(vecOrigin, gHUD.m_vecOrigin, sizeof(vec3_t));
	memcpy(vecAngles, gHUD.m_vecAngles, sizeof(vec3_t));


	VectorSubtract (vecFrom, vecOrigin, vecFrom);

	float flDistToTarget = vecFrom.Length();

	vecFrom = vecFrom.Normalize();
	AngleVectors (vecAngles, forward, right, up);

	front = DotProduct (vecFrom, right);
	side = DotProduct (vecFrom, forward);

	if (flDistToTarget <= 50)
	{
		m_fAttackFront = m_fAttackRear = m_fAttackRight = m_fAttackLeft = 1;
	}
	else 
	{
		if (side > 0)
		{
			if (side > 0.3)
				m_fAttackFront = std::max(m_fAttackFront, side);
		}
		else
		{
			float f = fabs(side);
			if (f > 0.3)
				m_fAttackRear = std::max(m_fAttackRear, f);
		}

		if (front > 0)
		{
			if (front > 0.3)
				m_fAttackRight = std::max(m_fAttackRight, front);
		}
		else
		{
			float f = fabs(front);
			if (f > 0.3)
				m_fAttackLeft = std::max(m_fAttackLeft, f);
		}
	}
}

int CHudHealth::DrawPain(float flTime)
{
	if (!(m_fAttackFront || m_fAttackRear || m_fAttackLeft || m_fAttackRight))
		return 1;

	int r, g, b;
	int x, y, a, shade;

	// TODO:  get the shift value of the health
	a = 255;	// max brightness until then

	float fFade = gHUD.m_flTimeDelta * 2;
	
	// SPR_Draw top
	if (m_fAttackFront > 0.4)
	{
		GetPainColor(r,g,b);
		shade = a * std::max( m_fAttackFront, 0.5f );
		ScaleColors(r, g, b, shade);
		SPR_Set(m_hSprite, r, g, b );

		x = ScreenWidth/2 - SPR_Width(m_hSprite, 0)/2;
		y = ScreenHeight/2 - SPR_Height(m_hSprite,0) * 3;
		SPR_DrawAdditive(0, x, y, NULL);
		m_fAttackFront = std::max( 0.0f, m_fAttackFront - fFade );
	} else
		m_fAttackFront = 0;

	if (m_fAttackRight > 0.4)
	{
		GetPainColor(r,g,b);
		shade = a * std::max( m_fAttackRight, 0.5f );
		ScaleColors(r, g, b, shade);
		SPR_Set(m_hSprite, r, g, b );

		x = ScreenWidth/2 + SPR_Width(m_hSprite, 1) * 2;
		y = ScreenHeight/2 - SPR_Height(m_hSprite,1)/2;
		SPR_DrawAdditive(1, x, y, NULL);
		m_fAttackRight = std::max( 0.0f, m_fAttackRight - fFade );
	} else
		m_fAttackRight = 0;

	if (m_fAttackRear > 0.4)
	{
		GetPainColor(r,g,b);
		shade = a * std::max( m_fAttackRear, 0.5f );
		ScaleColors(r, g, b, shade);
		SPR_Set(m_hSprite, r, g, b );

		x = ScreenWidth/2 - SPR_Width(m_hSprite, 2)/2;
		y = ScreenHeight/2 + SPR_Height(m_hSprite,2) * 2;
		SPR_DrawAdditive(2, x, y, NULL);
		m_fAttackRear = std::max( 0.0f, m_fAttackRear - fFade );
	} else
		m_fAttackRear = 0;

	if (m_fAttackLeft > 0.4)
	{
		GetPainColor(r,g,b);
		shade = a * std::max( m_fAttackLeft, 0.5f );
		ScaleColors(r, g, b, shade);
		SPR_Set(m_hSprite, r, g, b );

		x = ScreenWidth/2 - SPR_Width(m_hSprite, 3) * 3;
		y = ScreenHeight/2 - SPR_Height(m_hSprite,3)/2;
		SPR_DrawAdditive(3, x, y, NULL);

		m_fAttackLeft = std::max( 0.0f, m_fAttackLeft - fFade );
	} else
		m_fAttackLeft = 0;

	return 1;
}

int CHudHealth::DrawDamage(float flTime)
{
	int r, g, b, a;
	DAMAGE_IMAGE *pdmg;

	if (!m_bitsDamage)
		return 1;

	UnpackRGB(r,g,b, RGB_YELLOWISH);
	
	a = (int)( fabs(sin(flTime*2)) * 256.0);

	ScaleColors(r, g, b, a);

	// Draw all the items
	int i;
	for ( i = 0; i < NUM_DMG_TYPES; i++)
	{
		if (m_bitsDamage & giDmgFlags[i])
		{
			pdmg = &m_dmg[i];
			SPR_Set(gHUD.GetSprite(m_HUD_dmg_bio + i), r, g, b );
			SPR_DrawAdditive(0, pdmg->x, pdmg->y, &gHUD.GetSpriteRect(m_HUD_dmg_bio + i));
		}
	}


	// check for bits that should be expired
	for ( i = 0; i < NUM_DMG_TYPES; i++ )
	{
		DAMAGE_IMAGE *pdmg = &m_dmg[i];

		if ( m_bitsDamage & giDmgFlags[i] )
		{
			pdmg->fExpire = std::min( flTime + DMG_IMAGE_LIFE, pdmg->fExpire );

			if ( pdmg->fExpire <= flTime		// when the time has expired
				&& a < 40 )						// and the flash is at the low point of the cycle
			{
				pdmg->fExpire = 0;

				int y = pdmg->y;
				pdmg->x = pdmg->y = 0;

				// move everyone above down
				for (int j = 0; j < NUM_DMG_TYPES; j++)
				{
					pdmg = &m_dmg[j];
					if ((pdmg->y) && (pdmg->y < y))
						pdmg->y += giDmgHeight;

				}

				m_bitsDamage &= ~giDmgFlags[i];  // clear the bits
			}
		}
	}

	return 1;
}
 

void CHudHealth::UpdateTiles(float flTime, long bitsDamage)
{	
	DAMAGE_IMAGE *pdmg;

	// Which types are new?
	long bitsOn = ~m_bitsDamage & bitsDamage;
	
	for (int i = 0; i < NUM_DMG_TYPES; i++)
	{
		pdmg = &m_dmg[i];

		// Is this one already on?
		if (m_bitsDamage & giDmgFlags[i])
		{
			pdmg->fExpire = flTime + DMG_IMAGE_LIFE; // extend the duration
			if (!pdmg->fBaseline)
				pdmg->fBaseline = flTime;
		}

		// Are we just turning it on?
		if (bitsOn & giDmgFlags[i])
		{
			// put this one at the bottom
			pdmg->x = giDmgWidth/8;
			pdmg->y = ScreenHeight - giDmgHeight * 2;
			pdmg->fExpire=flTime + DMG_IMAGE_LIFE;
			
			// move everyone else up
			for (int j = 0; j < NUM_DMG_TYPES; j++)
			{
				if (j == i)
					continue;

				pdmg = &m_dmg[j];
				if (pdmg->y)
					pdmg->y -= giDmgHeight;

			}
			pdmg = &m_dmg[i];
		}	
	}	

	// damage bits are only turned on here;  they are turned off when the draw time has expired (in DrawDamage())
	m_bitsDamage |= bitsDamage;
}

DECLARE_MESSAGE(m_roundTimer, RoundTime);

int CHudRoundTimer::Init(void)
{
	HOOK_MESSAGE(RoundTime);
	gHUD.AddHudElem(this);
	Reset();
	return 1;
}

int CHudRoundTimer::VidInit(void)
{
	m_HUD_stopwatch = gHUD.GetSpriteIndex("stopwatch");
	return 1;
}

void CHudRoundTimer::Reset(void)
{
	m_iFlags |= HUD_ACTIVE;
	m_fFade = 0;
	m_flTimeEnd = 0;
	m_flNewPeriod = 0;
	m_flNextToggle = 0;
	m_bPanicColor = 0;
	m_closestRight = ScreenWidth;
}

int CHudRoundTimer::Draw(float flTime)
{
	int r, g, b;

	if (m_flNewPeriod)
	{
		m_flTimeEnd = flTime + m_flNewPeriod;
		m_flNewPeriod = 0;
	}

	if (gHUD.m_iHideHUDDisplay & HIDEHUD_TIMER)
		return 1;

	if (gViewPortInterface && gViewPortInterface->IsSpectatorGUIVisible())
		return 1;

	if (IsBombPlanted())
		return 1;

	int timer = (int)(m_flTimeEnd - flTime);

	if (timer <= 0)
	{
		timer = 0;
		m_bPanicColor = 1;
	}
	else if (timer <= 2)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.05;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 5)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.1;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 10)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.2;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 20)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.4;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 30)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.8;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}

	int timer_m = timer / 60;
	int timer_s = timer % 60;

	if (m_bPanicColor)
	{
		UnpackRGB(r, g, b, RGB_REDISH);
	}
	else
	{
		UnpackRGB(r, g, b, RGB_YELLOWISH);
		ScaleColors(r, g, b, MIN_ALPHA);
	}

	int x = (ScreenWidth - gHUD.GetSpriteWidth(gHUD.m_HUD_number_0) * (ScreenWidth < 640 ? 5 : 4)) / 2;
	int y;
	if (gHUD.m_iWeaponBits & (1 << WEAPON_SUIT))
		y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;
	else
		y = 42;

	if (ScreenWidth >= 400)
	{
		SPR_Set(gHUD.GetSprite(m_HUD_stopwatch), r, g, b);
		SPR_DrawAdditive(0, x - (gHUD.GetSpriteRect(m_HUD_stopwatch).right - gHUD.GetSpriteRect(m_HUD_stopwatch).left),
			y, &gHUD.GetSpriteRect(m_HUD_stopwatch));
	}

	int yc = y - (gHUD.m_iFontEngineHeight - gHUD.m_iFontHeight) / 2 - 1;

	x = gHUD.DrawHudNumber(x, y, DHN_2DIGITS | DHN_DRAWZERO, timer_m, r, g, b);
	x = gHUD.DrawHudString(x, yc, ScreenWidth - 1, ":", r, g, b);
	x = gHUD.DrawHudNumber(x, y, DHN_2DIGITS | DHN_DRAWZERO | DHN_PADZERO, timer_s, r, g, b);

	m_closestRight = x + 1.5 * gHUD.GetSpriteWidth(gHUD.m_HUD_number_0);
	return 1;
}

int CHudRoundTimer::MsgFunc_RoundTime(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	m_flNewPeriod = READ_SHORT();
	m_bPanicColor = 0;
	m_flNextToggle = 0;
	return 1;
}

DECLARE_MESSAGE(m_progressBar, BarTime);
DECLARE_MESSAGE(m_progressBar, BarTime2);

int CHudProgressBar::Init(void)
{
	HOOK_MESSAGE(BarTime);
	HOOK_MESSAGE(BarTime2);
	gHUD.AddHudElem(this);
	Reset();
	return 1;
}

int CHudProgressBar::VidInit(void)
{
	return 1;
}

void CHudProgressBar::Reset(void)
{
	m_iFlags |= HUD_ACTIVE;
	m_tmEnd = 0;
	m_tmNewPeriod = 0;

	m_width = ScreenWidth * 0.5f;
	m_height = 10;
	m_x0 = m_width / 2;
	m_y0 = ScreenHeight * 0.5f + 64;
	m_x1 = m_x0 + m_width - 1;
	m_y1 = m_y0 + m_height - 1;
}

int CHudProgressBar::Draw(float flTime)
{
	if (m_tmNewPeriod)
	{
		m_tmEnd = flTime + m_tmNewPeriod - m_tmNewElapsed;
		m_tmStart = flTime - m_tmNewElapsed;
		m_tmNewPeriod = 0;
		m_tmNewElapsed = 0;
	}

	if (flTime > m_tmEnd || flTime < m_tmStart)
		return 1;

	int r, g, b;
	UnpackRGB(r, g, b, RGB_YELLOWISH);
	FillRGBA(m_x0, m_y0, 1, m_height, r, g, b, 80);
	FillRGBA(m_x1, m_y0, 1, m_height, r, g, b, 80);
	FillRGBA(m_x0 + 1, m_y0, m_width - 2, 1, r, g, b, 80);
	FillRGBA(m_x0 + 1, m_y1, m_width - 2, 1, r, g, b, 80);

	int w = (m_width - 4) * (flTime - m_tmStart) / (m_tmEnd - m_tmStart);
	if (w > m_width - 4)
		w = m_width - 4;

	FillRGBA(m_x0 + 2, m_y0 + 2, w, m_height - 4, r, g, b, 160);
	return 1;
}

int CHudProgressBar::MsgFunc_BarTime(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	int t = READ_SHORT();
	if (t)
		m_tmNewPeriod = t;
	else
		m_tmNewPeriod = -1;
	m_tmNewElapsed = 0;
	return 1;
}

int CHudProgressBar::MsgFunc_BarTime2(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	int total = READ_SHORT();
	int elapsedPercent = READ_SHORT();

	m_tmNewPeriod = total ? total : -1;
	m_tmNewElapsed = total * 0.01f * elapsedPercent;
	return 1;
}

enum RadarDotFlags
{
	RADAR_BOMB = 1,
	RADAR_HOSTAGE = 2,
	RADAR_FLASH = 4,
	RADAR_PLANTED = 8
};

void CHudHealth::DrawRadarDot(int x, int y, float z_diff, int iBaseDotSize, int flags, int r, int g, int b, int a)
{
	if (flags & RADAR_FLASH)
	{
		FillRGBA(x - 3, y - 3, iBaseDotSize + 3, iBaseDotSize + 3, r, g, b, a);
	}
	else if (z_diff < -128)
	{
		z_diff = -z_diff;
		if (z_diff > 3096)
			z_diff = 3096;

		int iBar = (int)(z_diff / 400);
		FillRGBA(x, y, 1, 2 * iBaseDotSize + iBar, r, g, b, a);
		FillRGBA(x - 2, y + 2 * iBaseDotSize + iBar, 5, 1, r, g, b, a);
	}
	else if (z_diff > 128)
	{
		if (z_diff > 3096)
			z_diff = 3096;

		int iBar = (int)(z_diff / 400);
		FillRGBA(x - 2, y, 5, 1, r, g, b, a);
		FillRGBA(x, y + 1, 1, 2 * iBaseDotSize + iBar - 1, r, g, b, a);
	}
	else if (flags & RADAR_HOSTAGE)
	{
		FillRGBA(x - 1, y - 1, iBaseDotSize + 1, iBaseDotSize + 1, r, g, b, a);
	}
	else if (flags & RADAR_BOMB)
	{
		if (flags & RADAR_PLANTED)
		{
			FillRGBA(x, y, iBaseDotSize, iBaseDotSize, r, g, b, a);
			FillRGBA(x - 2, y - 2, iBaseDotSize, iBaseDotSize, r, g, b, a);
			FillRGBA(x - 2, y + 2, iBaseDotSize, iBaseDotSize, r, g, b, a);
			FillRGBA(x + 2, y - 2, iBaseDotSize, iBaseDotSize, r, g, b, a);
			FillRGBA(x + 2, y + 2, iBaseDotSize, iBaseDotSize, r, g, b, a);
		}
		else
			FillRGBA(x - 1, y - 1, iBaseDotSize + 1, iBaseDotSize + 1, r, g, b, a);
	}
	else
		FillRGBA(x, y, iBaseDotSize, iBaseDotSize, r, g, b, a);
}

void CHudHealth::DrawRadar(float flTime)
{
	Vector vPlayer;
	char szTeamName[16];

	VectorCopy( gHUD.m_vecOrigin, vPlayer );

	strcpy(szTeamName, g_PlayerExtraInfo[m_iPlayerNum].teamname);
	if (g_PlayerExtraInfo[m_iPlayerNum].dead)
		return;

	if (cl_radartype && cl_radartype->value)
	{
		SPR_Set(m_hRadaropaque, 200, 200, 200);
		SPR_DrawHoles(0, 0, 0, m_hradopaque);
	}
	else
	{
		SPR_Set(m_hRadar, 25, 75, 25);
		SPR_DrawAdditive(0, 0, 0, m_hrad);
	}

	int i;
	for (i = 0; i <= BOMB_PLANTED_INDEX; ++i)
	{
		if (i == m_iPlayerNum)
			continue;
		if (strcmp(szTeamName, g_PlayerExtraInfo[i].teamname))
			continue;
		if (g_PlayerExtraInfo[i].dead)
			continue;

		float x_diff = g_PlayerExtraInfo[i].origin.x - vPlayer.x;
		float y_diff = g_PlayerExtraInfo[i].origin.y - vPlayer.y;
		float z_diff = g_PlayerExtraInfo[i].origin.z - vPlayer.z;

		float flOffset = atan(y_diff / x_diff);
		flOffset = flOffset * 180 / 3.141592654;

		if (x_diff < 0 && y_diff >= 0)
			flOffset += 180;
		else if (x_diff < 0 && y_diff < 0)
			flOffset += 180;
		else if (x_diff >= 0 && y_diff < 0)
			flOffset += 360;

		y_diff = -sqrtf(x_diff * x_diff + y_diff * y_diff);
		x_diff = 0;

		flOffset = (gHUD.m_vecAngles.y - flOffset) * 3.141592654;
		flOffset /= 180;

		float xnew_diff = x_diff * cos(flOffset) - y_diff * sin(flOffset);
		float ynew_diff = x_diff * sin(flOffset) + y_diff * cos(flOffset);

		float fRange;
		int iRadarRadius, iBaseDotSize;
		if (ScreenWidth < 640)
		{
			iRadarRadius = 64;
			fRange = 1024;
			iBaseDotSize = 1;
		}
		else
		{
			iRadarRadius = 128;
			fRange = 2048;
			iBaseDotSize = 2;
		}

		if (-y_diff > fRange)
		{
			float flScale = -y_diff / fRange;
			xnew_diff /= flScale;
			ynew_diff /= flScale;
		}

		int x = iRadarRadius / 2 + (int)(xnew_diff / 32);
		int y = iRadarRadius / 2 + (int)(ynew_diff / 32);

		if (x >= 0 && y >= 0 && x <= iRadarRadius && y <= iRadarRadius)
		{
			int r, g, b;

			if ((g_PlayerExtraInfo[i].has_c4 && (g_iTeamNumber == 1 || g_iTeamNumber == 0)) ||
				(g_PlayerExtraInfo[i].vip && (g_iTeamNumber == 2 || g_iTeamNumber == 0)))
			{
				r = 250; g = 0; b = 0;
			}
			// TrackPlayer stores player numbers in a zero-based array.
			else if (m_bTrackArray[i - 1])
			{
				iBaseDotSize *= 2;
				r = 185; g = 20; b = 20;
			}
			else
			{
				r = 150; g = 75; b = 250;
			}

			if (i != BOMB_PLANTED_INDEX)
				DrawRadarDot(x, y, z_diff, iBaseDotSize, 0, r, g, b, 235);

			if (g_PlayerExtraInfo[i].radarflash != -1 && flTime > g_PlayerExtraInfo[i].radarflash && g_PlayerExtraInfo[i].radarflashes > 0)
			{
				if (i == BOMB_PLANTED_INDEX)
				{
					float flDelay = 0.35f;
					if (g_PlayerExtraInfo[i].playerclass == 1)
						flDelay = 0.15f;
					g_PlayerExtraInfo[i].radarflash = flTime + flDelay;
				}
				else
					g_PlayerExtraInfo[i].radarflash = flTime + 0.15;

				g_PlayerExtraInfo[i].radarflashon = 1 - g_PlayerExtraInfo[i].radarflashon;
				g_PlayerExtraInfo[i].radarflashes--;
			}

			if (g_PlayerExtraInfo[i].radarflashon == 1 && g_PlayerExtraInfo[i].radarflashes > 0)
			{
				int r = 230, g = 110, b = 25;
				int flags = RADAR_FLASH;
				if (i == BOMB_PLANTED_INDEX)
				{
					if (g_iTeamNumber != 1)
						continue;

					flags = RADAR_BOMB;
					if (g_PlayerExtraInfo[i].playerclass == 1)
						flags |= RADAR_PLANTED;
					r = 250; g = 0; b = 0;
				}

				DrawRadarDot(x, y, z_diff, iBaseDotSize, flags, r, g, b, 245);
			}
		}
	}

	for (i = 0; i < MAX_HOSTAGES; ++i)
	{
		if ((strcmp(szTeamName, g_HostageInfo[i].teamname) || g_HostageInfo[i].dead) &&
			(!g_HostageInfo[i].dead || g_HostageInfo[i].radarflash == -1))
			continue;

		float x_diff = g_HostageInfo[i].origin.x - vPlayer.x;
		float y_diff = g_HostageInfo[i].origin.y - vPlayer.y;
		float z_diff = g_HostageInfo[i].origin.z - vPlayer.z;

		float flOffset = atan(y_diff / x_diff);
		flOffset = flOffset * 180 / 3.141592654;

		if (x_diff < 0 && y_diff >= 0)
			flOffset += 180;
		else if (x_diff < 0 && y_diff < 0)
			flOffset += 180;
		else if (x_diff >= 0 && y_diff < 0)
			flOffset += 360;

		y_diff = -sqrtf(x_diff * x_diff + y_diff * y_diff);
		x_diff = 0;

		flOffset = (gHUD.m_vecAngles.y - flOffset) * 3.141592654;
		flOffset /= 180;

		float xnew_diff = x_diff * cos(flOffset) - y_diff * sin(flOffset);
		float ynew_diff = x_diff * sin(flOffset) + y_diff * cos(flOffset);

		float fRange;
		int iRadarRadius, iBaseDotSize;
		if (ScreenWidth < 640)
		{
			iRadarRadius = 64;
			fRange = 1024;
			iBaseDotSize = 1;
		}
		else
		{
			iRadarRadius = 128;
			fRange = 2048;
			iBaseDotSize = 2;
		}

		if (-y_diff > fRange)
		{
			float flScale = -y_diff / fRange;
			xnew_diff /= flScale;
			ynew_diff /= flScale;
		}

		int x = iRadarRadius / 2 + (int)(xnew_diff / 32);
		int y = iRadarRadius / 2 + (int)(ynew_diff / 32);

		if (x >= 0 && y >= 0 && x <= iRadarRadius && y <= iRadarRadius)
		{
			if (g_HostageInfo[i].radarflash != -1 && flTime > g_HostageInfo[i].radarflash && g_HostageInfo[i].radarflashes > 0)
			{
				float flDelay = 0.35f;
				if (g_HostageInfo[i].dead)
					flDelay = 0.15f;
				g_HostageInfo[i].radarflash = flTime + flDelay;
				g_HostageInfo[i].radarflashon = 1 - g_HostageInfo[i].radarflashon;
				g_HostageInfo[i].radarflashes--;
			}

			if (g_HostageInfo[i].radarflashon == 1 && g_HostageInfo[i].radarflashes > 0)
			{
				int r = 50, g = 50, b = 255;
				if (g_HostageInfo[i].dead)
				{
					r = 250; g = 25; b = 25;
				}
				DrawRadarDot(x, y, z_diff, iBaseDotSize, RADAR_HOSTAGE, r, g, b, 245);
			}
		}
	}

	DrawPlayerLocation();
}

void CHudHealth::DrawPlayerLocation(void)
{
	wchar_t *locString = vgui2::localize()->Find(g_PlayerExtraInfo[m_iPlayerNum].location);
	if (!locString)
		return;

	int center_x, center_y;
	if (ScreenWidth < 640)
	{
		center_x = 32;
		center_y = 64;
	}
	else
	{
		center_x = 64;
		center_y = 128;
	}

	int string_width, string_height;
	gHUD.m_VGUI2Print.GetStringSize(locString, &string_width, &string_height);
	int x = center_x - string_width / 2;
	int y = center_y + string_height / 2;
	if (x < 0)
		x = 0;

	gHUD.m_VGUI2Print.DrawVGUI2String(locString, x, y, g_LocationColor[0], g_LocationColor[1], g_LocationColor[2]);
}

void CHudHealth::UserCmd_TrackPlayer(void)
{
	if (m_iPlayerLastPointedAt >= 1 && m_iPlayerLastPointedAt <= 32)
		m_bTrackArray[m_iPlayerLastPointedAt - 1] = true;
}

void CHudHealth::UserCmd_ClearPlayers(void)
{
	for (int i = 0; i <= MAX_PLAYERS; i++)
		m_bTrackArray[i] = false;
}

void CHudHealth::UserCmd_DrawRadar(void)
{
	m_bDrawRadar = true;
}

void CHudHealth::UserCmd_HideRadar(void)
{
	m_bDrawRadar = false;
}

int CHudHealth::MsgFunc_Radar(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	float x, y, z;
	int iPlayerIndex = READ_BYTE();
	x = READ_COORD();
	y = READ_COORD();
	z = READ_COORD();
	g_PlayerExtraInfo[iPlayerIndex].origin = Vector(x, y, z);
	return 1;
}

int CHudHealth::MsgFunc_Account(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	int account;
	int iPlayerIndex = READ_BYTE();
	account = READ_LONG();
	if (iPlayerIndex >= 1 && iPlayerIndex <= MAX_PLAYERS)
		g_PlayerExtraInfo[iPlayerIndex].sb_account = account;
	return 1;
}

int CHudHealth::MsgFunc_HealthInfo(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	int health;
	int iPlayerIndex = READ_BYTE();
	health = READ_LONG();
	if (iPlayerIndex >= 1 && iPlayerIndex <= MAX_PLAYERS)
		g_PlayerExtraInfo[iPlayerIndex].sb_health = health;
	return 1;
}

void CHudHealth::GetAllPlayersInfo(void)
{
	for (int i = 1; i < MAX_PLAYERS; ++i)
	{
		gEngfuncs.pfnGetPlayerInfo(i, &g_PlayerInfoList[i]);
		if (g_PlayerInfoList[i].thisplayer)
			m_iPlayerNum = i;
	}
}

#define SCOREATTRIB_DEAD 1
#define SCOREATTRIB_BOMB 2
#define SCOREATTRIB_VIP  4
#define SCOREATTRIB_DEFUSER 8

int CHudHealth::MsgFunc_ScoreAttrib(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	short cl = READ_BYTE();
	short fl = READ_BYTE();
	if (cl >= 1 && cl <= MAX_PLAYERS)
	{
		g_PlayerExtraInfo[cl].dead = (fl & SCOREATTRIB_DEAD) != 0;
		g_PlayerExtraInfo[cl].has_c4 = (fl & SCOREATTRIB_BOMB) != 0;
		g_PlayerExtraInfo[cl].vip = (fl & SCOREATTRIB_VIP) != 0;
		g_PlayerExtraInfo[cl].has_defuse_kit = (fl & SCOREATTRIB_DEFUSER) != 0;
	}
	return 1;
}

extern cvar_t *cl_minmodels;
extern cvar_t *cl_min_ct;
extern cvar_t *cl_min_t;
extern char *sPlayerModelFiles[];
bool BIsValidCTModelIndex(int i);
bool BIsValidTModelIndex(int i);
void CreateCorpse(Vector vOrigin, Vector vAngles, const char *pModel, float flAnimTime, int iSequence, int iBody);

int CHudHealth::MsgFunc_ClCorpse(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);

	char szModel[64];
	Vector vOrigin, vAngles;
	float flAnimTime;
	int iSequence, iBody, iTeam, iIndex;

	char *pModel = READ_STRING();

	vOrigin.x = READ_LONG() / 128.0f;
	vOrigin.y = READ_LONG() / 128.0f;
	vOrigin.z = READ_LONG() / 128.0f;

	vAngles.x = READ_COORD();
	vAngles.y = READ_COORD();
	vAngles.z = READ_COORD();

	flAnimTime = READ_LONG() / 100.0f + gEngfuncs.GetClientTime();
	iSequence = READ_BYTE();
	iBody = READ_BYTE();
	iTeam = READ_BYTE();
	iIndex = READ_BYTE();

	if (!cl_minmodels || !cl_minmodels->value)
	{
		if (strstr(pModel, "models/"))
			snprintf(szModel, sizeof szModel, "%s", pModel);
		else
			snprintf(szModel, sizeof szModel, "models/player/%s/%s.mdl", pModel, pModel);
	}
	else
	{
		switch (iTeam)
		{
		case 1:
			if (cl_min_t && BIsValidTModelIndex((int)cl_min_t->value))
				snprintf(szModel, sizeof szModel, "%s", sPlayerModelFiles[(int)cl_min_t->value]);
			else
				snprintf(szModel, sizeof szModel, "models/player/leet/leet.mdl");
			break;
		case 2:
			if (g_PlayerExtraInfo[iIndex].vip)
				snprintf(szModel, sizeof szModel, "models/player/vip/vip.mdl");
			else if (cl_min_ct && BIsValidCTModelIndex((int)cl_min_ct->value))
				snprintf(szModel, sizeof szModel, "%s", sPlayerModelFiles[(int)cl_min_ct->value]);
			else
				snprintf(szModel, sizeof szModel, "models/player/gign/gign.mdl");
			break;
		default:
			snprintf(szModel, sizeof szModel, "models/player/player.mdl");
			break;
		}
	}

	szModel[sizeof szModel - 1] = 0;
	CreateCorpse(vOrigin, vAngles, szModel, flAnimTime, iSequence, iBody);
	return 1;
}

DECLARE_MESSAGE(m_careerTaskTimer, TaskTime);

int CHudCareerTaskTimer::Init(void)
{
	HOOK_MESSAGE(TaskTime);
	gHUD.AddHudElem(this);
	Reset();
	return 1;
}

int CHudCareerTaskTimer::VidInit(void)
{
	m_HUD_stopwatch = gHUD.GetSpriteIndex("stopwatch");
	return 1;
}

void CHudCareerTaskTimer::Reset(void)
{
	m_iFlags |= HUD_ACTIVE;
	m_fFade = 0;
	m_flTimeEnd = 0;
	m_flNewPeriod = -1;
	m_flNextToggle = 0;
	m_bPanicColor = 0;
	m_bTaskComplete = false;
	m_bCountdown = false;
	m_flFadeDelay = 0;
	m_flFadeStart = 0;
	m_flAlpha = 1;
}

int CHudCareerTaskTimer::Draw(float flTime)
{
	int r, g, b;

	if (!g_pCareerUI || !g_pCareerUI->IsPlayingMatch() || !g_pCareerUI->GetWinfastLength())
		return 1;

	if (m_flNewPeriod == -1)
		return 1;

	if (!m_bCountdown)
	{
		m_flTimeEnd = flTime - m_flNewPeriod;
	}
	else
	{
		if (m_flNewPeriod > 0)
		{
			m_flTimeEnd = flTime + m_flNewPeriod;
			m_flNewPeriod = 0;
		}
	}

	if (gHUD.m_iHideHUDDisplay & HIDEHUD_TIMER)
		return 1;

	if (gViewPortInterface && gViewPortInterface->IsSpectatorGUIVisible())
		return 1;

	int timer = (int)(m_flTimeEnd - flTime);
	if (!m_bCountdown)
		timer = -(int)m_flNewPeriod;

	if (timer <= 0)
	{
		timer = 0;
		m_bPanicColor = 1;
	}
	else if (timer <= 2)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.05;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 5)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.1;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 10)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.2;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 20)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.4;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}
	else if (timer <= 30)
	{
		if (flTime > m_flNextToggle)
		{
			m_flNextToggle = flTime + 0.8;
			m_bPanicColor = 1 - m_bPanicColor;
		}
	}

	int timer_m = timer / 60;
	int timer_s = timer % 60;

	if (m_bTaskComplete)
	{
		UnpackRGB(r, g, b, RGB_GREENISH);
		ScaleColors(r, g, b, MIN_ALPHA);
	}
	else if (m_bPanicColor)
	{
		UnpackRGB(r, g, b, RGB_REDISH);
	}
	else
	{
		UnpackRGB(r, g, b, RGB_YELLOWISH);
		ScaleColors(r, g, b, MIN_ALPHA);
	}

	if (m_flFadeDelay)
	{
		m_flFadeStart = flTime + m_flFadeDelay;
		m_flFadeDelay = 0;
	}

	if (m_flFadeStart && flTime > m_flFadeStart)
	{
		m_flAlpha = 1.0f - (flTime - m_flFadeStart) / 3.0f;
		if (m_flAlpha < 0)
			m_flAlpha = 0;
		ScaleColors(r, g, b, m_flAlpha * 255);
	}

	int x = (ScreenWidth - gHUD.GetSpriteWidth(gHUD.m_HUD_number_0) * (ScreenWidth < 640 ? 5 : 4)) / 2;
	int y;
	if (gHUD.m_iWeaponBits & (1 << WEAPON_SUIT))
		y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;
	else
		y = 42;

	y -= gHUD.m_iFontHeight + gHUD.m_iFontHeight / 2;

	if (ScreenWidth >= 400)
	{
		SPR_Set(gHUD.GetSprite(m_HUD_stopwatch), r, g, b);
		SPR_DrawAdditive(0, x - (gHUD.GetSpriteRect(m_HUD_stopwatch).right - gHUD.GetSpriteRect(m_HUD_stopwatch).left),
			y, &gHUD.GetSpriteRect(m_HUD_stopwatch));
	}

	int yc = y - (gHUD.m_iFontEngineHeight - gHUD.m_iFontHeight) / 2 - 1;

	x = gHUD.DrawHudNumber(x, y, DHN_2DIGITS | DHN_DRAWZERO, timer_m, r, g, b);
	x = gHUD.DrawHudString(x, yc, ScreenWidth - 1, ":", r, g, b);
	x = gHUD.DrawHudNumber(x, y, DHN_2DIGITS | DHN_DRAWZERO | DHN_PADZERO, timer_s, r, g, b);

	return 1;
}

int CHudCareerTaskTimer::MsgFunc_TaskTime(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	m_flNewPeriod = READ_SHORT();
	m_bCountdown = READ_BYTE() != 0;
	int fadeOutDelay = READ_BYTE();
	m_bPanicColor = 0;

	m_bTaskComplete = m_flNewPeriod < -1;
	m_flFadeStart = 0;
	m_flFadeDelay = fadeOutDelay;
	m_flAlpha = 1;
	m_flNextToggle = 0;
	return 1;
}
