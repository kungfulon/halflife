#ifndef IVIEWPORT_H
#define IVIEWPORT_H

#include "cl_dll/IVGuiClientDll.h"

// Shared menu identifiers from tf_defs.h.
#define MENU_TEAM                   2
#define MENU_CLASS                  3
#define MENU_MAPBRIEFING            4
#define MENU_INTRO                  5
#define MENU_CLASSHELP              6
#define MENU_CLASSHELP2             7
#define MENU_REPEATHELP             8
#define MENU_SPECHELP               9

class IViewPort
{
public:
	virtual VGuiLibraryInterface_t *GetClientDllInterface( void ) = 0;
	virtual void SetClientDllInterface(VGuiLibraryInterface_t *) = 0;
	virtual void UpdateScoreBoard( void ) = 0;
	virtual bool AllowedToPrintText( void ) = 0;
	virtual void GetAllPlayersInfo( void ) = 0;
	virtual void DeathMsg(int, int) = 0;
	virtual void ShowScoreBoard( void ) = 0;
	virtual bool CanShowScoreBoard( void ) = 0;
	virtual void HideAllVGUIMenu( void ) = 0;
	virtual void UpdateSpectatorPanel( void ) = 0;
	virtual bool IsScoreBoardVisible( void ) = 0;
	virtual void HideScoreBoard( void ) = 0;
	virtual int KeyInput(int, int, const char *) = 0;
	virtual void ShowVGUIMenu(int) = 0;
	virtual void HideVGUIMenu(int) = 0;
	virtual void ShowTutorTextWindow(const wchar_t *, int, int, int) = 0;
	virtual void ShowTutorLine(int, int) = 0;
	virtual void ShowTutorState(const wchar_t *) = 0;
	virtual void CloseTutorTextWindow( void ) = 0;
	virtual bool IsTutorTextWindowOpen( void ) const = 0;
	virtual void ShowSpectatorGUI( void ) = 0;
	virtual void ShowSpectatorGUIBar( void ) = 0;
	virtual void HideSpectatorGUI( void ) = 0;
	virtual void DeactivateSpectatorGUI( void ) = 0;
	virtual bool IsSpectatorGUIVisible( void ) = 0;
	virtual bool IsSpectatorBarVisible( void ) = 0;
	virtual int MsgFunc_ResetFade(const char *, int, void *) = 0;
	virtual void SetSpectatorBanner(const char *) = 0;
	virtual void SpectatorGUIEnableInsetView(int) = 0;
	virtual void ShowCommandMenu( void ) = 0;
	virtual void UpdateCommandMenu( void ) = 0;
	virtual void HideCommandMenu( void ) = 0;
	virtual int IsCommandMenuVisible( void ) = 0;
	virtual int GetValidClasses(int) = 0;
	virtual int GetNumberOfTeams( void ) = 0;
	virtual bool GetIsFeigning( void ) = 0;
	virtual int GetIsSettingDetpack( void ) = 0;
	virtual int GetBuildState( void ) = 0;
	virtual int IsRandomPC( void ) = 0;
	virtual char *GetTeamName(int) = 0;
	virtual int GetCurrentMenuID( void ) = 0;
	virtual const char *GetMapName( void ) = 0;
	virtual const char *GetServerName( void ) = 0;
	virtual void InputPlayerSpecial( void ) = 0;
	virtual void OnTick( void ) = 0;
	virtual int GetViewPortScheme( void ) = 0;
	virtual vgui2::VPANEL GetViewPortPanel( void ) = 0;
	virtual int GetAllowSpectators( void ) = 0;
	virtual void OnLevelChange( void ) = 0;
	virtual void HideBackGround( void ) = 0;
	virtual void ChatInputPosition(int *, int *) = 0;
	virtual int GetSpectatorBottomBarHeight( void ) = 0;
	virtual int GetSpectatorTopBarHeight( void ) = 0;
	virtual bool SlotInput(int) = 0;
	virtual VGuiLibraryTeamInfo_t GetPlayerTeamInfo(int) = 0;
	virtual void MakeSafeName(const char *, char *, int) = 0;
};

extern IViewPort *gViewPortInterface;

#endif // IVIEWPORT_H
