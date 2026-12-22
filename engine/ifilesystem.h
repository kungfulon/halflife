#ifndef HL_ENGINE_IFILESYSTEM_H
#define HL_ENGINE_IFILESYSTEM_H

#ifdef __cplusplus
extern "C" {
#endif

int FileSystem_SetGameDirectory( const char *pDefaultDir, const char *pGameDir );
int FileSystem_AddFallbackGameDir( const char *pGameDir );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_IFILESYSTEM_H
