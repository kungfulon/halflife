#ifndef HL_ENGINE_SOUND_H
#define HL_ENGINE_SOUND_H

#ifndef HL_ENGINE_SFX_LAYOUT_ONLY
typedef struct sfx_s sfx_t;
#endif

struct sfx_s
{
	char name[64];
	cache_user_t cache;
	int servercount;
};

#if defined( HW_ENGINE ) && !defined( HL_ENGINE_SFX_LAYOUT_ONLY )
#include "snd_win.h"

#define SND_SENTENCE (1<<4)
#define MAX_CHANNELS 128
#define MAX_RAW_SAMPLES 8192
#define MAX_DYNAMIC_CHANNELS 32
#define MAX_SFX 1024

typedef struct
{
	int left;
	int right;
} portable_samplepair_t;

#ifdef HL_ENGINE_VOICE_MIXER
struct sfxcache_s;
typedef int (*GetSoundDataFn)( struct sfxcache_s *, char *, int, int, int );
#endif

typedef struct sfxcache_s
{
	int length;
	int loopstart;
	int speed;
	int width;
	int stereo;
	byte data[1];
} sfxcache_t;

typedef struct
{
	qboolean gamealive;
	qboolean soundalive;
	qboolean splitbuffer;
	int channels;
	int samples;
	int submission_chunk;
	int samplepos;
	int samplebits;
	int speed;
	int dmaspeed;
	unsigned char *buffer;
} dma_t;

typedef struct
{
	sfx_t *sfx;
	int leftvol;
	int rightvol;
	int end;
	int pos;
	int looping;
	int entnum;
	int entchannel;
	vec3_t origin;
	vec_t dist_mult;
	int master_vol;
	int isentence;
	int iword;
	int pitch;
} channel_t;

typedef struct
{
	int rate;
	int width;
	int channels;
	int loopstart;
	int samples;
	int dataofs;
} wavinfo_t;

typedef struct wavstream_s
{
	int csamplesplayed;
	int csamplesinmem;
	FileHandle_t hFile;
	wavinfo_t info;
	int lastposloaded;
} wavstream_t;

typedef struct voxword
{
	int volume;
	int pitch;
	int start;
	int end;
	int cbtrim;
	int fKeepCached;
	int samplefrac;
	int timecompress;
	sfx_t *sfx;
} voxword_t;

#ifdef __cplusplus
extern "C" {
#endif

extern channel_t channels[128];
extern wavstream_t wavstreams[128];
extern int total_channels;
extern int snd_blocked;
extern qboolean snd_initialized;
extern volatile dma_t *shm;
extern volatile dma_t sn;
extern vec3_t listener_origin;
extern vec3_t listener_forward;
extern vec3_t listener_right;
extern vec3_t listener_up;
extern vec_t sound_nominal_clip_dist;
extern int soundtime;
extern int paintedtime;
extern int s_rawend;
extern portable_samplepair_t s_rawsamples[8192];
extern sfx_t *known_sfx;
extern int num_sfx;
extern sfx_t *ambient_sfx[4];
extern int desired_speed;
extern int desired_bits;
extern int sound_started;
extern cvar_t s_show;
extern cvar_t a3d;
extern cvar_t s_eax;
extern cvar_t bgmvolume;
extern cvar_t MP3Volume;
extern cvar_t MP3FadeTime;
extern cvar_t volume;
extern cvar_t suitvolume;
extern cvar_t hisound;
extern cvar_t nosound;
extern cvar_t loadas8bit;
extern cvar_t ambient_level;
extern cvar_t ambient_fade;
extern cvar_t snd_noextraupdate;
extern cvar_t snd_show;
extern cvar_t _snd_mixahead;
extern cvar_t speak_enable;
extern qboolean fakedma;
extern int fakedma_updates;
extern float g_SND_VoiceOverdrive;

#ifndef HL_ENGINE_SOUND_NO_MIXER
extern portable_samplepair_t paintbuffer[1026];
extern int snd_scaletable[32][256];
extern int *snd_p;
extern int snd_linear_count;
extern int snd_vol;
extern short int *snd_out;
extern int rgsxlp[10];
extern int sxamodl;
extern int sxamodr;
extern int sxamodlt;
extern int sxamodrt;
extern int sxmod1;
extern int sxmod2;
extern int sxmod1cur;
extern int sxmod2cur;
extern cvar_t sxdly_delay;
extern cvar_t sxdly_feedback;
extern cvar_t sxdly_lp;
extern float sxdly_delayprev;
extern cvar_t sxrvb_size;
extern cvar_t sxrvb_feedback;
extern cvar_t sxrvb_lp;
extern float sxrvb_sizeprev;
extern cvar_t sxste_delay;
extern float sxste_delayprev;
extern cvar_t sxmod_lowpass;
extern cvar_t sxmod_mod;
extern cvar_t sxroom_type;
extern cvar_t sxroomwater_type;
extern float sxroom_typeprev;
extern cvar_t sxroom_off;
extern int sxhires;
extern int sxhiresprev;
#endif
extern char *rgpparseword[32];
extern char voxperiod[8];
extern char voxcomma[7];
extern voxword_t rgrgvoxword[16][32];
extern char szsentences[20];
extern char *rgpszrawsentence[2048];
extern int cszrawsentences;

void S_AmbientOff( void );
void S_AmbientOn( void );
void S_SoundInfo_f( void );
void S_Startup( void );
qboolean S_QuerySoundSetting( const char *pszCvar, qboolean bDefault );
void S_Init( void );
void S_Shutdown( void );
sfx_t *S_FindName( char *name, int *pfInCache );
void S_FlushSoundData( int fDumpLores, int fDumpHires );
void S_TouchSound( char *name );
sfx_t *S_PrecacheSound( char *name );
int SND_FStreamIsPlaying( sfx_t *sfx );
channel_t *SND_PickDynamicChannel( int entnum, int entchannel, sfx_t *sfx );
channel_t *SND_PickStaticChannel( int entnum, int entchannel, sfx_t *sfx );
void SND_Spatialize( channel_t *ch );
int S_AlterChannel( int entnum, int entchannel, sfx_t *sfx, int vol, int pitch, int flags );
void S_StartDynamicSound( int entnum, int entchannel, sfx_t *sfx, vec_t *origin, float fvol, float attenuation, int flags, int pitch );
void S_StartStaticSound( int entnum, int entchannel, sfx_t *sfxin, vec_t *origin, float fvol, float attenuation, int flags, int pitch );
void S_StopSound( int entnum, int entchannel );
void S_StopAllSounds( qboolean clear );
void S_StopAllSoundsC( void );
void S_ClearBuffer( void );
void S_UpdateAmbientSounds( void );
void S_RawSamples( int samples, int rate, int width, int channels, byte *data, float volume );
void S_Update( vec_t *origin, vec_t *forward, vec_t *right, vec_t *up );
void GetSoundtime( void );
void S_PrintStats( void );
void S_ExtraUpdate( void );
void S_Update_( void );
void S_Play( void );
void S_PlayVol( void );
void S_SoundList( void );
void S_LocalSound( char *sound );
unsigned int timeGetTime( void );
void S_Say( void );
void S_Say_Reliable( void );
void S_ClearPrecache( void );
void S_BeginPrecaching( void );
void S_EndPrecaching( void );

void SetCareerAudioState( int paused );
void CareerAudio_Command_f( void );
#ifndef HL_ENGINE_SOUND_NO_MIXER
void Snd_WriteLinearBlastStereo16( void );
void S_TransferStereo16( int end );
void S_TransferPaintBuffer( int endtime );
void S_FreeChannel( channel_t *ch );
qboolean S_CheckWavEnd( channel_t *ch, sfxcache_t **psc, int ltime, int ichan );
void S_MixChannelsToPaintbuffer( int end, int fPaintHiresSounds, int voiceOnly );
void S_PaintChannels( int endtime );
void SND_InitScaletable( void );
void SND_PaintChannelFrom8( channel_t *ch, sfxcache_t *sc, int count );
void SND_PaintChannelFrom8Offs( portable_samplepair_t *paintbuffer, channel_t *ch, sfxcache_t *sc, int count, int offset );
void SND_PaintChannelFrom16Offs( portable_samplepair_t *paintbuffer, channel_t *ch, short *sfx, int count, int offset, int bVoice );
void SX_Init( void );
void SX_Free( void );
qboolean SXDLY_Init( int idelay, float delay );
void SXDLY_Free( int idelay );
void SXDLY_CheckNewStereoDelayVal( void );
void SXDLY_DoStereoDelay( int count );
void SXDLY_CheckNewDelayVal( void );
void SXDLY_DoDelay( int count );
void SXRVB_CheckNewReverbVal( void );
void SXRVB_DoReverb( int count );
void SXRVB_DoAMod( int count );
void SX_ReloadRoomFX( void );
void SX_RoomFX( int count, int fFilter, int fTimefx );
#endif
qboolean Wavstream_Init( void );
void Wavstream_Close( int i );
void Wavstream_GetNextChunk( channel_t *ch, sfx_t *s );
void SND_ForceInitMouth( int entnum );
void SND_ForceCloseMouth( int entnum );
void SND_InitMouth( int entnum, int entchannel );
void SND_CloseMouth( channel_t *ch );
void SND_MoveMouth( channel_t *ch, sfxcache_t *sc, int count );
void SND_MoveMouth16( int entnum, short *pdata, int count );
void VOX_Init( void );
void VOX_ParseString( char *psz );
char *VOX_GetDirectory( char *szpath, char *psz, int nsize );
void VOX_SetChanVol( channel_t *ch );
int VOX_ParseWordParams( char *psz, voxword_t *pvoxword, int fFirst );
int VOX_IFindEmptySentence( void );
void VOX_MakeSingleWordSentence( channel_t *ch, int pitch );
sfxcache_t *VOX_LoadSound( channel_t *pchan, char *pszin );
int VOX_FPaintPitchChannelFrom8Offs( portable_samplepair_t *paintbuffer, channel_t *ch, sfxcache_t *sc, int count, int pitch, int timecompress, int offset );
void VOX_ReadSentenceFile( void );
void VOX_Shutdown( void );
char *VOX_LookupString( char *pszin, int *psentencenum );
void VOX_TrimStartEndTimes( channel_t *ch, sfxcache_t *sc );

void ResampleSfx( sfx_t *sfx, int inrate, int inwidth, byte *data, int datasize );
sfxcache_t *S_LoadSound( sfx_t *s, channel_t *ch );
sfxcache_t *S_LoadStreamSound( sfx_t *s, channel_t *ch );
short GetLittleShort( void );
int GetLittleLong( void );
void FindNextChunk( char *name );
void FindChunk( char *name );
void DumpChunks( void );
qboolean GetWavinfo( char *name, byte *wav, int wavlength, wavinfo_t *info );

void SetMouseEnable( qboolean fEnable );
void S_BlockSound( void );
void S_UnblockSound( void );
void SNDDMA_Shutdown( void );
qboolean SNDDMA_Init( void );
void SNDDMA_Submit( void );
int SNDDMA_GetDMAPos( void );

#ifdef __cplusplus
}
#endif
#endif // HW_ENGINE

#endif // HL_ENGINE_SOUND_H
