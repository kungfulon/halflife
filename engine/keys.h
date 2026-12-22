#ifndef HL_ENGINE_KEYS_H
#define HL_ENGINE_KEYS_H

typedef enum
{
	key_game = 0,
	key_message = 1,
	key_menu = 2,
} keydest_t;

// Most users of this header need only the key destination.
#if defined( HW_ENGINE ) && defined( HL_KEY_COMMANDS )
#ifdef __cplusplus
extern "C" {
#endif

void Key_Event( int key, qboolean down );
void Key_ClearStates( void );
void Key_Init( void );
void Key_Shutdown( void );
void Key_WriteBindings( FileHandle_t f );
int Key_CountBindings( void );
void Key_SetBinding( int keynum, char *binding );

#ifdef __cplusplus
}
#endif
#endif

#endif // HL_ENGINE_KEYS_H
