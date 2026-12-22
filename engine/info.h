#ifndef HL_ENGINE_INFO_H
#define HL_ENGINE_INFO_H

#ifdef __cplusplus
extern "C" {
#endif

void Info_SetValueForStarKey( char *s, const char *key, const char *value, int maxsize );
const char *Info_ValueForKey( const char *s, const char *key );
void Info_RemoveKey( char *s, const char *key );
void Info_RemovePrefixedKeys( char *start, char prefix );
void Info_SetValueForKey( char *s, const char *key, const char *value, int maxsize );
void Info_Print( const char *s );
int Info_IsValid( const char *s );
char *Info_Serverinfo( void );
extern char localinfo[32769];

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_INFO_H
