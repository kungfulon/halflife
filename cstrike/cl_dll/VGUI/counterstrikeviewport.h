#ifndef COUNTERSTRIKEVIEWPORT_H
#define COUNTERSTRIKEVIEWPORT_H

#include "game_controls/vgui_TeamFortressViewport.h"
#include "icstrikeviewport.h"
#include "icstrikeviewportmsgs.h"

namespace vgui2 { class CBitmapImagePanel; class Label; }
class CCSTeamMenu;
class CCSClassMenu;
class CBuyMenu;
class CCSSpectatorGUI;
class CCSClientScoreBoardDialog;
class CCSCareerRoundEndMenu;
class CCSCareerMatchEndMenu;
class CCSCreditsMenu;
class CBuyPresetEditMainMenu;
class CBuyPresetEditMenu;
class CCSProgressBar;

class CounterStrikeViewport : public TeamFortressViewport, public ICSViewPort, public ICSViewPortMsgs
{
	class CCSBackGroundPanel : public TeamFortressViewport::CBackGroundPanel
	{
	protected:
		vgui2::CBitmapImagePanel *m_pTopLeftPanel;
		vgui2::CBitmapImagePanel *m_pTopRightPanel;
		vgui2::CBitmapImagePanel *m_pBottomLeftPanel;
		vgui2::CBitmapImagePanel *m_pBottomRightPanel;
		vgui2::Label *m_pTitleLabel;
		vgui2::Panel *m_pGapPanel;
		vgui2::CBitmapImagePanel *m_pExclamationPanel;
		Color m_bgColor;
		Color m_titleColor;
		Color m_borderColor;
		int m_offsetX;
		int m_offsetY;

	public:
		CCSBackGroundPanel(vgui2::Panel *);
		virtual ~CCSBackGroundPanel( void );
		virtual void ApplySchemeSettings(vgui2::IScheme *);
		virtual void PaintBackground( void );
		virtual void Activate( void );
		virtual void PerformLayout( void );
		virtual void SetTitleText(const char *);
		void GetOffset( int &x, int &y ) { x = m_offsetX; y = m_offsetY; }
	};

	CCSBackGroundPanel *m_pCSBackGround;
	CCSTeamMenu *m_pTeamMenu;
	CCSClassMenu *m_pClassMenu;
	CBuyMenu *m_pBuyMenu;
	CCSSpectatorGUI *m_pPrivateSpectatorGUI;
	CCSClientScoreBoardDialog *m_pPrivateCSClientScoreBoard;
	CCSCareerRoundEndMenu *m_pCareerRoundEndMenu;
	CCSCareerMatchEndMenu *m_pCareerMatchEndMenu;
	CCSCreditsMenu *m_pCreditsMenu;
	CBuyPresetEditMainMenu *m_pBuyPresetMainMenu;
	CBuyPresetEditMenu *m_pBuyPresetEditMenu;
	CCSProgressBar *m_pProgressBar;
	int m_iForceCamera;
	int m_iForceChaseCam;
	int m_iFadeToBlack;
	bool m_bOldStyleMenus;
	bool m_inClientUI;
	bool m_bCenteredPersistentWindows;

public:
	CounterStrikeViewport( void );
	virtual ~CounterStrikeViewport( void );
	virtual void Initialize(CreateInterfaceFn *, int);
	virtual void Start( void );
	virtual void Shutdown( void );
	virtual void SetParent(vgui2::VPANEL);
	virtual void HideAllVGUIMenu( void );
	virtual int KeyInput(int, int, const char *);
	virtual void HideVGUIMenu(int);
	virtual void OnLevelChange( void );
	virtual int GetForceCamera( void );
	virtual int MsgFunc_ForceCam(const char *, int, void *);
	virtual void UpdateSpectatorPanel( void );
	virtual int MsgFunc_TeamInfo(const char *, int, void *);
	virtual int MsgFunc_ScoreInfo(const char *, int, void *);
	virtual int MsgFunc_TeamScore(const char *, int, void *);
	virtual int MsgFunc_Location(const char *, int, void *);
	virtual void ActivateClientUI( void );
	virtual void HideClientUI( void );
	virtual void UpdateBuyPresets( void );
	virtual void UpdateScheme( void );
	virtual bool IsProgressBarVisible( void );
	virtual void StartProgressBar(const char *, int, int, bool);
	virtual void UpdateProgressBar(const char *, int);
	virtual void StopProgressBar( void );

private:
	virtual bool IsAnyVGUIMenuActive( void );
	virtual bool IsVGUIMenuActive(int);
	virtual void DisplayVGUIMenu(int);
	virtual void OnTick( void );
	void CenterWindow(vgui2::Frame *);
};

#endif // COUNTERSTRIKEVIEWPORT_H
