#define HL_KEY_COMMANDS

#include "SteamCommon.h"
#include "quakedef.h"
#include "iengine.h"
#include "igame.h"
#include "dll_state.h"
#ifdef HW_ENGINE
#include "cd.h"
extern "C" void ClientDLL_MouseEvent( int mstate );
extern "C" void ForceReloadProfile( void );
#endif

int Sys_InitGame( char *lpOrgCmdLine, char *pBaseDir, void *pwnd, int bIsDedicated );
void Sys_ShutdownGame();
extern "C" void GameSetState( int iState );
extern "C" void GameSetSubState( int iSubState );

class CEngine : public IEngine
{
	int m_nQuitting;
	int m_nDLLState;
	int m_nSubState;
	double m_fCurTime;
	double m_fFrameTime;
	double m_fOldTime;
	bool m_bTrapMode;
	bool m_bDoneTrapping;
	int m_nTrapKey;
	int m_nTrapButtons;

public:
	CEngine();
	virtual ~CEngine();
	virtual bool Load( bool dedicated, char *basedir, char *cmdline );
	virtual void Unload();
	virtual void SetState( int iState );
	virtual int GetState();
	virtual void SetSubState( int iSubState );
	virtual int GetSubState();
	virtual int Frame();
	virtual double GetFrameTime();
	virtual double GetCurTime();
	virtual void TrapKey_Event( int key, bool down );
	virtual void TrapMouse_Event( int buttons, bool down );
	virtual void StartTrapMode();
	virtual bool IsTrapping();
	virtual bool CheckDoneTrapping( int &buttons, int &key );
	virtual int GetQuitting();
	virtual void SetQuitting( int quittype );
};

static CEngine g_Engine;
IEngine *eng = &g_Engine;

CEngine::CEngine()
{
	m_nSubState = DLL_NORMAL;
	m_nDLLState = DLL_INACTIVE;
	m_fFrameTime = 0;
	m_fOldTime = 0;
	m_bTrapMode = false;
	m_bDoneTrapping = false;
	m_nTrapKey = 0;
	m_nTrapButtons = 0;
	m_nQuitting = QUIT_NOTQUITTING;
}

CEngine::~CEngine() {}

void CEngine::Unload()
{
	Sys_ShutdownGame();
	m_nDLLState = DLL_INACTIVE;
}

bool CEngine::Load( bool dedicated, char *basedir, char *cmdline )
{
	bool success = false;

	SetState( DLL_ACTIVE );
	if ( Sys_InitGame( cmdline, basedir, game->GetMainWindowAddress(), dedicated ) )
		success = true;
#ifdef HW_ENGINE
	if ( success )
		ForceReloadProfile();
#endif
	return success;
}

int CEngine::Frame()
{
#ifdef HW_ENGINE
	cdaudio->Frame();
#endif
	if ( !game->IsActiveApp() )
		game->SleepUntilInput( m_nDLLState == DLL_PAUSED ? 50 : 20 );

	m_fCurTime = Sys_FloatTime();
	m_fFrameTime = m_fCurTime - m_fOldTime;
	m_fOldTime = m_fCurTime;
	if ( m_fFrameTime < 0.0 )
		m_fFrameTime = 0.01f;

	if ( m_nDLLState != DLL_INACTIVE )
	{
		int dummy;
		int iState = Host_Frame( m_fFrameTime, m_nDLLState, &dummy );
		if ( iState != m_nDLLState )
		{
			SetState( iState );
			switch ( m_nDLLState )
			{
			case DLL_CLOSE:
				SetQuitting( QUIT_TODESKTOP );
				break;
			case 5:
				SetQuitting( QUIT_RESTART );
				break;
			}
		}
	}
	return m_nDLLState;
}

void CEngine::SetSubState( int iSubState )
{
	if ( iSubState != 1 )
		GameSetSubState( iSubState );
}

void CEngine::SetState( int iState )
{
	m_nDLLState = iState;
	GameSetState( iState );
}

int CEngine::GetState() { return m_nDLLState; }
int CEngine::GetSubState() { return m_nSubState; }
double CEngine::GetFrameTime() { return m_fFrameTime; }
double CEngine::GetCurTime() { return m_fCurTime; }

void CEngine::TrapKey_Event( int key, bool down )
{
#ifdef HW_ENGINE
	if ( m_bTrapMode && down )
	{
		m_bTrapMode = false;
		m_bDoneTrapping = true;
		m_nTrapKey = key;
		m_nTrapButtons = 0;
	}
	else
		Key_Event( key, down ? 1 : 0 );
#endif
}

void CEngine::TrapMouse_Event( int buttons, bool down )
{
	if ( m_bTrapMode && buttons && !down )
	{
		m_bTrapMode = false;
		m_bDoneTrapping = true;
		m_nTrapKey = 0;
		m_nTrapButtons = buttons;
	}
#ifdef HW_ENGINE
	else
		ClientDLL_MouseEvent( buttons );
#endif
}

void CEngine::StartTrapMode()
{
	if ( !m_bTrapMode )
	{
		m_bDoneTrapping = false;
		m_bTrapMode = true;
	}
}

bool CEngine::IsTrapping() { return m_bTrapMode; }

bool CEngine::CheckDoneTrapping( int &buttons, int &key )
{
	if ( m_bTrapMode || !m_bDoneTrapping )
		return false;

	key = m_nTrapKey;
	buttons = m_nTrapButtons;
	m_bDoneTrapping = false;
	return true;
}

void CEngine::SetQuitting( int quittype ) { m_nQuitting = quittype; }
int CEngine::GetQuitting() { return m_nQuitting; }
