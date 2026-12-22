#ifndef CREATEMULTIPLAYERGAMEDIALOG_H
#define CREATEMULTIPLAYERGAMEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PropertyDialog.h"
class CCreateMultiplayerGameServerPage;
class CCreateMultiplayerGameGameplayPage;
class CCreateMultiplayerGameBotPage;

class CCreateMultiplayerGameDialog : public vgui2::PropertyDialog
{
private:
	CCreateMultiplayerGameServerPage * m_pServerPage;
	CCreateMultiplayerGameGameplayPage * m_pGameplayPage;
	CCreateMultiplayerGameBotPage * m_pBotPage;
	bool m_bBotsEnabled;
	KeyValues * m_pBotSavedData;
public:
	CCreateMultiplayerGameDialog( vgui2::Panel * arg1 );
	virtual ~CCreateMultiplayerGameDialog(  );
protected:
	virtual void OnOK(  );
	virtual void OnClose(  );
	virtual void SetTitle( const char * arg1, bool arg2 );
};

#endif // CREATEMULTIPLAYERGAMEDIALOG_H
