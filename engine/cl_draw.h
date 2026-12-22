#ifndef HL_ENGINE_CL_DRAW_H
#define HL_ENGINE_CL_DRAW_H

#include "client_api.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef SW_ENGINE
void UnpackPalette( word *pDest, word *pSource, int r, int g, int b );
#endif

void SetFilterMode( int mode );
void SetFilterColor( float r, float g, float b );
void SetFilterBrightness( float brightness );
void SetCrosshair( HANDLE_SPRITE hspr, wrect_t rc, int r, int g, int b );
void DrawCrosshair( int x, int y );
HANDLE_SPRITE SPR_Load( const char *pTextureName );
void SPR_Shutdown( void );
void SPR_Shutdown_NoModelFree( void );
const struct model_s *SPR_GetModelPointer( HANDLE_SPRITE hSprite );
void SPR_Init( void );
int SPR_Frames( HANDLE_SPRITE hSprite );
int SPR_Width( HANDLE_SPRITE hSprite, int frame );
int SPR_Height( HANDLE_SPRITE hSprite, int frame );
void SPR_Set( HANDLE_SPRITE hSprite, int r, int g, int b );
void SPR_Draw( int frame, int x, int y, const wrect_t *prc );
void SPR_DrawHoles( int frame, int x, int y, const wrect_t *prc );
void SPR_DrawAdditive( int frame, int x, int y, const wrect_t *prc );
void SPR_DrawGeneric( int frame, int x, int y, const wrect_t *prc, int src, int dest, int width, int height );
void SPR_EnableScissor( int x, int y, int width, int height );
void SPR_DisableScissor( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_DRAW_H
