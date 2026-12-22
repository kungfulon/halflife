#ifndef HL_ENGINE_VGUI2_TEXT_DRAW_H
#define HL_ENGINE_VGUI2_TEXT_DRAW_H


#ifdef __cplusplus
extern "C" {
#endif

void VGUI2_Draw_Init( void );
void VGUI2_ResetCurrentTexture( void );
unsigned int VGUI2_GetConsoleFont( void );
unsigned int VGUI2_GetCreditsFont( void );
int VGUI2_Draw_Character( int x, int y, int ch, unsigned int font );
int VGUI2_Draw_CharacterAdd( int x, int y, int ch, int r, int g, int b, unsigned int font );
int VGUI2_DrawString( int x, int y, const char *str, unsigned int font );
int VGUI2_DrawStringClient( int x, int y, const char *str, int r, int g, int b );
int VGUI2_DrawStringReverseClient( int x, int y, const char *str, int r, int g, int b );
void VGUI2_Draw_SetTextColor( int r, int g, int b );
void VGUI2_Draw_SetTextColorAlpha( int r, int g, int b, int a );
int VGUI2_Draw_StringLen( const char *psz, unsigned int font );
int VGUI2_Draw_StringLenW( const wchar_t *wsz, unsigned int font );
int VGUI2_GetFontTall( unsigned int font );
int VGUI2_GetFontWide( wchar_t ch, unsigned int font );
const wchar_t *VGUI2_Find_String( const char *str );
int VGUI2_MessageFontInfo( short *pWidth, unsigned int font );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_VGUI2_TEXT_DRAW_H
