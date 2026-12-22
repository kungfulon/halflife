#include <algorithm>
#include "quakedef.h"
#include "voice.h"
#include "voice_sound_engine_interface.h"

class VoiceSE_SFX
{
public:
	sfx_t m_SFX;
	sfxcache_t m_SFXCache;
	short m_PrevUpsampleValue;
};


static VoiceSE_SFX g_VoiceSE_SFX[VOICE_NUM_CHANNELS];
static float g_VoiceOverdriveDuration;
static bool g_bVoiceOverdriveOn;
static cvar_t voice_overdrive = { "voice_overdrive", "2" };
static cvar_t voice_overdrivefadetime = { "voice_overdrivefadetime", "0.4" };

int VoiceSE_GetSoundDataCallback( struct sfxcache_s *pCache, char *pCopyBuf, int maxOutDataSize, int samplePos, int sampleCount )
{
	int i, j;
	for ( i = 0; i < VOICE_NUM_CHANNELS; ++i )
	{
		VoiceSE_SFX *pChannel = &g_VoiceSE_SFX[i];
		if ( pCache == &pChannel->m_SFXCache )
		{
			int count = Voice_GetOutputData( i, pCopyBuf, maxOutDataSize, samplePos, sampleCount >> 1 );
			short *pSamples = (short *)pCopyBuf;
			int count2x = count << 1;
			for ( i = count2x - 1, j = count - 1; j > 0; i -= 2, j-- )
			{
				pSamples[i] = pSamples[j];
				pSamples[i - 1] = (pSamples[j] + pSamples[j - 1]) >> 1;
			}
			if ( count2x > 1 )
			{
				pSamples[1] = pSamples[0];
				pSamples[0] = (pSamples[0] + pChannel->m_PrevUpsampleValue) >> 1;
			}
			pChannel->m_PrevUpsampleValue = pSamples[count2x - 1];
			return count * 2;
		}
	}
	return 0;
}

void VoiceSE_RegisterCvars( void )
{
	Cvar_RegisterVariable( &voice_overdrive );
	Cvar_RegisterVariable( &voice_overdrivefadetime );
}

bool VoiceSE_Init( void )
{
	if ( !sound_started )
		return false;

	Q_memset( g_VoiceSE_SFX, 0, sizeof( g_VoiceSE_SFX ) );
	for ( int i = 0; i < VOICE_NUM_CHANNELS; i++ )
	{
		VoiceSE_SFX *pChannel = &g_VoiceSE_SFX[i];
		pChannel->m_SFXCache.length = 0x40000000;
		pChannel->m_SFXCache.loopstart = (int)VoiceSE_GetSoundDataCallback;
		pChannel->m_SFXCache.speed = VOICE_SAMPLE_RATE * 2;
		pChannel->m_SFXCache.width = 2;
	}
	return true;
}

void VoiceSE_Term( void )
{
}

void VoiceSE_Idle( float frametime )
{
	if ( g_bVoiceOverdriveOn )
	{
		if ( g_VoiceOverdriveDuration == voice_overdrivefadetime.value )
			return;
		g_VoiceOverdriveDuration = std::min( g_VoiceOverdriveDuration + frametime, voice_overdrivefadetime.value );
	}
	else
	{
		if ( g_VoiceOverdriveDuration == 0 )
			return;
		g_VoiceOverdriveDuration = std::max( g_VoiceOverdriveDuration - frametime, 0.0f );
	}

	float percent = 0.5 - 0.5 * cos( g_VoiceOverdriveDuration / voice_overdrivefadetime.value * 3.1415926535 );
	g_SND_VoiceOverdrive = 1.0f + (voice_overdrive.value - 1.0f) * percent;
}

void VoiceSE_StartChannel( int iChannel )
{
	if ( iChannel < 0 || iChannel >= VOICE_NUM_CHANNELS )
		return;

	VoiceSE_SFX *pChannel = &g_VoiceSE_SFX[iChannel];
	pChannel->m_PrevUpsampleValue = 0;
	sfx_t *sfx = &pChannel->m_SFX;
	Q_memset( sfx, 0, sizeof( *sfx ) );
	Q_strcpy( sfx->name, "?VoiceData" );
	S_StartDynamicSound( cl.viewentity, iChannel + 7, sfx, vec3_origin, 1.0f, 1.0f, 0, 100 );
}

void VoiceSE_EndChannel( int iChannel )
{
	S_StopSound( cl.viewentity, iChannel + 7 );
}

sfxcache_t *VoiceSE_GetSFXCache( sfx_t *pSFX )
{
	for ( int i = 0; i < VOICE_NUM_CHANNELS; ++i )
	{
		VoiceSE_SFX *pChannel = &g_VoiceSE_SFX[i];
		if ( &pChannel->m_SFX == pSFX )
			return &pChannel->m_SFXCache;
	}
	return NULL;
}

void VoiceSE_StartOverdrive( void )
{
	g_bVoiceOverdriveOn = true;
}

void VoiceSE_EndOverdrive( void )
{
	g_bVoiceOverdriveOn = false;
}

void VoiceSE_InitMouth( int entnum )
{
	SND_ForceInitMouth( entnum );
}

void VoiceSE_CloseMouth( int entnum )
{
	SND_ForceCloseMouth( entnum );
}

void VoiceSE_MoveMouth( int entnum, short *pSamples, int nSamples )
{
	SND_MoveMouth16( entnum, pSamples, nSamples );
}

void VoiceSE_NotifyFreeChannel( int iChannel )
{
	Voice_NotifyFreeChannel( iChannel - 7 );
}
