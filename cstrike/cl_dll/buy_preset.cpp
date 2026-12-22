#include <math.h>
#include <algorithm>
#include <wchar.h>
#include "hud.h"
#include "cl_util.h"
#include "ammohistory.h"
#include "net_api.h"
#include "cl_entity.h"
#include "shared_util.h"
#include "GameUI/ICareerUI.h"
#include "vgui/KeyValues.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"
#include "buy_preset_debug.h"
#include "buy_preset_weapon_info.h"

extern ICareerUI *g_pCareerUI;

static bool CareerIsFlashbangTask()
{
	if ( !g_pCareerUI->IsPlayingMatch() )
		return false;

	ITaskVec *tv = g_pCareerUI->GetCurrentTaskVec();
	if ( tv )
	{
		for ( ITaskVecIt it = tv->begin(); it != tv->end(); ++it )
		{
			ICareerTask *task = *it;
			if ( task && !task->IsComplete() && !strcasecmp( task->GetTaskName(), "killblind" ) )
				return true;
		}
	}
	return false;
}

static bool CareerIsHEGrenadeTask()
{
	if ( !g_pCareerUI->IsPlayingMatch() )
		return false;

	ITaskVec *tv = g_pCareerUI->GetCurrentTaskVec();
	if ( tv )
	{
		for ( ITaskVecIt it = tv->begin(); it != tv->end(); ++it )
		{
			ICareerTask *task = *it;
			if ( task && !task->IsComplete() && (!strcasecmp( task->GetWeaponName(), "grenade" ) ||
				 !strcasecmp( task->GetWeaponName(), "hegren" )) )
				return true;
		}
	}
	return false;
}

// The callers check the team before ownership. GCC splits out the map check here.
static bool CanBuyDefuser()
{
	return g_iTeamNumber == 2 && IsDEMapType();
}

WeaponSet::WeaponSet()
{
	m_isRebuy = false;
	Reset();
}

void WeaponSet::Reset()
{
	BuyPresetWeapon blank;
	m_primaryWeapon = blank;
	m_secondaryWeapon = blank;

	m_armor = 0;
	m_helmet = false;
	m_smokeGrenade = false;
	m_HEGrenade = false;
	m_flashbangs = 0;
	m_defuser = false;
	m_nightvision = false;
	m_extraCash = 0;

	m_isSecondaryOptional = false;
	m_isArmorOptional = false;
	m_isSmokeOptional = false;
	m_isHEGrenadeOptional = false;
	m_isFlashbangOptional = false;
	m_isDefuserOptional = false;
	m_isNightvisionOptional = false;
	m_isCashOptional = true;
}

void WeaponSet::GetCurrent( int &cost, WeaponSet &ws, bool withCareer ) const
{
	cost = 0;
	ws.Reset();

	net_status_t status;
	gEngfuncs.pNetAPI->Status( &status );
	if ( status.connected )
	{
		cl_entity_t *player = gEngfuncs.GetLocalPlayer();
		if ( !player->player || (g_iTeamNumber != 1 && g_iTeamNumber != 2) )
		{
			cost = -1;
			return;
		}
	}
	else
	{
		cost = -1;
		return;
	}

	if ( g_PlayerExtraInfo[gEngfuncs.GetLocalPlayer()->index].vip )
		return;

	if ( !m_isArmorOptional )
	{
		if ( m_armor > gHUD.m_Battery.GetArmorPercent() )
		{
			cost += KEVLAR_PRICE;
			ws.m_armor = 100;
		}
	}
	if ( !m_isArmorOptional && m_helmet && m_armor > 0 )
	{
		if ( !gHUD.m_Battery.HasHelmet() )
		{
			cost += HELMET_PRICE;
			ws.m_helmet = true;
		}
	}

	WEAPON *pWeapon = gWR.GetWeapon( ID_SMOKEGRENADE );
	bool hasSmokeGrenade = !pWeapon || gWR.HasAmmo( pWeapon );
	if ( !m_isSmokeOptional && m_smokeGrenade && pWeapon && !gWR.HasAmmo( pWeapon ) )
	{
		cost += SMOKEGRENADE_PRICE;
		ws.m_smokeGrenade = true;
		hasSmokeGrenade = true;
	}

	pWeapon = gWR.GetWeapon( ID_HEGRENADE );
	bool hasHEGrenade = !pWeapon || gWR.HasAmmo( pWeapon );
	if ( !m_isHEGrenadeOptional && m_HEGrenade && !hasHEGrenade )
	{
		cost += HEGRENADE_PRICE;
		ws.m_HEGrenade = true;
		hasHEGrenade = true;
	}

	pWeapon = gWR.GetWeapon( ID_FLASHBANG );
	int numFlashbangs = pWeapon ? gWR.CountAmmo( pWeapon->iAmmoType ) : 0;
	if ( !m_isFlashbangOptional && m_flashbangs && pWeapon && m_flashbangs > numFlashbangs )
	{
		int count = m_flashbangs - numFlashbangs;
		cost += count * FLASHBANG_PRICE;
		ws.m_flashbangs = count;
		numFlashbangs += count;
	}

	if ( !m_isDefuserOptional && m_defuser && g_iTeamNumber == 2 && !TheBuyPresets->HasDefuser() && CanBuyDefuser() )
	{
		cost += DEFUSEKIT_PRICE;
		ws.m_defuser = true;
	}
	if ( !m_isNightvisionOptional && m_nightvision && !TheBuyPresets->HasNightvision() )
	{
		cost += NVG_PRICE;
		ws.m_nightvision = true;
	}
	if ( !m_isCashOptional && m_extraCash )
	{
		cost += m_extraCash;
		ws.m_extraCash = m_extraCash;
	}

	if ( withCareer && !m_isRebuy )
	{
		if ( CareerIsFlashbangTask() && numFlashbangs < 2 )
		{
			int count = 2 - numFlashbangs;
			cost += count * FLASHBANG_PRICE;
			ws.m_flashbangs += count;
			numFlashbangs += count;
		}
	}
	if ( withCareer && !m_isRebuy && CareerIsHEGrenadeTask() && !hasHEGrenade )
	{
		cost += HEGRENADE_PRICE;
		ws.m_HEGrenade = true;
		hasHEGrenade = true;
	}

	ClientWeaponIdType primaryClientID = GetClientWeaponID( true );
	ClientWeaponIdType secondaryClientID = GetClientWeaponID( false );
	WeaponIdType primaryID = ClientWeaponIDToGameWeaponID( primaryClientID );
	WeaponIdType secondaryID = ClientWeaponIDToGameWeaponID( secondaryClientID );

	BuyPresetWeaponList primaryWeaponList;
	if ( m_isRebuy && primaryID != WEAPON_NONE && primaryID != m_primaryWeapon.GetWeaponID() )
	{
		BuyPresetWeapon weapon( primaryID );
		weapon.SetAmmoType( AMMO_ROUNDS );
		weapon.SetFillAmmo( false );
		weapon.SetAmmoAmount( m_primaryWeapon.GetAmmoAmount() );
		primaryWeaponList.push_back( weapon );
	}
	primaryWeaponList.push_back( m_primaryWeapon );
	BuyPresetWeaponList primaryWeapons = withCareer ?
		CareerWeaponList( primaryWeaponList, true, primaryClientID ) : primaryWeaponList;

	BuyPresetWeaponList secondaryWeaponList;
	secondaryWeaponList.push_back( m_secondaryWeapon );
	BuyPresetWeaponList secondaryWeapons = withCareer ?
		CareerWeaponList( secondaryWeaponList, false, secondaryClientID ) : secondaryWeaponList;

	int currentCost = cost;
	int ammo[AMMO_MAX_TYPES];
	memset( ammo, 0, sizeof( ammo ) );
	FillClientAmmo( ammo );
	const BuyPresetWeapon *primaryWeaponToBuy = NULL;
	const BuyPresetWeapon *secondaryWeaponToBuy = NULL;
	int primaryClipsToBuy = 0;
	int secondaryClipsToBuy = 0;
	int currentNonWeaponCost = currentCost;
	bool doneBuyingWeapons = false;
	int currentCash = gHUD.m_accountBalance.m_iAccount;

	if ( m_isRebuy )
		doneBuyingWeapons = true;

	for ( BuyPresetWeaponList::const_iterator primaryWeapon = primaryWeapons.begin();
		  primaryWeapon != primaryWeapons.end() && !doneBuyingWeapons; ++primaryWeapon )
	{
		currentCost = currentNonWeaponCost;
		int primaryClips = 0;
		primaryClipsToBuy = 0;
		primaryWeaponToBuy = NULL;
		FillClientAmmo( ammo );

		WeaponIdType weaponID = primaryWeapon->GetWeaponID();
		if ( weaponID == WEAPON_NONE )
			weaponID = primaryID;
		const WeaponInfoStruct *primaryInfo = GetWeaponInfo( weaponID );
		if ( primaryInfo )
		{
			primaryClips = CalcClipsNeeded( &*primaryWeapon, primaryInfo, ammo );
			int primaryWeaponCost = weaponID == primaryID ? 0 : primaryInfo->cost;
			currentCost += primaryWeaponCost;
			currentCost += primaryClips * primaryInfo->clipCost;
			ammo[primaryInfo->ammoType] += primaryClips * primaryInfo->buyClipSize;

			if ( IsPresetCurrentCostDebuggingEnabled() )
				gEngfuncs.Con_DPrintf( "\t%5.5d (%s)\n", primaryWeaponCost, WeaponIDToAlias( weaponID ) );
			if ( IsPresetCurrentCostDebuggingEnabled() )
				gEngfuncs.Con_DPrintf( "\t%5.5d (ammo)\n", primaryClips * primaryInfo->clipCost );

			if ( currentCost > currentCash )
			{
				currentCost = currentNonWeaponCost;
				continue;
			}
			if ( !CanBuyWeapon( primaryClientID, secondaryClientID, weaponID ) && weaponID != primaryID )
			{
				currentCost = currentNonWeaponCost;
				continue;
			}

			primaryWeaponToBuy = &*primaryWeapon;
			primaryClipsToBuy = primaryClips;
		}

		if ( secondaryWeapons.empty() )
		{
			if ( IsPresetCurrentCostDebuggingEnabled() )
				gEngfuncs.Con_DPrintf( "\t\t\tDone buying weapons (no secondary)\n" );
			doneBuyingWeapons = true;
			break;
		}
		if ( m_isSecondaryOptional )
		{
			if ( IsPresetCurrentCostDebuggingEnabled() )
				gEngfuncs.Con_DPrintf( "\t\t\tDone buying required weapons (secondary is optional)\n" );
			doneBuyingWeapons = true;
			break;
		}

		for ( BuyPresetWeaponList::const_iterator secondaryWeapon = secondaryWeapons.begin();
			  secondaryWeapon != secondaryWeapons.end(); ++secondaryWeapon )
		{
			currentCost = currentNonWeaponCost;
			FillClientAmmo( ammo );
			if ( primaryInfo )
			{
				currentCost += weaponID == primaryID ? 0 : primaryInfo->cost;
				currentCost += primaryClips * primaryInfo->clipCost;
				ammo[primaryInfo->ammoType] += primaryClips * primaryInfo->buyClipSize;
			}

			int currentCostWithoutSecondary = currentCost;
			WeaponIdType weaponID = secondaryWeapon->GetWeaponID();
			if ( weaponID == WEAPON_NONE )
				weaponID = secondaryID;
			const WeaponInfoStruct *secondaryInfo = GetWeaponInfo( weaponID );
			if ( !secondaryInfo )
				continue;

			int secondaryClips = CalcClipsNeeded( &*secondaryWeapon, secondaryInfo, ammo );
			int secondaryWeaponCost = weaponID == secondaryID ? 0 : secondaryInfo->cost;
			currentCost += secondaryWeaponCost;
			currentCost += secondaryClips * secondaryInfo->clipCost;
			ammo[secondaryInfo->ammoType] += secondaryClips * secondaryInfo->buyClipSize;

			if ( IsPresetCurrentCostDebuggingEnabled() )
				gEngfuncs.Con_DPrintf( "\t%5.5d (%s)\n", secondaryWeaponCost, WeaponIDToAlias( weaponID ) );
			if ( IsPresetCurrentCostDebuggingEnabled() )
				gEngfuncs.Con_DPrintf( "\t%5.5d (ammo)\n", secondaryClips * secondaryInfo->clipCost );

			if ( currentCost > currentCash )
			{
				currentCost = currentCostWithoutSecondary;
				continue;
			}
			if ( !CanBuyWeapon( primaryClientID, secondaryClientID, weaponID ) && weaponID != secondaryID )
			{
				currentCost = currentCostWithoutSecondary;
				continue;
			}

			secondaryWeaponToBuy = &*secondaryWeapon;
			secondaryClipsToBuy = secondaryClips;
			doneBuyingWeapons = true;
			if ( IsPresetCurrentCostDebuggingEnabled() )
				gEngfuncs.Con_DPrintf( "\t\t\tDone buying weapons (primary && secondary)\n" );
			break;
		}
	}

	cost = currentCost;

	if ( primaryWeaponToBuy )
	{
		BuyPresetWeapon weapon = *primaryWeaponToBuy;
		weapon.SetAmmoAmount( primaryClipsToBuy );
		weapon.SetAmmoType( AMMO_CLIPS );
		ws.m_primaryWeapon = weapon;
	}
	else if ( !m_isRebuy )
	{
		for ( BuyPresetWeaponList::const_iterator primaryWeapon = primaryWeapons.begin(); primaryWeapon != primaryWeapons.end(); ++primaryWeapon )
		{
			int weaponID = primaryWeapon->GetWeaponID();
			if ( weaponID != WEAPON_NONE )
			{
				cost = -1;
				ws.Reset();
				return;
			}
		}
	}
	if ( secondaryWeaponToBuy )
	{
		BuyPresetWeapon weapon = *secondaryWeaponToBuy;
		weapon.SetAmmoAmount( secondaryClipsToBuy );
		weapon.SetAmmoType( AMMO_CLIPS );
		ws.m_secondaryWeapon = weapon;
	}
	else if ( !m_isSecondaryOptional )
	{
		if ( !m_isRebuy )
		{
			for ( BuyPresetWeaponList::const_iterator secondaryWeapon = secondaryWeapons.begin(); secondaryWeapon != secondaryWeapons.end(); ++secondaryWeapon )
			{
				int weaponID = secondaryWeapon->GetWeaponID();
				if ( weaponID != WEAPON_NONE )
				{
					cost = -1;
					ws.Reset();
					return;
				}
			}
		}
	}

	const char *remainder = SharedParse( TheBuyPresets->GetRebuyString() );
	const char *token;
	while ( remainder )
	{
		token = SharedGetToken();
		if ( !token || !*token )
			return;

		if ( !strcasecmp( token, "PrimaryWeapon" ) )
		{
			if ( m_isRebuy )
			{
				if ( !primaryWeaponToBuy && !primaryWeapons.empty() )
				{
					int currentCost = cost;
					for ( BuyPresetWeaponList::const_iterator weapon = primaryWeapons.begin(); weapon != primaryWeapons.end(); ++weapon )
					{
						primaryWeaponToBuy = NULL;
						primaryClipsToBuy = 0;
						currentCost = cost;
						FillClientAmmo( ammo );
						if ( weapon->GetWeaponID() == WEAPON_NONE )
						{
							currentCost = cost;
							continue;
						}

						const WeaponInfoStruct *info = GetWeaponInfo( weapon->GetWeaponID() );
						BuyPresetWeapon weaponWithOneClip = *weapon;
						weaponWithOneClip.SetAmmoType( AMMO_CLIPS );
						weaponWithOneClip.SetAmmoAmount( 1 );
						weaponWithOneClip.SetFillAmmo( false );
						int clips = CalcClipsNeeded( &weaponWithOneClip, info, ammo );
						int weaponCost = info->cost;
						currentCost += weaponCost;
						currentCost += clips * info->clipCost;
						ammo[info->ammoType] += clips * info->buyClipSize;

						if ( IsPresetCurrentCostDebuggingEnabled() )
							gEngfuncs.Con_DPrintf( "\t%5.5d (%s)\n", weaponCost, WeaponIDToAlias( weapon->GetWeaponID() ) );
						if ( IsPresetCurrentCostDebuggingEnabled() )
							gEngfuncs.Con_DPrintf( "\t%5.5d (ammo)\n", clips * info->clipCost );

						if ( currentCost > currentCash )
						{
							currentCost = cost;
							continue;
						}
						if ( !CanBuyWeapon( primaryClientID, secondaryClientID, weapon->GetWeaponID() ) && weapon->GetWeaponID() != primaryID )
						{
							currentCost = cost;
							continue;
						}

						primaryWeaponToBuy = &*weapon;
						primaryClipsToBuy = clips;
						if ( IsPresetCurrentCostDebuggingEnabled() )
							gEngfuncs.Con_DPrintf( "\t\t\tDone buying weapons (optional primary)\n" );
						break;
					}
					if ( primaryWeaponToBuy )
					{
						cost = currentCost;
						BuyPresetWeapon weapon = *primaryWeaponToBuy;
						weapon.SetAmmoAmount( primaryClipsToBuy );
						weapon.SetAmmoType( AMMO_CLIPS );
						ws.m_primaryWeapon = weapon;
					}
				}

				if ( !primaryWeaponToBuy && primaryID != WEAPON_NONE )
				{
					BuyPresetWeapon weapon( primaryID );
					weapon.SetAmmoType( AMMO_CLIPS );
					weapon.SetAmmoAmount( 1 );
					weapon.SetFillAmmo( false );
					ws.m_primaryWeapon = weapon;
					primaryWeaponToBuy = &ws.m_primaryWeapon;
					primaryClipsToBuy = 0;
				}
			}
		}
		else if ( !strcasecmp( token, "PrimaryAmmo" ) )
		{
			if ( primaryWeaponToBuy )
			{
				int id = primaryWeaponToBuy->GetWeaponID();
				if ( !id )
					id = primaryID;
				if ( m_isRebuy && primaryWeaponToBuy->GetAmmoType() == AMMO_ROUNDS )
				{
					const WeaponInfoStruct *info = GetWeaponInfo( id );
					if ( info )
					{
						int roundsLeft = primaryWeaponToBuy->GetAmmoAmount() - ammo[info->ammoType];
						if ( roundsLeft > 0 )
						{
							int clipsLeft = info->buyClipSize > 0 ? (int)ceilf( (float)roundsLeft / info->buyClipSize ) : 0;
							while ( clipsLeft > 0 && info->clipCost + cost <= currentCash )
							{
								ws.m_primaryWeapon.SetAmmoAmount( ws.m_primaryWeapon.GetAmmoAmount() + 1 );
								ammo[info->ammoType] += std::min( info->maxRounds, info->buyClipSize );
								--clipsLeft;
								cost += info->clipCost;
							}
						}
					}
				}
				else if ( primaryWeaponToBuy->GetFillAmmo() )
				{
					const WeaponInfoStruct *info = GetWeaponInfo( id );
					if ( info )
					{
						int roundsLeft = info->maxRounds - ammo[info->ammoType];
						int clipsLeft = info->buyClipSize > 0 ? (int)ceilf( (float)roundsLeft / info->buyClipSize ) : 0;
						while ( clipsLeft > 0 && info->clipCost + cost <= currentCash )
						{
							ws.m_primaryWeapon.SetAmmoAmount( ws.m_primaryWeapon.GetAmmoAmount() + 1 );
							ammo[info->ammoType] += std::min( info->maxRounds, info->buyClipSize );
							--clipsLeft;
							cost += info->clipCost;
						}
					}
				}
			}
		}
		else if ( !strcasecmp( token, "SecondaryWeapon" ) )
		{
			if ( (m_isRebuy || m_isSecondaryOptional) && !secondaryWeaponToBuy && !secondaryWeapons.empty() )
			{
				int currentCost = cost;
				const WeaponInfoStruct *primaryInfo = primaryWeaponToBuy ? GetWeaponInfo( primaryWeaponToBuy->GetWeaponID() ) : NULL;
				for ( BuyPresetWeaponList::const_iterator secondaryWeapon = secondaryWeapons.begin();
					  secondaryWeapon != secondaryWeapons.end(); ++secondaryWeapon )
				{
					secondaryWeaponToBuy = NULL;
					secondaryClipsToBuy = 0;
					currentCost = cost;
					FillClientAmmo( ammo );
					if ( primaryInfo )
						ammo[primaryInfo->ammoType] += ws.m_primaryWeapon.GetAmmoAmount() * primaryInfo->buyClipSize;

					WeaponIdType weaponID = secondaryWeapon->GetWeaponID();
					if ( weaponID == WEAPON_NONE )
						weaponID = secondaryID;
					const WeaponInfoStruct *secondaryInfo = GetWeaponInfo( weaponID );
					if ( !secondaryInfo )
					{
						currentCost = cost;
						continue;
					}

					int secondaryClips = CalcClipsNeeded( &*secondaryWeapon, secondaryInfo, ammo );
					int secondaryWeaponCost = weaponID == secondaryID ? 0 : secondaryInfo->cost;
					currentCost += secondaryWeaponCost;
					currentCost += secondaryClips * secondaryInfo->clipCost;
					ammo[secondaryInfo->ammoType] += secondaryClips * secondaryInfo->buyClipSize;

					if ( IsPresetCurrentCostDebuggingEnabled() )
						gEngfuncs.Con_DPrintf( "\t%5.5d (%s)\n", secondaryWeaponCost, WeaponIDToAlias( weaponID ) );
					if ( IsPresetCurrentCostDebuggingEnabled() )
						gEngfuncs.Con_DPrintf( "\t%5.5d (ammo)\n", secondaryClips * secondaryInfo->clipCost );

					if ( currentCost > currentCash )
					{
						currentCost = cost;
						continue;
					}
					if ( !CanBuyWeapon( primaryClientID, secondaryClientID, weaponID ) && weaponID != secondaryID )
					{
						currentCost = cost;
						continue;
					}

					secondaryWeaponToBuy = &*secondaryWeapon;
					secondaryClipsToBuy = secondaryClips;
					if ( IsPresetCurrentCostDebuggingEnabled() )
						gEngfuncs.Con_DPrintf( "\t\t\tDone buying weapons (optional secondary)\n" );
					break;
				}

				if ( secondaryWeaponToBuy )
				{
					cost = currentCost;
					BuyPresetWeapon weapon = *secondaryWeaponToBuy;
					weapon.SetAmmoAmount( secondaryClipsToBuy );
					weapon.SetAmmoType( AMMO_CLIPS );
					ws.m_secondaryWeapon = weapon;
				}
			}
		}
		else if ( !strcasecmp( token, "SecondaryAmmo" ) )
		{
			if ( secondaryWeaponToBuy )
			{
				if ( secondaryWeaponToBuy->GetFillAmmo() )
				{
					int weaponID = secondaryWeaponToBuy->GetWeaponID();
					if ( !weaponID )
						weaponID = secondaryID;
					const WeaponInfoStruct *info = GetWeaponInfo( weaponID );
					if ( info )
					{
						int roundsLeft = info->maxRounds - ammo[info->ammoType];
						int clipsLeft = info->buyClipSize > 0 ? (int)ceilf( (float)roundsLeft / info->buyClipSize ) : 0;
						while ( clipsLeft > 0 && info->clipCost + cost <= currentCash )
						{
							ws.m_secondaryWeapon.SetAmmoAmount( ws.m_secondaryWeapon.GetAmmoAmount() + 1 );
							ammo[info->ammoType] += std::min( info->maxRounds, info->buyClipSize );
							--clipsLeft;
							cost += info->clipCost;
						}
					}
				}
			}
		}
		else if ( !strcasecmp( token, "Defuser" ) )
		{
			if ( !ws.m_defuser && m_defuser && g_iTeamNumber == 2 && !TheBuyPresets->HasDefuser() )
			{
				if ( CanBuyDefuser() && cost + DEFUSEKIT_PRICE <= currentCash )
				{
					cost += DEFUSEKIT_PRICE;
					ws.m_defuser = true;
				}
			}
		}
		else if ( !strcasecmp( token, "Armor" ) )
		{
			if ( !ws.m_armor && m_armor > gHUD.m_Battery.GetArmorPercent() && cost + KEVLAR_PRICE <= currentCash )
			{
				cost += KEVLAR_PRICE;
				ws.m_armor = 100;
			}
			// The original tests the vest price but charges only the helmet price.
			if ( !ws.m_helmet && m_helmet && m_armor > 0 && !gHUD.m_Battery.HasHelmet() && cost + KEVLAR_PRICE <= currentCash )
			{
				cost += HELMET_PRICE;
				ws.m_helmet = true;
			}
		}
		else if ( !strcasecmp( token, "HEGrenade" ) )
		{
			if ( m_HEGrenade && !hasHEGrenade && cost + HEGRENADE_PRICE <= currentCash )
			{
				cost += HEGRENADE_PRICE;
				ws.m_HEGrenade = true;
				hasHEGrenade = true;
			}
		}
		else if ( !strcasecmp( token, "Flashbang" ) )
		{
			int remainingFlashbangs = m_flashbangs - numFlashbangs;
			while ( remainingFlashbangs > 0 )
			{
				if ( cost + FLASHBANG_PRICE <= currentCash )
				{
					cost += FLASHBANG_PRICE;
					++ws.m_flashbangs;
					++numFlashbangs;
				}
				--remainingFlashbangs;
			}
		}
		else if ( !strcasecmp( token, "SmokeGrenade" ) )
		{
			if ( m_smokeGrenade && !hasSmokeGrenade && cost + SMOKEGRENADE_PRICE <= currentCash )
			{
				cost += SMOKEGRENADE_PRICE;
				ws.m_smokeGrenade = true;
				hasSmokeGrenade = true;
			}
		}
		else if ( !strcasecmp( token, "NightVision" ) )
		{
			if ( !ws.m_nightvision && m_nightvision && !TheBuyPresets->HasNightvision() && cost + NVG_PRICE <= currentCash )
			{
				cost += NVG_PRICE;
				ws.m_nightvision = true;
			}
		}
		else if ( !strcasecmp( token, "ExtraCash" ) )
		{
			if ( !ws.m_extraCash && m_extraCash )
			{
				int cashLeft = currentCash - cost;
				int reservedCash = std::min( cashLeft, m_extraCash );
				cost += reservedCash;
				ws.m_extraCash = reservedCash;
			}
		}

		remainder = SharedParse( remainder );
	}
	if ( cost > currentCash )
	{
		cost = -1;
		ws.Reset();
	}
	else
		cost -= ws.m_extraCash;
}

void WeaponSet::GetFromScratch( int &cost, WeaponSet &ws, bool full ) const
{
	cost = 0;
	ws.Reset();

	int ammo[AMMO_MAX_TYPES];
	memset( ammo, 0, sizeof( ammo ) );

	const WeaponInfoStruct *primaryInfo = GetWeaponInfo( m_primaryWeapon.GetWeaponID() );
	if ( primaryInfo )
	{
		int primaryClips = CalcClipsNeeded( &m_primaryWeapon, primaryInfo, ammo );
		int primaryWeaponCost = primaryInfo->cost;
		cost += primaryWeaponCost;
		cost += primaryClips * primaryInfo->clipCost;
		ammo[primaryInfo->ammoType] += primaryClips * primaryInfo->buyClipSize;

		ws.m_primaryWeapon = m_primaryWeapon;
		ws.m_primaryWeapon.SetAmmoAmount( primaryClips );
		ws.m_primaryWeapon.SetAmmoType( AMMO_CLIPS );
		ws.m_primaryWeapon.SetFillAmmo( false );
	}

	if ( full || !m_isSecondaryOptional )
	{
		const BuyPresetWeapon *pSecondaryWeapon = &m_secondaryWeapon;
		const WeaponInfoStruct *secondaryInfo = GetWeaponInfo( pSecondaryWeapon->GetWeaponID() );
		if ( secondaryInfo )
		{
			int secondaryClips = CalcClipsNeeded( pSecondaryWeapon, secondaryInfo, ammo );
			int secondaryWeaponCost = secondaryInfo->cost;
			cost += secondaryWeaponCost;
			cost += secondaryClips * secondaryInfo->clipCost;
			ammo[secondaryInfo->ammoType] += secondaryClips * secondaryInfo->buyClipSize;

			ws.m_secondaryWeapon = *pSecondaryWeapon;
			ws.m_secondaryWeapon.SetAmmoAmount( secondaryClips );
			ws.m_secondaryWeapon.SetAmmoType( AMMO_CLIPS );
			ws.m_secondaryWeapon.SetFillAmmo( false );
		}
	}

	if ( full || !m_isArmorOptional )
	{
		if ( m_armor )
		{
			cost += m_helmet ? ASSAULTSUIT_PRICE : KEVLAR_PRICE;
			ws.m_armor = m_armor;
			ws.m_helmet = m_helmet;
		}
	}

	if ( full || !m_isSmokeOptional )
	{
		if ( m_smokeGrenade )
		{
			cost += SMOKEGRENADE_PRICE;
			ws.m_smokeGrenade = m_smokeGrenade;
		}
	}

	if ( full || !m_isHEGrenadeOptional )
	{
		if ( m_HEGrenade )
		{
			cost += HEGRENADE_PRICE;
			ws.m_HEGrenade = m_HEGrenade;
		}
	}

	if ( full || !m_isFlashbangOptional )
	{
		cost += m_flashbangs * FLASHBANG_PRICE;
		ws.m_flashbangs = m_flashbangs;
	}

	if ( full || !m_isDefuserOptional )
	{
		if ( m_defuser )
		{
			cost += DEFUSEKIT_PRICE;
			ws.m_defuser = m_defuser;
		}
	}

	if ( full || !m_isNightvisionOptional )
	{
		if ( m_nightvision )
		{
			cost += NVG_PRICE;
			ws.m_nightvision = m_nightvision;
		}
	}

	if ( full || !m_isCashOptional )
	{
		cost += m_extraCash;
		ws.m_extraCash = m_extraCash;
	}
}

int WeaponSet::FullCost() const
{
	WeaponSet fullSet;
	int cost;
	GetFromScratch( cost, fullSet, true );
	return cost;
}

void WeaponSet::GenerateBuyCommands( char *command ) const
{
	*command = 0;
	char *tmp = command;
	int remainder = BUY_PRESET_COMMAND_LEN;
	int i;

	ClientWeaponIdType primaryClientID = GetClientWeaponID( true );
	ClientWeaponIdType secondaryClientID = GetClientWeaponID( false );
	WeaponIdType primaryID = ClientWeaponIDToGameWeaponID( primaryClientID );
	WeaponIdType secondaryID = ClientWeaponIDToGameWeaponID( secondaryClientID );

	int weaponID = m_primaryWeapon.GetWeaponID();
	if ( !weaponID ) weaponID = primaryID;
	const WeaponInfoStruct *primaryInfo = GetWeaponInfo( weaponID );
	if ( primaryInfo )
	{
		if ( weaponID != primaryID )
			tmp = BufPrintf( tmp, remainder, "%s\n", WeaponIDToAlias( weaponID ) );
		for ( i = 0; i < m_primaryWeapon.GetAmmoAmount(); ++i )
			tmp = BufPrintf( tmp, remainder, "buyammo1\n" );
	}

	weaponID = m_secondaryWeapon.GetWeaponID();
	if ( !weaponID ) weaponID = secondaryID;
	const WeaponInfoStruct *secondaryInfo = GetWeaponInfo( weaponID );
	if ( secondaryInfo )
	{
		if ( weaponID != secondaryID )
			tmp = BufPrintf( tmp, remainder, "%s\n", WeaponIDToAlias( weaponID ) );
		for ( i = 0; i < m_secondaryWeapon.GetAmmoAmount(); ++i )
			tmp = BufPrintf( tmp, remainder, "buyammo2\n" );
	}

	if ( m_armor )
	{
		if ( m_helmet )
			tmp = BufPrintf( tmp, remainder, "vesthelm\n" );
		else
			tmp = BufPrintf( tmp, remainder, "vest\n" );
	}
	if ( m_smokeGrenade )
		tmp = BufPrintf( tmp, remainder, "sgren\n" );
	if ( m_HEGrenade )
		tmp = BufPrintf( tmp, remainder, "hegren\n" );
	for ( i = 0; i < m_flashbangs; ++i )
		tmp = BufPrintf( tmp, remainder, "flash\n" );
	if ( m_defuser )
		tmp = BufPrintf( tmp, remainder, "defuser\n" );
	if ( m_nightvision )
		tmp = BufPrintf( tmp, remainder, "nvgs\n" );
}

const char *ImageFnameFromWeaponID( WeaponIdType weaponID, bool isPrimary )
{
	switch ( weaponID )
	{
	case WEAPON_NONE:
		if ( g_pCareerUI->IsPlayingMatch() )
		{
			if ( isPrimary )
				return "gfx/vgui/buy_presets/defaultrifle_career";
			else
				return "gfx/vgui/buy_presets/defaultpistol_career";
		}
		else
		{
			if ( isPrimary )
				return "gfx/vgui/buy_presets/defaultrifle";
			else
				return "gfx/vgui/buy_presets/defaultpistol";
		}
	case WEAPON_SCOUT:        return "gfx/vgui/buy_presets/scout";
	case WEAPON_XM1014:       return "gfx/vgui/buy_presets/xm1014";
	case WEAPON_MAC10:        return "gfx/vgui/buy_presets/mac10";
	case WEAPON_AUG:          return "gfx/vgui/buy_presets/aug";
	case WEAPON_UMP45:        return "gfx/vgui/buy_presets/ump45";
	case WEAPON_SG550:        return "gfx/vgui/buy_presets/sg550";
	case WEAPON_GALIL:        return "gfx/vgui/buy_presets/galil";
	case WEAPON_FAMAS:        return "gfx/vgui/buy_presets/famas";
	case WEAPON_AWP:          return "gfx/vgui/buy_presets/awp";
	case WEAPON_MP5N:         return "gfx/vgui/buy_presets/mp5";
	case WEAPON_M249:         return "gfx/vgui/buy_presets/m249";
	case WEAPON_M3:           return "gfx/vgui/buy_presets/m3";
	case WEAPON_M4A1:         return "gfx/vgui/buy_presets/m4a1";
	case WEAPON_TMP:          return "gfx/vgui/buy_presets/tmp";
	case WEAPON_G3SG1:        return "gfx/vgui/buy_presets/g3sg1";
	case WEAPON_SG552:        return "gfx/vgui/buy_presets/sg552";
	case WEAPON_AK47:         return "gfx/vgui/buy_presets/ak47";
	case WEAPON_P90:          return "gfx/vgui/buy_presets/p90";
	case WEAPON_SHIELDGUN:    return "gfx/vgui/buy_presets/shield";
	case WEAPON_USP:          return "gfx/vgui/buy_presets/usp45";
	case WEAPON_GLOCK18:      return "gfx/vgui/buy_presets/glock18";
	case WEAPON_DEAGLE:       return "gfx/vgui/buy_presets/deserteagle";
	case WEAPON_ELITE:        return "gfx/vgui/buy_presets/elites";
	case WEAPON_P228:         return "gfx/vgui/buy_presets/p228";
	case WEAPON_FIVESEVEN:    return "gfx/vgui/buy_presets/fiveseven";
	default:
		return "";
	}
}

BuyPreset::BuyPreset()
{
	SetName( L"" );
	m_isAutobuy = false;
}

BuyPreset::~BuyPreset()
{
}

void BuyPreset::SetName( const wchar_t *name )
{
	wcsncpy( m_name, name, MaxBuyPresetName );
	if ( !m_name[0] )
	{
		const wchar_t *defaultName = vgui2::localize()->Find( "#Cstrike_BuyPresetBlank" );
		if ( defaultName )
			wcsncpy( m_name, defaultName, MaxBuyPresetName );
	}
	m_name[MaxBuyPresetName - 1] = 0;
}

static inline void ParseWeaponString( const char *str, BuyPresetWeaponList &weapons, bool isPrimary )
{
	if ( !str )
		return;

	const char *remainder = SharedParse( str );
	const char *token;
	const int BufLen = 32;
	char tmpBuf[BufLen];
	char weaponBuf[BufLen];
	char clipModifier;
	int numClips;

	while ( remainder )
	{
		token = SharedGetToken();
		if ( !token || strlen( token ) >= BufLen )
			return;

		strncpy( tmpBuf, token, BufLen );
		tmpBuf[BufLen - 1] = 0;
		char *tmp = tmpBuf;
		while ( *tmp )
		{
			if ( *tmp == '/' )
				*tmp = ' ';
			++tmp;
		}
		if ( sscanf( tmpBuf, "%s %d%c", weaponBuf, &numClips, &clipModifier ) != 3 )
			return;

		WeaponIdType weaponID = AliasToWeaponID( weaponBuf );
		const WeaponInfoStruct *info = GetWeaponInfo( weaponID );
		if ( info )
		{
			numClips = std::min( (int)ceilf( (float)info->maxRounds / info->buyClipSize ), std::max( 0, numClips ) );
			if ( IsPrimaryWeapon( weaponID ) != isPrimary )
				return;
		}
		else
		{
			numClips = std::min( 4, std::max( 0, numClips ) );
		}

		BuyPresetWeapon weapon( weaponID );
		weapon.SetAmmoType( AMMO_CLIPS );
		weapon.SetAmmoAmount( numClips );
		weapon.SetFillAmmo( clipModifier == '+' );
		weapons.push_back( weapon );

		remainder = SharedParse( remainder );
	}
}

void BuyPreset::Parse( KeyValues *data )
{
	m_name[0] = 0;
	m_weaponList.clear();
	if ( !data )
		return;

	wcsncpy( m_name, data->GetWString( "PresetName" ), MaxBuyPresetName );
	m_name[MaxBuyPresetName - 1] = 0;
	if ( IsPresetDebuggingEnabled() )
		gEngfuncs.Con_DPrintf( "Parsing Buy Preset %ls\n", m_name );

	int version = data->GetInt( "Version", 0 );
	if ( version < 1 || version > 3 )
	{
		if ( IsPresetDebuggingEnabled() )
			gEngfuncs.Con_DPrintf( "Invalid preset version %d\n", version );
		return;
	}

	m_isAutobuy = false;
	int nextVal = 1;
	while ( true )
	{
		KeyValues *weaponSetKey = data->FindKey( NumAsString( nextVal ) );
		if ( !weaponSetKey )
			break;

		const char *primaryString = weaponSetKey->GetString( "Primary", NULL );
		const char *secondaryString = weaponSetKey->GetString( "Secondary", NULL );
		const char *equipmentString = weaponSetKey->GetString( "Equipment", NULL );

		std::vector<BuyPresetWeapon> weapons;
		ParseWeaponString( primaryString, weapons, true );
		if ( weapons.size() != 1 )
			break;

		WeaponSet ws;
		if ( weapons.size() )
			ws.m_primaryWeapon = weapons[0];

		weapons.clear();
		ParseWeaponString( secondaryString, weapons, false );
		if ( weapons.size() )
			ws.m_secondaryWeapon = weapons[0];
		ws.m_isSecondaryOptional = false;

		if ( equipmentString )
		{
			const char *remainder = SharedParse( equipmentString );
			const char *token;
			const int BufLen = 32;
			char tmpBuf[BufLen];
			char itemBuf[BufLen];
			int intVal;
			while ( remainder )
			{
				token = SharedGetToken();
				if ( !token || strlen( token ) >= BufLen )
					break;
				strncpy( tmpBuf, token, BufLen );
				tmpBuf[BufLen - 1] = 0;
				for ( char *tmp = tmpBuf; *tmp; ++tmp )
				{
					if ( *tmp == '/' )
						*tmp = ' ';
				}
				if ( sscanf( tmpBuf, "%s %d", itemBuf, &intVal ) != 2 )
					break;

				if ( !strcmp( itemBuf, "vest" ) )
				{
					ws.m_armor = intVal > 0 ? 100 : 0;
					ws.m_helmet = false;
					ws.m_isArmorOptional = false;
				}
				else if ( !strcmp( itemBuf, "vesthelm" ) )
				{
					ws.m_armor = intVal > 0 ? 100 : 0;
					ws.m_helmet = true;
					ws.m_isArmorOptional = false;
				}
				else if ( !strcmp( itemBuf, "defuser" ) )
				{
					ws.m_defuser = intVal > 0;
					ws.m_isDefuserOptional = false;
				}
				else if ( !strcmp( itemBuf, "nvgs" ) )
				{
					ws.m_nightvision = intVal > 0;
					ws.m_isNightvisionOptional = false;
				}
				else if ( !strcmp( itemBuf, "sgren" ) )
				{
					ws.m_smokeGrenade = intVal > 0;
					ws.m_isSmokeOptional = false;
				}
				else if ( !strcmp( itemBuf, "hegren" ) )
				{
					ws.m_HEGrenade = intVal > 0;
					ws.m_isHEGrenadeOptional = false;
				}
				else if ( !strcmp( itemBuf, "flash" ) )
				{
					ws.m_flashbangs = std::min( 2, std::max( 0, intVal ) );
					ws.m_isFlashbangOptional = false;
				}

				remainder = SharedParse( remainder );
			}
		}
		m_weaponList.push_back( ws );
		++nextVal;
	}
}

static const char *ConstructWeaponString( const BuyPresetWeapon &weapon )
{
	const int WeaponLen = 1024;
	static char weaponString[WeaponLen];
	weaponString[0] = 0;
	int remainder = WeaponLen;
	char *tmp = weaponString;
	tmp = BufPrintf( tmp, remainder, "%s/%d%c", WeaponIDToAlias( weapon.GetWeaponID() ),
		weapon.GetAmmoAmount(), weapon.GetFillAmmo() ? '+' : '=' );
	return weaponString;
}

void BuyPreset::Save( KeyValues *data )
{
	KeyValues *presetKey = data->CreateNewKey();
	presetKey->SetWString( "PresetName", m_name );
	presetKey->SetInt( "Version", 3 );

	for ( WeaponSetListIt it = m_weaponList.begin(); it != m_weaponList.end(); ++it )
	{
		WeaponSet ws = *it;
		KeyValues *weaponSetKey = presetKey->CreateNewKey();
		weaponSetKey->SetString( "Primary", ConstructWeaponString( ws.m_primaryWeapon ) );
		weaponSetKey->SetString( "Secondary", ConstructWeaponString( ws.m_secondaryWeapon ) );
		weaponSetKey->SetString( "Equipment", SharedVarArgs(
			"vest%s/%d flash/%d sgren/%d hegren/%d defuser/%d nvgs/%d",
			ws.m_helmet ? "helm" : "", ws.m_armor, ws.m_flashbangs, ws.m_smokeGrenade,
			ws.m_HEGrenade, ws.m_defuser, ws.m_nightvision ) );
	}
}

int BuyPreset::FullCost() const
{
	if ( m_weaponList.empty() )
		return 0;
	return m_weaponList[0].FullCost();
}

const WeaponSet *BuyPreset::GetSet( int index ) const
{
	if ( index < 0 || index >= m_weaponList.size() )
		return NULL;
	return &m_weaponList[index];
}

void BuyPreset::DeleteSet( int index )
{
	if ( index < 0 || index >= m_weaponList.size() )
		return;
	// The original checks index but erases element one for every valid index.
	m_weaponList.erase( m_weaponList.begin() + 1 );
}

void BuyPreset::SwapSet( int firstIndex, int secondIndex )
{
	if ( firstIndex < 0 || firstIndex >= m_weaponList.size() )
		return;
	if ( secondIndex < 0 || secondIndex >= m_weaponList.size() )
		return;

	WeaponSet tmpSet = m_weaponList[firstIndex];
	m_weaponList[firstIndex] = m_weaponList[secondIndex];
	m_weaponList[secondIndex] = tmpSet;
}

void BuyPreset::ReplaceSet( int index, const WeaponSet &weaponSet )
{
	if ( index < 0 || index > m_weaponList.size() )
		return;
	if ( index == m_weaponList.size() )
		m_weaponList.push_back( weaponSet );
	else
		m_weaponList[index] = weaponSet;
}
