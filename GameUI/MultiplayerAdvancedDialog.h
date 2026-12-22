#ifndef GAMEUI_MULTIPLAYERADVANCEDDIALOG_H
#define GAMEUI_MULTIPLAYERADVANCEDDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyPage.h"
#include "taskframe.h"

class CInfoDescription;
class CPanelListPanel;
class mpcontrol_t;

class CMultiplayerAdvanced
{
protected:
	CInfoDescription * m_pDescription;
	mpcontrol_t * m_pList;
	CPanelListPanel * m_pListPanel;
	void CreateControls(  );
	void DestroyControls(  );
	void GatherCurrentValues(  );
	void SaveValues(  );
	virtual vgui2::Panel * GetPanel(  ) = 0;
};

class CMultiplayerAdvancedDialog : public CTaskFrame, public CMultiplayerAdvanced
{
public:
	CMultiplayerAdvancedDialog( vgui2::Panel * arg1 );
	virtual ~CMultiplayerAdvancedDialog(  );
	virtual void OnCommand( const char * arg1 );
	virtual void OnClose(  );
	virtual vgui2::Panel * GetPanel(  );
};

class CMultiplayerAdvancedPage : public vgui2::PropertyPage, public CMultiplayerAdvanced
{
public:
	CMultiplayerAdvancedPage( vgui2::Panel * arg1 );
	virtual ~CMultiplayerAdvancedPage(  );
	virtual void OnResetData(  );
	virtual void OnApplyChanges(  );
	virtual vgui2::Panel * GetPanel(  );
};

inline vgui2::Panel *CMultiplayerAdvancedDialog::GetPanel() { return this; }
inline vgui2::Panel *CMultiplayerAdvancedPage::GetPanel() { return this; }

#endif // GAMEUI_MULTIPLAYERADVANCEDDIALOG_H
