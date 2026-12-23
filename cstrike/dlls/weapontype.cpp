#include "weapontype.h"
#include "../../common/stricmp.h"

static const WeaponAliasInfo weaponAliasInfo[] =
{
	{ "p228", WEAPON_P228 },
	{ "???", WEAPON_GLOCK },
	{ "scout", WEAPON_SCOUT },
	{ "hegren", WEAPON_HEGRENADE },
	{ "xm1014", WEAPON_XM1014 },
	{ "c4", WEAPON_C4 },
	{ "mac10", WEAPON_MAC10 },
	{ "aug", WEAPON_AUG },
	{ "sgren", WEAPON_SMOKEGRENADE },
	{ "elites", WEAPON_ELITE },
	{ "fn57", WEAPON_FIVESEVEN },
	{ "ump45", WEAPON_UMP45 },
	{ "sg550", WEAPON_SG550 },
	{ "galil", WEAPON_GALIL },
	{ "famas", WEAPON_FAMAS },
	{ "usp", WEAPON_USP },
	{ "glock", WEAPON_GLOCK18 },
	{ "awp", WEAPON_AWP },
	{ "mp5", WEAPON_MP5N },
	{ "m249", WEAPON_M249 },
	{ "m3", WEAPON_M3 },
	{ "m4a1", WEAPON_M4A1 },
	{ "tmp", WEAPON_TMP },
	{ "g3sg1", WEAPON_G3SG1 },
	{ "flash", WEAPON_FLASHBANG },
	{ "deagle", WEAPON_DEAGLE },
	{ "sg552", WEAPON_SG552 },
	{ "ak47", WEAPON_AK47 },
	{ "knife", WEAPON_KNIFE },
	{ "p90", WEAPON_P90 },
	{ "shield", WEAPON_SHIELDGUN },
	{ "none", WEAPON_NONE },
	{ "grenade", WEAPON_HEGRENADE },
	{ "hegrenade", WEAPON_HEGRENADE },
	{ "glock18", WEAPON_GLOCK18 },
	{ "elite", WEAPON_ELITE },
	{ "fiveseven", WEAPON_FIVESEVEN },
	{ "mp5navy", WEAPON_MP5N },
	{ NULL, WEAPON_NONE },
};

static const WeaponBuyAliasInfo weaponBuyAliasInfo[] =
{
	{ "galil", WEAPON_GALIL, "#Galil" },
	{ "defender", WEAPON_GALIL, "#Galil" },
	{ "ak47", WEAPON_AK47, "#AK47" },
	{ "cv47", WEAPON_AK47, "#AK47" },
	{ "scout", WEAPON_SCOUT, NULL },
	{ "sg552", WEAPON_SG552, "#SG552" },
	{ "krieg552", WEAPON_SG552, "#SG552" },
	{ "awp", WEAPON_AWP, NULL },
	{ "magnum", WEAPON_AWP, NULL },
	{ "g3sg1", WEAPON_G3SG1, "#G3SG1" },
	{ "d3au1", WEAPON_G3SG1, "#G3SG1" },
	{ "famas", WEAPON_FAMAS, "#Famas" },
	{ "clarion", WEAPON_FAMAS, "#Famas" },
	{ "m4a1", WEAPON_M4A1, "#M4A1" },
	{ "aug", WEAPON_AUG, "#Aug" },
	{ "bullpup", WEAPON_AUG, "#Aug" },
	{ "sg550", WEAPON_SG550, "#SG550" },
	{ "krieg550", WEAPON_SG550, "#SG550" },
	{ "glock", WEAPON_GLOCK18, NULL },
	{ "9x19mm", WEAPON_GLOCK18, NULL },
	{ "usp", WEAPON_USP, NULL },
	{ "km45", WEAPON_USP, NULL },
	{ "p228", WEAPON_P228, NULL },
	{ "228compact", WEAPON_P228, NULL },
	{ "deagle", WEAPON_DEAGLE, NULL },
	{ "nighthawk", WEAPON_DEAGLE, NULL },
	{ "elites", WEAPON_ELITE, "#Beretta96G" },
	{ "fn57", WEAPON_FIVESEVEN, "#FiveSeven" },
	{ "fiveseven", WEAPON_FIVESEVEN, "#FiveSeven" },
	{ "m3", WEAPON_M3, NULL },
	{ "12gauge", WEAPON_M3, NULL },
	{ "xm1014", WEAPON_XM1014, NULL },
	{ "autoshotgun", WEAPON_XM1014, NULL },
	{ "mac10", WEAPON_MAC10, "#Mac10" },
	{ "tmp", WEAPON_TMP, "#tmp" },
	{ "mp", WEAPON_TMP, "#tmp" },
	{ "mp5", WEAPON_MP5N, NULL },
	{ "smg", WEAPON_MP5N, NULL },
	{ "ump45", WEAPON_UMP45, NULL },
	{ "p90", WEAPON_P90, NULL },
	{ "c90", WEAPON_P90, NULL },
	{ "m249", WEAPON_M249, NULL },
	{ NULL, WEAPON_NONE, NULL },
};

static const WeaponClassAliasInfo weaponClassAliasInfo[] =
{
	{ "p228", WEAPONCLASS_PISTOL },
	{ "???", WEAPONCLASS_PISTOL },
	{ "scout", WEAPONCLASS_SNIPERRIFLE },
	{ "hegren", WEAPONCLASS_GRENADE },
	{ "xm1014", WEAPONCLASS_SHOTGUN },
	{ "c4", WEAPONCLASS_GRENADE },
	{ "mac10", WEAPONCLASS_SUBMACHINEGUN },
	{ "aug", WEAPONCLASS_RIFLE },
	{ "sgren", WEAPONCLASS_GRENADE },
	{ "elites", WEAPONCLASS_PISTOL },
	{ "fn57", WEAPONCLASS_PISTOL },
	{ "ump45", WEAPONCLASS_SUBMACHINEGUN },
	{ "sg550", WEAPONCLASS_SNIPERRIFLE },
	{ "galil", WEAPONCLASS_RIFLE },
	{ "famas", WEAPONCLASS_RIFLE },
	{ "usp", WEAPONCLASS_PISTOL },
	{ "glock", WEAPONCLASS_PISTOL },
	{ "awp", WEAPONCLASS_SNIPERRIFLE },
	{ "mp5", WEAPONCLASS_SUBMACHINEGUN },
	{ "m249", WEAPONCLASS_MACHINEGUN },
	{ "m3", WEAPONCLASS_SHOTGUN },
	{ "m4a1", WEAPONCLASS_RIFLE },
	{ "tmp", WEAPONCLASS_SUBMACHINEGUN },
	{ "g3sg1", WEAPONCLASS_SNIPERRIFLE },
	{ "flash", WEAPONCLASS_GRENADE },
	{ "deagle", WEAPONCLASS_PISTOL },
	{ "sg552", WEAPONCLASS_RIFLE },
	{ "ak47", WEAPONCLASS_RIFLE },
	{ "knife", WEAPONCLASS_KNIFE },
	{ "p90", WEAPONCLASS_SUBMACHINEGUN },
	{ "shield", WEAPONCLASS_PISTOL },
	{ "grenade", WEAPONCLASS_GRENADE },
	{ "hegrenade", WEAPONCLASS_GRENADE },
	{ "glock18", WEAPONCLASS_PISTOL },
	{ "elite", WEAPONCLASS_PISTOL },
	{ "fiveseven", WEAPONCLASS_PISTOL },
	{ "mp5navy", WEAPONCLASS_SUBMACHINEGUN },
	{ "grenade", WEAPONCLASS_GRENADE },
	{ "pistol", WEAPONCLASS_PISTOL },
	{ "SMG", WEAPONCLASS_SUBMACHINEGUN },
	{ "machinegun", WEAPONCLASS_MACHINEGUN },
	{ "shotgun", WEAPONCLASS_SHOTGUN },
	{ "rifle", WEAPONCLASS_RIFLE },
	{ "sniper", WEAPONCLASS_SNIPERRIFLE },
	{ "none", WEAPONCLASS_NONE },
	{ NULL, WEAPONCLASS_NONE },
};

WeaponIdType AliasToWeaponID( const char *alias )
{
	if ( alias )
		for ( int i = 0; weaponAliasInfo[i].alias; ++i )
			if ( !stricmp( weaponAliasInfo[i].alias, alias ) ) return weaponAliasInfo[i].id;
	return WEAPON_NONE;
}

const char *BuyAliasToWeaponID( const char *alias, WeaponIdType &id )
{
	if ( alias )
		for ( int i = 0; weaponBuyAliasInfo[i].alias; ++i )
			if ( !stricmp( weaponBuyAliasInfo[i].alias, alias ) )
			{
				id = weaponBuyAliasInfo[i].id;
				return weaponBuyAliasInfo[i].failName;
			}
	id = WEAPON_NONE;
	return NULL;
}

const char *WeaponIDToAlias( int id )
{
	for ( int i = 0; weaponAliasInfo[i].alias; ++i )
		if ( weaponAliasInfo[i].id == id ) return weaponAliasInfo[i].alias;
	return NULL;
}

WeaponClassType AliasToWeaponClass( const char *alias )
{
	if ( alias )
		for ( int i = 0; weaponClassAliasInfo[i].alias; ++i )
			if ( !stricmp( weaponClassAliasInfo[i].alias, alias ) ) return weaponClassAliasInfo[i].id;
	return WEAPONCLASS_NONE;
}

WeaponClassType WeaponIDToWeaponClass( int id ) { return AliasToWeaponClass( WeaponIDToAlias( id ) ); }

bool IsPrimaryWeapon( int id )
{
	switch ( id )
	{
	case 3: case 5: case 7: case 8: case 12: case 13: case 14: case 15:
	case 18: case 19: case 20: case 21: case 22: case 23: case 24:
	case 27: case 28: case 30: case 99:
		return true;
	default:
		return false;
	}
}

bool IsSecondaryWeapon( int id )
{
	switch ( id )
	{
	case 1: case 10: case 11: case 16: case 17: case 26: return true;
	default: return false;
	}
}

AutoBuyInfoStruct g_autoBuyInfo[] =
{
	{ (AutoBuyClassType)129, "galil", "weapon_galil" },
	{ (AutoBuyClassType)129, "ak47", "weapon_ak47" },
	{ (AutoBuyClassType)257, "scout", "weapon_scout" },
	{ (AutoBuyClassType)129, "sg552", "weapon_sg552" },
	{ (AutoBuyClassType)257, "awp", "weapon_awp" },
	{ (AutoBuyClassType)257, "g3sg1", "weapon_g3sg1" },
	{ (AutoBuyClassType)129, "famas", "weapon_famas" },
	{ (AutoBuyClassType)129, "m4a1", "weapon_m4a1" },
	{ (AutoBuyClassType)129, "aug", "weapon_aug" },
	{ (AutoBuyClassType)257, "sg550", "weapon_sg550" },
	{ (AutoBuyClassType)34, "glock", "weapon_glock18" },
	{ (AutoBuyClassType)34, "usp", "weapon_usp" },
	{ (AutoBuyClassType)34, "p228", "weapon_p228" },
	{ (AutoBuyClassType)34, "deagle", "weapon_deagle" },
	{ (AutoBuyClassType)34, "elites", "weapon_elite" },
	{ (AutoBuyClassType)34, "fn57", "weapon_fiveseven" },
	{ (AutoBuyClassType)513, "m3", "weapon_m3" },
	{ (AutoBuyClassType)513, "xm1014", "weapon_xm1014" },
	{ (AutoBuyClassType)65, "mac10", "weapon_mac10" },
	{ (AutoBuyClassType)65, "tmp", "weapon_tmp" },
	{ (AutoBuyClassType)65, "mp5", "weapon_mp5navy" },
	{ (AutoBuyClassType)65, "ump45", "weapon_ump45" },
	{ (AutoBuyClassType)65, "p90", "weapon_p90" },
	{ (AutoBuyClassType)1025, "m249", "weapon_m249" },
	{ (AutoBuyClassType)5, "primammo", "primammo" },
	{ (AutoBuyClassType)6, "secammo", "secammo" },
	{ AUTOBUYCLASS_ARMOR, "vest", "item_kevlar" },
	{ AUTOBUYCLASS_ARMOR, "vesthelm", "item_assaultsuit" },
	{ AUTOBUYCLASS_GRENADE, "flash", "weapon_flashbang" },
	{ AUTOBUYCLASS_GRENADE, "hegren", "weapon_hegrenade" },
	{ AUTOBUYCLASS_GRENADE, "sgren", "weapon_smokegrenade" },
	{ AUTOBUYCLASS_NIGHTVISION, "nvgs", "nvgs" },
	{ AUTOBUYCLASS_DEFUSER, "defuser", "defuser" },
	{ (AutoBuyClassType)8193, "shield", "shield" },
	{ (AutoBuyClassType)0, "", "" },
};

static WeaponInfoStruct weaponInfo[] =
{
	{ 1, 600, 50, 13, 13, 52, 9, "weapon_p228" },
	{ 2, 400, 20, 30, 20, 120, 1, "weapon_glock18" },
	{ 17, 400, 20, 30, 20, 120, 1, "weapon_glock18" },
	{ 3, 2750, 80, 30, 10, 90, 4, "weapon_scout" },
	{ 5, 3000, 65, 8, 7, 32, 0, "weapon_xm1014" },
	{ 7, 1400, 25, 12, 30, 100, 5, "weapon_mac10" },
	{ 8, 3500, 60, 30, 30, 90, 2, "weapon_aug" },
	{ 10, 800, 20, 30, 30, 120, 1, "weapon_elite" },
	{ 11, 750, 50, 50, 20, 100, 8, "weapon_fiveseven" },
	{ 12, 1700, 25, 12, 25, 100, 5, "weapon_ump45" },
	{ 13, 4200, 60, 30, 30, 90, 2, "weapon_sg550" },
	{ 14, 2000, 60, 30, 35, 90, 2, "weapon_galil" },
	{ 15, 2250, 60, 30, 25, 90, 2, "weapon_famas" },
	{ 16, 500, 25, 12, 12, 100, 5, "weapon_usp" },
	{ 18, 4750, 125, 10, 10, 30, 7, "weapon_awp" },
	{ 19, 1500, 20, 30, 30, 120, 1, "weapon_mp5navy" },
	{ 20, 5750, 60, 30, 100, 200, 3, "weapon_m249" },
	{ 21, 1700, 65, 8, 8, 32, 0, "weapon_m3" },
	{ 22, 3100, 60, 30, 30, 90, 2, "weapon_m4a1" },
	{ 23, 1250, 20, 30, 30, 120, 1, "weapon_tmp" },
	{ 24, 5000, 80, 30, 20, 90, 4, "weapon_g3sg1" },
	{ 26, 650, 40, 7, 7, 35, 6, "weapon_deagle" },
	{ 27, 3500, 60, 30, 30, 90, 2, "weapon_sg552" },
	{ 28, 2500, 80, 30, 30, 90, 4, "weapon_ak47" },
	{ 30, 2350, 50, 50, 50, 100, 8, "weapon_p90" },
	{ 99, 2200, 0, 0, 0, 0, -1, NULL },
	{ 0, 0, 0, 0, 0, 0, -1, NULL },
};

const WeaponInfoStruct *GetWeaponInfo( int weaponID )
{
	for ( int i = 0; weaponInfo[i].id; ++i )
		if ( weaponInfo[i].id == weaponID ) return &weaponInfo[i];
	return NULL;
}

bool CanBuyWeaponByMaptype( int playerTeam, WeaponIdType weaponID, bool useAssasinationRestrictions )
{
	if ( useAssasinationRestrictions )
	{
		if ( playerTeam == 2 )
		{
			switch ( weaponID )
			{
			case WEAPON_P228: case WEAPON_XM1014: case WEAPON_AUG: case WEAPON_FIVESEVEN:
			case WEAPON_UMP45: case WEAPON_SG550: case WEAPON_FAMAS: case WEAPON_USP:
			case WEAPON_GLOCK18: case WEAPON_MP5N: case WEAPON_M249: case WEAPON_M3:
			case WEAPON_M4A1: case WEAPON_TMP: case WEAPON_DEAGLE: case WEAPON_P90:
			case WEAPON_SHIELDGUN:
				return true;
			}
		}
		else if ( playerTeam == 1 )
		{
			switch ( weaponID )
			{
			case WEAPON_P228: case WEAPON_MAC10: case WEAPON_ELITE: case WEAPON_UMP45:
			case WEAPON_GALIL: case WEAPON_USP: case WEAPON_GLOCK18: case WEAPON_AWP:
			case WEAPON_DEAGLE: case WEAPON_AK47:
				return true;
			}
		}
	}
	else
	{
		if ( playerTeam == 2 )
		{
			switch ( weaponID )
			{
			case WEAPON_P228: case WEAPON_SCOUT: case WEAPON_XM1014: case WEAPON_AUG:
			case WEAPON_FIVESEVEN: case WEAPON_UMP45: case WEAPON_SG550: case WEAPON_FAMAS:
			case WEAPON_USP: case WEAPON_GLOCK18: case WEAPON_AWP: case WEAPON_MP5N:
			case WEAPON_M249: case WEAPON_M3: case WEAPON_M4A1: case WEAPON_TMP:
			case WEAPON_DEAGLE: case WEAPON_P90: case WEAPON_SHIELDGUN:
				return true;
			}
		}
		else if ( playerTeam == 1 )
		{
			switch ( weaponID )
			{
			case WEAPON_P228: case WEAPON_SCOUT: case WEAPON_XM1014: case WEAPON_MAC10:
			case WEAPON_ELITE: case WEAPON_UMP45: case WEAPON_GALIL: case WEAPON_USP:
			case WEAPON_GLOCK18: case WEAPON_AWP: case WEAPON_MP5N: case WEAPON_M249:
			case WEAPON_M3: case WEAPON_G3SG1: case WEAPON_DEAGLE: case WEAPON_SG552:
			case WEAPON_AK47: case WEAPON_P90:
				return true;
			}
		}
	}
	return false;
}
