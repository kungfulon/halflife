#ifndef HL_ENGINE_SV_GAME_H
#define HL_ENGINE_SV_GAME_H

#ifdef __cplusplus
extern "C" {
#endif

const char *Q_stristr( const char *pStr, const char *pSearch );
void SetCStrikeFlags( void );
extern int g_bIsCStrike;
extern int g_bIsCZero;
extern int g_bIsTFC;
extern int g_bIsHL1;
extern int g_bIsCZeroRitual;
extern int g_bIsTerrorStrike;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_SV_GAME_H
