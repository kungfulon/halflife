#ifndef HL_ENGINE_HUD_H
#define HL_ENGINE_HUD_H

#ifdef __cplusplus
extern "C" {
#endif

void HudSizeUp( void );
void HudSizeDown( void );

void GLBeginHud( void );
void GLFinishHud( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_HUD_H
