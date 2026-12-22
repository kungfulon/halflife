#ifndef HL_VPX_DECODER_H
#define HL_VPX_DECODER_H

// Hardware engine i386 decoder ABI reconstructed from webm_video.cpp.

#include "vpx_codec.h"

typedef struct vpx_codec_dec_cfg
{
	unsigned int threads;
	unsigned int w;
	unsigned int h;
} vpx_codec_dec_cfg_t;

#define VPX_DECODER_ABI_VERSION 12
#define VPX_CODEC_USE_FRAME_THREADING 0x80000

extern "C"
{
vpx_codec_err_t vpx_codec_dec_init_ver( vpx_codec_ctx_t *, vpx_codec_iface_t *, const vpx_codec_dec_cfg_t *, vpx_codec_flags_t, int );
vpx_codec_err_t vpx_codec_decode( vpx_codec_ctx_t *, const unsigned char *, unsigned int, void *, long );
vpx_image_t *vpx_codec_get_frame( vpx_codec_ctx_t *, vpx_codec_iter_t * );
}
#define vpx_codec_dec_init(ctx, iface, cfg, flags) vpx_codec_dec_init_ver(ctx, iface, cfg, flags, VPX_DECODER_ABI_VERSION)

#endif // HL_VPX_DECODER_H
