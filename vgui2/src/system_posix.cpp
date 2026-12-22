#include "vgui/ISystem.h"
#include "vgui/KeyValues.h"
#include "IInputInternal.h"
#include "vgui_internal.h"
#include "vgui_key_translation.h"
#include "FileSystem.h"
#include <SDL2/SDL.h>
#include <sys/time.h>
#include <sys/statvfs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

using namespace vgui2;

class CSystem : public ISystem
{
public:
	CSystem();
	virtual ~CSystem();
	virtual void Shutdown();
	virtual void RunFrame();
	virtual long int GetTimeMillis();
	virtual double GetFrameTime();
	virtual double GetCurrentTime();
	virtual void ShellExecute( const char *command, const char *file );
	virtual int GetClipboardTextCount();
	virtual void SetClipboardText( const char *text, int textLen );
	virtual void SetClipboardText( const wchar_t *text, int textLen );
	virtual int GetClipboardText( int offset, char *buf, int bufLen );
	virtual int GetClipboardText( int offset, wchar_t *buf, int bufLen );
	virtual bool SetRegistryString( const char *key, const char *value );
	virtual bool GetRegistryString( const char *key, char *value, int valueLen );
	virtual bool SetRegistryInteger( const char *key, int value );
	virtual bool GetRegistryInteger( const char *key, int &value );
	virtual bool DeleteRegistryKey( const char *key );
	virtual bool SetWatchForComputerUse( bool state );
	virtual double GetTimeSinceLastUse();
	virtual int GetAvailableDrives( char *buf, int bufLen );
	virtual double GetFreeDiskSpace( const char *path );
	virtual KeyValues *GetUserConfigFileData( const char *dialogName, int dialogID );
	virtual void SetUserConfigFile( const char *fileName, const char *pathName );
	virtual void SaveUserConfigFile();
	virtual bool CommandLineParamExists( const char *paramName );
	virtual bool GetCommandLineParamValue( const char *paramName, char *value, int valueBufferSize );
	virtual const char *GetFullCommandLine();
	virtual bool GetCurrentTimeAndDate( int *year, int *month, int *dayOfWeek, int *day, int *hour, int *minute, int *second );
	virtual bool CreateShortcut( const char *linkFileName, const char *targetPath, const char *arguments, const char *workingDirectory, const char *iconFile );
	virtual bool GetShortcutTarget( const char *linkFileName, char *targetPath, char *arguments, int destBufferSizes );
	virtual bool ModifyShortcutTarget( const char *linkFileName, const char *targetPath, const char *arguments, const char *workingDirectory );
	virtual const char *GetDesktopFolderPath();
	virtual const char *GetStartMenuFolderPath();
	virtual const char *GetAllUserDesktopFolderPath();
	virtual const char *GetAllUserStartMenuFolderPath();
	virtual KeyCode KeyCode_VirtualKeyToVGUI( int keyCode ) { return ::KeyCode_VirtualKeyToVGUI( keyCode ); }
	virtual int KeyCode_VGUIToVirtualKey( KeyCode keyCode ) { return ::KeyCode_VGUIToVirtualKey( keyCode ); }

private:
	bool m_bStaticWatchForComputerUse;
	double m_StaticLastComputerUseTime;
	int m_iStaticMouseOldX;
	int m_iStaticMouseOldY;
	double m_flFrameTime;
	KeyValues *m_pUserConfigData;
	char m_szFileName[4096];
	char m_szPathID[4096];
};

CSystem g_System;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CSystem, ISystem, VGUI_SYSTEM_INTERFACE_VERSION, g_System );

namespace vgui2
{
	ISystem *g_pSystem = &g_System;
}

CSystem::CSystem()
{
	m_bStaticWatchForComputerUse = false;
	m_flFrameTime = 0.0;
	m_pUserConfigData = NULL;
}

CSystem::~CSystem()
{
}

void CSystem::Shutdown()
{
	if ( m_pUserConfigData )
		m_pUserConfigData->deleteThis();
}

void CSystem::RunFrame()
{
	m_flFrameTime = GetCurrentTime();

	if ( m_bStaticWatchForComputerUse )
	{
		int x, y;
		g_pInput->GetCursorPos( x, y );

		if ( abs( x + y - m_iStaticMouseOldY - m_iStaticMouseOldX ) > 50 )
		{
			m_StaticLastComputerUseTime = GetTimeMillis() / 1000;
			m_iStaticMouseOldX = x;
			m_iStaticMouseOldY = y;
		}
	}
}

double CSystem::GetFrameTime()
{
	return m_flFrameTime;
}

double CSystem::GetCurrentTime()
{
	struct timeval tp;
	static int secbase;

	gettimeofday( &tp, NULL );

	if ( !secbase )
	{
		secbase = tp.tv_sec;
		return tp.tv_usec / 1000000.0;
	}

	return ( tp.tv_sec - secbase ) + tp.tv_usec / 1000000.0;
}

long int CSystem::GetTimeMillis()
{
	return (long)( GetCurrentTime() * 1000.0 );
}

void CSystem::ShellExecute( const char *command, const char *file )
{
	char szRealCommand[1024];

	// Original POSIX path. The caller must supply a trusted, shell-safe name.
	snprintf( szRealCommand, sizeof( szRealCommand ), "xdg-open %s", file );
	system( szRealCommand );
}

void CSystem::SetClipboardText( const char *text, int textLen )
{
	SDL_SetClipboardText( text );
}

static int Q_UnicodeToUTF8( const wchar_t *pUnicode, char *pUTF8, int cubDestSizeInBytes )
{
	pUTF8[0] = 0;
	int cchResult = wcstombs( pUTF8, pUnicode, cubDestSizeInBytes );
	if ( cchResult >= 0 )
		cchResult++;
	pUTF8[cubDestSizeInBytes - 1] = 0;
	return cchResult;
}

void CSystem::SetClipboardText( const wchar_t *text, int textLen )
{
	char szText[2048];
	Q_UnicodeToUTF8( text, szText, sizeof( szText ) );
	SetClipboardText( szText, strlen( szText ) );
}

int CSystem::GetClipboardTextCount()
{
	int len = 0;
	char *clip = SDL_GetClipboardText();
	if ( clip )
	{
		len = strlen( clip ) + 1;
		SDL_free( clip );
	}
	return len;
}

int CSystem::GetClipboardText( int offset, char *buf, int bufLen )
{
	char *clip = SDL_GetClipboardText();
	if ( clip )
	{
		strncpy( buf, clip, bufLen );
		SDL_free( clip );
		return strlen( buf );
	}
	return 0;
}

static int Q_UTF8ToUnicode( const char *pUTF8, wchar_t *pwchDest, int cubDestSizeInBytes )
{
	pwchDest[0] = 0;
	int cchResult = mbstowcs( pwchDest, pUTF8, cubDestSizeInBytes / sizeof( wchar_t ) );
	if ( cchResult >= 0 )
		cchResult++;
	pwchDest[cubDestSizeInBytes / sizeof( wchar_t ) - 1] = 0;
	return cchResult;
}

int CSystem::GetClipboardText( int offset, wchar_t *buf, int bufLen )
{
	char szText[2048];
	GetClipboardText( offset, szText, sizeof( szText ) );
	return Q_UTF8ToUnicode( szText, buf, bufLen );
}

bool CSystem::SetRegistryString( const char *key, const char *value )
{
	return false;
}

bool CSystem::GetRegistryString( const char *key, char *value, int valueLen )
{
	return false;
}

bool CSystem::SetRegistryInteger( const char *key, int value )
{
	return false;
}

bool CSystem::GetRegistryInteger( const char *key, int &value )
{
	return false;
}

bool CSystem::DeleteRegistryKey( const char *key )
{
	return false;
}

bool CSystem::SetWatchForComputerUse( bool state )
{
	if ( m_bStaticWatchForComputerUse != state )
		m_bStaticWatchForComputerUse = state;
	return true;
}

double CSystem::GetTimeSinceLastUse()
{
	if ( m_bStaticWatchForComputerUse )
	{
		return ( GetCurrentTime() / 1000.0 - m_StaticLastComputerUseTime ) / 1000.0;
	}

	return 0.0;
}

int CSystem::GetAvailableDrives( char *buf, int bufLen )
{
	return 0;
}

double CSystem::GetFreeDiskSpace( const char *path )
{
	struct statvfs buf;
	int ret = statvfs( path, &buf );
	if ( ret < 0 )
		return 0;

	return (double)buf.f_bsize * (double)buf.f_bfree;
}

KeyValues *CSystem::GetUserConfigFileData( const char *dialogName, int dialogID )
{
	if ( !m_pUserConfigData )
		return NULL;

	char buf[256];
	if ( dialogID )
	{
		snprintf( buf, sizeof( buf ), "%s_%d", dialogName, dialogID );
		dialogName = buf;
	}

	return m_pUserConfigData->FindKey( dialogName, true );
}

void CSystem::SetUserConfigFile( const char *fileName, const char *pathName )
{
	if ( !m_pUserConfigData )
	{
		m_pUserConfigData = new KeyValues( "UserConfigData" );
	}
	else
	{
		m_pUserConfigData->Clear();
	}

	strncpy( m_szFileName, fileName, sizeof( m_szFileName ) );
	strncpy( m_szPathID, pathName, sizeof( m_szPathID ) );
	m_pUserConfigData->LoadFromFile( g_pFileSystem, m_szFileName, m_szPathID );
}

void CSystem::SaveUserConfigFile()
{
	if ( m_pUserConfigData )
		m_pUserConfigData->SaveToFile( g_pFileSystem, m_szFileName, m_szPathID );
}

bool CSystem::CommandLineParamExists( const char *paramName )
{
	return false;
}

bool CSystem::GetCommandLineParamValue( const char *paramName, char *value, int valueBufferSize )
{
	// POSIX stub reports success without filling the output.
	return true;
}

const char *CSystem::GetFullCommandLine()
{
	return "";
}

bool CSystem::GetCurrentTimeAndDate( int *year, int *month, int *dayOfWeek, int *day, int *hour, int *minute, int *second )
{
	// POSIX stub reports success without filling the output.
	return true;
}

bool CSystem::CreateShortcut( const char *linkFileName, const char *targetPath, const char *arguments, const char *workingDirectory, const char *iconFile )
{
	return false;
}

bool CSystem::GetShortcutTarget( const char *linkFileName, char *targetPath, char *arguments, int destBufferSizes )
{
	return false;
}

bool CSystem::ModifyShortcutTarget( const char *linkFileName, const char *targetPath, const char *arguments, const char *workingDirectory )
{
	return false;
}

const char *CSystem::GetDesktopFolderPath()
{
	return NULL;
}

const char *CSystem::GetAllUserDesktopFolderPath()
{
	return NULL;
}

const char *CSystem::GetStartMenuFolderPath()
{
	return NULL;
}

const char *CSystem::GetAllUserStartMenuFolderPath()
{
	return NULL;
}
