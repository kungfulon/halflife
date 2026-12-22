#ifndef CSTRIKE_AMMO_H
#define CSTRIKE_AMMO_H

#define MAX_WEAPON_NAME 128
#define WEAPON_FLAGS_SELECTONEMPTY 1
#define WEAPON_IS_ONTARGET 0x40

enum ClientWeaponIdType
{
	ID_NONE = 0,
	ID_P228 = 1,
	ID_SHIELD = 2,
	ID_SCOUT = 3,
	ID_HEGRENADE = 4,
	ID_XM1014 = 5,
	ID_C4 = 6,
	ID_MAC10 = 7,
	ID_AUG = 8,
	ID_SMOKEGRENADE = 9,
	ID_ELITES = 10,
	ID_FIVESEVEN = 11,
	ID_UMP45 = 12,
	ID_SG550 = 13,
	ID_GALIL = 14,
	ID_FAMAS = 15,
	ID_USP = 16,
	ID_GLOCK18 = 17,
	ID_AWP = 18,
	ID_MP5N = 19,
	ID_M249 = 20,
	ID_M3 = 21,
	ID_M4A1 = 22,
	ID_TMP = 23,
	ID_G3SG1 = 24,
	ID_FLASHBANG = 25,
	ID_DEAGLE = 26,
	ID_SG552 = 27,
	ID_AK47 = 28,
	ID_KNIFE = 29,
	ID_P90 = 30,
	ID_MAX = 30,
};

struct WEAPON
{
	char szName[128];
	int iAmmoType;
	int iAmmo2Type;
	int iMax1;
	int iMax2;
	int iSlot;
	int iSlotPos;
	int iFlags;
	int iId;
	int iClip;
	int iCount;
	HANDLE_SPRITE hActive;
	wrect_t rcActive;
	HANDLE_SPRITE hInactive;
	wrect_t rcInactive;
	HANDLE_SPRITE hAmmo;
	wrect_t rcAmmo;
	HANDLE_SPRITE hAmmo2;
	wrect_t rcAmmo2;
	HANDLE_SPRITE hCrosshair;
	wrect_t rcCrosshair;
	HANDLE_SPRITE hAutoaim;
	wrect_t rcAutoaim;
	HANDLE_SPRITE hZoomedCrosshair;
	wrect_t rcZoomedCrosshair;
	HANDLE_SPRITE hZoomedAutoaim;
	wrect_t rcZoomedAutoaim;
};

typedef int AMMO;

#endif // CSTRIKE_AMMO_H
