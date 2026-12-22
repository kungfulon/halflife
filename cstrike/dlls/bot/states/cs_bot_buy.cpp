#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "debug.h"
#include "cs_bot.h"

static bool HasDefaultPistol( CCSBot *me )
{
	if ( me->m_iTeam == TERRORIST && me->m_rgpPlayerItems[PISTOL_SLOT]->m_iId == WEAPON_GLOCK18 )
		return true;

	if ( me->m_iTeam == CT && me->m_rgpPlayerItems[PISTOL_SLOT]->m_iId == WEAPON_USP )
		return true;

	return false;
}

void BuyState::OnEnter( CCSBot *me )
{
	m_retries = 0;
	m_prefRetries = 0;
	m_prefIndex = 0;
	m_doneBuying = false;
	m_isInitialDelay = true;

	me->EquipBestWeapon();

	CCSBotManager *ctrl = TheCSBots();

	m_buyDefuseKit = false;
	m_buyShield = false;

	if ( me->m_iTeam == CT )
	{
		if ( ctrl->GetScenario() == CCSBotManager::SCENARIO_DEFUSE_BOMB )
		{
			if ( !static_cast<CHalfLifeMultiplay *>( g_pGameRules )->IsCareer() )
			{
				const float buyDefuseKitChance = 50.0f;
				if ( RANDOM_FLOAT( 0, 100 ) < buyDefuseKitChance )
					m_buyDefuseKit = true;
			}
		}

		if ( !me->m_bHasPrimary && ctrl->AllowTacticalShield() )
		{
			if ( me->m_iAccount > 2500 )
			{
				if ( me->m_iAccount < 4000 )
					m_buyShield = RANDOM_FLOAT( 0, 100 ) < 33.3f;
				else
					m_buyShield = RANDOM_FLOAT( 0, 100 ) < 10.0f;
			}
		}
	}

	if ( ctrl->AllowGrenades() )
		m_buyGrenade = RANDOM_FLOAT( 0, 100 ) < 33.3f;
	else
		m_buyGrenade = false;

	m_buyPistol = false;
	if ( ctrl->AllowPistols() )
	{
		if ( me->m_rgpPlayerItems[PISTOL_SLOT] )
		{
			if ( HasDefaultPistol( me ) )
			{
				if ( !ctrl->AllowShotguns() && !ctrl->AllowSubMachineGuns() &&
					 !ctrl->AllowRifles() && !ctrl->AllowMachineGuns() &&
					 !ctrl->AllowTacticalShield() && !ctrl->AllowSnipers() )
					m_buyPistol = RANDOM_FLOAT( 0, 100 ) < 75.0f;
				else if ( me->m_iAccount < 1000 )
					m_buyPistol = RANDOM_FLOAT( 0, 100 ) < 75.0f;
				else
					m_buyPistol = RANDOM_FLOAT( 0, 100 ) < 33.3f;
			}
		}
		else
		{
			m_buyPistol = true;
		}
	}
}

enum WeaponType
{
	PISTOL,
	SHOTGUN,
	SUB_MACHINE_GUN,
	RIFLE,
	MACHINE_GUN,
	SNIPER_RIFLE,
	GRENADE,
	NUM_WEAPON_TYPES
};

struct BuyInfo
{
	WeaponType type;
	bool preferred;
	char *buyAlias;
};

static const BuyInfo primaryWeaponBuyInfoCT[] =
{
	{ SHOTGUN, false, "m3" },
	{ SHOTGUN, false, "xm1014" },
	{ SUB_MACHINE_GUN, false, "tmp" },
	{ SUB_MACHINE_GUN, false, "mp5" },
	{ SUB_MACHINE_GUN, false, "ump45" },
	{ SUB_MACHINE_GUN, false, "p90" },
	{ RIFLE, true, "famas" },
	{ SNIPER_RIFLE, false, "scout" },
	{ RIFLE, true, "m4a1" },
	{ RIFLE, false, "aug" },
	{ SNIPER_RIFLE, true, "sg550" },
	{ SNIPER_RIFLE, true, "awp" },
	{ MACHINE_GUN, false, "m249" },
};

static const BuyInfo secondaryWeaponBuyInfoCT[] =
{
	{ PISTOL, true, "p228" },
	{ PISTOL, true, "deagle" },
	{ PISTOL, true, "fn57" },
};

static const BuyInfo primaryWeaponBuyInfoT[] =
{
	{ SHOTGUN, false, "m3" },
	{ SHOTGUN, false, "xm1014" },
	{ SUB_MACHINE_GUN, false, "mac10" },
	{ SUB_MACHINE_GUN, false, "mp5" },
	{ SUB_MACHINE_GUN, false, "ump45" },
	{ SUB_MACHINE_GUN, false, "p90" },
	{ RIFLE, true, "galil" },
	{ RIFLE, true, "ak47" },
	{ SNIPER_RIFLE, false, "scout" },
	{ RIFLE, true, "sg552" },
	{ SNIPER_RIFLE, true, "awp" },
	{ SNIPER_RIFLE, true, "g3sg1" },
	{ MACHINE_GUN, false, "m249" },
};

static const BuyInfo secondaryWeaponBuyInfoT[] =
{
	{ PISTOL, true, "p228" },
	{ PISTOL, true, "deagle" },
	{ PISTOL, true, "elites" },
};

inline WeaponType GetWeaponType( const char *alias )
{
	int i;
	for ( i = 0; i < ARRAYSIZE( primaryWeaponBuyInfoCT ); ++i )
	{
		if ( !stricmp( alias, primaryWeaponBuyInfoCT[i].buyAlias ) )
			return primaryWeaponBuyInfoCT[i].type;
		if ( !stricmp( alias, primaryWeaponBuyInfoT[i].buyAlias ) )
			return primaryWeaponBuyInfoT[i].type;
	}

	for ( i = 0; i < ARRAYSIZE( secondaryWeaponBuyInfoCT ); ++i )
	{
		if ( !stricmp( alias, secondaryWeaponBuyInfoCT[i].buyAlias ) )
			return secondaryWeaponBuyInfoCT[i].type;
		if ( !stricmp( alias, secondaryWeaponBuyInfoT[i].buyAlias ) )
			return secondaryWeaponBuyInfoT[i].type;
	}

	return NUM_WEAPON_TYPES;
}

void BuyState::OnUpdate( CCSBot *me )
{
	if ( TheNavAreaList.empty() )
		return;

	if ( m_isInitialDelay )
	{
		const float waitToBuyTime = 2.0f;
		if ( gpGlobals->time - me->GetStateTimestamp() < waitToBuyTime )
			return;

		m_isInitialDelay = false;
	}

	if ( m_doneBuying )
	{
		if ( g_pGameRules->IsMultiplayer() && g_pGameRules->IsFreezePeriod() )
			return;
		me->Idle();
	}

	bool inBuyZone = (me->m_signals.GetState() & SIGNAL_BUY) != 0;
	if ( !inBuyZone )
	{
		m_doneBuying = true;
		UTIL_DPrintf( "%s bot spawned outside of a buy zone (%d, %d, %d)\n", me->m_iTeam == CT ? "CT" : "Terrorist",
			(int)me->pev->origin.x, (int)me->pev->origin.y, (int)me->pev->origin.z );
		return;
	}

	CCSBotManager *ctrl = TheCSBots();

	if ( gpGlobals->time - me->GetStateTimestamp() > 0.2f )
	{
		me->m_stateTimestamp = gpGlobals->time;

		bool isPreferredAllDisallowed = false;
		if ( m_prefIndex < me->GetProfile()->GetWeaponPreferenceCount() )
		{
			const int maxPrefRetries = 2;
			if ( m_prefRetries >= maxPrefRetries )
			{
				m_prefRetries = 0;
				++m_prefIndex;
				return;
			}

			int weaponPreference = me->GetProfile()->GetWeaponPreference( m_prefIndex );

			CBasePlayerWeapon *weapon = me->GetActiveWeapon();
			if ( weapon )
			{
				if ( weapon->m_iId == weaponPreference )
				{
					m_prefIndex = 9999;
					return;
				}
			}
			if ( me->HasShield() && weaponPreference == WEAPON_SHIELDGUN )
			{
				m_prefIndex = 9999;
				return;
			}

			const char *buyAlias = NULL;
			if ( weaponPreference == WEAPON_SHIELDGUN )
			{
				if ( ctrl->AllowTacticalShield() )
					buyAlias = "shield";
			}
			else
			{
				buyAlias = WeaponIDToAlias( weaponPreference );

				WeaponType type = GetWeaponType( buyAlias );
				switch ( type )
				{
				case PISTOL:
					if ( !ctrl->AllowPistols() )
						buyAlias = NULL;
					break;
				case SHOTGUN:
					if ( !ctrl->AllowShotguns() )
						buyAlias = NULL;
					break;
				case SUB_MACHINE_GUN:
					if ( !ctrl->AllowSubMachineGuns() )
						buyAlias = NULL;
					break;
				case RIFLE:
					if ( !ctrl->AllowRifles() )
						buyAlias = NULL;
					break;
				case MACHINE_GUN:
					if ( !ctrl->AllowMachineGuns() )
						buyAlias = NULL;
					break;
				case SNIPER_RIFLE:
					if ( !ctrl->AllowSnipers() )
						buyAlias = NULL;
					break;
				}
			}

			if ( buyAlias )
			{
				me->ClientCommand( buyAlias );
				me->PrintIfWatched( "Tried to buy preferred weapon %s.\n", buyAlias );
			}
			else
			{
				isPreferredAllDisallowed = true;
			}
			++m_prefRetries;

			if ( !isPreferredAllDisallowed )
				return;
		}

		if ( !me->m_bHasPrimary )
		{
			if ( m_buyShield )
			{
				me->ClientCommand( "shield" );
				me->PrintIfWatched( "Tried to buy a shield.\n" );
			}
			else
			{
				const BuyInfo *masterPrimary = me->m_iTeam == TERRORIST ? primaryWeaponBuyInfoT : primaryWeaponBuyInfoCT;
				const BuyInfo *stockPrimary[ARRAYSIZE( primaryWeaponBuyInfoCT )];
				int stockPrimaryCount = 0;

				const float sniperRifleChance = 50.0f;
				bool wantSniper = RANDOM_FLOAT( 0, 100 ) < sniperRifleChance;

				for ( int i = 0; i < (int)ARRAYSIZE( primaryWeaponBuyInfoCT ); ++i )
				{
					if ( (masterPrimary[i].type == SHOTGUN && ctrl->AllowShotguns()) ||
						 (masterPrimary[i].type == SUB_MACHINE_GUN && ctrl->AllowSubMachineGuns()) ||
						 (masterPrimary[i].type == RIFLE && ctrl->AllowRifles()) ||
						 (masterPrimary[i].type == SNIPER_RIFLE && ctrl->AllowSnipers() && wantSniper) ||
						 (masterPrimary[i].type == MACHINE_GUN && ctrl->AllowMachineGuns()) )
					{
						stockPrimary[stockPrimaryCount++] = &masterPrimary[i];
					}
				}

				if ( stockPrimaryCount )
				{
					int which;
					if ( m_retries == 0 && ctrl->GetDifficultyLevel() >= BOT_HARD )
					{
						int prefCount = 0;
						for ( which = 0; which < stockPrimaryCount; ++which )
						{
							if ( stockPrimary[which]->preferred )
								++prefCount;
						}

						if ( prefCount )
						{
							int whichPref = RANDOM_LONG( 0, prefCount - 1 );
							for ( which = 0; which < stockPrimaryCount; ++which )
							{
								if ( stockPrimary[which]->preferred && whichPref-- == 0 )
									break;
							}
						}
						else
							which = RANDOM_LONG( 0, stockPrimaryCount - 1 );
					}
					else
						which = RANDOM_LONG( 0, stockPrimaryCount - 1 );

					me->ClientCommand( stockPrimary[which]->buyAlias );
					me->PrintIfWatched( "Tried to buy %s.\n", stockPrimary[which]->buyAlias );
				}
			}
		}

		if ( me->m_bHasPrimary || m_retries++ > 5 )
		{
			if ( me->m_bHasPrimary )
				me->ClientCommand( "primammo" );

			me->ClientCommand( "vesthelm" );
			me->ClientCommand( "vest" );

			if ( ctrl->AllowPistols() && !me->GetProfile()->HasPistolPreference() )
			{
				if ( m_buyPistol )
				{
					int which = RANDOM_LONG( 0, ARRAYSIZE( secondaryWeaponBuyInfoCT ) - 1 );
					if ( me->m_iTeam == TERRORIST )
						me->ClientCommand( secondaryWeaponBuyInfoT[which].buyAlias );
					else
						me->ClientCommand( secondaryWeaponBuyInfoCT[which].buyAlias );
					m_buyPistol = false;
				}

				me->ClientCommand( "secammo" );
			}

			if ( m_buyGrenade && !me->HasGrenade() )
			{
				if ( UTIL_IsTeamAllBots( me->m_iTeam ) )
				{
					float rnd = RANDOM_FLOAT( 0, 100 );
					if ( rnd < 10 )
						me->ClientCommand( "sgren" );
					else if ( rnd < 35 )
						me->ClientCommand( "flash" );
					else
						me->ClientCommand( "hegren" );
				}
				else if ( RANDOM_FLOAT( 0, 100 ) < 10 )
					me->ClientCommand( "sgren" );
				else
					me->ClientCommand( "hegren" );
			}

			if ( m_buyDefuseKit )
				me->ClientCommand( "defuser" );

			m_doneBuying = true;
		}
	}
}

void BuyState::OnExit( CCSBot *me )
{
	me->ResetStuckMonitor();
	me->EquipBestWeapon();
}
