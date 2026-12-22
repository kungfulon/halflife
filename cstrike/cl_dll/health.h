#ifndef CSTRIKE_HEALTH_H
#define CSTRIKE_HEALTH_H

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

#define DMG_IMAGE_LIFE		2	// seconds that image is up

#define DMG_IMAGE_POISON	0
#define DMG_IMAGE_ACID		1
#define DMG_IMAGE_COLD		2
#define DMG_IMAGE_DROWN		3
#define DMG_IMAGE_BURN		4
#define DMG_IMAGE_NERVE		5
#define DMG_IMAGE_RAD		6
#define DMG_IMAGE_SHOCK		7
//tf defines
#define DMG_IMAGE_CALTROP	8
#define DMG_IMAGE_TRANQ		9
#define DMG_IMAGE_CONCUSS	10
#define DMG_IMAGE_HALLUC	11
#define NUM_DMG_TYPES		12
// instant damage

#define DMG_GENERIC			0			// generic damage was done
#define DMG_CRUSH			(1 << 0)	// crushed by falling or moving object
#define DMG_BULLET			(1 << 1)	// shot
#define DMG_SLASH			(1 << 2)	// cut, clawed, stabbed
#define DMG_BURN			(1 << 3)	// heat burned
#define DMG_FREEZE			(1 << 4)	// frozen
#define DMG_FALL			(1 << 5)	// fell too far
#define DMG_BLAST			(1 << 6)	// explosive blast damage
#define DMG_CLUB			(1 << 7)	// crowbar, punch, headbutt
#define DMG_SHOCK			(1 << 8)	// electric shock
#define DMG_SONIC			(1 << 9)	// sound pulse shockwave
#define DMG_ENERGYBEAM		(1 << 10)	// laser or other high energy beam
#define DMG_NEVERGIB		(1 << 12)	// with this bit OR'd in, no damage type will be able to gib victims upon death
#define DMG_ALWAYSGIB		(1 << 13)	// with this bit OR'd in, any damage type can be made to gib victims upon death.


// time-based damage
//mask off TF-specific stuff too
#define DMG_TIMEBASED		(~(0xff003fff))	// mask for time-based damage


#define DMG_DROWN			(1 << 14)	// Drowning
#define DMG_FIRSTTIMEBASED  DMG_DROWN

#define DMG_PARALYZE		(1 << 15)	// slows affected creature down
#define DMG_NERVEGAS		(1 << 16)	// nerve toxins, very bad
#define DMG_POISON			(1 << 17)	// blood poisioning
#define DMG_RADIATION		(1 << 18)	// radiation exposure
#define DMG_DROWNRECOVER	(1 << 19)	// drowning recovery
#define DMG_ACID			(1 << 20)	// toxic chemicals or acid burns
#define DMG_SLOWBURN		(1 << 21)	// in an oven
#define DMG_SLOWFREEZE		(1 << 22)	// in a subzero freezer
#define DMG_MORTAR			(1 << 23)	// Hit by air raid (done to distinguish grenade from mortar)

//TF ADDITIONS
#define DMG_IGNITE			(1 << 24)	// Players hit by this begin to burn
#define DMG_RADIUS_MAX		(1 << 25)	// Radius damage with this flag doesn't decrease over distance
#define DMG_RADIUS_QUAKE	(1 << 26)	// Radius damage is done like Quake. 1/2 damage at 1/2 radius.
#define DMG_IGNOREARMOR		(1 << 27)	// Damage ignores target's armor
#define DMG_AIMED			(1 << 28)   // Does Hit location damage
#define DMG_WALLPIERCING	(1 << 29)	// Blast Damages ents through walls

#define DMG_CALTROP				(1<<30)
#define DMG_HALLUC				(1<<31)

// TF Healing Additions for TakeHealth
#define DMG_IGNORE_MAXHEALTH	DMG_IGNITE
// TF Redefines since we never use the originals
#define DMG_NAIL				DMG_SLASH
#define DMG_NOT_SELF			DMG_FREEZE


#define DMG_TRANQ				DMG_MORTAR
#define DMG_CONCUSS				DMG_SONIC



typedef struct
{
	float fExpire;
	float fBaseline;
	int x;
	int y;
} DAMAGE_IMAGE;

class CHudHealth : public CHudBase
{
public:
	int m_iHealth;
	int m_HUD_dmg_bio;
	int m_HUD_cross;
	float m_fFade;
	float m_fAttackFront;
	float m_fAttackRear;
	float m_fAttackLeft;
	float m_fAttackRight;
	bool m_bTrackArray[65];
	int m_iPlayerLastPointedAt;
	int m_iPlayerNum;
	bool m_bDrawRadar;

private:
	HANDLE_SPRITE m_hSprite;
	HANDLE_SPRITE m_hDamage;
	wrect_t *m_hrad;
	wrect_t *m_hradopaque;
	HANDLE_SPRITE m_hRadar;
	HANDLE_SPRITE m_hRadaropaque;
	DAMAGE_IMAGE m_dmg[12];
	int m_bitsDamage;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	int MsgFunc_Health(const char *, int, void *);
	int MsgFunc_Damage(const char *, int, void *);
	int MsgFunc_Money(const char *, int, void *);
	int MsgFunc_Radar(const char *, int, void *);
	int MsgFunc_Account(const char *, int, void *);
	int MsgFunc_HealthInfo(const char *, int, void *);
	int MsgFunc_ScoreAttrib(const char *, int, void *);
	int MsgFunc_ClCorpse(const char *, int, void *);
	int MsgFunc_ReceiveW(const char *, int, void *);
	void UserCmd_TrackPlayer( void );
	void UserCmd_ClearPlayers( void );
	void UserCmd_DrawRadar( void );
	void UserCmd_HideRadar( void );
	void DrawRadarDot(int, int, float, int, int, int, int, int, int);
	void DrawRadar(float);
	void DrawPlayerLocation( void );
	void GetAllPlayersInfo( void );
	void GetPainColor(int &, int &, int &);

private:
	int DrawPain(float);
	int DrawDamage(float);
	void CalcDamageDirection(Vector);
	void UpdateTiles(float, long int);
};

class CHudRoundTimer : public CHudBase
{
public:
	float m_flTimeEnd;

private:
	int m_HUD_stopwatch;
	float m_fFade;
	float m_flNewPeriod;
	float m_flNextToggle;
	int m_bPanicColor;
	int m_closestRight;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	int MsgFunc_RoundTime(const char *, int, void *);
	int GetClosestRight( void ) { return m_closestRight; }
};

class CHudCareerTaskTimer : public CHudBase
{
public:
	float m_flTimeEnd;

private:
	int m_HUD_stopwatch;
	float m_fFade;
	float m_flNewPeriod;
	float m_flNextToggle;
	int m_bPanicColor;
	bool m_bTaskComplete;
	bool m_bCountdown;
	float m_flAlpha;
	float m_flFadeDelay;
	float m_flFadeStart;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	int MsgFunc_TaskTime(const char *, int, void *);
};

class CHudProgressBar : public CHudBase
{
	float m_tmEnd;
	float m_tmStart;
	float m_tmNewPeriod;
	float m_tmNewElapsed;
	int m_width;
	int m_height;
	int m_x0;
	int m_y0;
	int m_x1;
	int m_y1;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	int MsgFunc_BarTime(const char *, int, void *);
	int MsgFunc_BarTime2(const char *, int, void *);
};

#endif // CSTRIKE_HEALTH_H
