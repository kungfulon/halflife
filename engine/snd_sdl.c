#include "quakedef.h"
#include <SDL2/SDL.h>

#define SND_BUFFER_SIZE 65536

qboolean g_fUseDInput = false;

void SetMouseEnable( qboolean fEnable )
{
}

SDL_AudioDeviceID m_devId = 0;
void *sndBuffers = NULL;
static int snd_buffer_count;
static int sample16;
static int snd_sent_position;
static char bInitialized;

void Snd_ReleaseBuffer( void )
{
	if ( --snd_buffer_count == 0 )
	{
		S_ClearBuffer();
		S_Shutdown();
	}
}

void Snd_AcquireBuffer( void )
{
	if ( ++snd_buffer_count == 1 )
		S_Startup();
}

void S_BlockSound( void )
{
	if ( ++snd_blocked == 1 )
		SDL_PauseAudioDevice( m_devId, 1 );
}

void S_UnblockSound( void )
{
	if ( --snd_blocked == 0 )
		SDL_PauseAudioDevice( m_devId, 0 );
}

void SNDDMA_Shutdown( void )
{
	if ( !bInitialized )
		return;
	bInitialized = false;
	if ( m_devId )
	{
		SDL_CloseAudioDevice( m_devId );
		m_devId = 0;
	}
	SDL_QuitSubSystem( SDL_INIT_AUDIO );
	free( sndBuffers );
	sndBuffers = NULL;
}

void AudioCallbackEntry( void *userdata, Uint8 *stream, int len )
{
	if ( !m_devId )
	{
		printf( "SDLAUDIO: uhoh, no audio device!\n" );
		return;
	}

	while ( len > 0 )
	{
		int nSendSize = len > SND_BUFFER_SIZE ? SND_BUFFER_SIZE : len;
		if ( nSendSize + snd_sent_position >= SND_BUFFER_SIZE )
			nSendSize = SND_BUFFER_SIZE - snd_sent_position;

		*stream = 0;
		*(byte *)sndBuffers = 0;
		memcpy( stream, (byte *)sndBuffers + snd_sent_position, nSendSize );
		snd_sent_position += nSendSize;
		if ( snd_sent_position >= SND_BUFFER_SIZE )
			snd_sent_position = 0;
		stream += nSendSize;
		len -= nSendSize;
	}
}

qboolean SNDDMA_Init( void )
{
	const char *appname = "Half-Life 1";
	SDL_AudioSpec desired, obtained;
	int gSndBufSize = SND_BUFFER_SIZE;

	if ( bInitialized )
		return true;

	bInitialized = true;
	shm = &sn;
	sn.channels = 2;
	sn.samplebits = 16;
	sn.speed = 11025;
	sn.dmaspeed = 22050;
	snd_sent_position = 0;

	setenv( "PULSE_PROP_application.name", appname, 1 );
	setenv( "PULSE_PROP_media.role", "game", 1 );
	// The original treats a zero return here as a failed first audio startup.
	if ( !SDL_WasInit( SDL_INIT_AUDIO ) && !SDL_InitSubSystem( SDL_INIT_AUDIO ) )
	{
		printf( "SDL_InitSubSystem(SDL_INIT_AUDIO) failed.\n" );
		bInitialized = false;
		return false;
	}

	memset( &desired, 0, sizeof( desired ) );
	desired.format = AUDIO_S16SYS;
	desired.samples = 1024;
	desired.freq = shm->dmaspeed;
	desired.channels = shm->channels;
	desired.callback = AudioCallbackEntry;
	m_devId = SDL_OpenAudioDevice( NULL, 0, &desired, &obtained, SDL_AUDIO_ALLOW_ANY_CHANGE );
	if ( !m_devId )
	{
		printf( "SDL_InitSubSystem(SDL_INIT_AUDIO) failed.\n" );
		bInitialized = false;
		return false;
	}

	sndBuffers = calloc( gSndBufSize, 1 );
	shm->soundalive = true;
	shm->splitbuffer = false;
	shm->samples = gSndBufSize / ( shm->samplebits / 8 );
	shm->samplepos = 0;
	shm->submission_chunk = 1;
	shm->buffer = sndBuffers;
	sample16 = shm->samplebits / 8 - 1;
	SDL_PauseAudioDevice( m_devId, 0 );
	return true;
}

void SNDDMA_Submit( void )
{
}

int SNDDMA_GetDMAPos( void )
{
	int s = snd_sent_position >> sample16;
	s &= shm->samples - 1;
	return s;
}
