#ifndef HL_ENGINE_VIEW_H
#define HL_ENGINE_VIEW_H

#include "engine_common.h"
#include "ref_params.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "shake.h"

extern cvar_t lcd_x;
extern cvar_t lcd_yaw;
extern cvar_t v_dark;
extern cvar_t v_lambert;
extern cvar_t crosshair;
extern cvar_t v_gamma;
extern cvar_t v_brightness;
extern cvar_t v_lightgamma;
extern cvar_t v_texgamma;
extern cvar_t v_direct;
extern byte texgammatable[256];
extern int lightgammatable[1024];
extern int lineargammatable[1024];
extern int screengammatable[1024];
extern byte ramps[3][256];
extern float v_blend[4];
extern vec3_t r_soundOrigin;
extern vec3_t r_playerViewportAngles;

void FilterLightParams( void );
void BuildGammaTable( float g );
qboolean V_CheckGamma( void );
void V_CalcBlend( void );
void V_UpdatePalette( void );
void V_SetRefParams( ref_params_t *pparams );
void V_GetRefParams( ref_params_t *pparams );
void V_RenderView( void );
int V_FadeAlpha( void );
void V_Init( void );
void V_InitLevel( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VIEW_H
