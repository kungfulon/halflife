#ifndef BUY_PRESET_WEAPON_INFO_H
#define BUY_PRESET_WEAPON_INFO_H

#include "buy_presets.h"
#include "ammo.h"

typedef std::vector<BuyPresetWeapon> BuyPresetWeaponList;

WeaponIdType ClientWeaponIDToGameWeaponID( ClientWeaponIdType id );
const wchar_t *WeaponIDToDisplayName( WeaponIdType weaponID );
int CalcClipsNeeded( const BuyPresetWeapon *pWeapon, const WeaponInfoStruct *pInfo, const int *ammo );
bool CanBuyWeapon( ClientWeaponIdType currentPrimaryID, ClientWeaponIdType currentSecondaryID, WeaponIdType weaponID );
BuyPresetWeaponList CareerWeaponList( const BuyPresetWeaponList &source, bool isPrimary, ClientWeaponIdType currentClientID );
void FillClientAmmo( int *ammo );
ClientWeaponIdType GetClientWeaponID( bool primary );

#endif // BUY_PRESET_WEAPON_INFO_H
