#ifndef IVGUICLIENTDLL_H
#define IVGUICLIENTDLL_H

#include "vgui/VGUI.h"

typedef struct
{
	const char *name;
	int ping;
	int packetloss;
	bool thisplayer;
	const char *teamname;
	int teamnumber;
	int frags;
	int deaths;
	int playerclass;
	int health;
	bool dead;
	uint64 m_nSteamID;
} VGuiLibraryPlayer_t;

typedef struct
{
	const char *name;
	int frags;
	int deaths;
	int ping;
	int players;
	int packetloss;
	int teamnumber;
} VGuiLibraryTeamInfo_t;

typedef int (*ININTERMISSION)();
typedef void (*SPECTATOR_FINDNEXTPLAYER)(bool);
typedef void (*SPECTATOR_FINDPLAYER)(const char *);
typedef int (*SPECTATOR_PIPINSETOFF)();
typedef void (*SPECTATOR_INSETVALUES)(int &, int &, int &, int &);
typedef void (*SPECTATOR_CHECKSETTINGS)();
typedef int (*SPECTATOR_NUMBER)();
typedef bool (*SPECTATOR_ISSPECTATEONLY)();
typedef float (*HUDTIME)();
typedef void (*MESSAGE_ADD)(void *);
typedef void (*MESSAGE_HUD)(const char *, int, void *);
typedef int (*TEAMPLAY)();
typedef void (*CLIENTCMD)(const char *);
typedef int (*TEAMNUMBER)();
typedef const char *(*GETLEVELNAME)();
typedef char *(*COMPARSEFILE)(char *, char *);
typedef void *(*COMLOADFILE)(char *, int, int *);
typedef void (*COMFREEFILE)(void *);
typedef void (*COMFILEBASE)(char *, char *);
typedef void (*CONDPRINTF)(char *, ...);
typedef VGuiLibraryPlayer_t (*GETPLAYERINFO)(int);
typedef int (*GETMAXPLAYERS)();
typedef bool (*SPECTATOR_ISSPECTATING)();
typedef int (*SPECTATOR_SPECTATORMODE)();
typedef int (*SPECTATOR_SPECTATORTARGET)();
typedef int (*GETLOCALPLAYERINDEX)();
typedef void (*VOICESTOPSQUELCH)();
typedef bool (*DEMOPLAYBACK)();
typedef float (*CVARGETFLOAT)(const char *);

typedef struct
{
	ININTERMISSION InIntermission;
	SPECTATOR_FINDNEXTPLAYER FindNextPlayer;
	SPECTATOR_FINDPLAYER FindPlayer;
	SPECTATOR_PIPINSETOFF PipInsetOff;
	SPECTATOR_INSETVALUES InsetValues;
	SPECTATOR_CHECKSETTINGS CheckSettings;
	SPECTATOR_NUMBER SpectatorNumber;
	SPECTATOR_ISSPECTATING IsSpectator;
	SPECTATOR_SPECTATORMODE SpectatorMode;
	SPECTATOR_SPECTATORTARGET SpectatorTarget;
	SPECTATOR_ISSPECTATEONLY IsSpectateOnly;
	HUDTIME HudTime;
	MESSAGE_ADD MessageAdd;
	MESSAGE_HUD MessageHud;
	TEAMPLAY TeamPlay;
	CLIENTCMD ClientCmd;
	TEAMNUMBER TeamNumber;
	GETLEVELNAME GetLevelName;
	GETLOCALPLAYERINDEX GetLocalPlayerIndex;
	COMPARSEFILE COM_ParseFile;
	COMLOADFILE COM_LoadFile;
	COMFREEFILE COM_FreeFile;
	COMFILEBASE COM_FileBase;
	CONDPRINTF Con_DPrintf;
	GETPLAYERINFO GetPlayerInfo;
	GETMAXPLAYERS GetMaxPlayers;
	VOICESTOPSQUELCH GameVoice_StopSquelchMode;
	DEMOPLAYBACK IsDemoPlayingBack;
	CVARGETFLOAT CvarGetFloat;
} VGuiLibraryInterface_t;

#endif // IVGUICLIENTDLL_H
