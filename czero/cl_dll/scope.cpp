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
#include "hud.h"
#include "../../common/compiler.h"
#include "cl_util.h"
#include "com_model.h"
#include "parsemsg.h"
#include "pm_shared.h"
#include "r_studioint.h"

extern engine_studio_api_t IEngineStudio;

int CHudScope::Init()
{
	m_iFlags |= HUD_ACTIVE;
	m_fOn = 0;
	m_iAlpha = 110;
	gHUD.AddHudElem(this);
	return 1;
}

void CHudScope::Reset()
{
	m_fOn = 0;
	m_iAlpha = 110;
}

CHudScope::~CHudScope()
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

int CHudScope::VidInit()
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

int CHudScope::MsgFunc_NVGToggle(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	m_fOn = READ_BYTE();
	return 1;
}

void CHudScope::UserCmd_NVGAdjustUp()
{
	m_iAlpha += 10;
	if (m_iAlpha > 220)
		m_iAlpha = 220;
}

void CHudScope::UserCmd_NVGAdjustDown()
{
	m_iAlpha -= 10;
	if (m_iAlpha < 30)
		m_iAlpha = 30;
}

int CHudScope::Draw(float flTime)
{
	// The branch prediction hint is inferred from the original HUD layout.
	if (!IEngineStudio.IsHardware() || HLSDK_UNLIKELY(g_iUser1 && g_iUser1 != OBS_IN_EYE))
		return 1;

	if (gHUD.m_iFOV >= 45)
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
