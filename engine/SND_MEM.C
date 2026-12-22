#include "quakedef.h"
#include <limits.h>

#define STREAM_BUFFER_SIZE 32768

sfxcache_t *VoiceSE_GetSFXCache( sfx_t *pSFX );
extern cvar_t fs_precache_timings;
byte *COM_LoadFileLimit( char *path, int pos, int cbmax, int *pcbread, FileHandle_t *phFile );
byte *COM_LoadStackFile( char *path, void *buffer, int bufsize, int *length );
int cache_full_cycle;

void ResampleSfx( sfx_t *sfx, int inrate, int inwidth, byte *data, int datasize )
{
	int outcount, srcsample;
	float stepscale;
	int i, sample, samplefrac, fracstep;
	unsigned int sampleprod;
	sfxcache_t *sc;

	sc = Cache_Check( &sfx->cache );
	if ( !sc )
		return;

	stepscale = shm ? (float)inrate / shm->speed : 1.0f;
	if ( stepscale == 2.0f && hisound.value )
	{
		stepscale = 1.0f;
		outcount = sc->length;
	}
	else
	{
		outcount = sc->length / stepscale;
		sc->length = outcount;
		if ( sc->loopstart != -1 )
			sc->loopstart = sc->loopstart / stepscale;

		if ( shm )
			sc->speed = shm->speed;
	}
	if ( loadas8bit.value )
		sc->width = 1;
	else
		sc->width = inwidth;
	sc->stereo = 0;

	if ( stepscale == 1.0f && inwidth == 1 && sc->width == 1 )
	{
		if ( outcount > datasize )
		{
			Con_DPrintf( "ResampleSfx: %s has invalid sample count: %d datasize: %d\n",
				sfx->name, outcount, datasize );
			memset( sc->data, 0, outcount );
			return;
		}

		for ( i = 0; i < outcount; i++ )
			((signed char *)sc->data)[i] = (int)data[i] - 128;
	}
	else
	{
		if ( stepscale != 1.0f && stepscale != 2.0f )
			Con_DPrintf( "WARNING! %s is causing runtime sample conversion!\n", sfx->name );

		samplefrac = 0;
		fracstep = stepscale * 256;
		if ( outcount > 0 )
		{
			sampleprod = (unsigned int)( outcount - 1 ) * fracstep;
			if ( sampleprod > INT_MAX || ( sampleprod >> 8 ) >= datasize )
			{
				Con_DPrintf( "ResampleSfx: %s has invalid resample count: %d step: %d datasize: %d\n",
					sfx->name, outcount, fracstep, datasize );
				memset( sc->data, 0, outcount );
				return;
			}
		}

		for ( i = 0; i < outcount; i++ )
		{
			srcsample = samplefrac >> 8;
			samplefrac += fracstep;
			if ( inwidth == 2 )
				sample = LittleShort( ((short *)data)[srcsample] );
			else
				sample = ( (int)data[srcsample] - 128 ) * 256;

			if ( sc->width == 2 )
				((short *)sc->data)[i] = sample;
			else
				((signed char *)sc->data)[i] = sample >> 8;
		}
	}
}

sfxcache_t *S_LoadSound( sfx_t *s, channel_t *ch )
{
	char namebuffer[256];
	byte *data = NULL;
	wavinfo_t info;
	int len, filesize;
	float stepscale;
	sfxcache_t *sc;
	byte stackbuf[1024];
	double startTime;
	FileHandle_t hFile;

	if ( s->name[0] == '*' )
		return S_LoadStreamSound( s, ch );
	if ( s->name[0] == '?' )
		return VoiceSE_GetSFXCache( s );

	sc = Cache_Check( &s->cache );
	if ( sc )
	{
		if ( !hisound.value && shm && sc->speed > shm->speed )
			Cache_Free( &s->cache );
		else
			return sc;
	}

	if ( fs_precache_timings.value )
		startTime = Sys_FloatTime();

	Q_strcpy( namebuffer, "sound" );
	if ( s->name[0] != '/' )
		strncat( namebuffer, "/", sizeof( namebuffer ) - strlen( namebuffer ) - 1 );
	strncat( namebuffer, s->name, sizeof( namebuffer ) - strlen( namebuffer ) - 1 );

	hFile = FS_Open( namebuffer, "rb" );
	if ( hFile )
	{
		data = FS_GetReadBuffer( hFile, &filesize );
		if ( !data )
		{
			filesize = FS_Size( hFile );
			data = Hunk_TempAlloc( filesize + 1 );
			FS_Read( data, filesize, 1, hFile );
			FS_Close( hFile );
			hFile = NULL;
		}
	}
	if ( !data )
	{
		namebuffer[0] = 0;
		if ( s->name[0] != '/' )
			strncat( namebuffer, "/", sizeof( namebuffer ) - strlen( namebuffer ) - 1 );
		strncat( namebuffer, s->name, sizeof( namebuffer ) - strlen( namebuffer ) - 1 );
		namebuffer[sizeof( namebuffer ) - 1] = 0;
		data = COM_LoadStackFile( namebuffer, stackbuf, sizeof( stackbuf ), &filesize );
		if ( !data )
		{
			Con_DPrintf( "S_LoadSound: Couldn't load %s\n", namebuffer );
			return NULL;
		}
	}

	if ( !GetWavinfo( s->name, data, filesize, &info ) )
	{
		Con_DPrintf( "Failed loading %s\n", s->name );
		return NULL;
	}
	if ( info.channels != 1 )
	{
		Con_DPrintf( "%s is a stereo sample\n", s->name );
		return NULL;
	}
	if ( !info.rate )
	{
		Con_DPrintf( "Invalid rate: %s\n", s->name );
		return NULL;
	}
	if ( info.dataofs >= filesize )
	{
		Con_DPrintf( "%s has invalid data offset\n", s->name );
		return NULL;
	}

	if ( !shm || info.rate == shm->speed || ( info.rate == 2 * shm->speed && hisound.value > 0 ) )
		stepscale = 1.0f;
	else
		stepscale = (float)info.rate / shm->speed;
	if ( !stepscale )
	{
		Con_DPrintf( "Invalid stepscale: %s\n", s->name );
		return NULL;
	}
	len = info.samples / stepscale;
	if ( len && INT_MAX / len < info.channels )
	{
		Con_DPrintf( "Invalid length (s/c): %s\n", s->name );
		return NULL;
	}
	len *= info.channels;
	if ( len && INT_MAX / len < info.width )
	{
		Con_DPrintf( "Invalid length (s/c/w): %s\n", s->name );
		return NULL;
	}
	len *= info.width;
	if ( INT_MAX - len < sizeof( sfxcache_t ) )
		Con_DPrintf( "Invalid length (s/c/w/sfx): %s\n", s->name );

	sc = Cache_Alloc( &s->cache, len + sizeof( sfxcache_t ), s->name );
	if ( !sc )
		return NULL;
	sc->length = info.samples;
	sc->loopstart = info.loopstart;
	sc->speed = info.rate;
	sc->width = info.width;
	sc->stereo = info.channels;

	ResampleSfx( s, sc->speed, sc->width, data + info.dataofs, filesize - info.dataofs );
	if ( hFile )
	{
		FS_ReleaseReadBuffer( hFile, data );
		FS_Close( hFile );
	}
	if ( fs_precache_timings.value )
		Con_DPrintf( "fs_precache_timings: loaded sound %s in time %.3f sec\n", namebuffer, (float)( Sys_FloatTime() - startTime ) );
	return sc;
}

sfxcache_t *S_LoadStreamSound( sfx_t *s, channel_t *ch )
{
	char namebuffer[256], wavname[MAX_QPATH];
	byte *data;
	wavinfo_t info;
	sfxcache_t *sc;
	int cbread, i;
	int ffirstload = 0;

	if ( cl.fPrecaching )
		return NULL;

	i = ( (byte *)ch - (byte *)channels ) / sizeof( channel_t );
	Q_strncpy( wavname, s->name + 1, sizeof( wavname ) - 1 );
	wavname[sizeof( wavname ) - 1] = 0;
	sc = Cache_Check( &s->cache );
	if ( sc && wavstreams[i].hFile )
		return sc;

	Q_strcpy( namebuffer, "sound" );
	if ( wavname[0] != '/' )
		strncat( namebuffer, "/", sizeof( namebuffer ) - strlen( namebuffer ) - 1 );
	strncat( namebuffer, wavname, sizeof( namebuffer ) - strlen( namebuffer ) - 1 );

	if ( !wavstreams[i].hFile )
		ffirstload = 1;

	data = COM_LoadFileLimit( namebuffer, wavstreams[i].lastposloaded, STREAM_BUFFER_SIZE, &cbread, &wavstreams[i].hFile );
	if ( !data )
	{
		Con_DPrintf( "S_LoadStreamSound: Couldn't load %s\n", namebuffer );
		return NULL;
	}
	if ( ffirstload )
	{
		if ( !GetWavinfo( s->name, data, cbread, &info ) )
		{
			Con_DPrintf( "Failed loading %s\n", wavname );
			return NULL;
		}
		if ( info.channels != 1 )
		{
			Con_DPrintf( "%s is a stereo sample\n", wavname );
			return NULL;
		}
		if ( info.width != 1 )
		{
			Con_DPrintf( "%s is a 16 bit sample\n", wavname );
			return NULL;
		}
		if ( shm && info.rate != shm->speed )
		{
			Con_DPrintf( "%s ignored, not stored at playback sample rate!\n", wavname );
			return NULL;
		}
	}
	else
	{
		info = wavstreams[i].info;
	}

	if ( ffirstload )
		wavstreams[i].csamplesinmem = cbread - info.dataofs;
	else
		wavstreams[i].csamplesinmem = cbread;

	if ( wavstreams[i].csamplesinmem > info.samples - wavstreams[i].csamplesplayed )
		wavstreams[i].csamplesinmem = info.samples - wavstreams[i].csamplesplayed;
	wavstreams[i].info = info;

	if ( !sc )
	{
		sc = Cache_Alloc( &s->cache, (int)sizeof( sfxcache_t ) + min( cbread, STREAM_BUFFER_SIZE ), wavname );
	}
	if ( !sc )
		return NULL;

	sc->length = wavstreams[i].csamplesinmem;
	sc->loopstart = info.loopstart;
	sc->speed = info.rate;
	sc->width = info.width;
	sc->stereo = info.channels;
	if ( ffirstload )
		ResampleSfx( s, sc->speed, sc->width, data + info.dataofs, cbread - info.dataofs );
	else
		ResampleSfx( s, sc->speed, sc->width, data, cbread );
	return sc;
}


byte *data_p;
byte *iff_end;
byte *last_chunk;
byte *iff_data;
int iff_chunk_len;

short GetLittleShort( void )
{
	short val;
	val = data_p[0] + ( data_p[1] << 8 );
	data_p += 2;
	return val;
}

int GetLittleLong( void )
{
	int val;
	val = data_p[0];
	val += data_p[1] << 8;
	val += data_p[2] << 16;
	val += data_p[3] << 24;
	data_p += 4;
	return val;
}

void FindNextChunk( char *name )
{
	while ( 1 )
	{
		data_p = last_chunk;
		if ( data_p >= iff_end )
		{
			data_p = NULL;
			return;
		}
		data_p += 4;
		iff_chunk_len = GetLittleLong();
		if ( iff_chunk_len < 0 || ( !stricmp( name, "LIST" ) && data_p + iff_chunk_len > iff_end ) )
		{
			data_p = NULL;
			return;
		}
		if ( iff_chunk_len > 100 * 1024 * 1024 )
		{
			data_p = NULL;
			return;
		}
		data_p -= 8;
		last_chunk = data_p + 8 + ( ( iff_chunk_len + 1 ) & ~1 );
		if ( !Q_strncmp( (char *)data_p, name, 4 ) )
			return;
	}
}

void FindChunk( char *name )
{
	last_chunk = iff_data;
	FindNextChunk( name );
}

void DumpChunks( void )
{
	char str[5];
	str[4] = 0;
	data_p = iff_data;
	do
	{
		Q_memcpy( str, data_p, 4 );
		data_p += 4;
		iff_chunk_len = GetLittleLong();
		Con_Printf( "0x%x : %s (%d)\n", data_p - 4, str, iff_chunk_len );
		data_p += ( iff_chunk_len + 1 ) & ~1;
	}
	while ( data_p < iff_end );
}

qboolean GetWavinfo( char *name, byte *wav, int wavlength, wavinfo_t *info )
{
	int i, format, samples;

	if ( !wav || !info )
		return false;
	Q_memset( info, 0, sizeof( *info ) );

	iff_data = wav;
	iff_end = wav + wavlength;
	FindChunk( "RIFF" );
	if ( !data_p || Q_strncmp( (char *)data_p + 8, "WAVE", 4 ) )
	{
		Con_Printf( "Missing RIFF/WAVE chunks\n" );
		return false;
	}
	iff_data = data_p + 12;

	FindChunk( "fmt " );
	if ( !data_p )
	{
		Con_Printf( "Missing fmt chunk\n" );
		return false;
	}
	data_p += 8;
	format = GetLittleShort();
	if ( format != 1 )
	{
		Con_Printf( "Microsoft PCM format only\n" );
		return false;
	}
	info->channels = GetLittleShort();
	info->rate = GetLittleLong();
	data_p += 4 + 2;
	info->width = GetLittleShort() / 8;
	if ( !info->width )
	{
		Con_Printf( "Invalid sample width\n" );
		return false;
	}

	FindChunk( "cue " );
	if ( data_p )
	{
		data_p += 32;
		info->loopstart = GetLittleLong();
		FindNextChunk( "LIST" );
		if ( data_p && !Q_strncmp( (char *)data_p + 28, "mark", 4 ) )
		{
			data_p += 24;
			i = GetLittleLong();
			info->samples = info->loopstart + i;
		}
	}
	else
		info->loopstart = -1;

	FindChunk( "data" );
	if ( !data_p )
	{
		Con_Printf( "Missing data chunk\n" );
		return false;
	}
	data_p += 4;
	samples = GetLittleLong() / info->width;
	if ( info->samples )
	{
		if ( samples < info->samples )
			Sys_Error( "Sound %s has a bad loop length", name );
	}
	else
		info->samples = samples;
	info->dataofs = data_p - wav;
	if ( info->channels < 0 || info->rate < 0 || info->width < 0 || info->samples < 0 )
	{
		Con_Printf( "Invalid wav info: %s\n", name );
		return false;
	}
	return true;
}
