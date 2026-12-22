#include <algorithm>
#include <steam/steam_api.h>
#include "quakedef.h"
#include "port.h"
#include "ivoicetweak.h"
#include "ivoicecodec.h"
#include "ivoicerecord.h"
#include "voice.h"
#include "CircularBuffer.h"
#include "voice_gain.h"
#include "voice_mixer_controls.h"
#include "voice_sound_engine_interface.h"
#include "voice_wavefile.h"

#define VOICE_MAX_FILE_SIZE (1024 * 1024)
#define VOICE_TWEAK_CHANNEL -100
#define VOICE_TWEAK_ENTITY -500

typedef struct
{
	WORD wFormatTag;
	WORD nChannels;
	DWORD nSamplesPerSec;
	DWORD nAvgBytesPerSec;
	WORD nBlockAlign;
	WORD wBitsPerSample;
	WORD cbSize;
} WAVEFORMATEX;

const WORD WAVE_FORMAT_PCM = 1;

WAVEFORMATEX g_VoiceSampleFormat = { WAVE_FORMAT_PCM, 1, VOICE_SAMPLE_RATE, VOICE_SAMPLE_RATE * 2, 2, 16, sizeof( WAVEFORMATEX ) };
cvar_t voice_dsound = { "voice_dsound", "1" };
cvar_t voice_avggain = { "voice_avggain", "0.5" };
cvar_t voice_maxgain = { "voice_maxgain", "5" };
cvar_t voice_scale = { "voice_scale", "1", FCVAR_ARCHIVE };
cvar_t voice_loopback = { "voice_loopback", "0" };
cvar_t voice_fadeouttime = { "voice_fadeouttime", "0.1" };
cvar_t voice_profile = { "voice_profile", "0" };
cvar_t voice_showchannels = { "voice_showchannels", "0" };
cvar_t voice_showincoming = { "voice_showincoming", "0" };
cvar_t voice_enable = { "voice_enable", "1", FCVAR_ARCHIVE | FCVAR_FILTERSTUFFTEXT };
cvar_t voice_forcemicrecord = { "voice_forcemicrecord", "1", FCVAR_ARCHIVE };
int g_nVoiceFadeSamples = 1;
float g_VoiceFadeMul = 1.0f;
bool g_bInTweakMode;
bool g_bVoiceAtLeastPartiallyInitted;
IMixerControls *g_pMixerControls;
const int kUncompressedSampleRate = VOICE_SAMPLE_RATE;
static double g_CompressTime;
static double g_DecompressTime;
static double g_GainTime;
static double g_UpsampleTime;
static bool g_bUsingSteamVoice = true;
static qboolean g_bLocalPlayerTalkingAck;
static float g_LocalPlayerTalkingTimeout;
CSysModule *g_hVoiceCodecDLL;
static IVoiceRecord *g_pVoiceRecord;
static IVoiceCodec *g_pEncodeCodec;
static qboolean g_bVoiceRecording;

class CVoiceTimer
{
public:
	double m_StartTime;

	void Start( void );
	void End( double *out );
};


class CVoiceChannel
{
public:
	int m_iEntity;
	CSizedCircularBuffer<VOICE_SAMPLE_RATE * 2> m_Buffer;
	double m_LastFraction;
	short m_LastSample;
	bool m_bStarved;
	float m_TimePad;
	IVoiceCodec *m_pVoiceCodec;
	CAutoGain m_AutoGain;
	CVoiceChannel *m_pNext;

	CVoiceChannel( void );
	void Init( int nEntity );
};


CVoiceChannel g_VoiceChannels[VOICE_NUM_CHANNELS];
char *g_pUncompressedFileData;
int g_nUncompressedDataBytes;
const char *g_pUncompressedDataFilename;
char *g_pDecompressedFileData;
int g_nDecompressedDataBytes;
const char *g_pDecompressedDataFilename;
char *g_pMicInputFileData;
int g_nMicInputFileBytes;
int g_CurMicInputFileByte;
double g_MicStartTime;
static int g_VoiceVolume;

inline void CVoiceTimer::Start( void )
{
	if ( voice_profile.value )
		m_StartTime = Sys_FloatTime();
}

inline void CVoiceTimer::End( double *out )
{
	if ( voice_profile.value )
		*out += Sys_FloatTime() - m_StartTime;
}

CVoiceChannel::CVoiceChannel( void )
{
	m_iEntity = -1;
	m_pVoiceCodec = NULL;
}

void CVoiceChannel::Init( int nEntity )
{
	m_iEntity = nEntity;
	m_bStarved = false;
	m_Buffer.Flush();
	m_LastSample = 0;
	m_TimePad = 0.2f;
	m_LastFraction = 0.999;
	m_AutoGain.Reset( 128, voice_maxgain.value, voice_avggain.value, voice_scale.value );
}

inline void ApplyFadeToSamples( short *pSamples, int nSamples, int fadeOffset, float fadeMul )
{
	for ( int i = 0; i < nSamples; i++ )
	{
		float percent = 1.0f - (fadeOffset + i) * fadeMul;
		pSamples[i] *= percent;
	}
}

int Voice_GetOutputData( const int iChannel, char *copyBufBytes, const int copyBufSize, const int samplePosition, const int sampleCount )
{
	CVoiceChannel *pChannel = &g_VoiceChannels[iChannel];
	short *pCopyBuf = (short *)copyBufBytes;
	int maxOutSamples = copyBufSize / 2;
	CCircularBuffer *pBuffer = &pChannel->m_Buffer;
	int nBytesToRead = pBuffer->GetReadAvailable();
	nBytesToRead = std::min( nBytesToRead, std::min( sampleCount * 2, maxOutSamples ) );
	int nSamplesGotten = pBuffer->Read( pCopyBuf, nBytesToRead ) / 2;

	int readSamplesAvail = pBuffer->GetReadAvailable() / 2;
	if ( readSamplesAvail < g_nVoiceFadeSamples )
	{
		int bufferFadeOffset = std::max( 0, nSamplesGotten + readSamplesAvail - g_nVoiceFadeSamples );
		int globalFadeOffset = std::max( 0, g_nVoiceFadeSamples - (nSamplesGotten + readSamplesAvail) );
		ApplyFadeToSamples( pCopyBuf + bufferFadeOffset, nSamplesGotten - bufferFadeOffset,
			globalFadeOffset, g_VoiceFadeMul );
	}

	if ( nSamplesGotten < sampleCount )
	{
		int wantedSampleCount = std::min( sampleCount, maxOutSamples );
		memset( pCopyBuf + nSamplesGotten, 0, (wantedSampleCount - nSamplesGotten) * 2 );
		nSamplesGotten = wantedSampleCount;
	}
	if ( pBuffer->GetReadAvailable() == 0 )
		pChannel->m_bStarved = true;
	if ( voice_showchannels.value >= 2 )
		Con_Printf( "Voice - mixed %d samples from channel %d\n", nSamplesGotten, iChannel );
	VoiceSE_MoveMouth( pChannel->m_iEntity, pCopyBuf, nSamplesGotten );
	return nSamplesGotten;
}

CVoiceChannel *GetVoiceChannel( int iChannel, qboolean bAssert )
{
	if ( iChannel < 0 || iChannel >= VOICE_NUM_CHANNELS )
		return NULL;
	return &g_VoiceChannels[iChannel];
}

void Voice_RegisterCvars( void )
{
	Cvar_RegisterVariable( &voice_loopback );
	Cvar_RegisterVariable( &voice_maxgain );
	Cvar_RegisterVariable( &voice_avggain );
	Cvar_RegisterVariable( &voice_scale );
	Cvar_RegisterVariable( &voice_fadeouttime );
	Cvar_RegisterVariable( &voice_profile );
	Cvar_RegisterVariable( &voice_showchannels );
	Cvar_RegisterVariable( &voice_showincoming );
	Cvar_RegisterVariable( &voice_enable );
	Cvar_RegisterVariable( &voice_dsound );
	Cvar_RegisterVariable( &voice_forcemicrecord );
	VoiceSE_RegisterCvars();
}

qboolean Voice_Init( const char *pCodecName, int quality )
{
	if ( !voice_enable.value )
		return false;
	Voice_Deinit();
	g_bVoiceAtLeastPartiallyInitted = true;
	if ( !VoiceSE_Init() )
		return false;
	g_bUsingSteamVoice = SteamUser() != NULL;

	if ( !g_bUsingSteamVoice && pCodecName[0] )
	{
		int rate = g_VoiceSampleFormat.nSamplesPerSec;
		g_pVoiceRecord = CreateVoiceRecord( rate );
		if ( !g_pVoiceRecord )
			Con_Printf( "Unable to initialize wave input. You won't be able to speak to other players through a microphone.\n" );

		char dllName[256];
		snprintf( dllName, sizeof( dllName ), "%s.so", pCodecName );
		if ( !g_hVoiceCodecDLL )
		{
			FS_GetLocalCopy( dllName );
			g_hVoiceCodecDLL = Sys_LoadModule( dllName );
		}

		if ( !g_hVoiceCodecDLL )
		{
			Con_Printf( "Unable to load voice codec DLL %s.  Voice disabled.\n", dllName );
			Voice_Deinit();
			return false;
		}

		CreateInterfaceFn createCodecFn;
		if ( !(createCodecFn = Sys_GetFactory( g_hVoiceCodecDLL )) )
		{
			Con_Printf( "Unable to get a factory for voice codec %s.  Voice disabled.\n", pCodecName );
			Voice_Deinit();
			return false;
		}
		g_pEncodeCodec = (IVoiceCodec *)createCodecFn( pCodecName, NULL );
		if ( !g_pEncodeCodec )
		{
			Con_Printf( "Unable to create interface for voice codec %s.  Voice disabled.\n", pCodecName );
			Voice_Deinit();
			return false;
		}
		if ( !g_pEncodeCodec->Init( quality ) )
		{
			Con_Printf( "Unable to initialize voice codec %s.  Voice disabled.\n", pCodecName );
			Voice_Deinit();
			return false;
		}

		for ( int i = 0; i < VOICE_NUM_CHANNELS; i++ )
		{
			CVoiceChannel *pChannel = GetVoiceChannel( i, true );
			pChannel->m_pVoiceCodec = (IVoiceCodec *)createCodecFn( pCodecName, NULL );
			if ( !pChannel->m_pVoiceCodec || !pChannel->m_pVoiceCodec->Init( quality ) )
			{
				Con_Printf( "Unable to get voice codec (%s) interface for channel %d.  Voice disabled.\n", pCodecName, i );
				Voice_Deinit();
				return false;
			}
		}
	}
	g_pMixerControls = GetMixerControls();
	if ( voice_forcemicrecord.value && g_pMixerControls )
		g_pMixerControls->SelectMicrophoneForWaveInput();
	return true;
}

void Voice_EndChannel( int iChannel, bool bTellVoiceSE )
{
	CVoiceChannel *pChannel = &g_VoiceChannels[iChannel];
	if ( bTellVoiceSE )
		VoiceSE_EndChannel( iChannel );
	if ( pChannel->m_iEntity >= 0 )
	{
		ClientDLL_VoiceStatus( pChannel->m_iEntity, false );
		VoiceSE_CloseMouth( pChannel->m_iEntity );
	}
	pChannel->m_iEntity = -1;
}

void Voice_NotifyFreeChannel( int iChannel )
{
	Voice_EndChannel( iChannel, false );
}

void Voice_EndAllChannels( void )
{
	for ( int i = 0; i < VOICE_NUM_CHANNELS; i++ )
		Voice_EndChannel( i, true );
}

void Voice_Deinit( void )
{
	if ( !g_bVoiceAtLeastPartiallyInitted )
		return;

	Voice_EndAllChannels();
	Voice_RecordStop();
	for ( int i = 0; i < VOICE_NUM_CHANNELS; ++i )
	{
		CVoiceChannel *pChannel = &g_VoiceChannels[i];
		if ( pChannel->m_pVoiceCodec )
		{
			pChannel->m_pVoiceCodec->Release();
			pChannel->m_pVoiceCodec = NULL;
		}
	}
	if ( g_pEncodeCodec )
	{
		g_pEncodeCodec->Release();
		g_pEncodeCodec = NULL;
	}
	if ( g_hVoiceCodecDLL )
	{
		Sys_UnloadModule( g_hVoiceCodecDLL );
		g_hVoiceCodecDLL = NULL;
	}
	if ( g_pVoiceRecord )
	{
		g_pVoiceRecord->Release();
		g_pVoiceRecord = NULL;
	}
	VoiceSE_Term();
	if ( g_pMixerControls )
	{
		g_pMixerControls->Release();
		g_pMixerControls = NULL;
	}
	g_bVoiceAtLeastPartiallyInitted = false;
}

qboolean Voice_GetLoopback( void )
{
	return voice_loopback.value != 0;
}

void Voice_LocalPlayerTalkingAck( void )
{
	if ( !g_bLocalPlayerTalkingAck )
		ClientDLL_VoiceStatus( -2, true );
	g_bLocalPlayerTalkingAck = true;
	g_LocalPlayerTalkingTimeout = 0;
}

void Voice_UpdateVoiceTweakMode( void )
{
	if ( !g_bInTweakMode )
		return;

	char uchVoiceData[2048];
	bool bFinal = false;
	int nDataLength = Voice_GetCompressedData( uchVoiceData, sizeof( uchVoiceData ), bFinal );
	Voice_AddIncomingData( VOICE_TWEAK_CHANNEL, uchVoiceData, nDataLength, 0 );
}

void Voice_Idle( float frametime )
{
	if ( !voice_enable.value )
	{
		Voice_Deinit();
		return;
	}
	if ( g_bLocalPlayerTalkingAck )
	{
		g_LocalPlayerTalkingTimeout += frametime;
		if ( g_LocalPlayerTalkingTimeout > 0.2f )
		{
			g_bLocalPlayerTalkingAck = false;
			ClientDLL_VoiceStatus( -2, false );
		}
	}

	g_nVoiceFadeSamples = std::max( (int)(VOICE_SAMPLE_RATE * voice_fadeouttime.value), 2 );
	g_VoiceFadeMul = 1.0f / (g_nVoiceFadeSamples - 1);
	if ( g_pVoiceRecord )
		g_pVoiceRecord->Idle();
	Voice_UpdateVoiceTweakMode();

	int nActive = 0;
	for ( int i = 0; i < VOICE_NUM_CHANNELS; ++i )
	{
		CVoiceChannel *pChannel = &g_VoiceChannels[i];
		if ( pChannel->m_iEntity == -1 )
			continue;
		if ( pChannel->m_bStarved && !g_bInTweakMode )
			Voice_EndChannel( i, true );
		else
		{
			float oldpad = pChannel->m_TimePad;
			pChannel->m_TimePad -= frametime;
			if ( oldpad > 0 && pChannel->m_TimePad <= 0 )
			{
				VoiceSE_StartChannel( i );
				ClientDLL_VoiceStatus( pChannel->m_iEntity, true );
				VoiceSE_InitMouth( pChannel->m_iEntity );
			}
			nActive++;
		}
	}
	if ( !nActive && !g_bInTweakMode )
		VoiceSE_EndOverdrive();
	VoiceSE_Idle( frametime );

	if ( voice_showchannels.value >= 1 )
	{
		for ( int i = 0; i < VOICE_NUM_CHANNELS; ++i )
		{
			CVoiceChannel *pChannel = &g_VoiceChannels[i];
			if ( pChannel->m_iEntity != -1 )
				Con_Printf( "Voice - chan %d, ent %d, bufsize: %d\n", i, pChannel->m_iEntity, pChannel->m_Buffer.GetReadAvailable() );
		}
	}
	if ( voice_profile.value )
	{
		Con_Printf( "Voice - compress: %7.2fu, decompress: %7.2fu, gain: %7.2fu, upsample: %7.2fu, total: %7.2fu\n",
			g_CompressTime * 1000000, g_DecompressTime * 1000000, g_GainTime * 1000000, g_UpsampleTime * 1000000,
			(g_CompressTime + g_DecompressTime + g_GainTime + g_UpsampleTime) * 1000000 );
		g_CompressTime = g_DecompressTime = g_GainTime = g_UpsampleTime = 0;
	}
}

qboolean Voice_IsRecording( void )
{
	return g_bVoiceRecording && !g_bInTweakMode;
}

static bool VoiceRecord_Start( void )
{
	if ( g_bUsingSteamVoice && SteamUser() )
	{
		SteamUser()->StartVoiceRecording();
		return true;
	}
	if ( g_pVoiceRecord )
		return g_pVoiceRecord->RecordStart();
	return false;
}

static void VoiceRecord_Stop( void )
{
	if ( g_bUsingSteamVoice && SteamUser() )
		SteamUser()->StopVoiceRecording();
	else if ( g_pVoiceRecord )
		g_pVoiceRecord->RecordStop();
}

qboolean Voice_RecordStart( const char *pUncompressedFile, const char *pDecompressedFile, const char *pMicInputFile )
{
	Voice_RecordStop();
	if ( g_pEncodeCodec )
		g_pEncodeCodec->ResetState();
	if ( pMicInputFile )
	{
		int a, b, c;
		ReadWaveFile( pMicInputFile, g_pMicInputFileData, g_nMicInputFileBytes, a, b, c );
		g_CurMicInputFileByte = 0;
		g_MicStartTime = Sys_FloatTime();
	}
	if ( pUncompressedFile )
	{
		g_pUncompressedFileData = new char[VOICE_MAX_FILE_SIZE];
		g_nUncompressedDataBytes = 0;
		g_pUncompressedDataFilename = pUncompressedFile;
	}
	if ( pDecompressedFile )
	{
		g_pDecompressedFileData = new char[VOICE_MAX_FILE_SIZE];
		g_nDecompressedDataBytes = 0;
		g_pDecompressedDataFilename = pDecompressedFile;
	}
	g_bVoiceRecording = VoiceRecord_Start();
	if ( g_bVoiceRecording )
		ClientDLL_VoiceStatus( -1, true );
	return g_bVoiceRecording;
}

qboolean Voice_RecordStop( void )
{
	if ( g_pMicInputFileData )
	{
		delete[] g_pMicInputFileData;
		g_pMicInputFileData = NULL;
	}
	if ( g_pUncompressedFileData )
	{
		WriteWaveFile( g_pUncompressedDataFilename, g_pUncompressedFileData, g_nUncompressedDataBytes,
			g_VoiceSampleFormat.wBitsPerSample, g_VoiceSampleFormat.nChannels, g_VoiceSampleFormat.nSamplesPerSec );
		delete[] g_pUncompressedFileData;
		g_pUncompressedFileData = NULL;
	}
	if ( g_pDecompressedFileData )
	{
		WriteWaveFile( g_pDecompressedDataFilename, g_pDecompressedFileData, g_nDecompressedDataBytes,
			g_VoiceSampleFormat.wBitsPerSample, g_VoiceSampleFormat.nChannels, g_VoiceSampleFormat.nSamplesPerSec );
		delete[] g_pDecompressedFileData;
		g_pDecompressedFileData = NULL;
	}
	VoiceRecord_Stop();
	if ( g_bVoiceRecording )
		ClientDLL_VoiceStatus( -1, false );
	g_bVoiceRecording = false;
	return true;
}

int Voice_GetCompressedData( char *pchDest, int nCount, qboolean bFinal )
{
	if ( g_bUsingSteamVoice )
	{
		uint32 cbCompressedWritten = 0, cbUncompressedWritten = 0;
		uint32 cbCompressed = 0, cbUncompressed = 0;
		EVoiceResult result = SteamUser()->GetAvailableVoice( &cbCompressed, &cbUncompressed,
			g_pUncompressedFileData ? kUncompressedSampleRate : 0 );
		if ( result == k_EVoiceResultOK )
		{
			SteamUser()->GetVoice( true, pchDest, nCount, &cbCompressedWritten, g_pUncompressedFileData != NULL,
				g_pUncompressedFileData, VOICE_MAX_FILE_SIZE - g_nUncompressedDataBytes, &cbUncompressedWritten, kUncompressedSampleRate );
			if ( g_pUncompressedFileData )
				g_nUncompressedDataBytes += cbUncompressedWritten;
		}
		return cbCompressedWritten;
	}
	else if ( g_pVoiceRecord && g_pEncodeCodec )
	{
		short tempData[8192];
		int gotten = g_pVoiceRecord->GetRecordedData( tempData, std::min( nCount / 2, 8192 ) );
		if ( g_pMicInputFileData )
		{
			double curtime = Sys_FloatTime();
			int nShouldGet = (int)((curtime - g_MicStartTime) * g_VoiceSampleFormat.nSamplesPerSec);
			gotten = std::min( 8192, std::min( nShouldGet, (g_nMicInputFileBytes - g_CurMicInputFileByte) / 2 ) );
			memcpy( tempData, g_pMicInputFileData + g_CurMicInputFileByte, gotten * 2 );
			g_CurMicInputFileByte += gotten * 2;
			g_MicStartTime = curtime;
		}

		CVoiceTimer timer;
		timer.Start();
		int nCompressedBytes = g_pEncodeCodec->Compress( (const char *)tempData, gotten, pchDest, nCount, bFinal != 0 );
		timer.End( &g_CompressTime );
		if ( g_pUncompressedFileData )
		{
			int nToWrite = std::min( gotten * 2, VOICE_MAX_FILE_SIZE - g_nUncompressedDataBytes );
			memcpy( g_pUncompressedFileData + g_nUncompressedDataBytes, tempData, nToWrite );
			g_nUncompressedDataBytes += nToWrite;
		}
		return nCompressedBytes;
	}
	return 0;
}

int VoiceTweak_GetSpeakingVolume( void )
{
	return g_VoiceVolume;
}

int Voice_AssignChannel( int nEntity )
{
	if ( g_bInTweakMode )
		return -2;
	int iFree = -1;
	for ( int i = 0; i < VOICE_NUM_CHANNELS; ++i )
	{
		CVoiceChannel *pChannel = &g_VoiceChannels[i];
		if ( pChannel->m_iEntity == nEntity )
			return i;
		if ( pChannel->m_iEntity == -1 )
		{
			if ( pChannel->m_pVoiceCodec )
				pChannel->m_pVoiceCodec->ResetState();
			iFree = i;
			break;
		}
	}
	if ( iFree == -1 )
		return -1;
	CVoiceChannel *pChannel = &g_VoiceChannels[iFree];
	pChannel->Init( nEntity );
	VoiceSE_StartOverdrive();
	return iFree;
}

int Voice_GetChannel( int nEntity )
{
	for ( int i = 0; i < VOICE_NUM_CHANNELS; ++i )
	{
		if ( g_VoiceChannels[i].m_iEntity == nEntity )
			return i;
	}
	return -1;
}

double UpsampleIntoBuffer( const short *pSrc, int nSrcSamples, CCircularBuffer *pBuffer, double startFraction, double rate )
{
	double maxFraction = nSrcSamples - 1;
	while ( 1 )
	{
		if ( startFraction >= maxFraction )
			break;
		int iSample = (int)startFraction;
		double frac = startFraction - floor( startFraction );
		double val1 = pSrc[iSample];
		double val2 = pSrc[iSample + 1];
		short newSample = (short)(val1 + (val2 - val1) * frac);
		pBuffer->Write( &newSample, sizeof( newSample ) );
		startFraction += rate;
	}
	return startFraction - floor( startFraction );
}

int Voice_AddIncomingData( int nChannel, const char *pchData, int nCount, int iSequenceNumber )
{
	if ( g_bInTweakMode )
	{
		g_VoiceVolume = 0;
		if ( nChannel != VOICE_TWEAK_CHANNEL )
			return 0;
		nChannel = 0;
	}
	if ( !nCount )
		return 0;
	CVoiceChannel *pChannel = GetVoiceChannel( nChannel, true );
	if ( !pChannel )
		return 0;
	pChannel->m_bStarved = false;

	CVoiceTimer timer;
	timer.Start();
	char decompressed[8192];
	int nDecompressed = 0;
	if ( g_bUsingSteamVoice )
	{
		uint32 nBytesWritten = 0;
		EVoiceResult result = SteamUser()->DecompressVoice( pchData, nCount, decompressed, sizeof( decompressed ),
			&nBytesWritten, VOICE_SAMPLE_RATE );
		if ( result != k_EVoiceResultOK )
			return 0;
		nDecompressed = nBytesWritten / sizeof( short );
		if ( !nBytesWritten )
			return 0;
	}
	else if ( pChannel->m_pVoiceCodec )
		nDecompressed = pChannel->m_pVoiceCodec->Decompress( pchData, nCount, decompressed, sizeof( decompressed ) );

	if ( g_bInTweakMode )
	{
		short *data = (short *)decompressed;
		for ( int i = 0; i < nDecompressed; ++i )
			g_VoiceVolume = std::max( g_VoiceVolume, abs( data[i] ) );
		g_VoiceVolume &= 0xfe00;
	}
	timer.End( &g_DecompressTime );
	timer.Start();
	pChannel->m_AutoGain.ProcessSamples( (short *)decompressed, nDecompressed );
	timer.End( &g_GainTime );

	timer.Start();
	pChannel->m_LastFraction = UpsampleIntoBuffer( (short *)decompressed, nDecompressed, &pChannel->m_Buffer,
		pChannel->m_LastFraction, (double)g_VoiceSampleFormat.nSamplesPerSec / VOICE_SAMPLE_RATE );
	// This saved value uses a signed byte indexed by the sample count.
	pChannel->m_LastSample = decompressed[nDecompressed];
	timer.End( &g_UpsampleTime );

	if ( g_pDecompressedFileData )
	{
		int nToWrite = std::min( nDecompressed * 2, VOICE_MAX_FILE_SIZE - g_nDecompressedDataBytes );
		memcpy( g_pDecompressedFileData + g_nDecompressedDataBytes, decompressed, nToWrite );
		g_nDecompressedDataBytes += nToWrite;
	}

	if ( voice_showincoming.value )
		Con_Printf( "Voice - %d incoming samples added to channel %d\n", nDecompressed, nChannel );
	return nChannel;
}

void Voice_FlushChannel( int nChannel )
{
	if ( nChannel < 0 || nChannel >= VOICE_NUM_CHANNELS )
		return;
	g_VoiceChannels[nChannel].m_Buffer.Flush();
}

int VoiceTweak_StartVoiceTweakMode( void )
{
	if ( g_bInTweakMode || !g_pMixerControls )
		return 0;
	Voice_EndAllChannels();
	Voice_RecordStart( NULL, NULL, NULL );
	Voice_AssignChannel( VOICE_TWEAK_ENTITY );
	g_bInTweakMode = true;
	return 1;
}

void VoiceTweak_EndVoiceTweakMode( void )
{
	if ( g_bInTweakMode )
	{
		g_bInTweakMode = false;
		Voice_RecordStop();
	}
}

void VoiceTweak_SetControlFloat( VoiceTweakControl iControl, float value )
{
	if ( !g_pMixerControls )
		return;
	if ( iControl == MicrophoneVolume )
		g_pMixerControls->SetValue_Float( IMixerControls::MicVolume, value );
	else if ( iControl == OtherSpeakerScale )
		voice_scale.value = value;
	else if ( iControl == MicBoost )
		g_pMixerControls->SetValue_Float( IMixerControls::MicBoost, value );
}

float VoiceTweak_GetControlFloat( VoiceTweakControl iControl )
{
	if ( !g_pMixerControls )
		return 0;
	if ( iControl == MicrophoneVolume )
	{
		float value = 1.0f;
		g_pMixerControls->GetValue_Float( IMixerControls::MicVolume, value );
		return value;
	}
	else if ( iControl == OtherSpeakerScale )
		return voice_scale.value;
	else if ( iControl == MicBoost )
	{
		float value = 1.0f;
		g_pMixerControls->GetValue_Float( IMixerControls::MicBoost, value );
		return value;
	}
	return 1.0f;
}

IVoiceTweak g_VoiceTweakAPI =
{
	VoiceTweak_StartVoiceTweakMode,
	VoiceTweak_EndVoiceTweakMode,
	VoiceTweak_SetControlFloat,
	VoiceTweak_GetControlFloat,
	VoiceTweak_GetSpeakingVolume
};
