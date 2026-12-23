#ifndef CSTRIKE_CLIENT_HUD_H
#define CSTRIKE_CLIENT_HUD_H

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


#define RGB_YELLOWISH 0x00FFA000 //255,160,0
#define RGB_REDISH 0x00FF1010 //255,16,16
#define RGB_GREENISH 0x0000A000 //0,160,0

#ifndef _WIN32
#define _cdecl
#endif

#include "../../common/compiler.h"
#include "wrect.h"
#include "cl_dll.h"
#ifdef _WIN32
#include "../../common/compiler.h"
#endif
#include "util_vector.h"
#include "ammo.h"
#include <vgui/VGUI.h>
#include <vector>

#define DHN_DRAWZERO 1
#define DHN_2DIGITS  2
#define DHN_3DIGITS  4
#define DHN_PADZERO  8
#define MIN_ALPHA	 100

#define		HUDELEM_ACTIVE	1

#include "global_consts.h"

typedef struct cvar_s cvar_t;

#define HUD_ACTIVE 1
#define HUD_INTERMISSION 2
#define HIDEHUD_MONEY (1 << 5)
#define HIDEHUD_CROSSHAIR (1 << 6)
#define MAX_PLAYER_NAME_LENGTH 32
#define MAX_MOTD_LENGTH 1536
#define MAX_SPRITE_NAME_LENGTH 24
#define FADE_TIME 100

typedef struct
{
	int x;
	int y;
} POSITION;

typedef struct
{
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
} RGBA;

class CHudBase
{
public:
	POSITION m_pos;
	int m_type;
	int m_iFlags;

	virtual int Init( void ) { return 0; }
	virtual int VidInit( void ) { return 0; }
	virtual int Draw( float ) { return 0; }
	virtual void Think( void ) {}
	virtual void Reset( void ) {}
	virtual void InitHUDData( void ) {}
};

struct HUDLIST
{
	CHudBase *p;
	HUDLIST *pNext;
};

#include "hud_spectator.h"

class CHudAmmo : public CHudBase
{
	friend class CHudSpectator;
	float m_fFade;
	RGBA m_rgba;
	WEAPON *m_pWeapon;
	int m_HUD_bucket0;
	int m_HUD_selection;
	HANDLE_SPRITE m_hObserverCrosshair;
	wrect_t m_rcObserverCrosshair;
	int m_bObserverCrosshair;
	int m_iAmmoLastCheck;
	float m_flCrosshairDistance;
	int m_iAlpha;
	int m_R;
	int m_G;
	int m_B;
	int m_cvarR;
	int m_cvarG;
	int m_cvarB;
	int m_iCurrentCrosshair;
	bool m_bAdditive;
	int m_iCrosshairScaleBase;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Think( void );
	virtual void Reset( void );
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
	void SlotInput(int);
	void UserCmd_Slot1( void );
	void UserCmd_Slot2( void );
	void UserCmd_Slot3( void );
	void UserCmd_Slot4( void );
	void UserCmd_Slot5( void );
	void UserCmd_Slot6( void );
	void UserCmd_Slot7( void );
	void UserCmd_Slot8( void );
	void UserCmd_Slot9( void );
	void UserCmd_Slot10( void );
	void UserCmd_Close( void );
	void UserCmd_NextWeapon( void );
	void UserCmd_PrevWeapon( void );
	void UserCmd_Adjust_Crosshair( void );

private:
	void CalculateCrosshairColor( void );
	void CalculateCrosshairDrawMode( void );
	void CalculateCrosshairSize( void );
};

class CHudAmmoSecondary : public CHudBase
{
public:
	enum
	{
		MAX_SEC_AMMO_VALUES = 4,
	};

private:
	int m_HUD_ammoicon;
	int m_iAmmoAmounts[4];
	float m_fFade;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual void Reset( void );
	virtual int Draw(float);
	int MsgFunc_SecAmmoVal(const char *, int, void *);
	int MsgFunc_SecAmmoIcon(const char *, int, void *);
};

#include "health.h"

class CHudGeiger : public CHudBase
{
	int m_iGeigerRange;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	int MsgFunc_Geiger(const char *, int, void *);
};

class CHudTrain : public CHudBase
{
	HANDLE_SPRITE m_hSprite;
	int m_iPos;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	int MsgFunc_Train(const char *, int, void *);
};

class CHudScenarioStatus : public CHudBase
{
	HANDLE_SPRITE m_hSprite;
	wrect_t m_rect;
	int m_alpha;
	float m_nextFlash;
	float m_flashInterval;
	int m_flashAlpha;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	int MsgFunc_Scenario(const char *, int, void *);
	virtual void Reset( void );
};

class CHudStatusBar : public CHudBase
{
public:
	enum
	{
		MAX_STATUSTEXT_LENGTH = 128,
		MAX_STATUSBAR_VALUES = 8,
		MAX_STATUSBAR_LINES = 1,
	};

private:
protected:
	char m_szStatusText[1][128];
	char m_szStatusBar[1][128];
	int m_iStatusValues[8];
	int m_bReparseString;
	float *m_pflNameColors[1];

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	void ParseStatusString(int);
	int MsgFunc_StatusText(const char *, int, void *);
	int MsgFunc_StatusValue(const char *, int, void *);
};

struct extra_player_info_t
{
	short int frags;
	short int deaths;
	short int team_id;
	int has_c4;
	int vip;
	Vector origin;
	float radarflash;
	int radarflashon;
	int radarflashes;
	short int playerclass;
	short int teamnumber;
	char teamname[16];
	bool dead;
	float showhealth;
	int health;
	char location[32];
	int sb_health;
	int sb_account;
	int has_defuse_kit;
};

struct hostage_info_t
{
	bool dead;
	Vector origin;
	int health;
	float radarflash;
	int radarflashon;
	int radarflashes;
	char teamname[16];
};

extern hud_player_info_t g_PlayerInfoList[MAX_PLAYERS+1];
extern extra_player_info_t g_PlayerExtraInfo[MAX_PLAYERS+1];

#define MAX_HOSTAGES 24
#define BOMB_PLANTED_INDEX 33
extern hostage_info_t g_HostageInfo[MAX_HOSTAGES+1];

class CHudDeathNotice : public CHudBase
{
	int m_HUD_d_skull;
	int m_iDeathNoticeGap;
	int m_iDeathNoticeTop;
	int m_iDeathTextGap;
	int m_iDeathNoticeGapRight;

public:
	virtual int Init( void );
	virtual void InitHUDData( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	int GetDeathNoticeY( void );
	int MsgFunc_DeathMsg(const char *, int, void *);
};

class CHudMenu : public CHudBase
{
public:
	int m_fMenuDisplayed;
	int m_bitsValidSlots;
	float m_flShutoffTime;
	int m_fWaitingForMore;

	virtual int Init( void );
	virtual void InitHUDData( void );
	virtual int VidInit( void );
	virtual void Reset( void );
	virtual int Draw(float);
	int MsgFunc_ShowMenu(const char *, int, void *);
	void SelectMenuItem(int);
};

class CHudSayText : public CHudBase
{
public:
	cvar_s *m_HUD_saytext;

private:
	cvar_s *m_HUD_saytext_time;

public:
	virtual int Init( void );
	virtual void InitHUDData( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	int MsgFunc_SayText(const char *, int, void *);
	void SayTextPrint(const char *, int, int, char *, char *, char *, char *);
	int GetTextPrintY( void );
	void EnsureTextFitsInOneLineAndWrapIfHaveTo(int);
	void FindAudMessage(const char *, int, int);
	int MsgFunc_SendAudio(const char *, int, void *);
};

class CHudBattery : public CHudBase
{
	int m_HUD_suit_empty;
	int m_HUD_suit_full;
	int m_HUD_suithelmet_empty;
	int m_HUD_suithelmet_full;
	int m_iBat;
	float m_fFade;
	int m_iArmorType;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	int MsgFunc_Battery(const char *, int, void *);
	int MsgFunc_ArmorType(const char *, int, void *);
	int GetArmorPercent( void ) const { return m_iBat; }
	bool HasHelmet( void ) const { return m_iArmorType != 0; }
};

class CHudFlashlight : public CHudBase
{
	HANDLE_SPRITE m_hSprite1;
	HANDLE_SPRITE m_hSprite2;
	HANDLE_SPRITE m_hBeam;
	wrect_t *m_prc1;
	wrect_t *m_prc2;
	wrect_t *m_prcBeam;
	float m_flBat;
	int m_iBat;
	int m_fOn;
	float m_fFade;
	int m_iWidth;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	int MsgFunc_Flashlight(const char *, int, void *);
	int MsgFunc_FlashBat(const char *, int, void *);
};

class CHudNightVision : public CHudBase
{
public:
	int m_fOn;

private:
	int m_iAlpha;
	int m_iScopeTextureID;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	int MsgFunc_NVGToggle(const char *, int, void *);
	void UserCmd_NVGAdjustUp( void );
	void UserCmd_NVGAdjustDown( void );
	~CHudNightVision( void );
};

class CHudSniperScope : public CHudBase
{
	int m_iScopeTextureID;
	int m_iScopeNWTextureID;
	int m_iScopeNETextureID;
	int m_iScopeSWTextureID;
	int m_iScopeSETextureID;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	virtual void Reset( void );
	~CHudSniperScope( void );
};

struct message_parms_t
{
	client_textmessage_t *pMessage;
	float time;
	int x;
	int y;
	int totalWidth;
	int totalHeight;
	int width;
	int lines;
	int lineLength;
	int length;
	int r;
	int g;
	int b;
	int text;
	int fadeBlend;
	float charTime;
	float fadeTime;
};

class CHudTextMessage : public CHudBase
{
public:
	virtual int Init( void );
	static char *LocaliseTextString(const char *, char *, int);
	static char *BufferedLocaliseTextString(const char *);
	char *LookupString(const char *, int *);
	int MsgFunc_TextMsg(const char *, int, void *);
};

class CHudMessage : public CHudBase
{
public:
	enum
	{
		MESSAGE_ARG_LEN = 64,
		MAX_MESSAGE_ARGS = 4,
	};

private:
	typedef struct
	{
		client_textmessage_t *pMessage;
		unsigned int font;
		wchar_t args[4][64];
		int numArgs;
	} client_message_t;

	client_message_t m_pMessages[16];
	float m_startTime[16];
	message_parms_t m_parms;
	float m_gameTitleTime;
	client_textmessage_t *m_pGameTitle;
	int m_HUD_title_life;
	int m_HUD_title_half;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual int Draw(float);
	int MsgFunc_HudText(const char *, int, void *);
	int MsgFunc_HudTextPro(const char *, int, void *);
	int MsgFunc_GameTitle(const char *, int, void *);
	int MsgFunc_HudTextArgs(const char *, int, void *);
	float FadeBlend(float, float, float, float);
	int XPosition(float, int, int);
	int YPosition(float, int);
	void MessageAdd(client_textmessage_t *);
	virtual void Reset( void );

private:
	int MessageAdd(const char *, float, int, unsigned int);
	void MessageDrawScan(client_message_t *, float, unsigned int);
	void MessageScanStart( void );
	void MessageScanNextChar(unsigned int);
};

class CHudStatusIcons : public CHudBase
{
public:
	enum
	{
		MAX_ICONSPRITENAME_LENGTH = 24,
		MAX_ICONSPRITES = 4,
	};

private:
	int m_iCrossWidth;
	int m_bFlashOn;
	float m_tmNextFlash;
	typedef struct
	{
		char szSpriteName[24];
		HANDLE_SPRITE spr;
		wrect_t rc;
		unsigned char r;
		unsigned char g;
		unsigned char b;
		int bFlash;
	} icon_sprite_t;

	icon_sprite_t m_IconList[4];

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual void Reset( void );
	virtual int Draw(float);
	int MsgFunc_StatusIcon(const char *, int, void *);
	void EnableIcon(char *, unsigned char, unsigned char, unsigned char, bool);
	void DisableIcon(char *);
	bool InBuyZone( void ) const;
};

class CHudVGUI2Print : public CHudBase
{
	vgui2::HFont m_hudfont;
	float m_flVGUI2StringTime;
	wchar_t m_wCharBuf[512];
	float m_fR;
	float m_fG;
	float m_fB;
	int m_iX;
	int m_iY;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	int DrawVGUI2String(char *, int, int, float, float, float);
	int DrawVGUI2StringReverse(char *, int, int, float, float, float);
	int DrawVGUI2String(wchar_t *, int, int, float, float, float);
	int DrawVGUI2StringReverse(wchar_t *, int, int, float, float, float);
	void VGUI2HudPrintArgs(char *, char *, char *, char *, char *, int, int, float, float, float);
	void VGUI2HudPrint(char *, int, int, float, float, float);
	void VGUI2LocalizeArg(char *, wchar_t *, int);
	int GetHudFontHeight( void );
	void GetStringSize(const wchar_t *, int *, int *);
	virtual int Draw(float);
};

class CHudAccountBalance : public CHudBase
{
public:
	int m_iAccount;

private:
	int m_HUD_dollar;
	int m_HUD_minus;
	int m_HUD_plus;
	int m_iAccountDelta;
	float m_fFade;
	float m_fFadeFast;
	int m_bShowDelta;
	int m_iBlinkCount;
	float m_fBlinkTime;

public:
	virtual int Init( void );
	virtual int VidInit( void );
	virtual void Reset( void );
	virtual int Draw(float);
	int MsgFunc_Money(const char *, int, void *);
	int MsgFunc_BlinkAcct(const char *, int, void *);
	int GetBalance( void );
};

class CHud
{
	HUDLIST *m_pHudList;
	HANDLE_SPRITE m_hsprLogo;
	int m_iLogo;
	client_sprite_t *m_pSpriteList;
	int m_iSpriteCount;
	int m_iSpriteCountAllRes;
	float m_flMouseSensitivity;
	int m_iConcussionEffect;

public:
	HANDLE_SPRITE m_hsprCursor;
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
	int m_PlayerFOV[64];
	int m_iFontHeight;
	int m_iFontEngineHeight;
	cvar_s *default_fov;

private:
	HANDLE_SPRITE *m_rghSprites;
	wrect_t *m_rgrcRects;
	char *m_rgszSpriteNames;

public:
	CHudAmmo m_Ammo;
	CHudHealth m_Health;
	CHudSpectator m_Spectator;
	CHudGeiger m_Geiger;
	CHudBattery m_Battery;
	CHudTrain m_Train;
	CHudFlashlight m_Flash;
	CHudMessage m_Message;
	CHudStatusBar m_StatusBar;
	CHudDeathNotice m_DeathNotice;
	CHudSayText m_SayText;
	CHudMenu m_Menu;
	CHudAmmoSecondary m_AmmoSecondary;
	CHudTextMessage m_TextMessage;
	CHudStatusIcons m_StatusIcons;
	CHudAccountBalance m_accountBalance;
	CHudRoundTimer m_roundTimer;
	CHudProgressBar m_progressBar;
	CHudNightVision m_NightVision;
	CHudCareerTaskTimer m_careerTaskTimer;
	CHudScenarioStatus m_scenarioStatus;
	CHudSniperScope m_sniperScope;
	CHudVGUI2Print m_VGUI2Print;
	SCREENINFO_s m_scrinfo;
	int m_iWeaponBits;
	bool m_fPlayerDead;
	int m_iIntermission;
	int m_HUD_number_0;
	float m_flCheatCheckTime;
	float m_flExpensiveCheckTime;
	bool m_bRenderGunSmoke;
	float m_fGLTEXSORT;
	float m_flGLZMAX;
	bool m_bSoftwaremode;
	bool m_bShowTimer;
	bool m_autoBuyStringSent;
	bool m_rebuyStringSent;

private:
	std::vector<int> m_botVoiceEntities;

public:
	int DrawHudNumber(int, int, int, int, int, int);
	int DrawHudNumber(int, int, int, int, int, int, int);
	int DrawHudString(int, int, int, const char *, int, int, int);
	int DrawHudStringReverse(int, int, int, const char *, int, int, int);
	int DrawHudNumberString(int, int, int, int, int, int, int);
	int GetNumWidth(int, int);
	void VGUI2HudPrint(char *, int, int, int, int, int);
	int IsGame(const char *);
	HANDLE_SPRITE GetSprite( int index ) { return index < 0 ? 0 : m_rghSprites[index]; }
	wrect_t &GetSpriteRect( int index ) { return m_rgrcRects[index]; }
	int GetSpriteWidth( int index ) { return m_rgrcRects[index].right - m_rgrcRects[index].left; }
	int GetSpriteHeight( int index ) { return m_rgrcRects[index].bottom - m_rgrcRects[index].top; }
	int GetSpriteIndex(const char *);
	void Init( void );
	void VidInit( void );
	void Think( void );
	int Redraw(float, int);
	int UpdateClientData(client_data_t *, float);
	CHud( void );
	~CHud( void );
	int MsgFunc_Damage(const char *, int, void *);
	int MsgFunc_GameMode(const char *, int, void *);
	int MsgFunc_Logo(const char *, int, void *);
	int MsgFunc_ResetHUD(const char *, int, void *);
	void MsgFunc_InitHUD(const char *, int, void *);
	void MsgFunc_ViewMode(const char *, int, void *);
	int MsgFunc_SetFOV(const char *, int, void *);
	int MsgFunc_HLTV(const char *, int, void *);
	int MsgFunc_SpecHealth(const char *, int, void *);
	int MsgFunc_Concuss(const char *, int, void *);
	int MsgFunc_ReloadSound(const char *, int, void *);
	void MsgFunc_BombDrop(const char *, int, void *);
	void MsgFunc_BombPickup(const char *, int, void *);
	void MsgFunc_ADStop(const char *, int, void *);
	void MsgFunc_HostagePos(const char *, int, void *);
	void MsgFunc_HostageK(const char *, int, void *);
	int MsgFunc_SpecHealth2(const char *, int, void *);
	int MsgFunc_Brass(const char *, int, void *);
	void MsgFunc_Fog(const char *, int, void *);
	void MsgFunc_ShowTimer(const char *, int, void *);
	void AddHudElem(CHudBase *);
	float GetSensitivity( void );
	void AutoBuy( void );
	void SendAutoBuyString( void );
	void Rebuy( void );
	void SendRebuyString( void );
	void RunCredits( void );
	int MsgFunc_BotVoice(const char *, int, void *);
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

#endif // CSTRIKE_CLIENT_HUD_H
