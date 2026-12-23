#ifndef IVIEWPORT_H
#define IVIEWPORT_H
#pragma once

#define MENU_TEAM                   2
#define MENU_CLASS                  3
#define MENU_MAPBRIEFING            4
#define MENU_INTRO                  5
#define MENU_CLASSHELP              6
#define MENU_CLASSHELP2             7
#define MENU_REPEATHELP             8
#define MENU_SPECHELP               9

namespace vgui2 { class Panel; }

class IViewPort
{
public:
	virtual void UpdateScoreBoard() = 0;
	virtual bool AllowedToPrintText() = 0;
	virtual void GetAllPlayersInfo() = 0;
	virtual void DeathMsg(int, int) = 0;
	virtual void ShowScoreBoard() = 0;
	virtual void HideAllVGUIMenu() = 0;
	virtual void UpdateSpectatorPanel() = 0;
	virtual bool IsScoreBoardVisible() = 0;
	virtual void HideScoreBoard() = 0;
	virtual int KeyInput(int, int, const char *) = 0;
	virtual void ShowVGUIMenu(int) = 0;
	virtual void ShowSpectatorGUI() = 0;
	virtual void ShowSpectatorGUIBar() = 0;
	virtual void HideSpectatorGUI() = 0;
	virtual void DeactivateSpectatorGUI() = 0;
	virtual bool IsSpectatorGUIVisible() = 0;
	virtual bool IsSpectatorBarVisible() = 0;
	virtual int MsgFunc_ResetFade(const char *, int, void *) = 0;
	virtual void SetSpectatorBanner(const char *) = 0;
	virtual void SpectatorGUIEnableInsetView(int) = 0;
	virtual void ShowCommandMenu() = 0;
	virtual void HideCommandMenu() = 0;
	virtual int IsCommandMenuVisible() = 0;
	virtual const char *GetServerName() = 0;
	virtual void InputPlayerSpecial() = 0;
	virtual int GetValidClasses(int) = 0;
	virtual void OnTick() = 0;
	virtual int GetViewPortScheme() = 0;
	virtual vgui2::Panel *GetViewPortPanel() = 0;
	virtual int GetAllowSpectators() = 0;
	virtual void OnLevelChange() = 0;
	virtual void HideBackGround() = 0;
	virtual void ChatInputPosition(int *, int *) = 0;
	virtual int GetSpectatorBottomBarHeight() = 0;
	virtual int GetSpectatorTopBarHeight() = 0;
};

extern IViewPort *gViewPortInterface;

#endif // IVIEWPORT_H
