#ifndef HL_ENGINE_VGUI_INTWRAP_H
#define HL_ENGINE_VGUI_INTWRAP_H


#ifdef __cplusplus
extern "C" {
#endif

void VGuiWrap_Startup( void );
void VGuiWrap_Shutdown( void );
int VGuiWrap_CallEngineSurfaceAppHandler( void *event, void *userData );
void *VGuiWrap_GetPanel( void );
void VGuiWrap_ReleaseMouse( void );
void VGuiWrap_GetMouse( void );
void VGuiWrap_SetVisible( int state );
void VGuiWrap_Paint( int paintAll );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VGUI_INTWRAP_H
