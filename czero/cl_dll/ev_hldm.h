#ifndef EV_HLDM_H
#define EV_HLDM_H

typedef enum
{
	BULLET_NONE = 0,
	BULLET_PLAYER_9MM = 1,
	BULLET_PLAYER_MP5 = 2,
	BULLET_PLAYER_357 = 3,
	BULLET_PLAYER_BUCKSHOT = 4,
	BULLET_PLAYER_CROWBAR = 5,
	BULLET_MONSTER_9MM = 6,
	BULLET_MONSTER_MP5 = 7,
	BULLET_MONSTER_12MM = 8,
	BULLET_PLAYER_45ACP = 9,
	BULLET_PLAYER_338MAG = 10,
	BULLET_PLAYER_762MM = 11,
	BULLET_PLAYER_556MM = 12,
	BULLET_PLAYER_50AE = 13,
	BULLET_PLAYER_57MM = 14,
	BULLET_PLAYER_357SIG = 15,
	BULLET_PLAYER_BLOWTORCH = 16,
} Bullet;

enum shieldgun_e
{
	SHIELDGUN_IDLE = 0,
	SHIELDGUN_SHOOT1 = 1,
	SHIELDGUN_SHOOT2 = 2,
	SHIELDGUN_SHOOT_EMPTY = 3,
	SHIELDGUN_RELOAD = 4,
	SHIELDGUN_DRAW = 5,
	SHIELDGUN_DRAWN_IDLE = 6,
	SHIELDGUN_UP = 7,
	SHIELDGUN_DOWN = 8,
};

enum glock_e
{
	GLOCK_IDLE1 = 0,
	GLOCK_IDLE2 = 1,
	GLOCK_IDLE3 = 2,
	GLOCK_SHOOT = 3,
	GLOCK_SHOOT_EMPTY = 4,
	GLOCK_RELOAD = 5,
	GLOCK_RELOAD_NOT_EMPTY = 6,
	GLOCK_DRAW = 7,
	GLOCK_HOLSTER = 8,
	GLOCK_ADD_SILENCER = 9,
};

enum shotgun_e
{
	SHOTGUN_IDLE = 0,
	SHOTGUN_FIRE = 1,
	SHOTGUN_FIRE2 = 2,
	SHOTGUN_RELOAD = 3,
	SHOTGUN_PUMP = 4,
	SHOTGUN_START_RELOAD = 5,
	SHOTGUN_DRAW = 6,
	SHOTGUN_HOLSTER = 7,
	SHOTGUN_IDLE4 = 8,
	SHOTGUN_IDLE_DEEP = 9,
};

enum mp5_e
{
	MP5_LONGIDLE = 0,
	MP5_IDLE1 = 1,
	MP5_LAUNCH = 2,
	MP5_RELOAD = 3,
	MP5_DEPLOY = 4,
	MP5_FIRE1 = 5,
	MP5_FIRE2 = 6,
	MP5_FIRE3 = 7,
};

enum python_e
{
	PYTHON_IDLE1 = 0,
	PYTHON_FIDGET = 1,
	PYTHON_FIRE1 = 2,
	PYTHON_RELOAD = 3,
	PYTHON_HOLSTER = 4,
	PYTHON_DRAW = 5,
	PYTHON_IDLE2 = 6,
	PYTHON_IDLE3 = 7,
};

enum gauss_e
{
	GAUSS_IDLE = 0,
	GAUSS_IDLE2 = 1,
	GAUSS_FIDGET = 2,
	GAUSS_SPINUP = 3,
	GAUSS_SPIN = 4,
	GAUSS_FIRE = 5,
	GAUSS_FIRE2 = 6,
	GAUSS_HOLSTER = 7,
	GAUSS_DRAW = 8,
};

typedef struct
{
	char m_chMaterialType;
	char m_szTextName[32];
	int m_iGibMultiplier;
	int m_iDebriSpriteNum;
	float m_flSize;
	float m_flScaleSpeed;
	float m_flBrightness;
	float m_flFadeSpeed;
	float m_flLife;
	float m_flGravity;
	float m_flAfterDampGravity;
	float m_flDampingVelocity;
	int m_iFrame;
	Vector m_vVelocity;
	float m_flVelMod;
	int m_iRendermode;
	Vector m_vColor;
	float m_flDampingTime;
	int m_iCollisionFlags;
	int m_iAfterDampFlags;
	int m_iSpawnDebris;
	int m_iSpawnSmoke;
	int m_iSpawnSparks;
	int m_iSpawnImpacts;
	Vector m_vSmokeColor;
	char m_szBulletImpactName[32];
	float m_flMinScale;
	float m_flMaxScale;
	int m_iDecalNum;
	int m_bRandomFlip;
	int m_iIndex;
	char m_szOriginalName[32];
} materials_t;

enum usp_e
{
	USP_IDLE = 0,
	USP_SHOOT1 = 1,
	USP_SHOOT2 = 2,
	USP_SHOOT3 = 3,
	USP_SHOOT_EMPTY = 4,
	USP_RELOAD = 5,
	USP_DRAW = 6,
	USP_ATTACH_SILENCER = 7,
	USP_UNSIL_IDLE = 8,
	USP_UNSIL_SHOOT1 = 9,
	USP_UNSIL_SHOOT2 = 10,
	USP_UNSIL_SHOOT3 = 11,
	USP_UNSIL_SHOOT_EMPTY = 12,
	USP_UNSIL_RELOAD = 13,
	USP_UNSIL_DRAW = 14,
	USP_DETACH_SILENCER = 15,
};

enum mp5n_e
{
	MP5N_IDLE1 = 0,
	MP5N_RELOAD = 1,
	MP5N_DRAW = 2,
	MP5N_SHOOT1 = 3,
	MP5N_SHOOT2 = 4,
	MP5N_SHOOT3 = 5,
};

enum ak47_e
{
	AK47_IDLE1 = 0,
	AK47_RELOAD = 1,
	AK47_DRAW = 2,
	AK47_SHOOT1 = 3,
	AK47_SHOOT2 = 4,
	AK47_SHOOT3 = 5,
};

enum camera_e
{
	CAMERA_IDLE = 0,
	CAMERA_SHOOT = 1,
	CAMERA_SHOOT2 = 2,
	CAMERA_RELOAD = 3,
	CAMERA_DRAW = 4,
	CAMERA_CAMERA = 5,
};

enum blowtorch_e
{
	BLOWTORCH_IDLE = 0,
	BLOWTORCH_USE = 1,
	BLOWTORCH_RELOAD = 2,
	BLOWTORCH_DRAW = 3,
	BLOWTORCH_HOLSTER = 4,
};

enum laws_e
{
	LAWS_IDLE = 0,
	LAWS_DRAW = 1,
	LAWS_SHOOT = 2,
	LAWS_HOLSTER = 3,
};

enum briefcase_e
{
	BRIEFCASE_IDLE = 0,
	BRIEFCASE_DRAW = 1,
	BRIEFCASE_HOLSTER = 2,
	BRIEFCASE_USE = 3,
};

enum medkit_e
{
	MEDKIT_IDLE = 0,
	MEDKIT_PINPULL = 1,
	MEDKIT_THROW = 2,
	MEDKIT_DRAW = 3,
};

enum aug_e
{
	AUG_IDLE1 = 0,
	AUG_RELOAD = 1,
	AUG_DRAW = 2,
	AUG_SHOOT1 = 3,
	AUG_SHOOT2 = 4,
	AUG_SHOOT3 = 5,
};

enum deagle_e
{
	DEAGLE_IDLE1 = 0,
	DEAGLE_SHOOT1 = 1,
	DEAGLE_SHOOT2 = 2,
	DEAGLE_SHOOT_EMPTY = 3,
	DEAGLE_RELOAD = 4,
	DEAGLE_DRAW = 5,
};

enum g3sg1_e
{
	G3SG1_IDLE = 0,
	G3SG1_SHOOT = 1,
	G3SG1_SHOOT2 = 2,
	G3SG1_RELOAD = 3,
	G3SG1_DRAW = 4,
};

enum glock18_e
{
	GLOCK18_IDLE1 = 0,
	GLOCK18_IDLE2 = 1,
	GLOCK18_IDLE3 = 2,
	GLOCK18_SHOOT = 3,
	GLOCK18_SHOOT2 = 4,
	GLOCK18_SHOOT3 = 5,
	GLOCK18_SHOOT_EMPTY = 6,
	GLOCK18_RELOAD = 7,
	GLOCK18_DRAW = 8,
	GLOCK18_HOLSTER = 9,
	GLOCK18_ADD_SILENCER = 10,
	GLOCK18_DRAW2 = 11,
	GLOCK18_RELOAD2 = 12,
};

enum m249_e
{
	M249_IDLE1 = 0,
	M249_SHOOT1 = 1,
	M249_SHOOT2 = 2,
	M249_RELOAD = 3,
	M249_DRAW = 4,
};

enum m60_e
{
	M60_IDLE1 = 0,
	M60_SHOOT1 = 1,
	M60_SHOOT2 = 2,
	M60_RELOAD = 3,
	M60_DRAW = 4,
};

enum m3_e
{
	M3_IDLE = 0,
	M3_FIRE1 = 1,
	M3_FIRE2 = 2,
	M3_RELOAD = 3,
	M3_PUMP = 4,
	M3_START_RELOAD = 5,
	M3_DRAW = 6,
	M3_HOLSTER = 7,
};

enum m4a1_e
{
	M4A1_IDLE = 0,
	M4A1_SHOOT1 = 1,
	M4A1_SHOOT2 = 2,
	M4A1_SHOOT3 = 3,
	M4A1_RELOAD = 4,
	M4A1_DRAW = 5,
	M4A1_ATTACH_SILENCER = 6,
	M4A1_UNSIL_IDLE = 7,
	M4A1_UNSIL_SHOOT1 = 8,
	M4A1_UNSIL_SHOOT2 = 9,
	M4A1_UNSIL_SHOOT3 = 10,
	M4A1_UNSIL_RELOAD = 11,
	M4A1_UNSIL_DRAW = 12,
	M4A1_DETACH_SILENCER = 13,
};

enum mac10_e
{
	MAC10_IDLE1 = 0,
	MAC10_RELOAD = 1,
	MAC10_DRAW = 2,
	MAC10_SHOOT1 = 3,
	MAC10_SHOOT2 = 4,
	MAC10_SHOOT3 = 5,
};

enum p228_e
{
	P228_IDLE = 0,
	P228_SHOOT1 = 1,
	P228_SHOOT2 = 2,
	P228_SHOOT3 = 3,
	P228_SHOOT_EMPTY = 4,
	P228_RELOAD = 5,
	P228_DRAW = 6,
};

enum p90_e
{
	P90_IDLE1 = 0,
	P90_RELOAD = 1,
	P90_DRAW = 2,
	P90_SHOOT1 = 3,
	P90_SHOOT2 = 4,
	P90_SHOOT3 = 5,
};

enum xm1014_e
{
	XM1014_IDLE = 0,
	XM1014_FIRE1 = 1,
	XM1014_FIRE2 = 2,
	XM1014_RELOAD = 3,
	XM1014_PUMP = 4,
	XM1014_START_RELOAD = 5,
	XM1014_DRAW = 6,
};

enum scout_e
{
	SCOUT_IDLE = 0,
	SCOUT_SHOOT = 1,
	SCOUT_SHOOT2 = 2,
	SCOUT_RELOAD = 3,
	SCOUT_DRAW = 4,
};

enum awp_e
{
	AWP_IDLE = 0,
	AWP_SHOOT = 1,
	AWP_SHOOT2 = 2,
	AWP_SHOOT3 = 3,
	AWP_RELOAD = 4,
	AWP_DRAW = 5,
};

enum sg552_e
{
	SG552_IDLE1 = 0,
	SG552_RELOAD = 1,
	SG552_DRAW = 2,
	SG552_SHOOT1 = 3,
	SG552_SHOOT2 = 4,
	SG552_SHOOT3 = 5,
};

enum tmp_e
{
	TMP_IDLE1 = 0,
	TMP_RELOAD = 1,
	TMP_DRAW = 2,
	TMP_SHOOT1 = 3,
	TMP_SHOOT2 = 4,
	TMP_SHOOT3 = 5,
};

enum elite_e
{
	ELITE_IDLE = 0,
	ELITE_IDLE_LEFTEMPTY = 1,
	ELITE_SHOOTLEFT1 = 2,
	ELITE_SHOOTLEFT2 = 3,
	ELITE_SHOOTLEFT3 = 4,
	ELITE_SHOOTLEFT4 = 5,
	ELITE_SHOOTLEFT5 = 6,
	ELITE_SHOOTLEFTLAST = 7,
	ELITE_SHOOTRIGHT1 = 8,
	ELITE_SHOOTRIGHT2 = 9,
	ELITE_SHOOTRIGHT3 = 10,
	ELITE_SHOOTRIGHT4 = 11,
	ELITE_SHOOTRIGHT5 = 12,
	ELITE_SHOOTRIGHTLAST = 13,
	ELITE_RELOAD = 14,
	ELITE_DRAW = 15,
};

enum fiveseven_e
{
	FIVESEVEN_IDLE = 0,
	FIVESEVEN_SHOOT1 = 1,
	FIVESEVEN_SHOOT2 = 2,
	FIVESEVEN_SHOOT_EMPTY = 3,
	FIVESEVEN_RELOAD = 4,
	FIVESEVEN_DRAW = 5,
};

enum ump45_e
{
	UMP45_IDLE1 = 0,
	UMP45_RELOAD = 1,
	UMP45_DRAW = 2,
	UMP45_SHOOT1 = 3,
	UMP45_SHOOT2 = 4,
	UMP45_SHOOT3 = 5,
};

enum sg550_e
{
	SG550_IDLE = 0,
	SG550_SHOOT = 1,
	SG550_SHOOT2 = 2,
	SG550_RELOAD = 3,
	SG550_DRAW = 4,
};

#define GAUSS_PRIMARY_FIRE_VOLUME 450

extern "C"
{
	void EV_FireGlock1( struct event_args_s *args );
	void EV_FireGlock2( struct event_args_s *args );
	void EV_FireShotGunDouble( struct event_args_s *args );
	void EV_FireShotGunSingle( struct event_args_s *args );
	void EV_FireMP5( struct event_args_s *args );
	void EV_FirePython( struct event_args_s *args );
	void EV_SpinGauss( struct event_args_s *args );
	void EV_FireGauss( struct event_args_s *args );
	void EV_VehiclePitchAdjust( struct event_args_s *args );
	void EV_TrainPitchAdjust( struct event_args_s *args );
	void EV_FireUSP( struct event_args_s *args );
	void EV_FireMP5N( struct event_args_s *args );
	void EV_FireAK47( struct event_args_s *args );
	void EV_FireAug( struct event_args_s *args );
	void EV_FireDeagle( struct event_args_s *args );
	void EV_FireG3SG1( struct event_args_s *args );
	void EV_FireGlock18( struct event_args_s *args );
	void EV_FireM249( struct event_args_s *args );
	void EV_FireM60( struct event_args_s *args );
	void EV_FireM3( struct event_args_s *args );
	void EV_FireM4A1( struct event_args_s *args );
	void EV_FireMac10( struct event_args_s *args );
	void EV_FireP228( struct event_args_s *args );
	void EV_FireP90( struct event_args_s *args );
	void EV_FireXM1014( struct event_args_s *args );
	void EV_FireScout( struct event_args_s *args );
	void EV_FireAWP( struct event_args_s *args );
	void EV_FireSG552( struct event_args_s *args );
	void EV_FireTMP( struct event_args_s *args );
	void EV_FireEliteLeft( struct event_args_s *args );
	void EV_FireEliteRight( struct event_args_s *args );
	void EV_Knife( struct event_args_s *args );
	void EV_FireFiveSeven( struct event_args_s *args );
	void EV_FireUMP45( struct event_args_s *args );
	void EV_FireSG550( struct event_args_s *args );
	void EV_CreateSmoke( struct event_args_s *args );
	void EV_RemoveAllDecals( struct event_args_s *args );
	void EV_FireGalil( struct event_args_s *args );
	void EV_FireCamera( struct event_args_s *args );
	void EV_FireFiberOpticCamera( struct event_args_s *args );
	void EV_HolsterBlowtorch( struct event_args_s *args );
	void EV_IdleBlowtorch( struct event_args_s *args );
	void EV_FireBlowtorch( struct event_args_s *args );
	void EV_FireFamas( struct event_args_s *args );
	void EV_FireRadioControlledBomb( struct event_args_s *args );
	void EV_FireLaws( struct event_args_s *args );
	void EV_FireBriefcase( struct event_args_s *args );
	void EV_FireMedkit( struct event_args_s *args );
	void EV_FireSyringe( struct event_args_s *args );
	void EV_FireZipline( struct event_args_s *args );
	void EV_FireRadio( struct event_args_s *args );
	void EV_FireShieldGun( struct event_args_s *args );
	void EV_CreateGlass( struct event_args_s *args );
	void EV_GrenadeExplosion( struct event_args_s *args );
}

void EV_HLDM_CreateSmoke( float *origin, float *dir, int speed, float scale, int r, int g, int b, int iSmokeType, float *base_velocity, bool bWind, int framerate );
void EV_HLDM_FireBullets( int idx, float *forward, float *right, float *up, int cShots, float *vecSrc, float *vecDirShooting,
	float *vecSpread, float flDistance, int iBulletType, int iTracerFreq, int *tracerCount, int iPenetration = 1 );

#endif // EV_HLDM_H
