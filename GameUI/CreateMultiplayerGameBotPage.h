#ifndef CREATEMULTIPLAYERGAMEBOTPAGE_H
#define CREATEMULTIPLAYERGAMEBOTPAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
class KeyValues;
class CCvarToggleCheckButton;
namespace vgui2 { class ComboBox; class TextEntry; }

class CCreateMultiplayerGameBotPage : public vgui2::PropertyPage
{
private:
	CCvarToggleCheckButton * m_joinAfterPlayer;
	CCvarToggleCheckButton * m_allowRogues;
	CCvarToggleCheckButton * m_allowPistols;
	CCvarToggleCheckButton * m_allowShotguns;
	CCvarToggleCheckButton * m_allowSubmachineGuns;
	CCvarToggleCheckButton * m_allowMachineGuns;
	CCvarToggleCheckButton * m_allowRifles;
	CCvarToggleCheckButton * m_allowGrenades;
	CCvarToggleCheckButton * m_allowShields;
	CCvarToggleCheckButton * m_allowSnipers;
	CCvarToggleCheckButton * m_deferToHuman;
	vgui2::ComboBox * m_joinTeamCombo;
	vgui2::ComboBox * m_chatterCombo;
	vgui2::TextEntry * m_quotaEntry;
	vgui2::TextEntry * m_prefixEntry;
public:
	CCreateMultiplayerGameBotPage( vgui2::Panel * arg1, const char * arg2, KeyValues * arg3 );
	virtual ~CCreateMultiplayerGameBotPage(  );
	void UpdateKeys( KeyValues * arg1 );
protected:
	virtual void OnResetChanges(  );
	virtual void OnApplyChanges(  );
private:
	void SetJoinTeamCombo( const char * arg1 );
	void SetChatterCombo( const char * arg1 );
};

#endif // CREATEMULTIPLAYERGAMEBOTPAGE_H
