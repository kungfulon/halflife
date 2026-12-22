#ifndef GAMEUI_GAMECONSOLE_H
#define GAMEUI_GAMECONSOLE_H
#ifdef _WIN32
#pragma once
#endif

#include "GameUI/IGameConsole.h"
class CGameConsoleDialog;

class CGameConsole : public IGameConsole
{
private:
	bool m_bInitialized;
	CGameConsoleDialog * m_pConsole;
public:
	CGameConsole(  );
	virtual ~CGameConsole(  );
	virtual void Initialize(  );
	virtual void Activate(  );
	virtual void Hide(  );
	virtual void Clear(  );
	virtual void Printf( const char * arg1, ... );
	virtual void DPrintf( const char * arg1, ... );
	virtual bool IsConsoleVisible(  );
	void ActivateDelayed( float arg1 );
	virtual void SetParent( int arg1 );
private:
	static void OnCmdCondump(  );
};

extern CGameConsole g_GameConsole;

#endif // GAMEUI_GAMECONSOLE_H
