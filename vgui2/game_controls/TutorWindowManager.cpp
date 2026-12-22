#include "game_controls/TutorWindowManager.h"
#include "game_controls/TutorTextWindow.h"
#include "game_controls/TutorStateWindow.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include <wchar.h>

using namespace vgui2;

TutorWindowManager::TutorWindowManager()
{
	m_currentWindow = NULL;
	m_currentStateWindow = NULL;
	m_animating = false;
	m_hardwareMode = 0;
}

TutorWindowManager::~TutorWindowManager()
{
	if ( m_currentWindow )
	{
		delete m_currentWindow;
		m_currentWindow = NULL;
	}
	if ( m_currentStateWindow )
	{
		delete m_currentStateWindow;
		m_currentStateWindow = NULL;
	}
}

void TutorWindowManager::Think( float time )
{
	if ( m_currentWindow && m_animating )
	{
		delete m_currentWindow;
		m_currentWindow = NULL;
		m_animating = false;
	}
	if ( m_currentStateWindow )
		m_currentStateWindow->UpdatePosition();
}

void TutorWindowManager::CloseAllWindows()
{
	if ( m_currentWindow )
	{
		delete m_currentWindow;
		m_currentWindow = NULL;
	}
	m_animating = false;
	m_currentMessageID = 0;
	m_currentLineEntity = NULL;
	m_lineAttachedToThisMessageID = 0;
}

void TutorWindowManager::CloseTutorTextWindow()
{
	if ( m_currentWindow && !m_animating )
	{
		m_animating = true;
		m_currentWindow->AnimateOffscreen();
	}
}

void TutorWindowManager::NewTutorWindow( const wchar_t *message, int id, int msgClass, int isSpectator )
{
	CreateTutorWindowReturnType ret = CreateNewWindow( id );
	if ( ret == CREATETUTOR_NEWWINDOW )
	{
		wchar_t newMessage[1024];
		wcsncpy( newMessage, message, 1024 );
		InsertPlayerNames( newMessage, 1024 );
		m_currentWindow->Activate( newMessage, msgClass, isSpectator );
		PostWindowCreation( id );
	}
}

void TutorWindowManager::NewTutorLine( int entindex, int id )
{
	m_currentLineEntity = NULL;
	m_lineAttachedToThisMessageID = id;
}

void TutorWindowManager::NewTutorState( const wchar_t *string )
{
	if ( m_currentStateWindow )
	{
		delete m_currentStateWindow;
		m_currentStateWindow = NULL;
	}
	m_currentStateWindow = new CTutorStateWindow;
	if ( m_currentStateWindow )
		m_currentStateWindow->Activate( string );
}

CreateTutorWindowReturnType TutorWindowManager::CreateNewWindow( int id )
{
	if ( m_currentWindow )
	{
		delete m_currentWindow;
		m_currentWindow = NULL;
	}
	m_currentWindow = new CTutorTextWindow( m_hardwareMode );
	return m_currentWindow ? CREATETUTOR_NEWWINDOW : CREATETUTOR_ERROR;
}

void TutorWindowManager::PostWindowCreation( int id )
{
	m_animating = false;
	m_currentMessageID = id;
}

void TutorWindowManager::DrawLineFromWindowToEntity()
{
	int windowX = 0, windowY = 0;
	m_currentWindow->GetPosition( windowX, windowY );
	if ( windowX < 0 || windowY < 0 )
		return;
	surface()->DrawLine( windowX, windowY, 400, 300 );
}

bool TutorWindowManager::IsTutorTextWindowOpen() const
{
	return m_currentWindow != NULL;
}

void TutorWindowManager::InsertPlayerNames( wchar_t *string, int stringLength )
{
	wchar_t tempString[1024];
	tempString[0] = 0;
	for ( int i = 31; i >= 0; --i )
	{
		wchar_t searchStr[16];
		swprintf( searchStr, 16, L"%%n%d", i );
		wchar_t *position = wcsstr( string, searchStr );
		if ( position )
		{
			VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( i );
			wchar_t playerName[64];
			localize()->ConvertANSIToUnicode( playerInfo.name, playerName, sizeof(playerName) );

			wcsncpy( tempString, string, position - string );
			tempString[position - string] = 0;
			wcscat( tempString, playerName );
			wcscat( tempString, position + wcslen( searchStr ) );
			wcsncpy( string, tempString, stringLength );
		}
	}
}
