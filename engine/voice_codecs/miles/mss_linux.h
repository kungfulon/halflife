#ifndef HL_ENGINE_VOICE_CODECS_MILES_MSS_LINUX_H
#define HL_ENGINE_VOICE_CODECS_MILES_MSS_LINUX_H

#include "rrcore.h"

#ifdef __cplusplus
extern "C" {
#endif

// The i386 declarations reflect cd.cpp in hw.so. The driver, stream and
// sample objects remain owned by the installed Miles library.
typedef struct _DIG_DRIVER *HDIGDRIVER;
typedef struct _STREAM *HSTREAM;
typedef struct _SAMPLE *HSAMPLE;

typedef void *MSS_ALLOC_TYPE(UINTa, UINTa, const char *, U32);
typedef void MSS_FREE_TYPE(void *, UINTa, const char *, U32);
typedef UINTa HPROVIDER;
typedef UINTa HPROPERTY;
typedef S32 (*PROVIDER_PROPERTY)(HPROPERTY, void *, const void *, void *);

typedef SINTa HASISTREAM;
typedef S32 ASIRESULT;
typedef S32 (*AILASIFETCHCB)(UINTa, void *, S32, S32);
typedef HASISTREAM (*ASI_STREAM_OPEN)(MSS_ALLOC_TYPE *, MSS_FREE_TYPE *, UINTa, AILASIFETCHCB, U32);
typedef S32 (*ASI_STREAM_PROCESS)(HASISTREAM, void *, S32);
typedef ASIRESULT (*ASI_STREAM_SEEK)(HASISTREAM, S32);
typedef S32 (*ASI_STREAM_PROPERTY)(HASISTREAM, HPROPERTY, void *, const void *, void *);
typedef ASIRESULT (*ASI_STREAM_CLOSE)(HASISTREAM);

typedef void (*MIXER_FLUSH)(S32 *, S32, U32);
typedef void (*MIXER_MERGE)(const void **, U32 *, const void *, S32 **, void *, S32 *, S32 *, S32, S32, S32, U32, U32);
typedef void (*MIXER_COPY)(const void *, S32, void *, U32, U32);

struct _MSS_BB
{
	S32 *buffer;
	S32 bytes;
	S32 chans;
	S32 speaker_offset;
};

typedef _MSS_BB MSS_BB;

struct _ADPCMDATATAG
{
	U32 blocksize;
	U32 extrasamples;
	U32 blockleft;
	U32 step;
	UINTa savesrc;
	U32 sample;
	UINTa destend;
	UINTa srcend;
	U32 samplesL;
	U32 samplesR;
	U16 moresamples[16];
};

typedef _ADPCMDATATAG ADPCMDATA;
typedef void (*MIXER_MC_COPY)(MSS_BB *, S32, void *, S32, S32, S32, S32);
typedef void (*MIXER_ADPCM_DECODE)(void *, const void *, S32, S32, S32, ADPCMDATA *);

struct _FLTPROVIDER;
typedef S32 HTIMER;
typedef void (*AILSAMPLECB)(HSAMPLE);
typedef void (*AILMIXERCB)(HDIGDRIVER);
typedef F32 (*AILFALLOFFCB)(HSAMPLE, F32, F32, F32, F32);
typedef SINTa HSAMPLESTATE;
typedef SINTa HDRIVERSTATE;

typedef enum
{
	SP_ASI_DECODER = 0,
	SP_FILTER = 1,
	SP_FILTER_0 = 1,
	SP_FILTER_1 = 2,
	SP_FILTER_2 = 3,
	SP_FILTER_3 = 4,
	SP_FILTER_4 = 5,
	SP_FILTER_5 = 6,
	SP_FILTER_6 = 7,
	SP_FILTER_7 = 8,
	SP_MERGE = 9,
	N_SAMPLE_STAGES = 10,
	SP_OUTPUT = 10,
	SAMPLE_ALL_STAGES = 11,
} SAMPLESTAGE;

typedef enum
{
	DP_FLUSH = 0,
	DP_DEFAULT_FILTER = 1,
	DP_DEFAULT_MERGE = 2,
	DP_COPY = 3,
	DP_MC_COPY = 4,
	DP_ADPCM_DECODE = 5,
	N_DIGDRV_STAGES = 6,
	DIGDRV_ALL_STAGES = 7,
} DIGDRVSTAGE;

typedef struct
{
	ASI_STREAM_OPEN ASI_stream_open;
	ASI_STREAM_PROCESS ASI_stream_process;
	ASI_STREAM_SEEK ASI_stream_seek;
	ASI_STREAM_CLOSE ASI_stream_close;
	ASI_STREAM_PROPERTY ASI_stream_property;
	HPROPERTY INPUT_BIT_RATE;
	HPROPERTY INPUT_SAMPLE_RATE;
	HPROPERTY INPUT_BITS;
	HPROPERTY INPUT_CHANNELS;
	HPROPERTY OUTPUT_BIT_RATE;
	HPROPERTY OUTPUT_SAMPLE_RATE;
	HPROPERTY OUTPUT_BITS;
	HPROPERTY OUTPUT_CHANNELS;
	HPROPERTY OUTPUT_CHANNEL_MASK;
	HPROPERTY OUTPUT_RESERVOIR;
	HPROPERTY POSITION;
	HPROPERTY PERCENT_DONE;
	HPROPERTY MIN_INPUT_BLOCK_SIZE;
	HPROPERTY RAW_RATE;
	HPROPERTY RAW_BITS;
	HPROPERTY RAW_CHANNELS;
	HPROPERTY REQUESTED_RATE;
	HPROPERTY REQUESTED_BITS;
	HPROPERTY REQUESTED_CHANS;
	HPROPERTY STREAM_SEEK_POS;
	HPROPERTY DATA_START_OFFSET;
	HPROPERTY DATA_LEN;
	HPROPERTY EXACT_SEEK;
	HPROPERTY EXACT_GETPOS;
	HPROPERTY SEEK_LOOKUP;
	HPROPERTY SET_LOOPING_SAMPLES;
	HPROPERTY CLEAR_LOOP_META;
	HASISTREAM stream;
} ASISTAGE;

typedef struct
{
	_FLTPROVIDER *provider;
	HSAMPLESTATE sample_state[6];
} FLTSTAGE;

typedef struct
{
	S32 active;
	HPROVIDER provider;
	union
	{
		ASISTAGE ASI;
		MIXER_MERGE MSS_mixer_merge;
		FLTSTAGE FLT;
	} TYPE;
} SPINFO;

typedef struct
{
	S32 active;
	HPROVIDER provider;
	union
	{
		MIXER_FLUSH MSS_mixer_flush;
		MIXER_COPY MSS_mixer_copy;
		MIXER_MC_COPY MSS_mixer_mc_copy;
		MIXER_ADPCM_DECODE MSS_mixer_adpcm_decode;
	} TYPE;
} DPINFO;

typedef struct LOWPASS_INFO
{
	S32 X0;
	S32 X1;
	S32 Y0;
	S32 Y1;
	S32 A;
	S32 B0;
	S32 B1;
	S32 flags;
	S32 queuedA;
	S32 queuedB;
	F32 calculated_cut;
	F32 cutoff;
} LOWPASS_INFO;

struct _MSSVECTOR3D
{
	F32 x;
	F32 y;
	F32 z;
};

typedef _MSSVECTOR3D MSSVECTOR3D;

struct _MSSGRAPHPOINT
{
	F32 X;
	F32 Y;
	F32 ITX;
	F32 ITY;
	F32 OTX;
	F32 OTY;
	S32 IType;
	S32 OType;
};

typedef _MSSGRAPHPOINT MSSGRAPHPOINT;

struct _S3DSTATE
{
	MSSVECTOR3D position;
	MSSVECTOR3D face;
	MSSVECTOR3D up;
	MSSVECTOR3D velocity;
	S32 doppler_valid;
	F32 doppler_shift;
	F32 inner_angle;
	F32 outer_angle;
	F32 outer_volume;
	S32 cone_enabled;
	F32 max_dist;
	F32 min_dist;
	S32 dist_changed;
	S32 auto_3D_atten;
	F32 atten_3D;
	F32 rolloff;
	F32 exclusion_3D;
	F32 lowpass_3D;
	F32 spread;
	HSAMPLE owner;
	AILFALLOFFCB falloff_function;
	MSSVECTOR3D position_graph[10];
	S32 position_graph_count;
	MSSGRAPHPOINT volgraph[5];
	MSSGRAPHPOINT excgraph[5];
	MSSGRAPHPOINT lpgraph[5];
	MSSGRAPHPOINT spreadgraph[5];
	U8 volgraphcnt;
	U8 excgraphcnt;
	U8 lpgraphcnt;
	U8 spreadgraphcnt;
};

typedef _S3DSTATE S3DSTATE;

struct _SMPBUF
{
	const void *start;
	U32 len;
	U32 pos;
	U32 done;
	S32 reset_ASI;
	S32 reset_seek_pos;
};

typedef _SMPBUF SMPBUF;

struct _SAMPLE
{
	char tag[4];
	HDIGDRIVER driver;
	S32 index;
	SMPBUF buf[8];
	U32 src_fract;
	U32 mix_delay;
	F32 max_output_mix_volume;
	U64 mix_bytes;
	S32 group_id;
	U32 chan_buf_alloced;
	U32 chan_buf_used;
	U8 *chan_buf_ptr;
	S32 *left_val;
	S32 *right_val;
	S32 *last_decomp;
	LOWPASS_INFO *lp;
	F32 **user_channel_levels;
	S32 **cur_scale;
	S32 **prev_scale;
	S32 **ramps_left;
	F32 *auto_3D_channel_levels;
	F32 *speaker_levels;
	S8 speaker_enum_to_source_chan[20];
	S32 lp_any_on;
	S32 user_channels_need_deinterlace;
	S32 n_buffers;
	S32 head;
	S32 tail;
	S32 starved;
	S32 exhaust_ASI;
	S32 loop_count;
	S32 loop_start;
	S32 loop_end;
	S32 orig_loop_count;
	S32 orig_loop_start;
	S32 orig_loop_end;
	S32 format;
	S32 n_channels;
	U32 channel_mask;
	S32 original_playback_rate;
	F32 playback_rate_factor;
	F32 save_volume;
	F32 save_pan;
	F32 left_volume;
	F32 right_volume;
	F32 wet_level;
	F32 dry_level;
	F32 sys_level;
	F32 extra_volume;
	F32 extra_wet;
	F32 extra_lp;
	F32 extra_rate;
	F32 low_pass_cutoff[6];
	U32 low_pass_changed;
	S32 bus;
	S32 bus_comp_sends;
	S32 bus_comp_installed;
	U32 bus_comp_input;
	S32 bus_override_wet;
	U32 bus_signal_strength;
	S32 bus_enable_limiter;
	S32 bus_limiter_atten;
	S32 fade_to_stop;
	U64 mix_start_time;
	S16 pop_fade_total;
	S16 pop_fade_time;
	U8 pop_fade_stop;
	U8 state_level;
	F32 obstruction;
	F32 occlusion;
	F32 exclusion;
	S32 service_type;
	AILSAMPLECB SOB;
	AILSAMPLECB EOB;
	AILSAMPLECB EOS;
	SINTa user_data[8];
	SINTa system_data[8];
	SINTa hl_marker_list;
	ADPCMDATA adpcm;
	S32 doeob;
	S32 dosob;
	S32 doeos;
	S32 vol_ramps;
	S32 resamp_tolerance;
	S32 enable_resamp_filter;
	SPINFO pipeline[N_SAMPLE_STAGES];
	S32 n_active_filters;
	S32 is_3D;
	S3DSTATE S3D;
	F32 leftb_volume;
	F32 rightb_volume;
	F32 center_volume;
	F32 low_volume;
	F32 save_fb_pan;
	F32 save_center;
	F32 save_low;
};

typedef struct REVERB_CONSTANT_INFO
{
	F32 *start0;
	F32 *start1;
	F32 *start2;
	F32 *start3;
	F32 *start4;
	F32 *start5;
	F32 *end0;
	F32 *end1;
	F32 *end2;
	F32 *end3;
	F32 *end4;
	F32 *end5;
	F32 C0;
	F32 C1;
	F32 C2;
	F32 C3;
	F32 C4;
	F32 C5;
	F32 A;
	F32 B0;
	F32 B1;
} REVERB_CONSTANT_INFO;

typedef struct REVERB_UPDATED_INFO
{
	F32 *address0;
	F32 *address1;
	F32 *address2;
	F32 *address3;
	F32 *address4;
	F32 *address5;
	F32 X0;
	F32 X1;
	F32 Y0;
	F32 Y1;
} REVERB_UPDATED_INFO;

typedef struct REVERB_INFO
{
	REVERB_UPDATED_INFO u;
	REVERB_CONSTANT_INFO c;
} REVERB_INFO;

typedef struct REVERB_SETTINGS
{
	S32 room_type;
	F32 master_wet;
	F32 master_dry;
	REVERB_INFO ri;
	S32 *reverb_build_buffer;
	S32 reverb_total_size;
	S32 reverb_fragment_size;
	S32 reverb_buffer_size;
	S32 reverb_on;
	U32 reverb_off_time_ms;
	U32 reverb_duration_ms;
	F32 reverb_decay_time_s;
	F32 reverb_predelay_s;
	F32 reverb_damping;
	S32 reverb_head;
	S32 reverb_tail;
} REVERB_SETTINGS;

struct _MSS_RECEIVER_LIST
{
	MSSVECTOR3D direction;
	S32 speaker_index[6];
	F32 speaker_level[6];
	S32 n_speakers_affected;
};

typedef _MSS_RECEIVER_LIST MSS_RECEIVER_LIST;

struct _D3DSTATE
{
	S32 mute_at_max;
	MSSVECTOR3D listen_position;
	MSSVECTOR3D listen_face;
	MSSVECTOR3D listen_up;
	MSSVECTOR3D listen_cross;
	MSSVECTOR3D listen_velocity;
	F32 rolloff_factor;
	F32 doppler_factor;
	F32 distance_factor;
	F32 falloff_power;
	S32 ambient_channels[6];
	S32 n_ambient_channels;
	S32 directional_channels[7];
	MSSVECTOR3D listener_to_speaker[7];
	S32 n_directional_channels;
	MSS_RECEIVER_LIST receiver_specifications[32];
	S32 n_receiver_specs;
	MSSVECTOR3D speaker_positions[6];
	F32 speaker_wet_reverb_response[6];
	F32 speaker_dry_reverb_response[6];
};

typedef _D3DSTATE D3DSTATE;

typedef enum
{
	MSS_MC_INVALID = 0,
	MSS_MC_MONO = 1,
	MSS_MC_STEREO = 2,
	MSS_MC_USE_SYSTEM_CONFIG = 16,
	MSS_MC_HEADPHONES = 32,
	MSS_MC_DOLBY_SURROUND = 48,
	MSS_MC_SRS_CIRCLE_SURROUND = 64,
	MSS_MC_40_DTS = 72,
	MSS_MC_40_DISCRETE = 80,
	MSS_MC_51_DTS = 88,
	MSS_MC_51_DISCRETE = 96,
	MSS_MC_61_DISCRETE = 112,
	MSS_MC_71_DISCRETE = 128,
	MSS_MC_81_DISCRETE = 144,
	MSS_MC_DIRECTSOUND3D = 160,
	MSS_MC_EAX2 = 192,
	MSS_MC_EAX3 = 208,
	MSS_MC_EAX4 = 224,
	MSS_MC_FORCE_32 = 2147483647,
} MSS_MC_SPEC;

struct _DIG_DRIVER
{
	char tag[4];
	HTIMER backgroundtimer;
	U32 num_mixes;
	S32 mix_ms;
	F32 master_volume;
	S32 DMA_rate;
	S32 hw_format;
	S32 n_active_samples;
	MSS_MC_SPEC channel_spec;
	D3DSTATE D3D;
	void *dig_ss;
	void *dig_heap;
	S32 quiet;
	S32 playing;
	S32 bytes_per_channel;
	S32 samples_per_buffer;
	S32 physical_channels_per_sample;
	S32 logical_channels_per_sample;
	S32 released;
	HSAMPLE samples;
	U32 *sample_status;
	S32 n_samples;
	SINTa system_data[8];
	HSAMPLE bus_samples[4];
	S32 bus_active_count[4];
	void *bus_ptrs[4];
	void *pushed_states[4];
	U8 state_index;
	MSS_BB build[7];
	S32 n_build_buffers;
	S32 hardware_buffer_size;
	S32 enable_limiter;
	S32 limiter_atten;
	S32 scheduled_sample_count;
	AILMIXERCB mixcb;
	S32 use_MMX;
	U64 mix_total;
	U64 last_polled;
	U32 last_percent;
	void *MC_buffer;
	DPINFO pipeline[N_DIGDRV_STAGES];
	_FLTPROVIDER *matrix_filter;
	REVERB_SETTINGS reverb[4];
	HDIGDRIVER next;
	U64 adpcm_time;
	U64 deinterlace_time;
	U64 mix_time;
	U64 rev_time;
	U64 reformat_time;
	U64 lowpass_time;
	U64 filter_time;
	U64 copy_time;
	U64 sob_time;
	U64 eob_time;
	U64 eos_time;
	U64 spu_wait_time;
	U64 asi_times[4];
	HSAMPLE adpcm_sam;
	HSAMPLE deinterlace_sam;
	HSAMPLE mix_sam;
	HSAMPLE rev_sam;
	HSAMPLE reformat_sam;
	HSAMPLE lowpass_sam;
	HSAMPLE filter_sam;
	HSAMPLE asi_sams[4];
	U32 adpcm_num;
	U32 deinterlace_num;
	U32 mix_num;
	U32 rev_num;
	U32 reformat_num;
	U32 lowpass_num;
	U32 filter_num;
	U32 asi_nums[4];
};

typedef F32 (*MilesAsyncStreamCallback)(void *);

struct MilesAsyncRead
{
	char FileName[256];
	U64 Offset;
	S64 Count;
	void *Buffer;
	void *StreamUserData;
	MilesAsyncStreamCallback StreamCB;
	const char *caller;
	U32 caller_line;
	UINTa FileHandle;
	S32 Flags;
	S32 ReadAmt;
	S32 AdditionalBuffer;
	volatile S32 Status_;
	char Internal[176];
};

typedef void (*AILSTREAMCB)(HSTREAM);

struct _STREAM
{
	S32 block_oriented;
	S32 using_ASI;
	ASISTAGE *ASI;
	HSAMPLE samp;
	UINTa fileh;
	U8 *bufs[8];
	S32 reset_ASI[8];
	S32 reset_seek_pos[8];
	S32 bufstart[8];
	S32 loadedsizes[8];
	MilesAsyncRead asyncs[8];
	S32 asyncs_loaded[8];
	S32 next_read_offset;
	S32 into_Miles_index;
	S32 read_IO_index;
	S32 bufsize;
	U32 datarate;
	S32 filerate;
	S32 filetype;
	U32 filemask;
	S32 totallen;
	S32 substart;
	S32 sublen;
	U32 blocksize;
	S32 loadedsome;
	U32 startpos;
	U32 async_pos;
	U32 loopsleft;
	U32 error;
	S32 preload;
	U32 preloadpos;
	U32 noback;
	S32 alldone;
	S32 primeamount;
	S32 primeleft;
	S32 playcontrol;
	AILSTREAMCB callback;
	SINTa user_data[8];
	void *next;
	S32 autostreaming;
	F32 level;
	F32 last_level;
	F32 percent_mult;
	S32 stream_count;
	S32 docallback;
	S32 was_popped;
};

typedef SINTa FLTRESULT;
typedef FLTRESULT (*FLT_STARTUP)( void );
typedef FLTRESULT (*FLT_SHUTDOWN)( void );
typedef char *(*FLT_ERROR)( void );
typedef HDRIVERSTATE (*FLT_OPEN_DRIVER)(MSS_ALLOC_TYPE *, MSS_FREE_TYPE *, UINTa, HDIGDRIVER, void *);
typedef FLTRESULT (*FLT_CLOSE_DRIVER)(HDRIVERSTATE);
typedef void (*FLT_PREMIX_PROCESS)(HDRIVERSTATE);
typedef S32 (*FLT_POSTMIX_PROCESS)(HDRIVERSTATE, void *);
typedef HSAMPLESTATE (*FLTSMP_OPEN_SAMPLE)(HDRIVERSTATE, HSAMPLE, void *);
typedef FLTRESULT (*FLTSMP_CLOSE_SAMPLE)(HSAMPLESTATE);
typedef void (*FLTSMP_SAMPLE_PROCESS)(HSAMPLESTATE, void *, void *, S32, S32);
typedef S32 (*FLTSMP_SAMPLE_PROPERTY)(HSAMPLESTATE, HPROPERTY, void *, const void *, void *);
typedef S32 (*VFLT_ASSIGN_SAMPLE_VOICE)(HDRIVERSTATE, HSAMPLE);
typedef void (*VFLT_RELEASE_SAMPLE_VOICE)(HDRIVERSTATE, HSAMPLE);
typedef S32 (*VFLT_START_SAMPLE_VOICE)(HDRIVERSTATE, HSAMPLE);
typedef S32 (*VDRV_DRIVER_PROPERTY)(HDRIVERSTATE, HPROPERTY, void *, const void *, void *);
typedef S32 (*VDRV_FORCE_UPDATE)(HDRIVERSTATE);
typedef S32 (*VSMP_SAMPLE_PROPERTY)(HSAMPLE, HPROPERTY, void *, const void *, void *);

struct _FLTPROVIDER
{
	S32 provider_flags;
	S32 driver_size;
	S32 sample_size;
	PROVIDER_PROPERTY PROVIDER_property;
	FLT_STARTUP startup;
	FLT_ERROR error;
	FLT_SHUTDOWN shutdown;
	FLT_OPEN_DRIVER open_driver;
	FLT_CLOSE_DRIVER close_driver;
	FLT_PREMIX_PROCESS premix_process;
	FLT_POSTMIX_PROCESS postmix_process;
	FLTSMP_OPEN_SAMPLE open_sample;
	FLTSMP_CLOSE_SAMPLE close_sample;
	FLTSMP_SAMPLE_PROCESS sample_process;
	FLTSMP_SAMPLE_PROPERTY sample_property;
	VFLT_ASSIGN_SAMPLE_VOICE assign_sample_voice;
	VFLT_RELEASE_SAMPLE_VOICE release_sample_voice;
	VFLT_START_SAMPLE_VOICE start_sample_voice;
	VDRV_DRIVER_PROPERTY driver_property;
	VDRV_FORCE_UPDATE force_update;
	VSMP_SAMPLE_PROPERTY output_sample_property;
	HDIGDRIVER dig;
	HPROVIDER provider;
	HDRIVERSTATE driver_state;
	_FLTPROVIDER *next;
};

enum { SMP_PLAYING = 4 };
void AIL_set_redist_directory( const char *path );
S32 AIL_startup( void );
void AIL_shutdown( void );
S32 AIL_set_preference( U32 preference, S32 value );
void *RADSS_OalInstallDriver( U32, U32 );
HDIGDRIVER AIL_open_generic_digital_driver( U32 rate, S32 bits, S32 channels, U32 flags, void *driver );
void AIL_close_digital_driver( HDIGDRIVER driver );
HSTREAM AIL_open_stream( HDIGDRIVER driver, const char *filename, S32 stream_mem );
void AIL_close_stream( HSTREAM stream );
void AIL_start_stream( HSTREAM stream );
void AIL_pause_stream( HSTREAM stream, S32 onoff );
void AIL_set_stream_loop_count( HSTREAM stream, S32 count );
void AIL_set_stream_user_data( HSTREAM stream, U32 index, S32 value );
S32 AIL_stream_status( HSTREAM stream );
HSAMPLE AIL_stream_sample_handle( HSTREAM stream );
S32 AIL_sample_playback_rate( HSAMPLE sample );
void AIL_set_sample_volume_pan( HSAMPLE sample, float volume, float pan );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VOICE_CODECS_MILES_MSS_LINUX_H
