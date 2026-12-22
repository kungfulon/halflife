#include "OptionsSubKeyboard.h"
#include "vcontrolslistpanel.h"
#include "EngineInterface.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/QueryBox.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISystem.h"
#include "IKeyValues.h"
#include "vgui/KeyValues.h"
#include "vgui/Cursor.h"
#include "UtlBuffer.h"
#include "FileSystem.h"
#include "../external/SDL2/SDL_keyboard.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>

using namespace vgui2;

static char token[1024];

SDL_Keycode GetSDLKeycodeFromEngineKey( int iKey )
{
	SDL_Scancode scancode = SDL_SCANCODE_UNKNOWN;
	switch ( iKey )
	{
	case 9: scancode = SDL_SCANCODE_TAB; break;
	case 13: scancode = SDL_SCANCODE_RETURN; break;
	case 27: scancode = SDL_SCANCODE_ESCAPE; break;
	case 32: scancode = SDL_SCANCODE_SPACE; break;
	case 39: scancode = SDL_SCANCODE_APOSTROPHE; break;
	case 44: scancode = SDL_SCANCODE_COMMA; break;
	case 45: scancode = SDL_SCANCODE_MINUS; break;
	case 46: scancode = SDL_SCANCODE_PERIOD; break;
	case 47: scancode = SDL_SCANCODE_SLASH; break;
	case 48: scancode = SDL_SCANCODE_0; break;
	case 49: scancode = SDL_SCANCODE_1; break;
	case 50: scancode = SDL_SCANCODE_2; break;
	case 51: scancode = SDL_SCANCODE_3; break;
	case 52: scancode = SDL_SCANCODE_4; break;
	case 53: scancode = SDL_SCANCODE_5; break;
	case 54: scancode = SDL_SCANCODE_6; break;
	case 55: scancode = SDL_SCANCODE_7; break;
	case 56: scancode = SDL_SCANCODE_8; break;
	case 57: scancode = SDL_SCANCODE_9; break;
	case 59: scancode = SDL_SCANCODE_SEMICOLON; break;
	case 61: scancode = SDL_SCANCODE_EQUALS; break;
	case 91: scancode = SDL_SCANCODE_LEFTBRACKET; break;
	case 92: scancode = SDL_SCANCODE_BACKSLASH; break;
	case 93: scancode = SDL_SCANCODE_RIGHTBRACKET; break;
	case 96: scancode = SDL_SCANCODE_GRAVE; break;
	case 97: scancode = SDL_SCANCODE_A; break;
	case 98: scancode = SDL_SCANCODE_B; break;
	case 99: scancode = SDL_SCANCODE_C; break;
	case 100: scancode = SDL_SCANCODE_D; break;
	case 101: scancode = SDL_SCANCODE_E; break;
	case 102: scancode = SDL_SCANCODE_F; break;
	case 103: scancode = SDL_SCANCODE_G; break;
	case 104: scancode = SDL_SCANCODE_H; break;
	case 105: scancode = SDL_SCANCODE_I; break;
	case 106: scancode = SDL_SCANCODE_J; break;
	case 107: scancode = SDL_SCANCODE_K; break;
	case 108: scancode = SDL_SCANCODE_L; break;
	case 109: scancode = SDL_SCANCODE_M; break;
	case 110: scancode = SDL_SCANCODE_N; break;
	case 111: scancode = SDL_SCANCODE_O; break;
	case 112: scancode = SDL_SCANCODE_P; break;
	case 113: scancode = SDL_SCANCODE_Q; break;
	case 114: scancode = SDL_SCANCODE_R; break;
	case 115: scancode = SDL_SCANCODE_S; break;
	case 116: scancode = SDL_SCANCODE_T; break;
	case 117: scancode = SDL_SCANCODE_U; break;
	case 118: scancode = SDL_SCANCODE_V; break;
	case 119: scancode = SDL_SCANCODE_W; break;
	case 120: scancode = SDL_SCANCODE_X; break;
	case 121: scancode = SDL_SCANCODE_Y; break;
	case 122: scancode = SDL_SCANCODE_Z; break;
	case 127: scancode = SDL_SCANCODE_BACKSPACE; break;
	case 128: scancode = SDL_SCANCODE_UP; break;
	case 129: scancode = SDL_SCANCODE_DOWN; break;
	case 130: scancode = SDL_SCANCODE_LEFT; break;
	case 131: scancode = SDL_SCANCODE_RIGHT; break;
	case 132: scancode = SDL_SCANCODE_LALT; break;
	case 133: scancode = SDL_SCANCODE_LCTRL; break;
	case 134: scancode = SDL_SCANCODE_LSHIFT; break;
	case 135: scancode = SDL_SCANCODE_F1; break;
	case 136: scancode = SDL_SCANCODE_F2; break;
	case 137: scancode = SDL_SCANCODE_F3; break;
	case 138: scancode = SDL_SCANCODE_F4; break;
	case 139: scancode = SDL_SCANCODE_F5; break;
	case 140: scancode = SDL_SCANCODE_F6; break;
	case 141: scancode = SDL_SCANCODE_F7; break;
	case 142: scancode = SDL_SCANCODE_F8; break;
	case 143: scancode = SDL_SCANCODE_F9; break;
	case 144: scancode = SDL_SCANCODE_F10; break;
	case 145: scancode = SDL_SCANCODE_F11; break;
	case 146: scancode = SDL_SCANCODE_F12; break;
	case 147: scancode = SDL_SCANCODE_INSERT; break;
	case 148: scancode = SDL_SCANCODE_DELETE; break;
	case 149: scancode = SDL_SCANCODE_PAGEDOWN; break;
	case 150: scancode = SDL_SCANCODE_PAGEUP; break;
	case 151: scancode = SDL_SCANCODE_HOME; break;
	case 152: scancode = SDL_SCANCODE_END; break;
	case 160: scancode = SDL_SCANCODE_KP_7; break;
	case 161: scancode = SDL_SCANCODE_KP_8; break;
	case 162: scancode = SDL_SCANCODE_KP_9; break;
	case 163: scancode = SDL_SCANCODE_KP_4; break;
	case 164: scancode = SDL_SCANCODE_KP_5; break;
	case 165: scancode = SDL_SCANCODE_KP_6; break;
	case 166: scancode = SDL_SCANCODE_KP_1; break;
	case 167: scancode = SDL_SCANCODE_KP_2; break;
	case 168: scancode = SDL_SCANCODE_KP_3; break;
	case 169: scancode = SDL_SCANCODE_KP_ENTER; break;
	case 170: scancode = SDL_SCANCODE_KP_0; break;
	case 171: scancode = SDL_SCANCODE_KP_PERIOD; break;
	case 172: scancode = SDL_SCANCODE_KP_DIVIDE; break;
	case 173: scancode = SDL_SCANCODE_KP_MINUS; break;
	case 174: scancode = SDL_SCANCODE_KP_PLUS; break;
	case 175: scancode = SDL_SCANCODE_CAPSLOCK; break;
	case 176: scancode = SDL_SCANCODE_KP_MULTIPLY; break;
	case 177: scancode = SDL_SCANCODE_LGUI; break;
	case 255: scancode = SDL_SCANCODE_PAUSE; break;
	}
	return SDL_GetKeyFromScancode( scancode );
}

static int SDLKeysymToKeyCode( SDL_Scancode keysym )
{
	switch ( keysym )
	{
		case SDL_SCANCODE_A: return 97;
		case SDL_SCANCODE_B: return 98;
		case SDL_SCANCODE_C: return 99;
		case SDL_SCANCODE_D: return 100;
		case SDL_SCANCODE_E: return 101;
		case SDL_SCANCODE_F: return 102;
		case SDL_SCANCODE_G: return 103;
		case SDL_SCANCODE_H: return 104;
		case SDL_SCANCODE_I: return 105;
		case SDL_SCANCODE_J: return 106;
		case SDL_SCANCODE_K: return 107;
		case SDL_SCANCODE_L: return 108;
		case SDL_SCANCODE_M: return 109;
		case SDL_SCANCODE_N: return 110;
		case SDL_SCANCODE_O: return 111;
		case SDL_SCANCODE_P: return 112;
		case SDL_SCANCODE_Q: return 113;
		case SDL_SCANCODE_R: return 114;
		case SDL_SCANCODE_S: return 115;
		case SDL_SCANCODE_T: return 116;
		case SDL_SCANCODE_U: return 117;
		case SDL_SCANCODE_V: return 118;
		case SDL_SCANCODE_W: return 119;
		case SDL_SCANCODE_X: return 120;
		case SDL_SCANCODE_Y: return 121;
		case SDL_SCANCODE_Z: return 122;
		case SDL_SCANCODE_1: return 49;
		case SDL_SCANCODE_2: return 50;
		case SDL_SCANCODE_3: return 51;
		case SDL_SCANCODE_4: return 52;
		case SDL_SCANCODE_5: return 53;
		case SDL_SCANCODE_6: return 54;
		case SDL_SCANCODE_7: return 55;
		case SDL_SCANCODE_8: return 56;
		case SDL_SCANCODE_9: return 57;
		case SDL_SCANCODE_0: return 48;
		case SDL_SCANCODE_RETURN: return 13;
		case SDL_SCANCODE_ESCAPE: return 27;
		case SDL_SCANCODE_BACKSPACE: return 127;
		case SDL_SCANCODE_TAB: return 9;
		case SDL_SCANCODE_SPACE: return 32;
		case SDL_SCANCODE_MINUS: return 45;
		case SDL_SCANCODE_EQUALS: return 61;
		case SDL_SCANCODE_LEFTBRACKET: return 91;
		case SDL_SCANCODE_RIGHTBRACKET: return 93;
		case SDL_SCANCODE_BACKSLASH: return 92;
		case SDL_SCANCODE_SEMICOLON: return 59;
		case SDL_SCANCODE_APOSTROPHE: return 39;
		case SDL_SCANCODE_GRAVE: return 96;
		case SDL_SCANCODE_COMMA: return 44;
		case SDL_SCANCODE_PERIOD: return 46;
		case SDL_SCANCODE_SLASH: return 47;
		case SDL_SCANCODE_CAPSLOCK: return 175;
		case SDL_SCANCODE_F1: return 135;
		case SDL_SCANCODE_F2: return 136;
		case SDL_SCANCODE_F3: return 137;
		case SDL_SCANCODE_F4: return 138;
		case SDL_SCANCODE_F5: return 139;
		case SDL_SCANCODE_F6: return 140;
		case SDL_SCANCODE_F7: return 141;
		case SDL_SCANCODE_F8: return 142;
		case SDL_SCANCODE_F9: return 143;
		case SDL_SCANCODE_F10: return 144;
		case SDL_SCANCODE_F11: return 145;
		case SDL_SCANCODE_F12: return 146;
		case SDL_SCANCODE_PAUSE: return 255;
		case SDL_SCANCODE_INSERT: return 147;
		case SDL_SCANCODE_HOME: return 151;
		case SDL_SCANCODE_PAGEUP: return 150;
		case SDL_SCANCODE_DELETE: return 148;
		case SDL_SCANCODE_END: return 152;
		case SDL_SCANCODE_PAGEDOWN: return 149;
		case SDL_SCANCODE_RIGHT: return 131;
		case SDL_SCANCODE_LEFT: return 130;
		case SDL_SCANCODE_DOWN: return 129;
		case SDL_SCANCODE_UP: return 128;
		case SDL_SCANCODE_KP_DIVIDE: return 172;
		case SDL_SCANCODE_KP_MULTIPLY: return 176;
		case SDL_SCANCODE_KP_MINUS: return 173;
		case SDL_SCANCODE_KP_PLUS: return 174;
		case SDL_SCANCODE_KP_ENTER: return 169;
		case SDL_SCANCODE_KP_1: return 166;
		case SDL_SCANCODE_KP_2: return 167;
		case SDL_SCANCODE_KP_3: return 168;
		case SDL_SCANCODE_KP_4: return 163;
		case SDL_SCANCODE_KP_5: return 164;
		case SDL_SCANCODE_KP_6: return 165;
		case SDL_SCANCODE_KP_7: return 160;
		case SDL_SCANCODE_KP_8: return 161;
		case SDL_SCANCODE_KP_9: return 162;
		case SDL_SCANCODE_KP_0: return 170;
		case SDL_SCANCODE_KP_PERIOD: return 171;
		case SDL_SCANCODE_KP_DECIMAL: return 171;
		case SDL_SCANCODE_LCTRL: return 133;
		case SDL_SCANCODE_LSHIFT: return 134;
		case SDL_SCANCODE_LALT: return 132;
		case SDL_SCANCODE_LGUI: return 177;
		case SDL_SCANCODE_RCTRL: return 133;
		case SDL_SCANCODE_RSHIFT: return 134;
		case SDL_SCANCODE_RALT: return 132;
		case SDL_SCANCODE_RGUI: return 177;
	}
	return 0;
}

static const char *GetButtonName( int buttons )
{
	if ( buttons & 1 ) return "MOUSE1";
	if ( buttons & 2 ) return "MOUSE2";
	if ( buttons & 4 ) return "MOUSE3";
	if ( buttons & 8 ) return "MOUSE4";
	if ( buttons & 16 ) return "MOUSE5";
	return "MOUSE1";
}

void COptionsSubKeyboard::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "Defaults" ) )
	{
		QueryBox *box = new QueryBox( "#GameUI_KeyboardSettings", "#GameUI_KeyboardSettingsText", NULL );
		box->Panel::AddActionSignalTarget( this );
		box->SetOKCommand( new KeyValues( "Command", "command", "DefaultsOK" ) );
		box->DoModal( 0 );
	}
	else if ( !strcasecmp( command, "DefaultsOK" ) )
	{
		FillInDefaultBindings();
		m_pKeyBindList->RequestFocus( 0 );
	}
	else if ( !m_pKeyBindList->IsCapturing() && !strcasecmp( command, "ChangeKey" ) ) m_pKeyBindList->StartCaptureMode( dc_none );
	else if ( !m_pKeyBindList->IsCapturing() && !strcasecmp( command, "ClearKey" ) )
	{
		OnKeyCodePressed( KEY_DELETE );
		m_pKeyBindList->RequestFocus( 0 );
	}
	else Panel::OnCommand( command );
}

void COptionsSubKeyboard::OnKeyCodeTyped( KeyCode code )
{
	if ( m_pKeyBindList->IsCapturing() )
	{
		SDL_Keycode SDLcode = system()->KeyCode_VGUIToVirtualKey( code );
		SDL_Scancode SDLsym = SDL_GetScancodeFromKey( SDLcode );
		int iEngineKey = SDLKeysymToKeyCode( SDLsym );
		const char *pchKeyName = SDL_GetKeyName( SDLcode );
		Finish( iEngineKey, 0, pchKeyName );
	}
	else
	{
		PropertyPage::OnKeyCodeTyped( code );
	}
}

void COptionsSubKeyboard::OnKeyTyped( wchar_t unichar ) { Panel::OnKeyTyped( unichar ); }

void COptionsSubKeyboard::OnMousePressed( MouseCode code )
{
	if ( !m_pKeyBindList->IsCapturing() ) { Panel::OnMousePressed( code ); return; }
	switch ( code )
	{
	case MOUSE_RIGHT: Finish( 0, 2, "MOUSE2" ); break;
	case MOUSE_MIDDLE: Finish( 0, 4, "MOUSE3" ); break;
	case MOUSE_4: Finish( 0, 8, "MOUSE4" ); break;
	case MOUSE_5: Finish( 0, 16, "MOUSE5" ); break;
	default: Finish( 0, 1, "MOUSE1" ); break;
	}
}

void COptionsSubKeyboard::OnMouseDoublePressed( MouseCode code )
{
	if ( !m_pKeyBindList->IsCapturing() ) { Panel::OnMouseDoublePressed( code ); return; }
	switch ( code )
	{
	case MOUSE_RIGHT: Finish( 0, 2, "MOUSE2" ); break;
	case MOUSE_MIDDLE: Finish( 0, 4, "MOUSE3" ); break;
	case MOUSE_4: Finish( 0, 8, "MOUSE4" ); break;
	case MOUSE_5: Finish( 0, 16, "MOUSE5" ); break;
	default: Finish( 0, 1, "MOUSE1" ); break;
	}
}


void COptionsSubKeyboard::Finish( int key, int button, const char *pchKeyName )
{
	int r = m_pKeyBindList->GetItemOfInterest();
	m_pKeyBindList->EndCaptureMode( dc_arrow );
	KeyValues *item = m_pKeyBindList->GetItemData( r );
	if ( item )
	{
		if ( button )
		{
			AddBinding( item, GetButtonName( button ), pchKeyName );
			PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
		}
		else if ( key && key != 27 )
		{
			AddBinding( item, GetKeyName( key ), pchKeyName );
			PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
		}
		m_pKeyBindList->InvalidateItem( r );
	}
	m_pSetBindingButton->SetEnabled( true );
	m_pClearBindingButton->SetEnabled( true );
}

COptionsSubKeyboard::COptionsSubKeyboard( Panel *parent ) : PropertyPage( parent, NULL, true )
{
	memset( m_Bindings, 0, sizeof( m_Bindings ) );
	CreateKeyBindingList();
	SaveCurrentBindings();
	ParseActionDescriptions();
	m_pSetBindingButton = new Button( this, "ChangeKeyButton", "" );
	m_pClearBindingButton = new Button( this, "ClearKeyButton", "" );
	LoadControlSettings( "Resource/OptionsSubKeyboard.res", NULL );
	m_pSetBindingButton->SetEnabled( false );
	m_pClearBindingButton->SetEnabled( false );
}

COptionsSubKeyboard::~COptionsSubKeyboard() { DeleteSavedBindings(); }

void COptionsSubKeyboard::OnResetData() { FillInCurrentBindings(); m_pKeyBindList->SetSelectedItem( 0 ); }

void COptionsSubKeyboard::OnApplyChanges() { ApplyAllBindings(); }

void COptionsSubKeyboard::CreateKeyBindingList()
{
	m_pKeyBindList = new VControlsListPanel( this, "listpanel_keybindlist" );
}



char *UTIL_va( char *format, ... )
{
	static char string[4][1024];
	static int curstring = 0;
	va_list argptr;
	curstring = ( curstring + 1 ) % 4;
	va_start( argptr, format );
	vsnprintf( string[curstring], sizeof( string[curstring] ), format, argptr );
	va_end( argptr );
	return string[curstring];
}

static char *UTIL_Parse( char *data )
{
	return engine->COM_ParseFile( data, token );
}

static char *UTIL_GetToken()
{
	return token;
}

static char *UTIL_CopyString( const char *in )
{
	if ( in )
	{
		char *out = new char[strlen( in ) + 1];
		strcpy( out, in );
		return out;
	}
	return NULL;
}

void COptionsSubKeyboard::OnMouseWheeled( int delta )
{
	if ( m_pKeyBindList->IsCapturing() )
	{
		if ( delta > 0 ) Finish( FindKeyForName( "MWHEELUP" ), 0, "MWHEELUP" );
		else Finish( FindKeyForName( "MWHEELDOWN" ), 0, "MWHEELDOWN" );
	}
	else
	{
		Panel::OnMouseWheeled( delta );
	}
}

void COptionsSubKeyboard::OnKeyCodePressed( KeyCode code )
{
	if ( !m_pKeyBindList->IsCapturing() )
	{
		int r = m_pKeyBindList->GetItemOfInterest();
		int x, y, w, h;
		bool visible = m_pKeyBindList->GetCellBounds( r, 1, x, y, w, h );
		if ( code == KEY_DELETE )
		{
			if ( visible )
			{
				KeyValues *kv = m_pKeyBindList->GetItemData( r );
				const char *altkey = kv->GetString( "AltKey", NULL );
				if ( altkey && *altkey ) RemoveKeyFromBindItems( altkey );
				const char *key = kv->GetString( "Key", NULL );
				if ( key && *key ) RemoveKeyFromBindItems( key );
				m_pClearBindingButton->SetEnabled( false );
				m_pKeyBindList->InvalidateItem( r );
				return;
			}
		}
	}
	Panel::OnKeyCodePressed( code );
}

void COptionsSubKeyboard::ParseActionDescriptions()
{
	char szFileName[4096], szBinding[256], szDescription[256];
	char *buffer;
	char *data;
	KeyValues *item;
	sprintf( szFileName, "%s/kb_act.lst", "gfx/shell" );
	FileHandle_t fh = filesystem()->Open( szFileName, "rb", NULL );
	if ( !fh ) return;
	int size = filesystem()->Size( fh );
	CUtlBuffer buf( 0, size + 1, true );
	filesystem()->Read( buf.Base(), size, fh );
	filesystem()->Close( fh );
	buffer = (char *)buf.Base();
	buffer[size] = 0;
	data = buffer;
	int sectionIndex = 0;
	while ( 1 )
	{
		data = UTIL_Parse( data );
		if ( !UTIL_GetToken()[0] ) break;
		strcpy( szBinding, UTIL_GetToken() );
		data = UTIL_Parse( data );
		if ( !UTIL_GetToken()[0] ) break;
		strcpy( szDescription, UTIL_GetToken() );
		if ( szDescription[0] == '=' ) continue;
		if ( !strcasecmp( szBinding, "blank" ) )
		{
			m_pKeyBindList->AddSection( ++sectionIndex, szDescription, NULL );
			m_pKeyBindList->AddColumnToSection( sectionIndex, "Action", szDescription, SectionedListPanel::COLUMN_BRIGHT, GetProportionalScaledValue( 226 ), 0 );
			m_pKeyBindList->AddColumnToSection( sectionIndex, "Code", "#GameUI_KeyButton", SectionedListPanel::COLUMN_BRIGHT, GetProportionalScaledValue( 128 ), 0 );
			m_pKeyBindList->AddColumnToSection( sectionIndex, "AltCode", "#GameUI_Alternate", SectionedListPanel::COLUMN_BRIGHT, GetProportionalScaledValue( 128 ), 0 );
		}
		else
		{
			item = new KeyValues( "Item" );
			item->KeyValues::SetString( "Action", szDescription );
			item->SetString( "Binding", szBinding );
			item->SetString( "Key", "" );
			item->SetString( "AltKey", "" );
			item->SetString( "Code", "" );
			item->SetString( "AltCode", "" );
			m_pKeyBindList->AddItem( sectionIndex, item );
			item->deleteThis();
		}
	}
}

KeyValues *COptionsSubKeyboard::GetItemForBinding( const char *binding )
{
	static int bindingSymbol = keyvalues()->GetSymbolForString( "Binding" );
	for ( int i = 0; i < m_pKeyBindList->GetItemCount(); ++i )
	{
		KeyValues *item = m_pKeyBindList->GetItemData( m_pKeyBindList->GetItemIDFromRow( i ) );
		if ( !item ) continue;
		KeyValues *bindingItem = item->FindKey( bindingSymbol );
		const char *bindString = bindingItem->GetString( NULL, "" );
		if ( !strcasecmp( bindString, binding ) ) return item;
	}
	return NULL;
}

const char *COptionsSubKeyboard::GetKeyName( int keynum ) { return gameuifuncs->Key_NameForKey( keynum ); }

int COptionsSubKeyboard::FindKeyForName( const char *keyname )
{
	for ( int i = 0; i < 256; ++i )
	{
		const char *name = GetKeyName( i );
		if ( name && *name )
		{
			if ( strlen( keyname ) == 1 )
			{
				if ( !strcmp( keyname, name ) ) return i;
			}
			else if ( !strcasecmp( keyname, name ) ) return i;
		}
	}
	return -1;
}

void COptionsSubKeyboard::AddBinding( KeyValues *item, const char *keyname, const char *pchKeyName )
{
	if ( !strcasecmp( item->GetString( "Key", "" ), keyname ) ) return;
	RemoveKeyFromBindItems( keyname );
	item->SetString( "AltKey", item->GetString( "Key", "" ) );
	item->SetString( "Key", keyname );
	item->SetString( "AltCode", item->GetString( "Code", "" ) );
	item->SetString( "Code", pchKeyName );
}

void COptionsSubKeyboard::ClearBindItems()
{
	m_KeysToUnbind.RemoveAll();
	for ( int i = 0; i < m_pKeyBindList->GetItemCount(); ++i )
	{
		KeyValues *item = m_pKeyBindList->GetItemData( m_pKeyBindList->GetItemIDFromRow( i ) );
		if ( item )
		{
			item->SetString( "Key", "" );
			item->SetString( "AltKey", "" );
			item->SetString( "Code", "" );
			item->SetString( "AltCode", "" );
			m_pKeyBindList->InvalidateItem( i );
		}
	}
	m_pKeyBindList->InvalidateLayout( false, false );
}

void COptionsSubKeyboard::RemoveKeyFromBindItems( const char *key )
{
	if ( !key || !*key ) return;
	for ( int i = 0; i < m_pKeyBindList->GetItemCount(); ++i )
	{
		KeyValues *item = m_pKeyBindList->GetItemData( m_pKeyBindList->GetItemIDFromRow( i ) );
		if ( !item ) continue;
		if ( !strcasecmp( key, item->GetString( "AltKey", "" ) ) )
		{
			item->SetString( "AltKey", "" );
			item->SetString( "AltCode", "" );
			m_pKeyBindList->InvalidateItem( i );
		}
		if ( !strcasecmp( key, item->GetString( "Key", "" ) ) )
		{
			item->SetString( "Key", "" );
			item->SetString( "Code", "" );
			m_pKeyBindList->InvalidateItem( i );
			const char *alt = item->GetString( "AltKey", "" );
			if ( alt && *alt )
			{
				item->SetString( "Key", alt );
				item->SetString( "Code", item->GetString( "AltCode", "" ) );
				item->SetString( "AltKey", "" );
				item->SetString( "AltCode", "" );
			}
		}
	}
	m_pKeyBindList->InvalidateLayout( false, false );
}

void COptionsSubKeyboard::FillInCurrentBindings()
{
	ClearBindItems();
	for ( int i = 0; i < 256; ++i )
	{
		const char *binding = gameuifuncs->Key_BindingForKey( i );
		if ( !binding ) continue;
		SDL_Keycode SDLcode = GetSDLKeycodeFromEngineKey( i );
		const char *pchKeyName =
			( i >= 241 && i <= 245 ) ? GetButtonName( 1 << ( i - 241 ) ) :
			( i == 240 ) ? "Mouse Wheel Up" :
			( i == 239 ) ? "Mouse Wheel Down" : SDL_GetKeyName( SDLcode );
		KeyValues *item = GetItemForBinding( binding );
		if ( item )
		{
			const char *keyName = GetKeyName( i );
			AddBinding( item, keyName, pchKeyName );
			m_KeysToUnbind.AddToTail( CUtlSymbol( keyName ) );
		}
	}
}

void COptionsSubKeyboard::DeleteSavedBindings()
{
	for ( int i = 0; i < 256; ++i )
	{
		delete[] m_Bindings[i].binding;
		m_Bindings[i].binding = NULL;
	}
}

void COptionsSubKeyboard::SaveCurrentBindings()
{
	DeleteSavedBindings();
	for ( int i = 0; i < 256; ++i )
	{
		const char *binding = gameuifuncs->Key_BindingForKey( i );
		if ( binding && *binding )
		{
			m_Bindings[i].binding = UTIL_CopyString( binding );
		}
	}
}

void COptionsSubKeyboard::BindKey( const char *key, const char *binding ) { engine->pfnClientCmd( UTIL_va( "bind \"%s\" \"%s\"\n", key, binding ) ); }

void COptionsSubKeyboard::UnbindKey( const char *key ) { engine->pfnClientCmd( UTIL_va( "unbind \"%s\"\n", key ) ); }

void COptionsSubKeyboard::ApplyAllBindings()
{
	for ( int i = 0; i < m_KeysToUnbind.Count(); ++i ) UnbindKey( m_KeysToUnbind[i].String() );
	m_KeysToUnbind.RemoveAll();
	DeleteSavedBindings();
	for ( int i = 0; i < m_pKeyBindList->GetItemCount(); ++i )
	{
		KeyValues *item = m_pKeyBindList->GetItemData( m_pKeyBindList->GetItemIDFromRow( i ) );
		if ( !item ) continue;
		const char *binding = item->GetString( "Binding", "" );
		if ( !binding || !*binding ) continue;
		const char *keyname = item->GetString( "Key", "" );
		if ( keyname && *keyname )
		{
			BindKey( keyname, binding );
			int bindIndex = FindKeyForName( keyname );
			if ( bindIndex != -1 )
			{
				m_Bindings[bindIndex].binding = UTIL_CopyString( binding );
			}
		}
		keyname = item->GetString( "AltKey", "" );
		if ( keyname && *keyname )
		{
			BindKey( keyname, binding );
			int bindIndex = FindKeyForName( keyname );
			if ( bindIndex != -1 )
			{
				m_Bindings[bindIndex].binding = UTIL_CopyString( binding );
			}
		}
	}
	engine->pfnClientCmd( "exec userconfig.cfg\n" );
}

void COptionsSubKeyboard::FillInDefaultBindings()
{
	char szFileName[4096], szKeyName[256], szBinding[256];
	sprintf( szFileName, "%s/kb_def.lst", "gfx/shell" );
	FileHandle_t file = filesystem()->Open( szFileName, "rb", NULL );
	if ( !file ) return;
	int size = filesystem()->Size( file );
	CUtlBuffer buf( 0, size, true );
	filesystem()->Read( buf.Base(), size, file );
	filesystem()->Close( file );
	ClearBindItems();
	char *data = (char *)buf.Base();
	while ( 1 )
	{
		data = UTIL_Parse( data );
		if ( !UTIL_GetToken()[0] ) break;
		strcpy( szKeyName, UTIL_GetToken() );
		data = UTIL_Parse( data );
		if ( !UTIL_GetToken()[0] ) break;
		strcpy( szBinding, UTIL_GetToken() );
		KeyValues *item = GetItemForBinding( szBinding );
		if ( !item ) continue;
		int key = gameuifuncs->Key_KeyStringToKeyNum( szKeyName );
		SDL_Keycode keycode = GetSDLKeycodeFromEngineKey( key );
		const char *keyname;
		if ( key >= 241 && key <= 245 ) keyname = GetButtonName( 1 << ( key - 241 ) );
		else keyname = SDL_GetKeyName( keycode );
		AddBinding( item, szKeyName, keyname );
	}
	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	KeyValues *item = GetItemForBinding( "toggleconsole" );
	if ( item ) AddBinding( item, "`", "`" );
	item = GetItemForBinding( "cancelselect" );
	if ( item ) AddBinding( item, "ESCAPE", "ESCAPE" );
}

void COptionsSubKeyboard::ItemSelected( int itemID )
{
	m_pKeyBindList->SetItemOfInterest( itemID );
	if ( m_pKeyBindList->IsItemIDValid( itemID ) )
	{
		m_pSetBindingButton->SetEnabled( true );
		KeyValues *kv = m_pKeyBindList->GetItemData( itemID );
		if ( kv )
		{
			const char *key = kv->GetString( "Key", NULL );
			if ( key && *key )
			{
				m_pClearBindingButton->SetEnabled( true );
			}
			else
			{
				m_pClearBindingButton->SetEnabled( false );
			}
			if ( kv->GetInt( "Header", 0 ) ) m_pSetBindingButton->SetEnabled( false );
		}
	}
	else
	{
		m_pSetBindingButton->SetEnabled( false );
		m_pClearBindingButton->SetEnabled( false );
	}
}













