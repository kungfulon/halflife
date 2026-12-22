#ifndef CREATEMULTIPLAYERGAMEGAMEPLAYPAGE_H
#define CREATEMULTIPLAYERGAMEGAMEPLAYPAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
class CDescription;
class mpcontrol_t;
class CPanelListPanel;

class CCreateMultiplayerGameGameplayPage : public vgui2::PropertyPage
{
private:
	CDescription * m_pDescription;
	mpcontrol_t * m_pList;
	CPanelListPanel * m_pOptionsList;
public:
	CCreateMultiplayerGameGameplayPage( vgui2::Panel * arg1, const char * arg2 );
	virtual ~CCreateMultiplayerGameGameplayPage(  );
	int GetMaxPlayers(  );
	const char * GetPassword(  );
	const char * GetHostName(  );
protected:
	virtual void OnApplyChanges(  );
private:
	const char * GetValue( const char * arg1, const char * arg2 );
	void LoadGameOptionsList(  );
	void GatherCurrentValues(  );
};

#endif // CREATEMULTIPLAYERGAMEGAMEPLAYPAGE_H
