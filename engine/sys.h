#ifndef HL_ENGINE_SYS_H
#define HL_ENGINE_SYS_H

#ifdef __cplusplus
extern "C" {
#endif

const char *Sys_FindFirst( const char *path, char *basename );
const char *Sys_FindNext( char *basename );
void Sys_FindClose( void );
void Sys_SplitPath( const char *path, char *drive, char *dir, char *fname, char *ext );
const char *Sys_FindFirstPathID( const char *path, char *pathid );
void Sys_Error( char *error, ... );
void Sys_Printf( char *fmt, ... );
void Sys_Quit( void );
double Sys_FloatTime( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SYS_H
