#ifndef HL_ENGINE_DETAILTEXTURE_H
#define HL_ENGINE_DETAILTEXTURE_H


#ifdef __cplusplus
extern "C" {
#endif

void DT_Initialize( void );
void DT_LoadDetailMapFile( char *levelName );
const char *DT_GetDetailTextureName( char *diffuseName );
void DT_LoadDetailTexture( char *diffuseName, int diffuseId );
int DT_SetRenderState( int diffuseId );
void DT_SetTextureCoordinates( float u, float v );
void DT_ClearRenderState( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_DETAILTEXTURE_H
