#ifndef GAMEUI_TASKBAR_H
#define GAMEUI_TASKBAR_H
#ifdef _WIN32
#pragma once
#endif

#include "GameUI/ICareerUI.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/PHandle.h"
#include "UtlVector.h"

class CBackgroundMenuButton;
class CConsoleButton;
class CGameMenu;
class CTaskButton;

enum LogoBlip_t
{
	E_LOGO_BLIP_BOTH = 0,
	E_LOGO_BLIP_JUST_LOGO = 1,
	E_LOGO_BLIP_JUST_BG = 2,
	E_LOGO_BLIP_STAGGER = 3,
	E_LOGO_BLIP_BOTH_SHOW_BLIP_LOGO_ONLY = 4,
};

class CTaskbar : public vgui2::EditablePanel
{
public:
	class CTaskbar_RegisterMap
	{
	public:
		CTaskbar_RegisterMap(  );
	};
private:
	class PanelMessageFunc_OnActivateModule
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_OnActivateModule(  );
	};
	class PanelMessageFunc_ActivateGameUI
	{
	public:
		static void InitVar(  );
		PanelMessageFunc_ActivateGameUI(  );
	};
public:
	CTaskbar_RegisterMap m_RegisterClass;
private:
	PanelMessageFunc_OnActivateModule m_OnActivateModule_register;
	PanelMessageFunc_ActivateGameUI m_ActivateGameUI_register;
	CBackgroundMenuButton * m_pGameMenuButton;
	CBackgroundMenuButton * m_pPlatformMenuButton;
	CConsoleButton * m_pConsoleButton;
	int m_nLogoImageXMin;
	int m_nLogoImageXMax;
	int m_nLogoImageXGoal;
	float m_flPrevFrameTime;
	float m_flTimeLogoNewGoal;
	float m_flTimeLogoNewGoalMin;
	float m_flTimeLogoNewGoalMax;
	float m_flTimeUntilLogoBlipMin;
	float m_flTimeUntilLogoBlipMax;
	float m_flTimeLogoBlip;
	int m_nLogoBlipType;
	int m_nLogoImageY;
	float m_fLogoImageX;
	float m_fLogoSpeedMin;
	float m_fLogoSpeedMax;
	float m_fLogoSpeed;
	int m_nLogoBGOffsetX;
	int m_nLogoBGOffsetY;
	bool m_bUseAnimatedLogo;
	LogoBlip_t m_nNextLogoBlipType;
	vgui2::DHANDLE<vgui2::ImagePanel> m_hLogoImage;
	vgui2::DHANDLE<vgui2::ImagePanel> m_hLogoImageBlip;
	vgui2::DHANDLE<vgui2::ImagePanel> m_hLogoImageBlip2;
	static const int NUM_LOGO_BG_SLICES = 4;
	vgui2::DHANDLE<vgui2::ImagePanel> m_hLogoBackgroundImages[4];
	int m_nLogoBackgroundImageOffsets[4];
	vgui2::DHANDLE<vgui2::ImagePanel> m_hLogoBackgroundBlipImages[4];
	int m_nLogoBackgroundBlipImageOffsets[4];
	CGameMenu * m_pPlatformMenu;
	CGameMenu * m_pGameMenu;
	bool m_bShowPlatformMenu;
	bool m_bPlatformMenuInitialized;
	int m_iGameMenuInset;
	vgui2::DHANDLE<vgui2::Frame> m_hNewGameDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hLoadGameDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hSaveGameDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hOptionsDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hCreateMultiplayerGameDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hDemoPlayerDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hChangeGameDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hPlayerListDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hCareerProfileDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hCareerDifficultyDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hCareerMapDialog;
	vgui2::DHANDLE<vgui2::Frame> m_hCareerBotDialog;
	CUtlVector<CTaskButton*> g_Tasks;
	bool m_bIsInGame;
	float m_flTimeTransitionedBetweenInGame;
public:
	static void AddToMap( const char * arg1, vgui2::MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
	static void ChainToMap()
	{
		static bool chained = false;
		if ( !chained )
		{
			chained = true;
			vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CTaskbar" );
			map->pfnClassName = GetPanelClassName;
			if ( map ) map->baseMap = vgui2::FindOrAddPanelMessageMap( "vgui::EditablePanel" );
		}
	}
	virtual vgui2::PanelMessageMap *GetMessageMap()
	{
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( "CTaskbar" );
		return s_pMap;
	}
	static const char * GetPanelClassName(  );
	static const char * GetPanelBaseClassName(  );
	CTaskbar( vgui2::Panel * arg1, const char * arg2 );
	virtual ~CTaskbar(  );
	void RunFrame(  );
	void SetTitle( vgui2::VPANEL arg1, const wchar_t * arg2 );
	void AddTask( vgui2::VPANEL arg1 );
	void OnGameUIActivated(  );
	void OnHide(  );
	void OnOpenNewGameDialog(  );
	void OnOpenLoadGameDialog(  );
	void OnOpenSaveGameDialog(  );
	void OnOpenOptionsDialog(  );
	void OnOpenServerBrowser(  );
	void OnOpenDemoDialog(  );
	void OnOpenCreateMultiplayerGameDialog(  );
	void OnOpenQuitConfirmationDialog(  );
	void OnOpenChangeGameDialog(  );
	void OnOpenPlayerListDialog(  );
	void OnOpenNewCareerNameDialog(  );
	void OnOpenCareerMapDialog( bool arg1 );
	void OnOpenCareerBotDialog(  );
	void OnOpenCreateCareerGameDialog(  );
	vgui2::Frame * OnOpenResumeCareerGameDialog( CareerDifficultyType arg1 );
	void PositionDialog( vgui2::PHandle arg1 );
	void OnOpenCareerProfileFrame(  );
private:
	void CreatePlatformMenu(  );
	void CreateGameMenu(  );
	void UpdateGameMenus(  );
	void UpdateTaskButtons(  );
	CGameMenu * RecursiveLoadGameMenu( KeyValues * arg1 );
	CTaskButton * FindTask( vgui2::VPANEL arg1 );
	virtual void OnCommand( const char * arg1 );
	virtual void PerformLayout(  );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	virtual void OnActivateModule( int arg1 );
	virtual void ActivateGameUI(  );
};

extern CTaskbar *g_pTaskbar;

inline void CTaskbar::AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( "CTaskbar" );
	vgui2::MessageMapItem_t entry;
	entry.name = scriptname;
	entry.func = function;
	entry.numParams = paramCount;
	entry.firstParamType = (vgui2::DataType_t)p1type;
	entry.firstParamName = p1name;
	entry.secondParamType = (vgui2::DataType_t)p2type;
	entry.secondParamName = p2name;
	entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
	map->entries.AddToTail( entry );
}

inline const char *CTaskbar::GetPanelClassName() { return "CTaskbar"; }

inline const char *CTaskbar::GetPanelBaseClassName() { return "vgui::EditablePanel"; }

inline CTaskbar::CTaskbar_RegisterMap::CTaskbar_RegisterMap() { CTaskbar::ChainToMap(); }

inline void CTaskbar::PanelMessageFunc_OnActivateModule::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CTaskbar::AddToMap( "ActivateModule", (vgui2::MessageFunc_t)&CTaskbar::OnActivateModule,
			1, vgui2::DATATYPE_INT, "moduleIndex", vgui2::DATATYPE_VOID, NULL );
	}
}

inline CTaskbar::PanelMessageFunc_OnActivateModule::PanelMessageFunc_OnActivateModule() { InitVar(); }

inline void CTaskbar::PanelMessageFunc_ActivateGameUI::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		CTaskbar::AddToMap( "ActivateGameUI", (vgui2::MessageFunc_t)&CTaskbar::ActivateGameUI,
			0, vgui2::DATATYPE_VOID, NULL, vgui2::DATATYPE_VOID, NULL );
	}
}

inline CTaskbar::PanelMessageFunc_ActivateGameUI::PanelMessageFunc_ActivateGameUI() { InitVar(); }

#endif // GAMEUI_TASKBAR_H
