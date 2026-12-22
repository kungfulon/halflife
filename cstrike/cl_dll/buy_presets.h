#ifndef BUY_PRESETS_H
#define BUY_PRESETS_H

#include "weapontype.h"
#include <vector>

class KeyValues;

enum BuyPresetStringSizes
{
	BUY_PRESET_COMMAND_LEN = 256,
	MaxBuyPresetName = 64,
	MaxBuyPresetImageFname = 64,
};

enum AmmoSizeType
{
	AMMO_PERCENT = 0,
	AMMO_CLIPS = 1,
	AMMO_ROUNDS = 2,
};

class BuyPresetWeapon
{
protected:
	const wchar_t *m_name;
	WeaponIdType m_weaponID;
	AmmoSizeType m_ammoType;
	int m_ammoAmount;
	bool m_fillAmmo;

public:
	BuyPresetWeapon( void );
	BuyPresetWeapon(WeaponIdType);
	BuyPresetWeapon &operator=(const BuyPresetWeapon &);
	const wchar_t *GetName( void ) const { return m_name; }
	WeaponIdType GetWeaponID( void ) const { return m_weaponID; }
	void SetWeaponID(WeaponIdType);
	void SetAmmoType( AmmoSizeType value ) { m_ammoType = value; }
	void SetAmmoAmount( int value ) { m_ammoAmount = value; }
	void SetFillAmmo( bool value ) { m_fillAmmo = value; }
	AmmoSizeType GetAmmoType( void ) const { return m_ammoType; }
	int GetAmmoAmount( void ) const { return m_ammoAmount; }
	bool GetFillAmmo( void ) const { return m_fillAmmo; }
};

class WeaponSet
{
public:
	BuyPresetWeapon m_primaryWeapon;
	BuyPresetWeapon m_secondaryWeapon;
	bool m_isRebuy;
	int m_armor;
	bool m_helmet;
	bool m_smokeGrenade;
	bool m_HEGrenade;
	int m_flashbangs;
	bool m_defuser;
	bool m_nightvision;
	int m_extraCash;
	bool m_isSecondaryOptional;
	bool m_isArmorOptional;
	bool m_isSmokeOptional;
	bool m_isHEGrenadeOptional;
	bool m_isFlashbangOptional;
	bool m_isDefuserOptional;
	bool m_isNightvisionOptional;
	bool m_isCashOptional;

	WeaponSet( void );
	void GetCurrent(int &, WeaponSet &, bool) const;
	void GetFromScratch(int &, WeaponSet &, bool) const;
	void GenerateBuyCommands(char *) const;
	int FullCost( void ) const;
	void Reset( void );
	const BuyPresetWeapon &GetPrimaryWeapon( void ) const { return m_primaryWeapon; }
	const BuyPresetWeapon &GetSecondaryWeapon( void ) const { return m_secondaryWeapon; }
};

typedef std::vector<WeaponSet> WeaponSetList;
typedef WeaponSetList::iterator WeaponSetListIt;

class BuyPreset
{
	wchar_t m_name[64];
	bool m_isAutobuy;
	WeaponSetList m_weaponList;

public:
	BuyPreset( void );
	~BuyPreset( void );
	void SetName(const wchar_t *);
	const wchar_t *GetName( void ) const { return m_name; }
	void Parse(KeyValues *);
	void Save(KeyValues *);
	int GetNumSets( void ) const { return m_weaponList.size(); }
	const WeaponSet *GetSet(int) const;
	int FullCost( void ) const;
	void DeleteSet(int);
	void SwapSet(int, int);
	void ReplaceSet(int, const WeaponSet &);
	bool IsUsedForAutobuy( void ) const { return m_isAutobuy; }
	void SetAutobuy( bool value ) { m_isAutobuy = value; }
};

typedef std::vector<BuyPreset> BuyPresetList;
typedef BuyPresetList::iterator BuyPresetListIt;

class BuyPresetManager
{
	BuyPresetList m_presets;
	BuyPresetList m_editPresets;
	bool m_hasNightvision;
	bool m_hasDefuser;
	char *m_rebuyString;

public:
	BuyPresetManager( void );
	void Reset( void );
	void ResetItems( void )
	{
		m_hasDefuser = false;
		m_hasNightvision = false;
	}
	void Save( void );
	void PurchasePreset(int, bool);
	int GetNumPresets( void ) const { return m_presets.size(); }
	const BuyPreset *GetPreset(int) const;
	int GetAutobuyPresetIndex( void ) const;
	void SetNightvision( bool value ) { m_hasNightvision = value; }
	void SetDefuser( bool value ) { m_hasDefuser = value; }
	bool HasNightvision( void ) const { return m_hasNightvision; }
	bool HasDefuser( void ) const { return m_hasDefuser; }
	void SetPresets( const BuyPresetList & value ) { m_presets = value; }
	void SetEditPresets( const BuyPresetList & value ) { m_editPresets = value; }
	int GetNumEditPresets( void ) const { return m_editPresets.size(); }
	BuyPreset *GetEditPreset(int);
	const BuyPresetList &GetEditPresets( void ) const { return m_editPresets; }
	void ResetEditPresets( void ) { m_editPresets = m_presets; }
	void ResetEditToDefaults( void );
	const char *GetRebuyString( void );
};

extern BuyPresetManager *TheBuyPresets;

bool IsDEMapType();
bool IsASMapType();

void ShowBuyPresetMainMenu( bool show, int page );
void ShowBuyPresetEditMenu( int index );
const char *ImageFnameFromWeaponID( WeaponIdType weaponID, bool isPrimary );

#endif // BUY_PRESETS_H
