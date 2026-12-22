#include "engine_common.h"
#include "client.h"
#include "zone.h"
#include "cvar.h"
#define HL_ENGINE_VOICE_MIXER
#include "sound.h"
#undef HL_ENGINE_VOICE_MIXER
#include "Sequence.h"
#include "conprint.h"
#include "mem.h"
#include "port.h"

#define CLIP_SAMPLE(v) do { \
	if ( (v) > 32767 ) (v) = 32767; \
	else if ( (v) < -32768 ) (v) = -32768; \
} while ( 0 )

#define PAINTBUFFER_SIZE 512
#define VOICE_LENGTH 0x40000000
#define MAX_SENTENCES 2048
#define MAX_SENTENCE_WORDS 32
#define MAX_VOX_CHANNELS 16

int32 RandomLong( int32 lLow, int32 lHigh );
byte *COM_LoadFileForMe( char *filename, int *pLength );
portable_samplepair_t paintbuffer[1026];
int snd_scaletable[32][256];
int *snd_p;
int snd_linear_count;
int snd_vol;
short int *snd_out;
float g_SND_VoiceOverdrive = 1.0f;
static int s_careerAudioPaused;

void SetCareerAudioState( int paused )
{
	s_careerAudioPaused = paused;
}

void CareerAudio_Command_f( void )
{
	SetCareerAudioState( 0 );
}

void Snd_WriteLinearBlastStereo16( void )
{
	int i, val;

	for ( i = 0; i < snd_linear_count; i += 2 )
	{
		val = ( snd_p[i] * snd_vol ) >> 8;
		if ( val > 0x7fff )
			snd_out[i] = 0x7fff;
		else if ( val < -32768 )
			snd_out[i] = -32768;
		else
			snd_out[i] = val;

		val = ( snd_p[i + 1] * snd_vol ) >> 8;
		if ( val > 0x7fff )
			snd_out[i + 1] = 0x7fff;
		else if ( val < -32768 )
			snd_out[i + 1] = -32768;
		else
			snd_out[i + 1] = val;
	}
}

void S_TransferStereo16( int end )
{
	int lpos, lpaintedtime;
	DWORD *pbuf;
	int endtime;

	snd_vol = volume.value * 256;
	snd_p = (int *)paintbuffer;
	lpaintedtime = paintedtime * 2;
	endtime = end * 2;
	pbuf = (DWORD *)shm->buffer;
	while ( lpaintedtime < endtime )
	{
		lpos = lpaintedtime & ( ( shm->samples >> 1 ) - 1 );
		snd_out = (short *)( pbuf + lpos );
		snd_linear_count = ( shm->samples >> 1 ) - lpos;
		if ( snd_linear_count > endtime - lpaintedtime )
			snd_linear_count = endtime - lpaintedtime;
		snd_linear_count <<= 1;
		Snd_WriteLinearBlastStereo16();
		snd_p += snd_linear_count;
		lpaintedtime += snd_linear_count >> 1;
	}
}

void S_TransferPaintBuffer( int endtime )
{
	S_TransferStereo16( endtime );
}

void S_FreeChannel( channel_t *ch )
{
	if ( ch->entchannel == CHAN_STREAM )
	{
		int i = ( (byte *)ch - (byte *)channels ) / sizeof( channel_t );
		Wavstream_Close( i );
		Cache_Free( &ch->sfx->cache );
	}
	else if ( ch->entchannel >= CHAN_NETWORKVOICE_BASE && ch->entchannel <= CHAN_NETWORKVOICE_END )
	{
		void VoiceSE_NotifyFreeChannel( int iChannel );
		VoiceSE_NotifyFreeChannel( ch->entchannel );
	}

	if ( ch->isentence >= 0 )
		rgrgvoxword[ch->isentence][0].sfx = NULL;
	ch->isentence = -1;
	ch->sfx = NULL;
	SND_CloseMouth( ch );
}

qboolean S_CheckWavEnd( channel_t *ch, sfxcache_t **psc, int ltime, int ichan )
{
	sfxcache_t *sc = *psc;

	if ( sc->length == VOICE_LENGTH )
		return false;
	if ( sc->loopstart >= 0 )
	{
		ch->pos = sc->loopstart;
		ch->end = ltime + sc->length - ch->pos;
		if ( ch->isentence >= 0 )
			rgrgvoxword[ch->isentence][ch->iword].samplefrac = 0;
		return false;
	}
	if ( ch->entchannel == CHAN_STREAM )
	{
		if ( wavstreams[ichan].csamplesplayed >= wavstreams[ichan].info.samples )
		{
			S_FreeChannel( ch );
			return true;
		}
		else
		{
			Wavstream_GetNextChunk( ch, ch->sfx );
			ch->pos = 0;
			ch->end = ltime + sc->length;
			return false;
		}
	}
	else if ( ch->isentence >= 0 )
	{
		sfx_t *sfx = rgrgvoxword[ch->isentence][ch->iword].sfx;
		if ( sfx )
		{
			if ( !rgrgvoxword[ch->isentence][ch->iword].fKeepCached )
				Cache_Free( &sfx->cache );
		}
		sfx = rgrgvoxword[ch->isentence][ch->iword + 1].sfx;
		ch->sfx = sfx;
		if ( ch->sfx )
		{
			sc = *psc = S_LoadSound( ch->sfx, ch );
			if ( sc )
			{
				ch->pos = 0;
				ch->end = ltime + sc->length;
				ch->iword++;
				VOX_TrimStartEndTimes( ch, sc );
				return false;
			}
		}
	}
	S_FreeChannel( ch );
	return true;
}

void S_MixChannelsToPaintbuffer( int end, int fPaintHiresSounds, int voiceOnly )
{
	int i;
	channel_t *ch;
	sfxcache_t *sc;
	int ltime, count, pitch, timecompress, fhitend;
	int hires = fPaintHiresSounds ? 1 : 0;
	int offset, chend, bVoice;
	portable_samplepair_t *pout;

	for ( i = 0, ch = channels; i < total_channels; i++, ch++ )
	{
		if ( !ch->sfx )
			continue;

		// Active channels must have a loadable cache before entering the mixer.
		sc = S_LoadSound( ch->sfx, ch );
		bVoice = sc->length == VOICE_LENGTH;
		if ( bVoice )
		{
			if ( !voiceOnly )
				continue;
		}
		else if ( voiceOnly )
			continue;

		if ( !ch->leftvol && !ch->rightvol )
		{
			if ( sc->loopstart < 0 )
				S_FreeChannel( ch );
			continue;
		}
		if ( !sc )
			continue;

		if ( fPaintHiresSounds )
		{
			if ( sc->speed <= shm->speed )
				continue;
		}
		else if ( sc->speed != shm->speed )
			continue;

		ltime = paintedtime;
		pitch = ch->pitch;
		if ( ch->isentence >= 0 )
		{
			if ( rgrgvoxword[ch->isentence][ch->iword].pitch > 0 )
				pitch += rgrgvoxword[ch->isentence][ch->iword].pitch - PITCH_NORM;
			timecompress = rgrgvoxword[ch->isentence][ch->iword].timecompress;
		}
		else
			timecompress = 0;

		fhitend = 0;
		while ( !fhitend && ltime < end )
		{
			if ( fPaintHiresSounds )
				chend = ch->end - sc->length + ( sc->length >> 1 );
			else
				chend = ch->end;
			count = chend < end ? chend - ltime : end - ltime;
			if ( bVoice )
			{
				if ( sc->width != 2 || sc->stereo )
				{
					fhitend = 1;
					continue;
				}
			}
			count *= 1 << hires;
			offset = ltime - paintedtime;
			offset *= 1U << hires;
			if ( count > 0 && sc->width == 1 && ch->entnum > 0 &&
				( ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_STREAM ) )
				SND_MoveMouth( ch, sc, count );

			if ( count > 0 )
			{
				int oldleft, oldright;
				pout = paintbuffer;
				oldleft = ch->leftvol;
				oldright = ch->rightvol;
				if ( !bVoice )
				{
					ch->leftvol /= g_SND_VoiceOverdrive;
					ch->rightvol /= g_SND_VoiceOverdrive;
				}
				if ( sc->width == 1 )
				{
					if ( ( pitch != PITCH_NORM || timecompress ) && ch->isentence >= 0 )
						fhitend = VOX_FPaintPitchChannelFrom8Offs( pout, ch, sc, count, pitch, timecompress, offset );
					else if ( ltime == paintedtime )
						SND_PaintChannelFrom8( ch, sc, count );
					else
						SND_PaintChannelFrom8Offs( pout, ch, sc, count, offset );
				}
				else
				{
					char copyBuf[4096];
					short *pSrcData;
					if ( bVoice )
					{
						// The voice cache stores its i386 read callback in loopstart.
						pSrcData = (short *)copyBuf;
						count = ((GetSoundDataFn)sc->loopstart)( sc, copyBuf, sizeof( copyBuf ), ch->pos, count );
					}
					else
						pSrcData = (short *)sc->data + ch->pos;
					SND_PaintChannelFrom16Offs( pout, ch, pSrcData, count, offset, voiceOnly != 0 );
				}
				ch->leftvol = oldleft;
				ch->rightvol = oldright;
				ltime += count >> hires;
				if ( ch->entchannel == CHAN_STREAM )
					wavstreams[i].csamplesplayed += count;
			}

			if ( ltime >= chend || fhitend )
			{
				fhitend = 0;
				if ( S_CheckWavEnd( ch, &sc, ltime, i ) )
					break;
			}
		}
	}
}

void S_PaintChannels( int endtime )
{
	int end, count;
	static portable_samplepair_t paintprev, rearpaintprev;

	while ( paintedtime < endtime )
	{
		end = endtime;
		if ( endtime - paintedtime > PAINTBUFFER_SIZE )
			end = paintedtime + PAINTBUFFER_SIZE;
		count = end - paintedtime;
		Q_memset( paintbuffer, 0, count * sizeof( *paintbuffer ) );

		if ( !cl.paused && !s_careerAudioPaused )
			S_MixChannelsToPaintbuffer( end, 0, 0 );

		{
			int i, j, count2x;
			count2x = count * 2;
			if ( !hisound.value )
				SX_RoomFX( count, 1, 1 );

			for ( i = count - 1, j = count2x - 1; i > 0; i--, j -= 2 )
			{
				paintbuffer[j] = paintbuffer[i];
				paintbuffer[j - 1].left = ( paintbuffer[i].left + paintbuffer[i - 1].left ) >> 1;
				paintbuffer[j - 1].right = ( paintbuffer[i].right + paintbuffer[i - 1].right ) >> 1;
			}
			paintbuffer[1] = paintbuffer[0];
			paintbuffer[0].left = ( paintprev.left + paintbuffer[0].left ) >> 1;
			paintbuffer[0].right = ( paintprev.right + paintbuffer[0].right ) >> 1;
			paintprev = paintbuffer[count2x - 1];

			if ( hisound.value > 0 )
			{
				if ( !cl.paused && !s_careerAudioPaused )
					S_MixChannelsToPaintbuffer( end, 1, 0 );
				SX_RoomFX( count2x, 1, 1 );
			}
			if ( !cl.paused && !s_careerAudioPaused )
				S_MixChannelsToPaintbuffer( end, 1, 1 );
		}

		if ( s_rawend >= paintedtime )
		{
			int i, s, stop = min( end, s_rawend );
			for ( i = paintedtime; i < stop; i++ )
			{
				s = i & ( MAX_RAW_SAMPLES - 1 );
				paintbuffer[i - paintedtime].left += s_rawsamples[s].left / 2;
				paintbuffer[i - paintedtime].right += s_rawsamples[s].right / 2;
			}
		}

		S_TransferPaintBuffer( end );
		paintedtime = end;
	}
}

void SND_InitScaletable( void )
{
	int i, j;

	for ( i = 0; i < 32; i++ )
		for ( j = 0; j < 256; j++ )
			snd_scaletable[i][j] = ( (signed char)j ) * i * 8;
}

void SND_PaintChannelFrom8( channel_t *ch, sfxcache_t *sc, int count )
{
	int data, *lscale, *rscale;
	unsigned char *sfx;
	int i;

	if ( ch->leftvol > 255 )
		ch->leftvol = 255;
	if ( ch->rightvol > 255 )
		ch->rightvol = 255;
	lscale = snd_scaletable[ch->leftvol >> 3];
	rscale = snd_scaletable[ch->rightvol >> 3];
	sfx = sc->data + ch->pos;

	for ( i = 0; i < count; i++ )
	{
		data = sfx[i];
		paintbuffer[i].left += lscale[data];
		paintbuffer[i].right += rscale[data];
	}
	ch->pos += count;
}

void SND_PaintChannelFrom8Offs( portable_samplepair_t *paintbuffer, channel_t *ch, sfxcache_t *sc, int count, int offset )
{
	int data, *lscale, *rscale;
	unsigned char *sfx;
	int i;
	portable_samplepair_t *pbuffer;

	pbuffer = paintbuffer + offset;
	if ( ch->leftvol > 255 )
		ch->leftvol = 255;
	if ( ch->rightvol > 255 )
		ch->rightvol = 255;
	lscale = snd_scaletable[ch->leftvol >> 3];
	rscale = snd_scaletable[ch->rightvol >> 3];
	sfx = sc->data + ch->pos;

	for ( i = 0; i < count; i++ )
	{
		data = sfx[i];
		pbuffer[i].left += lscale[data];
		pbuffer[i].right += rscale[data];
	}
	ch->pos += count;
}

void SND_PaintChannelFrom16Offs( portable_samplepair_t *paintbuffer, channel_t *ch, short *sfx, int count, int offset, int bVoice )
{
	int data, left, right, leftvol, rightvol, i;
	portable_samplepair_t *pbuffer;

	pbuffer = paintbuffer + offset;

	leftvol = ch->leftvol;
	rightvol = ch->rightvol;
	for ( i = 0; i < count; i++ )
	{
		data = sfx[i];
		left = ( data * leftvol ) >> 8;
		right = ( data * rightvol ) >> 8;
		pbuffer[i].left += left;
		pbuffer[i].right += right;
	}
	ch->pos += count;
}

typedef short sample_t;

typedef struct dlyline_s
{
	int cdelaysamplesmax;
	int lp;
	int idelayinput;
	int idelayoutput;
	int idelayoutputxf;
	int xfade;
	int delaysamples;
	int delayfeed;
	int lp0;
	int lp1;
	int lp2;
	int mod;
	int modcur;
	HANDLE hdelayline;
	sample_t *lpdelayline;
} dlyline_t;

dlyline_t rgsxdly[4];
int rgsxlp[10];
int sxamodl;
int sxamodr;
int sxamodlt;
int sxamodrt;
int sxmod1;
int sxmod2;
int sxmod1cur;
int sxmod2cur;
cvar_t sxdly_delay = { "room_delay", "0" };
cvar_t sxdly_feedback = { "room_feedback", "0.2" };
cvar_t sxdly_lp = { "room_dlylp", "1.0" };
float sxdly_delayprev;
cvar_t sxrvb_size = { "room_size", "0" };
cvar_t sxrvb_feedback = { "room_refl", "0.7" };
cvar_t sxrvb_lp = { "room_rvblp", "1.0" };
float sxrvb_sizeprev;
cvar_t sxste_delay = { "room_left", "0" };
float sxste_delayprev;
cvar_t sxmod_lowpass = { "room_lp", "0" };
cvar_t sxmod_mod = { "room_mod", "0" };
cvar_t sxroom_type = { "room_type", "0" };
cvar_t sxroomwater_type = { "waterroom_type", "14" };
float sxroom_typeprev;
cvar_t sxroom_off = { "room_off", "0", FCVAR_ARCHIVE };
int sxhires = 0;
int sxhiresprev = 0;

void SXDLY_Free( int idelay );

void SX_Init( void )
{
	Q_memset( rgsxdly, 0, sizeof( rgsxdly ) );
	Q_memset( rgsxlp, 0, sizeof( rgsxlp ) );
	sxdly_delayprev = -1;
	sxrvb_sizeprev = -1;
	sxste_delayprev = -1;
	sxroom_typeprev = -1;
	sxhires = hisound.value != 0;
	sxhiresprev = sxhires;
	sxamodl = sxamodr = 255;
	sxamodlt = sxamodrt = 255;
	if ( shm )
	{
		sxmod1 = 350 * ( shm->speed / 11025 );
		sxmod2 = 450 * ( shm->speed / 11025 );
	}
	sxmod1cur = sxmod1;
	sxmod2cur = sxmod2;

	Cvar_RegisterVariable( &sxdly_delay );
	Cvar_RegisterVariable( &sxdly_feedback );
	Cvar_RegisterVariable( &sxdly_lp );
	Cvar_RegisterVariable( &sxrvb_size );
	Cvar_RegisterVariable( &sxrvb_feedback );
	Cvar_RegisterVariable( &sxrvb_lp );
	Cvar_RegisterVariable( &sxste_delay );
	Cvar_RegisterVariable( &sxmod_lowpass );
	Cvar_RegisterVariable( &sxmod_mod );
	Cvar_RegisterVariable( &sxroom_type );
	Cvar_RegisterVariable( &sxroomwater_type );
	Cvar_RegisterVariable( &sxroom_off );
}

void SX_Free( void )
{
	int i;
	SXDLY_Free( 0 );
	for ( i = 1; i <= 2; i++ )
		SXDLY_Free( i );
	SXDLY_Free( 3 );
}

typedef char *HPSTR;

qboolean SXDLY_Init( int idelay, float delay )
{
	int cbsamples;
	HANDLE hData;
	HPSTR lpData;
	dlyline_t *pdly = &rgsxdly[idelay];

	if ( delay > 0.4 )
		delay = 0.4;
	if ( pdly->lpdelayline )
	{
		free( pdly->hdelayline );
		pdly->hdelayline = NULL;
		pdly->lpdelayline = NULL;
	}
	if ( !delay )
		return true;
	pdly->cdelaysamplesmax = ( (int)( delay * shm->speed ) << sxhires ) + 1;
	cbsamples = pdly->cdelaysamplesmax * sizeof( sample_t );
	hData = malloc( cbsamples );
	if ( !hData )
	{
		Con_SafePrintf( "Sound FX: Out of memory.\n" );
		return false;
	}
	lpData = hData;
	Q_memset( lpData, 0, cbsamples );
	pdly->hdelayline = hData;
	pdly->lpdelayline = (sample_t *)lpData;
	pdly->idelayinput = 0;
	pdly->idelayoutput = pdly->cdelaysamplesmax - pdly->delaysamples;
	pdly->xfade = 0;
	pdly->lp = 1;
	pdly->modcur = pdly->mod = 0;
	pdly->lp0 = pdly->lp1 = pdly->lp2 = 0;
	return true;
}

void SXDLY_Free( int idelay )
{
	dlyline_t *pdly = &rgsxdly[idelay];
	if ( pdly->lpdelayline )
	{
		free( pdly->hdelayline );
		pdly->hdelayline = NULL;
		pdly->lpdelayline = NULL;
	}
}

void SXDLY_CheckNewStereoDelayVal( void )
{
	dlyline_t *pdly = &rgsxdly[3];
	int delaysamples;

	if ( sxste_delay.value != sxste_delayprev )
	{
		if ( !sxste_delay.value )
		{
			SXDLY_Free( 3 );
			sxste_delayprev = 0;
			return;
		}

		delaysamples = (int)( min( sxste_delay.value, 0.1 ) * shm->speed ) << sxhires;
		if ( !pdly->lpdelayline )
		{
			pdly->delaysamples = delaysamples;
			SXDLY_Init( 3, 0.1 );
		}
		if ( delaysamples != pdly->delaysamples )
		{
			pdly->idelayoutputxf = pdly->idelayinput - delaysamples;
			if ( pdly->idelayoutputxf < 0 )
				pdly->idelayoutputxf += pdly->cdelaysamplesmax;
			pdly->xfade = 128;
		}
		sxste_delayprev = sxste_delay.value;
		pdly->mod = 0;
		pdly->modcur = 0;
		if ( !pdly->delaysamples )
			SXDLY_Free( 3 );
	}
}

void SXDLY_DoStereoDelay( int count )
{
	int left;
	sample_t sampledly, samplexf;
	portable_samplepair_t *pbuf;
	int countr;

	if ( !rgsxdly[3].lpdelayline )
		return;
	pbuf = paintbuffer;
	countr = count;
	while ( countr-- )
	{
		if ( rgsxdly[3].mod && --rgsxdly[3].modcur < 0 )
			rgsxdly[3].modcur = rgsxdly[3].mod;
		sampledly = rgsxdly[3].lpdelayline[rgsxdly[3].idelayoutput];
		left = pbuf->left;
		if ( !rgsxdly[3].xfade && !sampledly && !left )
			rgsxdly[3].lpdelayline[rgsxdly[3].idelayinput] = 0;
		else
		{
			if ( !rgsxdly[3].xfade && !rgsxdly[3].modcur && rgsxdly[3].mod )
			{
				rgsxdly[3].idelayoutputxf = rgsxdly[3].idelayoutput + ( ( RandomLong( 0, 255 ) * rgsxdly[3].delaysamples ) >> 9 );
				if ( rgsxdly[3].idelayoutputxf >= rgsxdly[3].cdelaysamplesmax )
					rgsxdly[3].idelayoutputxf -= rgsxdly[3].cdelaysamplesmax;
				rgsxdly[3].xfade = 128;
			}
			if ( rgsxdly[3].xfade )
			{
				samplexf = ( rgsxdly[3].lpdelayline[rgsxdly[3].idelayoutputxf] * ( 128 - rgsxdly[3].xfade ) ) >> 7;
				sampledly = samplexf + ( ( sampledly * rgsxdly[3].xfade ) >> 7 );
				if ( ++rgsxdly[3].idelayoutputxf >= rgsxdly[3].cdelaysamplesmax )
					rgsxdly[3].idelayoutputxf = 0;
				if ( !--rgsxdly[3].xfade )
					rgsxdly[3].idelayoutput = rgsxdly[3].idelayoutputxf;
			}
			CLIP_SAMPLE( left );
			rgsxdly[3].lpdelayline[rgsxdly[3].idelayinput] = left;
			pbuf->left = sampledly;
		}

		if ( ++rgsxdly[3].idelayinput >= rgsxdly[3].cdelaysamplesmax )
			rgsxdly[3].idelayinput = 0;
		if ( ++rgsxdly[3].idelayoutput >= rgsxdly[3].cdelaysamplesmax )
			rgsxdly[3].idelayoutput = 0;
		pbuf++;
	}
}

void SXDLY_CheckNewDelayVal( void )
{
	dlyline_t *pdly = &rgsxdly[0];

	if ( sxdly_delay.value != sxdly_delayprev )
	{
		if ( !sxdly_delay.value )
		{
			SXDLY_Free( 0 );
			sxdly_delayprev = sxdly_delay.value;
		}
		else
		{
			pdly->delaysamples = (int)( min( sxdly_delay.value, 0.4 ) * shm->speed ) << sxhires;
			if ( !pdly->lpdelayline )
				SXDLY_Init( 0, 0.4 );
			if ( pdly->lpdelayline )
			{
				Q_memset( pdly->lpdelayline, 0, pdly->cdelaysamplesmax * sizeof( sample_t ) );
				pdly->lp0 = 0;
				pdly->lp1 = 0;
				pdly->lp2 = 0;
			}
			pdly->idelayinput = 0;
			pdly->idelayoutput = pdly->cdelaysamplesmax - pdly->delaysamples;
			sxdly_delayprev = sxdly_delay.value;
			if ( !pdly->delaysamples )
				SXDLY_Free( 0 );
		}
	}
	pdly->lp = sxdly_lp.value;
	pdly->delayfeed = 255 * sxdly_feedback.value;
}

void SXDLY_DoDelay( int count )
{
	int val, valt, left, right;
	sample_t sampledly;
	portable_samplepair_t *pbuf;
	int countr;

	if ( !rgsxdly[0].lpdelayline )
		return;
	pbuf = paintbuffer;
	countr = count;
	while ( countr-- )
	{
		sampledly = rgsxdly[0].lpdelayline[rgsxdly[0].idelayoutput];
		left = pbuf->left;
		right = pbuf->right;
		if ( sampledly || left || right )
		{
			val = ( ( left + right ) >> 1 ) + ( ( rgsxdly[0].delayfeed * sampledly ) >> 8 );
			CLIP_SAMPLE( val );
			if ( rgsxdly[0].lp )
			{
				valt = val;
				val = ( rgsxdly[0].lp0 + rgsxdly[0].lp1 + 2 * val ) >> 2;
				rgsxdly[0].lp0 = rgsxdly[0].lp1;
				rgsxdly[0].lp1 = valt;
			}
			rgsxdly[0].lpdelayline[rgsxdly[0].idelayinput] = val;
			val >>= 2;
			left += val;
			right += val;
			CLIP_SAMPLE( left );
			CLIP_SAMPLE( right );
			pbuf->left = left;
			pbuf->right = right;
		}
		else
		{
			rgsxdly[0].lp0 = rgsxdly[0].lp1 = 0;
			rgsxdly[0].lpdelayline[rgsxdly[0].idelayinput] = 0;
		}
		if ( ++rgsxdly[0].idelayinput >= rgsxdly[0].cdelaysamplesmax )
			rgsxdly[0].idelayinput = 0;
		if ( ++rgsxdly[0].idelayoutput >= rgsxdly[0].cdelaysamplesmax )
			rgsxdly[0].idelayoutput = 0;
		pbuf++;
	}
}

void SXRVB_CheckNewReverbVal( void )
{
	dlyline_t *pdly;
	int delaysamples, i, mod;
	if ( sxrvb_size.value != sxrvb_sizeprev )
	{
		sxrvb_sizeprev = sxrvb_size.value;
		if ( !sxrvb_size.value )
		{
			SXDLY_Free( 1 );
			SXDLY_Free( 2 );
		}
		else
		{
			for ( i = 1; i <= 2; i++ )
			{
				pdly = &rgsxdly[i];
				switch ( i )
				{
				case 1:
					delaysamples = (int)( min( sxrvb_size.value, 0.1 ) * shm->speed );
					pdly->mod = ( 500 * ( shm->speed / 11025 ) ) << sxhires;
					break;
				case 2:
					delaysamples = (int)( min( sxrvb_size.value * 0.71, 0.1 ) * shm->speed );
					pdly->mod = ( 700 * ( shm->speed / 11025 ) ) << sxhires;
					break;
				}
				delaysamples <<= sxhires;
				mod = pdly->mod;
				if ( !pdly->lpdelayline )
				{
					pdly->delaysamples = delaysamples;
					SXDLY_Init( i, 0.1 );
				}
				pdly->modcur = pdly->mod = mod;
				if ( delaysamples != pdly->delaysamples )
				{
					pdly->idelayoutputxf = pdly->idelayinput - delaysamples;
					if ( pdly->idelayoutputxf < 0 )
						pdly->idelayoutputxf += pdly->cdelaysamplesmax;
					pdly->xfade = 32;
				}
				if ( !pdly->delaysamples )
					SXDLY_Free( i );
			}
		}
	}
	rgsxdly[1].delayfeed = 255 * sxrvb_feedback.value;
	rgsxdly[1].lp = sxrvb_lp.value;
	rgsxdly[2].delayfeed = 255 * sxrvb_feedback.value;
	rgsxdly[2].lp = sxrvb_lp.value;
}

void SXRVB_DoReverb( int count )
{
	int val, valt, left, right;
	sample_t sampledly, samplexf;
	portable_samplepair_t *pbuf;
	int countr, voutm, vlr;

	if ( !rgsxdly[1].lpdelayline )
		return;
	pbuf = paintbuffer;
	countr = count;
	while ( countr-- )
	{
		left = pbuf->left;
		right = pbuf->right;
		vlr = ( left + right ) >> 1;
		if ( --rgsxdly[1].modcur < 0 )
			rgsxdly[1].modcur = rgsxdly[1].mod;
		sampledly = rgsxdly[1].lpdelayline[rgsxdly[1].idelayoutput];
		if ( rgsxdly[1].xfade || sampledly || left || right )
		{
			if ( !rgsxdly[1].xfade && !rgsxdly[1].mod )
			{
				rgsxdly[1].idelayoutputxf = rgsxdly[1].idelayoutput + ( ( RandomLong( 0, 255 ) * rgsxdly[1].delaysamples ) >> 9 );
				if ( rgsxdly[1].idelayoutputxf >= rgsxdly[1].cdelaysamplesmax )
					rgsxdly[1].idelayoutputxf -= rgsxdly[1].cdelaysamplesmax;
				rgsxdly[1].xfade = 32;
			}

			if ( rgsxdly[1].xfade )
			{
				samplexf = ( rgsxdly[1].lpdelayline[rgsxdly[1].idelayoutputxf] * ( 32 - rgsxdly[1].xfade ) ) >> 5;
				sampledly = samplexf + ( ( sampledly * rgsxdly[1].xfade ) >> 5 );
				if ( ++rgsxdly[1].idelayoutputxf >= rgsxdly[1].cdelaysamplesmax )
					rgsxdly[1].idelayoutputxf = 0;
				if ( !--rgsxdly[1].xfade )
					rgsxdly[1].idelayoutput = rgsxdly[1].idelayoutputxf;
			}
			if ( sampledly )
			{
				val = vlr + ( ( rgsxdly[1].delayfeed * sampledly ) >> 8 );
				CLIP_SAMPLE( val );
			}
			else
				val = vlr;
			if ( rgsxdly[1].lp )
			{
				valt = ( rgsxdly[1].lp0 + val ) >> 1;
				rgsxdly[1].lp0 = val;
				val = valt;
			}
			rgsxdly[1].lpdelayline[rgsxdly[1].idelayinput] = val;
			voutm = val;
		}
		else
		{
			rgsxdly[1].lp0 = 0;
			rgsxdly[1].lpdelayline[rgsxdly[1].idelayinput] = 0;
			voutm = 0;
		}
		if ( ++rgsxdly[1].idelayinput >= rgsxdly[1].cdelaysamplesmax )
			rgsxdly[1].idelayinput = 0;
		if ( ++rgsxdly[1].idelayoutput >= rgsxdly[1].cdelaysamplesmax )
			rgsxdly[1].idelayoutput = 0;

		if ( --rgsxdly[2].modcur < 0 )
			rgsxdly[2].modcur = rgsxdly[2].mod;
		if ( rgsxdly[2].lpdelayline )
		{
			sampledly = rgsxdly[2].lpdelayline[rgsxdly[2].idelayoutput];
			if ( rgsxdly[2].xfade || sampledly || left || right )
			{
				if ( !rgsxdly[2].xfade && !rgsxdly[2].mod )
				{
					rgsxdly[2].idelayoutputxf = rgsxdly[2].idelayoutput + ( ( RandomLong( 0, 255 ) * rgsxdly[2].delaysamples ) >> 9 );
					if ( rgsxdly[2].idelayoutputxf >= rgsxdly[2].cdelaysamplesmax )
						rgsxdly[2].idelayoutputxf -= rgsxdly[2].cdelaysamplesmax;
					rgsxdly[2].xfade = 32;
				}
	
				if ( rgsxdly[2].xfade )
				{
					samplexf = ( rgsxdly[2].lpdelayline[rgsxdly[2].idelayoutputxf] * ( 32 - rgsxdly[2].xfade ) ) >> 5;
					sampledly = samplexf + ( ( sampledly * rgsxdly[2].xfade ) >> 5 );
					if ( ++rgsxdly[2].idelayoutputxf >= rgsxdly[2].cdelaysamplesmax )
						rgsxdly[2].idelayoutputxf = 0;
					if ( !--rgsxdly[2].xfade )
						rgsxdly[2].idelayoutput = rgsxdly[2].idelayoutputxf;
				}
				if ( sampledly )
				{
					val = vlr + ( ( rgsxdly[2].delayfeed * sampledly ) >> 8 );
					CLIP_SAMPLE( val );
				}
				else
					val = vlr;
				if ( rgsxdly[2].lp )
				{
					valt = ( rgsxdly[2].lp0 + val ) >> 1;
					rgsxdly[2].lp0 = val;
					val = valt;
				}
				rgsxdly[2].lpdelayline[rgsxdly[2].idelayinput] = val;
				voutm += val;
			}
			else
			{
				rgsxdly[2].lp0 = 0;
				rgsxdly[2].lpdelayline[rgsxdly[2].idelayinput] = 0;
			}
			if ( ++rgsxdly[2].idelayinput >= rgsxdly[2].cdelaysamplesmax )
				rgsxdly[2].idelayinput = 0;
			if ( ++rgsxdly[2].idelayoutput >= rgsxdly[2].cdelaysamplesmax )
				rgsxdly[2].idelayoutput = 0;
		}

		voutm = ( voutm * 11 ) >> 6;
		left += voutm;
		right += voutm;
		CLIP_SAMPLE( left );
		CLIP_SAMPLE( right );
		pbuf->left = left;
		pbuf->right = right;
		pbuf++;
	}
}

void SXRVB_DoAMod( int count )
{
	int valtl, valtr, left, right;
	portable_samplepair_t *pbuf;
	int countr, fLowpass, fmod;

	if ( !sxmod_lowpass.value && !sxmod_mod.value )
		return;
	fLowpass = sxmod_lowpass.value != 0;
	fmod = sxmod_mod.value != 0;
	pbuf = paintbuffer;
	countr = count;
	while ( countr-- )
	{
		left = pbuf->left;
		right = pbuf->right;
		if ( fLowpass )
		{
			valtl = ( rgsxlp[0] + rgsxlp[1] + rgsxlp[2] + rgsxlp[3] + rgsxlp[4] + left ) >> 2;
			valtr = ( rgsxlp[5] + rgsxlp[6] + rgsxlp[7] + rgsxlp[8] + rgsxlp[9] + right ) >> 2;
			// The original feeds the first right sample into the left history.
			rgsxlp[4] = left;
			rgsxlp[9] = right;
			rgsxlp[0] = rgsxlp[1];
			rgsxlp[1] = rgsxlp[2];
			rgsxlp[2] = rgsxlp[3];
			rgsxlp[3] = rgsxlp[4];
			rgsxlp[4] = rgsxlp[5];
			rgsxlp[5] = rgsxlp[6];
			rgsxlp[6] = rgsxlp[7];
			rgsxlp[7] = rgsxlp[8];
			rgsxlp[8] = rgsxlp[9];
			left = valtl;
			right = valtr;
		}
		if ( fmod )
		{
			if ( --sxmod1cur < 0 )
				sxmod1cur = sxmod1;
			if ( !sxmod1 )
				sxamodlt = RandomLong( 32, 255 );
			if ( --sxmod2cur < 0 )
				sxmod2cur = sxmod2;
			// Both random updates in hw.so write the left target.
			if ( !sxmod2 )
				sxamodlt = RandomLong( 32, 255 );
			left = ( sxamodl * left ) >> 8;
			right = ( sxamodr * right ) >> 8;
			if ( sxamodl < sxamodlt )
				sxamodl++;
			else if ( sxamodl > sxamodlt )
				sxamodl--;
			if ( sxamodr < sxamodrt )
				sxamodr++;
			else if ( sxamodr > sxamodrt )
				sxamodr--;
		}
		CLIP_SAMPLE( left );
		CLIP_SAMPLE( right );
		pbuf->left = left;
		pbuf->right = right;
		pbuf++;
	}
}

typedef struct sx_preset_s
{
	float room_lp;
	float room_mod;
	float room_size;
	float room_refl;
	float room_rvblp;
	float room_delay;
	float room_feedback;
	float room_dlylp;
	float room_left;
} sx_preset_t;

sx_preset_t rgsxpre[29] = {
	{ 0, 0, 0, 0, 1, 0, 0, 2, 0 },
	{ 0, 0, 0, 0, 1, 0.065f, 0.1f, 0, 0.01f },
	{ 0, 0, 0, 0, 1, 0.02f, 0.75f, 0, 0.01f },
	{ 0, 0, 0, 0, 1, 0.03f, 0.78f, 0, 0.02f },
	{ 0, 0, 0, 0, 1, 0.06f, 0.77f, 0, 0.03f },
	{ 0, 0, 0.05f, 0.85f, 1, 0.008f, 0.96f, 2, 0.01f },
	{ 0, 0, 0.05f, 0.88f, 1, 0.01f, 0.98f, 2, 0.02f },
	{ 0, 0, 0.05f, 0.92f, 1, 0.015f, 0.995f, 2, 0.04f },
	{ 0, 0, 0.05f, 0.84f, 1, 0, 0, 2, 0.012f },
	{ 0, 0, 0.05f, 0.9f, 1, 0, 0, 2, 0.008f },
	{ 0, 0, 0.05f, 0.95f, 1, 0, 0, 2, 0.004f },
	{ 0, 0, 0.05f, 0.7f, 0, 0, 0, 2, 0.012f },
	{ 0, 0, 0.055f, 0.78f, 0, 0, 0, 2, 0.008f },
	{ 0, 0, 0.05f, 0.86f, 0, 0, 0, 2, 0.002f },
	{ 1, 0, 0, 0, 1, 0, 0, 2, 0.01f },
	{ 1, 0, 0, 0, 1, 0.06f, 0.85f, 2, 0.02f },
	{ 1, 0, 0, 0, 1, 0.2f, 0.6f, 2, 0.05f },
	{ 0, 0, 0.05f, 0.8f, 1, 0, 0.48f, 2, 0.016f },
	{ 0, 0, 0.06f, 0.9f, 1, 0, 0.52f, 2, 0.01f },
	{ 0, 0, 0.07f, 0.94f, 1, 0.3f, 0.6f, 2, 0.008f },
	{ 0, 0, 0, 0, 1, 0.3f, 0.42f, 2, 0 },
	{ 0, 0, 0, 0, 1, 0.35f, 0.48f, 2, 0 },
	{ 0, 0, 0, 0, 1, 0.38f, 0.6f, 2, 0 },
	{ 0, 0, 0.05f, 0.9f, 1, 0.2f, 0.28f, 0, 0 },
	{ 0, 0, 0.07f, 0.9f, 1, 0.3f, 0.4f, 0, 0 },
	{ 0, 0, 0.09f, 0.9f, 1, 0.35f, 0.5f, 0, 0 },
	{ 0, 1, 0.01f, 0.9f, 0, 0, 0, 2, 0.05f },
	{ 0, 0, 0, 0, 1, 0.009f, 0.999f, 2, 0.04f },
	{ 0, 0, 0.001f, 0.999f, 0, 0.2f, 0.8f, 2, 0.05f }
};

void SX_ReloadRoomFX( void )
{
	sxroom_typeprev = -1;
	sxdly_delayprev = -1;
	sxrvb_sizeprev = -1;
	sxste_delayprev = -1;
}

void SX_RoomFX( int count, int fFilter, int fTimefx )
{
	int fReset, i;
	float roomType;

	if ( sxroom_off.value )
		return;
	sxhires = hisound.value != 0;
	if ( sxhires != sxhiresprev )
	{
		sxhiresprev = sxhires;
		SX_ReloadRoomFX();
	}

	fReset = 0;
	roomType = cl.waterlevel > 2 ? sxroomwater_type.value : sxroom_type.value;
	if ( roomType != sxroom_typeprev )
	{
		sxroom_typeprev = roomType;
		i = roomType;
		if ( i >= 0 && i < 29 )
		{
			Cvar_SetValue( "room_lp", rgsxpre[i].room_lp );
			Cvar_SetValue( "room_mod", rgsxpre[i].room_mod );
			Cvar_SetValue( "room_size", rgsxpre[i].room_size );
			Cvar_SetValue( "room_refl", rgsxpre[i].room_refl );
			Cvar_SetValue( "room_rvblp", rgsxpre[i].room_rvblp );
			Cvar_SetValue( "room_delay", rgsxpre[i].room_delay );
			Cvar_SetValue( "room_feedback", rgsxpre[i].room_feedback );
			Cvar_SetValue( "room_dlylp", rgsxpre[i].room_dlylp );
			Cvar_SetValue( "room_left", rgsxpre[i].room_left );
		}
		SXRVB_CheckNewReverbVal();
		SXDLY_CheckNewDelayVal();
		SXDLY_CheckNewStereoDelayVal();
		fReset = 1;
	}
	if ( !fReset && roomType == 0 )
		return;
	SXRVB_CheckNewReverbVal();
	SXDLY_CheckNewDelayVal();
	SXDLY_CheckNewStereoDelayVal();
	if ( fFilter )
		SXRVB_DoAMod( count );
	if ( fTimefx )
	{
		SXRVB_DoReverb( count );
		SXDLY_DoDelay( count );
		SXDLY_DoStereoDelay( count );
	}
}

byte *COM_LoadFileLimit( char *path, int pos, int cbmax, int *pcbread, FileHandle_t *phFile );

qboolean Wavstream_Init( void )
{
	int i;

	for ( i = 0; i < MAX_CHANNELS; i++ )
	{
		Q_memset( &wavstreams[i], 0, sizeof( wavstream_t ) );
		wavstreams[i].hFile = NULL;
	}
	return true;
}

void Wavstream_Close( int i )
{
	if ( wavstreams[i].hFile )
		FS_Close( wavstreams[i].hFile );
	Q_memset( &wavstreams[i], 0, sizeof( wavstream_t ) );
	wavstreams[i].hFile = NULL;
}

void Wavstream_GetNextChunk( channel_t *ch, sfx_t *s )
{
	byte *data;
	sfxcache_t *sc;
	int cbread, i;

	i = ( (byte *)ch - (byte *)channels ) / sizeof( channel_t );
	sc = Cache_Check( &s->cache );
	wavstreams[i].lastposloaded = wavstreams[i].csamplesplayed + wavstreams[i].info.dataofs;
	data = COM_LoadFileLimit( NULL, wavstreams[i].lastposloaded, 32768, &cbread, &wavstreams[i].hFile );
	wavstreams[i].csamplesinmem = cbread;
	if ( wavstreams[i].csamplesinmem > wavstreams[i].info.samples - wavstreams[i].csamplesplayed )
		wavstreams[i].csamplesinmem = wavstreams[i].info.samples - wavstreams[i].csamplesplayed;
	sc->length = wavstreams[i].csamplesinmem;
	ResampleSfx( s, sc->speed, sc->width, data, cbread );
}

void SND_ForceInitMouth( int entnum )
{
	if ( entnum < 0 || entnum >= cl.max_edicts )
		return;
	cl_entities[entnum].mouth.mouthopen = 0;
	cl_entities[entnum].mouth.sndavg = 0;
	cl_entities[entnum].mouth.sndcount = 0;
}

void SND_ForceCloseMouth( int entnum )
{
	if ( entnum < 0 || entnum >= cl.max_edicts )
		return;
	cl_entities[entnum].mouth.mouthopen = 0;
}

void SND_InitMouth( int entnum, int entchannel )
{
	if ( ( entchannel == CHAN_VOICE || entchannel == CHAN_STREAM ) && entnum > 0 )
		SND_ForceInitMouth( entnum );
}

void SND_CloseMouth( channel_t *ch )
{
	if ( ch->entnum > 0 && ( ch->entchannel == CHAN_VOICE || ch->entchannel == CHAN_STREAM ) )
		SND_ForceCloseMouth( ch->entnum );
}

void SND_MoveMouth( channel_t *ch, sfxcache_t *sc, int count )
{
	int data;
	signed char *pdata;
	int i, savg, scount;
	cl_entity_t *pent;

	pent = &cl_entities[ch->entnum];
	pdata = (signed char *)sc->data + ch->pos;
	savg = 0;
	scount = pent->mouth.sndcount;
	for ( i = 0; i < count && scount < 10; scount++ )
	{
		data = pdata[i];
		savg += abs( data );
		i += 80 + ( (byte)data & 31U );
	}
	pent->mouth.sndavg += savg;
	pent->mouth.sndcount = scount;
	if ( scount >= 10 )
	{
		pent->mouth.mouthopen = pent->mouth.sndavg / 10;
		pent->mouth.sndavg = 0;
		pent->mouth.sndcount = 0;
	}
}

void SND_MoveMouth16( int entnum, short *pdata, int count )
{
	int data, i, savg, scount;
	cl_entity_t *pent;

	if ( entnum < 0 || entnum >= cl.max_edicts )
		return;
	pent = &cl_entities[entnum];
	savg = 0;
	scount = pent->mouth.sndcount;
	for ( i = 0; i < count && scount < 10; scount++ )
	{
		data = pdata[i] >> 8;
		savg += abs( data );
		i += 80 + ( data & 31 );
	}
	pent->mouth.sndavg += savg;
	pent->mouth.sndcount = scount;
	if ( scount >= 10 )
	{
		pent->mouth.mouthopen = pent->mouth.sndavg / 10;
		pent->mouth.sndavg = 0;
		pent->mouth.sndcount = 0;
	}
}

void VOX_Init( void )
{
	Q_memset( rgrgvoxword, 0, sizeof( rgrgvoxword ) );
	VOX_ReadSentenceFile();
}

char *rgpparseword[32];
char voxperiod[8] = "_period";
char voxcomma[7] = "_comma";

voxword_t rgrgvoxword[16][32];

void VOX_ParseString( char *psz )
{
	int i = 0;
	int fdone = 0;
	char *pszscan = psz;
	char c;

	Q_memset( rgpparseword, 0, sizeof( rgpparseword ) );

	if ( !psz )
		return;

	rgpparseword[i++] = psz;

	while ( !fdone && i < MAX_SENTENCE_WORDS )
	{
		c = *pszscan;
		while ( c && c != ' ' && c != ',' && c != '.' && c != '(' )
			c = *++pszscan;

		if ( c == '(' )
		{
			c = *++pszscan;
			while ( c && c != ')' )
				c = *++pszscan;

			if ( !c )
				return;

			c = *++pszscan;
		}

		if ( !c )
			fdone = 1;
		else
		{
			if ( ( c == '.' || c == ',' ) &&
				pszscan[1] != '\n' && pszscan[1] != '\r' && pszscan[1] )
			{
				if ( c == '.' )
					rgpparseword[i++] = voxperiod;
				else
					rgpparseword[i++] = voxcomma;

				if ( i >= MAX_SENTENCE_WORDS )
					return;
			}

			*pszscan++ = 0;

			c = *pszscan;
			while ( c && ( c == ' ' || c == ',' || c == '.' ) )
				c = *++pszscan;

			if ( !*pszscan )
				fdone = 1;
			else
				rgpparseword[i++] = pszscan;
		}
	}
}

char *VOX_GetDirectory( char *szpath, char *psz, int nsize )
{
	char c;
	int cb = 0;
	char *pszscan = psz + Q_strlen( psz ) - 1;

	c = *pszscan;
	while ( pszscan > psz && c != '/' )
	{
		c = *--pszscan;
		cb++;
	}
	if ( c != '/' )
	{
		Q_strcpy( szpath, "vox/" );
		return psz;
	}
	cb = Q_strlen( psz ) - cb;
	if ( cb >= nsize )
	{
		Con_DPrintf( "VOX_GetDirectory: invalid directory in: %s\n", psz );
		return NULL;
	}
	Q_memcpy( szpath, psz, cb );
	szpath[cb] = 0;
	return pszscan + 1;
}

void VOX_SetChanVol( channel_t *ch )
{
	vec_t scale = 1.0;
	int vol;
	if ( ch->isentence < 0 )
		return;
	vol = rgrgvoxword[ch->isentence][ch->iword].volume;
	if ( vol != 100 )
		scale = (float)vol / 100.0f;
	if ( scale != 1.0 )
	{
		ch->rightvol *= scale;
		ch->leftvol *= scale;
	}
}

int VOX_ParseWordParams( char *psz, voxword_t *pvoxword, int fFirst )
{
	char *pszsave;
	char c, ct;
	char sznum[8];
	int i;
	static voxword_t voxwordDefault;

	if ( fFirst )
	{
		voxwordDefault.pitch = -1;
		voxwordDefault.volume = 100;
		voxwordDefault.start = 0;
		voxwordDefault.end = 100;
		voxwordDefault.fKeepCached = 0;
		voxwordDefault.timecompress = 0;
	}
	*pvoxword = voxwordDefault;
	if ( psz[Q_strlen( psz ) - 1] != ')' )
		return 1;

	pszsave = psz;
	c = *psz;
	while ( c != '(' && c != ')' )
		c = *++psz;
	if ( c == ')' )
		return 0;

	*psz = 0;
	c = *++psz;
	while ( 1 )
	{
		while ( c && c != 'v' && c != 'p' && c != 's' && c != 'e' && c != 't' && c != ')' )
			c = *++psz;
		if ( c == ')' )
			break;

		ct = c;
		Q_memset( sznum, 0, sizeof( sznum ) );
		c = *++psz;
		if ( !isdigit( c ) )
			break;
		i = 0;
		while ( isdigit( c ) && i < sizeof( sznum ) - 1 )
		{
			sznum[i++] = c;
			c = *++psz;
		}
		i = Q_atoi( sznum );
		switch ( ct )
		{
		case 'v': pvoxword->volume = i; break;
		case 'p': pvoxword->pitch = i; break;
		case 's': pvoxword->start = i; break;
		case 'e': pvoxword->end = i; break;
		case 't': pvoxword->timecompress = i; break;
		}
	}
	if ( !Q_strlen( pszsave ) )
	{
		voxwordDefault = *pvoxword;
		return 0;
	}
	return 1;
}

int VOX_IFindEmptySentence( void )
{
	int k;
	for ( k = 0; k < MAX_VOX_CHANNELS; k++ )
	{
		if ( !rgrgvoxword[k][0].sfx )
			break;
	}
	if ( k == MAX_VOX_CHANNELS )
	{
		Con_DPrintf( "Sentence or Pitch shift ignored. > 16 playing!\n" );
		return -1;
	}
	return k;
}

void VOX_MakeSingleWordSentence( channel_t *ch, int pitch )
{
	voxword_t voxword;
	int k;

	k = VOX_IFindEmptySentence();
	if ( k == -1 )
	{
		ch->pitch = PITCH_NORM;
		ch->isentence = -1;
		return;
	}

	voxword.volume = 100;
	voxword.pitch = PITCH_NORM;
	voxword.start = 0;
	voxword.end = 100;
	voxword.fKeepCached = 1;
	voxword.samplefrac = 0;
	voxword.timecompress = 0;
	voxword.sfx = ch->sfx;
	rgrgvoxword[k][0] = voxword;
	rgrgvoxword[k][1].sfx = NULL;
	ch->isentence = k;
	ch->pitch = pitch;
	ch->iword = 0;
}

sfxcache_t *VOX_LoadSound( channel_t *pchan, char *pszin )
{
	char buffer[512];
	int i, j, k, cword;
	char pathbuffer[MAX_QPATH], szpath[32];
	sfxcache_t *sc;
	voxword_t rgvoxword[MAX_SENTENCE_WORDS];
	char *psz;

	if ( !pszin )
		return NULL;
	Q_memset( rgvoxword, 0, sizeof( rgvoxword ) );
	Q_memset( buffer, 0, sizeof( buffer ) );
	psz = VOX_LookupString( pszin, NULL );
	if ( !psz )
	{
		Con_DPrintf( "VOX_LoadSound: no sentence named %s\n", pszin );
		return NULL;
	}
	psz = VOX_GetDirectory( szpath, psz, sizeof( szpath ) );
	if ( !psz )
	{
		Con_DPrintf( "VOX_LoadSound: failed getting directory for %s\n", pszin );
		return NULL;
	}
	if ( Q_strlen( psz ) >= sizeof( buffer ) )
	{
		Con_DPrintf( "VOX_LoadSound: sentence is too long %s\n", psz );
		return NULL;
	}
	Q_strncpy( buffer, psz, sizeof( buffer ) - 1 );
	buffer[sizeof( buffer ) - 1] = 0;
	psz = buffer;
	VOX_ParseString( psz );

	i = 0;
	cword = 0;
	while ( rgpparseword[i] )
	{
		if ( VOX_ParseWordParams( rgpparseword[i], &rgvoxword[cword], i == 0 ) )
		{
			snprintf( pathbuffer, sizeof( pathbuffer ), "%s%s.wav", szpath, rgpparseword[i] );
			pathbuffer[sizeof( pathbuffer ) - 1] = 0;
			if ( Q_strlen( pathbuffer ) >= MAX_QPATH )
				continue;
			rgvoxword[cword].sfx = S_FindName( pathbuffer, &rgvoxword[cword].fKeepCached );
			cword++;
		}
		i++;
	}
	k = VOX_IFindEmptySentence();
	if ( k < 0 )
		return NULL;
	for ( j = 0; rgvoxword[j].sfx; j++ )
		rgrgvoxword[k][j] = rgvoxword[j];
	rgrgvoxword[k][j].sfx = NULL;

	pchan->isentence = k;
	pchan->iword = 0;
	pchan->sfx = rgrgvoxword[k][0].sfx;
	sc = S_LoadSound( rgvoxword[0].sfx, NULL );
	if ( !sc )
		S_FreeChannel( pchan );
	return sc;
}

int VOX_FPaintPitchChannelFrom8Offs( portable_samplepair_t *paintbuffer, channel_t *ch, sfxcache_t *sc, int count, int pitch, int timecompress, int offset )
{
	int data, *lscale, *rscale;
	unsigned char *sfx;
	int i, posold, samplefrac, fracstep, srcsample;
	float stepscale;
	int cb;
	portable_samplepair_t *pbuffer;

	pbuffer = paintbuffer + offset;
	if ( ch->isentence < 0 )
		return 0;
	stepscale = (double)pitch / PITCH_NORM;
	if ( ch->leftvol > 255 )
		ch->leftvol = 255;
	if ( ch->rightvol > 255 )
		ch->rightvol = 255;
	lscale = snd_scaletable[ch->leftvol >> 3];
	rscale = snd_scaletable[ch->rightvol >> 3];
	sfx = sc->data;
	samplefrac = rgrgvoxword[ch->isentence][(unsigned)ch->iword].samplefrac;
	fracstep = stepscale * 256;
	cb = rgrgvoxword[ch->isentence][(unsigned)ch->iword].cbtrim;
	srcsample = samplefrac >> 8;
	samplefrac += fracstep;

	if ( !timecompress )
	{
		for ( i = 0; i < count && srcsample < cb; i++ )
		{
			data = sfx[srcsample];
			pbuffer[i].left += lscale[data];
			pbuffer[i].right += rscale[data];
			srcsample = samplefrac >> 8;
			samplefrac += fracstep;
		}
	}
	else
	{
		int chunksize = cb / 8;
		int skipbytes = chunksize * timecompress / 100;
		// Original i386 behavior. A skip can exhaust the input before
		// cdata is set. The playcount calculation then reads an
		// indeterminate value, though the mixing loop plays no samples.
		int lowsample, playcount, cdata, j;
		i = 0;
		while ( i < count && srcsample < cb )
		{
			lowsample = srcsample % chunksize;
			if ( srcsample < skipbytes || lowsample >= skipbytes )
				cdata = chunksize - lowsample;
			else
			{
				for ( j = 0; i < count && srcsample < cb && j < 255; j++ )
				{
					data = sfx[srcsample];
					if ( data >= -2 && data <= 2 )
						break;
					pbuffer[i].left += lscale[data];
					pbuffer[i].right += rscale[data];
					srcsample = samplefrac >> 8;
					samplefrac += fracstep;
					i++;
				}
				if ( i > PAINTBUFFER_SIZE )
					Con_DPrintf( "timecompress scan forward: overwrote paintbuffer!" );
				if ( srcsample >= cb )
					break;
				if ( i >= count )
					break;

				while ( 1 )
				{
					lowsample = srcsample % chunksize;
					if ( skipbytes > lowsample )
					{
						samplefrac += ( skipbytes - lowsample ) << 8;
						srcsample += skipbytes - lowsample;
					}
					for ( j = 0; srcsample < cb && j < 255; j++ )
					{
						data = sfx[srcsample];
						if ( data <= 2 )
							break;
						srcsample = samplefrac >> 8;
						samplefrac += fracstep;
					}
					if ( srcsample >= cb )
						break;
					lowsample = srcsample % chunksize;
					if ( lowsample >= skipbytes )
					{
						cdata = chunksize - lowsample;
						break;
					}
				}
			}

			playcount = ( cdata << 8 ) / fracstep;
			if ( i + playcount > count )
				playcount = count - i;
			if ( !playcount )
				playcount = 1;
			for ( j = 0; j < playcount && i < count && srcsample < cb; j++ )
			{
				data = sfx[srcsample];
				pbuffer[i].left += lscale[data];
				pbuffer[i].right += rscale[data];
				srcsample = samplefrac >> 8;
				samplefrac += fracstep;
				i++;
			}
		}
	}

	rgrgvoxword[ch->isentence][(unsigned)ch->iword].samplefrac = samplefrac - fracstep;
	posold = ch->pos;
	ch->pos = samplefrac >> 8;
	ch->end += i - ( ch->pos - posold );
	if ( srcsample >= cb )
		return 1;
	return 0;
}

char szsentences[20] = "sound/sentences.txt";
char *rgpszrawsentence[2048];
int cszrawsentences = 0;

void VOX_ReadSentenceFile( void )
{
	char *pBuf, *pch, *pchlast;
	int nSentenceCount, nFileLength;

	VOX_Shutdown();
	pBuf = (char *)COM_LoadFileForMe( szsentences, &nFileLength );
	if ( !pBuf )
	{
		Con_DPrintf( "VOX_ReadSentenceFile: Couldn't load %s\n", szsentences );
		return;
	}

	pch = pBuf;
	pchlast = pBuf + nFileLength;
	nSentenceCount = 0;
	while ( nSentenceCount < MAX_SENTENCES && pch < pchlast )
	{
		char *pszSentenceName;
		char *pszSentenceValue;
		char c;

		pszSentenceName = NULL;

		c = *pch;
		while ( pch < pchlast && ( c == '\r' || c == '\n' || c == ' ' || c == '\t' ) )
			c = *++pch;
		if ( *pch != '/' )
		{
			pszSentenceName = pch;
			while ( c != ' ' && pch < pchlast && c != '\t' )
				c = *++pch;
			if ( pch < pchlast )
				*pch++ = 0;
			pszSentenceValue = pch;
		}

		c = *pch;
		while ( c != '\n' && pch < pchlast && c != '\r' )
			c = *++pch;
		if ( pch < pchlast )
			*pch++ = 0;

		if ( pszSentenceName )
		{
			int nTotalSize;

			nTotalSize = strlen( pszSentenceName ) + strlen( pszSentenceValue ) + 2;

			rgpszrawsentence[nSentenceCount] = Mem_Malloc( nTotalSize );
			memcpy( rgpszrawsentence[nSentenceCount], pszSentenceName, nTotalSize );
			nSentenceCount++;
		}
	}
	cszrawsentences = nSentenceCount;
	Mem_Free( pBuf );
}

void VOX_Shutdown( void )
{
	int nCount;
	for ( nCount = 0; nCount < cszrawsentences; nCount++ )
		Mem_Free( rgpszrawsentence[nCount] );
	cszrawsentences = 0;
}

sentenceEntry_s *SequenceGetSentenceByIndex( unsigned int index );

char *VOX_LookupString( char *pszin, int *psentencenum )
{
	int i;
	char *cptr;
	sentenceEntry_s *sentenceEntry = NULL;

	if ( *pszin == '#' )
	{
		const char *indexAsString = pszin + 1;
		sentenceEntry = SequenceGetSentenceByIndex( atoi( indexAsString ) );
		if ( sentenceEntry )
			return sentenceEntry->data;
	}
	for ( i = 0; i < cszrawsentences; i++ )
	{
		if ( !Q_strcasecmp( pszin, rgpszrawsentence[i] ) )
		{
			if ( psentencenum )
				*psentencenum = i;
			cptr = rgpszrawsentence[i] + Q_strlen( rgpszrawsentence[i] ) + 1;
			while ( *cptr == ' ' || *cptr == '\t' )
				cptr++;
			return cptr;
		}
	}
	return NULL;
}

void VOX_TrimStartEndTimes( channel_t *ch, sfxcache_t *sc )
{
	float sstart, send;
	int length, i, srcsample, skiplen;
	voxword_t *pvoxword;
	signed char *pdata;

	if ( ch->isentence < 0 )
		return;
	pvoxword = &rgrgvoxword[ch->isentence][ch->iword];
	pvoxword->cbtrim = sc->length;
	send = pvoxword->end;
	sstart = pvoxword->start;
	if ( sstart >= send )
		return;
	if ( sstart > 0 && sstart < 100 )
	{
		length = sc->length;
		skiplen = length * ( sstart / 100.0 );
		ch->pos += skiplen;
		srcsample = ch->pos;
		pdata = (signed char *)sc->data;
		for ( i = 0; srcsample < length && i < 255; srcsample++, i++ )
		{
			if ( pdata[srcsample] >= -2 && pdata[srcsample] <= 2 )
			{
				ch->end -= skiplen + i;
				ch->pos = srcsample;
				break;
			}
		}
		if ( pvoxword->pitch != PITCH_NORM )
			pvoxword->samplefrac += ch->pos << 8;
	}
	if ( send > 0 && send < 100 )
	{
		length = sc->length;
		skiplen = length * ( ( 100.0 - send ) / 100.0 );
		ch->end -= skiplen;
		pdata = (signed char *)sc->data;
		srcsample = sc->length - skiplen;
		for ( i = 0; srcsample > ch->pos && i < 255; i++, srcsample-- )
		{
			if ( pdata[srcsample] >= -2 && pdata[srcsample] <= 2 )
			{
				ch->end -= i;
				pvoxword->cbtrim -= skiplen + i;
				break;
			}
		}
	}
}
