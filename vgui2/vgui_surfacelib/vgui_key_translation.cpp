#include <stdio.h>
#include "vgui/VGUI.h"
#include <string.h>
#include <SDL2/SDL.h>
#include "vgui/KeyCode.h"
#include "vgui/MouseCode.h"
#include "vgui_key_translation.h"
#include "tier0/fasttimer.h"
#include "minmax.h"

using namespace vgui2;

struct vgui_to_virtual_t
{
	vgui2::KeyCode vguiKeyCode;
	int32 windowsKeyCode;
	int32 sdlKeyCode;
};

static vgui_to_virtual_t keyMap[103] = {
	{ KEY_0, '0', SDLK_0 },
	{ KEY_1, '1', SDLK_1 },
	{ KEY_2, '2', SDLK_2 },
	{ KEY_3, '3', SDLK_3 },
	{ KEY_4, '4', SDLK_4 },
	{ KEY_5, '5', SDLK_5 },
	{ KEY_6, '6', SDLK_6 },
	{ KEY_7, '7', SDLK_7 },
	{ KEY_8, '8', SDLK_8 },
	{ KEY_9, '9', SDLK_9 },
	{ KEY_A, 'A', SDLK_a },
	{ KEY_B, 'B', SDLK_b },
	{ KEY_C, 'C', SDLK_c },
	{ KEY_D, 'D', SDLK_d },
	{ KEY_E, 'E', SDLK_e },
	{ KEY_F, 'F', SDLK_f },
	{ KEY_G, 'G', SDLK_g },
	{ KEY_H, 'H', SDLK_h },
	{ KEY_I, 'I', SDLK_i },
	{ KEY_J, 'J', SDLK_j },
	{ KEY_K, 'K', SDLK_k },
	{ KEY_L, 'L', SDLK_l },
	{ KEY_M, 'M', SDLK_m },
	{ KEY_N, 'N', SDLK_n },
	{ KEY_O, 'O', SDLK_o },
	{ KEY_P, 'P', SDLK_p },
	{ KEY_Q, 'Q', SDLK_q },
	{ KEY_R, 'R', SDLK_r },
	{ KEY_S, 'S', SDLK_s },
	{ KEY_T, 'T', SDLK_t },
	{ KEY_U, 'U', SDLK_u },
	{ KEY_V, 'V', SDLK_v },
	{ KEY_W, 'W', SDLK_w },
	{ KEY_X, 'X', SDLK_x },
	{ KEY_Y, 'Y', SDLK_y },
	{ KEY_Z, 'Z', SDLK_z },
	{ KEY_PAD_0, 0, SDLK_KP_0 },
	{ KEY_PAD_1, 0, SDLK_KP_1 },
	{ KEY_PAD_2, 0, SDLK_KP_2 },
	{ KEY_PAD_3, 0, SDLK_KP_3 },
	{ KEY_PAD_4, 0, SDLK_KP_4 },
	{ KEY_PAD_5, 0, SDLK_KP_5 },
	{ KEY_PAD_6, 0, SDLK_KP_6 },
	{ KEY_PAD_7, 0, SDLK_KP_7 },
	{ KEY_PAD_8, 0, SDLK_KP_8 },
	{ KEY_PAD_9, 0, SDLK_KP_9 },
	{ KEY_PAD_DIVIDE, 0, SDLK_KP_DIVIDE },
	{ KEY_PAD_MULTIPLY, 0, SDLK_KP_MULTIPLY },
	{ KEY_PAD_MINUS, 0, SDLK_KP_MINUS },
	{ KEY_PAD_PLUS, 0, SDLK_KP_PLUS },
	{ KEY_PAD_ENTER, 0, SDLK_KP_ENTER },
	{ KEY_PAD_DECIMAL, 0, SDLK_KP_PERIOD },
	{ KEY_LBRACKET, 0, SDLK_LEFTBRACKET },
	{ KEY_RBRACKET, 0, SDLK_RIGHTBRACKET },
	{ KEY_SEMICOLON, 0, SDLK_SEMICOLON },
	{ KEY_APOSTROPHE, 0, SDLK_QUOTE },
	{ KEY_BACKQUOTE, 0, SDLK_BACKQUOTE },
	{ KEY_COMMA, 0, SDLK_COMMA },
	{ KEY_PERIOD, 0, SDLK_PERIOD },
	{ KEY_SLASH, 0, SDLK_SLASH },
	{ KEY_BACKSLASH, 0, SDLK_BACKSLASH },
	{ KEY_MINUS, 0, SDLK_MINUS },
	{ KEY_EQUAL, 0, SDLK_EQUALS },
	{ KEY_ENTER, 0, SDLK_RETURN },
	{ KEY_SPACE, 0, SDLK_SPACE },
	{ KEY_BACKSPACE, 0, SDLK_BACKSPACE },
	{ KEY_TAB, 0, SDLK_TAB },
	{ KEY_CAPSLOCK, 0, SDLK_CAPSLOCK },
	{ KEY_NUMLOCK, 0, SDLK_NUMLOCKCLEAR },
	{ KEY_ESCAPE, 0, SDLK_ESCAPE },
	{ KEY_SCROLLLOCK, 0, SDLK_SCROLLLOCK },
	{ KEY_INSERT, 0, SDLK_INSERT },
	{ KEY_DELETE, 0, SDLK_DELETE },
	{ KEY_HOME, 0, SDLK_HOME },
	{ KEY_END, 0, SDLK_END },
	{ KEY_PAGEUP, 0, SDLK_PAGEUP },
	{ KEY_PAGEDOWN, 0, SDLK_PAGEDOWN },
	{ KEY_BREAK, 0, SDLK_PAUSE },
	{ KEY_RSHIFT, 0, SDLK_RSHIFT },
	{ KEY_LSHIFT, 0, SDLK_LSHIFT },
	{ KEY_RALT, 0, SDLK_RALT },
	{ KEY_LALT, 0, SDLK_LALT },
	{ KEY_RCONTROL, 0, SDLK_RCTRL },
	{ KEY_LCONTROL, 0, SDLK_LCTRL },
	{ KEY_LWIN, 0, SDLK_LGUI },
	{ KEY_RWIN, 0, SDLK_RGUI },
	{ KEY_APP, 0, SDLK_APPLICATION },
	{ KEY_UP, 0, SDLK_UP },
	{ KEY_LEFT, 0, SDLK_LEFT },
	{ KEY_DOWN, 0, SDLK_DOWN },
	{ KEY_RIGHT, 0, SDLK_RIGHT },
	{ KEY_F1, 0, SDLK_F1 },
	{ KEY_F2, 0, SDLK_F2 },
	{ KEY_F3, 0, SDLK_F3 },
	{ KEY_F4, 0, SDLK_F4 },
	{ KEY_F5, 0, SDLK_F5 },
	{ KEY_F6, 0, SDLK_F6 },
	{ KEY_F7, 0, SDLK_F7 },
	{ KEY_F8, 0, SDLK_F8 },
	{ KEY_F9, 0, SDLK_F9 },
	{ KEY_F10, 0, SDLK_F10 },
	{ KEY_F11, 0, SDLK_F11 },
	{ KEY_F12, 0, SDLK_F12 },
};
static vgui2::KeyCode s_pVirtualKeyToVGUI[256];
static int32 s_pVGUIToVirtualKey[256];

static vgui2::KeyCode SDLKeysymToKeyCode( int keysym )
{
	switch ( keysym )
	{
	case SDLK_0: return KEY_0;
	case SDLK_1: return KEY_1;
	case SDLK_2: return KEY_2;
	case SDLK_3: return KEY_3;
	case SDLK_4: return KEY_4;
	case SDLK_5: return KEY_5;
	case SDLK_6: return KEY_6;
	case SDLK_7: return KEY_7;
	case SDLK_8: return KEY_8;
	case SDLK_9: return KEY_9;
	case SDLK_a: return KEY_A;
	case SDLK_b: return KEY_B;
	case SDLK_c: return KEY_C;
	case SDLK_d: return KEY_D;
	case SDLK_e: return KEY_E;
	case SDLK_f: return KEY_F;
	case SDLK_g: return KEY_G;
	case SDLK_h: return KEY_H;
	case SDLK_i: return KEY_I;
	case SDLK_j: return KEY_J;
	case SDLK_k: return KEY_K;
	case SDLK_l: return KEY_L;
	case SDLK_m: return KEY_M;
	case SDLK_n: return KEY_N;
	case SDLK_o: return KEY_O;
	case SDLK_p: return KEY_P;
	case SDLK_q: return KEY_Q;
	case SDLK_r: return KEY_R;
	case SDLK_s: return KEY_S;
	case SDLK_t: return KEY_T;
	case SDLK_u: return KEY_U;
	case SDLK_v: return KEY_V;
	case SDLK_w: return KEY_W;
	case SDLK_x: return KEY_X;
	case SDLK_y: return KEY_Y;
	case SDLK_z: return KEY_Z;
	case SDLK_KP_0: return KEY_PAD_0;
	case SDLK_KP_1: return KEY_PAD_1;
	case SDLK_KP_2: return KEY_PAD_2;
	case SDLK_KP_3: return KEY_PAD_3;
	case SDLK_KP_4: return KEY_PAD_4;
	case SDLK_KP_5: return KEY_PAD_5;
	case SDLK_KP_6: return KEY_PAD_6;
	case SDLK_KP_7: return KEY_PAD_7;
	case SDLK_KP_8: return KEY_PAD_8;
	case SDLK_KP_9: return KEY_PAD_9;
	case SDLK_KP_DIVIDE: return KEY_PAD_DIVIDE;
	case SDLK_KP_MULTIPLY: return KEY_PAD_MULTIPLY;
	case SDLK_KP_MINUS: return KEY_PAD_MINUS;
	case SDLK_KP_PLUS: return KEY_PAD_PLUS;
	case SDLK_KP_ENTER: return KEY_PAD_ENTER;
	case SDLK_KP_PERIOD: return KEY_PAD_DECIMAL;
	case SDLK_LEFTBRACKET: return KEY_LBRACKET;
	case SDLK_RIGHTBRACKET: return KEY_RBRACKET;
	case SDLK_SEMICOLON: return KEY_SEMICOLON;
	case SDLK_QUOTE: return KEY_APOSTROPHE;
	case SDLK_BACKQUOTE: return KEY_BACKQUOTE;
	case SDLK_COMMA: return KEY_COMMA;
	case SDLK_PERIOD: return KEY_PERIOD;
	case SDLK_SLASH: return KEY_SLASH;
	case SDLK_BACKSLASH: return KEY_BACKSLASH;
	case SDLK_MINUS: return KEY_MINUS;
	case SDLK_EQUALS: return KEY_EQUAL;
	case SDLK_RETURN: return KEY_ENTER;
	case SDLK_SPACE: return KEY_SPACE;
	case SDLK_BACKSPACE: return KEY_BACKSPACE;
	case SDLK_TAB: return KEY_TAB;
	case SDLK_CAPSLOCK: return KEY_CAPSLOCK;
	case SDLK_NUMLOCKCLEAR: return KEY_NUMLOCK;
	case SDLK_ESCAPE: return KEY_ESCAPE;
	case SDLK_SCROLLLOCK: return KEY_SCROLLLOCK;
	case SDLK_INSERT: return KEY_INSERT;
	case SDLK_DELETE: return KEY_DELETE;
	case SDLK_HOME: return KEY_HOME;
	case SDLK_END: return KEY_END;
	case SDLK_PAGEUP: return KEY_PAGEUP;
	case SDLK_PAGEDOWN: return KEY_PAGEDOWN;
	case SDLK_PAUSE: return KEY_BREAK;
	case SDLK_RSHIFT: return KEY_RSHIFT;
	case SDLK_LSHIFT: return KEY_LSHIFT;
	case SDLK_RALT: return KEY_RALT;
	case SDLK_LALT: return KEY_LALT;
	case SDLK_RCTRL: return KEY_RCONTROL;
	case SDLK_LCTRL: return KEY_LCONTROL;
	case SDLK_LGUI: return KEY_LWIN;
	case SDLK_RGUI: return KEY_RWIN;
	case SDLK_UP: return KEY_UP;
	case SDLK_LEFT: return KEY_LEFT;
	case SDLK_DOWN: return KEY_DOWN;
	case SDLK_RIGHT: return KEY_RIGHT;
	case SDLK_F1: return KEY_F1;
	case SDLK_F2: return KEY_F2;
	case SDLK_F3: return KEY_F3;
	case SDLK_F4: return KEY_F4;
	case SDLK_F5: return KEY_F5;
	case SDLK_F6: return KEY_F6;
	case SDLK_F7: return KEY_F7;
	case SDLK_F8: return KEY_F8;
	case SDLK_F9: return KEY_F9;
	case SDLK_F10: return KEY_F10;
	case SDLK_F11: return KEY_F11;
	case SDLK_F12: return KEY_F12;
	case SDL_SCANCODE_TO_KEYCODE( SDL_SCANCODE_TAB ): return KEY_TAB;
	case SDLK_KP_DECIMAL: return KEY_PAD_DECIMAL;
	case SDL_SCANCODE_TO_KEYCODE( SDL_SCANCODE_MINUS ): return KEY_MINUS;
	case SDL_SCANCODE_TO_KEYCODE( SDL_SCANCODE_EQUALS ): return KEY_EQUAL;
	case SDL_SCANCODE_TO_KEYCODE( SDL_SCANCODE_GRAVE ): return KEY_BACKQUOTE;
	case SDL_SCANCODE_TO_KEYCODE( SDL_SCANCODE_DELETE ): return KEY_DELETE;
	default: return KEY_NONE;
	}
}

namespace vgui2
{
void InitKeyTranslationTable( void );
void InitVGUIToVKTranslationTable( void );
}

void vgui2::InitKeyTranslationTable( void )
{
	static bool bInitted;
	if ( bInitted )
		return;
	bInitted = true;
	memset( s_pVirtualKeyToVGUI, 0, sizeof( s_pVirtualKeyToVGUI ) );
	for ( int i = 0; i < sizeof( keyMap ) / sizeof( keyMap[0] ); ++i )
	{
		// i386 scaling by sizeof(KeyCode) discards the SDL scancode bit.
		s_pVirtualKeyToVGUI[keyMap[i].sdlKeyCode & ~SDLK_SCANCODE_MASK] = keyMap[i].vguiKeyCode;
	}
}

void vgui2::InitVGUIToVKTranslationTable( void )
{
	static bool bInitted;
	if ( bInitted )
		return;
	bInitted = true;
	memset( s_pVGUIToVirtualKey, 0, sizeof( s_pVGUIToVirtualKey ) );
	for ( int i = 0; i < sizeof( keyMap ) / sizeof( keyMap[0] ); ++i )
		s_pVGUIToVirtualKey[keyMap[i].vguiKeyCode] = keyMap[i].sdlKeyCode;
}

extern "C" vgui2::KeyCode KeyCode_VirtualKeyToVGUI( int keyCode )
{
	InitKeyTranslationTable();
	return SDLKeysymToKeyCode( keyCode );
}

int32 KeyCode_VGUIToVirtualKey( vgui2::KeyCode keyCode )
{
	InitVGUIToVKTranslationTable();
	if ( (unsigned int)keyCode >= 256 )
		return -1;
	return s_pVGUIToVirtualKey[keyCode];
}

bool IsKeyCode( int vk_code )
{
	return vk_code > 0 && vk_code < 256;
}

bool IsMouseCode( int vk_code )
{
	return false;
}

vgui2::MouseCode MouseCode_VirtualKeyToVGUI( int vk_code )
{
	return MOUSE_LAST;
}

int32 MouseCode_VGUIToVirtualKey( vgui2::MouseCode keyCode )
{
	return 0;
}
