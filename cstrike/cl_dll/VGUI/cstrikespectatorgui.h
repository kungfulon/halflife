#ifndef CSTRIKESPECTATORGUI_H
#define CSTRIKESPECTATORGUI_H

#include "game_controls/SpectatorGUI.h"

class CCSSpectatorGUI : public CSpectatorGUI
{
	vgui2::Label *m_pCTLabel;
	vgui2::Label *m_pCTScore;
	vgui2::Label *m_pTerLabel;
	vgui2::Label *m_pTerScore;
	vgui2::Panel *m_pTimer;
	vgui2::Label *m_pTimerLabel;
	vgui2::Panel *m_pDivider;
	vgui2::Label *m_pExtraInfo;
	bool m_modifiedWidths;
	int m_scoreWidth;
	int m_extraInfoWidth;
	vgui2::Panel *m_pTopBar;
	vgui2::Panel *m_pBanner;
	vgui2::Panel *m_pIGA;

public:
	CCSSpectatorGUI(vgui2::Panel *);
	virtual ~CCSSpectatorGUI( void );
	virtual void UpdateSpectatorPlayerList( void );
	virtual void UpdateTimer( void );
	virtual void Update(const char *, int, int, bool, int, const char *);

protected:
	virtual bool CanSpectateTeam(int);

private:
	void LayoutAd( void );
	void StoreWidths( void );
	void SizeControls( void );
	bool ControlsOK( void );
};

#endif // CSTRIKESPECTATORGUI_H
