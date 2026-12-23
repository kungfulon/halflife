#define HL_BSP_COLLISION_ONLY
#define HL_KEY_COMMANDS

#include "engine_common.h"
#include "../common/compiler.h"
#include "model.h"
#include "client.h"
#include "keys.h"
#include "client_api.h"
#include "vid.h"
#include "basetypes.h"
#include "screen.h"
#include "zone.h"
#include "cmd_internal.h"
#include "conprint.h"
#ifdef SW_ENGINE
void Sys_Error( char *error, ... );
void Sys_Printf( char *fmt, ... );
#else
#include "sys.h"
#endif
#include "cvar_internal.h"
#include "vgui_int.h"
#include "console.h"
#include "keydefs.h"
#include "dll_state.h"
#include "unicode_strtools_c.h"
#include <SDL2/SDL_keyboard.h>

int Q_UnicodeLength( const char *pUTF8 );
extern qboolean g_fUseDInput;

typedef struct
{
	char *name;
	int keynum;
} keyname_t;

extern int con_visrows;
extern int giActive;

int toggleconsole_key = 0;
char key_lines[32][256];
int key_linepos;
int shift_down = 0;
int edit_line = 0;
int history_line = 0;
keydest_t key_dest = key_game;
char *keybindings[256];
qboolean consolekeys[256];
qboolean menubound[256];
int keyshift[256];
int key_repeats[256];
qboolean keydown[256];
qboolean keyGameUIdown[256];
extern cvar_t con_shifttoggleconsole;

keyname_t keynames[94] = {
	{ "TAB", K_TAB },
	{ "ENTER", K_ENTER },
	{ "ESCAPE", K_ESCAPE },
	{ "SPACE", K_SPACE },
	{ "BACKSPACE", K_BACKSPACE },
	{ "UPARROW", K_UPARROW },
	{ "DOWNARROW", K_DOWNARROW },
	{ "LEFTARROW", K_LEFTARROW },
	{ "RIGHTARROW", K_RIGHTARROW },
	{ "ALT", K_ALT },
	{ "CTRL", K_CTRL },
	{ "SHIFT", K_SHIFT },
	{ "F1", K_F1 },
	{ "F2", K_F2 },
	{ "F3", K_F3 },
	{ "F4", K_F4 },
	{ "F5", K_F5 },
	{ "F6", K_F6 },
	{ "F7", K_F7 },
	{ "F8", K_F8 },
	{ "F9", K_F9 },
	{ "F10", K_F10 },
	{ "F11", K_F11 },
	{ "F12", K_F12 },
	{ "INS", K_INS },
	{ "DEL", K_DEL },
	{ "PGDN", K_PGDN },
	{ "PGUP", K_PGUP },
	{ "HOME", K_HOME },
	{ "END", K_END },
	{ "MOUSE1", K_MOUSE1 },
	{ "MOUSE2", K_MOUSE2 },
	{ "MOUSE3", K_MOUSE3 },
	{ "MOUSE4", K_MOUSE4 },
	{ "MOUSE5", K_MOUSE5 },
	{ "JOY1", K_JOY1 },
	{ "JOY2", K_JOY2 },
	{ "JOY3", K_JOY3 },
	{ "JOY4", K_JOY4 },
	{ "AUX1", K_AUX1 },
	{ "AUX2", K_AUX2 },
	{ "AUX3", K_AUX3 },
	{ "AUX4", K_AUX4 },
	{ "AUX5", K_AUX5 },
	{ "AUX6", K_AUX6 },
	{ "AUX7", K_AUX7 },
	{ "AUX8", K_AUX8 },
	{ "AUX9", K_AUX9 },
	{ "AUX10", K_AUX10 },
	{ "AUX11", K_AUX11 },
	{ "AUX12", K_AUX12 },
	{ "AUX13", K_AUX13 },
	{ "AUX14", K_AUX14 },
	{ "AUX15", K_AUX15 },
	{ "AUX16", K_AUX16 },
	{ "AUX17", K_AUX17 },
	{ "AUX18", K_AUX18 },
	{ "AUX19", K_AUX19 },
	{ "AUX20", K_AUX20 },
	{ "AUX21", K_AUX21 },
	{ "AUX22", K_AUX22 },
	{ "AUX23", K_AUX23 },
	{ "AUX24", K_AUX24 },
	{ "AUX25", K_AUX25 },
	{ "AUX26", K_AUX26 },
	{ "AUX27", K_AUX27 },
	{ "AUX28", K_AUX28 },
	{ "AUX29", K_AUX29 },
	{ "AUX30", K_AUX30 },
	{ "AUX31", K_AUX31 },
	{ "AUX32", K_AUX32 },
	{ "KP_HOME", K_KP_HOME },
	{ "KP_UPARROW", K_KP_UPARROW },
	{ "KP_PGUP", K_KP_PGUP },
	{ "KP_LEFTARROW", K_KP_LEFTARROW },
	{ "KP_5", K_KP_5 },
	{ "KP_RIGHTARROW", K_KP_RIGHTARROW },
	{ "KP_END", K_KP_END },
	{ "KP_DOWNARROW", K_KP_DOWNARROW },
	{ "KP_PGDN", K_KP_PGDN },
	{ "KP_ENTER", K_KP_ENTER },
	{ "KP_INS", K_KP_INS },
	{ "KP_DEL", K_KP_DEL },
	{ "KP_SLASH", K_KP_SLASH },
	{ "KP_MINUS", K_KP_MINUS },
	{ "KP_PLUS", K_KP_PLUS },
	{ "CAPSLOCK", K_CAPSLOCK },
	{ "MWHEELUP", K_MWHEELUP },
	{ "MWHEELDOWN", K_MWHEELDOWN },
	{ "PAUSE", K_PAUSE },
	{ "SEMICOLON", ';' },
	{ "KP_MUL", K_KP_MUL },
	{ "WIN", K_WIN },
	{ NULL, 0 }
};

qboolean CheckForCommand( void )
{
	char command[128];
	char *cmd, *s;
	int i;

	s = key_lines[edit_line] + 1;
	for ( i = 0; i < 127; i++ )
	{
		if ( s[i] <= ' ' )
			break;
		command[i] = s[i];
	}
	command[i] = 0;
	cmd = Cmd_CompleteCommand( command, shift_down ? -1 : 1 );
	if ( !cmd || Q_strcmp( cmd, command ) )
		cmd = Cvar_CompleteVariable( command, shift_down ? -1 : 1 );
	if ( !cmd || Q_strcmp( cmd, command ) )
		return false;
	return true;
}

void CompleteCommand( void )
{
	char *cmd, *s;

	s = key_lines[edit_line] + 1;
	if ( *s == '\\' || *s == '/' )
		s++;
	cmd = Cmd_CompleteCommand( s, shift_down ? -1 : 1 );
	if ( !cmd )
		cmd = Cvar_CompleteVariable( s, shift_down ? -1 : 1 );
	if ( cmd )
	{
		key_lines[edit_line][1] = '/';
		snprintf( key_lines[edit_line] + 2, sizeof( key_lines[0] ) - 2, "%s", cmd );
		key_linepos = Q_strlen( cmd ) + 2;
		key_lines[edit_line][key_linepos] = ' ';
		key_linepos++;
		key_lines[edit_line][key_linepos] = 0;
	}
}

void Key_UpLine( void )
{
	do
	{
		history_line = ( history_line - 1 ) & 31;
	}
	while ( history_line != edit_line && !key_lines[history_line][1] );

	if ( history_line == edit_line )
		history_line = ( history_line + 1 ) & 31;
	snprintf( key_lines[edit_line], sizeof( key_lines[0] ), "%s", key_lines[history_line] );
	key_linepos = Q_strlen( key_lines[edit_line] );
}

void Key_Console( int key )
{
	// Both renderers return immediately. The editor below is inferred from
	// the history helpers, console key list and unused scrolling references.
	// Keep it inactive. The original discarded its command and editing logic.
	return;

	if ( key == K_ENTER || key == K_KP_ENTER )
	{
		key_lines[edit_line][key_linepos] = 0;
		if ( key_lines[edit_line][1] == '/' || key_lines[edit_line][1] == '\\' )
			Cbuf_AddText( key_lines[edit_line] + 2 );
		else
			Cbuf_AddText( key_lines[edit_line] + 1 );
		Cbuf_AddText( "\n" );
		Con_Printf( "%s\n", key_lines[edit_line] );
		edit_line = ( edit_line + 1 ) & 31;
		history_line = edit_line;
		key_lines[edit_line][0] = ']';
		key_lines[edit_line][1] = 0;
		key_linepos = 1;
		return;
	}

	if ( key == K_TAB )
	{
		CompleteCommand();
		return;
	}

	if ( key == K_BACKSPACE || key == K_LEFTARROW || key == K_KP_LEFTARROW )
	{
		if ( key_linepos > 1 )
			key_lines[edit_line][--key_linepos] = 0;
		return;
	}

	if ( key == K_RIGHTARROW || key == K_KP_RIGHTARROW )
	{
		if ( key_lines[edit_line][key_linepos] )
			key_linepos++;
		return;
	}

	if ( key == K_UPARROW || key == K_KP_UPARROW )
	{
		Key_UpLine();
		return;
	}

	if ( key == K_DOWNARROW || key == K_KP_DOWNARROW )
	{
		if ( history_line == edit_line )
			return;
		history_line = ( history_line + 1 ) & 31;

		if ( history_line == edit_line )
		{
			key_linepos = 1;
			key_lines[edit_line][1] = 0;
		}
		else
		{
			snprintf( key_lines[edit_line], sizeof( key_lines[0] ), "%s", key_lines[history_line] );
			key_linepos = Q_strlen( key_lines[edit_line] );
		}
		return;
	}

	if ( key == K_PGUP || key == K_KP_PGUP )
	{
		con_backscroll += keydown[K_CTRL] ? con_visrows : 2;
		if ( con_backscroll > con_totallines - (int)vid.height / 8 )
			con_backscroll = con_totallines - (int)vid.height / 8;
		return;
	}

	if ( key == K_PGDN || key == K_KP_PGDN )
	{
		con_backscroll -= keydown[K_CTRL] ? con_visrows : 2;
		if ( con_backscroll < 0 )
			con_backscroll = 0;
		return;
	}

	if ( key == K_HOME || key == K_KP_HOME )
	{
		con_backscroll = con_totallines - con_visrows;
		return;
	}

	if ( key == K_END || key == K_KP_END )
	{
		con_backscroll = 0;
		return;
	}

	if ( key < 32 || key > 126 )
		return;
	if ( key_linepos < (int)sizeof( key_lines[0] ) - 1 )
	{
		key_lines[edit_line][key_linepos++] = key;
		key_lines[edit_line][key_linepos] = 0;
	}
}

char chat_buffer[120];
char message_type[32] = "say";
qboolean message_type_is_privileged = true;
int chat_bufferlen = 0;

void Cbuf_ReplaceSemiColons( void )
{
	char *temp = chat_buffer;
	while ( temp && *temp )
	{
		if ( *temp == ';' )
			*temp = ',';
		temp++;
	}
}

SDL_Keycode GetSDLKeycodeFromEngineKey( int iKey )
{
	SDL_Scancode scancode = SDL_SCANCODE_UNKNOWN;

	switch ( iKey )
	{
	case K_TAB: scancode = SDL_SCANCODE_TAB; break;
	case K_ENTER: scancode = SDL_SCANCODE_RETURN; break;
	case K_ESCAPE: scancode = SDL_SCANCODE_ESCAPE; break;
	case K_SPACE: scancode = SDL_SCANCODE_SPACE; break;
	case '\'': scancode = SDL_SCANCODE_APOSTROPHE; break;
	case ',': scancode = SDL_SCANCODE_COMMA; break;
	case '-': scancode = SDL_SCANCODE_MINUS; break;
	case '.': scancode = SDL_SCANCODE_PERIOD; break;
	case '/': scancode = SDL_SCANCODE_SLASH; break;
	case '0': scancode = SDL_SCANCODE_0; break;
	case '1': scancode = SDL_SCANCODE_1; break;
	case '2': scancode = SDL_SCANCODE_2; break;
	case '3': scancode = SDL_SCANCODE_3; break;
	case '4': scancode = SDL_SCANCODE_4; break;
	case '5': scancode = SDL_SCANCODE_5; break;
	case '6': scancode = SDL_SCANCODE_6; break;
	case '7': scancode = SDL_SCANCODE_7; break;
	case '8': scancode = SDL_SCANCODE_8; break;
	case '9': scancode = SDL_SCANCODE_9; break;
	case ';': scancode = SDL_SCANCODE_SEMICOLON; break;
	case '=': scancode = SDL_SCANCODE_EQUALS; break;
	case '[': scancode = SDL_SCANCODE_LEFTBRACKET; break;
	case '\\': scancode = SDL_SCANCODE_BACKSLASH; break;
	case ']': scancode = SDL_SCANCODE_RIGHTBRACKET; break;
	case '`': scancode = SDL_SCANCODE_GRAVE; break;
	case 'a': scancode = SDL_SCANCODE_A; break;
	case 'b': scancode = SDL_SCANCODE_B; break;
	case 'c': scancode = SDL_SCANCODE_C; break;
	case 'd': scancode = SDL_SCANCODE_D; break;
	case 'e': scancode = SDL_SCANCODE_E; break;
	case 'f': scancode = SDL_SCANCODE_F; break;
	case 'g': scancode = SDL_SCANCODE_G; break;
	case 'h': scancode = SDL_SCANCODE_H; break;
	case 'i': scancode = SDL_SCANCODE_I; break;
	case 'j': scancode = SDL_SCANCODE_J; break;
	case 'k': scancode = SDL_SCANCODE_K; break;
	case 'l': scancode = SDL_SCANCODE_L; break;
	case 'm': scancode = SDL_SCANCODE_M; break;
	case 'n': scancode = SDL_SCANCODE_N; break;
	case 'o': scancode = SDL_SCANCODE_O; break;
	case 'p': scancode = SDL_SCANCODE_P; break;
	case 'q': scancode = SDL_SCANCODE_Q; break;
	case 'r': scancode = SDL_SCANCODE_R; break;
	case 's': scancode = SDL_SCANCODE_S; break;
	case 't': scancode = SDL_SCANCODE_T; break;
	case 'u': scancode = SDL_SCANCODE_U; break;
	case 'v': scancode = SDL_SCANCODE_V; break;
	case 'w': scancode = SDL_SCANCODE_W; break;
	case 'x': scancode = SDL_SCANCODE_X; break;
	case 'y': scancode = SDL_SCANCODE_Y; break;
	case 'z': scancode = SDL_SCANCODE_Z; break;
	case K_BACKSPACE: scancode = SDL_SCANCODE_BACKSPACE; break;
	case K_UPARROW: scancode = SDL_SCANCODE_UP; break;
	case K_DOWNARROW: scancode = SDL_SCANCODE_DOWN; break;
	case K_LEFTARROW: scancode = SDL_SCANCODE_LEFT; break;
	case K_RIGHTARROW: scancode = SDL_SCANCODE_RIGHT; break;
	case K_ALT: scancode = SDL_SCANCODE_LALT; break;
	case K_CTRL: scancode = SDL_SCANCODE_LCTRL; break;
	case K_SHIFT: scancode = SDL_SCANCODE_LSHIFT; break;
	case K_F1: scancode = SDL_SCANCODE_F1; break;
	case K_F2: scancode = SDL_SCANCODE_F2; break;
	case K_F3: scancode = SDL_SCANCODE_F3; break;
	case K_F4: scancode = SDL_SCANCODE_F4; break;
	case K_F5: scancode = SDL_SCANCODE_F5; break;
	case K_F6: scancode = SDL_SCANCODE_F6; break;
	case K_F7: scancode = SDL_SCANCODE_F7; break;
	case K_F8: scancode = SDL_SCANCODE_F8; break;
	case K_F9: scancode = SDL_SCANCODE_F9; break;
	case K_F10: scancode = SDL_SCANCODE_F10; break;
	case K_F11: scancode = SDL_SCANCODE_F11; break;
	case K_F12: scancode = SDL_SCANCODE_F12; break;
	case K_INS: scancode = SDL_SCANCODE_INSERT; break;
	case K_DEL: scancode = SDL_SCANCODE_DELETE; break;
	case K_PGDN: scancode = SDL_SCANCODE_PAGEDOWN; break;
	case K_PGUP: scancode = SDL_SCANCODE_PAGEUP; break;
	case K_HOME: scancode = SDL_SCANCODE_HOME; break;
	case K_END: scancode = SDL_SCANCODE_END; break;
	case K_KP_HOME: scancode = SDL_SCANCODE_KP_7; break;
	case K_KP_UPARROW: scancode = SDL_SCANCODE_KP_8; break;
	case K_KP_PGUP: scancode = SDL_SCANCODE_KP_9; break;
	case K_KP_LEFTARROW: scancode = SDL_SCANCODE_KP_4; break;
	case K_KP_5: scancode = SDL_SCANCODE_KP_5; break;
	case K_KP_RIGHTARROW: scancode = SDL_SCANCODE_KP_6; break;
	case K_KP_END: scancode = SDL_SCANCODE_KP_1; break;
	case K_KP_DOWNARROW: scancode = SDL_SCANCODE_KP_2; break;
	case K_KP_PGDN: scancode = SDL_SCANCODE_KP_3; break;
	case K_KP_ENTER: scancode = SDL_SCANCODE_KP_ENTER; break;
	case K_KP_INS: scancode = SDL_SCANCODE_KP_0; break;
	case K_KP_DEL: scancode = SDL_SCANCODE_KP_PERIOD; break;
	case K_KP_SLASH: scancode = SDL_SCANCODE_KP_DIVIDE; break;
	case K_KP_MINUS: scancode = SDL_SCANCODE_KP_MINUS; break;
	case K_KP_PLUS: scancode = SDL_SCANCODE_KP_PLUS; break;
	case K_CAPSLOCK: scancode = SDL_SCANCODE_CAPSLOCK; break;
	case K_KP_MUL: scancode = SDL_SCANCODE_KP_MULTIPLY; break;
	case K_WIN: scancode = SDL_SCANCODE_LGUI; break;
	case K_PAUSE: scancode = SDL_SCANCODE_PAUSE; break;
	}
	return SDL_GetKeyFromScancode( scancode );
}

void Key_Message( int key )
{
	qboolean bResetMessage = false;

	if ( key == K_ENTER || key == K_KP_ENTER )
	{
		void (*pfnAddText)( char * );
		Cbuf_ReplaceSemiColons();
		pfnAddText = message_type_is_privileged ? Cbuf_AddText : Cbuf_AddFilteredText;
		pfnAddText( message_type );
		pfnAddText( " \"" );
		pfnAddText( chat_buffer );
		pfnAddText( "\"\n" );
		bResetMessage = true;
	}
	else if ( key == K_ESCAPE )
		bResetMessage = true;
	else if ( key == K_BACKSPACE && chat_bufferlen )
	{
		char *pTruncPoint;
		int nStrLen = Q_UnicodeLength( chat_buffer );
		pTruncPoint = Q_UnicodeAdvance( chat_buffer, nStrLen - 1 );
		if ( pTruncPoint )
			*pTruncPoint = 0;
		if ( !Q_UnicodeValidate( chat_buffer ) )
			chat_buffer[0] = 0;
		chat_bufferlen = strlen( chat_buffer );
	}

	if ( bResetMessage )
	{
		key_dest = key_game;
		chat_bufferlen = 0;
		chat_buffer[0] = 0;
		Q_strcpy( message_type, "say" );
		message_type_is_privileged = true;
	}
}

int Key_StringToKeynum( char *str )
{
	keyname_t *kn;

	if ( !str || !str[0] )
		return -1;
	if ( !str[1] )
		return str[0];
	for ( kn = keynames; kn->name; kn++ )
	{
		if ( !Q_strcasecmp( str, kn->name ) )
			return kn->keynum;
	}
	return -1;
}

char *Key_KeynumToString( int keynum )
{
	keyname_t *kn;
	static char tinystr[2];

	if ( keynum == -1 )
		return "<KEY NOT FOUND>";
	if ( keynum > 32 && keynum < 127 )
	{
		tinystr[0] = keynum;
		tinystr[1] = 0;
		return tinystr;
	}
	for ( kn = keynames; kn->name; kn++ )
	{
		if ( keynum == kn->keynum )
			return kn->name;
	}
	return "<UNKNOWN KEYNUM>";
}

void Key_SetBinding( int keynum, char *binding )
{
	char *newbinding;
	int l;

	if ( keynum == -1 || keynum > 255 || !binding )
		return;
	if ( keybindings[keynum] )
	{
		if ( !Q_strcmp( keybindings[keynum], binding ) )
			return;
		Z_Free( keybindings[keynum] );
		keybindings[keynum] = NULL;
	}
	l = Q_strlen( binding );
	newbinding = Z_Malloc( l + 1 );
	Q_strcpy( newbinding, binding );
	newbinding[l] = 0;
	keybindings[keynum] = newbinding;
	if ( !stricmp( binding, "toggleconsole" ) )
		toggleconsole_key = keynum;
}

void Key_Unbind_f( void )
{
	int b;

	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "unbind <key> : remove commands from a key\n" );
		return;
	}
	b = Key_StringToKeynum( Cmd_Argv( 1 ) );
	if ( b == -1 )
	{
		Con_Printf( "\"%s\" isn't a valid key\n", Cmd_Argv( 1 ) );
		return;
	}
	if ( b == K_ESCAPE )
	{
		Con_Printf( "Can't unbind ESCAPE key\n" );
		return;
	}
	Key_SetBinding( b, "" );
}

void Key_Unbindall_f( void )
{
	int i;
	for ( i = 0; i < 256; i++ )
	{
		if ( keybindings[i] && i != K_ESCAPE )
			Key_SetBinding( i, "" );
	}
	Key_SetBinding( '~', "toggleconsole" );
	Key_SetBinding( '`', "toggleconsole" );
	Key_SetBinding( K_ESCAPE, "cancelselect" );
}

void VGuiWrap2_HideGameUI( void );

void Key_Escape_f( void )
{
	if ( giSubState & 0x10 )
	{
		extern int giStateInfo;
		Cbuf_AddText( "disconnect\n" );
		giActive = DLL_PAUSED;
		giStateInfo = 2;
		giSubState = ENG_NORMAL;
		Cbuf_Execute();
		return;
	}
	switch ( key_dest )
	{
	case key_message:
		Key_Message( K_ESCAPE );
		break;
	case key_game:
		VGuiWrap2_HideGameUI();
		giActive = DLL_PAUSED;
		break;
	default:
		Sys_Error( "Bad key_dest" );
	}
}

void Key_Bind_f( void )
{
	int i, c, b;
	char cmd[1024];

	c = Cmd_Argc();
	if ( c != 2 && c != 3 )
	{
		Con_Printf( "bind <key> [command] : attach a command to a key\n" );
		return;
	}
	b = Key_StringToKeynum( Cmd_Argv( 1 ) );
	if ( b < 0 || b > 255 )
	{
		Con_Printf( "\"%s\" isn't a valid key\n", Cmd_Argv( 1 ) );
		return;
	}
	if ( c == 2 )
	{
		if ( keybindings[b] )
			Con_Printf( "\"%s\" = \"%s\"\n", Cmd_Argv( 1 ), keybindings[b] );
		else
			Con_Printf( "\"%s\" is not bound\n", Cmd_Argv( 1 ) );
		return;
	}
	if ( b == K_ESCAPE )
		Q_strcpy( cmd, "cancelselect" );
	else
	{
		cmd[0] = 0;
		for ( i = 2; i < c; i++ )
			strncat( cmd, Cmd_Argv( i ), sizeof( cmd ) - 1 );
	}
	Key_SetBinding( b, cmd );
}

int Key_CountBindings( void )
{
	int i, c;
	for ( i = 0, c = 0; i < 256; i++ )
	{
		if ( keybindings[i] && keybindings[i][0] )
			c++;
	}
	return c;
}

void Key_WriteBindings( FileHandle_t f )
{
	int i;
	for ( i = 0; i < 256; i++ )
	{
		if ( keybindings[i] && keybindings[i][0] )
			FS_FPrintf( f, "bind \"%s\" \"%s\"\n", Key_KeynumToString( i ), keybindings[i] );
	}
}

const char *Key_NameForBinding( const char *pBinding )
{
	int i;

	g_engdstAddrs.Key_LookupBinding( &pBinding );
	for ( i = 0; i < 256; i++ )
	{
		if ( !keybindings[i] || !keybindings[i][0] )
			continue;
		if ( keybindings[i][0] == '+' )
		{
			if ( !Q_strncasecmp( keybindings[i] + 1, pBinding, Q_strlen( pBinding ) ) )
				return Key_KeynumToString( i );
		}
		else if ( !Q_strncasecmp( keybindings[i], pBinding, Q_strlen( pBinding ) ) )
			return Key_KeynumToString( i );
	}
	return NULL;
}

void Key_Init( void )
{
	int i;

	for ( i = 0; i < 32; i++ )
	{
		key_lines[i][0] = ']';
		key_lines[i][1] = 0;
	}
	key_linepos = 1;

	for ( i = 32; i < 128; i++ )
		consolekeys[i] = true;
	consolekeys[K_ENTER] = true;
	consolekeys[K_KP_ENTER] = true;
	consolekeys[K_TAB] = true;
	consolekeys[K_LEFTARROW] = true;
	consolekeys[K_KP_LEFTARROW] = true;
	consolekeys[K_RIGHTARROW] = true;
	consolekeys[K_KP_RIGHTARROW] = true;
	consolekeys[K_UPARROW] = true;
	consolekeys[K_KP_UPARROW] = true;
	consolekeys[K_DOWNARROW] = true;
	consolekeys[K_KP_DOWNARROW] = true;
	consolekeys[K_BACKSPACE] = true;
	consolekeys[K_PGUP] = true;
	consolekeys[K_KP_PGUP] = true;
	consolekeys[K_PGDN] = true;
	consolekeys[K_KP_PGDN] = true;
	consolekeys[K_HOME] = true;
	consolekeys[K_KP_HOME] = true;
	consolekeys[K_END] = true;
	consolekeys[K_KP_END] = true;
	consolekeys[K_SHIFT] = true;
	consolekeys[K_ALT] = true;
	consolekeys[K_SPACE] = true;
	consolekeys[K_CTRL] = true;
	consolekeys[K_KP_SLASH] = true;
	consolekeys[K_KP_PLUS] = true;
	consolekeys[K_KP_MINUS] = true;
	consolekeys[K_KP_5] = true;
	consolekeys[K_KP_MUL] = true;
	consolekeys[K_WIN] = false;
	consolekeys['`'] = false;
	consolekeys['~'] = false;

	for ( i = 0; i < 256; i++ )
		keyshift[i] = i;
	for ( i = 'a'; i <= 'z'; i++ )
		keyshift[i] = i - 'a' + 'A';
	keyshift['1'] = '!';
	keyshift['2'] = '@';
	keyshift['3'] = '#';
	keyshift['4'] = '$';
	keyshift['5'] = '%';
	keyshift['6'] = '^';
	keyshift['7'] = '&';
	keyshift['8'] = '*';
	keyshift['9'] = '(';
	keyshift['0'] = ')';
	keyshift['-'] = '_';
	keyshift['='] = '+';
	keyshift[','] = '<';
	keyshift['.'] = '>';
	keyshift['/'] = '?';
	keyshift[';'] = ':';
	keyshift['\''] = '"';
	keyshift['['] = '{';
	keyshift[']'] = '}';
	keyshift['`'] = '~';
	keyshift['\\'] = '|';

	menubound[K_ESCAPE] = true;
	for ( i = 0; i < 12; i++ )
		menubound[K_F1 + i] = true;

	Cmd_AddCommandWithFlags( "bind", Key_Bind_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommandWithFlags( "unbind", Key_Unbind_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommandWithFlags( "unbindall", Key_Unbindall_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommand( "escape", Key_Escape_f );
}

void Key_EventStub( int key, qboolean down )
{
	if ( !g_fUseDInput )
		Key_Event( key, down );
}

void Key_Event( int key, qboolean down )
{
	char *kb, cmd[1024];

	if ( key > 255 )
		return;
	g_engdstAddrs.Key_Event( &key, (int *)&down );
	keydown[key] = down;
	if ( keydown[K_CTRL] && keydown[K_ALT] && keydown[K_DEL] )
		Sys_Error( "ctrl-alt-del pressed" );

	if ( ( ( key_dest == key_game && !down && keyGameUIdown[key] ) ||
		( down && key_dest == key_game ) ) &&
		!ClientDLL_Key_Event( down != 0, key, keybindings[key] ) )
	{
		if ( !key_repeats[key] )
		{
			if ( down )
				keyGameUIdown[key] = true;
		}
		if ( !down )
		{
			key_repeats[key] = 0;
			keyGameUIdown[key] = false;
		}
		return;
	}

	if ( !down )
	{
		key_repeats[key] = 0;
		keyGameUIdown[key] = false;
	}
	else
	{
		key_repeats[key]++;
		if ( key != K_BACKSPACE && key != K_PAUSE &&
			key != K_PGUP && key != K_PGDN && key != K_KP_PGUP && key != K_KP_PGDN &&
			key_repeats[key] > 1 )
			return;
		if ( key >= 200 && !keybindings[key] )
			Con_Printf( "%s is unbound.\n", Key_KeynumToString( key ) );
	}
	if ( key == K_SHIFT )
		shift_down = down;
	if ( !down )
	{
		kb = keybindings[key];
		if ( kb && kb[0] == '+' )
		{
			snprintf( cmd, sizeof( cmd ), "-%s %i\n", kb + 1, key );
			Cbuf_AddText( cmd );
		}
		if ( keyshift[key] != key )
		{
			kb = keybindings[keyshift[key]];
			if ( kb && kb[0] == '+' )
			{
				snprintf( cmd, sizeof( cmd ), "-%s %i\n", kb + 1, key );
				Cbuf_AddText( cmd );
			}
		}
		return;
	}

	if ( ( giSubState & 0x10 ) && key != K_ESCAPE )
		return;
	// The prediction is inferred. Scout places the demo toggle before
	// the fallback for an unknown key without repeating the Escape test.
	if ( HLSDK_UNLIKELY( ( key == K_ESCAPE ) & ( key_dest == key_game ) ) )
	{
		if ( VGui_GameUIKeyPressed() )
			return;
	}
	if ( cls.demoplayback && !cls.spectator && down && consolekeys[key] && key_dest == key_game )
	{
		Con_ToggleConsole_f();
		return;
	}

	if ( ( key_dest == key_menu && menubound[key] ) ||
		( key_dest == key_game && ( !con_forcedup || !consolekeys[key] ) ) )
	{
		kb = keybindings[key];
		if ( !kb )
			return;
		if ( kb[0] == '+' )
		{
			snprintf( cmd, sizeof( cmd ), "%s %i\n", kb, key );
			Cbuf_AddText( cmd );
		}
		else
		{
			if ( !strnicmp( kb, "toggleconsole", 4 ) && keydown[K_SHIFT] && !con_shifttoggleconsole.value )
				return;
			Cbuf_AddText( kb );
			Cbuf_AddText( "\n" );
		}
		return;
	}
	if ( !down )
		return;
	if ( shift_down )
		key = keyshift[key];
	switch ( key_dest )
	{
	case key_message: Key_Message( key ); break;
	case key_game: Key_Console( key ); break;
	default: Sys_Error( "Bad key_dest" );
	}
}

void Key_ClearStates( void )
{
	int i;

	for ( i = 0; i < 256; i++ )
	{
		keydown[i] = false;
		keyGameUIdown[i] = false;
		key_repeats[i] = 0;
	}
}

const char *Key_BindingForKey( int keynum )
{
	if ( keynum < 0 || keynum > 255 )
		return NULL;
	return keybindings[keynum];
}

void Key_Shutdown( void )
{
	int i;
	for ( i = 0; i < 256; i++ )
		keybindings[i] = NULL;
}
