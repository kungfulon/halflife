#include "hud.h"
#include "cl_util.h"
#include "event_api.h"

#include "ev_hldm.h"

void Game_HookEvents( void )
{
	gEngfuncs.pfnHookEvent( "events/glock1.sc", EV_FireGlock1 );
	gEngfuncs.pfnHookEvent( "events/glock2.sc", EV_FireGlock2 );
	gEngfuncs.pfnHookEvent( "events/shotgun1.sc", EV_FireShotGunSingle );
	gEngfuncs.pfnHookEvent( "events/shotgun2.sc", EV_FireShotGunDouble );
	gEngfuncs.pfnHookEvent( "events/mp5.sc", EV_FireMP5 );
	gEngfuncs.pfnHookEvent( "events/python.sc", EV_FirePython );
	gEngfuncs.pfnHookEvent( "events/gauss.sc", EV_FireGauss );
	gEngfuncs.pfnHookEvent( "events/gaussspin.sc", EV_SpinGauss );
	gEngfuncs.pfnHookEvent( "events/train.sc", EV_TrainPitchAdjust );
	gEngfuncs.pfnHookEvent( "events/vehicle.sc", EV_VehiclePitchAdjust );
	gEngfuncs.pfnHookEvent( "events/usp.sc", EV_FireUSP );
	gEngfuncs.pfnHookEvent( "events/mp5n.sc", EV_FireMP5N );
	gEngfuncs.pfnHookEvent( "events/ak47.sc", EV_FireAK47 );
	gEngfuncs.pfnHookEvent( "events/aug.sc", EV_FireAug );
	gEngfuncs.pfnHookEvent( "events/deagle.sc", EV_FireDeagle );
	gEngfuncs.pfnHookEvent( "events/g3sg1.sc", EV_FireG3SG1 );
	gEngfuncs.pfnHookEvent( "events/sg550.sc", EV_FireSG550 );
	gEngfuncs.pfnHookEvent( "events/glock18.sc", EV_FireGlock18 );
	gEngfuncs.pfnHookEvent( "events/m249.sc", EV_FireM249 );
	gEngfuncs.pfnHookEvent( "events/m3.sc", EV_FireM3 );
	gEngfuncs.pfnHookEvent( "events/m4a1.sc", EV_FireM4A1 );
	gEngfuncs.pfnHookEvent( "events/mac10.sc", EV_FireMac10 );
	gEngfuncs.pfnHookEvent( "events/p90.sc", EV_FireP90 );
	gEngfuncs.pfnHookEvent( "events/p228.sc", EV_FireP228 );
	gEngfuncs.pfnHookEvent( "events/awp.sc", EV_FireAWP );
	gEngfuncs.pfnHookEvent( "events/scout.sc", EV_FireScout );
	gEngfuncs.pfnHookEvent( "events/sg552.sc", EV_FireSG552 );
	gEngfuncs.pfnHookEvent( "events/tmp.sc", EV_FireTMP );
	gEngfuncs.pfnHookEvent( "events/fiveseven.sc", EV_FireFiveSeven );
	gEngfuncs.pfnHookEvent( "events/ump45.sc", EV_FireUMP45 );
	gEngfuncs.pfnHookEvent( "events/xm1014.sc", EV_FireXM1014 );
	gEngfuncs.pfnHookEvent( "events/elite_left.sc", EV_FireEliteLeft );
	gEngfuncs.pfnHookEvent( "events/elite_right.sc", EV_FireEliteRight );
	gEngfuncs.pfnHookEvent( "events/knife.sc", EV_Knife );
	gEngfuncs.pfnHookEvent( "events/galil.sc", EV_FireGalil );
	gEngfuncs.pfnHookEvent( "events/famas.sc", EV_FireFamas );
	gEngfuncs.pfnHookEvent( "events/decal_reset.sc", EV_RemoveAllDecals );

	// The client constructs this one name on the stack. Both events share the callback.
	int i = 0;
	char extern_i[22];
	extern_i[i++] = 'e';
	extern_i[i++] = 'v';
	extern_i[i++] = 'e';
	extern_i[i++] = 'n';
	extern_i[i++] = 't';
	extern_i[i++] = 's';
	extern_i[i++] = '/';
	extern_i[i++] = 'c';
	extern_i[i++] = 'r';
	extern_i[i++] = 'e';
	extern_i[i++] = 'a';
	extern_i[i++] = 't';
	extern_i[i++] = 'e';
	extern_i[i++] = 's';
	extern_i[i++] = 'm';
	extern_i[i++] = 'o';
	extern_i[i++] = 'k';
	extern_i[i++] = 'e';
	extern_i[i++] = '.';
	extern_i[i++] = 's';
	extern_i[i++] = 'c';
	extern_i[i] = '\0';
	gEngfuncs.pfnHookEvent( extern_i, EV_CreateSmoke );
	gEngfuncs.pfnHookEvent( "events/createexplo.sc", EV_CreateSmoke );
}
