#ifndef HL_ENGINE_PMOVEDBG_H
#define HL_ENGINE_PMOVEDBG_H

#ifdef __cplusplus
extern "C" {
#endif

void PM_InitBoxHull( void );
#if defined( HW_ENGINE ) && !defined( HL_ENGINE_CORE_ONLY )
void PM_ParticleLine( vec_t *start, vec_t *end, int pcolor, float life, float vert );
void PM_DrawRectangle( vec_t *tl, vec_t *bl, vec_t *tr, vec_t *br, int pcolor, float life );
void PM_DrawBBox( vec_t *mins, vec_t *maxs, vec_t *origin, int pcolor, float life );
#endif

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_PMOVEDBG_H
