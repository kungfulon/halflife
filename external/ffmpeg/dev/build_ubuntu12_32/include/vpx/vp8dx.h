#ifndef HL_VP8DX_H
#define HL_VP8DX_H

// Hardware engine i386 decoder ABI reconstructed from webm_video.cpp.

#include "vpx_decoder.h"

extern "C" vpx_codec_iface_t *vpx_codec_vp8_dx( void );
extern "C" vpx_codec_iface_t *vpx_codec_vp9_dx( void );

#endif // HL_VP8DX_H
