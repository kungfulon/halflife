/***
*
*	Copyright (c) 1999, Valve LLC. All rights reserved.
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
//
//  hud.h
//
// class CHud declaration
//
// CHud handles the message, calculation, and drawing the HUD
//


#define RGB_YELLOWISH 0x0040FF40 // Deleted Scenes HUD, 64,255,64
#define RGB_REDISH 0x00FF1010 //255,16,16
#define RGB_GREENISH 0x0000A000 //0,160,0

#ifndef _WIN32
#define _cdecl
#endif

#include "wrect.h"
#include "cl_dll.h"
#include "ammo.h"

#define DHN_DRAWZERO 1
#define DHN_2DIGITS  2
#define DHN_3DIGITS  4
#define MIN_ALPHA	 200

#define		HUDELEM_ACTIVE	1

typedef struct {
	int x, y;
} POSITION;

#include "global_consts.h"

typedef struct {
	unsigned char r,g,b,a;
} RGBA;

typedef struct cvar_s cvar_t;


#define HUD_ACTIVE	1
#define HUD_INTERMISSION 2

#define MAX_PLAYER_NAME_LENGTH		32

#define	MAX_MOTD_LENGTH				1536

//
//-----------------------------------------------------
//
class CHudBase
{
public:
	POSITION  m_pos;
	int   m_type;
	int	  m_iFlags; // active, moving,
	virtual		~CHudBase() {}
	virtual int Init( void ) {return 0;}
	virtual int VidInit( void ) {return 0;}
	virtual int Draw(float flTime) {return 0;}
	virtual void Think(void) {return;}
	virtual void Reset(void) {return;}
	virtual void InitHUDData( void ) {}		// called every time a server is connected to

};

struct HUDLIST {
	CHudBase	*p;
	HUDLIST		*pNext;
};



//
//-----------------------------------------------------
//
#include "voice_status.h" // base voice handling class
#include "hud_spectator.h"


//
//-----------------------------------------------------
//
class CHudAmmo : public CHudBase
{
public:
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Think();
	virtual void Reset();
	int DrawWList(float);
	int DrawCrosshair(float, int);
	int MsgFunc_CurWeapon(const char *, int, void *);
	int MsgFunc_WeaponList(const char *, int, void *);
	int MsgFunc_AmmoX(const char *, int, void *);
	int MsgFunc_AmmoPickup(const char *, int, void *);
	int MsgFunc_WeapPickup(const char *, int, void *);
	int MsgFunc_ItemPickup(const char *, int, void *);
	int MsgFunc_HideWeapon(const char *, int, void *);
	int MsgFunc_Crosshair(const char *, int, void *);
	int MsgFunc_AccesBits(const char *, int, void *);
	void SlotInput(int);
	void UserCmd_Slot1();
	void UserCmd_Slot2();
	void UserCmd_Slot3();
	void UserCmd_Slot4();
	void UserCmd_Slot5();
	void UserCmd_Slot6();
	void UserCmd_Slot7();
	void UserCmd_Slot8();
	void UserCmd_Slot9();
	void UserCmd_Slot10();
	void UserCmd_Close();
	void UserCmd_NextWeapon();
	void UserCmd_PrevWeapon();
	void UserCmd_Adjust_Crosshair();

	float m_fFade;
	RGBA m_rgba;
	WEAPON *m_pWeapon;
	int m_HUD_bucket0;
	int m_HUD_selection;
	HSPRITE m_hObserverCrosshair;
	wrect_t m_rcObserverCrosshair;
	int m_bObserverCrosshair;
	int m_iAmmoLastCheck;
	float m_flCrosshairDistance;
	int m_iAlpha;
	int m_R;
	int m_G;
	int m_B;
	int m_iCurrentCrosshair;
	float m_hudOffTime;
};

//
//-----------------------------------------------------
//

class CHudAmmoSecondary: public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	void Reset( void );
	int Draw(float flTime);

	int MsgFunc_SecAmmoVal( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_SecAmmoIcon( const char *pszName, int iSize, void *pbuf );

private:
	enum {
		MAX_SEC_AMMO_VALUES = 4
	};

	int m_HUD_ammoicon; // sprite indices
	int m_iAmmoAmounts[MAX_SEC_AMMO_VALUES];
	float m_fFade;
};


#include "health.h"


#define FADE_TIME 100


//
//-----------------------------------------------------
//
class CHudGeiger: public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw(float flTime);
	int MsgFunc_Geiger(const char *pszName, int iSize, void *pbuf);

private:
	int m_iGeigerRange;

};

//
//-----------------------------------------------------
//
class CHudTrain: public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw(float flTime);
	int MsgFunc_Train(const char *pszName, int iSize, void *pbuf);

private:
	HSPRITE m_hSprite;
	int m_iPos;

};

//
//-----------------------------------------------------
//
class CHudStatusBar : public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw( float flTime );
	void Reset( void );
	void ParseStatusString( int line_num );

	int MsgFunc_StatusText( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_StatusValue( const char *pszName, int iSize, void *pbuf );

protected:
	enum {
		MAX_STATUSTEXT_LENGTH = 128,
		MAX_STATUSBAR_VALUES = 8,
		MAX_STATUSBAR_LINES = 2,
	};

	char m_szStatusText[MAX_STATUSBAR_LINES][MAX_STATUSTEXT_LENGTH];  // a text string describing how the status bar is to be drawn
	char m_szStatusBar[MAX_STATUSBAR_LINES][MAX_STATUSTEXT_LENGTH];	// the constructed bar that is drawn
	int m_iStatusValues[MAX_STATUSBAR_VALUES];  // an array of values for use in the status bar

	int m_bReparseString; // set to TRUE whenever the m_szStatusBar needs to be recalculated

	// an array of colors...one color for each line
	float *m_pflNameColors[MAX_STATUSBAR_LINES];
};

class CHudParticles : public CHudBase
{
public:
	virtual int Init();
	virtual int VidInit();
	virtual void Reset();
	virtual int Draw(float);
	int MsgFunc_Particles(const char *, int, void *);
	int MsgFunc_PartState(const char *, int, void *);
	int MsgFunc_TmpSprite(const char *, int, void *);
	int MsgFunc_BeamPts(const char *, int, void *);
};

struct extra_player_info_t
{
	short frags;
	short deaths;
	short playerclass;
	short health; // UNUSED currently, spectator UI would like this
	bool dead; // UNUSED currently, spectator UI would like this
	short teamnumber;
	char teamname[MAX_TEAM_NAME];
};

struct team_info_t
{
	char name[MAX_TEAM_NAME];
	short frags;
	short deaths;
	short ping;
	short packetloss;
	short ownteam;
	short players;
	int already_drawn;
	int scores_overriden;
	int teamnumber;
};

#include "player_info.h"

//
//-----------------------------------------------------
//
class CHudDeathNotice : public CHudBase
{
public:
	int Init( void );
	void InitHUDData( void );
	int VidInit( void );
	int Draw( float flTime );
	int MsgFunc_DeathMsg( const char *pszName, int iSize, void *pbuf );

private:
	int m_HUD_d_skull;  // sprite index of skull icon
};

//
//-----------------------------------------------------
//
class CHudMenu : public CHudBase
{
public:
	int Init( void );
	void InitHUDData( void );
	int VidInit( void );
	void Reset( void );
	int Draw( float flTime );
	int MsgFunc_ShowMenu( const char *pszName, int iSize, void *pbuf );

	void SelectMenuItem( int menu_item );

	int m_fMenuDisplayed;
	int m_bitsValidSlots;
	float m_flShutoffTime;
	int m_fWaitingForMore;
};

//
//-----------------------------------------------------
//
class CHudSayText : public CHudBase
{
public:
	int Init( void );
	void InitHUDData( void );
	int VidInit( void );
	int Draw( float flTime );
	int MsgFunc_SayText( const char *pszName, int iSize, void *pbuf );
	void SayTextPrint( const char *pszBuf, int iBufSize, int clientIndex = -1 );
	void EnsureTextFitsInOneLineAndWrapIfHaveTo( int line );
friend class CHudSpectator;

private:

	struct cvar_s *	m_HUD_saytext;
	struct cvar_s *	m_HUD_saytext_time;
};

//
//-----------------------------------------------------
//
class CHudBattery: public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw(float flTime);
	int MsgFunc_Battery(const char *pszName,  int iSize, void *pbuf );

private:
	HSPRITE m_hSprite1;
	HSPRITE m_hSprite2;
	wrect_t *m_prc1;
	wrect_t *m_prc2;
	int	  m_iBat;
	float m_fFade;
	int	  m_iHeight;		// width of the battery innards
};


//
//-----------------------------------------------------
//
class CHudFlashlight : public CHudBase
{
public:
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Reset();
	int MsgFunc_Flashlight(const char *, int, void *);
	int MsgFunc_FlashBat(const char *, int, void *);

	HSPRITE m_hSprite1;
	HSPRITE m_hSprite2;
	HSPRITE m_hBeam;
	wrect_t *m_prc1;
	wrect_t *m_prc2;
	wrect_t *m_prcBeam;
	float m_flBat;
	int m_iBat;
	int m_fOn;
	float m_fFade;
	int m_iWidth;
	float m_iconAlpha;
	float m_nextBlinkTime;
	float m_blinkStopTime;
	bool m_blinkIcon;
};

//
//-----------------------------------------------------
//
const int maxHUDMessages = 16;
struct message_parms_t
{
	client_textmessage_t	*pMessage;
	float	time;
	int x, y;
	int	totalWidth, totalHeight;
	int width;
	int lines;
	int lineLength;
	int length;
	int r, g, b;
	int text;
	int fadeBlend;
	float charTime;
	float fadeTime;
};

//
//-----------------------------------------------------
//

class CHudTextMessage: public CHudBase
{
public:
	int Init( void );
	static char *LocaliseTextString( const char *msg, char *dst_buffer, int buffer_size );
	static char *BufferedLocaliseTextString( const char *msg );
	char *LookupString( const char *msg_name, int *msg_dest = NULL );
	int MsgFunc_TextMsg(const char *pszName, int iSize, void *pbuf);
};

//
//-----------------------------------------------------
//

class CHudMessage: public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw(float flTime);
	int MsgFunc_HudText(const char *pszName, int iSize, void *pbuf);

	int MsgFunc_GameTitle(const char *pszName, int iSize, void *pbuf);

	float FadeBlend( float fadein, float fadeout, float hold, float localTime );
	int	XPosition( float x, int width, int lineWidth );
	int YPosition( float y, int height );

	void MessageAdd( const char *pName, float time );
	void MessageAdd(client_textmessage_t * newMessage );
	void MessageDrawScan( client_textmessage_t *pMessage, float time );
	void MessageScanStart( void );
	void MessageScanNextChar( void );
	void Reset( void );

private:
	client_textmessage_t		*m_pMessages[maxHUDMessages];
	float						m_startTime[maxHUDMessages];
	message_parms_t				m_parms;
	float						m_gameTitleTime;
	client_textmessage_t		*m_pGameTitle;

	int m_HUD_title_life;
	int m_HUD_title_half;
};

//
//-----------------------------------------------------
//
#define MAX_SPRITE_NAME_LENGTH	24

class CHudStatusIcons: public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	void Reset( void );
	int Draw(float flTime);
	int MsgFunc_StatusIcon(const char *pszName, int iSize, void *pbuf);

	enum {
		MAX_ICONSPRITENAME_LENGTH = MAX_SPRITE_NAME_LENGTH,
		MAX_ICONSPRITES = 4,
	};


	//had to make these public so CHud could access them (to enable concussion icon)
	//could use a friend declaration instead...
	void EnableIcon( char *pszIconName, unsigned char red, unsigned char green, unsigned char blue );
	void DisableIcon( char *pszIconName );

private:

	typedef struct
	{
		char szSpriteName[MAX_ICONSPRITENAME_LENGTH];
		HSPRITE spr;
		wrect_t rc;
		unsigned char r, g, b;
	} icon_sprite_t;

	icon_sprite_t m_IconList[MAX_ICONSPRITES];

};

//
//-----------------------------------------------------
//
class CHudBenchmark : public CHudBase
{
public:
	int Init( void );
	int VidInit( void );
	int Draw( float flTime );

	void SetScore( float score );

	void Think( void );

	void StartNextSection( int section );

	int MsgFunc_Bench(const char *pszName, int iSize, void *pbuf);

	void CountFrame( float dt );

	int GetObjects( void ) { return m_nObjects; };

	void SetCompositeScore( void );

	void Restart( void );

	int Bench_ScoreForValue( int stage, float raw );

private:
	float	m_fDrawTime;
	float	m_fDrawScore;
	float	m_fAvgScore;

	float   m_fSendTime;
	float	m_fReceiveTime;

	int		m_nFPSCount;
	float	m_fAverageFT;
	float	m_fAvgFrameRate;

	int		m_nSentFinish;
	float	m_fStageStarted;

	float	m_StoredLatency;
	float	m_StoredPacketLoss;
	int		m_nStoredHopCount;
	int		m_nTraceDone;

	int		m_nObjects;

	int		m_nScoreComputed;
	int 	m_nCompositeScore;
};

//
//-----------------------------------------------------
//


class CHudNightVision : public CHudBase
{
public:
	bool IsOn() { return m_On; }
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Reset();
	int MsgFunc_NightVision(const char *, int, void *);

	bool m_On;
	float m_Fade;
	wrect_t *m_prc1;
	HSPRITE m_hSprite1;
	float m_iconAlpha;
	float m_nextBlinkTime;
	float m_blinkStopTime;
	bool m_blinkIcon;
};

class CHudSniperLaser : public CHudBase
{
public:
	bool IsOn() { return m_On; }
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Reset();
	int MsgFunc_SniperLaser(const char *, int, void *);

	bool m_On;
	float m_Fade;
};

class CHudLevelLocks : public CHudBase
{
public:
	virtual int Init();
	virtual int VidInit() { return 1; }
	virtual int Draw(float) { return 1; }
	virtual void Reset() {}
	int MsgFunc_LevelLocks(const char *, int, void *);
};

class CHudFiberCamera : public CHudBase
{
public:
	virtual ~CHudFiberCamera();
	bool IsOn() { return m_On; }
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Reset();
	int MsgFunc_FiberCamera(const char *, int, void *);

	bool firstTime;
	Vector viewOrigin;
	Vector viewAngles;
	bool m_On;
	wrect_t *m_hTL;
	wrect_t *m_hT;
	wrect_t *m_hTR;
	wrect_t *m_hL;
	wrect_t *m_hR;
	wrect_t *m_hBL;
	wrect_t *m_hB;
	wrect_t *m_hBR;
	wrect_t *m_hTL2;
	wrect_t *m_hT2;
	wrect_t *m_hTR2;
	wrect_t *m_hL2;
	wrect_t *m_hR2;
	wrect_t *m_hBL2;
	wrect_t *m_hB2;
	wrect_t *m_hBR2;
	wrect_t *m_hTL3;
	wrect_t *m_hT3;
	wrect_t *m_hTR3;
	wrect_t *m_hL3;
	wrect_t *m_hR3;
	wrect_t *m_hBL3;
	wrect_t *m_hB3;
	wrect_t *m_hBR3;
	wrect_t *m_hHor;
	wrect_t *m_hVer;
	HSPRITE m_hTopLeftSmall;
	HSPRITE m_hTopRightSmall;
	HSPRITE m_hBottomLeftSmall;
	HSPRITE m_hBottomRightSmall;
	HSPRITE m_hTopLeft;
	HSPRITE m_hTop;
	HSPRITE m_hTopRight;
	HSPRITE m_hLeft;
	HSPRITE m_hRight;
	HSPRITE m_hBottomLeft;
	HSPRITE m_hBottom;
	HSPRITE m_hBottomRight;
	HSPRITE m_hHorizontal;
	HSPRITE m_hVertical;
	HSPRITE m_hTopLeft2;
	HSPRITE m_hTop2;
	HSPRITE m_hTopRight2;
	HSPRITE m_hLeft2;
	HSPRITE m_hRight2;
	HSPRITE m_hBottomLeft2;
	HSPRITE m_hBottom2;
	HSPRITE m_hBottomRight2;
	HSPRITE m_hHorizontal2;
	HSPRITE m_hVertical2;
	HSPRITE m_hTopLeft3;
	HSPRITE m_hTop3;
	HSPRITE m_hTopRight3;
	HSPRITE m_hLeft3;
	HSPRITE m_hRight3;
	HSPRITE m_hBottomLeft3;
	HSPRITE m_hBottom3;
	HSPRITE m_hBottomRight3;
	HSPRITE m_hHorizontal3;
	HSPRITE m_hVertical3;
};

class CHudIcons : public CHudBase
{
public:
	bool HasIcons();
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Reset();
	int MsgFunc_HudIcons(const char *, int, void *);

	int m_icons;
	int m_iconsCorrectWeapon;
	int m_iconsInPosition;
	HSPRITE m_hBlowtorchSprite;
	HSPRITE m_hBriefcaseSprite;
	HSPRITE m_hCameraSprite;
	HSPRITE m_hFiberCameraSprite;
	HSPRITE m_hRadioSprite;
	HSPRITE m_hRadioBombSprite;
	HSPRITE m_hStealthSprite;
	HSPRITE m_hSyringeSprite;
	HSPRITE m_hZiplineSprite;
	HSPRITE m_hBombDefuseSprite;
	HSPRITE m_hHostageZoneSprite;
	wrect_t *m_hBlowtorchSpriteRect;
	wrect_t *m_hBriefcaseSpriteRect;
	wrect_t *m_hCameraSpriteRect;
	wrect_t *m_hFiberCameraSpriteRect;
	wrect_t *m_hRadioSpriteRect;
	wrect_t *m_hRadioBombSpriteRect;
	wrect_t *m_hStealthSpriteRect;
	wrect_t *m_hSyringeSpriteRect;
	wrect_t *m_hZiplineSpriteRect;
	wrect_t *m_hBombDefuseSpriteRect;
	wrect_t *m_hHostageZoneSpriteRect;
};

class CHudScope : public CHudBase
{
public:
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Reset();
	int MsgFunc_NVGToggle(const char *, int, void *);
	void UserCmd_NVGAdjustUp();
	void UserCmd_NVGAdjustDown();
	virtual ~CHudScope();

	int m_fOn;
	int m_iAlpha;
	wrect_t *m_hTL;
	wrect_t *m_hT;
	wrect_t *m_hTR;
	wrect_t *m_hL;
	wrect_t *m_hR;
	wrect_t *m_hBL;
	wrect_t *m_hB;
	wrect_t *m_hBR;
	wrect_t *m_hTL2;
	wrect_t *m_hT2;
	wrect_t *m_hTR2;
	wrect_t *m_hL2;
	wrect_t *m_hR2;
	wrect_t *m_hBL2;
	wrect_t *m_hB2;
	wrect_t *m_hBR2;
	wrect_t *m_hTL3;
	wrect_t *m_hT3;
	wrect_t *m_hTR3;
	wrect_t *m_hL3;
	wrect_t *m_hR3;
	wrect_t *m_hBL3;
	wrect_t *m_hB3;
	wrect_t *m_hBR3;
	wrect_t *m_hHor;
	wrect_t *m_hVer;
	HSPRITE m_hTopLeftSmall;
	HSPRITE m_hTopRightSmall;
	HSPRITE m_hBottomLeftSmall;
	HSPRITE m_hBottomRightSmall;
	HSPRITE m_hTopLeft;
	HSPRITE m_hTop;
	HSPRITE m_hTopRight;
	HSPRITE m_hLeft;
	HSPRITE m_hRight;
	HSPRITE m_hBottomLeft;
	HSPRITE m_hBottom;
	HSPRITE m_hBottomRight;
	HSPRITE m_hHorizontal;
	HSPRITE m_hVertical;
	HSPRITE m_hTopLeft2;
	HSPRITE m_hTop2;
	HSPRITE m_hTopRight2;
	HSPRITE m_hLeft2;
	HSPRITE m_hRight2;
	HSPRITE m_hBottomLeft2;
	HSPRITE m_hBottom2;
	HSPRITE m_hBottomRight2;
	HSPRITE m_hHorizontal2;
	HSPRITE m_hVertical2;
	HSPRITE m_hTopLeft3;
	HSPRITE m_hTop3;
	HSPRITE m_hTopRight3;
	HSPRITE m_hLeft3;
	HSPRITE m_hRight3;
	HSPRITE m_hBottomLeft3;
	HSPRITE m_hBottom3;
	HSPRITE m_hBottomRight3;
	HSPRITE m_hHorizontal3;
	HSPRITE m_hVertical3;
};

class CHudProgressBar : public CHudBase
{
public:
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Reset();
	int MsgFunc_BarTime(const char *, int, void *);

	float m_tmEnd;
	float m_tmStart;
	float m_tmNewPeriod;
	int m_width;
	int m_height;
	int m_x0;
	int m_y0;
	int m_x1;
	int m_y1;
};

class CHudWorldMap : public CHudBase
{
public:
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float);
	virtual void Think();
	int MsgFunc_MapInfo(const char *, int, void *);
	void UserCmd_ShowMap();
	void UserCmd_HideMap();
};

class CHud
{
public:
	bool DrawHudNightVision(float);
	bool DrawHudSniperLaser(float);
	bool DrawHudFiberCamera(float);
	bool DrawHudScoreboardAndTakeScreenshots(float, int);
	bool DrawHudElements(float, int);
	bool DrawHudDemoLogo(float);
	void DrawHudParticles(float);
	bool DrawHudSecurityCamera(float);
	int DrawHudNumber(int, int, int, int, int, int, int);
	int DrawHudString(int, int, int, char *, int, int, int);
	int DrawHudStringReverse(int, int, int, char *, int, int, int);
	int DrawHudNumberString(int, int, int, int, int, int, int);
	int GetNumWidth(int, int);
	bool IsLevelLocked(int);
	HSPRITE GetSprite(int index) { return (index < 0) ? 0 : m_rghSprites[index]; }
	wrect_t &GetSpriteRect(int index) { return m_rgrcRects[index]; }
	int GetSpriteIndex(const char *);
	void Init();
	void VidInit();
	void Think();
	int Redraw(float, int);
	int UpdateClientData(client_data_t *, float);
	CHud() : m_pHudList(NULL), m_iSpriteCount(0), m_securityCamera(0) {}
	~CHud();
	int MsgFunc_Damage(const char *, int, void *);
	int MsgFunc_GameMode(const char *, int, void *);
	int MsgFunc_Logo(const char *, int, void *);
	int MsgFunc_ResetHUD(const char *, int, void *);
	void MsgFunc_InitHUD(const char *, int, void *);
	void MsgFunc_ViewMode(const char *, int, void *);
	int MsgFunc_SetFOV(const char *, int, void *);
	int MsgFunc_Concuss(const char *, int, void *);
	int MsgFunc_SecurityCam(const char *, int, void *);
	void AddHudElem(CHudBase *);
	float GetSensitivity();

	HUDLIST *m_pHudList;
	HSPRITE m_hsprLogo;
	int m_iLogo;
	client_sprite_t *m_pSpriteList;
	int m_iSpriteCount;
	int m_iSpriteCountAllRes;
	float m_flMouseSensitivity;
	int m_iConcussionEffect;
	int m_securityCamera;
	float m_flMaterialCheckTime;
	char m_szLastBSP[64];
	HSPRITE m_hsprCursor;
	float m_flTime;
	float m_fOldTime;
	double m_flTimeDelta;
	Vector m_vecOrigin;
	Vector m_vecAngles;
	int m_iKeyBits;
	int m_iHideHUDDisplay;
	int m_iFOV;
	int m_Teamplay;
	int m_iRes;
	cvar_t *m_pCvarStealMouse;
	cvar_t *m_pCvarDraw;
	int m_levelLockBits;
	int m_iFontHeight;
	HSPRITE *m_rghSprites;
	wrect_t *m_rgrcRects;
	char *m_rgszSpriteNames;
	cvar_s *default_fov;
	CHudAmmo m_Ammo;
	CHudHealth m_Health;
	CHudSpectator m_Spectator;
	CHudGeiger m_Geiger;
	CHudBattery m_Battery;
	CHudTrain m_Train;
	CHudFlashlight m_Flash;
	CHudNightVision m_NightVision;
	CHudSniperLaser m_SniperLaser;
	CHudFiberCamera m_FiberCamera;
	CHudIcons m_HudIcons;
	CHudMessage m_Message;
	CHudStatusBar m_StatusBar;
	CHudDeathNotice m_DeathNotice;
	CHudSayText m_SayText;
	CHudMenu m_Menu;
	CHudAmmoSecondary m_AmmoSecondary;
	CHudTextMessage m_TextMessage;
	CHudStatusIcons m_StatusIcons;
	CHudBenchmark m_Benchmark;
	CHudParticles m_Particles;
	CHudProgressBar m_progressBar;
	CHudLevelLocks m_levelLocks;
	CHudWorldMap m_WorldMap;
	CHudScope m_scope;
	SCREENINFO m_scrinfo;
	int m_iWeaponBits;
	int m_iAccessoryBits;
	int m_fPlayerDead;
	int m_iIntermission;
	int m_HUD_number_0;
	float m_flCheatCheckTime;
	float m_flExpensiveCheckTime;
	bool m_bRenderGunSmoke;
	float m_fGLTEXSORT;
	float m_flGLZMAX;
	bool m_bSoftwaremode;
};

class Element
{
public:
	float flTimeCreated;
	Element *next;
	Element *previous;

	Element( float Time ) { flTimeCreated = Time; }
};

class Queue
{
public:
	int count;
	int maxelements;
	float m_flDuration;
	Element *first;
	Element *last;
	Element *current;

	Queue( void )
	{
		maxelements = 60;
		count = 0;
		first = NULL;
		last = NULL;
		current = NULL;
		m_flDuration = 2;
	}

	~Queue( void )
	{
		Update( 99999 );
	}

	bool Full( void )
	{
		if ( count >= maxelements )
			return true;

		return false;
	}

	bool Add( float flTime )
	{
		if ( count >= maxelements )
			return false;

		if ( !first )
		{
			first = new Element( flTime );
			first->next = NULL;
			first->previous = NULL;

			last = first;
			current = first;
		}
		else if ( first )
		{
			// Append to the existing chain. Keep the separate nonempty guard from the inlined path.
			current->next = new Element( flTime );
			current->next->previous = current;

			current = current->next;
			last = current;
		}

		count++;
		return true;
	}

	void Update( float flCurrentTime )
	{
		Element *temp;

		while ( last && last->flTimeCreated + m_flDuration < flCurrentTime )
		{
			temp = last->previous;
			delete last;
			last = temp;
			current = last;
			count--;

			if ( !last )
			{
				first = NULL;
				current = NULL;
			}
		}
	}
};

extern Queue g_ShellQueue;
extern Queue g_SmokePuffQueue;

extern CHud gHUD;

extern int g_iPlayerClass;
extern int g_iTeamNumber;
extern int g_iUser1;
extern int g_iUser2;
extern int g_iUser3;
