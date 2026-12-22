#include "MusicManager.h"
#include "EngineInterface.h"
#include "CareerGame.h"
#include "vgui/KeyValues.h"
#include "vgui_controls/Controls.h"
#include <stdio.h>
#include <string.h>

EXPOSE_SINGLE_INTERFACE( MusicManager, IMusicManager, MUSICMANAGER_INTERFACE_VERSION );

MusicManager *TheMusicManager = NULL;

void CreateMusicManager()
{
	TheMusicManager = &__g_MusicManager_singleton;
	TheMusicManager->Init();
}

void ShutdownMusicManager()
{
	TheMusicManager = NULL;
}

MusicManager::MusicManager()
{
	m_currentTrack = TRACKTYPE_INVALID;
	for ( int i = 0; i < TRACKTYPE_NUM; i++ )
	{
		m_tracks[i].t_path[0] = 0;
		m_tracks[i].looping = false;
	}
	m_useLoopingInfo = false;
}

MusicManager::~MusicManager()
{
}

void MusicManager::Reset()
{
	if ( m_currentTrack != TRACKTYPE_INVALID )
	{
		StopTrack();
		m_currentTrack = TRACKTYPE_INVALID;
	}
}

void MusicManager::Init()
{
	Reset();

	KeyValues *playlistKeyValues = new KeyValues( "Playlist" );
	const char *filenameStr = "playlist.txt";
	if ( playlistKeyValues->LoadFromFile( vgui2::filesystem(), filenameStr ) )
	{
		int version = playlistKeyValues->GetInt( "Version", 1 );
		if ( version > 1 )
		{
			m_useLoopingInfo = true;
		}

		strncpy( m_tracks[TRACKTYPE_SPLASH].t_path, playlistKeyValues->GetString( "Splash" ), sizeof( m_tracks[TRACKTYPE_SPLASH].t_path ) );
		m_tracks[TRACKTYPE_SPLASH].looping = playlistKeyValues->GetInt( "SplashLoop", 1 ) != 0;

		strncpy( m_tracks[TRACKTYPE_ROUNDWIN].t_path, playlistKeyValues->GetString( "RoundWin" ), sizeof( m_tracks[TRACKTYPE_ROUNDWIN].t_path ) );
		m_tracks[TRACKTYPE_ROUNDWIN].looping = playlistKeyValues->GetInt( "RoundWinLoop", 0 ) != 0;

		strncpy( m_tracks[TRACKTYPE_ROUNDLOSE].t_path, playlistKeyValues->GetString( "RoundLose" ), sizeof( m_tracks[TRACKTYPE_ROUNDLOSE].t_path ) );
		m_tracks[TRACKTYPE_ROUNDLOSE].looping = playlistKeyValues->GetInt( "RoundLoseLoop", 0 ) != 0;

		strncpy( m_tracks[TRACKTYPE_MATCHWIN].t_path, playlistKeyValues->GetString( "MatchWin" ), sizeof( m_tracks[TRACKTYPE_MATCHWIN].t_path ) );
		m_tracks[TRACKTYPE_MATCHWIN].looping = playlistKeyValues->GetInt( "MatchWinLoop", 0 ) != 0;

		strncpy( m_tracks[TRACKTYPE_MATCHLOSE].t_path, playlistKeyValues->GetString( "MatchLose" ), sizeof( m_tracks[TRACKTYPE_MATCHLOSE].t_path ) );
		m_tracks[TRACKTYPE_MATCHLOSE].looping = playlistKeyValues->GetInt( "MatchLoseLoop", 0 ) != 0;

		strncpy( m_tracks[TRACKTYPE_CREDITS].t_path, playlistKeyValues->GetString( "Credits" ), sizeof( m_tracks[TRACKTYPE_CREDITS].t_path ) );
		m_tracks[TRACKTYPE_CREDITS].looping = playlistKeyValues->GetInt( "CreditsLoop", 1 ) != 0;
	}
	playlistKeyValues->deleteThis();
}

void MusicManager::StartTrack( TrackType track, bool looping )
{
	if ( m_currentTrack == track || track <= TRACKTYPE_INVALID || track >= TRACKTYPE_NUM )
	{
		return;
	}
	if ( !m_tracks[track].t_path[0] )
	{
		return;
	}
	if ( m_useLoopingInfo )
	{
		looping = m_tracks[track].looping;
	}

	Career_Printf( "MusicManager::StartTrack - playing track %d %s\n", track, looping ? "as looping" : "" );
	engine->pfnPrimeMusicStream( m_tracks[track].t_path, looping );

	char command[4096];
	snprintf( command, sizeof( command ), "cd %s %s\n", looping ? "loopfile" : "playfile", m_tracks[track].t_path );
	engine->pfnClientCmd( command );
	m_currentTrack = track;
}

void MusicManager::StopTrack()
{
	if ( m_currentTrack != TRACKTYPE_INVALID )
	{
		engine->pfnClientCmd( "cd stop" );
		m_currentTrack = TRACKTYPE_INVALID;
	}
}

void MusicManager::FadeOutTrack()
{
	if ( m_currentTrack != TRACKTYPE_INVALID )
	{
		engine->pfnClientCmd( "cd fadeout" );
		m_currentTrack = TRACKTYPE_INVALID;
	}
}

bool MusicManager::IsPlayingTrack()
{
	return m_currentTrack != TRACKTYPE_INVALID;
}

bool MusicManager::IsPlayingTrack( TrackType track )
{
	return m_currentTrack == track;
}
