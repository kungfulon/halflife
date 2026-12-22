#ifndef HL_VPX_CODEC_H
#define HL_VPX_CODEC_H

// Hardware engine i386 decoder ABI reconstructed from webm_video.cpp.

#include "vpx_image.h"

typedef enum {
	VPX_CODEC_OK = 0,
	VPX_CODEC_ERROR = 1,
	VPX_CODEC_MEM_ERROR = 2,
	VPX_CODEC_ABI_MISMATCH = 3,
	VPX_CODEC_INCAPABLE = 4,
	VPX_CODEC_UNSUP_BITSTREAM = 5,
	VPX_CODEC_UNSUP_FEATURE = 6,
	VPX_CODEC_CORRUPT_FRAME = 7,
	VPX_CODEC_INVALID_PARAM = 8,
	VPX_CODEC_LIST_END = 9
} vpx_codec_err_t;

typedef const struct vpx_codec_iface vpx_codec_iface_t;
typedef struct vpx_codec_priv vpx_codec_priv_t;
typedef const void *vpx_codec_iter_t;
typedef long vpx_codec_flags_t;

typedef struct vpx_codec_ctx
{
	const char *name;
	vpx_codec_iface_t *iface;
	vpx_codec_err_t err;
	const char *err_detail;
	vpx_codec_flags_t init_flags;
	union
	{
		const struct vpx_codec_dec_cfg *dec;
		const struct vpx_codec_enc_cfg *enc;
		const void *raw;
	} config;
	vpx_codec_priv_t *priv;
} vpx_codec_ctx_t;

typedef enum vpx_bit_depth
{
	VPX_BITS_8 = 8,
	VPX_BITS_10 = 10,
	VPX_BITS_12 = 12,
} vpx_bit_depth_t;

extern "C" vpx_codec_err_t vpx_codec_destroy( vpx_codec_ctx_t * );

#endif // HL_VPX_CODEC_H
