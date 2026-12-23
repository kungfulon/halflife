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

#ifndef __AMMO_H__
#define __AMMO_H__

#define MAX_WEAPON_NAME 128


#define WEAPON_FLAGS_SELECTONEMPTY	1

#define WEAPON_IS_ONTARGET 0x40

// The server transmits weapon and accessory indices separately.
#define WEAPON_P228                       1
#define WEAPON_SCOUT                      2
#define WEAPON_XM1014                     3
#define WEAPON_MAC10                      4
#define WEAPON_AUG                        5
#define WEAPON_ELITE                      6
#define WEAPON_FIVESEVEN                  7
#define WEAPON_UMP45                      8
#define WEAPON_SG550                      9
#define WEAPON_USP                        10
#define WEAPON_GLOCK18                    11
#define WEAPON_MP5NAVY                    12
#define WEAPON_AWP                        13
#define WEAPON_M249                       14
#define WEAPON_M3                         15
#define WEAPON_M4A1                       16
#define WEAPON_TMP                        17
#define WEAPON_G3SG1                      18
#define WEAPON_DEAGLE                     19
#define WEAPON_SG552                      20
#define WEAPON_AK47                       21
#define WEAPON_P90                        22
#define WEAPON_M60                        23
#define WEAPON_FAMAS                      24
#define WEAPON_GALIL                      25
#define WEAPON_SHIELDGUN                  26

// Accessory IDs index separate inventory masks.
#define ACCESSORY_FLASHBANG               4
#define ACCESSORY_HEGRENADE               5
#define ACCESSORY_C4                      6
#define ACCESSORY_SMOKEGRENADE            7
#define ACCESSORY_KNIFE                   9
#define ACCESSORY_RADIO                   11
#define ACCESSORY_HOLSTER                 17
#define ACCESSORY_CAMERA                  18
#define ACCESSORY_RADIOCONTROLLEDBOMB     20
#define ACCESSORY_LAWS                    21
#define ACCESSORY_BRIEFCASE               22
#define ACCESSORY_MEDKIT                  23
#define ACCESSORY_SYRINGE                 24
#define ACCESSORY_ZIPLINE                 25
#define ACCESSORY_FIBEROPTICCAMERA        26
#define ACCESSORY_BLOWTORCH               27

struct WEAPON
{
	char	szName[MAX_WEAPON_NAME];
	int		iAmmoType;
	int		iAmmo2Type;
	int		iMax1;
	int		iMax2;
	int		iSlot;
	int		iSlotPos;
	int		iFlags;
	int		bIsAccessory;
	int		iId;
	int		iClip;

	int		iCount;		// # of itesm in plist

	HSPRITE hActive;
	wrect_t rcActive;
	HSPRITE hInactive;
	wrect_t rcInactive;
	HSPRITE	hAmmo;
	wrect_t rcAmmo;
	HSPRITE hAmmo2;
	wrect_t rcAmmo2;
	HSPRITE hCrosshair;
	wrect_t rcCrosshair;
	HSPRITE hAutoaim;
	wrect_t rcAutoaim;
	HSPRITE hZoomedCrosshair;
	wrect_t rcZoomedCrosshair;
	HSPRITE hZoomedAutoaim;
	wrect_t rcZoomedAutoaim;
};

typedef int AMMO;


#endif
