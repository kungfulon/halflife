#ifndef CAREERPROFILEFRAME_H
#define CAREERPROFILEFRAME_H
#ifdef _WIN32
#pragma once
#endif

#include "CareerBaseFrame.h"
class CProfileButton;
class CCareerPanelListPanel;
namespace vgui2 { class URLLabel; class ComboBox; class CBitmapImagePanel; }

class CCareerProfileFrame : public CCareerBaseFrame
{
private:
	vgui2::Dar<CProfileButton*> m_profiles;
	CCareerPanelListPanel * m_pProfileList;
	vgui2::Label * m_pProfileSelectionBackground;
	vgui2::Button * m_pResumeButton;
	vgui2::Button * m_pDeleteButton;
	vgui2::Button * m_pNewButton;
	char m_name[32];
	vgui2::Label * m_pMissionPackBackground;
	vgui2::Label * m_pMissionPackAuthor;
	vgui2::Label * m_pMissionPackDescription;
	vgui2::URLLabel * m_pMissionPackURL;
	vgui2::CBitmapImagePanel * m_pMissionPackLogo;
	vgui2::ComboBox * m_pMissionPackComboBox;
	int m_needFocus;
public:
	CCareerProfileFrame( vgui2::Panel * arg1 );
	virtual ~CCareerProfileFrame(  );
	virtual void Activate(  );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	virtual void OnCommand( const char * arg1 );
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
	virtual void PerformLayout(  );
	void SelectMissionPack( const char * arg1 );
	virtual void OnThink(  );
	void QueueFocusUpdate( int frames ) { m_needFocus = frames; }
private:
	int PopulateProfiles(  );
	void ChooseDifficulty(  );
	void UpdateSelectedProfile( const char * arg1 );
	void RestoreFocus(  );
	void PopulateMissionPacks(  );
};

#endif // CAREERPROFILEFRAME_H
