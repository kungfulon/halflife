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
// Ammo.cpp
//
// implementation of CHudAmmo class
//

#include <algorithm>
#include "../../common/compiler.h"
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "shared_util.h"
#include "pm_shared.h"
#include "../../common/stricmp.h"

#include <string.h>
#include <stdio.h>

#include "ammohistory.h"
#include "game_controls/iviewport.h"
#include "VGUI/icstrikeviewport.h"

WEAPON *gpActiveSel;	// NULL means off, 1 means just the menu bar, otherwise
						// this points to the active weapon menu item
WEAPON *gpLastSel;		// Last weapon menu selection 

client_sprite_t *GetSpriteList(client_sprite_t *pList, const char *psz, int iRes, int iCount);

WeaponsResource gWR;

int g_weaponselect = 0;
int g_iShotsFired = 0;

int g_iPlayerFlags;
int g_iWeaponFlags;
float g_flPlayerSpeed;

extern bool g_bHoldingShield;

void WeaponsResource :: LoadAllWeaponSprites( void )
{
	for (int i = 0; i < MAX_WEAPONS; i++)
	{
		if ( rgWeapons[i].iId )
			LoadWeaponSprites( &rgWeapons[i] );
	}
}

int WeaponsResource :: CountAmmo( int iId ) 
{ 
	if ( iId < 0 )
		return 0;

	return riAmmo[iId];
}

int WeaponsResource :: HasAmmo( WEAPON *p )
{
	if ( !p )
		return FALSE;

	// weapons with no max ammo can always be selected
	if ( p->iMax1 == -1 )
		return TRUE;

	return (p->iAmmoType == -1) || p->iClip > 0 || CountAmmo(p->iAmmoType) 
		|| CountAmmo(p->iAmmo2Type) || ( p->iFlags & WEAPON_FLAGS_SELECTONEMPTY );
}


void WeaponsResource :: LoadWeaponSprites( WEAPON *pWeapon )
{
	int i, iRes;

	if (ScreenWidth < 640)
		iRes = 320;
	else
		iRes = 640;

	char sz[128];

	if ( !pWeapon )
		return;

	memset( &pWeapon->rcActive, 0, sizeof(wrect_t) );
	memset( &pWeapon->rcInactive, 0, sizeof(wrect_t) );
	memset( &pWeapon->rcAmmo, 0, sizeof(wrect_t) );
	memset( &pWeapon->rcAmmo2, 0, sizeof(wrect_t) );
	pWeapon->hInactive = 0;
	pWeapon->hActive = 0;
	pWeapon->hAmmo = 0;
	pWeapon->hAmmo2 = 0;

	sprintf(sz, "sprites/%s.txt", pWeapon->szName);
	client_sprite_t *pList = SPR_GetList(sz, &i);

	if (!pList)
		return;

	client_sprite_t *p;
	
	p = GetSpriteList( pList, "crosshair", iRes, i );
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hCrosshair = SPR_Load(sz);
		pWeapon->rcCrosshair = p->rc;
	}
	else
		pWeapon->hCrosshair = NULL;

	p = GetSpriteList(pList, "autoaim", iRes, i);
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hAutoaim = SPR_Load(sz);
		pWeapon->rcAutoaim = p->rc;
	}
	else
		pWeapon->hAutoaim = 0;

	p = GetSpriteList( pList, "zoom", iRes, i );
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hZoomedCrosshair = SPR_Load(sz);
		pWeapon->rcZoomedCrosshair = p->rc;
	}
	else
	{
		pWeapon->hZoomedCrosshair = pWeapon->hCrosshair; //default to non-zoomed crosshair
		pWeapon->rcZoomedCrosshair = pWeapon->rcCrosshair;
	}

	p = GetSpriteList(pList, "zoom_autoaim", iRes, i);
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hZoomedAutoaim = SPR_Load(sz);
		pWeapon->rcZoomedAutoaim = p->rc;
	}
	else
	{
		pWeapon->hZoomedAutoaim = pWeapon->hZoomedCrosshair;  //default to zoomed crosshair
		pWeapon->rcZoomedAutoaim = pWeapon->rcZoomedCrosshair;
	}

	p = GetSpriteList(pList, "weapon", iRes, i);
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hInactive = SPR_Load(sz);
		pWeapon->rcInactive = p->rc;

		gHR.iHistoryGap = std::max( gHR.iHistoryGap, pWeapon->rcActive.bottom - pWeapon->rcActive.top );
	}
	else
		pWeapon->hInactive = 0;

	p = GetSpriteList(pList, "weapon_s", iRes, i);
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hActive = SPR_Load(sz);
		pWeapon->rcActive = p->rc;
	}
	else
		pWeapon->hActive = 0;

	p = GetSpriteList(pList, "ammo", iRes, i);
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hAmmo = SPR_Load(sz);
		pWeapon->rcAmmo = p->rc;

		gHR.iHistoryGap = std::max( gHR.iHistoryGap, pWeapon->rcActive.bottom - pWeapon->rcActive.top );
	}
	else
		pWeapon->hAmmo = 0;

	p = GetSpriteList(pList, "ammo2", iRes, i);
	if (p)
	{
		sprintf(sz, "sprites/%s.spr", p->szSprite);
		pWeapon->hAmmo2 = SPR_Load(sz);
		pWeapon->rcAmmo2 = p->rc;

		gHR.iHistoryGap = std::max( gHR.iHistoryGap, pWeapon->rcActive.bottom - pWeapon->rcActive.top );
	}
	else
		pWeapon->hAmmo2 = 0;

}

// Returns the first weapon for a given slot.
WEAPON *WeaponsResource :: GetFirstPos( int iSlot )
{
	WEAPON *pret = NULL;

	for (int i = 0; i < MAX_WEAPON_POSITIONS; i++)
	{
		if ( rgSlots[iSlot][i] )
		{
			pret = rgSlots[iSlot][i];
			break;
		}
	}

	return pret;
}


WEAPON* WeaponsResource :: GetNextActivePos( int iSlot, int iSlotPos )
{
	if ( iSlotPos >= MAX_WEAPON_POSITIONS || iSlot >= MAX_WEAPON_SLOTS )
		return NULL;

	WEAPON *p = gWR.rgSlots[ iSlot ][ iSlotPos+1 ];
	
	if ( !p )
		return GetNextActivePos( iSlot, iSlotPos + 1 );

	return p;
}


int giBucketHeight, giBucketWidth, giABHeight, giABWidth; // Ammo Bar width and height

HSPRITE ghsprBuckets;					// Sprite for top row of weapons menu

DECLARE_MESSAGE(m_Ammo, CurWeapon );	// Current weapon and clip
DECLARE_MESSAGE(m_Ammo, WeaponList);	// new weapon type
DECLARE_MESSAGE(m_Ammo, AmmoX);			// update known ammo type's count
DECLARE_MESSAGE(m_Ammo, AmmoPickup);	// flashes an ammo pickup record
DECLARE_MESSAGE(m_Ammo, WeapPickup);    // flashes a weapon pickup record
DECLARE_MESSAGE(m_Ammo, HideWeapon);	// hides the weapon, ammo, and crosshair displays temporarily
DECLARE_MESSAGE(m_Ammo, ItemPickup);
DECLARE_MESSAGE(m_Ammo, Crosshair);

DECLARE_COMMAND(m_Ammo, Slot1);
DECLARE_COMMAND(m_Ammo, Slot2);
DECLARE_COMMAND(m_Ammo, Slot3);
DECLARE_COMMAND(m_Ammo, Slot4);
DECLARE_COMMAND(m_Ammo, Slot5);
DECLARE_COMMAND(m_Ammo, Slot6);
DECLARE_COMMAND(m_Ammo, Slot7);
DECLARE_COMMAND(m_Ammo, Slot8);
DECLARE_COMMAND(m_Ammo, Slot9);
DECLARE_COMMAND(m_Ammo, Slot10);
DECLARE_COMMAND(m_Ammo, Close);
DECLARE_COMMAND(m_Ammo, NextWeapon);
DECLARE_COMMAND(m_Ammo, PrevWeapon);
DECLARE_COMMAND(m_Ammo, Adjust_Crosshair);

// width of ammo fonts
#define AMMO_SMALL_WIDTH 10
#define AMMO_LARGE_WIDTH 20

#define HISTORY_DRAW_TIME	"5"

int CHudAmmo::Init(void)
{
	gHUD.AddHudElem(this);

	HOOK_MESSAGE(CurWeapon);
	HOOK_MESSAGE(WeaponList);
	HOOK_MESSAGE(AmmoPickup);
	HOOK_MESSAGE(WeapPickup);
	HOOK_MESSAGE(ItemPickup);
	HOOK_MESSAGE(HideWeapon);
	HOOK_MESSAGE(AmmoX);
	HOOK_MESSAGE(Crosshair);

	HOOK_COMMAND("slot1", Slot1);
	HOOK_COMMAND("slot2", Slot2);
	HOOK_COMMAND("slot3", Slot3);
	HOOK_COMMAND("slot4", Slot4);
	HOOK_COMMAND("slot5", Slot5);
	HOOK_COMMAND("slot6", Slot6);
	HOOK_COMMAND("slot7", Slot7);
	HOOK_COMMAND("slot8", Slot8);
	HOOK_COMMAND("slot9", Slot9);
	HOOK_COMMAND("slot10", Slot10);
	HOOK_COMMAND("cancelselect", Close);
	HOOK_COMMAND("invnext", NextWeapon);
	HOOK_COMMAND("invprev", PrevWeapon);
	HOOK_COMMAND("adjust_crosshair", Adjust_Crosshair);

	gHUD.m_iHideHUDDisplay = 0;

	Reset();

	CVAR_CREATE( "hud_drawhistory_time", HISTORY_DRAW_TIME, 0 );
	CVAR_CREATE( "hud_fastswitch", "0", FCVAR_ARCHIVE );		// controls whether or not weapons can be selected in one keypress

	CVAR_CREATE( "cl_observercrosshair", "1", 0 );
	CVAR_CREATE( "cl_crosshair_color", "50 250 50", FCVAR_ARCHIVE );
	CVAR_CREATE( "cl_crosshair_translucent", "1", FCVAR_ARCHIVE );
	CVAR_CREATE( "cl_crosshair_size", "0", FCVAR_ARCHIVE );

	m_iFlags |= HUD_ACTIVE | HUD_INTERMISSION;
	m_bObserverCrosshair = 0;
	m_flCrosshairDistance = 0;
	m_iAmmoLastCheck = 0;
	m_iAlpha = 200;
	m_R = 50;
	m_G = 250;
	m_B = 50;
	m_cvarR = -1;
	m_cvarG = -1;
	m_cvarB = -1;
	m_iCurrentCrosshair = 0;
	m_bAdditive = true;
	m_iCrosshairScaleBase = 1024;

	gWR.Init();
	gHR.Init();

	return 1;
};

void CHudAmmo::Reset(void)
{
	m_fFade = 0;
	m_iFlags |= HUD_ACTIVE; //!!!

	gpActiveSel = NULL;
	gHUD.m_iHideHUDDisplay &= HIDEHUD_CROSSHAIR;

	gWR.Reset();
	gHR.Reset();
}

int CHudAmmo::VidInit(void)
{
	// Load sprites for buckets (top row of weapon menu)
	m_HUD_bucket0 = gHUD.GetSpriteIndex( "bucket1" );
	m_HUD_selection = gHUD.GetSpriteIndex( "selection" );

	ghsprBuckets = gHUD.GetSprite(m_HUD_bucket0);
	giBucketWidth = gHUD.GetSpriteRect(m_HUD_bucket0).right - gHUD.GetSpriteRect(m_HUD_bucket0).left;
	giBucketHeight = gHUD.GetSpriteRect(m_HUD_bucket0).bottom - gHUD.GetSpriteRect(m_HUD_bucket0).top;

	gHR.iHistoryGap = std::max( gHR.iHistoryGap, gHUD.GetSpriteRect(m_HUD_bucket0).bottom - gHUD.GetSpriteRect(m_HUD_bucket0).top);

	// If we've already loaded weapons, let's get new sprites
	gWR.LoadAllWeaponSprites();

	if (ScreenWidth >= 640)
	{
		giABWidth = 20;
		giABHeight = 4;
	}
	else
	{
		giABWidth = 10;
		giABHeight = 2;
	}

	int i, iRes;
	client_sprite_t *pList = SPR_GetList("sprites/observer.txt", &i);
	if (ScreenWidth < 640)
		iRes = 320;
	else
		iRes = 640;

	if (pList)
	{
		client_sprite_t *p = GetSpriteList(pList, "crosshair", iRes, i);
		if (p)
		{
			char sz[32];
			sprintf(sz, "sprites/%s.spr", p->szSprite);
			m_hObserverCrosshair = SPR_Load(sz);
			m_rcObserverCrosshair = p->rc;
		}
		else
			m_hObserverCrosshair = 0;
	}

	return 1;
}

//
// Think:
//  Used for selection of weapon menu item.
//
void CHudAmmo::Think(void)
{
	if ( gHUD.m_fPlayerDead )
		return;

	if ( gHUD.m_iWeaponBits != gWR.iOldWeaponBits )
	{
		gWR.iOldWeaponBits = gHUD.m_iWeaponBits;

		for (int i = MAX_WEAPONS-1; i > 0; i-- )
		{
			WEAPON *p = gWR.GetWeapon(i);

			if ( p )
			{
				if ( gHUD.m_iWeaponBits & ( 1 << p->iId ) )
					gWR.PickupWeapon( p );
				else
					gWR.DropWeapon( p );
			}
		}
	}

	if (!gpActiveSel)
		return;

	// has the player selected one?
	if (gHUD.m_iKeyBits & IN_ATTACK)
	{
		if (gpActiveSel != (WEAPON *)1)
		{
			ServerCmd(gpActiveSel->szName);
			g_weaponselect = gpActiveSel->iId;
		}

		gpLastSel = gpActiveSel;
		gpActiveSel = NULL;
		gHUD.m_iKeyBits &= ~IN_ATTACK;

		PlaySound("common/wpn_select.wav", 1);
	}

}

//
// Helper function to return a Ammo pointer from id
//

HSPRITE* WeaponsResource :: GetAmmoPicFromWeapon( int iAmmoId, wrect_t& rect )
{
	for ( int i = 0; i < MAX_WEAPONS; i++ )
	{
		if ( rgWeapons[i].iAmmoType == iAmmoId )
		{
			rect = rgWeapons[i].rcAmmo;
			return &rgWeapons[i].hAmmo;
		}
		else if ( rgWeapons[i].iAmmo2Type == iAmmoId )
		{
			rect = rgWeapons[i].rcAmmo2;
			return &rgWeapons[i].hAmmo2;
		}
	}

	return NULL;
}


// Menu Selection Code

void WeaponsResource :: SelectSlot( int iSlot, int fAdvance, int iDirection )
{
	if ( gHUD.m_Menu.m_fMenuDisplayed && (fAdvance == FALSE) && (iDirection == 1) )	
	{ // menu is overriding slot use commands
		gHUD.m_Menu.SelectMenuItem( iSlot + 1 );  // slots are one off the key numbers
		return;
	}

	if ( iSlot > MAX_WEAPON_SLOTS )
		return;

	if ( gHUD.m_fPlayerDead || gHUD.m_iHideHUDDisplay & ( HIDEHUD_WEAPONS | HIDEHUD_ALL ) )
		return;

	if (!(gHUD.m_iWeaponBits & (1<<(WEAPON_SUIT)) ))
		return;

	if ( ! ( gHUD.m_iWeaponBits & ~(1<<(WEAPON_SUIT)) ))
		return;

	WEAPON *p = NULL;
	bool fastSwitch = CVAR_GET_FLOAT( "hud_fastswitch" ) != 0;

	if ( (gpActiveSel == NULL) || (gpActiveSel == (WEAPON *)1) || (iSlot != gpActiveSel->iSlot) )
	{
		PlaySound( "common/wpn_hudon.wav", 1 );
		p = GetFirstPos( iSlot );

		if ( p && fastSwitch ) // check for fast weapon switch mode
		{
			// if fast weapon switch is on, then weapons can be selected in a single keypress
			// but only if there is only one item in the bucket
			WEAPON *p2 = GetNextActivePos( p->iSlot, p->iSlotPos );
			if ( !p2 )
			{	// only one active item in bucket, so change directly to weapon
				ServerCmd( p->szName );
				return;
			}
		}
	}
	else
	{
		PlaySound("common/wpn_moveselect.wav", 1);
		if ( gpActiveSel )
			p = GetNextActivePos( gpActiveSel->iSlot, gpActiveSel->iSlotPos );
		if ( !p )
			p = GetFirstPos( iSlot );
	}

	
	if ( !p )  // no selection found
	{
		// just display the weapon list, unless fastswitch is on just ignore it
		if ( !fastSwitch )
			gpActiveSel = (WEAPON *)1;
		else
			gpActiveSel = NULL;
	}
	else 
		gpActiveSel = p;
}

//------------------------------------------------------------------------
// Message Handlers
//------------------------------------------------------------------------

//
// AmmoX  -- Update the count of a known type of ammo
// 
int CHudAmmo::MsgFunc_AmmoX(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ( pbuf, iSize );

	int iIndex = READ_BYTE();
	int iCount = READ_BYTE();

	gWR.SetAmmo( iIndex, abs(iCount) );

	gCSViewPortInterface->UpdateBuyPresets();
	return 1;
}

int CHudAmmo::MsgFunc_AmmoPickup( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int iIndex = READ_BYTE();
	int iCount = READ_BYTE();

	// Add ammo to the history
	gHR.AddToHistory( HISTSLOT_AMMO, iIndex, abs(iCount) );

	gCSViewPortInterface->UpdateBuyPresets();
	return 1;
}

int CHudAmmo::MsgFunc_WeapPickup( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int iIndex = READ_BYTE();

	// Add the weapon to the history
	gHR.AddToHistory( HISTSLOT_WEAP, iIndex );

	gCSViewPortInterface->UpdateBuyPresets();
	return 1;
}

int CHudAmmo::MsgFunc_ItemPickup( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const char *szName = READ_STRING();

	// Add the weapon to the history
	gHR.AddToHistory( HISTSLOT_ITEM, szName );

	gCSViewPortInterface->UpdateBuyPresets();
	return 1;
}


int CHudAmmo::MsgFunc_HideWeapon( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	gHUD.m_iHideHUDDisplay = READ_BYTE();

	if (gEngfuncs.IsSpectateOnly())
		return 1;

	if ((gHUD.m_iHideHUDDisplay & HIDEHUD_CROSSHAIR) || !gHUD.m_iHideHUDDisplay)
	{
		static wrect_t nullrc;
		SetCrosshair(0, nullrc, 0, 0, 0);
		return 1;
	}

	if (gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL))
	{
		if (!m_bObserverCrosshair)
		{
			static wrect_t nullrc;
			gpActiveSel = NULL;
			SetCrosshair(0, nullrc, 0, 0, 0);
		}
	}
	else
	{
		if (m_pWeapon && !g_bHoldingShield)
			SetCrosshair(m_pWeapon->hCrosshair, m_pWeapon->rcCrosshair, 255, 255, 255);
		m_bObserverCrosshair = 0;
	}

	return 1;
}

int CHudAmmo::MsgFunc_Crosshair(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	int state = READ_BYTE();

	if (gEngfuncs.IsSpectateOnly())
		return 1;

	if (CVAR_GET_FLOAT("cl_observercrosshair"))
	{

		if (state)
			SetCrosshair(m_hObserverCrosshair, m_rcObserverCrosshair, 255, 255, 255);
		else
		{
			// Scout zero-initializes these static const rectangles in .bss.
			static const wrect_t nullrc;
			SetCrosshair(0, nullrc, 0, 0, 0);
		}

		m_bObserverCrosshair = 1;
	}

	return 1;
}

// 
//  CurWeapon: Update hud state with the current weapon and clip count. Ammo
//  counts are updated with AmmoX. Server assures that the Weapon ammo type 
//  numbers match a real ammo type.
//
int CHudAmmo::MsgFunc_CurWeapon(const char *pszName, int iSize, void *pbuf )
{
	static const wrect_t nullrc;
	int fOnTarget = FALSE;

	BEGIN_READ( pbuf, iSize );

	int iState = READ_BYTE();
	int iId = READ_CHAR();
	int iClip = READ_CHAR();

	// detect if we're also on target
	if ( iState > 1 )
	{
		fOnTarget = TRUE;
	}

	if ( iId < 1 && !m_bObserverCrosshair )
	{
		SetCrosshair(0, nullrc, 0, 0, 0);
		return 0;
	}

	if ( g_iUser1 != OBS_IN_EYE )
	{
		// Is player dead???
		if ((iId == -1) && (iClip == -1))
		{
			gHUD.m_fPlayerDead = TRUE;
			gpActiveSel = NULL;
			return 1;
		}
		gHUD.m_fPlayerDead = FALSE;
	}

	WEAPON *pWeapon = gWR.GetWeapon( iId );

	if ( !pWeapon )
		return 0;

	if ( iClip < -1 )
		pWeapon->iClip = abs(iClip);
	else
		pWeapon->iClip = iClip;


	if ( iState == 0 )	// we're not the current weapon, so update no more
		return 1;

	m_pWeapon = pWeapon;

	if ( gHUD.m_iFOV >= 90 )
	{
		SetCrosshair(0, nullrc, 0, 0, 0);
	}
	else
	{ // zoomed crosshairs
		if (fOnTarget && m_pWeapon->hZoomedAutoaim)
			SetCrosshair(m_pWeapon->hZoomedAutoaim, m_pWeapon->rcZoomedAutoaim, 255, 255, 255);
		else
			SetCrosshair(m_pWeapon->hZoomedCrosshair, m_pWeapon->rcZoomedCrosshair, 255, 255, 255);

	}

	m_bObserverCrosshair = 0;
	m_fFade = 200.0f;
	m_iFlags |= HUD_ACTIVE;
	gCSViewPortInterface->UpdateBuyPresets();
	
	return 1;
}

//
// WeaponList -- Tells the hud about a new weapon type.
//
int CHudAmmo::MsgFunc_WeaponList(const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	
	WEAPON Weapon;

	strncpy( Weapon.szName, READ_STRING(), MAX_WEAPON_NAME );
	Weapon.szName[ sizeof(Weapon.szName) - 1 ] = '\0';

	Weapon.iAmmoType = (int)READ_CHAR();	
	
	Weapon.iMax1 = READ_BYTE();
	if (Weapon.iMax1 == 255)
		Weapon.iMax1 = -1;

	Weapon.iAmmo2Type = READ_CHAR();
	Weapon.iMax2 = READ_BYTE();
	if (Weapon.iMax2 == 255)
		Weapon.iMax2 = -1;

	Weapon.iSlot = READ_CHAR();
	Weapon.iSlotPos = READ_CHAR();
	Weapon.iId = READ_CHAR();
	Weapon.iFlags = READ_BYTE();
	Weapon.iClip = 0;

	if (Weapon.iId < 0 || Weapon.iId >= MAX_WEAPONS)
		return 0;

	if (Weapon.iSlot < 0 || Weapon.iSlot >= MAX_WEAPON_SLOTS+1)
		return 0;

	if (Weapon.iSlotPos < 0 || Weapon.iSlotPos >= MAX_WEAPON_POSITIONS+1)
		return 0;

	if (Weapon.iAmmoType < -1 || Weapon.iAmmoType >= MAX_AMMO_TYPES)
		return 0;

	if (Weapon.iAmmo2Type < -1 || Weapon.iAmmo2Type >= MAX_AMMO_TYPES)
		return 0;

	if (Weapon.iAmmoType >= 0 && Weapon.iMax1 == 0)
		return 0;

	if (Weapon.iAmmo2Type >= 0 && Weapon.iMax2 == 0)
		return 0;

	gWR.AddWeapon( &Weapon );

	return 1;

}

//------------------------------------------------------------------------
// Command Handlers
//------------------------------------------------------------------------
// Slot button pressed
void CHudAmmo::SlotInput( int iSlot )
{
	if ( gViewPortInterface && gViewPortInterface->SlotInput( iSlot ) )
		return;

	gWR.SelectSlot(iSlot, FALSE, 1);
}

void CHudAmmo::UserCmd_Slot1(void)
{
	SlotInput( 0 );
}

void CHudAmmo::UserCmd_Slot2(void)
{
	SlotInput( 1 );
}

void CHudAmmo::UserCmd_Slot3(void)
{
	SlotInput( 2 );
}

void CHudAmmo::UserCmd_Slot4(void)
{
	SlotInput( 3 );
}

void CHudAmmo::UserCmd_Slot5(void)
{
	SlotInput( 4 );
}

void CHudAmmo::UserCmd_Slot6(void)
{
	SlotInput( 5 );
}

void CHudAmmo::UserCmd_Slot7(void)
{
	SlotInput( 6 );
}

void CHudAmmo::UserCmd_Slot8(void)
{
	SlotInput( 7 );
}

void CHudAmmo::UserCmd_Slot9(void)
{
	SlotInput( 8 );
}

void CHudAmmo::UserCmd_Slot10(void)
{
	SlotInput( 9 );
}

void CHudAmmo::UserCmd_Adjust_Crosshair(void)
{
	int requestedCrosshair = m_iCurrentCrosshair;
	if (gEngfuncs.Cmd_Argc() > 1)
		requestedCrosshair = atoi(gEngfuncs.Cmd_Argv(1)) % 10;
	else
		requestedCrosshair = (requestedCrosshair + 1) % 5;

	m_iCurrentCrosshair = requestedCrosshair;
	switch (m_iCurrentCrosshair)
	{
	case 1: m_R = 250; m_G = 50; m_B = 50; m_bAdditive = true; break;
	case 2: m_R = 50; m_G = 50; m_B = 250; m_bAdditive = true; break;
	case 3: m_R = 250; m_G = 250; m_B = 50; m_bAdditive = true; break;
	case 4: m_R = 50; m_G = 250; m_B = 250; m_bAdditive = true; break;
	case 5: m_R = 50; m_G = 250; m_B = 50; m_bAdditive = false; break;
	case 6: m_R = 250; m_G = 50; m_B = 50; m_bAdditive = false; break;
	case 7: m_R = 50; m_G = 50; m_B = 250; m_bAdditive = false; break;
	case 8: m_R = 250; m_G = 250; m_B = 50; m_bAdditive = false; break;
	case 9: m_R = 50; m_G = 250; m_B = 250; m_bAdditive = false; break;
	case 0: m_R = 50; m_G = 250; m_B = 50; m_bAdditive = true; break;
	default: m_R = 50; m_G = 250; m_B = 50; m_bAdditive = true; break;
	}

	char cmd[255];
	cmd[0] = 0;
	sprintf(cmd, "%d %d %d", m_R, m_G, m_B);
	gEngfuncs.Cvar_Set("cl_crosshair_color", cmd);
	if (m_bAdditive)
		gEngfuncs.Cvar_Set("cl_crosshair_translucent", "1");
	else
		gEngfuncs.Cvar_Set("cl_crosshair_translucent", "0");
}

void CHudAmmo::CalculateCrosshairColor(void)
{
	const char *val = CVAR_GET_STRING("cl_crosshair_color");
	if (!val)
		return;

	int r, g, b;

	val = SharedParse(val);
	char *token = SharedGetToken();
	// SharedGetToken returns a static buffer. Mark the null exits before
	// subsequent parses cold to reproduce the Scout register allocation.
	if (HLSDK_UNLIKELY(!token))
		return;
	r = atoi(token);

	val = SharedParse(val);
	token = SharedGetToken();
	if (HLSDK_UNLIKELY(!token))
		return;
	g = atoi(token);

	val = SharedParse(val);
	token = SharedGetToken();
	if (!token)
		return;
	b = atoi(token);

	if (m_cvarR != r || m_cvarG != g || m_cvarB != b)
	{
		m_R = std::max(0, r);
		m_R = std::min(255, m_R);
		m_G = std::max(0, g);
		m_G = std::min(255, m_G);
		m_B = std::max(0, b);
		m_B = std::min(255, m_B);

		m_cvarR = r;
		m_cvarG = g;
		m_cvarB = b;
	}
}

void CHudAmmo::CalculateCrosshairDrawMode(void)
{
	bool validArg = true;
	float val = CVAR_GET_FLOAT("cl_crosshair_translucent");

	if (val == 0)
		m_bAdditive = false;
	else if (val == 1)
		m_bAdditive = true;
	else
		validArg = false;

	if (!validArg)
		gEngfuncs.Con_Printf("usage: cl_crosshair_translucent <1|0>\n");
}

void CHudAmmo::CalculateCrosshairSize(void)
{
	bool validArg = true;
	char *val = CVAR_GET_STRING("cl_crosshair_size");
	if (!val)
		return;

	int crosshairNum = atoi(val);
	if (crosshairNum == 0)
	{
		if (strcmp("0", val))
			crosshairNum = -1;
	}
	if (crosshairNum < 0 || crosshairNum > 3)
		crosshairNum = -1;

	if (!stricmp(val, "auto"))
		crosshairNum = 0;
	else if (!stricmp(val, "small"))
		crosshairNum = 1;
	else if (!stricmp(val, "medium"))
		crosshairNum = 2;
	else if (!stricmp(val, "large"))
		crosshairNum = 3;
	if (crosshairNum == -1)
		validArg = false;

	if (validArg)
	{
		if (crosshairNum == 0)
		{
			if (ScreenWidth <= 640)
				m_iCrosshairScaleBase = 1024;
			else if (ScreenWidth < 1024)
				m_iCrosshairScaleBase = 800;
			else
				m_iCrosshairScaleBase = 640;
		}
		else if (crosshairNum == 1)
			m_iCrosshairScaleBase = 1024;
		else if (crosshairNum == 2)
			m_iCrosshairScaleBase = 800;
		else
			m_iCrosshairScaleBase = 640;
	}
	else
		gEngfuncs.Con_Printf("usage: cl_crosshair_size <auto|small|medium|large>\n");
}

void CHudAmmo::UserCmd_Close(void)
{
	if (gpActiveSel)
	{
		gpLastSel = gpActiveSel;
		gpActiveSel = NULL;
		PlaySound("common/wpn_hudoff.wav", 1);
	}
	else
		EngineClientCmd("escape");
}


// Selects the next item in the weapon menu
void CHudAmmo::UserCmd_NextWeapon(void)
{
	if ( gHUD.m_fPlayerDead || (gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL)) )
		return;

	if ( !gpActiveSel || gpActiveSel == (WEAPON*)1 )
		gpActiveSel = m_pWeapon;

	int pos = 0;
	int slot = 0;
	if ( gpActiveSel )
	{
		pos = gpActiveSel->iSlotPos + 1;
		slot = gpActiveSel->iSlot;
	}

	for ( int loop = 0; loop <= 1; loop++ )
	{
		for ( ; slot < MAX_WEAPON_SLOTS; slot++ )
		{
			for ( ; pos < MAX_WEAPON_POSITIONS; pos++ )
			{
				WEAPON *wsp = gWR.GetWeaponSlot( slot, pos );

				if ( wsp )
				{
					bool fastSwitch = CVAR_GET_FLOAT("hud_fastswitch") == 1;

					if ( fastSwitch )
					{
						PlaySound("common/wpn_hudon.wav", 1);
						ServerCmd(wsp->szName);
						gpActiveSel = NULL;
					}
					else
						gpActiveSel = wsp;
					return;
				}
			}

			pos = 0;
		}

		slot = 0;  // start looking from the first slot again
	}

	gpActiveSel = NULL;
}

// Selects the previous item in the menu
void CHudAmmo::UserCmd_PrevWeapon(void)
{
	if ( gHUD.m_fPlayerDead || (gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL)) )
		return;

	if ( !gpActiveSel || gpActiveSel == (WEAPON*)1 )
		gpActiveSel = m_pWeapon;

	int pos = MAX_WEAPON_POSITIONS-1;
	int slot = MAX_WEAPON_SLOTS-1;
	if ( gpActiveSel )
	{
		pos = gpActiveSel->iSlotPos - 1;
		slot = gpActiveSel->iSlot;
	}
	
	for ( int loop = 0; loop <= 1; loop++ )
	{
		for ( ; slot >= 0; slot-- )
		{
			for ( ; pos >= 0; pos-- )
			{
				WEAPON *wsp = gWR.GetWeaponSlot( slot, pos );

				if ( wsp )
				{
					bool fastSwitch = CVAR_GET_FLOAT("hud_fastswitch") == 1;

					if ( fastSwitch )
					{
						PlaySound("common/wpn_hudon.wav", 1);
						ServerCmd(wsp->szName);
						gpActiveSel = NULL;
					}
					else
						gpActiveSel = wsp;
					return;
				}
			}

			pos = MAX_WEAPON_POSITIONS-1;
		}
		
		slot = MAX_WEAPON_SLOTS-1;
	}

	gpActiveSel = NULL;
}



//-------------------------------------------------------------------------
// Drawing code
//-------------------------------------------------------------------------

int CHudAmmo::Draw(float flTime)
{
	int a, x, y, r, g, b;
	int AmmoWidth;

	static const wrect_t nullrc;

	if (gEngfuncs.IsSpectateOnly())
	{
		if (g_iUser1 == OBS_IN_EYE)
		{
			if (gHUD.m_iFOV <= 44)
			{
				WEAPON *pWeapon = gWR.GetWeapon(ID_AWP);
				if (pWeapon->hZoomedCrosshair)
					SetCrosshair(pWeapon->hZoomedCrosshair, pWeapon->rcZoomedCrosshair, 255, 255, 255);
				else
				{
					SetCrosshair(0, nullrc, 0, 0, 0);
					DrawCrosshair(flTime, ID_NONE);
				}
			}
			else
			{
				SetCrosshair(0, nullrc, 0, 0, 0);
				DrawCrosshair(flTime, ID_NONE);
			}
		}
		else
			SetCrosshair(0, nullrc, 0, 0, 0);

		return 1;
	}

	if (gHUD.m_iIntermission)
	{
		static const wrect_t nullrc;
		SetCrosshair(0, nullrc, 0, 0, 0);
		return 1;
	}

	if (g_iUser1 != OBS_IN_EYE)
	{
		if (!(gHUD.m_iWeaponBits & (1 << WEAPON_SUIT)))
			return 1;

		if (gHUD.m_iHideHUDDisplay & (HIDEHUD_WEAPONS | HIDEHUD_ALL))
			return 1;

		DrawWList(flTime);
		gHR.DrawAmmoHistory(flTime);

		if (!(m_iFlags & HUD_ACTIVE))
			return 0;
	}

	if (!m_pWeapon)
		return 0;

	WEAPON *pw = m_pWeapon;

	if (gHUD.m_iFOV > 54 &&
		!(pw->iId == ID_AWP || pw->iId == ID_SCOUT || pw->iId == ID_G3SG1 || pw->iId == ID_SG550) &&
		!(gHUD.m_iHideHUDDisplay & HIDEHUD_CROSSHAIR))
		DrawCrosshair(flTime, pw->iId);

	if (g_iUser1 == OBS_IN_EYE)
		return 1;

	// SPR_Draw Ammo
	if ((pw->iAmmoType < 0) && (pw->iAmmo2Type < 0))
		return 0;


	int iFlags = DHN_DRAWZERO; // draw 0 values

	AmmoWidth = gHUD.GetSpriteRect(gHUD.m_HUD_number_0).right - gHUD.GetSpriteRect(gHUD.m_HUD_number_0).left;

	a = std::max<float>( MIN_ALPHA, m_fFade );

	if (m_fFade > 0)
		m_fFade -= (gHUD.m_flTimeDelta * 20);

	UnpackRGB(r,g,b, RGB_YELLOWISH);

	ScaleColors(r, g, b, a );

	y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight/2;

	// Does weapon have any ammo at all?
	if (m_pWeapon->iAmmoType > 0)
	{
		int iIconWidth = m_pWeapon->rcAmmo.right - m_pWeapon->rcAmmo.left;
		
		if (pw->iClip >= 0)
		{
			// room for the number and the '|' and the current ammo
			
			x = ScreenWidth - (8 * AmmoWidth) - iIconWidth;
			x = gHUD.DrawHudNumber(x, y, iFlags | DHN_3DIGITS, pw->iClip, r, g, b);

			wrect_t rc;
			rc.top = 0;
			rc.left = 0;
			rc.right = AmmoWidth;
			rc.bottom = 100;

			int iBarWidth =  AmmoWidth/10;

			x += AmmoWidth/2;

			UnpackRGB(r,g,b, RGB_YELLOWISH);

			// draw the | bar
			FillRGBA(x, y, iBarWidth, gHUD.m_iFontHeight, r, g, b, a);

			x += iBarWidth + AmmoWidth/2;;

			// GL Seems to need this
			ScaleColors(r, g, b, a );
			x = gHUD.DrawHudNumber(x, y, iFlags | DHN_3DIGITS, gWR.CountAmmo(pw->iAmmoType), r, g, b);		


		}
		else
		{
			// SPR_Draw a bullets only line
			x = ScreenWidth - 4 * AmmoWidth - iIconWidth;
			x = gHUD.DrawHudNumber(x, y, iFlags | DHN_3DIGITS, gWR.CountAmmo(pw->iAmmoType), r, g, b);
		}

		// Draw the ammo Icon
		int iOffset = (m_pWeapon->rcAmmo.bottom - m_pWeapon->rcAmmo.top)/8;
		SPR_Set(m_pWeapon->hAmmo, r, g, b);
		SPR_DrawAdditive(0, x, y - iOffset, &m_pWeapon->rcAmmo);
	}

	// Does weapon have seconday ammo?
	if (pw->iAmmo2Type > 0) 
	{
		int iIconWidth = m_pWeapon->rcAmmo2.right - m_pWeapon->rcAmmo2.left;

		// Do we have secondary ammo?
		if ((pw->iAmmo2Type != 0) && (gWR.CountAmmo(pw->iAmmo2Type) > 0))
		{
			y -= gHUD.m_iFontHeight + gHUD.m_iFontHeight/4;
			x = ScreenWidth - 4 * AmmoWidth - iIconWidth;
			x = gHUD.DrawHudNumber(x, y, iFlags|DHN_3DIGITS, gWR.CountAmmo(pw->iAmmo2Type), r, g, b);

			// Draw the ammo Icon
			SPR_Set(m_pWeapon->hAmmo2, r, g, b);
			int iOffset = (m_pWeapon->rcAmmo2.bottom - m_pWeapon->rcAmmo2.top)/8;
			SPR_DrawAdditive(0, x, y - iOffset, &m_pWeapon->rcAmmo2);
		}
	}
	return 1;
}


//
// Draws the ammo bar on the hud
//
int DrawBar(int x, int y, int width, int height, float f)
{
	int r, g, b;

	if (f < 0)
		f = 0;
	if (f > 1)
		f = 1;

	if (f)
	{
		int w = f * width;

		// Always show at least one pixel if we have ammo.
		if (w <= 0)
			w = 1;
		UnpackRGB(r, g, b, RGB_GREENISH);
		FillRGBA(x, y, w, height, r, g, b, 255);
		x += w;
		width -= w;
	}

	UnpackRGB(r, g, b, RGB_YELLOWISH);

	FillRGBA(x, y, width, height, r, g, b, 128);

	return (x + width);
}



void DrawAmmoBar(WEAPON *p, int x, int y, int width, int height)
{
	if ( !p )
		return;
	
	if (p->iAmmoType != -1)
	{
		if (!gWR.CountAmmo(p->iAmmoType))
			return;

		float f = (float)gWR.CountAmmo(p->iAmmoType)/(float)p->iMax1;
		
		x = DrawBar(x, y, width, height, f);


		// Do we have secondary ammo too?

		if (p->iAmmo2Type != -1)
		{
			f = (float)gWR.CountAmmo(p->iAmmo2Type)/(float)p->iMax2;

			x += 5; //!!!

			DrawBar(x, y, width, height, f);
		}
	}
}




enum CrosshairFlags
{
	CROSSHAIR_JUMP = 1,
	CROSSHAIR_RUN = 2,
	CROSSHAIR_DUCK = 4,
	CROSSHAIR_SILENCED = 8,
	CROSSHAIR_BURST = 16
};

int GetWeaponAccuracyFlags(int iWeaponID)
{
	switch (iWeaponID)
	{
	case ID_USP:
		if (g_iWeaponFlags & 1)
			return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_DUCK | CROSSHAIR_SILENCED;
		else
			return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_DUCK;

	case ID_GLOCK18:
		if (g_iWeaponFlags & 2)
			return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_DUCK | CROSSHAIR_BURST;
		else
			return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_DUCK;

	case ID_MP5N:         return CROSSHAIR_JUMP;
	case ID_AK47:         return CROSSHAIR_JUMP | CROSSHAIR_RUN;
	case ID_SG552:        return CROSSHAIR_JUMP | CROSSHAIR_RUN;
	case ID_P90:          return CROSSHAIR_JUMP | CROSSHAIR_RUN;

	case ID_M4A1:
		if (g_iWeaponFlags & 4)
			return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_SILENCED;
		else
			return CROSSHAIR_JUMP | CROSSHAIR_RUN;

	case ID_M3:           return 0;
	case ID_AWP:          return 0;
	case ID_M249:         return CROSSHAIR_JUMP | CROSSHAIR_RUN;
	case ID_SCOUT:        return 0;
	case ID_P228:         return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_DUCK;
	case ID_DEAGLE:       return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_DUCK;
	case ID_MAC10:        return CROSSHAIR_JUMP;
	case ID_AUG:          return CROSSHAIR_JUMP | CROSSHAIR_RUN;
	case ID_ELITES:       return 0;
	case ID_TMP:          return CROSSHAIR_JUMP;
	case ID_G3SG1:        return 0;
	case ID_UMP45:        return CROSSHAIR_JUMP;
	case ID_SG550:        return 0;
	case ID_XM1014:       return 0;
	case ID_FIVESEVEN:    return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_DUCK;
	case ID_GALIL:        return CROSSHAIR_JUMP | CROSSHAIR_RUN;
	case ID_SHIELD:       return 0;

	case ID_FAMAS:
		if (g_iWeaponFlags & 16)
			return CROSSHAIR_JUMP | CROSSHAIR_RUN | CROSSHAIR_BURST;
		else
			return CROSSHAIR_JUMP | CROSSHAIR_RUN;

	default:
		return 0;
	}
}

int GetWeaponMaxSpeed(int iWeaponID)
{
	switch (iWeaponID)
	{
	default:
		return 0;

	case ID_AUG:
	case ID_SG552:
		return 140;

	case ID_M4A1:
		return 140;
	case ID_AK47:
	case ID_FAMAS:
	case ID_GALIL:
		return 140;

	case ID_M249:
		return 140;

	case ID_P90:
		return 170;

	}
}

cvar_t *cl_dynamiccrosshair;

int CHudAmmo::DrawCrosshair(float flTime, int weaponid)
{
	int iDistance, iDeltaDistance;
	int iWeaponAccuracyFlags;

	switch (weaponid)
	{
	case ID_P228:         iDistance = 8; iDeltaDistance = 3; break;
	case ID_SHIELD:       iDistance = 4; iDeltaDistance = 3; break;
	case ID_SCOUT:        iDistance = 5; iDeltaDistance = 3; break;
	case ID_HEGRENADE:    iDistance = 8; iDeltaDistance = 3; break;
	case ID_XM1014:       iDistance = 9; iDeltaDistance = 4; break;
	case ID_C4:           iDistance = 6; iDeltaDistance = 3; break;
	case ID_MAC10:        iDistance = 9; iDeltaDistance = 3; break;
	case ID_AUG:          iDistance = 3; iDeltaDistance = 3; break;
	case ID_SMOKEGRENADE: iDistance = 8; iDeltaDistance = 3; break;
	case ID_ELITES:       iDistance = 4; iDeltaDistance = 3; break;
	case ID_FIVESEVEN:    iDistance = 8; iDeltaDistance = 3; break;
	case ID_UMP45:        iDistance = 6; iDeltaDistance = 3; break;
	case ID_SG550:        iDistance = 5; iDeltaDistance = 3; break;
	case ID_GALIL:        iDistance = 4; iDeltaDistance = 3; break;
	case ID_FAMAS:        iDistance = 4; iDeltaDistance = 3; break;
	case ID_USP:          iDistance = 8; iDeltaDistance = 3; break;
	case ID_GLOCK18:      iDistance = 8; iDeltaDistance = 3; break;
	case ID_AWP:          iDistance = 8; iDeltaDistance = 3; break;
	case ID_MP5N:         iDistance = 6; iDeltaDistance = 2; break;
	case ID_M249:         iDistance = 6; iDeltaDistance = 3; break;
	case ID_M3:           iDistance = 8; iDeltaDistance = 6; break;
	case ID_M4A1:         iDistance = 4; iDeltaDistance = 3; break;
	case ID_TMP:          iDistance = 7; iDeltaDistance = 3; break;
	case ID_G3SG1:        iDistance = 6; iDeltaDistance = 4; break;
	case ID_FLASHBANG:    iDistance = 8; iDeltaDistance = 3; break;
	case ID_DEAGLE:       iDistance = 8; iDeltaDistance = 3; break;
	case ID_SG552:        iDistance = 5; iDeltaDistance = 3; break;
	case ID_AK47:         iDistance = 4; iDeltaDistance = 4; break;
	case ID_KNIFE:        iDistance = 7; iDeltaDistance = 3; break;
	case ID_P90:          iDistance = 7; iDeltaDistance = 3; break;
	default:          iDistance = 4; iDeltaDistance = 3; break;
	}

	iWeaponAccuracyFlags = GetWeaponAccuracyFlags(weaponid);
	if (iWeaponAccuracyFlags && cl_dynamiccrosshair && cl_dynamiccrosshair->value && !(gHUD.m_iHideHUDDisplay & HIDEHUD_WEAPONS))
	{
		if (!(g_iPlayerFlags & FL_ONGROUND) && (iWeaponAccuracyFlags & CROSSHAIR_JUMP))
			iDistance *= 2.0f;
		else if ((g_iPlayerFlags & FL_DUCKING) && (iWeaponAccuracyFlags & CROSSHAIR_DUCK))
			iDistance *= 0.5f;
		else if ((int)g_flPlayerSpeed > GetWeaponMaxSpeed(weaponid) && (iWeaponAccuracyFlags & CROSSHAIR_RUN))
			iDistance *= 1.5f;

		if (iWeaponAccuracyFlags & CROSSHAIR_SILENCED)
			iDistance *= 1.4f;

		if (iWeaponAccuracyFlags & CROSSHAIR_BURST)
			iDistance *= 1.4f;
	}

	if (g_iShotsFired > m_iAmmoLastCheck)
	{
		m_flCrosshairDistance += iDeltaDistance;
		m_iAlpha -= 40;

		if (m_flCrosshairDistance > 15)
			m_flCrosshairDistance = 15;
		if (m_iAlpha < 120)
			m_iAlpha = 120;
	}
	else
	{
		m_flCrosshairDistance -= (0.013 * m_flCrosshairDistance + 0.1);
		m_iAlpha += 2;
	}

	if (g_iShotsFired > 600)
		g_iShotsFired = 1;

	m_iAmmoLastCheck = g_iShotsFired;

	if (m_flCrosshairDistance < iDistance)
		m_flCrosshairDistance = iDistance;

	if (m_iAlpha > 255)
		m_iAlpha = 255;

	int iBarSize = (int)((m_flCrosshairDistance - iDistance) * 0.5f) + 5;

	CalculateCrosshairColor();
	CalculateCrosshairDrawMode();
	CalculateCrosshairSize();

	float flCrosshairDistance = m_flCrosshairDistance;
	if (ScreenWidth != m_iCrosshairScaleBase)
	{
		flCrosshairDistance = flCrosshairDistance * ScreenWidth / m_iCrosshairScaleBase;
		iBarSize = iBarSize * ScreenWidth / m_iCrosshairScaleBase;
	}

	int r = m_R, g = m_G, b = m_B, a = m_iAlpha;

	if (gHUD.m_NightVision.m_fOn)
	{
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2 - (int)flCrosshairDistance - iBarSize + 1, ScreenHeight/2, iBarSize, 1, 250, 50, 50, a);
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2 + (int)flCrosshairDistance, ScreenHeight/2, iBarSize, 1, 250, 50, 50, a);
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2, ScreenHeight/2 - (int)flCrosshairDistance - iBarSize + 1, 1, iBarSize, 250, 50, 50, a);
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2, ScreenHeight/2 + (int)flCrosshairDistance, 1, iBarSize, 250, 50, 50, a);
	}
	else if (m_bAdditive)
	{
		FillRGBA(ScreenWidth/2 - (int)flCrosshairDistance - iBarSize + 1, ScreenHeight/2, iBarSize, 1, r, g, b, a);
		FillRGBA(ScreenWidth/2 + (int)flCrosshairDistance, ScreenHeight/2, iBarSize, 1, r, g, b, a);
		FillRGBA(ScreenWidth/2, ScreenHeight/2 - (int)flCrosshairDistance - iBarSize + 1, 1, iBarSize, r, g, b, a);
		FillRGBA(ScreenWidth/2, ScreenHeight/2 + (int)flCrosshairDistance, 1, iBarSize, r, g, b, a);
	}
	else
	{
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2 - (int)flCrosshairDistance - iBarSize + 1, ScreenHeight/2, iBarSize, 1, r, g, b, a);
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2 + (int)flCrosshairDistance, ScreenHeight/2, iBarSize, 1, r, g, b, a);
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2, ScreenHeight/2 - (int)flCrosshairDistance - iBarSize + 1, 1, iBarSize, r, g, b, a);
		gEngfuncs.pfnFillRGBABlend(ScreenWidth/2, ScreenHeight/2 + (int)flCrosshairDistance, 1, iBarSize, r, g, b, a);
	}
	return 1;
}


// Draw Weapon Menu
int CHudAmmo::DrawWList(float flTime)
{
	int r,g,b,x,y,a,i;

	if ( !gpActiveSel )
		return 0;

	int iActiveSlot;

	if ( gpActiveSel == (WEAPON *)1 )
		iActiveSlot = -1;	// current slot has no weapons
	else 
		iActiveSlot = gpActiveSel->iSlot;

	x = 10;
	if (ScreenWidth >= 640)
		x += 128;
	else
		x += 60; //!!!
	y = 10; //!!!
	

	// Ensure that there are available choices in the active slot
	if ( iActiveSlot > 0 )
	{
		if ( !gWR.GetFirstPos( iActiveSlot ) )
		{
			gpActiveSel = (WEAPON *)1;
			iActiveSlot = -1;
		}
	}
		
	// Draw top line
	for ( i = 0; i < MAX_WEAPON_SLOTS; i++ )
	{
		int iWidth;

		UnpackRGB(r,g,b, RGB_YELLOWISH);
	
		if ( iActiveSlot == i )
			a = 255;
		else
			a = 192;

		ScaleColors(r, g, b, 255);
		SPR_Set(gHUD.GetSprite(m_HUD_bucket0 + i), r, g, b );

		// make active slot wide enough to accomodate gun pictures
		if ( i == iActiveSlot )
		{
			WEAPON *p = gWR.GetFirstPos(iActiveSlot);
			if ( p )
				iWidth = p->rcActive.right - p->rcActive.left;
			else
				iWidth = giBucketWidth;
		}
		else
			iWidth = giBucketWidth;

		SPR_DrawAdditive(0, x, y, &gHUD.GetSpriteRect(m_HUD_bucket0 + i));
		
		x += iWidth + 5;
	}


	a = 128; //!!!
	x = 10;
	if (ScreenWidth >= 640)
		x += 128;
	else
		x += 60;

	// Draw all of the buckets
	for (i = 0; i < MAX_WEAPON_SLOTS; i++)
	{
		y = giBucketHeight + 10;

		// If this is the active slot, draw the bigger pictures,
		// otherwise just draw boxes
		if ( i == iActiveSlot )
		{
			WEAPON *p = gWR.GetFirstPos( i );
			int iWidth = giBucketWidth;
			if ( p )
				iWidth = p->rcActive.right - p->rcActive.left;

			for ( int iPos = 0; iPos < MAX_WEAPON_POSITIONS; iPos++ )
			{
				p = gWR.GetWeaponSlot( i, iPos );

				if ( !p || !p->iId )
					continue;

				UnpackRGB( r,g,b, RGB_YELLOWISH );
			
				// if active, then we must have ammo.

				if ( gWR.HasAmmo(p) )
					ScaleColors(r, g, b, 192);
				else
				{
					UnpackRGB(r,g,b, RGB_REDISH);
					ScaleColors(r, g, b, 128);
				}

				if ( gpActiveSel == p )
				{
					SPR_Set(p->hActive, r, g, b );
					SPR_DrawAdditive(0, x, y, &p->rcActive);

					SPR_Set(gHUD.GetSprite(m_HUD_selection), r, g, b );
					SPR_DrawAdditive(0, x, y, &gHUD.GetSpriteRect(m_HUD_selection));
				}
				else
				{
					// Draw Weapon if Red if no ammo

					SPR_Set( p->hInactive, r, g, b );
					SPR_DrawAdditive( 0, x, y, &p->rcInactive );
				}

				// Draw Ammo Bar

				DrawAmmoBar(p, x + giABWidth/2, y + 3, giABWidth, giABHeight);
				
				y += p->rcActive.bottom - p->rcActive.top + 5;
			}

			x += iWidth + 5;

		}
		else
		{
			// Draw Row of weapons.

			UnpackRGB(r,g,b, RGB_YELLOWISH);

			for ( int iPos = 0; iPos < MAX_WEAPON_POSITIONS; iPos++ )
			{
				WEAPON *p = gWR.GetWeaponSlot( i, iPos );
				
				if ( !p || !p->iId )
					continue;

				if ( gWR.HasAmmo(p) )
				{
					UnpackRGB(r,g,b, RGB_YELLOWISH);
					a = 128;
				}
				else
				{
					UnpackRGB(r,g,b, RGB_REDISH);
					a = 96;
				}

				FillRGBA( x, y, giBucketWidth, giBucketHeight, r, g, b, a );

				y += giBucketHeight + 5;
			}

			x += giBucketWidth + 5;
		}
	}	

	return 1;

}


DECLARE_MESSAGE(m_accountBalance, Money);
DECLARE_MESSAGE(m_accountBalance, BlinkAcct);

int CHudAccountBalance::Init(void)
{
	HOOK_MESSAGE(Money);
	HOOK_MESSAGE(BlinkAcct);

	gHUD.AddHudElem(this);
	Reset();
	return 1;
}

int CHudAccountBalance::VidInit(void)
{
	m_HUD_dollar = gHUD.GetSpriteIndex("dollar");
	m_HUD_minus = gHUD.GetSpriteIndex("minus");
	m_HUD_plus = gHUD.GetSpriteIndex("plus");
	return 1;
}

int CHudAccountBalance::GetBalance(void)
{
	return m_iAccount;
}

void CHudAccountBalance::Reset(void)
{
	m_iFlags |= HUD_ACTIVE;
	m_iAccount = 0;
	m_iAccountDelta = 0;
	m_fFade = 0;
	m_fFadeFast = 0;
	m_iBlinkCount = 0;
	m_fBlinkTime = 0;
}

#define ACCOUNT_FADE_TIME 5.0f
#define ACCOUNT_DELTA_TIME 2.5f

int CHudAccountBalance::Draw(float flTime)
{
	if (gEngfuncs.IsSpectateOnly())
		return 1;

	int r, g, b, a;
	int r1, g1, b1, a1;

	a = MIN_ALPHA;
	UnpackRGB(r, g, b, RGB_YELLOWISH);

	if (m_fFade)
	{
		m_fFade -= gHUD.m_flTimeDelta;
		if (m_fFade <= 0)
		{
			m_fFade = 0;
			m_iAccountDelta = 0;
		}
		else
		{
			a = MIN_ALPHA + 128 * (m_fFade / ACCOUNT_FADE_TIME);

			if (m_iAccountDelta > 0)
			{
				r = r * ((ACCOUNT_FADE_TIME - m_fFade) / ACCOUNT_FADE_TIME) + 0 * (m_fFade / ACCOUNT_FADE_TIME);
				g = g * ((ACCOUNT_FADE_TIME - m_fFade) / ACCOUNT_FADE_TIME) + 255 * (m_fFade / ACCOUNT_FADE_TIME);
				b = b * ((ACCOUNT_FADE_TIME - m_fFade) / ACCOUNT_FADE_TIME) + 0 * (m_fFade / ACCOUNT_FADE_TIME);
			}
			else if (m_iAccountDelta < 0)
			{
				r = r * ((ACCOUNT_FADE_TIME - m_fFade) / ACCOUNT_FADE_TIME) + 255 * (m_fFade / ACCOUNT_FADE_TIME);
				g = g * ((ACCOUNT_FADE_TIME - m_fFade) / ACCOUNT_FADE_TIME) + 0 * (m_fFade / ACCOUNT_FADE_TIME);
				b = b * ((ACCOUNT_FADE_TIME - m_fFade) / ACCOUNT_FADE_TIME) + 0 * (m_fFade / ACCOUNT_FADE_TIME);
			}
		}
	}

	ScaleColors(r, g, b, a);

	if (m_bShowDelta && m_fFadeFast)
	{
		m_fFadeFast -= gHUD.m_flTimeDelta;
		if (m_fFadeFast <= 0)
		{
			m_fFadeFast = 0;
			m_bShowDelta = 0;
		}
		else
		{
			r1 = r;
			g1 = g;
			b1 = b;
			a1 = 256.0 * (m_fFadeFast / ACCOUNT_DELTA_TIME);
			ScaleColors(r1, g1, b1, a1);
		}
	}

	if (m_iBlinkCount > 0)
	{
		if (flTime > m_fBlinkTime)
		{
			m_fBlinkTime = flTime + 0.1;
			m_iBlinkCount--;
		}

		if (m_iBlinkCount & 1)
		{
			UnpackRGB(r, g, b, RGB_YELLOWISH);
			ScaleColors(r, g, b, 255);
		}
	}

	if (gHUD.m_iHideHUDDisplay & HIDEHUD_MONEY)
		return 1;

	if (g_iUser1)
		return 1;

	int x = ScreenWidth
		- (ScreenWidth < 640 ? 12 : 16)
		- 5 * gHUD.GetSpriteWidth(gHUD.m_HUD_number_0);

	int y;
	if (gHUD.m_iWeaponBits & (1 << WEAPON_SUIT))
		y = ScreenHeight - 2 * gHUD.m_iFontHeight - gHUD.m_iFontHeight;
	else
		y = ScreenHeight - 5 * gHUD.m_iFontHeight;

	SPR_Set(gHUD.GetSprite(m_HUD_dollar), r, g, b);
	SPR_DrawAdditive(0, x - (gHUD.GetSpriteRect(m_HUD_dollar).right - gHUD.GetSpriteRect(m_HUD_dollar).left),
		y, &gHUD.GetSpriteRect(m_HUD_dollar));

	gHUD.DrawHudNumber(x, y, m_iAccount, r, g, b);

	if (m_bShowDelta)
	{
		int nSpr;
		if (m_iAccountDelta < 0)
			nSpr = m_HUD_minus;
		else
			nSpr = m_HUD_plus;

		y -= gHUD.m_iFontHeight + gHUD.m_iFontHeight / 2;

		SPR_Set(gHUD.GetSprite(nSpr), r1, g1, b1);
		SPR_DrawAdditive(0, x - (gHUD.GetSpriteRect(nSpr).right - gHUD.GetSpriteRect(nSpr).left),
			y, &gHUD.GetSpriteRect(nSpr));

		gHUD.DrawHudNumber(x, y, abs(m_iAccountDelta), r1, g1, b1);
	}
	return 1;
}

int CHudAccountBalance::MsgFunc_Money(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);

	int dollars = READ_LONG();
	m_bShowDelta = READ_BYTE();
	m_iAccountDelta = dollars - m_iAccount;
	m_iAccount = dollars;

	if (!m_iAccountDelta)
	{
		if (m_bShowDelta)
			m_bShowDelta = 0;
	}
	else
	{
		m_fFade = ACCOUNT_FADE_TIME;
		m_fFadeFast = ACCOUNT_DELTA_TIME;
	}

	gCSViewPortInterface->UpdateBuyPresets();
	return 1;
}

int CHudAccountBalance::MsgFunc_BlinkAcct(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	m_iBlinkCount = 2 * READ_BYTE();
	m_fBlinkTime = 0;
	return 1;
}

/* =================================
	GetSpriteList

Finds and returns the matching 
sprite name 'psz' and resolution 'iRes'
in the given sprite list 'pList'
iCount is the number of items in the pList
================================= */
client_sprite_t *GetSpriteList(client_sprite_t *pList, const char *psz, int iRes, int iCount)
{
	if (!pList)
		return NULL;

	int i = iCount;
	client_sprite_t *p = pList;
	
	while(i--)
	{
		if (!strcmp(psz, p->szName) && p->iRes == iRes)
			return p;
		p++;
	}

	return NULL;
}
