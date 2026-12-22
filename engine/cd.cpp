#include "quakedef.h"
#include "port.h"
#include "host.h"
#include "cd_internal.h"
#include "cd_wrapper.h"
#include "ithread.h"
#include "voice_codecs/miles/mss_linux.h"
#include <signal.h>
#include <setjmp.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>

extern HWND *pmainwindow;
extern cvar_t MP3FadeTime;

extern "C"
{
void CD_Command_f( void );
void MP3_Command_f( void );
void PrimeMusicStream( char *filename, int looping );
void MP3_Resume_Audio( void );
void MP3_Suspend_Audio( void );
}

#define MAX_MP3_TRACKS 200
HDIGDRIVER MP3digitalDriver;
HSTREAM MP3stream;
const float CCDAudio::TRACK_EXTRA_TIME = 2.0f;
static CCDAudio g_CDAudio;
ICDAudio *cdaudio = &g_CDAudio;
char *g_pszMP3trackFileMap[MAX_MP3_TRACKS];
int g_iMP3FirstMalloc;
int g_iMP3NumTracks;
static sigjmp_buf g_mark;

HWND GetMainWindow( void )
{
	return *pmainwindow;
}

CCDAudio *GetInteralCDAudio( void )
{
	return &g_CDAudio;
}

void CD_Command_f( void )
{
	g_CDAudio.CD_f();
}

int MP3_GetTrack( const char *pszTrack )
{
	int i, iTrack = 0;

	if ( pszTrack && !Q_strstr( pszTrack, ":" ) && !Q_strstr( pszTrack, ".." ) )
	{
		char *pszFormat;
		char szTemp[4096];

		pszFormat = Q_strstr( pszTrack, ".mp3" ) ? "%s" : "%s.mp3";
		snprintf( szTemp, sizeof( szTemp ) - 1, pszFormat, pszTrack );
		szTemp[sizeof( szTemp ) - 1] = 0;
		COM_FixSlashes( szTemp );

		for ( i = 0; i < MAX_MP3_TRACKS; i++ )
		{
			if ( !g_pszMP3trackFileMap[i] )
			{
				g_pszMP3trackFileMap[i] = Mem_Strdup( szTemp );
				g_iMP3NumTracks = i + 1;
				iTrack = i;
				break;
			}
			if ( !strcmp( g_pszMP3trackFileMap[i], szTemp ) )
			{
				iTrack = i;
				break;
			}
		}
	}
	return iTrack;
}

void MP3_Command_f( void )
{
	if ( Cmd_Argc() < 2 )
		return;
	char *pszCommand = Cmd_Argv( 1 );
	char *pszTrack = Cmd_Argv( 2 );
	if ( !stricmp( pszCommand, "play" ) )
	{
		g_CDAudio.Stop();
		g_CDAudio.Play( MP3_GetTrack( pszTrack ), false );
	}
	if ( !stricmp( pszCommand, "playfile" ) )
	{
		g_CDAudio.Stop();
		g_CDAudio.PlayFile( pszTrack, false );
	}
	if ( !stricmp( pszCommand, "loop" ) )
	{
		g_CDAudio.Stop();
		g_CDAudio.Play( MP3_GetTrack( pszTrack ), true );
	}
	if ( !stricmp( pszCommand, "loopfile" ) )
	{
		g_CDAudio.Stop();
		g_CDAudio.PlayFile( pszTrack, true );
	}
	if ( !stricmp( pszCommand, "stop" ) )
		g_CDAudio.Stop();
}

void PrimeMusicStream( char *filename, int looping )
{
	g_CDAudio.PrimeTrack( filename, looping );
}

CCDAudio::CCDAudio( void )
{
	ResetCDTimes();
	m_bIsCDValid = false;
	m_bIsPlaying = false;
	m_bIsPrimed = false;
	m_bIsInMiddleOfPriming = false;
	m_bWasPlaying = false;
	m_bInitialized = false;
	m_bEnabled = false;
	m_bIsLooping = false;
	m_flVolume = 1.0f;
	m_flMP3Volume = 1.0f;
	m_dFadeOutTime = 0.0;
	m_nPlayTrack = 0;
	m_szPendingPlayFilename[0] = 0;
	m_nMaxCDTrack = 0;
	m_bResumeOnSwitch = false;
	m_uiDeviceID = 0;
	memset( m_rgRemapCD, 0, sizeof( m_rgRemapCD ) );
}

CCDAudio::~CCDAudio( void )
{
}

void CCDAudio::ResetCDTimes( void )
{
	m_flPlayTime = 0;
	m_dStartTime = 0;
	m_dPauseTime = 0;
}

void CCDAudio::_Stop( int, int )
{
	if ( !m_bEnabled || (!m_bIsPlaying && !m_bWasPlaying) )
		return;
	m_bIsPlaying = false;
	m_bWasPlaying = false;
	m_szPendingPlayFilename[0] = 0;
	MP3_StopStream();
	m_MP3.inuse = false;
	m_MP3.suspended = false;
	m_MP3.playing = false;
	m_MP3.trackname[0] = 0;
	m_MP3.tracknum = 0;
	m_MP3.looping = false;
	m_MP3.volume = m_flMP3Volume;
	ResetCDTimes();
}

void CCDAudio::_Pause( int, int )
{
	if ( !m_bEnabled || !m_bIsPlaying )
		return;
	if ( m_MP3.inuse )
		MP3_SetPause( MP3_PAUSE );
	m_bWasPlaying = m_bIsPlaying;
	m_bIsPlaying = false;
	m_szPendingPlayFilename[0] = 0;
	m_dPauseTime = realtime;
}

void CCDAudio::_Eject( int, int )
{
	ResetCDTimes();
}

void CCDAudio::_CloseDoor( int, int )
{
	ResetCDTimes();
}

void CCDAudio::_GetAudioDiskInfo( int, int )
{
	m_bIsCDValid = false;
	m_nMaxCDTrack = 0;
}

void CCDAudio::_Play( int track, int looping )
{
	int mins, secs; // Recorded in DWARF. No use survives in this build.

	if ( !m_bEnabled )
		return;
	if ( !track && m_szPendingPlayFilename[0] )
	{
		MP3_PlayTrack( m_szPendingPlayFilename, looping );
		m_szPendingPlayFilename[0] = 0;
		return;
	}
	m_szPendingPlayFilename[0] = 0;
	_GetAudioDiskInfo( 0, 0 );
	MP3_PlayTrack( track, looping );
}

void CCDAudio::_PrimeTrack( int track, int looping )
{
	m_bIsInMiddleOfPriming = true;
	if ( !track )
	{
		if ( m_szPendingPlayFilename[0] )
		{
			MP3_InitStream( m_szPendingPlayFilename, looping );
			m_bIsPrimed = true;
		}
	}
	else if ( track > 1 && track < g_iMP3NumTracks )
	{
		MP3_InitStream( track, looping );
		m_bIsPrimed = true;
	}
	m_bIsInMiddleOfPriming = false;
}

void CCDAudio::_Resume( int, int )
{
	double curTime;

	if ( !m_bEnabled || !m_bWasPlaying )
		return;
	if ( m_MP3.inuse )
		MP3_SetPause( MP3_RESUME );
	m_bIsPlaying = true;
	if ( !m_MP3.inuse )
	{
		curTime = realtime;
		m_dStartTime += curTime - m_dPauseTime;
		m_dPauseTime = 0;
	}
}

void CCDAudio::_SwitchToLauncher( int, int )
{
	if ( m_bEnabled && m_bIsPlaying )
	{
		m_bResumeOnSwitch = true;
		_Pause( 0, 0 );
	}
}

void CCDAudio::_SwitchToEngine( int, int )
{
	if ( m_bResumeOnSwitch )
	{
		m_bResumeOnSwitch = false;
		_Resume( 0, 0 );
	}
}

void CCDAudio::CD_f( void )
{
	if ( Cmd_Argc() < 2 )
		return;

	char *command = Cmd_Argv( 1 );
	int ret, n;
	if ( !stricmp( command, "on" ) )
	{
		m_bEnabled = true;
		return;
	}
	if ( !stricmp( command, "off" ) )
	{
		if ( m_bIsPlaying )
			Stop();
		m_bEnabled = false;
		return;
	}
	if ( !stricmp( command, "reset" ) )
	{
		m_bEnabled = true;
		if ( m_bIsPlaying )
			Stop();
		for ( n = 0; n < MAX_REMAP; ++n )
			m_rgRemapCD[n] = n;
		GetAudioDiskInfo();
		return;
	}
	if ( !stricmp( command, "remap" ) )
	{
		ret = Cmd_Argc() - 2;
		for ( n = 1; n <= ret; ++n )
			m_rgRemapCD[n] = atoi( Cmd_Argv( n + 1 ) );
		return;
	}
	if ( !stricmp( command, "close" ) )
	{
		CloseDoor();
		return;
	}
	if ( !stricmp( command, "mp3info" ) )
	{
		Con_Printf( "Current MP3 Title: %s\n", m_MP3.trackname );
		Con_Printf( "Current MP3 Track: %i\n", m_MP3.tracknum );
		// The original passes a promoted float to this integer format.
		Con_Printf( "Current MP3 Volume: %i\n", m_MP3.volume );
		return;
	}
	if ( Cmd_Argc() > 2 )
	{
		if ( !stricmp( command, "mp3track" ) )
		{
			n = atoi( Cmd_Argv( 2 ) ) + 1;
			if ( MP3_PlayTrack( n, false ) )
			{
				ResetCDTimes();
				m_bIsLooping = false;
				m_nPlayTrack = n;
				m_bIsPlaying = true;
			}
			return;
		}
	}
	if ( !stricmp( command, "play" ) )
	{
		Play( atoi( Cmd_Argv( 2 ) ), false );
		return;
	}
	if ( !stricmp( command, "playfile" ) )
	{
		PlayFile( Cmd_Argv( 2 ), false );
		return;
	}
	if ( !stricmp( command, "loop" ) )
	{
		Play( atoi( Cmd_Argv( 2 ) ), true );
		return;
	}
	if ( !stricmp( command, "loopfile" ) )
	{
		PlayFile( Cmd_Argv( 2 ), true );
		return;
	}
	if ( !stricmp( command, "stop" ) )
	{
		Stop();
		return;
	}
	if ( !stricmp( command, "fadeout" ) )
	{
		FadeOut();
		return;
	}
	if ( !stricmp( command, "pause" ) )
	{
		Pause();
		return;
	}
	if ( !stricmp( command, "resume" ) )
	{
		Resume();
		return;
	}
	if ( !stricmp( command, "eject" ) )
	{
		if ( m_bIsPlaying )
			Stop();
		Eject();
		m_bIsCDValid = false;
		return;
	}
	if ( !stricmp( command, "info" ) )
	{
		Con_Printf( "%u tracks\n", g_iMP3NumTracks - 1 );
		if ( m_bIsPlaying )
			Con_Printf( "Currently %s track %u\n", m_bIsLooping ? "looping" : "playing", m_nPlayTrack );
		else if ( m_bWasPlaying )
			Con_Printf( "Paused %s track %u\n", m_bIsLooping ? "looping" : "playing", m_nPlayTrack );
		Con_Printf( "Volume is %f\n", m_flVolume );
	}
}

void CCDAudio::_CDUpdate( int, int )
{
	double current;

	if ( !m_bIsPlaying )
		return;

	double curVolume = MP3Volume.value;
	if ( m_dFadeOutTime )
	{
		double currentTime = Sys_FloatTime();
		if ( currentTime >= m_dFadeOutTime )
		{
			_Stop( 0, 0 );
			m_dFadeOutTime = 0;
		}
		else
			curVolume = (m_dFadeOutTime - currentTime) / MP3FadeTime.value * MP3Volume.value;
		MP3_SetVolume( curVolume );
		if ( thread->AddThreadItem( &CCDAudio::_CDUpdate ) )
			usleep( 100 );
	}
	if ( m_MP3.inuse )
	{
		m_bIsPlaying = AIL_stream_status( MP3stream ) == SMP_PLAYING;
		if ( !m_bIsPlaying )
			m_szPendingPlayFilename[0] = 0;
	}
	if ( m_flPlayTime && m_dStartTime )
	{
		current = realtime - m_dStartTime;
		if ( (float)current >= m_flPlayTime + TRACK_EXTRA_TIME && m_bIsPlaying )
		{
			m_bIsPlaying = false;
			m_szPendingPlayFilename[0] = 0;
			if ( m_bIsLooping )
				Play( m_nPlayTrack, true );
		}
	}
}

int CCDAudio::Init( void )
{
	m_MP3.inuse = false;
	m_MP3.suspended = false;
	m_MP3.playing = false;
	m_MP3.trackname[0] = 0;
	m_MP3.tracknum = 0;
	m_MP3.looping = false;
	m_MP3.volume = 100;

	memset( g_pszMP3trackFileMap, 0, sizeof( g_pszMP3trackFileMap ) );
	g_pszMP3trackFileMap[0] = "";
	g_pszMP3trackFileMap[1] = "";
	g_pszMP3trackFileMap[2] = "media\\Half-Life01.mp3";
	g_pszMP3trackFileMap[3] = "media\\Prospero01.mp3";
	g_pszMP3trackFileMap[4] = "media\\Half-Life12.mp3";
	g_pszMP3trackFileMap[5] = "media\\Half-Life07.mp3";
	g_pszMP3trackFileMap[6] = "media\\Half-Life10.mp3";
	g_pszMP3trackFileMap[7] = "media\\Suspense01.mp3";
	g_pszMP3trackFileMap[8] = "media\\Suspense03.mp3";
	g_pszMP3trackFileMap[9] = "media\\Half-Life09.mp3";
	g_pszMP3trackFileMap[10] = "media\\Half-Life02.mp3";
	g_pszMP3trackFileMap[11] = "media\\Half-Life13.mp3";
	g_pszMP3trackFileMap[12] = "media\\Half-Life04.mp3";
	g_pszMP3trackFileMap[13] = "media\\Half-Life15.mp3";
	g_pszMP3trackFileMap[14] = "media\\Half-Life14.mp3";
	g_pszMP3trackFileMap[15] = "media\\Half-Life16.mp3";
	g_pszMP3trackFileMap[16] = "media\\Suspense02.mp3";
	g_pszMP3trackFileMap[17] = "media\\Half-Life03.mp3";
	g_pszMP3trackFileMap[18] = "media\\Half-Life08.mp3";
	g_pszMP3trackFileMap[19] = "media\\Prospero02.mp3";
	g_pszMP3trackFileMap[20] = "media\\Half-Life05.mp3";
	g_pszMP3trackFileMap[21] = "media\\Prospero04.mp3";
	g_pszMP3trackFileMap[22] = "media\\Half-Life11.mp3";
	g_pszMP3trackFileMap[23] = "media\\Half-Life06.mp3";
	g_pszMP3trackFileMap[24] = "media\\Prospero03.mp3";
	g_pszMP3trackFileMap[25] = "media\\Half-Life17.mp3";
	g_pszMP3trackFileMap[26] = "media\\Prospero05.mp3";
	g_pszMP3trackFileMap[27] = "media\\Suspense05.mp3";
	g_pszMP3trackFileMap[28] = "media\\Suspense07.mp3";
	g_iMP3FirstMalloc = 29;
	g_iMP3NumTracks = 29;
	ResetCDTimes();
	if ( MP3_Init() )
		MP3_SetVolume( MP3Volume.value );
	m_bInitialized = true;
	m_bEnabled = true;
	if ( COM_CheckParm( "-nocdaudio" ) || COM_CheckParm( "-nosound" ) )
		m_bEnabled = false;
	thread->AddThreadItem( &CCDAudio::_Init );
	return 0;
}

void CCDAudio::_Init( int, int )
{
	int n;
	for ( n = 0; n < MAX_REMAP; ++n )
		m_rgRemapCD[n] = n;
	GetAudioDiskInfo();
}

void CCDAudio::Shutdown( void )
{
	if ( m_MP3.inuse )
	{
		MP3_SetPause( MP3_PAUSE );
		MP3_StopStream();
	}
	MP3_Shutdown();
	if ( !m_bInitialized )
		return;
	ResetCDTimes();
}

void CCDAudio::_CDReset( int, int )
{
	Shutdown();
	usleep( 1000000 );
	Init();
}

void CCDAudio::Reset( void )
{
	thread->AddThreadItem( &CCDAudio::_CDReset );
}

void CCDAudio::Stop( void )
{
	thread->AddThreadItem( &CCDAudio::_Stop );
}

void CCDAudio::Pause( void )
{
	if ( m_bInitialized )
		thread->AddThreadItem( &CCDAudio::_Pause );
}

void CCDAudio::Eject( void )
{
	thread->AddThreadItem( &CCDAudio::_Eject );
}

void CCDAudio::CloseDoor( void )
{
	thread->AddThreadItem( &CCDAudio::_CloseDoor );
}

void CCDAudio::GetAudioDiskInfo( void )
{
	thread->AddThreadItem( &CCDAudio::_GetAudioDiskInfo );
}

void CCDAudio::Play( int track, bool looping )
{
	m_dFadeOutTime = 0;
	thread->AddThreadItem( &CCDAudio::_Play, track, looping );
}

void CCDAudio::PlayFile( const char *filename, bool looping )
{
	m_dFadeOutTime = 0;
	strncpy( m_szPendingPlayFilename, filename, sizeof( m_szPendingPlayFilename ) );
	thread->AddThreadItem( &CCDAudio::_Play, 0, looping );
	usleep( 0 );
}

void CCDAudio::PrimeTrack( char *filename, int looping )
{
	m_dFadeOutTime = 0;
	strncpy( m_szPendingPlayFilename, filename, sizeof( m_szPendingPlayFilename ) );
	thread->AddThreadItem( &CCDAudio::_PrimeTrack, 0, looping );
	usleep( 0 );
	time_t startTime = time( NULL );
	time_t curTime = startTime;
	while ( m_bIsInMiddleOfPriming && curTime - startTime < 2000 )
	{
		usleep( 0 );
		curTime = time( NULL );
	}
}

void CCDAudio::Resume( void )
{
	if ( m_bInitialized )
		thread->AddThreadItem( &CCDAudio::_Resume );
}

void CCDAudio::SwitchToLauncher( void )
{
	thread->AddThreadItem( &CCDAudio::_SwitchToLauncher );
}

void CCDAudio::SwitchToEngine( void )
{
	thread->AddThreadItem( &CCDAudio::_SwitchToEngine );
}

void CCDAudio::FadeOut( void )
{
	if ( m_bIsPlaying )
	{
		m_dFadeOutTime = realtime + MP3FadeTime.value;
		thread->AddThreadItem( &CCDAudio::_CDUpdate );
	}
}

void CCDAudio::Frame( void )
{
	if ( !m_bEnabled )
		return;
	if ( m_flVolume != bgmvolume.value )
	{
		if ( m_flVolume != 0 )
		{
			m_flVolume = 0;
			Pause();
		}
		else
		{
			m_flVolume = 1;
			Resume();
		}
		Cvar_DirectSet( &bgmvolume, va( "%f", m_flVolume ) );
	}
	if ( !m_dFadeOutTime )
	{
		float fMP3Vol = MP3Volume.value;
		if ( fMP3Vol != m_flMP3Volume )
			m_flMP3Volume = MP3_SetVolume( fMP3Vol );
	}
	thread->AddThreadItem( &CCDAudio::_CDUpdate );
}

void CDAudio_Init( void )
{
	thread->Init();
}

void CDAudio_Shutdown( void )
{
	thread->Shutdown();
}

void CDAudio_Play( int track, int looping )
{
	cdaudio->Play( track, looping );
}

void CDAudio_Pause( void )
{
	cdaudio->Pause();
}

void CDAudio_Resume( void )
{
	cdaudio->Resume();
}

void MP3_Resume_Audio( void )
{
	cdaudio->MP3_Resume_Audio();
}

void MP3_Suspend_Audio( void )
{
	cdaudio->MP3_Suspend_Audio();
}

bool CCDAudio::MP3_PlayTrack( int trackNum, bool looping )
{
	if ( trackNum <= 1 || trackNum >= g_iMP3NumTracks )
		return false;
	if ( !m_bIsPrimed )
	{
		if ( !MP3_InitStream( trackNum, looping ) )
			return false;
	}
	m_bIsPrimed = false;
	MP3_PlayTrackFinalize( trackNum, looping );
	return true;
}

bool CCDAudio::MP3_PlayTrack( const char *filename, bool looping )
{
	if ( !m_bIsPrimed )
	{
		if ( !MP3_InitStream( filename, looping ) )
			return false;
	}
	m_bIsPrimed = false;
	MP3_PlayTrackFinalize( 0, looping );
	return true;
}

void CCDAudio::MP3_PlayTrackFinalize( int trackNum, bool looping )
{
	MP3_StartStream();
	m_MP3.inuse = true;
	m_MP3.playing = true;
	m_MP3.tracknum = trackNum;
	m_MP3.looping = looping;

	ResetCDTimes();
	m_bIsLooping = looping;
	m_nPlayTrack = trackNum;
	m_bIsPlaying = true;

	if ( !m_flMP3Volume )
		_Pause( 0, 0 );
}

static void linux_handler( int i )
{
	siglongjmp( g_mark, -1 );
}

bool CCDAudio::MP3_Init( void )
{
	MP3_ReleaseDriver();
	AIL_set_redist_directory( "redist" );

	__sighandler_t curfilter = signal( SIGSEGV, linux_handler );
	if ( !sigsetjmp( g_mark, 1 ) )
	{
		AIL_startup();
		signal( SIGSEGV, curfilter );
	}
	else
	{
		Con_Printf( "MP3 startup failed due, mp3 playback will not be available.\n" );
		return false;
	}

	AIL_set_preference( 6, 10 );
	MP3digitalDriver = AIL_open_generic_digital_driver( 22050, 16, 2, 1, RADSS_OalInstallDriver( 0, 0 ) );
	return MP3digitalDriver != NULL;
}

void CCDAudio::MP3_Shutdown( void )
{
	int i;

	MP3_StopStream();
	MP3_ReleaseDriver();
	AIL_shutdown();
	for ( i = g_iMP3FirstMalloc; i < MAX_MP3_TRACKS; i++ )
	{
		if ( g_pszMP3trackFileMap[i] )
			Mem_Free( g_pszMP3trackFileMap[i] );
	}
}

void CCDAudio::MP3_Resume_Audio( void )
{
	MP3_Init();
	if ( m_MP3.playing && m_MP3.suspended )
	{
		if ( m_MP3.tracknum )
			MP3_PlayTrack( m_MP3.tracknum, m_MP3.looping );
		else
			MP3_PlayTrack( m_MP3.trackname, m_MP3.looping );
	}
}

void CCDAudio::MP3_Suspend_Audio( void )
{
	m_MP3.playing = m_bIsPlaying;
	if ( m_bIsPlaying && MP3stream )
		m_MP3.suspended = true;
	MP3_StopStream();
	MP3_ReleaseDriver();
}

void CCDAudio::MP3_ReleaseDriver( void )
{
	if ( MP3digitalDriver )
	{
		AIL_close_digital_driver( MP3digitalDriver );
		MP3digitalDriver = NULL;
	}
}

float CCDAudio::MP3_SetVolume( float NewVol )
{
	if ( NewVol < 0.0f )
		NewVol = 0.0f;
	else if ( NewVol > 1.0f )
		NewVol = 1.0f;

	if ( NewVol != m_MP3.volume )
	{
		m_MP3.volume = NewVol;
		if ( MP3stream )
			AIL_set_sample_volume_pan( AIL_stream_sample_handle( MP3stream ), m_MP3.volume, 0.5f );
	}
	return m_MP3.volume;
}

bool CCDAudio::MP3_InitStream( int trackNum, bool looping )
{
	char fullPath[512];
	m_bIsPrimed = false;
	if ( !MP3digitalDriver )
	{
		if ( !MP3_Init() )
			return false;
	}

	FS_GetLocalPath( g_pszMP3trackFileMap[trackNum], fullPath, sizeof( fullPath ) );
	FS_GetLocalCopy( fullPath );
	_Stop( 0, 0 );
	m_dFadeOutTime = 0;

	MP3stream = AIL_open_stream( MP3digitalDriver, fullPath, 0 );
	if ( !MP3stream )
		return false;
	AIL_set_stream_user_data( MP3stream, 0, AIL_sample_playback_rate( AIL_stream_sample_handle( MP3stream ) ) );
	AIL_set_sample_volume_pan( AIL_stream_sample_handle( MP3stream ), m_MP3.volume, 0.5f );
	strcpy( m_MP3.trackname, g_pszMP3trackFileMap[trackNum] );
	if ( looping )
		MP3_Loop();
	return true;
}

bool CCDAudio::MP3_InitStream( const char *filename, bool looping )
{
	int iTrackNum;

	if ( !filename || !*filename )
		return false;

	return MP3_InitStream( MP3_GetTrack( filename ), looping );
}

void CCDAudio::MP3_StartStream( void )
{
	if ( MP3stream )
		AIL_start_stream( MP3stream );
}

void CCDAudio::MP3_StopStream( void )
{
	if ( MP3stream )
	{
		AIL_pause_stream( MP3stream, MP3_PAUSE );
		AIL_close_stream( MP3stream );
		MP3stream = NULL;
	}
	m_bIsPrimed = false;
}

void CCDAudio::MP3_Loop( void )
{
	if ( MP3stream )
		AIL_set_stream_loop_count( MP3stream, 0 );
}

void CCDAudio::MP3_SetPause( bool OnOff )
{
	if ( MP3stream )
		AIL_pause_stream( MP3stream, OnOff );
}
