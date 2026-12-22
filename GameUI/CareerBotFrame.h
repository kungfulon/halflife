#ifndef CAREERBOTFRAME_H
#define CAREERBOTFRAME_H
#ifdef _WIN32
#pragma once
#endif

#include "CareerBaseFrame.h"
#include "UtlVector.h"
class CBotButton;
class CBitmapButton;
class CCareerCharacter;
namespace vgui2 { class PanelHorizListPanel; }

class CCareerBotFrame : public CCareerBaseFrame
{
private:
	enum 
	{
		MAX_HIRED = 5,
	};
	CBotButton * m_pHiredButton[5];
	vgui2::Label * m_pPointsLabel;
	vgui2::PanelHorizListPanel * m_pListPanel;
	vgui2::Label * m_pPoolBackground;
	vgui2::Label * m_pHiredBackground;
	vgui2::Button * m_pAutoRosterButton;
	CBitmapButton * m_pPoolPgUpButton;
	CBitmapButton * m_pPoolPgDownButton;
	vgui2::Button * m_pStartButton;
	vgui2::Button * m_pPrevButton;
	vgui2::Label * m_pPointsLeftLabel;
	CUtlVector<CBitmapButton*> m_pJumpButtons;
	bool m_initialLayoutDone;
public:
	CCareerBotFrame( vgui2::Panel * arg1 );
	virtual ~CCareerBotFrame(  );
	virtual void Activate(  );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	void UpdatePointsRemaining(  );
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
private:
	virtual void OnCommand( const char * arg1 );
	int Hire( const char * arg1 );
	void Fire( const char * arg1 );
	void SortHires(  );
	void AutoRoster(  );
	CBotButton * GetHiredButton( const char * arg1 );
	CBotButton * GetPoolButton( const char * arg1 );
	virtual void OnThink(  );
	CUtlVector<const CCareerCharacter*> * GetPoolCharacters( int arg1 );
};

#endif // CAREERBOTFRAME_H
