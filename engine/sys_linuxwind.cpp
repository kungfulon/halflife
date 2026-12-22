#include "igame.h"
#include <unistd.h>

class CGame : public IGame
{
	bool m_bActiveApp;

public:
	CGame();
	virtual ~CGame();
	virtual bool Init( void *pvInstance );
	virtual bool Shutdown();
	virtual bool CreateGameWindow();
	virtual void SleepUntilInput( int time );
	virtual void *GetMainWindow();
	virtual void **GetMainWindowAddress();
	virtual void SetWindowXY( int x, int y );
	virtual void SetWindowSize( int w, int h );
	virtual void GetWindowRect( int *x, int *y, int *w, int *h );
	virtual bool IsActiveApp();
	virtual bool IsMultiplayer();
	virtual void PlayStartupVideos() {}
	virtual void PlayAVIAndWait( const char *fileName ) {}
	virtual void SetCursorVisible( bool bState ) {}

private:
	void SetActiveApp( bool active );
	static const char CLASSNAME[];
};

static CGame g_Game;
IGame *game = &g_Game;
const char CGame::CLASSNAME[] = "Valve001";

void CGame::SleepUntilInput( int time )
{
	sleep( time );
}

CGame::CGame()
{
	m_bActiveApp = true;
}

CGame::~CGame() {}
bool CGame::Init( void *pvInstance ) { return true; }
bool CGame::Shutdown() { return true; }
bool CGame::CreateGameWindow() { return true; }
void *CGame::GetMainWindow() { return NULL; }
void **CGame::GetMainWindowAddress() { return NULL; }
void CGame::SetWindowXY( int x, int y ) {}
void CGame::SetWindowSize( int w, int h ) {}

void CGame::GetWindowRect( int *x, int *y, int *w, int *h )
{
	if ( x ) *x = 0;
	if ( y ) *y = 0;
	if ( w ) *w = 0;
	if ( h ) *h = 0;
}

bool CGame::IsActiveApp() { return m_bActiveApp; }
void CGame::SetActiveApp( bool active ) { m_bActiveApp = active; }
bool CGame::IsMultiplayer() { return true; }
