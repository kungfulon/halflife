#include "engine_common.h"
#include "host.h"
#include "client.h"
#include "conprint.h"
#include "zone.h"
#include "mem.h"
#include "cmd.h"
#include "pr_dlls.h"
#include "cvar.h"
#include "sys.h"
#include "con_nprint.h"
#include "port.h"
#include "pmove.h"
#include "sound.h"
#include "voice_sound_engine_interface.h"
#include <limits.h>
#include <time.h>
#include <SDL2/SDL.h>

#ifdef SW_ENGINE
#include "cl_parsefn.h"
#else
char *vstr( vec_t *v );
void Con_NPrintf( int idx, char *fmt, ... );
#endif
void ClientDLL_IN_Accumulate( void );
mleaf_t *Mod_PointInLeaf( vec_t *p, model_t *model );
int VGuiWrap2_IsGameUIVisible( void );
extern vec3_t vec3_origin;
extern cvar_t fs_lazy_precache;
extern cvar_t sys_timescale;
byte *COM_LoadFile( char *path, int usehunk, int *pLength );
extern quakeparms_t host_parms;

channel_t channels[128];
wavstream_t wavstreams[128];
int total_channels;
int snd_blocked = 0;
static qboolean snd_ambient = true;
qboolean snd_initialized = false;
volatile dma_t *shm = NULL;
volatile dma_t sn;
vec3_t listener_origin;
vec3_t listener_forward;
vec3_t listener_right;
vec3_t listener_up;
vec_t sound_nominal_clip_dist = 1000.0f;
int soundtime;
int paintedtime;
int s_rawend;
portable_samplepair_t s_rawsamples[8192];
sfx_t *known_sfx;
int num_sfx;
sfx_t *ambient_sfx[4];
int desired_speed = 11025;
int desired_bits = 16;
int sound_started = 0;
cvar_t s_show = { "s_show", "0" };
cvar_t a3d = { "s_a3d", "0", FCVAR_ARCHIVE };
cvar_t s_eax = { "s_eax", "0", FCVAR_ARCHIVE };
cvar_t bgmvolume = { "bgmvolume", "1", FCVAR_ARCHIVE };
cvar_t MP3Volume = { "MP3Volume", "0.8", FCVAR_ARCHIVE | FCVAR_FILTERSTUFFTEXT };
cvar_t MP3FadeTime = { "MP3FadeTime", "2.0", FCVAR_ARCHIVE };
cvar_t volume = { "volume", "0.7", FCVAR_ARCHIVE | FCVAR_FILTERSTUFFTEXT };
cvar_t suitvolume = { "suitvolume", "0.25", FCVAR_ARCHIVE };
cvar_t hisound = { "hisound", "1.0", FCVAR_ARCHIVE };
cvar_t nosound = { "nosound", "0" };
cvar_t loadas8bit = { "loadas8bit", "0" };
cvar_t ambient_level = { "ambient_level", "0.3" };
cvar_t ambient_fade = { "ambient_fade", "100" };
cvar_t snd_noextraupdate = { "snd_noextraupdate", "1" };
cvar_t snd_show = { "snd_show", "0", FCVAR_SPONLY };
cvar_t _snd_mixahead = { "_snd_mixahead", "0.1", FCVAR_ARCHIVE };
cvar_t speak_enable = { "speak_enabled", "1", FCVAR_FILTERSTUFFTEXT };
qboolean fakedma = false;
int fakedma_updates = 15;

void S_AmbientOff( void )
{
	snd_ambient = false;
}

void S_AmbientOn( void )
{
	snd_ambient = true;
}

void S_SoundInfo_f( void )
{
	if ( !sound_started || !shm )
	{
		Con_Printf( "sound system not started\n" );
		return;
	}

	Con_Printf( "%5d stereo\n", shm->channels - 1 );
	Con_Printf( "%5d samples\n", shm->samples );
	Con_Printf( "%5d samplepos\n", shm->samplepos );
	Con_Printf( "%5d samplebits\n", shm->samplebits );
	Con_Printf( "%5d submission_chunk\n", shm->submission_chunk );
	Con_Printf( "%5d speed\n", shm->speed );
	Con_Printf( "0x%x dma buffer\n", shm->buffer );
	Con_Printf( "%5d total_channels\n", total_channels );
}

void S_Startup( void )
{
	int rc;

	if ( !snd_initialized )
		return;

	if ( !fakedma )
	{
		rc = SNDDMA_Init();
		if ( !rc )
		{
			Con_Printf( "S_Startup: SNDDMA_Init failed.\n" );
			sound_started = 0;
			return;
		}
	}
	sound_started = 1;
}

qboolean S_QuerySoundSetting( const char *pszCvar, qboolean bDefault )
{
	char szFile[260];
	char *pbuffer, *pstart;
	qboolean bResult = bDefault;

	snprintf( szFile, sizeof( szFile ), "config.cfg" );
	pstart = pbuffer = (char *)COM_LoadFile( szFile, 5, NULL );
	if ( pbuffer )
	{
		while ( 1 )
		{
			pbuffer = COM_Parse( pbuffer );
			if ( Q_strlen( com_token ) <= 0 )
				break;
			if ( !Q_stricmp( com_token, "bind" ) )
			{
				pbuffer = COM_Parse( pbuffer );
				pbuffer = COM_Parse( pbuffer );
				continue;
			}
			if ( com_token[0] == '+' )
				continue;
			if ( !Q_stricmp( com_token, pszCvar ) )
			{
				pbuffer = COM_Parse( pbuffer );
				bResult = atoi( com_token ) != 0;
				break;
			}
			pbuffer = COM_Parse( pbuffer );
		}
		Mem_Free( pstart );
	}
	return bResult;
}

void S_Init( void )
{
	Con_DPrintf( "Sound Initialization\n" );
	VOX_Init();
	if ( COM_CheckParm( "-nosound" ) )
		return;

	if ( COM_CheckParm( "-simsound" ) )
		fakedma = true;
	Cmd_AddCommand( "play", S_Play );
	Cmd_AddCommand( "playvol", S_PlayVol );
	Cmd_AddCommand( "speak", S_Say );
	Cmd_AddCommand( "spk", S_Say_Reliable );
	Cmd_AddCommand( "stopsound", S_StopAllSoundsC );
	Cmd_AddCommand( "soundlist", S_SoundList );
	Cmd_AddCommand( "soundinfo", S_SoundInfo_f );

	Cvar_RegisterVariable( &s_show );
	Cvar_RegisterVariable( &nosound );
	Cvar_RegisterVariable( &volume );
	Cvar_RegisterVariable( &suitvolume );
	Cvar_RegisterVariable( &hisound );
	Cvar_RegisterVariable( &loadas8bit );
	Cvar_RegisterVariable( &bgmvolume );
	Cvar_RegisterVariable( &MP3Volume );
	Cvar_RegisterVariable( &MP3FadeTime );
	Cvar_RegisterVariable( &ambient_level );
	Cvar_RegisterVariable( &ambient_fade );
	Cvar_RegisterVariable( &snd_noextraupdate );
	Cvar_RegisterVariable( &snd_show );
	Cvar_RegisterVariable( &_snd_mixahead );
	Cvar_RegisterVariable( &speak_enable );
	if ( host_parms.memsize < 8 * 1024 * 1024 )
	{
		Cvar_Set( "loadas8bit", "1" );
		Con_DPrintf( "loading all sounds as 8bit\n" );
	}
	snd_initialized = true;
	S_Startup();
	SND_InitScaletable();
	known_sfx = Hunk_AllocName( MAX_SFX * sizeof( sfx_t ), "sfx_t" );
	num_sfx = 0;
	if ( fakedma )
	{
		shm = Hunk_AllocName( sizeof( dma_t ), "shm" );
		shm->splitbuffer = false;
		shm->samplebits = 16;
		shm->speed = 22050;
		shm->channels = 2;
		shm->samples = 32768;
		shm->samplepos = 0;
		shm->soundalive = true;
		shm->gamealive = true;
		shm->submission_chunk = 1;
		shm->buffer = Hunk_AllocName( 65536, "shmbuf" );
		Con_DPrintf( "Sound sampling rate: %i\n", shm->speed );
	}
	S_StopAllSounds( true );
	SX_Init();
	Wavstream_Init();
}

void S_Shutdown( void )
{
	VOX_Shutdown();
	if ( !sound_started )
		return;
	if ( shm )
		shm->gamealive = false;
	shm = NULL;
	sound_started = 0;
	if ( !fakedma )
		SNDDMA_Shutdown();
}

sfx_t *S_FindName( char *name, int *pfInCache )
{
	int i;
	sfx_t *sfx = NULL;
	if ( !name )
		Sys_Error( "S_FindName: NULL\n" );
	if ( Q_strlen( name ) >= MAX_QPATH )
		Sys_Error( "Sound name too long: %s", name );

	for ( i = 0; i < num_sfx; i++ )
	{
		if ( !Q_strcasecmp( known_sfx[i].name, name ) )
		{
			if ( pfInCache )
				*pfInCache = Cache_Check( &known_sfx[i].cache ) != NULL;
			if ( known_sfx[i].servercount > 0 )
				known_sfx[i].servercount = cl.servercount;
			return &known_sfx[i];
		}
		if ( !sfx && known_sfx[i].servercount > 0 && known_sfx[i].servercount != cl.servercount )
			sfx = &known_sfx[i];
	}

	if ( !sfx )
	{
		if ( num_sfx == MAX_SFX )
			Sys_Error( "S_FindName: out of sfx_t" );
		sfx = &known_sfx[i];
		num_sfx++;
	}
	else if ( Cache_Check( &sfx->cache ) )
		Cache_Free( &sfx->cache );

	Q_strncpy( sfx->name, name, MAX_QPATH - 1 );
	sfx->name[MAX_QPATH - 1] = 0;
	if ( pfInCache )
		*pfInCache = 0;
	sfx->servercount = cl.servercount;
	return sfx;
}

void S_FlushSoundData( int fDumpLores, int fDumpHires )
{
	int i, j;
	sfxcache_t *sc;
	channel_t *ch = channels;
	int fNoDiscard;

	for ( i = 0; i < num_sfx; i++ )
	{
		sc = Cache_Check( &known_sfx[i].cache );
		if ( !sc )
			continue;
		fNoDiscard = 0;
		// The original advances a single channel cursor across the cache scan.
		for ( j = 0; j < total_channels; j++, ch++ )
		{
			if ( !ch->sfx || ch->entchannel != CHAN_STREAM )
				continue;
			if ( ch->sfx == &known_sfx[i] )
			{
				fNoDiscard = 1;
				break;
			}
		}
		if ( fNoDiscard )
			continue;
		if ( fDumpLores && sc->speed <= shm->speed )
			Cache_Free( &known_sfx[i].cache );
		if ( fDumpHires && sc->speed > shm->speed )
			Cache_Free( &known_sfx[i].cache );
	}
}

void S_TouchSound( char *name )
{
	sfx_t *sfx;
	if ( !sound_started )
		return;
	sfx = S_FindName( name, NULL );
	Cache_Check( &sfx->cache );
}

sfx_t *S_PrecacheSound( char *name )
{
	sfx_t *sfx;
	if ( !sound_started || nosound.value )
		return NULL;
	if ( Q_strlen( name ) >= MAX_QPATH )
		return NULL;
	if ( name[0] == '*' || name[0] == '!' )
		return S_FindName( name, NULL );

	sfx = S_FindName( name, NULL );
	if ( !fs_lazy_precache.value )
		S_LoadSound( sfx, NULL );
	return sfx;
}

int SND_FStreamIsPlaying( sfx_t *sfx )
{
	int ch_idx;

	for ( ch_idx = NUM_AMBIENTS; ch_idx < total_channels; ch_idx++ )
	{
		if ( sfx == channels[ch_idx].sfx )
			return 1;
	}
	return 0;
}

channel_t *SND_PickDynamicChannel( int entnum, int entchannel, sfx_t *sfx )
{
	int ch_idx, first_to_die, life_left;

	if ( entchannel == CHAN_STREAM && SND_FStreamIsPlaying( sfx ) )
		return NULL;

	first_to_die = -1;
	life_left = INT_MAX;
	for ( ch_idx = NUM_AMBIENTS; ch_idx < NUM_AMBIENTS + MAX_DYNAMIC_CHANNELS; ch_idx++ )
	{
		if ( channels[ch_idx].entchannel == CHAN_STREAM && wavstreams[ch_idx].hFile )
		{
			if ( entchannel == CHAN_VOICE )
				return NULL;
			continue;
		}

		if ( entchannel != 0 && channels[ch_idx].entnum == entnum &&
			( channels[ch_idx].entchannel == entchannel || entchannel == -1 ) )
		{
			first_to_die = ch_idx;
			break;
		}

		if ( channels[ch_idx].entnum == cl.viewentity && entnum != cl.viewentity && channels[ch_idx].sfx )
			continue;
		if ( channels[ch_idx].end - paintedtime < life_left )
		{
			life_left = channels[ch_idx].end - paintedtime;
			first_to_die = ch_idx;
		}
	}
	if ( first_to_die == -1 )
		return NULL;
	if ( channels[first_to_die].sfx )
	{
		S_FreeChannel( &channels[first_to_die] );
		channels[first_to_die].sfx = NULL;
	}
	return &channels[first_to_die];
}

channel_t *SND_PickStaticChannel( int entnum, int entchannel, sfx_t *sfx )
{
	int i;
	channel_t *ch = NULL;

	if ( sfx->name[0] == '*' && SND_FStreamIsPlaying( sfx ) )
		return NULL;
	for ( i = NUM_AMBIENTS + MAX_DYNAMIC_CHANNELS; i < total_channels; i++ )
	{
		if ( !channels[i].sfx )
			break;
	}

	if ( i < total_channels )
	{
		ch = &channels[i];
	}
	else
	{
		if ( total_channels == MAX_CHANNELS )
		{
			Con_DPrintf( "total_channels == MAX_CHANNELS\n" );
			return NULL;
		}
		ch = &channels[total_channels];
		total_channels++;
	}
	return ch;
}

void SND_Spatialize( channel_t *ch )
{
	vec_t dot, dist, lscale, rscale, scale;
	vec3_t source_vec;
	sfx_t *snd;
	cl_entity_t *pent;

	if ( ch->entnum == cl.viewentity )
	{
		ch->leftvol = ch->master_vol;
		ch->rightvol = ch->master_vol;
		VOX_SetChanVol( ch );
		return;
	}

	if ( ch->entnum > 0 && ch->entnum < cl.num_entities )
	{
		pent = &cl_entities[ch->entnum];
		if ( pent && pent->model && pent->curstate.messagenum == cl.parsecount )
		{
			VectorCopy( pent->origin, ch->origin );
			if ( pent->model->type == mod_brush )
			{
				ch->origin[0] += ( pent->model->mins[0] + pent->model->maxs[0] ) * 0.5;
				ch->origin[1] += ( pent->model->mins[1] + pent->model->maxs[1] ) * 0.5;
				ch->origin[2] += ( pent->model->mins[2] + pent->model->maxs[2] ) * 0.5;
			}
		}
	}

	VectorSubtract( ch->origin, listener_origin, source_vec );
	dist = VectorNormalize( source_vec ) * ch->dist_mult;
	dot = DotProduct( listener_right, source_vec );
	if ( shm && shm->channels == 1 )
		rscale = lscale = 1.0;
	else
	{
		rscale = 1.0 + dot;
		lscale = 1.0 - dot;
	}

	scale = ( 1.0 - dist ) * rscale;
	ch->rightvol = ch->master_vol * scale;
	scale = ( 1.0 - dist ) * lscale;
	ch->leftvol = ch->master_vol * scale;
	VOX_SetChanVol( ch );
	if ( ch->rightvol < 0 )
		ch->rightvol = 0;
	if ( ch->leftvol < 0 )
		ch->leftvol = 0;
}

int S_AlterChannel( int entnum, int entchannel, sfx_t *sfx, int vol, int pitch, int flags )
{
	int ch_idx;

	if ( sfx->name[0] == '!' )
	{
		for ( ch_idx = NUM_AMBIENTS; ch_idx < total_channels; ch_idx++ )
		{
			if ( channels[ch_idx].entnum == entnum &&
				channels[ch_idx].entchannel == entchannel &&
				channels[ch_idx].sfx &&
				channels[ch_idx].isentence >= 0 )
			{
				if ( flags & SND_CHANGE_PITCH )
					channels[ch_idx].pitch = pitch;
				if ( flags & SND_CHANGE_VOL )
					channels[ch_idx].master_vol = vol;
				if ( flags & SND_STOP )
					S_FreeChannel( &channels[ch_idx] );
				return 1;
			}
		}
	}
	else
	{
		for ( ch_idx = NUM_AMBIENTS; ch_idx < total_channels; ch_idx++ )
		{
			if ( channels[ch_idx].entnum == entnum &&
				channels[ch_idx].entchannel == entchannel &&
				channels[ch_idx].sfx == sfx )
			{
				if ( flags & SND_CHANGE_PITCH )
					channels[ch_idx].pitch = pitch;
				if ( flags & SND_CHANGE_VOL )
					channels[ch_idx].master_vol = vol;
				if ( flags & SND_STOP )
					S_FreeChannel( &channels[ch_idx] );
				return 1;
			}
		}
	}
	return 0;
}

void S_StartDynamicSound( int entnum, int entchannel, sfx_t *sfx, vec_t *origin, float fvol, float attenuation, int flags, int pitch )
{
	channel_t *target_chan, *check;
	sfxcache_t *sc;
	int vol, ch_idx, skip, fsentence;

	if ( !sound_started || !sfx )
		return;
	if ( nosound.value )
		return;
	if ( sfx->name[0] == '*' )
		entchannel = CHAN_STREAM;
	if ( entchannel == CHAN_STREAM && pitch != PITCH_NORM )
	{
		Con_DPrintf( "Warning: pitch shift ignored on stream sound %s\n", sfx->name );
		pitch = PITCH_NORM;
	}
	vol = fvol * 255;
	if ( vol > 255 )
	{
		Con_DPrintf( "S_StartDynamicSound: %s volume > 255", sfx->name );
		vol = 255;
	}
	if ( flags & ( SND_STOP | SND_CHANGE_VOL | SND_CHANGE_PITCH ) )
	{
		if ( S_AlterChannel( entnum, entchannel, sfx, vol, pitch, flags ) )
			return;
		if ( flags & SND_STOP )
			return;
	}
	if ( !pitch )
	{
		Con_DPrintf( "Warning: S_StartDynamicSound Ignored, called with pitch 0" );
		return;
	}
	pitch = pitch * ( ( sys_timescale.value + 1.0f ) * 0.5f );

	target_chan = SND_PickDynamicChannel( entnum, entchannel, sfx );
	if ( !target_chan )
		return;
	if ( sfx->name[0] == '!' || sfx->name[0] == '#' )
		fsentence = true;
	else
		fsentence = false;

	Q_memset( target_chan, 0, sizeof( *target_chan ) );
	VectorCopy( origin, target_chan->origin );
	target_chan->dist_mult = attenuation / sound_nominal_clip_dist;
	target_chan->master_vol = vol;
	target_chan->entnum = entnum;
	target_chan->entchannel = entchannel;
	target_chan->pitch = pitch;
	target_chan->isentence = -1;

	SND_Spatialize( target_chan );
	if ( !target_chan->leftvol && !target_chan->rightvol && entchannel != CHAN_STREAM )
	{
		target_chan->sfx = NULL;
		return;
	}

	if ( fsentence )
	{
		char name[MAX_QPATH];
		Q_strncpy( name, sfx->name + 1, sizeof( name ) - 1 );
		name[sizeof( name ) - 1] = 0;
		sc = VOX_LoadSound( target_chan, name );
	}
	else
	{
		sc = S_LoadSound( sfx, target_chan );
		target_chan->sfx = sfx;
	}
	if ( !sc )
	{
		target_chan->sfx = NULL;
		return;
	}
	target_chan->pos = 0;
	target_chan->end = paintedtime + sc->length;
	if ( pitch != PITCH_NORM && !fsentence )
		VOX_MakeSingleWordSentence( target_chan, pitch );
	VOX_TrimStartEndTimes( target_chan, sc );
	SND_InitMouth( entnum, entchannel );

	check = &channels[NUM_AMBIENTS];
	for ( ch_idx = NUM_AMBIENTS; ch_idx < NUM_AMBIENTS + MAX_DYNAMIC_CHANNELS; ch_idx++, check++ )
	{
		if ( check == target_chan )
			continue;
		if ( check->sfx == sfx && !check->pos )
		{
			skip = RandomLong( 0, 0.1 * shm->speed );
			if ( skip >= target_chan->end )
				skip = target_chan->end - 1;
			target_chan->pos += skip;
			target_chan->end -= skip;
			break;
		}
	}
}

void S_StartStaticSound( int entnum, int entchannel, sfx_t *sfxin, vec_t *origin, float fvol, float attenuation, int flags, int pitch )
{
	channel_t *ch;
	sfxcache_t *sc;
	int fvox;
	sfx_t *sfx = sfxin;
	int vol;

	if ( !sfx )
		return;
	if ( sfx->name[0] == '*' )
		entchannel = CHAN_STREAM;
	if ( entchannel == CHAN_STREAM && pitch != PITCH_NORM )
	{
		Con_DPrintf( "Warning: pitch shift ignored on stream sound %s\n", sfx->name );
		pitch = PITCH_NORM;
	}
	vol = fvol * 255;
	if ( vol > 255 )
	{
		Con_DPrintf( "S_StartStaticSound: %s volume > 255", sfx->name );
		vol = 255;
	}
	if ( flags & ( SND_STOP | SND_CHANGE_VOL | SND_CHANGE_PITCH ) )
	{
		if ( S_AlterChannel( entnum, entchannel, sfx, vol, pitch, flags ) )
			return;
		if ( flags & SND_STOP )
			return;
	}
	if ( !pitch )
	{
		Con_DPrintf( "Warning: S_StartStaticSound Ignored, called with pitch 0" );
		return;
	}
	pitch = pitch * ( ( sys_timescale.value + 1.0f ) * 0.5f );

	ch = SND_PickStaticChannel( entnum, entchannel, sfx );
	if ( !ch )
		return;

	if ( sfx->name[0] == '!' || sfx->name[0] == '#' )
	{
		char name[MAX_QPATH];
		Q_strncpy( name, sfx->name + 1, sizeof( name ) - 1 );
		name[sizeof( name ) - 1] = 0;
		sc = VOX_LoadSound( ch, name );
		fvox = true;
	}
	else
	{
		sc = S_LoadSound( sfx, ch );
		ch->sfx = sfx;
		fvox = false;
		ch->isentence = -1;
	}
	if ( !sc )
	{
		ch->sfx = NULL;
		return;
	}

	VectorCopy( origin, ch->origin );
	ch->master_vol = vol;
	ch->dist_mult = attenuation / sound_nominal_clip_dist;
	ch->pos = 0;
	ch->end = paintedtime + sc->length;
	ch->pitch = pitch;
	ch->entnum = entnum;
	ch->entchannel = entchannel;
	if ( pitch != PITCH_NORM && !fvox )
		VOX_MakeSingleWordSentence( ch, pitch );
	VOX_TrimStartEndTimes( ch, sc );
	SND_Spatialize( ch );
}

void S_StopSound( int entnum, int entchannel )
{
	int i;

	for ( i = NUM_AMBIENTS; i < total_channels; i++ )
	{
		if ( channels[i].entnum == entnum && channels[i].entchannel == entchannel )
			S_FreeChannel( &channels[i] );
	}
}

void S_StopAllSounds( qboolean clear )
{
	int i;

	if ( !sound_started )
		return;
	total_channels = NUM_AMBIENTS + MAX_DYNAMIC_CHANNELS;
	for ( i = 0; i < MAX_CHANNELS; i++ )
	{
		if ( channels[i].sfx )
			S_FreeChannel( &channels[i] );
	}
	Q_memset( channels, 0, sizeof( channels ) );
	Wavstream_Init();
	if ( clear )
		S_ClearBuffer();
}

void S_StopAllSoundsC( void )
{
	S_StopAllSounds( true );
}

void S_ClearBuffer( void )
{
	int clear;
	if ( !sound_started || !shm )
		return;
	clear = shm->samplebits == 8 ? 0x80 : 0;
	Q_memset( shm->buffer, clear, shm->samples * shm->samplebits / 8 );
}

void S_UpdateAmbientSounds( void )
{
	mleaf_t *l;
	float vol;
	int ambient_channel;
	channel_t *chan;

	if ( !snd_ambient || !cl.worldmodel )
		return;
	l = Mod_PointInLeaf( listener_origin, cl.worldmodel );
	if ( !l || !ambient_level.value )
	{
		for ( ambient_channel = 0; ambient_channel < NUM_AMBIENTS; ambient_channel++ )
			channels[ambient_channel].sfx = NULL;
		return;
	}

	for ( ambient_channel = 0; ambient_channel < NUM_AMBIENTS; ambient_channel++ )
	{
		chan = &channels[ambient_channel];
		chan->sfx = ambient_sfx[ambient_channel];
		vol = ambient_level.value * l->ambient_sound_level[ambient_channel];
		if ( vol < 8 )
			vol = 0;
		if ( chan->master_vol < vol )
		{
			chan->master_vol += host_frametime * ambient_fade.value;
			if ( chan->master_vol > vol )
				chan->master_vol = vol;
		}
		else if ( chan->master_vol > vol )
		{
			chan->master_vol -= host_frametime * ambient_fade.value;
			if ( chan->master_vol < vol )
				chan->master_vol = vol;
		}
		chan->leftvol = chan->rightvol = chan->master_vol;
	}
}

void S_RawSamples( int samples, int rate, int width, int channels, byte *data, float volume )
{
	int i, src, dst;
	float scale;
	int intVolume;

	if ( s_rawend < paintedtime )
		s_rawend = paintedtime;
	scale = (float)rate / shm->speed;
	intVolume = volume * 256;

	if ( channels == 2 && width == 2 )
	{
		for ( i = 0; ; i++ )
		{
			src = i * scale;
			if ( src >= samples )
				break;
			dst = s_rawend & ( MAX_RAW_SAMPLES - 1 );
			s_rawend++;
			s_rawsamples[dst].left = ((short *)data)[src * 2] * intVolume;
			s_rawsamples[dst].right = ((short *)data)[src * 2 + 1] * intVolume;
		}
	}
	else if ( channels == 1 && width == 2 )
	{
		for ( i = 0; ; i++ )
		{
			src = i * scale;
			if ( src >= samples )
				break;
			dst = s_rawend & ( MAX_RAW_SAMPLES - 1 );
			s_rawend++;
			s_rawsamples[dst].left = ((short *)data)[src] * intVolume;
			s_rawsamples[dst].right = ((short *)data)[src] * intVolume;
		}
	}
	else if ( channels == 2 && width == 1 )
	{
		intVolume *= 256;
		for ( i = 0; ; i++ )
		{
			src = i * scale;
			if ( src >= samples )
				break;
			dst = s_rawend & ( MAX_RAW_SAMPLES - 1 );
			s_rawend++;
			s_rawsamples[dst].left = ( data[src * 2] - 128 ) * intVolume;
			s_rawsamples[dst].right = ( data[src * 2 + 1] - 128 ) * intVolume;
		}
	}
	else if ( channels == 1 && width == 1 )
	{
		intVolume *= 256;
		for ( i = 0; ; i++ )
		{
			src = i * scale;
			if ( src >= samples )
				break;
			dst = s_rawend & ( MAX_RAW_SAMPLES - 1 );
			s_rawend++;
			s_rawsamples[dst].left = ( data[src] - 128 ) * intVolume;
			s_rawsamples[dst].right = ( data[src] - 128 ) * intVolume;
		}
	}
}

void S_Update( vec_t *origin, vec_t *forward, vec_t *right, vec_t *up )
{
	int i, total;
	channel_t *ch, *combine;

	if ( !sound_started || snd_blocked > 0 )
		return;

	VectorCopy( origin, listener_origin );
	VectorCopy( forward, listener_forward );
	VectorCopy( right, listener_right );
	VectorCopy( up, listener_up );
	S_UpdateAmbientSounds();

	combine = NULL;
	ch = &channels[NUM_AMBIENTS];
	for ( i = NUM_AMBIENTS; i < total_channels; i++, ch++ )
	{
		if ( ch->sfx )
			SND_Spatialize( ch );
	}

	if ( snd_show.value )
	{
		total = 0;
		ch = channels;
		for ( i = 0; i < total_channels; i++, ch++ )
		{
			if ( ch->sfx && ( ch->leftvol || ch->rightvol ) )
			{
				Con_Printf( "%3i %3i %s\n", ch->leftvol, ch->rightvol, ch->sfx->name );
				total++;
			}
		}
		Con_Printf( "----(%i)----\n", total );
	}
	S_Update_();
}

void GetSoundtime( void )
{
	int samplepos;
	static int buffers, oldsamplepos;
	int fullsamples;

	if ( shm )
		fullsamples = shm->samples / shm->channels;
	samplepos = SNDDMA_GetDMAPos();
	if ( samplepos < oldsamplepos )
	{
		buffers++;
		if ( paintedtime > 0x40000000 )
		{
			buffers = 0;
			paintedtime = fullsamples;
			S_StopAllSounds( true );
		}
	}

	oldsamplepos = samplepos;
	if ( shm )
		soundtime = buffers * fullsamples + samplepos / shm->channels;
}

void S_PrintStats( void )
{
	channel_t *ch;
	int i;

	if ( !s_show.value || cl.maxclients > 2 )
		return;
	for ( i = 0, ch = channels; i < total_channels; i++, ch++ )
	{
		if ( !ch->sfx )
		{
			Con_NPrintf( i & 31, "" );
			continue;
		}
		Con_NPrintf( i & 31, "%s %03i %02i %20s", vstr( ch->origin ), ch->entnum, ch->entchannel, ch->sfx->name );
	}
}

void S_ExtraUpdate( void )
{
	if ( !VGuiWrap2_IsGameUIVisible() )
	{
		SDL_PumpEvents();
		ClientDLL_IN_Accumulate();
	}
	if ( snd_noextraupdate.value )
		return;
	S_Update_();
}

void S_Update_( void )
{
	unsigned int endtime;
	int samps;

	if ( !sound_started || snd_blocked > 0 )
		return;
	GetSoundtime();
	if ( shm )
	{
		endtime = soundtime + _snd_mixahead.value * shm->dmaspeed;
		samps = shm->samples >> ( shm->channels - 1 );
	}
	if ( (int)( endtime - soundtime ) > samps )
		endtime = soundtime + samps;
	S_PaintChannels( endtime >> 1 );
	SNDDMA_Submit();
}

extern portable_samplepair_t paintbuffer[1026];

void S_Play( void )
{
	static int hash = 345;
	int i;
	char name[256];
	sfx_t *sfx;

	if ( !speak_enable.value )
		return;
	for ( i = 1; i < Cmd_Argc(); i++ )
	{
		Q_strncpy( name, Cmd_Argv( i ), sizeof( name ) - 5 );
		name[sizeof( name ) - 5] = 0;
		if ( !Q_strrchr( Cmd_Argv( i ), '.' ) )
			Q_strcat( name, ".wav" );
		sfx = S_PrecacheSound( name );
		S_StartDynamicSound( hash++, CHAN_AUTO, sfx, listener_origin, 1.0, 1.0, 0, PITCH_NORM );
	}
}

void S_PlayVol( void )
{
	static int hash = 543;
	int i;
	float vol;
	char name[256];
	sfx_t *sfx;

	if ( !speak_enable.value )
		return;
	for ( i = 1; i < Cmd_Argc(); i += 2 )
	{
		Q_strncpy( name, Cmd_Argv( i ), sizeof( name ) - 5 );
		name[sizeof( name ) - 5] = 0;
		if ( !Q_strrchr( Cmd_Argv( i ), '.' ) )
			Q_strcat( name, ".wav" );
		sfx = S_PrecacheSound( name );
		vol = Q_atof( Cmd_Argv( i + 1 ) );
		S_StartDynamicSound( hash++, CHAN_AUTO, sfx, listener_origin, vol, 1.0, 0, PITCH_NORM );
	}
}

void S_SoundList( void )
{
	int i;
	sfx_t *sfx;
	sfxcache_t *sc;
	int size, total;

	total = 0;
	for ( i = 0, sfx = known_sfx; i < num_sfx; i++, sfx++ )
	{
		sc = Cache_Check( &sfx->cache );
		if ( !sc )
			continue;
		size = sc->length * sc->width * ( sc->stereo + 1 );
		total += size;

		if ( sc->loopstart >= 0 )
			Con_Printf( "L" );
		else
			Con_Printf( " " );
		Con_Printf( "(%2db) %6i : %s\n", sc->width * 8, size, sfx->name );
	}
	Con_Printf( "Total resident: %i\n", total );
}

void S_LocalSound( char *sound )
{
	sfx_t *sfx;

	if ( nosound.value || !sound_started )
		return;
	sfx = S_PrecacheSound( sound );
	if ( !sfx )
	{
		Con_Printf( "S_LocalSound: can't cache %s\n", sound );
		return;
	}
	S_StartDynamicSound( cl.viewentity, -1, sfx, vec3_origin, 1, 1, 0, PITCH_NORM );
}

DWORD timeGetTime( void )
{
	extern time_t time();
	return time( NULL );
}

void S_Say( void )
{
	sfx_t *sfx;
	char sound[256];

	if ( nosound.value || !sound_started || Cmd_Argc() < 2 || !speak_enable.value )
		return;
	Q_strncpy( sound, Cmd_Argv( 1 ), sizeof( sound ) - 1 );
	sound[sizeof( sound ) - 1] = 0;

	if ( !Q_strcmp( sound, "dsp" ) )
	{
		DWORD time;
		int i, count = 10000;
		for ( i = 0; i < 512; i++ )
		{
			paintbuffer[i].left = RandomLong( 0, 2999 );
			paintbuffer[i].right = RandomLong( 0, 2999 );
		}
		Con_Printf( "Start profiling 10,000 calls to DSP\n" );
		time = timeGetTime();
		while ( count-- )
			SX_RoomFX( 512, 1, 1 );
		Con_Printf( "%d milliseconds \n", timeGetTime() - time );
		return;
	}
	if ( !Q_strcmp( sound, "paint" ) )
	{
		DWORD time;
		int count = 10000;
		static int hash = 543;
		sfx_t *sfx;
		int psav = paintedtime;
		Con_Printf( "Start profiling S_PaintChannels\n" );
		sfx = S_PrecacheSound( "ambience/labdrone1.wav" );
		S_StartDynamicSound( hash++, CHAN_AUTO, sfx, listener_origin, 1.0, 1.0, 0, PITCH_NORM );
		time = timeGetTime();
		S_PaintChannels( paintedtime + count * 512 );
		Con_Printf( "%d milliseconds \n", timeGetTime() - time );
		paintedtime = psav;
		return;
	}

	if ( sound[0] == '!' )
	{
		sfx = S_FindName( sound, NULL );
		if ( !sfx )
		{
			Con_Printf( "S_Say: can't find sentence name %s\n", sound );
			return;
		}
		S_StartDynamicSound( cl.viewentity, -1, sfx, vec3_origin, 1, 1, 0, PITCH_NORM );
	}
	else
	{
		snprintf( sound, sizeof( sound ), "xxtestxx %s", Cmd_Argv( 1 ) );
		sound[8] = 0;
		rgpszrawsentence[cszrawsentences] = sound;
		cszrawsentences++;
		sfx = S_PrecacheSound( "!xxtestxx" );
		if ( !sfx )
		{
			Con_Printf( "S_Say: can't cache %s\n", sound );
			return;
		}
		S_StartDynamicSound( cl.viewentity, -1, sfx, vec3_origin, 1, 1, 0, PITCH_NORM );
		rgpszrawsentence[--cszrawsentences] = NULL;
	}
}

void S_Say_Reliable( void )
{
	sfx_t *sfx;
	char sound[256];

	if ( nosound.value || !sound_started || Cmd_Argc() < 2 || !speak_enable.value )
		return;
	Q_strncpy( sound, Cmd_Argv( 1 ), sizeof( sound ) - 1 );
	sound[sizeof( sound ) - 1] = 0;

	if ( sound[0] == '!' )
	{
		sfx = S_FindName( sound, NULL );
		if ( !sfx )
		{
			Con_Printf( "S_Say_Reliable: can't find sentence name %s\n", sound );
			return;
		}
		S_StartStaticSound( cl.viewentity, CHAN_STATIC, sfx, vec3_origin, 1, 1, 0, PITCH_NORM );
	}
	else
	{
		snprintf( sound, sizeof( sound ), "xxtestxx %s", Cmd_Argv( 1 ) );
		sound[8] = 0;
		rgpszrawsentence[cszrawsentences] = sound;
		cszrawsentences++;
		sfx = S_PrecacheSound( "!xxtestxx" );
		if ( !sfx )
		{
			Con_Printf( "S_Say_Reliable: can't cache %s\n", sound );
			return;
		}
		S_StartStaticSound( cl.viewentity, CHAN_STATIC, sfx, vec3_origin, 1, 1, 0, PITCH_NORM );
		rgpszrawsentence[--cszrawsentences] = NULL;
	}
}

void S_ClearPrecache( void )
{
}

void S_BeginPrecaching( void )
{
	cl.fPrecaching = 1;
}

void S_EndPrecaching( void )
{
	cl.fPrecaching = 0;
}
