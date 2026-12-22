#ifndef HL_ENGINE_VGUI_INT_H
#define HL_ENGINE_VGUI_INT_H


#ifdef __cplusplus
extern "C" {
#endif

void VGui_Startup( void );
void VGui_Shutdown( void );
void VGui_CallEngineSurfaceAppHandler( void *event, void *userData );
void *VGui_GetPanel( void );
void VGui_ReleaseMouse( void );
void VGui_GetMouse( void );
void VGui_SetVisible( int state );
void VGui_Paint( void );
int VGui_GameUIKeyPressed( void );
int VGui_Key_Event( int down, int keynum, const char *pszCurrentBinding );
int VGui_LoadBMP( FileHandle_t file, unsigned char *buffer, int bufsize, int *width, int *height );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VGUI_INT_H
