#ifndef SPECTATORGUI_H
#define SPECTATORGUI_H

#include "game_controls/ispectatorinterface.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/PanelMessageMap.h"

#ifndef vgui
namespace vgui = vgui2;
#endif

class CBottomBar;
namespace vgui2 { class Label; class ImagePanel; }

class CSpectatorGUI : public vgui2::Frame, public ISpectatorInterface
{
public:
	DECLARE_CLASS_SIMPLE( CSpectatorGUI, vgui::Frame );

private:
	vgui2::Panel *m_pTopBar;
	CBottomBar *m_pBottomBar;
	vgui2::Panel *m_pBottomBarBlank;
	vgui2::Panel *m_pInsetBox;
	vgui2::ImagePanel *m_pBannerImage;
	vgui2::KeyCode m_iDuckKey;
	vgui2::Label *m_pPlayerLabel;
	vgui2::Label *m_pExtraInfoLabel;
	vgui2::Label *m_pTimerLabel;
	bool m_bHelpShown;
	bool m_bInsetVisible;

public:
	CSpectatorGUI(vgui2::Panel *);
	virtual ~CSpectatorGUI( void );
	virtual void Activate( void );
	virtual void ShowBottomBar( void );
	virtual void EnableInsetView(int);
	virtual void SetImage(const char *);
	virtual void Update(const char *, int, int, bool, int, const char *);
	virtual void UpdateSpectatorPlayerList( void );
	virtual void UpdateTimer( void );
	virtual void HideGUI( void );
	virtual void DeactivateGUI( void );
	virtual bool IsGUIVisible( void );
	virtual bool IsActiveGUIVisible( void );
	virtual bool IsVisible( void ) { return Frame::IsVisible(); }
	virtual void SetVisible( bool state ) { Frame::SetVisible( state ); }
	virtual void SetParent( vgui2::VPANEL parent ) { Frame::SetParent( parent ); }
	virtual int GetTopBarHeight( void ) { return m_pTopBar->GetTall(); }
	virtual int GetBottomBarHeight( void ) { return m_pBottomBarBlank->GetTall(); }
	virtual void OnThink( void );

protected:
	void SetLabelText(const char *, const char *);
	void SetLabelText(const char *, wchar_t *);
	void MoveLabelToFront(const char *);
	virtual bool CanSpectateTeam(int);
	virtual void GetPlayerLabelText(int, wchar_t *, int);
	virtual void GetPlayerLabelColor(int, Color &);

private:
	virtual void PerformLayout( void );
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void OnKeyCodePressed(vgui2::KeyCode);
	virtual void OnCommand(const char *);
};

#endif // SPECTATORGUI_H
