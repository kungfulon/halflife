#ifndef VGUI_TEAMFORTRESSVIEWPORT_H
#define VGUI_TEAMFORTRESSVIEWPORT_H

#include "game_controls/iviewport.h"
#include "game_controls/iviewportmsgs.h"
#include "iclientvgui.h"
#include "game_controls/ispectatorinterface.h"
#include "game_controls/iscoreboardinterface.h"
#include "game_controls/vguitextwindow.h"
#include "game_controls/utlqueue.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"

class CClientMOTD;
class CTeamMenu;
class CClassMenu;
class CCommandMenu;
class TutorWindowManager;
class CSpectatorGUI;
class CClientScoreBoardDialog;

class TeamFortressViewport : public IViewPort, public IClientVGUI, public IViewPortMsgs
{
protected:
	char *m_sTeamNames[5];
	CClientMOTD *m_pMOTD;
	ISpectatorInterface *m_pSpectatorGUI;
	IScoreBoardInterface *m_pClientScoreBoard;
	CTeamMenu *m_pTeamMenu;
	CClassMenu *m_pClassMenu;
	CCommandMenu *m_pCommandMenu;
	CVGUITextWindow *m_pMapBriefing;
	CVGUITextWindow *m_pClassHelp;
	TutorWindowManager *m_pTutorWindowManager;

public:
	class CSpecHelpWindow : public CVGUITextWindow
	{
		ISpectatorInterface *m_SpecGUI;
	public:
		CSpecHelpWindow( vgui2::Panel *parent, ISpectatorInterface *spectator ) : CVGUITextWindow( parent )
		{
			m_SpecGUI = spectator;
		}
		void SetSpectatorInterface( ISpectatorInterface *spectator ) { m_SpecGUI = spectator; }

	private:
		virtual void OnClose()
		{
			m_SpecGUI->Activate();
			gViewPortInterface->HideBackGround();
			CVGUITextWindow::OnClose();
		}
	};

	CSpecHelpWindow *m_pSpecHelp;

protected:
	class CBackGroundPanel : public vgui2::Frame
	{
	public:
		CBackGroundPanel( vgui2::Panel *parent ) : vgui2::Frame( parent, "ViewPortBackGround", true, false )
		{
			SetScheme( "ClientScheme" );
			SetTitleBarVisible( false );
			SetMoveable( false );
			SetSizeable( false );
			SetProportional( true );
		}

	protected:
		virtual void ApplySchemeSettings( vgui2::IScheme *pScheme )
		{
			vgui2::Frame::ApplySchemeSettings( pScheme );
			SetBgColor( pScheme->GetColor( "ViewportBG", Color( 0, 0, 0, 0 ) ) );
		}

	private:
		virtual void PerformLayout()
		{
			int w, h;
			vgui2::surface()->GetScreenSize( w, h );
			SetBounds( 0, 0, w, h );
			vgui2::Frame::PerformLayout();
		}

		virtual void OnMousePressed( vgui2::MouseCode ) {}
		virtual vgui2::VPANEL IsWithinTraverse( int, int, bool ) { return 0; }
	};

	CBackGroundPanel *m_pBackGround;

private:
	bool m_bInitialized;
	CreateInterfaceFn m_FactoryList[5];
	CSpectatorGUI *m_pPrivateSpectatorGUI;
	CClientScoreBoardDialog *m_pPrivateClientScoreBoard;
	CUtlQueue<int> m_PendingDialogs;
	char m_szServerName[32];
	char m_szMOTD[1536];
	int m_iNumTeams;
	int m_iGotAllMOTD;
	int m_iAllowSpectators;
	char m_sMapName[64];
	int m_iValidClasses[5];
	bool m_bIsFeigning;
	int m_iIsSettingDetpack;
	int m_iBuildState;
	int m_iRandomPC;
	float m_flScoreBoardLastUpdated;
	int m_iCurrentTeamNumber;
	int m_iUser1;
	int m_iUser2;
	VGuiLibraryInterface_t *m_pClientDllInterface;

public:
	TeamFortressViewport( void );
	virtual ~TeamFortressViewport( void );
	virtual void Initialize(CreateInterfaceFn *, int);
	virtual void Start( void );
	virtual void Shutdown( void );
	virtual void SetParent(vgui2::VPANEL);
	virtual bool UseVGUI1( void ) { return false; }
	virtual void HideScoreBoard( void );
	virtual void HideAllVGUIMenu( void );
	virtual void ActivateClientUI( void );
	virtual void HideClientUI( void );
	virtual void UpdateScoreBoard( void );
	virtual bool AllowedToPrintText( void );
	virtual void GetAllPlayersInfo( void );
	virtual void DeathMsg(int, int);
	virtual void ShowScoreBoard( void );
	virtual bool CanShowScoreBoard( void );
	virtual bool IsScoreBoardVisible( void );
	virtual void UpdateSpectatorPanel( void );
	virtual int KeyInput(int, int, const char *);
	virtual int GetAllowSpectators( void ) { return m_iAllowSpectators; }
	virtual void OnLevelChange( void );
	virtual void InputPlayerSpecial( void );
	virtual void ShowVGUIMenu(int);
	virtual void HideVGUIMenu(int);
	virtual void ShowSpectatorGUI( void );
	virtual void ShowSpectatorGUIBar( void );
	virtual void HideSpectatorGUI( void );
	virtual void DeactivateSpectatorGUI( void );
	virtual void SetSpectatorBanner(const char *);
	virtual bool IsSpectatorGUIVisible( void );
	virtual bool IsSpectatorBarVisible( void );
	virtual void ShowTutorTextWindow(const wchar_t *, int, int, int);
	virtual void ShowTutorLine(int, int);
	virtual void ShowTutorState(const wchar_t *);
	virtual void CloseTutorTextWindow( void );
	virtual bool IsTutorTextWindowOpen( void ) const;
	virtual void SpectatorGUIEnableInsetView(int);
	virtual void ShowCommandMenu( void );
	virtual void UpdateCommandMenu( void );
	virtual void HideCommandMenu( void );
	virtual int IsCommandMenuVisible( void );
	virtual int GetValidClasses( int iTeam ) { return m_iValidClasses[iTeam]; }
	virtual int GetNumberOfTeams( void ) { return m_iNumTeams; }
	virtual void SetNumberOfTeams( int num ) { m_iNumTeams = num; }
	virtual bool GetIsFeigning( void ) { return m_bIsFeigning; }
	virtual int GetIsSettingDetpack( void ) { return m_iIsSettingDetpack; }
	virtual int GetBuildState( void ) { return m_iBuildState; }
	virtual int IsRandomPC( void ) { return m_iRandomPC; }
	virtual char *GetTeamName( int iTeam ) { return m_sTeamNames[iTeam]; }
	virtual int GetCurrentMenuID( void ) { return m_PendingDialogs.Count() ? m_PendingDialogs.Head() : -1; }
	virtual const char *GetMapName( void );
	virtual const char *GetServerName( void ) { return m_szServerName; }
	virtual int MsgFunc_ValClass(const char *, int, void *);
	virtual int MsgFunc_TeamNames(const char *, int, void *);
	virtual int MsgFunc_Feign(const char *, int, void *);
	virtual int MsgFunc_Detpack(const char *, int, void *);
	virtual int MsgFunc_VGUIMenu(const char *, int, void *);
	virtual int MsgFunc_TutorText(const char *, int, void *);
	virtual int MsgFunc_TutorLine(const char *, int, void *);
	virtual int MsgFunc_TutorState(const char *, int, void *);
	virtual int MsgFunc_TutorClose(const char *, int, void *);
	virtual int MsgFunc_MOTD(const char *, int, void *);
	virtual int MsgFunc_BuildSt(const char *, int, void *);
	virtual int MsgFunc_RandomPC(const char *, int, void *);
	virtual int MsgFunc_ServerName(const char *, int, void *);
	virtual int MsgFunc_ScoreInfo(const char *, int, void *);
	virtual int MsgFunc_TeamScore(const char *, int, void *);
	virtual int MsgFunc_TeamInfo(const char *, int, void *);
	virtual int MsgFunc_Spectator(const char *, int, void *);
	virtual int MsgFunc_AllowSpec(const char *, int, void *);
	virtual int MsgFunc_SpecFade(const char *, int, void *);
	virtual int MsgFunc_ResetFade(const char *, int, void *);
	virtual int GetViewPortScheme( void ) { return m_pBackGround->GetScheme(); }
	virtual vgui2::VPANEL GetViewPortPanel( void ) { return m_pBackGround->GetVParent(); }
	virtual void HideBackGround( void ) { m_pBackGround->SetVisible( false ); }
	virtual void ChatInputPosition(int *, int *);
	virtual int GetSpectatorBottomBarHeight( void ) { return m_pSpectatorGUI->GetBottomBarHeight(); }
	virtual int GetSpectatorTopBarHeight( void ) { return m_pSpectatorGUI->GetTopBarHeight(); }
	virtual bool SlotInput(int);
	virtual VGuiLibraryInterface_t *GetClientDllInterface( void );
	virtual void SetClientDllInterface(VGuiLibraryInterface_t *);
	virtual VGuiLibraryTeamInfo_t GetPlayerTeamInfo( int playerIndex ) { return m_pClientScoreBoard->GetPlayerTeamInfo( playerIndex ); }
	virtual void MakeSafeName(const char *, char *, int);

protected:
	virtual bool IsVGUIMenuActive(int);
	virtual bool IsAnyVGUIMenuActive( void ) { return m_pBackGround->IsVisible(); }
	virtual void DisplayVGUIMenu(int);
	virtual void OnTick( void );
};

#endif // VGUI_TEAMFORTRESSVIEWPORT_H
