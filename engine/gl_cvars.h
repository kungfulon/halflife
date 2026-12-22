#ifndef HL_ENGINE_GL_CVARS_H
#define HL_ENGINE_GL_CVARS_H

#include "cvardef.h"
#include "gl_water.h"

#ifdef __cplusplus
extern "C" {
#endif

extern cvar_t gl_clear;
extern cvar_t gl_cull;
extern cvar_t gl_affinemodels;
extern cvar_t gl_keeptjunctions;
extern cvar_t gl_flashblend;
extern cvar_t gl_max_size;
extern cvar_t gl_dither;
extern cvar_t gl_spriteblend;
extern cvar_t gl_polyoffset;
extern cvar_t gl_lightholes;
extern cvar_t gl_zmax;
extern cvar_t gl_ztrick;
extern cvar_t gl_alphamin;
extern cvar_t gl_watersides;
extern cvar_t gl_overbright;
extern cvar_t gl_envmapsize;
extern cvar_t gl_flipmatrix;
extern cvar_t gl_monolights;
extern cvar_t gl_wireframe;
extern qboolean gl_texsort;

extern cvar_t gl_palette_tex;
extern cvar_t gl_ansio;
extern cvar_t gl_vsync;
extern cvar_t r_bmodelinterp;
extern cvar_t r_norefresh;
extern cvar_t r_drawentities;
extern cvar_t r_drawviewmodel;
extern cvar_t r_speeds;
extern cvar_t r_fullbright;
extern cvar_t r_prefertexturefiltering;
extern cvar_t r_lightmap;
extern cvar_t r_shadows;
extern cvar_t r_mirroralpha;
extern cvar_t r_dynamic;
extern cvar_t r_novis;
extern cvar_t r_traceglow;
extern cvar_t r_wadtextures;
extern cvar_t r_glowshellfreq;
extern cvar_t gl_fog;
extern cvar_t gl_use_shaders;
extern cvar_t gl_reduce_shader_changes;
extern cvar_t gl_display_lists;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_GL_CVARS_H
