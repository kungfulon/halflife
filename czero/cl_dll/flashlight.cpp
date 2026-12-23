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
// flashlight.cpp
//
// implementation of CHudFlashlight class
//

#include "hud.h"
#include "cl_util.h"
#include "triangleapi.h"
#include "parsemsg.h"

#include <string.h>
#include <stdio.h>
#include "vgui/iczeroviewport.h"
#include "r_studioint.h"
#include "pm_shared.h"

extern engine_studio_api_t IEngineStudio;
extern float g_iFogColor[3];
extern float g_flFogDensity;
extern float g_flFogStartDistance;
extern float g_flFogStopDistance;
extern int g_iFogSkybox;
extern bool g_bRenderFog;



DECLARE_MESSAGE(m_Flash, FlashBat)
DECLARE_MESSAGE(m_Flash, Flashlight)

#define BAT_NAME "sprites/%d_Flashlight.spr"

int CHudFlashlight::Init(void)
{
	m_fFade = 0;
	m_fOn = 0;
	m_iconAlpha = 225;
	m_blinkIcon = false;

	HOOK_MESSAGE(Flashlight);
	HOOK_MESSAGE(FlashBat);

	m_iFlags |= HUD_ACTIVE;

	gHUD.AddHudElem(this);

	return 1;
};

void CHudFlashlight::Reset(void)
{
	m_fFade = 0;
	m_fOn = 0;
	m_iconAlpha = 225;
	m_blinkIcon = false;
}

int CHudFlashlight::VidInit(void)
{
	int HUD_flash_empty = gHUD.GetSpriteIndex( "flash_empty" );
	int HUD_flash_full = gHUD.GetSpriteIndex( "flash_full" );
	int HUD_flash_beam = gHUD.GetSpriteIndex( "flash_beam" );

	m_hSprite1 = gHUD.GetSprite(HUD_flash_empty);
	m_hSprite2 = gHUD.GetSprite(HUD_flash_full);
	m_hBeam = gHUD.GetSprite(HUD_flash_beam);
	m_prc1 = &gHUD.GetSpriteRect(HUD_flash_empty);
	m_prc2 = &gHUD.GetSpriteRect(HUD_flash_full);
	m_prcBeam = &gHUD.GetSpriteRect(HUD_flash_beam);
	m_iWidth = m_prc2->right - m_prc2->left;

	return 1;
};

int CHudFlashlight:: MsgFunc_FlashBat(const char *pszName,  int iSize, void *pbuf )
{

	
	BEGIN_READ( pbuf, iSize );
	int x = READ_BYTE();
	m_iBat = x;
	m_flBat = ((float)x)/100.0;

	return 1;
}

int CHudFlashlight:: MsgFunc_Flashlight(const char *pszName,  int iSize, void *pbuf )
{

	BEGIN_READ( pbuf, iSize );
	m_fOn = READ_BYTE();
	int x = READ_BYTE();
	m_iBat = x;
	m_flBat = ((float)x)/100.0;

	return 1;
}

int CHudFlashlight::Draw(float flTime)
{
	int r, g, b, x, y, a;
	wrect_t rc;

	if (!(gHUD.m_iWeaponBits & (1<<WEAPON_SUIT)))
		return 1;

	if ( gHUD.m_iHideHUDDisplay & (HIDEHUD_FLASHLIGHT | HIDEHUD_ALL) )
	{
		if ( gHUD.m_iHideHUDDisplay & HIDEHUD_FLASHLIGHT )
			m_blinkIcon = true;
		return 1;
	}

	if (m_blinkIcon)
	{
		m_nextBlinkTime = gEngfuncs.GetClientTime() + 0.25f;
		m_blinkStopTime = gEngfuncs.GetClientTime() + 2.0f;
		m_blinkIcon = false;
	}

	float curTime = gEngfuncs.GetClientTime();
	if (curTime > m_blinkStopTime)
	{
		if (m_fOn)
			m_iconAlpha = 225;
		else
			m_iconAlpha = MIN_ALPHA;
	}
	else if (curTime > m_nextBlinkTime)
	{
		if (m_iconAlpha > 0)
			m_iconAlpha = 0;
		else if (m_fOn)
			m_iconAlpha = 225;
		else
			m_iconAlpha = MIN_ALPHA;
		m_nextBlinkTime = curTime + 0.25f;
	}

	a = (int)m_iconAlpha;
	if (m_flBat < 0.20)
		UnpackRGB(r,g,b, RGB_REDISH);
	else
		UnpackRGB(r,g,b, RGB_YELLOWISH);

	ScaleColors(r, g, b, a);

	y = (m_prc1->bottom - m_prc2->top)/2;
	x = ScreenWidth - m_iWidth - m_iWidth/2 ;

	// Draw the flashlight casing
	SPR_Set(m_hSprite1, r, g, b );
	SPR_DrawAdditive( 0,  x, y, m_prc1);

	if ( m_fOn )
	{  // draw the flashlight beam
		x = ScreenWidth - m_iWidth/2;

		SPR_Set( m_hBeam, r, g, b );
		SPR_DrawAdditive( 0, x, y, m_prcBeam );
	}

	// draw the flashlight energy level
	x = ScreenWidth - m_iWidth - m_iWidth/2 ;
	int iOffset = m_iWidth * (1.0 - m_flBat);
	if (iOffset < m_iWidth)
	{
		rc = *m_prc2;
		rc.left += iOffset;

		SPR_Set(m_hSprite2, r, g, b );
		SPR_DrawAdditive( 0, x + iOffset, y, &rc);
	}


	return 1;
}
DECLARE_MESSAGE(m_NightVision, NightVision)

int CHudNightVision::Init()
{
	m_Fade = 0;
	m_On = false;
	m_iconAlpha = 225;
	m_blinkIcon = true;

	HOOK_MESSAGE(NightVision);
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem(this);
	return 1;
}

void CHudNightVision::Reset()
{
	m_Fade = 0;
	m_On = false;
	m_iconAlpha = 225;
	m_blinkIcon = true;
}

int CHudNightVision::VidInit()
{
	int i = gHUD.GetSpriteIndex("icon_nightvision");
	m_hSprite1 = gHUD.GetSprite(i);
	m_prc1 = &gHUD.GetSpriteRect(i);
	return 1;
}

int CHudNightVision::MsgFunc_NightVision(const char *pszName, int iSize, void *pbuf)
{
	static bool oldRenderFog = g_bRenderFog;
	static int oldFogSkybox = g_iFogSkybox;
	static float oldFogDensity = g_flFogDensity;
	static float oldFogColorRed = g_iFogColor[0];
	static float oldFogColorGreen = g_iFogColor[1];
	static float oldFogColorBlue = g_iFogColor[2];
	static float oldFogStartDistance = g_flFogStartDistance;
	static float oldFogStopDistance = g_flFogStopDistance;

	BEGIN_READ(pbuf, iSize);
	int on = READ_BYTE();
	if (on == 2)
		return 1;

	m_On = on != 0;
	if (m_On)
	{
		oldRenderFog = g_bRenderFog;
		oldFogSkybox = g_iFogSkybox;
		oldFogDensity = g_flFogDensity;
		oldFogColorRed = g_iFogColor[0];
		oldFogColorGreen = g_iFogColor[1];
		oldFogColorBlue = g_iFogColor[2];
		oldFogStartDistance = g_flFogStartDistance;
		oldFogStopDistance = g_flFogStopDistance;

		g_bRenderFog = true;
		g_flFogDensity = 0.0025f;
		g_iFogSkybox = 1;
		g_iFogColor[0] = 0;
		g_iFogColor[1] = 1;
		g_iFogColor[2] = 0;
		g_flFogStartDistance = 200;
		g_flFogStopDistance = 350;
	}
	else
	{
		g_bRenderFog = oldRenderFog;
		g_iFogSkybox = oldFogSkybox;
		g_flFogDensity = oldFogDensity;
		g_iFogColor[0] = oldFogColorRed;
		g_iFogColor[1] = oldFogColorGreen;
		g_iFogColor[2] = oldFogColorBlue;
		g_flFogStartDistance = oldFogStartDistance;
		g_flFogStopDistance = oldFogStopDistance;
	}

	gEngfuncs.pfnSetFilterMode(on);
	gEngfuncs.pfnSetFilterColor(0.1f, 0.9f, 0.1f);
	gEngfuncs.pfnSetFilterBrightness(0.65f);
	return 1;
}

int CHudNightVision::Draw(float flTime)
{
	int r, g, b, x, y, a = 225;
	if (gHUD.m_iHideHUDDisplay & (HIDEHUD_ALL | HIDEHUD_NIGHTVISION))
	{
		m_blinkIcon = true;
		return 1;
	}

	if (m_blinkIcon)
	{
		m_nextBlinkTime = gEngfuncs.GetClientTime() + 0.25f;
		m_blinkStopTime = gEngfuncs.GetClientTime() + 2.0f;
		m_blinkIcon = false;
	}

	float curTime = gEngfuncs.GetClientTime();
	if (curTime > m_blinkStopTime)
	{
		m_iconAlpha = a;
	}
	else if (curTime > m_nextBlinkTime)
	{
		if (m_iconAlpha > 0)
			m_iconAlpha = 0;
		else
			m_iconAlpha = a;
		m_nextBlinkTime = curTime + 0.25f;
	}

	UnpackRGB(r, g, b, RGB_YELLOWISH);
	ScaleColors(r, g, b, m_iconAlpha);

	int width = m_prc1->right - m_prc1->left;
	y = (m_prc1->bottom - m_prc1->top) / 2 + 30.0f;
	x = ScreenWidth - width - width / 2 + 11;

	SPR_Set(m_hSprite1, r, g, b);
	SPR_DrawAdditive(0, x, y, m_prc1);
	return 1;
}

DECLARE_MESSAGE(m_SniperLaser, SniperLaser)

int CHudSniperLaser::Init()
{
	m_Fade = 0;
	m_On = false;

	HOOK_MESSAGE(SniperLaser);
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem(this);
	return 1;
}

void CHudSniperLaser::Reset()
{
	m_Fade = 0;
	m_On = false;
}

int CHudSniperLaser::VidInit()
{
	return 1;
}

int CHudSniperLaser::MsgFunc_SniperLaser(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	int on = READ_BYTE();
	m_On = on != 0;

	gEngfuncs.pfnSetFilterMode(on);
	gEngfuncs.pfnSetFilterColor(0.9f, 0.1f, 0.1f);
	gEngfuncs.pfnSetFilterBrightness(0.65f);
	return 1;
}

int CHudSniperLaser::Draw(float flTime)
{
	return 1;
}

DECLARE_MESSAGE(m_FiberCamera, FiberCamera)

int CHudFiberCamera::Init()
{
	m_On = false;

	HOOK_MESSAGE(FiberCamera);
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem(this);
	return 1;
}

CHudFiberCamera::~CHudFiberCamera()
{
	delete m_hTL;
	delete m_hT;
	delete m_hTR;
	delete m_hL;
	delete m_hR;
	delete m_hBL;
	delete m_hB;
	delete m_hBR;
	delete m_hTL2;
	delete m_hT2;
	delete m_hTR2;
	delete m_hL2;
	delete m_hR2;
	delete m_hBL2;
	delete m_hB2;
	delete m_hBR2;
	delete m_hTL3;
	delete m_hT3;
	delete m_hTR3;
	delete m_hL3;
	delete m_hR3;
	delete m_hBL3;
	delete m_hB3;
	delete m_hBR3;
	delete m_hHor;
	delete m_hVer;
}

void CHudFiberCamera::Reset()
{
	m_On = false;
}

int CHudFiberCamera::VidInit()
{
	m_hTL = new wrect_t;
	m_hT = new wrect_t;
	m_hTR = new wrect_t;
	m_hL = new wrect_t;
	m_hR = new wrect_t;
	m_hBL = new wrect_t;
	m_hB = new wrect_t;
	m_hBR = new wrect_t;
	m_hTL2 = new wrect_t;
	m_hT2 = new wrect_t;
	m_hTR2 = new wrect_t;
	m_hL2 = new wrect_t;
	m_hR2 = new wrect_t;
	m_hBL2 = new wrect_t;
	m_hB2 = new wrect_t;
	m_hBR2 = new wrect_t;
	m_hTL3 = new wrect_t;
	m_hT3 = new wrect_t;
	m_hTR3 = new wrect_t;
	m_hL3 = new wrect_t;
	m_hR3 = new wrect_t;
	m_hBL3 = new wrect_t;
	m_hB3 = new wrect_t;
	m_hBR3 = new wrect_t;
	m_hHor = new wrect_t;
	m_hVer = new wrect_t;

	m_hTopLeftSmall = SPR_Load("sprites/top_left_small.spr");
	m_hTopRightSmall = SPR_Load("sprites/top_right_small.spr");
	m_hBottomLeftSmall = SPR_Load("sprites/bottom_left_small.spr");
	m_hBottomRightSmall = SPR_Load("sprites/bottom_right_small.spr");

	int HUD_scope_tl = gHUD.GetSpriteIndex("top_left");
	int HUD_scope_t = gHUD.GetSpriteIndex("top");
	int HUD_scope_tr = gHUD.GetSpriteIndex("top_right");
	int HUD_scope_l = gHUD.GetSpriteIndex("left");
	int HUD_scope_r = gHUD.GetSpriteIndex("right");
	int HUD_scope_bl = gHUD.GetSpriteIndex("bottom_left");
	int HUD_scope_b = gHUD.GetSpriteIndex("bottom");
	int HUD_scope_br = gHUD.GetSpriteIndex("bottom_right");

	m_hTL->left = 0; m_hTL->top = 0; m_hTL->right = 192; m_hTL->bottom = 112;
	m_hT->left = 0; m_hT->top = 0; m_hT->right = 256; m_hT->bottom = 112;
	m_hTR->left = 0; m_hTR->top = 0; m_hTR->right = 192; m_hTR->bottom = 112;
	m_hL->left = 0; m_hL->top = 0; m_hL->right = 192; m_hL->bottom = 256;
	m_hR->left = 0; m_hR->top = 0; m_hR->right = 192; m_hR->bottom = 256;
	m_hBL->left = 0; m_hBL->top = 0; m_hBL->right = 192; m_hBL->bottom = 112;
	m_hB->left = 0; m_hB->top = 0; m_hB->right = 256; m_hB->bottom = 112;
	m_hBR->left = 0; m_hBR->top = 0; m_hBR->right = 192; m_hBR->bottom = 112;

	m_hTopLeft = SPR_Load("sprites/top_left.spr");
	m_hTop = SPR_Load("sprites/top.spr");
	m_hTopRight = SPR_Load("sprites/top_right.spr");
	m_hLeft = SPR_Load("sprites/left.spr");
	m_hRight = SPR_Load("sprites/right.spr");
	m_hBottomLeft = SPR_Load("sprites/bottom_left.spr");
	m_hBottom = SPR_Load("sprites/bottom.spr");
	m_hBottomRight = SPR_Load("sprites/bottom_right.spr");

	int HUD_scope_tl2 = gHUD.GetSpriteIndex("top_left2");
	int HUD_scope_t2 = gHUD.GetSpriteIndex("top2");
	int HUD_scope_tr2 = gHUD.GetSpriteIndex("top_right2");
	int HUD_scope_l2 = gHUD.GetSpriteIndex("left2");
	int HUD_scope_r2 = gHUD.GetSpriteIndex("right2");
	int HUD_scope_bl2 = gHUD.GetSpriteIndex("bottom_left2");
	int HUD_scope_b2 = gHUD.GetSpriteIndex("bottom2");
	int HUD_scope_br2 = gHUD.GetSpriteIndex("bottom_right2");

	m_hTL2->left = 0; m_hTL2->top = 0; m_hTL2->right = 256; m_hTL2->bottom = 172;
	m_hT2->left = 0; m_hT2->top = 0; m_hT2->right = 256; m_hT2->bottom = 172;
	m_hTR2->left = 0; m_hTR2->top = 0; m_hTR2->right = 256; m_hTR2->bottom = 172;
	m_hL2->left = 0; m_hL2->top = 0; m_hL2->right = 256; m_hL2->bottom = 256;
	m_hR2->left = 0; m_hR2->top = 0; m_hR2->right = 256; m_hR2->bottom = 256;
	m_hBL2->left = 0; m_hBL2->top = 0; m_hBL2->right = 256; m_hBL2->bottom = 172;
	m_hB2->left = 0; m_hB2->top = 0; m_hB2->right = 256; m_hB2->bottom = 172;
	m_hBR2->left = 0; m_hBR2->top = 0; m_hBR2->right = 256; m_hBR2->bottom = 172;

	m_hTopLeft2 = SPR_Load("sprites/top_left2.spr");
	m_hTop2 = SPR_Load("sprites/top2.spr");
	m_hTopRight2 = SPR_Load("sprites/top_right2.spr");
	m_hLeft2 = SPR_Load("sprites/left2.spr");
	m_hRight2 = SPR_Load("sprites/right2.spr");
	m_hBottomLeft2 = SPR_Load("sprites/bottom_left2.spr");
	m_hBottom2 = SPR_Load("sprites/bottom2.spr");
	m_hBottomRight2 = SPR_Load("sprites/bottom_right2.spr");

	int HUD_scope_tl3 = gHUD.GetSpriteIndex("top_left3");
	int HUD_scope_t3 = gHUD.GetSpriteIndex("top3");
	int HUD_scope_tr3 = gHUD.GetSpriteIndex("top_right3");
	int HUD_scope_l3 = gHUD.GetSpriteIndex("left3");
	int HUD_scope_r3 = gHUD.GetSpriteIndex("right3");
	int HUD_scope_bl3 = gHUD.GetSpriteIndex("bottom_left3");
	int HUD_scope_b3 = gHUD.GetSpriteIndex("bottom3");
	int HUD_scope_br3 = gHUD.GetSpriteIndex("bottom_right3");

	m_hTL3->left = 0; m_hTL3->top = 0; m_hTL3->right = 256; m_hTL3->bottom = 256;
	m_hT3->left = 0; m_hT3->top = 0; m_hT3->right = 256; m_hT3->bottom = 256;
	m_hTR3->left = 0; m_hTR3->top = 0; m_hTR3->right = 256; m_hTR3->bottom = 256;
	m_hL3->left = 0; m_hL3->top = 0; m_hL3->right = 256; m_hL3->bottom = 256;
	m_hR3->left = 0; m_hR3->top = 0; m_hR3->right = 256; m_hR3->bottom = 256;
	m_hBL3->left = 0; m_hBL3->top = 0; m_hBL3->right = 256; m_hBL3->bottom = 256;
	m_hB3->left = 0; m_hB3->top = 0; m_hB3->right = 256; m_hB3->bottom = 256;
	m_hBR3->left = 0; m_hBR3->top = 0; m_hBR3->right = 256; m_hBR3->bottom = 256;

	m_hTopLeft3 = SPR_Load("sprites/top_left3.spr");
	m_hTop3 = SPR_Load("sprites/top3.spr");
	m_hTopRight3 = SPR_Load("sprites/top_right3.spr");
	m_hLeft3 = SPR_Load("sprites/left3.spr");
	m_hRight3 = SPR_Load("sprites/right3.spr");
	m_hBottomLeft3 = SPR_Load("sprites/bottom_left3.spr");
	m_hBottom3 = SPR_Load("sprites/bottom3.spr");
	m_hBottomRight3 = SPR_Load("sprites/bottom_right3.spr");

	int HUD_horizontal = gHUD.GetSpriteIndex("horizontal");
	int HUD_vertical = gHUD.GetSpriteIndex("vertical");

	m_hHor->left = 0; m_hHor->top = 0; m_hHor->right = 256; m_hHor->bottom = 32;
	m_hVer->left = 0; m_hVer->top = 0; m_hVer->right = 40; m_hVer->bottom = 256;

	m_hHorizontal = SPR_Load("sprites/horizontal.spr");
	m_hVertical = SPR_Load("sprites/vertical.spr");

	return 1;
}

int CHudFiberCamera::MsgFunc_FiberCamera(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	int on = READ_BYTE();
	m_On = on != 0;

	if (m_On)
	{
		g_iUser2 = READ_SHORT();
		viewOrigin.x = READ_COORD();
		viewOrigin.y = READ_COORD();
		viewOrigin.z = READ_COORD();
		viewAngles.x = READ_COORD();
		viewAngles.y = READ_COORD();
		viewAngles.z = READ_COORD();

		if (viewAngles.x > 180)
			viewAngles.x -= 360;
		if (viewAngles.x < -180)
			viewAngles.x += 360;

		gHUD.m_Spectator.SetModes(OBS_IN_EYE, -1);
		firstTime = true;
	}
	else
	{
		g_iUser1 = 0;
		g_iUser2 = 0;
	}
	return 1;
}

int CHudFiberCamera::Draw(float flTime)
{
	if (!IEngineStudio.IsHardware())
		return 1;

	if (!m_On)
		return 1;

	int x = ScreenWidth / 2;
	int y = ScreenHeight / 2;

	if (ScreenWidth >= 1024)
	{
		SPR_Set(m_hTopLeft3, 255, 255, 255);
		SPR_DrawHoles(0, x - 384, y - 384, m_hTL3);

		SPR_Set(m_hTop3, 255, 255, 255);
		SPR_DrawHoles(0, x - 128, y - 384, m_hT3);

		SPR_Set(m_hTopRight3, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y - 384, m_hTR3);

		SPR_Set(m_hLeft3, 255, 255, 255);
		SPR_DrawHoles(0, x - 384, y - 128, m_hL3);

		SPR_Set(m_hRight3, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y - 128, m_hR3);

		SPR_Set(m_hBottomLeft3, 255, 255, 255);
		SPR_DrawHoles(0, x - 384, y + 128, m_hBL3);

		SPR_Set(m_hBottom3, 255, 255, 255);
		SPR_DrawHoles(0, x - 128, y + 128, m_hB3);

		SPR_Set(m_hBottomRight3, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y + 128, m_hBR3);
	}
	else if (ScreenWidth >= 800)
	{
		SPR_Set(m_hTopLeft2, 255, 255, 255);
		SPR_DrawHoles(0, x - 384, y - 300, m_hTL2);

		SPR_Set(m_hTop2, 255, 255, 255);
		SPR_DrawHoles(0, x - 128, y - 300, m_hT2);

		SPR_Set(m_hTopRight2, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y - 300, m_hTR2);

		SPR_Set(m_hLeft2, 255, 255, 255);
		SPR_DrawHoles(0, x - 384, y - 128, m_hL2);

		SPR_Set(m_hRight2, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y - 128, m_hR2);

		SPR_Set(m_hBottomLeft2, 255, 255, 255);
		SPR_DrawHoles(0, x - 384, y + 128, m_hBL2);

		SPR_Set(m_hBottom2, 255, 255, 255);
		SPR_DrawHoles(0, x - 128, y + 128, m_hB2);

		SPR_Set(m_hBottomRight2, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y + 128, m_hBR2);
	}
	else if (ScreenWidth >= 640)
	{
		SPR_Set(m_hTopLeft, 255, 255, 255);
		SPR_DrawHoles(0, x - 320, y - 240, m_hTL);

		SPR_Set(m_hTop, 255, 255, 255);
		SPR_DrawHoles(0, x - 128, y - 240, m_hT);

		SPR_Set(m_hTopRight, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y - 240, m_hTR);

		SPR_Set(m_hLeft, 255, 255, 255);
		SPR_DrawHoles(0, x - 320, y - 128, m_hL);

		SPR_Set(m_hRight, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y - 128, m_hR);

		SPR_Set(m_hBottomLeft, 255, 255, 255);
		SPR_DrawHoles(0, x - 320, y + 128, m_hBL);

		SPR_Set(m_hBottom, 255, 255, 255);
		SPR_DrawHoles(0, x - 128, y + 128, m_hB);

		SPR_Set(m_hBottomRight, 255, 255, 255);
		SPR_DrawHoles(0, x + 128, y + 128, m_hBR);
	}
	else if (ScreenWidth >= 512)
	{
		SPR_Set(m_hTopLeftSmall, 255, 255, 255);
		SPR_DrawHoles(0, 0, 0, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("top_left")));

		SPR_Set(m_hTopRightSmall, 255, 255, 255);
		SPR_DrawHoles(0, x, 0, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("top_right")));

		SPR_Set(m_hBottomLeftSmall, 255, 255, 255);
		SPR_DrawHoles(0, 0, y, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("bottom_left")));

		SPR_Set(m_hBottomRightSmall, 255, 255, 255);
		SPR_DrawHoles(0, x, y, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("bottom_right")));
	}
	else
	{
		SPR_Set(m_hTopLeftSmall, 255, 255, 255);
		SPR_DrawHoles(0, -48, 0, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("top_left")));

		SPR_Set(m_hTopRightSmall, 255, 255, 255);
		SPR_DrawHoles(0, x, 0, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("top_right")));

		SPR_Set(m_hBottomLeftSmall, 255, 255, 255);
		SPR_DrawHoles(0, -48, y - 32, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("bottom_left")));

		SPR_Set(m_hBottomRightSmall, 255, 255, 255);
		SPR_DrawHoles(0, x, y - 32, &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("bottom_right")));
	}

	int min_x, max_x;
	int min_y, max_y;

	if (ScreenWidth >= 1024)
	{
		min_x = x - 384;
		max_x = x + 384;
		min_y = y - 384;
		max_y = y + 384;
	}
	else if (ScreenWidth >= 800)
	{
		min_x = x - 384;
		max_x = x + 384;
		min_y = y - 300;
		max_y = y + 300;
	}

	// The shipped HUD selects border bounds at 800 and above but
	// enters this block for every width over 640. The two horizontal
	// limits are indeterminate at unsupported widths 641 through 799.
	if (ScreenWidth > 640)
	{
		int i;
		int iAcross = ScreenWidth / 256 + 1;
		int iDown = ScreenHeight / 256 + 1;
		int iCurrentY = min_y - 32;

		if (ScreenWidth > 1024)
		{
			while (iCurrentY > 0)
			{
				for (i = 0; i < iAcross; i++)
				{
					SPR_Set(m_hHorizontal, 255, 255, 255);
					SPR_Draw(0, i * 256, iCurrentY, m_hHor);
				}
				iCurrentY -= 32;
			}

			for (i = 0; i < iAcross; i++)
			{
				SPR_Set(m_hHorizontal, 255, 255, 255);
				SPR_Draw(0, i * 256, 0, m_hHor);
			}

			iCurrentY = max_y;
			while (iCurrentY < ScreenHeight)
			{
				for (i = 0; i < iAcross; i++)
				{
					SPR_Set(m_hHorizontal, 255, 255, 255);
					SPR_Draw(0, i * 256, iCurrentY, m_hHor);
				}
				iCurrentY += 32;
			}
		}

		int iCurrentX = min_x - 40;
		while (iCurrentX > 0)
		{
			for (i = 0; i < iDown; i++)
			{
				SPR_Set(m_hVertical, 255, 255, 255);
				SPR_Draw(0, iCurrentX, i * 256, m_hVer);
			}
			iCurrentX -= 40;
		}

		for (i = 0; i < iDown; i++)
		{
			SPR_Set(m_hVertical, 255, 255, 255);
			SPR_Draw(0, 0, i * 256, m_hVer);
		}

		iCurrentX = max_x;
		while (iCurrentX < ScreenWidth)
		{
			for (i = 0; i < iDown; i++)
			{
				SPR_Set(m_hVertical, 255, 255, 255);
				SPR_Draw(0, iCurrentX, i * 256, m_hVer);
			}
			iCurrentX += 40;
		}
	}

	return 1;
}

DECLARE_MESSAGE(m_HudIcons, HudIcons)

int CHudIcons::Init()
{
	m_icons = 0;
	m_iconsCorrectWeapon = 0;
	m_iconsInPosition = 0;

	HOOK_MESSAGE(HudIcons);
	m_iFlags |= HUD_ACTIVE;
	gHUD.AddHudElem(this);
	return 1;
}

void CHudIcons::Reset()
{
	m_icons = 0;
}

bool CHudIcons::HasIcons()
{
	return m_icons != 0;
}

int CHudIcons::VidInit()
{
	m_hBlowtorchSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_blowtorch"));
	m_hBriefcaseSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_briefcase"));
	m_hCameraSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_camera"));
	m_hFiberCameraSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_fibercamera"));
	m_hRadioSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_radio"));
	m_hRadioBombSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_radiocontrolledbomb"));
	m_hStealthSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_stealth"));
	m_hSyringeSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_syringe"));
	m_hZiplineSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_zipline"));
	m_hBombDefuseSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_bombdefuse"));
	m_hHostageZoneSprite = gHUD.GetSprite(gHUD.GetSpriteIndex("icon_hostagezone"));

	m_hBlowtorchSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_blowtorch"));
	m_hBriefcaseSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_briefcase"));
	m_hCameraSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_camera"));
	m_hFiberCameraSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_fibercamera"));
	m_hRadioSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_radio"));
	m_hRadioBombSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_radiocontrolledbomb"));
	m_hStealthSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_stealth"));
	m_hSyringeSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_syringe"));
	m_hZiplineSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_zipline"));
	m_hBombDefuseSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_bombdefuse"));
	m_hHostageZoneSpriteRect = &gHUD.GetSpriteRect(gHUD.GetSpriteIndex("icon_hostagezone"));

	return 1;
}

int CHudIcons::MsgFunc_HudIcons(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	m_icons = READ_SHORT();
	m_iconsCorrectWeapon = READ_SHORT();
	m_iconsInPosition = READ_SHORT();
	return 1;
}

int CHudIcons::Draw(float flTime)
{
	if (gHUD.m_iHideHUDDisplay & HIDEHUD_ALL || !m_icons)
		return 1;

	int r, g, b, a = 255;
	int y = 80;
	int iconspacing = 65;

	if (m_icons & HUDICON_BLOWTORCH)
	{
		y += iconspacing;
		r = 255; g = 0; b = 0;
		if ((m_iconsCorrectWeapon & HUDICON_BLOWTORCH) && (m_iconsInPosition & HUDICON_BLOWTORCH))
		{
			r = 0; g = 255; b = 0;
		}
		else if ((m_iconsCorrectWeapon & HUDICON_BLOWTORCH) || (m_iconsInPosition & HUDICON_BLOWTORCH))
		{
			r = 255; g = 128; b = 0;
		}

		ScaleColors(r, g, b, a);
		SPR_Set(m_hBlowtorchSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hBlowtorchSpriteRect);
	}

	if (m_icons & HUDICON_HOSTAGEZONE)
	{
		y += iconspacing;
		r = 0; g = 255; b = 0;

		ScaleColors(r, g, b, a);
		SPR_Set(m_hHostageZoneSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hHostageZoneSpriteRect);
	}

	if (m_icons & HUDICON_BOMBDEFUSE)
	{
		y += iconspacing;
		r = 255; g = 0; b = 0;
		if ((m_iconsCorrectWeapon & HUDICON_BOMBDEFUSE) && (m_iconsInPosition & HUDICON_BOMBDEFUSE))
		{
			r = 0; g = 255; b = 0;
		}
		else if ((m_iconsCorrectWeapon & HUDICON_BOMBDEFUSE) || (m_iconsInPosition & HUDICON_BOMBDEFUSE))
		{
			r = 255; g = 128; b = 0;
		}

		ScaleColors(r, g, b, a);
		SPR_Set(m_hBombDefuseSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hBombDefuseSpriteRect);
	}

	if (m_icons & HUDICON_BRIEFCASE)
	{
		y += iconspacing;
		r = 255; g = 0; b = 0;
		if ((m_iconsCorrectWeapon & HUDICON_BRIEFCASE) && (m_iconsInPosition & HUDICON_BRIEFCASE))
		{
			r = 0; g = 255; b = 0;
		}
		else if ((m_iconsCorrectWeapon & HUDICON_BRIEFCASE) || (m_iconsInPosition & HUDICON_BRIEFCASE))
		{
			r = 255; g = 128; b = 0;
		}

		ScaleColors(r, g, b, a);
		SPR_Set(m_hBriefcaseSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hBriefcaseSpriteRect);
	}

	if (m_icons & HUDICON_CAMERA)
	{
		y += iconspacing;
		r = 255; g = 0; b = 0;
		if ((m_iconsCorrectWeapon & HUDICON_CAMERA) && (m_iconsInPosition & HUDICON_CAMERA))
		{
			r = 0; g = 255; b = 0;
		}
		else if ((m_iconsCorrectWeapon & HUDICON_CAMERA) || (m_iconsInPosition & HUDICON_CAMERA))
		{
			r = 255; g = 128; b = 0;
		}

		ScaleColors(r, g, b, a);
		SPR_Set(m_hCameraSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hCameraSpriteRect);
	}

	if (m_icons & HUDICON_FIBERCAMERA)
	{
		y += iconspacing;
		r = 255; g = 0; b = 0;
		if ((m_iconsCorrectWeapon & HUDICON_FIBERCAMERA) && (m_iconsInPosition & HUDICON_FIBERCAMERA))
		{
			r = 0; g = 255; b = 0;
		}
		else if ((m_iconsCorrectWeapon & HUDICON_FIBERCAMERA) || (m_iconsInPosition & HUDICON_FIBERCAMERA))
		{
			r = 255; g = 128; b = 0;
		}

		ScaleColors(r, g, b, a);
		SPR_Set(m_hFiberCameraSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hFiberCameraSpriteRect);
	}

	if (m_icons & HUDICON_RADIO)
	{
		y += iconspacing;
		r = 255; g = 0; b = 0;
		if ((m_iconsCorrectWeapon & HUDICON_RADIO) && (m_iconsInPosition & HUDICON_RADIO))
		{
			r = 0; g = 255; b = 0;
		}
		else if ((m_iconsCorrectWeapon & HUDICON_RADIO) || (m_iconsInPosition & HUDICON_RADIO))
		{
			r = 255; g = 128; b = 0;
		}

		ScaleColors(r, g, b, a);
		SPR_Set(m_hRadioSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hRadioSpriteRect);
	}

	if (m_icons & HUDICON_RADIOBOMB)
	{
		y += iconspacing;
		r = 255; g = 0; b = 0;
		if ((m_iconsCorrectWeapon & HUDICON_RADIOBOMB) && (m_iconsInPosition & HUDICON_RADIOBOMB))
		{
			r = 0; g = 255; b = 0;
		}
		else if ((m_iconsCorrectWeapon & HUDICON_RADIOBOMB) || (m_iconsInPosition & HUDICON_RADIOBOMB))
		{
			r = 255; g = 128; b = 0;
		}

		ScaleColors(r, g, b, a);
		SPR_Set(m_hRadioBombSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hRadioBombSpriteRect);
	}

	if (m_icons & HUDICON_STEALTH)
	{
		y += iconspacing;
		r = 128; g = 128; b = 128;

		ScaleColors(r, g, b, a);
		SPR_Set(m_hStealthSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hStealthSpriteRect);
	}

	if (m_icons & HUDICON_SYRINGE)
	{
		y += iconspacing;
		r = 255; g = 255; b = 255;

		ScaleColors(r, g, b, a);
		SPR_Set(m_hSyringeSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hSyringeSpriteRect);
	}

	if (m_icons & HUDICON_ZIPLINE)
	{
		y += iconspacing;
		r = 255; g = 255; b = 255;

		ScaleColors(r, g, b, a);
		SPR_Set(m_hZiplineSprite, r, g, b);
		SPR_DrawAdditive(0, 20, y, m_hZiplineSpriteRect);
	}

	Reset();
	return 1;
}

DECLARE_MESSAGE(m_progressBar, BarTime)

int CHudProgressBar::Init()
{
	HOOK_MESSAGE(BarTime);
	gHUD.AddHudElem(this);
	Reset();
	return 1;
}

int CHudProgressBar::VidInit()
{
	return 1;
}

void CHudProgressBar::Reset()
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
	if (m_tmNewPeriod != 0)
	{
		m_tmStart = flTime;
		m_tmEnd = m_tmStart + m_tmNewPeriod;
		m_tmNewPeriod = 0;
	}

	if (flTime > m_tmEnd || flTime < m_tmStart)
		return 1;

	int timer = (int)(m_tmEnd - flTime);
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
	return 1;
}

DECLARE_MESSAGE(m_levelLocks, LevelLocks)

int CHudLevelLocks::Init()
{
	HOOK_MESSAGE(LevelLocks);
	return 1;
}

int CHudLevelLocks::MsgFunc_LevelLocks(const char *pszName, int iSize, void *pbuf)
{
	int currentLevel = 0;

	BEGIN_READ(pbuf, iSize);
	gHUD.m_levelLockBits = 0;
	int newUnlockedLevels = READ_LONG();
	int oldUnlockedLevels = (int)CVAR_GET_FLOAT("cl_levellocks");

	gHUD.m_levelLockBits |= newUnlockedLevels | oldUnlockedLevels;
	gEngfuncs.Cvar_SetValue("cl_levellocks", gHUD.m_levelLockBits);

	for (int j = 13; j > 0; j--)
	{
		if (gHUD.m_levelLockBits & (1 << j))
		{
			currentLevel = j;
			break;
		}
	}

	for (int i = 0; i < 32; i++)
	{
		const char *mapName;
		switch (1 << i)
		{
		case 1 << 1:
			mapName = "cz_train";
			break;
		case 1 << 2:
			mapName = "cz_recoil";
			break;
		case 1 << 3:
			mapName = "cz_lostcause";
			break;
		case 1 << 4:
			mapName = "cz_silo";
			break;
		case 1 << 5:
			mapName = "cz_brecon";
			break;
		case 1 << 6:
			mapName = "cz_druglab";
			break;
		case 1 << 7:
			mapName = "cz_motor";
			break;
		case 1 << 8:
			mapName = "cz_thinice";
			break;
		case 1 << 9:
			mapName = "cz_downed";
			break;
		case 1 << 10:
			mapName = "cz_hankagai";
			break;
		case 1 << 11:
			mapName = "cz_turncrank";
			break;
		case 1 << 12:
			mapName = "cz_alamo";
			break;
		case 1 << 13:
			mapName = "cz_hr";
			break;
		case 1 << 14:
			mapName = "cz_truth";
			break;
		case 1 << 15:
			mapName = "cz_run";
			break;
		case 1 << 16:
			mapName = "cz_miami";
			break;
		case 1 << 17:
			mapName = "cz_fastline";
			break;
		case 1 << 18:
			mapName = "cz_pipedream";
			break;
		case 1 << 19:
			mapName = "cz_sandstorm";
			break;
		default:
			continue;
		}

		bool unlocked = (gHUD.m_levelLockBits & (1 << i)) != 0;
		if (i == currentLevel && unlocked)
			gCzeroViewPortInterface->CurrentMission(mapName);
		else if (unlocked)
			gCzeroViewPortInterface->UnlockMission(mapName);
		else
			gCzeroViewPortInterface->LockMission(mapName);
	}
	return 1;
}
