/***
*
*	Copyright (c) 1999, Valve LLC. All rights reserved.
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
// hud_redraw.cpp
//
#include <math.h>
#include <algorithm>
#include "hud.h"
#include "cl_util.h"
#include "pm_shared.h"
#include "game_controls/iviewport.h"
#include "shared_util.h"

#define MAX_LOGO_FRAMES 56

int grgLogoFrame[MAX_LOGO_FRAMES] = 
{
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 13, 13, 13, 13, 13, 12, 11, 10, 9, 8, 14, 15,
	16, 17, 18, 19, 20, 20, 20, 20, 20, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 
	29, 29, 29, 29, 29, 28, 27, 26, 25, 24, 30, 31 
};


float HUD_GetFOV( void );
void ToggleScores( void );

extern cvar_t *sensitivity;
cvar_t *cl_drawviewmodel;
extern cvar_t *cl_pitchup;
extern cvar_t *cl_pitchdown;
cvar_t *cl_lightgamma;
cvar_t *cl_direct;

int g_SpecScoreboardActive;

Queue g_ShellQueue;
Queue g_SmokePuffQueue;

// Think
void CHud::Think(void)
{
	m_scrinfo.iSize = sizeof(m_scrinfo);
	GetScreenInfo(&m_scrinfo);

	int newfov;
	HUDLIST *pList = m_pHudList;

	while (pList)
	{
		if (pList->p->m_iFlags & HUD_ACTIVE)
			pList->p->Think();
		pList = pList->pNext;
	}

	newfov = HUD_GetFOV();
	if ( newfov == 0 )
	{
		m_iFOV = default_fov->value;
	}
	else
	{
		m_iFOV = newfov;
	}

	// the clients fov is actually set in the client data update section of the hud

	// Set a new sensitivity
	if ( m_iFOV == default_fov->value )
	{  
		// reset to saved sensitivity
		m_flMouseSensitivity = 0;
	}
	else
	{  
		// set a new sensitivity that is proportional to the change from the FOV default
		m_flMouseSensitivity = sensitivity->value * ( (float)newfov / default_fov->value ) * CVAR_GET_FLOAT("zoom_sensitivity_ratio");
	}

	// think about default fov
	if ( m_iFOV == 0 )
	{  // only let players adjust up in fov,  and only if they are not overriden by something else
		m_iFOV = std::max<float>( default_fov->value, 90 );
	}
	
	if ( gEngfuncs.IsSpectateOnly() )
	{
		if ( g_iUser1 == OBS_IN_EYE && g_iUser2 )
		{
			if ( g_iUser2 <= gEngfuncs.GetMaxClients() )
				m_iFOV = m_PlayerFOV[g_iUser2];
			else
				m_iFOV = std::max<float>( default_fov->value, 90 );
		}
		else
		{
			m_iFOV = gHUD.m_Spectator.GetFOV();
		}
	}

	g_ShellQueue.Update( m_flTime );
	g_SmokePuffQueue.Update( m_flTime );

	if ( gViewPortInterface )
		gViewPortInterface->OnTick();
}

// Redraw
// step through the local data,  placing the appropriate graphics & text as appropriate
// returns 1 if they've changed, 0 otherwise
int CHud :: Redraw( float flTime, int intermission )
{
	m_fOldTime = m_flTime;	// save time of previous redraw
	m_flTime = flTime;
	m_flTimeDelta = (double)m_flTime - m_fOldTime;
	static float m_flShotTime = 0;
	
	if ( !cl_drawviewmodel )
		cl_drawviewmodel = gEngfuncs.pfnGetCvarPointer( "r_drawviewmodel" );
	if ( !cl_lightgamma )
		cl_lightgamma = gEngfuncs.pfnGetCvarPointer( "lightgamma" );
	if ( !cl_direct )
		cl_direct = gEngfuncs.pfnGetCvarPointer( "direct" );

	// Clock was reset, reset delta
	if ( m_flTimeDelta < 0 )
		m_flTimeDelta = 0;

	// Bring up the scoreboard during intermission
	if ( gViewPortInterface )
	{
		if ( gHUD.m_Spectator.m_scoreboard->value != g_SpecScoreboardActive )
		{
			ToggleScores();
			g_SpecScoreboardActive = gHUD.m_Spectator.m_scoreboard->value;
		}

		if ( m_iIntermission && !intermission )
		{
			m_iIntermission = intermission;
			gViewPortInterface->HideAllVGUIMenu();
			gViewPortInterface->HideScoreBoard();
		}
		else if ( !m_iIntermission && intermission )
		{
			m_iIntermission = intermission;
			if ( gViewPortInterface->GetCurrentMenuID() != 36 )
			{
				gViewPortInterface->HideAllVGUIMenu();
				gViewPortInterface->ShowScoreBoard();
			}

			// Take a screenshot if the client's got the cvar set
			if ( CVAR_GET_FLOAT( "hud_takesshots" ) != 0 )
				m_flShotTime = flTime + 1.0;	// Take a screenshot in a second
		}
	}

	if (m_flShotTime && m_flShotTime < flTime)
	{
		gEngfuncs.pfnClientCmd("snapshot\n");
		m_flShotTime = 0;
	}

	m_iIntermission = intermission;

	// if no redrawing is necessary
	// return 0;
	
	// draw all registered HUD elements
	if ( m_pCvarDraw->value )
	{
		HUDLIST *pList = m_pHudList;

		while (pList)
		{
			if ( !intermission )
			{
				if ( (pList->p->m_iFlags & HUD_ACTIVE) && !(m_iHideHUDDisplay & HIDEHUD_ALL) )
					pList->p->Draw( flTime );
			}
			else
			{
				if ( pList->p->m_iFlags & HUD_INTERMISSION )
					pList->p->Draw( flTime );
			}
			pList = pList->pNext;
		}
	}
	else
	{
		if ( !intermission )
		{
			if ( (m_NightVision.m_iFlags & HUD_ACTIVE) && !(m_iHideHUDDisplay & HIDEHUD_ALL) )
				m_NightVision.Draw( flTime );
			if ( (m_sniperScope.m_iFlags & HUD_ACTIVE) && !(m_iHideHUDDisplay & HIDEHUD_ALL) )
				m_sniperScope.Draw( flTime );
		}
		else
		{
			if ( m_NightVision.m_iFlags & HUD_INTERMISSION )
				m_NightVision.Draw( flTime );
			if ( m_sniperScope.m_iFlags & HUD_INTERMISSION )
				m_sniperScope.Draw( flTime );
		}
	}

	// are we in demo mode? do we need to draw the logo in the top corner?
	if (m_iLogo)
	{
		int x, y, i;

		if (m_hsprLogo == 0)
			m_hsprLogo = LoadSprite("sprites/%d_logo.spr");

		SPR_Set(m_hsprLogo, 250, 250, 250 );
		
		x = SPR_Width(m_hsprLogo, 0);
		x = ScreenWidth - x;
		y = SPR_Height(m_hsprLogo, 0)/2;

		// Draw the logo at 20 fps
		int iFrame = (int)(flTime * 20) % MAX_LOGO_FRAMES;
		i = grgLogoFrame[iFrame] - 1;

		SPR_DrawAdditive(i, x, y, NULL);
	}

	if ( flTime > m_flCheatCheckTime || m_flCheatCheckTime == -1 )
	{
		char *weapon1;
		char *weapon2;
		char *weapon4;

		weapon1 = new char[6];
		weapon1[0] = 'k';
		weapon1[1] = 'i';
		weapon1[2] = 'l';
		weapon1[3] = 'l';
		weapon1[4] = '\n';
		weapon1[5] = 0;

		weapon2 = new char[12];
		weapon2[0] = 'd';  weapon2[6] = 'n';
		weapon2[1] = 'i';  weapon2[7] = 'e';
		weapon2[2] = 's';  weapon2[8] = 'c';
		weapon2[3] = 'c';  weapon2[9] = 't';
		weapon2[4] = 'o';  weapon2[10] = '\n';
		weapon2[5] = 'n';  weapon2[11] = 0;

		weapon4 = new char[6];
		weapon4[0] = 'q';  weapon4[5] = 0;
		weapon4[1] = 'u';
		weapon4[2] = 'i';
		weapon4[3] = 't';
		weapon4[4] = '\n';

		if ( cl_drawviewmodel && cl_drawviewmodel->value != 1 )
			gEngfuncs.Cvar_SetValue( "r_drawviewmodel", 1 );

		if ( cl_pitchup->value != 89 )
		{
			gEngfuncs.Cvar_SetValue( "cl_pitchup", 89 );
			gEngfuncs.pfnClientCmd( weapon1 );
			gEngfuncs.pfnClientCmd( weapon2 );
		}
		if ( cl_pitchdown->value != 89 )
		{
			gEngfuncs.Cvar_SetValue( "cl_pitchdown", 89 );
			gEngfuncs.pfnClientCmd( weapon1 );
			gEngfuncs.pfnClientCmd( weapon2 );
		}

		static float flLastSensivity = -1;
		static float flSensitivityUpdateTime = 0;
		if ( flLastSensivity < 0 )
			flLastSensivity = sensitivity->value;

		if ( sensitivity->value < 0.2 )
		{
			gEngfuncs.pfnClientCmd( "sensitivity 1\n" );
		}
		else if ( flTime < flSensitivityUpdateTime )
		{
			if ( fabs( sensitivity->value - flLastSensivity ) > 0.2 )
			{
				gEngfuncs.pfnClientCmd( SharedVarArgs( "sensitivity %0.2f\n", flLastSensivity ) );
				flSensitivityUpdateTime = flTime + 2;
			}
		}

		if ( sensitivity->value != flLastSensivity && flTime > flSensitivityUpdateTime )
		{
			flLastSensivity = sensitivity->value;
			flSensitivityUpdateTime = flTime + 2;
		}

		if ( !m_NightVision.m_fOn )
		{
			if ( cl_lightgamma && cl_lightgamma->value != 2.5 )
			{
				gEngfuncs.Cvar_SetValue( "lightgamma", 2.5 );
				gEngfuncs.pfnClientCmd( weapon1 );
			}

			if ( cl_direct && cl_direct->value < 0.8 )
			{
				gEngfuncs.Cvar_SetValue( "direct", 0.9 );
				gEngfuncs.pfnClientCmd( weapon1 );
			}
		}

		float m_pitch = CVAR_GET_FLOAT( "m_pitch" );
		if ( m_pitch < 0.022 && m_pitch >= 0 )
			gEngfuncs.pfnClientCmd( "m_pitch 0.022\n" );
		else if ( m_pitch > -0.022 && m_pitch < 0 )
			gEngfuncs.pfnClientCmd( "m_pitch -0.022\n" );

		g_ShellQueue.maxelements = CVAR_GET_FLOAT( "max_shells" );
		g_SmokePuffQueue.maxelements = CVAR_GET_FLOAT( "max_smokepuffs" );

		m_flCheatCheckTime = flTime + 0.5;

		if ( weapon1 )
			delete [] weapon1;
		if ( weapon2 )
			delete [] weapon2;
		if ( weapon4 )
			delete [] weapon4;
	}

	return 1;
}

void ScaleColors( int &r, int &g, int &b, int a )
{
	float x = (float)a / 255;
	r = (int)(r * x);
	g = (int)(g * x);
	b = (int)(b * x);
}

int CHud :: DrawHudString(int xpos, int ypos, int iMaxX, const char *szIt, int r, int g, int b )
{
	return xpos + gEngfuncs.pfnDrawString( xpos, ypos, szIt, r, g, b);
}

int CHud :: DrawHudNumberString( int xpos, int ypos, int iMinX, int iNumber, int r, int g, int b )
{
	char szString[32];
	sprintf( szString, "%d", iNumber );
	return DrawHudStringReverse( xpos, ypos, iMinX, szString, r, g, b );

}

// draws a string from right to left (right-aligned)
int CHud :: DrawHudStringReverse( int xpos, int ypos, int iMinX, const char *szString, int r, int g, int b )
{
	return xpos - gEngfuncs.pfnDrawStringReverse( xpos, ypos, szString, r, g, b);
}

int CHud :: DrawHudNumber( int x, int y, int iNumber, int r, int g, int b )
{
	static char szBuffer[16];
	const char *pszPosint;
	int iWidth = GetSpriteRect(m_HUD_number_0).right - GetSpriteRect(m_HUD_number_0).left;
	int k;

	sprintf( szBuffer, "%5i", iNumber );
	pszPosint = iNumber < 0 ? szBuffer + 1 : szBuffer;

	while ( *pszPosint )
	{
		k = *pszPosint - '0';
		if ( k >= 0 && k <= 9 )
		{
			SPR_Set( GetSprite( m_HUD_number_0 + k ), r, g, b );
			SPR_DrawAdditive( 0, x, y, &GetSpriteRect( m_HUD_number_0 + k ) );
		}
		pszPosint++;
		x += iWidth;
	}
	return x;
}

int CHud :: DrawHudNumber( int x, int y, int iFlags, int iNumber, int r, int g, int b)
{
	int iWidth = GetSpriteRect(m_HUD_number_0).right - GetSpriteRect(m_HUD_number_0).left;
	int k;
	int padZero = iFlags & DHN_PADZERO;
	
	if (iNumber > 0)
	{
		// SPR_Draw 100's
		if (iNumber >= 100)
		{
			 k = iNumber/100;
			SPR_Set(GetSprite(m_HUD_number_0 + k), r, g, b );
			SPR_DrawAdditive( 0, x, y, &GetSpriteRect(m_HUD_number_0 + k));
			x += iWidth;
		}
		else if (iFlags & (DHN_3DIGITS))
		{
			if ( padZero )
				SPR_DrawAdditive( 0, x, y, &GetSpriteRect( m_HUD_number_0 ) );
			x += iWidth;
		}

		// SPR_Draw 10's
		if (iNumber >= 10)
		{
			k = (iNumber % 100)/10;
			SPR_Set(GetSprite(m_HUD_number_0 + k), r, g, b );
			SPR_DrawAdditive( 0, x, y, &GetSpriteRect(m_HUD_number_0 + k));
			x += iWidth;
		}
		else if (iFlags & (DHN_3DIGITS | DHN_2DIGITS))
		{
			if ( padZero )
				SPR_DrawAdditive( 0, x, y, &GetSpriteRect( m_HUD_number_0 ) );
			x += iWidth;
		}

		// SPR_Draw ones
		k = iNumber % 10;
		SPR_Set(GetSprite(m_HUD_number_0 + k), r, g, b );
		SPR_DrawAdditive(0,  x, y, &GetSpriteRect(m_HUD_number_0 + k));
		x += iWidth;
	} 
	else if (iFlags & DHN_DRAWZERO) 
	{
		SPR_Set(GetSprite(m_HUD_number_0), r, g, b );

		// SPR_Draw 100's
		if (iFlags & (DHN_3DIGITS))
		{
			if ( padZero )
				SPR_DrawAdditive( 0, x, y, &GetSpriteRect( m_HUD_number_0 ) );
			x += iWidth;
		}

		if (iFlags & (DHN_3DIGITS | DHN_2DIGITS))
		{
			if ( padZero )
				SPR_DrawAdditive( 0, x, y, &GetSpriteRect( m_HUD_number_0 ) );
			x += iWidth;
		}

		// SPR_Draw ones
		
		SPR_DrawAdditive( 0,  x, y, &GetSpriteRect(m_HUD_number_0));
		x += iWidth;
	}

	return x;
}


int CHud::GetNumWidth( int iNumber, int iFlags )
{
	if (iFlags & (DHN_3DIGITS))
		return 3;

	if (iFlags & (DHN_2DIGITS))
		return 2;

	if (iNumber <= 0)
	{
		if (iFlags & (DHN_DRAWZERO))
			return 1;
		else
			return 0;
	}

	if (iNumber < 10)
		return 1;

	if (iNumber < 100)
		return 2;

	return 3;

}
