#ifndef GAMEUI_LOADGAMEDIALOG_H
#define GAMEUI_LOADGAMEDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "taskframe.h"
namespace vgui2 { class ListPanel; }

class CLoadGameDialog : public CTaskFrame
{
public:
	static const int SAVEGAME_MAPNAME_LEN = 32;
	static const int SAVEGAME_COMMENT_LEN = 80;
	static const int SAVEGAME_ELAPSED_LEN = 32;
protected:
	vgui2::ListPanel * m_pGameList;
public:
	CLoadGameDialog( vgui2::Panel * arg1 );
	virtual ~CLoadGameDialog(  );
	virtual void OnCommand( const char * arg1 );
	virtual void OnClose(  );
protected:
	void CreateSavedGamesList(  );
	void ScanSavedGames(  );
	bool ParseSaveData( const char * arg1, const char * arg2, KeyValues * arg3 );
};

#endif // GAMEUI_LOADGAMEDIALOG_H
