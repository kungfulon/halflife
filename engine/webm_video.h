#ifndef WEBM_VIDEO_H
#define WEBM_VIDEO_H

#include <SDL2/SDL_video.h>

#include "mkvparser.hpp"
#include "mkvmuxerutil.hpp"

struct vpx_codec_ctx;
struct VorbisDecoder;

class WebMPlayer
{
public:
	void PlayVideo(const char *, SDL_Window *);
};

class WebMFrame
{
	WebMFrame(const WebMFrame &);
	WebMFrame &operator=(const WebMFrame &);

public:
	WebMFrame( void );
	~WebMFrame( void );
	bool IsValid( void ) const { return m_uBufferSize > 0; }
	long m_uBufferSize;
	long m_uBufferCapacity;
	unsigned char *m_pBuffer;
	double m_flTime;
	bool m_bKey;
};

class WebMDemuxer
{
	WebMDemuxer(const WebMDemuxer &);
	void operator=(const WebMDemuxer &);

public:
	enum VIDEO_CODEC { NO_VIDEO, VIDEO_VP8, VIDEO_VP9 };
	enum AUDIO_CODEC { NO_AUDIO, AUDIO_VORBIS, AUDIO_OPUS };

	WebMDemuxer(mkvparser::IMkvReader *, int, int);
	~WebMDemuxer( void );
	bool IsOpen( void ) const { return m_bIsOpen; }
	bool IsEOS( void ) const { return m_bEOS; }
	double GetLength( void ) const;
	VIDEO_CODEC GetVideoCodec( void ) const;
	int GetWidth( void ) const;
	int GetHeight( void ) const;
	AUDIO_CODEC GetAudioCodec( void ) const;
	const unsigned char *GetAudioExtradata(size_t &) const;
	double GetSampleRate( void ) const;
	int GetChannels( void ) const;
	int GetAudioDepth( void ) const;
	bool ReadFrame(WebMFrame *, WebMFrame *);

private:
	bool IsNotSupportedTrackNumber(long, long) const;
	mkvparser::IMkvReader *m_pReader;
	mkvparser::Segment *m_pSegment;
	const mkvparser::Cluster *m_pCluster;
	const mkvparser::Block *m_pBlock;
	const mkvparser::BlockEntry *m_pBlockEntry;
	int m_nBlockFrameIndex;
	const mkvparser::VideoTrack *m_pVideoTrack;
	VIDEO_CODEC m_eVideoCodec;
	const mkvparser::AudioTrack *m_pAudioTrack;
	AUDIO_CODEC m_eAudioCodec;
	bool m_bIsOpen;
	bool m_bEOS;
};

class AudioVorbisDecoder
{
	AudioVorbisDecoder(const AudioVorbisDecoder &);
	AudioVorbisDecoder &operator=(const AudioVorbisDecoder &);

public:
	AudioVorbisDecoder(const WebMDemuxer &);
	~AudioVorbisDecoder( void );
	bool IsOpen( void ) const;
	int GetBufferSamples( void ) const { return m_nSamples; }
	bool GetPCMS16(WebMFrame &, short *, int &);

private:
	bool OpenVorbis(const WebMDemuxer &);
	void Close( void );
	VorbisDecoder *m_pVorbis;
	int m_nSamples;
	int m_nChannels;
};

class VPXDecoder
{
	VPXDecoder(const VPXDecoder &);
	VPXDecoder &operator=(const VPXDecoder &);

public:
	class Image
	{
	public:
		int GetWidth(int) const;
		int GetHeight(int) const;
		int w;
		int h;
		int cs;
		int chromaShiftW;
		int chromaShiftH;
		unsigned char *planes[3];
		int linesize[3];
	};

	enum IMAGE_ERROR { VPX_UNSUPPORTED_FRAME = -1, VPX_NO_ERROR, VPX_NO_FRAME };

	VPXDecoder(const WebMDemuxer &, unsigned int);
	~VPXDecoder( void );
	bool IsOpen( void ) const { return m_pCtx != NULL; }
	int GetFramesDelay( void ) const { return m_nDelay; }
	bool Decode(const WebMFrame &);
	IMAGE_ERROR GetImage(Image &);

private:
	vpx_codec_ctx *m_pCtx;
	const void *m_pIter;
	int m_nDelay;
	int m_nLastSpace;
};

#endif // WEBM_VIDEO_H
