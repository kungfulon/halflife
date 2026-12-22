#ifndef HL_VPX_IMAGE_H
#define HL_VPX_IMAGE_H

// Hardware engine i386 decoder ABI reconstructed from webm_video.cpp.

#define VPX_IMG_FMT_PLANAR 0x100
#define VPX_IMG_FMT_UV_FLIP 0x200
#define VPX_IMG_FMT_HAS_ALPHA 0x400
#define VPX_IMG_FMT_HIGHBITDEPTH 0x800

typedef enum vpx_img_fmt
{
	VPX_IMG_FMT_NONE = 0,
	VPX_IMG_FMT_YV12 = 769,
	VPX_IMG_FMT_I420 = 258,
	VPX_IMG_FMT_I422 = 261,
	VPX_IMG_FMT_I444 = 262,
	VPX_IMG_FMT_I440 = 263,
	VPX_IMG_FMT_NV12 = 265,
	VPX_IMG_FMT_I42016 = 2306,
	VPX_IMG_FMT_I42216 = 2309,
	VPX_IMG_FMT_I44416 = 2310,
	VPX_IMG_FMT_I44016 = 2311
} vpx_img_fmt_t;

typedef enum vpx_color_space
{
	VPX_CS_UNKNOWN = 0,
	VPX_CS_BT_601 = 1,
	VPX_CS_BT_709 = 2,
	VPX_CS_SMPTE_170 = 3,
	VPX_CS_SMPTE_240 = 4,
	VPX_CS_BT_2020 = 5,
	VPX_CS_RESERVED = 6,
	VPX_CS_SRGB = 7
} vpx_color_space_t;

typedef enum vpx_color_range
{
	VPX_CR_STUDIO_RANGE = 0,
	VPX_CR_FULL_RANGE = 1
} vpx_color_range_t;

typedef struct vpx_image
{
	vpx_img_fmt_t fmt;
	vpx_color_space_t cs;
	vpx_color_range_t range;
	unsigned int w;
	unsigned int h;
	unsigned int bit_depth;
	unsigned int d_w;
	unsigned int d_h;
	unsigned int r_w;
	unsigned int r_h;
	unsigned int x_chroma_shift;
	unsigned int y_chroma_shift;
	unsigned char *planes[4];
	int stride[4];
	int bps;
	void *user_priv;
	unsigned char *img_data;
	int img_data_owner;
	int self_allocd;
	void *fb_priv;
} vpx_image_t;

#endif // HL_VPX_IMAGE_H
