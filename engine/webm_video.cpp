#include <SDL2/SDL.h>
#include "../common/compiler.h"
#include <GL/gl.h>
#include <vorbis/codec.h>
#include "external/ffmpeg/dev/build_ubuntu12_32/include/vpx/vp8dx.h"
#include "external/ffmpeg/dev/build_ubuntu12_32/include/vpx/vpx_encoder.h"
#include "mkvreader.hpp"
#include "webm_video.h"
#include "yuv2rgb.h"
#include "quakedef.h"
#include "sound.h"

using namespace mkvparser;

extern "C"
{
void Sys_Sleep( int msec );
extern vec3_t vec3_origin;
}

static_assert( sizeof( vpx_codec_enc_cfg ) == 484, "i386 VPX encoder config layout" );
static_assert( sizeof( vpx_codec_ctx_t ) == 28 && sizeof( vpx_image_t ) == 104, "i386 VPX layout" );

void WebMPlayer::PlayVideo( const char *szPath, SDL_Window *pSDLWindow )
{
	Con_Printf( "WebMPlayer::PlayVideo %s\n", szPath );

	MkvReader reader;
	if ( reader.Open( szPath ) )
	{
		Con_Printf( "failed to find video file %s\n", szPath );
		return;
	}

	WebMDemuxer demuxer( &reader, 0, 0 );
	if ( demuxer.IsOpen() && demuxer.GetWidth() > 0 && demuxer.GetHeight() > 0 )
	{
		char *pszSound = "UI/valve_sound.wav";
		float flVolume = 1.0f;
		sfx_t *sfx = S_PrecacheSound( pszSound );
		if ( sfx )
		{
			vec3_t soundOrigin = { 0, 0, 0 };
			S_StartDynamicSound( 0, 3, sfx, soundOrigin, flVolume, 1, 0, 100 );
		}
		else
		{
			Con_DPrintf( "invalid sound %s\n", pszSound );
		}

		int nWindowW, nWindowH;
		SDL_GetWindowSize( pSDLWindow, &nWindowW, &nWindowH );
		SDL_Rect dstRect;
#ifdef SW_ENGINE
		bool bCreatedRenderer = false;
		SDL_Renderer *pRenderer = SDL_GetRenderer( pSDLWindow );
		if ( !pRenderer )
		{
			pRenderer = SDL_CreateRenderer( pSDLWindow, -1, 0 );
			bCreatedRenderer = true;
		}

		const char *pszPrevScale = SDL_GetHint( SDL_HINT_RENDER_SCALE_QUALITY );
		SDL_SetHint( SDL_HINT_RENDER_SCALE_QUALITY, "2" );

		SDL_Texture *pTexture = SDL_CreateTexture( pRenderer, SDL_PIXELFORMAT_BGR888, SDL_TEXTUREACCESS_TARGET,
			demuxer.GetWidth(), demuxer.GetHeight() );
#else
		GLuint texture;

		glGenTextures( 1, &texture );
		glEnable( GL_TEXTURE_RECTANGLE_ARB );
		glBindTexture( GL_TEXTURE_RECTANGLE_ARB, texture );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 1 );

		glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		glTexParameteri( GL_TEXTURE_RECTANGLE_ARB, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );

		glDisable( GL_BLEND );
		glDisable( GL_LIGHTING );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_ALPHA_TEST );
		glDisable( GL_CULL_FACE );

		glMatrixMode( GL_PROJECTION );
		glLoadIdentity();
		glOrtho( 0, nWindowW, nWindowH, 0, -1, 1 );
		glMatrixMode( GL_MODELVIEW );
		glPushMatrix();
		glLoadIdentity();
		glViewport( 0, 0, nWindowW, nWindowH );
		glClearColor( 0, 0, 0, 0 );

		bool bFirstFrame = true;
#endif

		int nSrcVideoW = demuxer.GetWidth();
		int nSrcVideoH = demuxer.GetHeight();
		float flSrcAspectRatio = (float)nSrcVideoW / nSrcVideoH;
		int nVideoW = nSrcVideoW;
		int nVideoH = nSrcVideoH;
		bool bScaledDown = false;

#ifdef SW_ENGINE
		// Inferred layout for Scout. Both width paths take the same height
		// limit. The repeated test folds to one comparison on each path.
		int nMaxHeight;
		if ( nVideoW > nWindowW )
		{
			nMaxHeight = nWindowH;
			bScaledDown = true;
			nVideoW = nWindowW;
			nVideoH = nVideoW / flSrcAspectRatio;
		}
		else
		{
			nMaxHeight = nWindowH;
		}

		if ( nVideoH > nMaxHeight || HLSDK_UNLIKELY( nVideoH > nMaxHeight ) )
#else
		if ( nVideoW > nWindowW )
		{
			bScaledDown = true;
			nVideoW = nWindowW;
			nVideoH = nVideoW / flSrcAspectRatio;
		}
		if ( nWindowH < ( bScaledDown ? nVideoH : nSrcVideoH ) )
#endif
		{
			bScaledDown = true;
			nVideoH = nWindowH;
			nVideoW = nVideoH * flSrcAspectRatio;
		}
		if ( !bScaledDown )
		{
			if ( nWindowW > nVideoW )
			{
				nVideoH = nWindowH;
				nVideoW = nVideoH * flSrcAspectRatio;
			}
			else if ( nWindowH > nVideoH )
			{
				nVideoW = nWindowW;
				nVideoH = nVideoW / flSrcAspectRatio;
			}
		}

		dstRect.x = nWindowW / 2 - nVideoW / 2;
		dstRect.y = nWindowH / 2 - nVideoH / 2;
		dstRect.w = nVideoW;
		dstRect.h = nVideoH;

#ifdef SW_ENGINE
		SDL_SetRenderDrawColor( pRenderer, 0, 0, 0, 0 );
		SDL_RenderClear( pRenderer );
		SDL_RenderPresent( pRenderer );
#endif

		VPXDecoder videoDec( demuxer, 8 );
		AudioVorbisDecoder audioDec( demuxer );
		WebMFrame videoFrame;
		WebMFrame audioFrame;
		VPXDecoder::Image image;
		short *pcm = audioDec.IsOpen() ? new short[audioDec.GetBufferSamples() * demuxer.GetChannels()] : NULL;
		uint8_t *pOutFrame = new uint8_t[demuxer.GetWidth() * demuxer.GetHeight() * 4];

		Con_Printf( "Length: %f\n", demuxer.GetLength() );

		double flStartTime = Sys_FloatTime();
		double flVideoPos = 0;
		double flVideoFrameDelay = 0;
		double flElapsed = 0;
		bool bDrawFrameNow = true;
		int nFrame = 0;
		bool bDone = false;

		bDone = !demuxer.ReadFrame( &videoFrame, &audioFrame );

		while ( !bDone )
		{
			bDrawFrameNow = flElapsed + flVideoFrameDelay >= videoFrame.m_flTime;
			if ( bDrawFrameNow )
			{
				if ( videoDec.IsOpen() && videoFrame.IsValid() )
				{
					if ( !videoDec.Decode( videoFrame ) )
					{
						Con_Printf( "Video decode error\n" );
						break;
					}
					while ( videoDec.GetImage( image ) == VPXDecoder::VPX_NO_ERROR )
					{
						bool bConverted = true;
						if ( image.chromaShiftW == 1 && image.chromaShiftH == 1 )
						{
							yuv420_2_rgb8888( pOutFrame, image.planes[0], image.planes[2], image.planes[1],
								image.w, image.h, image.linesize[0], image.linesize[1], 4 * image.w, yuv2rgb565_table, 0 );
						}
						else if ( image.chromaShiftW == 1 && image.chromaShiftH == 0 )
						{
							yuv422_2_rgb8888( pOutFrame, image.planes[0], image.planes[2], image.planes[1],
								image.w, image.h, image.linesize[0], image.linesize[1], 4 * image.w, yuv2rgb565_table, 0 );
						}
						else if ( image.chromaShiftW == 0 && image.chromaShiftH == 0 )
						{
							yuv444_2_rgb8888( pOutFrame, image.planes[0], image.planes[2], image.planes[1],
								image.w, image.h, image.linesize[0], image.linesize[1], 4 * image.w, yuv2rgb565_table, 0 );
						}
						else
							bConverted = false;

						if ( !bConverted )
							continue;

#ifdef SW_ENGINE
						SDL_UpdateTexture( pTexture, NULL, pOutFrame, image.w * 4u );
						SDL_RenderClear( pRenderer );
						SDL_RenderCopy( pRenderer, pTexture, NULL, &dstRect );
						SDL_RenderPresent( pRenderer );
#else
						if ( bFirstFrame )
							glTexImage2D( GL_TEXTURE_RECTANGLE_ARB, 0, GL_RGBA, image.w, image.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pOutFrame );
						else
							glTexSubImage2D( GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, image.w, image.h, GL_RGBA, GL_UNSIGNED_BYTE, pOutFrame );

						glClear( GL_COLOR_BUFFER_BIT );
						glBegin( GL_QUADS );
						glTexCoord2i( 0, 0 );
						glVertex3f( dstRect.x, dstRect.y, 0 );
						glTexCoord2i( image.w, 0 );
						glVertex3f( dstRect.x + dstRect.w, dstRect.y, 0 );
						glTexCoord2i( image.w, image.h );
						glVertex3f( dstRect.x + dstRect.w, dstRect.y + dstRect.h, 0 );
						glTexCoord2i( 0, image.h );
						glVertex3f( dstRect.x, dstRect.y + dstRect.h, 0 );
						glEnd();
						bFirstFrame = false;
						SDL_GL_SwapWindow( pSDLWindow );
#endif

						++nFrame;
					}
				}

				if ( audioDec.IsOpen() && audioFrame.IsValid() )
				{
					int nOutSamples;
					if ( !audioDec.GetPCMS16( audioFrame, pcm, nOutSamples ) )
					{
						Con_Printf( "Audio decode error\n" );
						break;
					}
				}

				flVideoFrameDelay = videoFrame.m_flTime - flVideoPos;
				flVideoPos = videoFrame.m_flTime;

				if ( !demuxer.ReadFrame( &videoFrame, &audioFrame ) || videoFrame.m_flTime >= demuxer.GetLength() )
				{
					bDone = true;
					continue;
				}
			}

			S_Update( vec3_origin, vec3_origin, vec3_origin, vec3_origin );
			bool bSkip = false;
			SDL_Event event;
			while ( SDL_PollEvent( &event ) )
			{
				if ( event.type == SDL_QUIT )
					bSkip = true;
				if ( event.type == SDL_KEYDOWN )
				{
					switch ( event.key.keysym.sym )
					{
					case SDLK_ESCAPE:
					case SDLK_RETURN:
					case SDLK_SPACE:
						bSkip = true;
						break;
					}
				}
			}
			SDL_PumpEvents();
			Sys_Sleep( 1 );

			if ( bSkip )
			{
				Con_Printf( "VIDEO PLAYBACK: user skipped playback.\n" );
				sfx = S_PrecacheSound( "common/null.wav" );
				if ( sfx )
				{
					vec3_t soundOrigin = { 0, 0, 0 };
					S_StartDynamicSound( 0, 3, sfx, soundOrigin, flVolume, 1, 0, 100 );
				}
				bDone = true;
			}
			double flCurTime = Sys_FloatTime();
			flElapsed = flCurTime - flStartTime;
		}

#ifdef SW_ENGINE
		SDL_SetHint( SDL_HINT_RENDER_SCALE_QUALITY, pszPrevScale );
		SDL_DestroyTexture( pTexture );
		if ( bCreatedRenderer )
			SDL_DestroyRenderer( pRenderer );
#else
		glBindTexture( GL_TEXTURE_RECTANGLE_ARB, 0 );
		glDisable( GL_TEXTURE_RECTANGLE_ARB );
		glDeleteTextures( 1, &texture );
#endif

		delete[] pOutFrame;
		delete[] pcm;
	}
}

WebMFrame::WebMFrame( void )
{
	m_uBufferSize = 0;
	m_uBufferCapacity = 0;
	m_pBuffer = NULL;
	m_flTime = 0;
	m_bKey = false;
}

WebMFrame::~WebMFrame( void )
{
	free( m_pBuffer );
}

WebMFrame &WebMFrame::operator=( const WebMFrame &other )
{
	m_uBufferSize = other.m_uBufferSize;
	m_uBufferCapacity = other.m_uBufferCapacity;

	unsigned char *newBuff = (unsigned char *)malloc( m_uBufferCapacity );
	memcpy( newBuff, other.m_pBuffer, m_uBufferCapacity );
	m_pBuffer = newBuff;

	m_flTime = other.m_flTime;
	m_bKey = other.m_bKey;

	return *this;
}

WebMDemuxer::WebMDemuxer( mkvparser::IMkvReader *reader, int videoTrack, int audioTrack )
{
	m_pReader = reader;
	m_pSegment = NULL;
	m_pCluster = NULL;
	m_pBlock = NULL;
	m_pBlockEntry = NULL;
	m_nBlockFrameIndex = 0;
	m_pVideoTrack = NULL;
	m_eVideoCodec = NO_VIDEO;
	m_pAudioTrack = NULL;
	m_eAudioCodec = NO_AUDIO;
	m_bIsOpen = false;
	m_bEOS = false;

	long long pos = 0;
	if ( EBMLHeader().Parse( reader, pos ) != 0 )
		return;
	if ( Segment::CreateInstance( m_pReader, pos, m_pSegment ) != 0 )
		return;
	if ( m_pSegment->Load() < 0 )
		return;

	const Tracks *tracks = m_pSegment->GetTracks();
	const unsigned long tracksCount = tracks->GetTracksCount();
	int currVideoTrack = -1, currAudioTrack = -1;

	for ( unsigned long i = 0; i < tracksCount; ++i )
	{
		const Track *track = tracks->GetTrackByIndex( i );
		if ( const char *codecId = track->GetCodecId() )
		{
			if ( (!m_pVideoTrack || currVideoTrack != videoTrack) && track->GetType() == Track::kVideo )
			{
				if ( !strcmp( codecId, "V_VP8" ) )
					m_eVideoCodec = VIDEO_VP8;
				else if ( !strcmp( codecId, "V_VP9" ) )
					m_eVideoCodec = VIDEO_VP9;
				if ( m_eVideoCodec != NO_VIDEO )
					m_pVideoTrack = static_cast<const VideoTrack *>( track );
				++currVideoTrack;
			}
			if ( (!m_pAudioTrack || currAudioTrack != audioTrack) && track->GetType() == Track::kAudio )
			{
				if ( !strcmp( codecId, "A_VORBIS" ) )
					m_eAudioCodec = AUDIO_VORBIS;
				else if ( !strcmp( codecId, "A_OPUS" ) )
					m_eAudioCodec = AUDIO_OPUS;
				if ( m_eAudioCodec != NO_AUDIO )
					m_pAudioTrack = static_cast<const AudioTrack *>( track );
				++currAudioTrack;
			}
		}
	}
	if ( !m_pVideoTrack && !m_pAudioTrack )
		return;
	m_bIsOpen = true;
}

WebMDemuxer::~WebMDemuxer( void )
{
	if ( m_pSegment )
		delete m_pSegment;
}

double WebMDemuxer::GetLength( void ) const
{
	return m_pSegment->GetDuration() / 1000000000.0;
}

WebMDemuxer::VIDEO_CODEC WebMDemuxer::GetVideoCodec( void ) const
{
	return m_eVideoCodec;
}

int WebMDemuxer::GetWidth( void ) const
{
	return m_pVideoTrack->GetWidth();
}

int WebMDemuxer::GetHeight( void ) const
{
	return m_pVideoTrack->GetHeight();
}

WebMDemuxer::AUDIO_CODEC WebMDemuxer::GetAudioCodec( void ) const
{
	return m_eAudioCodec;
}

const unsigned char *WebMDemuxer::GetAudioExtradata( size_t &size ) const
{
	return m_pAudioTrack->GetCodecPrivate( size );
}

double WebMDemuxer::GetSampleRate( void ) const
{
	return m_pAudioTrack->GetSamplingRate();
}

int WebMDemuxer::GetChannels( void ) const
{
	return m_pAudioTrack->GetChannels();
}

int WebMDemuxer::GetAudioDepth() const
{
	return m_pAudioTrack->GetBitDepth();
}

bool WebMDemuxer::ReadFrame( WebMFrame *videoFrame, WebMFrame *audioFrame )
{
	const long nVideoTrackNumber = videoFrame && m_pVideoTrack ? m_pVideoTrack->GetNumber() : 0;
	const long nAudioTrackNumber = audioFrame && m_pAudioTrack ? m_pAudioTrack->GetNumber() : 0;

	if ( videoFrame )
		videoFrame->m_uBufferSize = 0;
	if ( audioFrame )
		audioFrame->m_uBufferSize = 0;

	if ( !nVideoTrackNumber && !nAudioTrackNumber )
		return false;
	if ( m_bEOS )
		return false;
	if ( !m_pCluster )
		m_pCluster = m_pSegment->GetFirst();

	bool bBlockEntryEOS = false;
	do
	{
		bool bGetNewBlock = false;
		long nStatus = 0;
		if ( !m_pBlockEntry && !bBlockEntryEOS )
		{
			nStatus = m_pCluster->GetFirst( m_pBlockEntry );
			bGetNewBlock = true;
		}
		else if ( bBlockEntryEOS || m_pBlockEntry->EOS() )
		{
			m_pCluster = m_pSegment->GetNext( m_pCluster );
			if ( !m_pCluster || m_pCluster->EOS() )
			{
				m_bEOS = true;
				return false;
			}
			bBlockEntryEOS = false;
			nStatus = m_pCluster->GetFirst( m_pBlockEntry );
			bGetNewBlock = true;
		}
		else if ( !m_pBlock || m_nBlockFrameIndex == m_pBlock->GetFrameCount() ||
				IsNotSupportedTrackNumber( nVideoTrackNumber, nAudioTrackNumber ) )
		{
			nStatus = m_pCluster->GetNext( m_pBlockEntry, m_pBlockEntry );
			if ( !m_pBlockEntry || m_pBlockEntry->EOS() )
			{
				bBlockEntryEOS = true;
				continue;
			}
			bGetNewBlock = true;
		}

		if ( nStatus || !m_pBlockEntry )
			return false;
		if ( bGetNewBlock )
		{
			m_pBlock = m_pBlockEntry->GetBlock();
			m_nBlockFrameIndex = 0;
		}
	} while ( bBlockEntryEOS || IsNotSupportedTrackNumber( nVideoTrackNumber, nAudioTrackNumber ) );

	WebMFrame *frame = NULL;
	const long nTrackNumber = m_pBlock->GetTrackNumber();
	if ( nTrackNumber == nVideoTrackNumber )
		frame = videoFrame;
	else if ( nTrackNumber == nAudioTrackNumber )
		frame = audioFrame;
	else
		return false;

	const Block::Frame &blockFrame = m_pBlock->GetFrame( m_nBlockFrameIndex++ );
	if ( blockFrame.len > frame->m_uBufferCapacity )
	{
		frame->m_uBufferCapacity = blockFrame.len;
		unsigned char *pNewBuff = (unsigned char *)realloc( frame->m_pBuffer, frame->m_uBufferCapacity );
		if ( !pNewBuff )
			return false;
		frame->m_pBuffer = pNewBuff;
	}
	frame->m_uBufferSize = blockFrame.len;
	frame->m_flTime = m_pBlock->GetTime( m_pCluster ) / 1000000000.0;
	frame->m_bKey = m_pBlock->IsKey();
	return blockFrame.Read( m_pReader, frame->m_pBuffer ) == 0;
}

inline bool WebMDemuxer::IsNotSupportedTrackNumber( long videoTrackNumber, long audioTrackNumber ) const
{
	const long trackNumber = m_pBlock->GetTrackNumber();
	return trackNumber != videoTrackNumber && trackNumber != audioTrackNumber;
}

VPXDecoder::VPXDecoder( const WebMDemuxer &demuxer, unsigned int uThreads )
{
	m_pCtx = NULL;
	m_pIter = NULL;
	m_nDelay = 0;
	m_nLastSpace = VPX_CS_UNKNOWN;
	if ( uThreads > 8 )
		uThreads = 8;
	else if ( !uThreads )
		uThreads = 1;

	const vpx_codec_dec_cfg_t codecCfg = { uThreads, 0, 0 };
	vpx_codec_iface_t *codecIface;
	switch ( demuxer.GetVideoCodec() )
	{
	case WebMDemuxer::VIDEO_VP8:
		codecIface = vpx_codec_vp8_dx();
		break;
	case WebMDemuxer::VIDEO_VP9:
		codecIface = vpx_codec_vp9_dx();
		m_nDelay = uThreads - 1;
		break;
	default:
		return;
	}

	m_pCtx = new vpx_codec_ctx;
	if ( vpx_codec_dec_init( m_pCtx, codecIface, &codecCfg, m_nDelay > 0 ? VPX_CODEC_USE_FRAME_THREADING : 0 ) != VPX_CODEC_OK )
	{
		delete m_pCtx;
		m_pCtx = NULL;
	}
}

VPXDecoder::~VPXDecoder( void )
{
	if ( m_pCtx )
	{
		vpx_codec_destroy( m_pCtx );
		delete m_pCtx;
	}
}

bool VPXDecoder::Decode( const WebMFrame &frame )
{
	m_pIter = NULL;
	return vpx_codec_decode( m_pCtx, frame.m_pBuffer, frame.m_uBufferSize, NULL, 0 ) == VPX_CODEC_OK;
}

VPXDecoder::IMAGE_ERROR VPXDecoder::GetImage( VPXDecoder::Image &image )
{
	IMAGE_ERROR err = VPX_NO_FRAME;
	if ( vpx_image_t *img = vpx_codec_get_frame( m_pCtx, &m_pIter ) )
	{
		if ( img->cs != VPX_CS_UNKNOWN )
			m_nLastSpace = img->cs;
		if ( (img->fmt & VPX_IMG_FMT_PLANAR) && !(img->fmt & (VPX_IMG_FMT_HAS_ALPHA | VPX_IMG_FMT_HIGHBITDEPTH)) )
		{
			if ( img->stride[0] && img->stride[1] && img->stride[2] )
			{
#ifdef SW_ENGINE
				const int uPlane = !(img->fmt & VPX_IMG_FMT_UV_FLIP) ? 1 : 2;
				const int vPlane = !(img->fmt & VPX_IMG_FMT_UV_FLIP) ? 2 : 1;
#else
				const int uPlane = img->fmt & VPX_IMG_FMT_UV_FLIP ? 2 : 1;
				const int vPlane = img->fmt & VPX_IMG_FMT_UV_FLIP ? 1 : 2;
#endif
				image.w = img->d_w;
				image.h = img->d_h;
				image.cs = m_nLastSpace;
				image.chromaShiftW = img->x_chroma_shift;
				image.chromaShiftH = img->y_chroma_shift;

				image.planes[0] = img->planes[0];
				image.planes[1] = img->planes[uPlane];
				image.planes[2] = img->planes[vPlane];

				image.linesize[0] = img->stride[0];
				image.linesize[1] = img->stride[uPlane];
				image.linesize[2] = img->stride[vPlane];
				err = VPX_NO_ERROR;
			}
		}
		else
			err = VPX_UNSUPPORTED_FRAME;
	}
	return err;
}

static int CeilRshift( int val, int shift )
{
	return (val + (1 << shift) - 1) >> shift;
}

int VPXDecoder::Image::GetWidth(int plane) const
{
	if ( !plane )
		return w;
	return CeilRshift( w, chromaShiftW );
}

int VPXDecoder::Image::GetHeight(int plane) const
{
	if ( !plane )
		return h;
	return CeilRshift( h, chromaShiftH );
}

struct VorbisDecoder
{
	vorbis_info info;
	vorbis_dsp_state dspState;
	vorbis_block block;
	ogg_packet op;
	bool hasDSPState;
	bool hasBlock;
};

static_assert( sizeof( VorbisDecoder ) == 280, "i386 Vorbis layout" );

AudioVorbisDecoder::AudioVorbisDecoder( const WebMDemuxer &demuxer )
{
	m_pVorbis = NULL;
	m_nSamples = 0;

	switch ( demuxer.GetAudioCodec() )
	{
	case WebMDemuxer::AUDIO_VORBIS:
		m_nChannels = demuxer.GetChannels();
		if ( OpenVorbis( demuxer ) )
			return;
		break;
	case WebMDemuxer::AUDIO_OPUS:
		m_nChannels = demuxer.GetChannels();
		break;
	default:
		return;
	}
	Close();
}

AudioVorbisDecoder::~AudioVorbisDecoder( void )
{
	Close();
}

bool AudioVorbisDecoder::IsOpen( void ) const
{
	return m_pVorbis != NULL;
}

bool AudioVorbisDecoder::GetPCMS16( WebMFrame &frame, short *buffer, int &numOutSamples )
{
	if ( m_pVorbis )
	{
		m_pVorbis->op.packet = frame.m_pBuffer;
		m_pVorbis->op.bytes = frame.m_uBufferSize;

		if ( vorbis_synthesis( &m_pVorbis->block, &m_pVorbis->op ) )
			return false;
		if ( vorbis_synthesis_blockin( &m_pVorbis->dspState, &m_pVorbis->block ) )
			return false;

		const int maxSamples = GetBufferSamples();
		int samplesCount, count = 0;
		float **pcm;
		while ( (samplesCount = vorbis_synthesis_pcmout( &m_pVorbis->dspState, &pcm )) )
		{
			const int toConvert = samplesCount > maxSamples ? maxSamples : samplesCount;
			for ( int c = 0; c < m_nChannels; ++c )
			{
				float *samples = pcm[c];
				for ( int i = 0, j = c; i < toConvert; ++i, j += m_nChannels )
				{
					int sample = (int)(samples[i] * 32767.0f);
					if ( sample > 32767 )
						sample = 32767;
					else if ( sample < -32768 )
						sample = -32768;
					buffer[count + j] = sample;
				}
			}
			vorbis_synthesis_read( &m_pVorbis->dspState, toConvert );
			count += toConvert;
		}
		numOutSamples = count;
		return true;
	}
	return false;
}

bool AudioVorbisDecoder::OpenVorbis( const WebMDemuxer &demuxer )
{
	size_t extradataSize = 0;
	const unsigned char *extradata = demuxer.GetAudioExtradata( extradataSize );
	if ( extradataSize < 3 || !extradata || extradata[0] != 2 )
		return false;

	size_t headerSize[3] = {};
	size_t offset = 1;
	// The first two Vorbis packets have Xiph-laced sizes.
	for ( int i = 0; i < 2; ++i )
	{
		do
		{
			if ( offset >= extradataSize )
				return false;
			headerSize[i] += extradata[offset];
		} while ( extradata[offset++] == 255 );
	}
	headerSize[2] = extradataSize - (headerSize[0] + headerSize[1] + offset);
	if ( headerSize[0] + headerSize[1] + headerSize[2] + offset != extradataSize )
		return false;

	ogg_packet op[3];
	memset( op, 0, sizeof( op ) );
	op[0].packet = (unsigned char *)extradata + offset;
	op[0].bytes = headerSize[0];
	op[0].b_o_s = 1;

	op[1].packet = (unsigned char *)extradata + offset + headerSize[0];
	op[1].bytes = headerSize[1];

	op[2].packet = (unsigned char *)extradata + offset + headerSize[0] + headerSize[1];
	op[2].bytes = headerSize[2];

	m_pVorbis = new VorbisDecoder();
	vorbis_info_init( &m_pVorbis->info );
	vorbis_comment vc;
	vorbis_comment_init( &vc );
	for ( int i = 0; i < 3; ++i )
	{
		if ( vorbis_synthesis_headerin( &m_pVorbis->info, &vc, &op[i] ) )
		{
			vorbis_comment_clear( &vc );
			return false;
		}
	}
	vorbis_comment_clear( &vc );

	if ( vorbis_synthesis_init( &m_pVorbis->dspState, &m_pVorbis->info ) )
		return false;
	m_pVorbis->hasDSPState = true;
	if ( m_pVorbis->info.channels != m_nChannels || m_pVorbis->info.rate != demuxer.GetSampleRate() )
		return false;
	if ( vorbis_block_init( &m_pVorbis->dspState, &m_pVorbis->block ) )
		return false;
	m_pVorbis->hasBlock = true;
	memset( &m_pVorbis->op, 0, sizeof( m_pVorbis->op ) );
	m_nSamples = 4096 / m_nChannels;
	return true;
}

void AudioVorbisDecoder::Close( void )
{
	if ( m_pVorbis )
	{
		if ( m_pVorbis->hasBlock )
			vorbis_block_clear( &m_pVorbis->block );
		if ( m_pVorbis->hasDSPState )
			vorbis_dsp_clear( &m_pVorbis->dspState );
		vorbis_info_clear( &m_pVorbis->info );
		delete m_pVorbis;
		m_pVorbis = NULL;
	}
}
