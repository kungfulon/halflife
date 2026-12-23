#define HL_ENGINE_CORE_ONLY

#include "engine_common.h"
#include "engine_files.h"
#include "conprint.h"
#include "sys.h"
#include "mem.h"
#include "zone.h"
#include "cmd_internal.h"
#include "sv_game.h"
#include "cvar.h"
#include "host.h"
#include "host_cmd.h"
#include "server.h"
#include "client.h"
#include "client_api.h"
#include "delta.h"
#include "keys.h"
#include "cmodel.h"
#include "../common/stricmp.h"

void CL_RecordHUDCommand( char *cmdname );

cmdalias_t *cmd_alias;
int trashtest;
int *trashspot;
qboolean cmd_wait;
static qboolean s_bCurrentCommandIsPrivileged = true;

static void Cmd_ExecuteStringWithPrivilegeCheck( char *text, cmd_source_t src, qboolean bIsPrivileged );

void Cmd_Wait_f( void )
{
	cmd_wait = true;
}

sizebuf_t cmd_text;
sizebuf_t filteredcmd_text;

void Cbuf_Init( void )
{
	SZ_Alloc( "cmd_text", &cmd_text, 16384 );
	SZ_Alloc( "filteredcmd_text", &filteredcmd_text, 16384 );
}

static void Cbuf_AddTextToBuffer( char *text, sizebuf_t *buf )
{
	int l = Q_strlen( text );
	if ( buf->cursize + l >= buf->maxsize )
	{
		Con_Printf( "Cbuf_AddTextToBuffer: overflow\n" );
		return;
	}
	SZ_Write( buf, text, Q_strlen( text ) );
}

void Cbuf_AddText( char *text )
{
	Cbuf_AddTextToBuffer( text, &cmd_text );
}

void Cbuf_AddFilteredText( char *text )
{
	Cbuf_AddTextToBuffer( text, &filteredcmd_text );
}

static void Cbuf_InsertTextToBuffer( char *text, sizebuf_t *buf, qboolean bAddNewlines )
{
	char *temp = NULL;
	int currLen = buf->cursize;
	int addLen = Q_strlen( text );
	if ( bAddNewlines )
		addLen += 2;

	if ( currLen + addLen >= buf->maxsize )
	{
		Con_Printf( "Cbuf_InsertText: overflow\n" );
		return;
	}

	if ( currLen )
	{
		temp = Z_Malloc( currLen );
		Q_memcpy( temp, buf->data, currLen );
		SZ_Clear( buf );
	}

	if ( bAddNewlines )
		Cbuf_AddTextToBuffer( "\n", buf );
	Cbuf_AddTextToBuffer( text, buf );
	if ( bAddNewlines )
		Cbuf_AddTextToBuffer( "\n", buf );

	if ( currLen )
	{
		SZ_Write( buf, temp, currLen );
		Z_Free( temp );
	}
}

void Cbuf_InsertText( char *text )
{
	Cbuf_InsertTextToBuffer( text, &cmd_text, false );
}

void Cbuf_InsertTextLines( char *text )
{
	Cbuf_InsertTextToBuffer( text, &cmd_text, true );
}

void Cbuf_ExecuteCommandsFromBuffer( sizebuf_t *buf, qboolean bIsPrivileged, int nCmdsToExecute )
{
	int i;
	char *text;
	char line[1024];
	int quotes, amount, nCmds = 0;

	if ( !buf )
		return;
	while ( buf->cursize )
	{
		text = (char *)buf->data;
		quotes = 0;
		for ( i = 0; i < buf->cursize; i++ )
		{
			if ( text[i] == '"' )
				quotes++;
			if ( !( quotes & 1 ) && text[i] == ';' )
				break;
			if ( text[i] == '\n' )
				break;
		}

		amount = i;
		if ( amount >= (int)sizeof( line ) )
			amount = sizeof( line ) - 1;
		Q_memcpy( line, text, amount );
		line[amount] = 0;

		if ( i == buf->cursize )
			buf->cursize = 0;
		else
		{
			i++;
			buf->cursize -= i;
			memmove( text, text + i, buf->cursize );
		}

		Cmd_ExecuteStringWithPrivilegeCheck( line, src_command, bIsPrivileged );
		nCmds++;
		if ( cmd_wait || ( nCmdsToExecute > 0 && nCmds >= nCmdsToExecute ) )
		{
			cmd_wait = false;
			break;
		}
	}
}

static void Cbuf_ExecuteFromBuffer( sizebuf_t *buf, qboolean bIsPrivileged )
{
	Cbuf_ExecuteCommandsFromBuffer( buf, bIsPrivileged, -1 );
}

void Cbuf_Execute( void )
{
	Cbuf_ExecuteFromBuffer( &cmd_text, true );
	Cbuf_ExecuteCommandsFromBuffer( &filteredcmd_text, false, 1 );
}

void Cmd_StuffCmds_f( void )
{
	int i, j, s;
	char *text, *build;
	char c;

	if ( Cmd_Argc() != 1 )
	{
		Con_Printf( "stuffcmds : execute command line parameters\n" );
		return;
	}

	s = 0;
	for ( i = 1; i < com_argc; i++ )
		if ( com_argv[i] )
			s += Q_strlen( com_argv[i] ) + 1;
	if ( !s )
		return;

	text = Z_Malloc( s + 1 );
	text[0] = 0;
	for ( i = 1; i < com_argc; i++ )
	{
		if ( !com_argv[i] )
			continue;
		strncat( text, com_argv[i], s - strlen( text ) - 1 );
		if ( i != com_argc - 1 )
			Q_strcat( text, " " );
	}

	build = Z_Malloc( s + 1 );
	build[0] = 0;
	for ( i = 0; i < s - 1; i++ )
	{
		if ( text[i] != '+' )
			continue;
		i++;
		for ( j = i; text[j] != '+' && text[j] != '-' && text[j]; j++ )
			;
		c = text[j];
		text[j] = 0;
		strncat( build, text + i, s - strlen( build ) - 2 );
		Q_strcat( build, "\n" );
		text[j] = c;
		i = j - 1;
	}
	if ( *build )
		Cbuf_InsertText( build );

	Z_Free( text );
	Z_Free( build );
}

char *COM_ParseLine( char *data );

void Cmd_Exec_f( void )
{
	char *pszFileName, *pszFileData = NULL;
	int nFileLength = 0;
	char *pszFirstDot, *pszLastDot;
	int nCurrentLen, nAddLen;
	FileHandle_t hFile;

	if ( Cmd_Argc() != 2 )
	{
		Con_Printf( "exec <filename> : execute a script file\n" );
		return;
	}

	pszFileName = Cmd_Argv( 1 );
	if ( !pszFileName )
		return;

	if ( Q_strstr( pszFileName, "\\" ) || Q_strstr( pszFileName, ":" ) ||
		Q_strstr( pszFileName, "~" ) || Q_strstr( pszFileName, ".." ) || *pszFileName == '/' )
	{
		Con_Printf( "exec %s: invalid path.\n", pszFileName );
		return;
	}
	pszFirstDot = strchr( pszFileName, '.' );
	pszLastDot = strrchr( pszFileName, '.' );
	if ( pszFirstDot != pszLastDot )
	{
		Con_Printf( "exec %s: invalid filename.\n", pszFileName );
		return;
	}
	if ( Q_strcmp( COM_LastFileExtension( pszFileName ), "cfg" ) && Q_strcmp( COM_LastFileExtension( pszFileName ), "rc" ) )
	{
		Con_Printf( "exec %s: not a .cfg or .rc file\n", pszFileName );
		return;
	}

	if ( !Cmd_CurrentCommandIsPrivileged() )
	{
		int i;
		char pchBuf[4096];
		char pchCurMapCfg[4096] = { 0 };
		const char *rgpszUnprivilegedWhitelist[] =
		{
			"mapdefault.cfg", "scout.cfg", "sniper.cfg", "soldier.cfg",
			"demoman.cfg", "medic.cfg", "hwguy.cfg", "pyro.cfg",
			"spy.cfg", "engineer.cfg", "civilian.cfg", pchCurMapCfg
		};
		if ( COM_FileBase_s( cl.levelname, pchBuf, sizeof( pchBuf ) ) )
			snprintf( pchCurMapCfg, sizeof( pchCurMapCfg ), "%s.cfg", pchBuf );

		for ( i = 0; i < sizeof( rgpszUnprivilegedWhitelist ) / sizeof( rgpszUnprivilegedWhitelist[0] ); i++ )
			if ( !Q_strcmp( pszFileName, rgpszUnprivilegedWhitelist[i] ) )
				break;
		if ( i == sizeof( rgpszUnprivilegedWhitelist ) / sizeof( rgpszUnprivilegedWhitelist[0] ) )
		{
			Con_Printf( "exec %s: not privileged or in whitelist\n", pszFileName );
			return;
		}
	}

	hFile = FS_OpenPathID( pszFileName, "rb", "GAMECONFIG" );
	if ( !hFile )
		hFile = FS_OpenPathID( pszFileName, "rb", "GAME" );
	if ( !hFile )
		hFile = FS_Open( pszFileName, "rb" );
	if ( hFile )
	{
		nFileLength = FS_Size( hFile );
		pszFileData = Mem_Malloc( nFileLength + 1 );
		if ( !pszFileData )
		{
			Con_Printf( "exec: not enough space for %s", pszFileName );
			FS_Close( hFile );
			return;
		}
		FS_Read( pszFileData, nFileLength, 1, hFile );
		pszFileData[nFileLength] = 0;
		FS_Close( hFile );
	}

	if ( pszFileData )
	{
		Con_DPrintf( "execing %s\n", pszFileName );

		nCurrentLen = cmd_text.cursize;
		nAddLen = nFileLength + 2;
		if ( nCurrentLen + nAddLen >= cmd_text.maxsize )
		{
			char *pszDataPtr = pszFileData;
			while ( 1 )
			{
				Cbuf_Execute();
				pszDataPtr = COM_ParseLine( pszDataPtr );
				if ( Q_strlen( com_token ) > 0 )
				{
					Cbuf_InsertTextLines( com_token );
					continue;
				}
				break;
			}
		}
		else
			Cbuf_InsertTextLines( pszFileData );

		Mem_Free( pszFileData );
	}
	else
	{
		if ( !Q_strstr( pszFileName, "autoexec.cfg" ) && !Q_strstr( pszFileName, "userconfig.cfg" ) &&
			!Q_strstr( pszFileName, "hw/opengl.cfg" ) && !Q_strstr( pszFileName, "joystick.cfg" ) &&
			!Q_strstr( pszFileName, "game.cfg" ) )
			Con_Printf( "couldn't exec %s\n", pszFileName );
	}
}

void Cmd_Echo_f( void )
{
	int i;
	for ( i = 1; i < Cmd_Argc(); i++ )
		Con_Printf( "%s ", Cmd_Argv( i ) );
	Con_Printf( "\n" );
}

char *CopyString( char *in )
{
	char *out = Z_Malloc( Q_strlen( in ) + 1 );
	Q_strcpy( out, in );
	return out;
}

void Cmd_Alias_f( void )
{
	cmdalias_t *a;
	char cmd[1024];
	int i, c;
	char *s;
	cvar_t *cv;

	if ( Cmd_Argc() == 1 )
	{
		Con_Printf( "Current alias commands:\n" );
		for ( a = cmd_alias; a; a = a->next )
			Con_Printf( "%s : %s\n", a->name, a->value );
		return;
	}

	s = Cmd_Argv( 1 );
	if ( Q_strlen( s ) >= MAX_ALIAS_NAME )
	{
		Con_Printf( "Alias name is too long\n" );
		return;
	}
	cv = Cvar_FindVar( s );
	if ( cv )
	{
		Con_Printf( "Alias name is invalid\n" );
		return;
	}

	SetCStrikeFlags();
	if ( ( g_bIsCStrike || g_bIsCZero ) &&
		( !stricmp( s, "cl_autobuy" ) || !stricmp( s, "cl_rebuy" ) ||
		  !stricmp( s, "gl_ztrick" ) || !stricmp( s, "gl_ztrick_old" ) ||
		  !stricmp( s, "gl_d3dflip" ) ) )
	{
		Con_Printf( "Alias name is invalid\n" );
		return;
	}

	if ( !stricmp( s, "_special" ) || !stricmp( s, "special" ) )
	{
		Con_Printf( "Alias name is invalid\n" );
		return;
	}

	cmd[0] = 0;
	c = Cmd_Argc();
	for ( i = 2; i < c; i++ )
	{
		strncat( cmd, Cmd_Argv( i ), sizeof( cmd ) - strlen( cmd ) - 2 );
		if ( i != c )
			strncat( cmd, " ", sizeof( cmd ) - strlen( cmd ) - 2 );
	}
	Q_strcat( cmd, "\n" );

	for ( a = cmd_alias; a; a = a->next )
	{
		if ( !Q_strcmp( s, a->name ) )
		{
			if ( !Q_strcmp( a->value, cmd ) )
				return;
			Z_Free( a->value );
			break;
		}
	}
	if ( !a )
	{
		a = Z_Malloc( sizeof( *a ) );
		a->next = cmd_alias;
		cmd_alias = a;
	}
	Q_strncpy( a->name, s, sizeof( a->name ) - 1 );
	a->name[sizeof( a->name ) - 1] = 0;
	a->value = CopyString( cmd );
}

static int cmd_argc;
static char *cmd_argv[80];
static char *const cmd_null_string = "";
static char *cmd_args;
cmd_source_t cmd_source;
cmd_function_t *cmd_functions = NULL;

struct cmd_function_s *Cmd_GetFirstCmd()
{
	return cmd_functions;
}

void Cmd_Init( void )
{
	SetCStrikeFlags();
	Cmd_AddCommand( "stuffcmds", Cmd_StuffCmds_f );
	if ( !g_bIsTFC )
		Cmd_AddCommandWithFlags( "exec", Cmd_Exec_f, CMD_FL_PRIVILEGED );
	else
		Cmd_AddCommand( "exec", Cmd_Exec_f );
	Cmd_AddCommand( "echo", Cmd_Echo_f );
	Cmd_AddCommandWithFlags( "alias", Cmd_Alias_f, CMD_FL_PRIVILEGED );
	Cmd_AddCommand( "cmd", Cmd_ForwardToServer );
	Cmd_AddCommand( "wait", Cmd_Wait_f );
	Cmd_AddCommand( "cmdlist", Cmd_CmdList_f );
}

void Cmd_Shutdown( void )
{
	cmd_functions = NULL;
	cmd_argc = 0;
	memset( cmd_argv, 0, sizeof( cmd_argv ) );
	cmd_args = NULL;
}

int Cmd_Argc( void )
{
	g_engdstAddrs.Cmd_Argc();
	return cmd_argc;
}

char *Cmd_Argv( int arg )
{
	g_engdstAddrs.Cmd_Argv( &arg );
	if ( (unsigned)arg >= cmd_argc )
		return cmd_null_string;
	return cmd_argv[arg];
}

char *Cmd_Args( void )
{
	return cmd_args;
}

void Cmd_TokenizeString( char *text )
{
	int i, arglen;
	for ( i = 0; i < cmd_argc; i++ )
		Z_Free( cmd_argv[i] );

	cmd_argc = 0;
	cmd_args = NULL;
	while ( 1 )
	{
		while ( (unsigned char)*text <= ' ' && *text && *text != '\n' )
			text++;
		if ( *text == '\n' || !*text )
			break;

		if ( cmd_argc == 1 )
			cmd_args = text;

		text = COM_Parse( text );
		if ( !text )
			return;

		arglen = Q_strlen( com_token ) + 1;
		if ( arglen > 515 )
			return;
		if ( cmd_argc < 80 )
		{
			cmd_argv[cmd_argc] = Z_Malloc( arglen );
			Q_strcpy( cmd_argv[cmd_argc], com_token );
			cmd_argc++;
		}
	}
}

cmd_function_t *Cmd_FindCmd( char *cmd_name )
{
	cmd_function_t *cmd;
	for ( cmd = cmd_functions; cmd; cmd = cmd->next )
		if ( !Q_strcmp( cmd_name, cmd->name ) )
			return cmd;
	return NULL;
}

cmd_function_t *Cmd_FindCmdPrev( char *cmd_name )
{
	cmd_function_t *cmd;
	for ( cmd = cmd_functions; cmd->next; cmd = cmd->next )
		if ( !Q_strcmp( cmd_name, cmd->next->name ) )
			return cmd;
	return NULL;
}

void Cmd_AddCommandWithFlags( char *cmd_name, xcommand_t function, int flags )
{
	cmd_function_t *cmd, *dummy, *c, *n, dummycmd;

	if ( host_initialized )
		Sys_Error( "Cmd_AddCommand after host_initialized" );

	if ( *Cvar_VariableString( cmd_name ) )
	{
		Con_Printf( "Cmd_AddCommand: %s already defined as a var\n", cmd_name );
		return;
	}
	for ( cmd = cmd_functions; cmd; cmd = cmd->next )
	{
		if ( !Q_strcmp( cmd_name, cmd->name ) )
		{
			Con_Printf( "Cmd_AddCommand: %s already defined\n", cmd_name );
			return;
		}
	}

	cmd = Hunk_Alloc( sizeof( *cmd ) );
	cmd->name = cmd_name;
	if ( !function )
		cmd->function = Cmd_ForwardToServer;
	else
		cmd->function = function;
	cmd->flags = flags;

	dummy = &dummycmd;
	dummy->next = cmd_functions;
	dummy->name = " ";

	for ( c = dummy; ( n = c->next ) != NULL; c = n )
	{
		if ( stricmp( n->name, cmd_name ) > 0 )
		{
			c->next = cmd;
			cmd->next = n;
			cmd_functions = dummy->next;
			return;
		}
	}
	c->next = cmd;
	cmd->next = NULL;
	cmd_functions = dummy->next;
}

void Cmd_AddCommand( char *cmd_name, xcommand_t function )
{
	Cmd_AddCommandWithFlags( cmd_name, function, 0 );
}

void Cmd_AddMallocCommand( char *cmd_name, xcommand_t function, int flag )
{
	cmd_function_t *cmd;
	if ( *Cvar_VariableString( cmd_name ) )
	{
		Con_Printf( "Cmd_AddCommand: %s already defined as a var\n", cmd_name );
		return;
	}
	for ( cmd = cmd_functions; cmd; cmd = cmd->next )
	{
		if ( !Q_strcmp( cmd_name, cmd->name ) )
		{
			Con_Printf( "Cmd_AddCommand: %s already defined\n", cmd_name );
			return;
		}
	}

	cmd = Mem_ZeroMalloc( sizeof( *cmd ) );
	cmd->name = cmd_name;
	if ( !function )
		cmd->function = Cmd_ForwardToServer;
	else
		cmd->function = function;
	cmd->flags = flag;
	cmd->next = cmd_functions;
	cmd_functions = cmd;
}

void Cmd_AddHUDCommand( char *cmd_name, xcommand_t function )
{
	Cmd_AddMallocCommand( cmd_name, function, CMD_FL_HUD );
}

void Cmd_AddWrapperCommand( char *cmd_name, xcommand_t function )
{
	Cmd_AddMallocCommand( cmd_name, function, CMD_FL_WRAPPER );
}

void Cmd_AddGameCommand( char *cmd_name, xcommand_t function )
{
	Cmd_AddMallocCommand( cmd_name, function, CMD_FL_GAME );
}

void Cmd_RemoveMallocedCmds( int flag )
{
	cmd_function_t *pNewList = NULL, *pCmd, *pNext;
	for ( pCmd = cmd_functions; pCmd; pCmd = pNext )
	{
		pNext = pCmd->next;
		if ( pCmd->flags & flag )
			Mem_Free( pCmd );
		else
		{
			pCmd->next = pNewList;
			pNewList = pCmd;
		}
	}
	cmd_functions = pNewList;
}

void Cmd_RemoveHudCmds( void )
{
	Cmd_RemoveMallocedCmds( CMD_FL_HUD );
}

void Cmd_RemoveGameCmds( void )
{
	Cmd_RemoveMallocedCmds( CMD_FL_GAME );
}

void Cmd_RemoveWrapperCmds( void )
{
	Cmd_RemoveMallocedCmds( CMD_FL_WRAPPER );
}

qboolean Cmd_Exists( char *cmd_name )
{
	cmd_function_t *cmd;
	for ( cmd = cmd_functions; cmd; cmd = cmd->next )
		if ( !Q_strcmp( cmd_name, cmd->name ) )
			return true;
	return false;
}

char *Cmd_CompleteCommand( char *search, int forward )
{
	static char lastpartial[256];
	char partial[256];
	cmd_function_t *cmd;
	int len;
	char *pPartial = NULL;

	Q_strncpy( partial, search, sizeof( partial ) - 1 );
	partial[sizeof( partial ) - 1] = 0;
	len = Q_strlen( partial );
	if ( !len )
		return NULL;

	while ( partial[len - 1] == ' ' )
	{
		partial[len - 1] = 0;
		len--;
	}

	if ( !Q_stricmp( partial, lastpartial ) )
	{
		cmd = Cmd_FindCmd( partial );
		if ( cmd )
		{
			if ( forward == 1 )
				cmd = cmd->next;
			else
				cmd = Cmd_FindCmdPrev( cmd->name );
			if ( cmd )
			{
				Q_strncpy( lastpartial, cmd->name, sizeof( lastpartial ) - 1 );
				lastpartial[sizeof( lastpartial ) - 1] = 0;
				return cmd->name;
			}
		}
	}

	for ( cmd = cmd_functions; cmd; cmd = cmd->next )
	{
		if ( !Q_strncmp( partial, cmd->name, len ) )
		{
			if ( Q_strlen( cmd->name ) == len )
			{
				Q_strncpy( lastpartial, cmd->name, sizeof( lastpartial ) - 1 );
				lastpartial[sizeof( lastpartial ) - 1] = 0;
				return cmd->name;
			}
			pPartial = cmd->name;
			break;
		}
	}

	if ( !cmd )
		return NULL;

	Q_strncpy( lastpartial, pPartial, sizeof( lastpartial ) - 1 );
	lastpartial[sizeof( lastpartial ) - 1] = 0;
	return pPartial;
}

static void Cmd_ExecuteStringWithPrivilegeCheck( char *text, cmd_source_t src, qboolean bIsPrivileged )
{
	cmd_function_t *cmd;
	cmdalias_t *a;

	cmd_source = src;
	Cmd_TokenizeString( text );
	if ( !Cmd_Argc() )
		return;

	for ( cmd = cmd_functions; cmd; cmd = cmd->next )
	{
		if ( !Q_strcasecmp( cmd_argv[0], cmd->name ) )
		{
			if ( !bIsPrivileged )
			{
				if ( cmd->flags & CMD_FL_PRIVILEGED )
				{
					Con_Printf( "Could not execute privileged command %s\n", text );
					return;
				}
				if ( Cvar_VariableValue( "cl_filterstuffcmd" ) > 0 )
				{
					if ( cmd->flags & CMD_FL_FILTERSTUFFTEXT )
					{
						Con_Printf( "Could not execute privileged command %s\n", text );
						return;
					}
					int i;
					const char *rgpchFilterPrefixes[] = { "cl_", "gl_", "m_", "r_", "hud_" };
					for ( i = 0; i < sizeof( rgpchFilterPrefixes ) / sizeof( rgpchFilterPrefixes[0] ); i++ )
					{
						if ( Q_stristr( cmd->name, rgpchFilterPrefixes[i] ) == cmd->name )
						{
							Con_Printf( "Could not execute privileged command %s\n", text );
							return;
						}
					}
				}
			}
			s_bCurrentCommandIsPrivileged = bIsPrivileged;
			cmd->function();
			s_bCurrentCommandIsPrivileged = true;

			if ( cls.demorecording && ( cmd->flags & CMD_FL_HUD ) && !cls.spectator )
				CL_RecordHUDCommand( cmd->name );
			return;
		}
	}

	for ( a = cmd_alias; a; a = a->next )
	{
		if ( !Q_strcasecmp( cmd_argv[0], a->name ) )
		{
			Cbuf_InsertTextToBuffer( a->value, bIsPrivileged ? &cmd_text : &filteredcmd_text, false );
			return;
		}
	}

	if ( Cvar_CommandWithPrivilegeCheck( bIsPrivileged ) )
		return;
	if ( cls.state == ca_connected || cls.state == ca_uninitialized || cls.state == ca_active )
		Cmd_ForwardToServer();
}

void Cmd_ExecuteString( char *text, cmd_source_t src )
{
	Cmd_ExecuteStringWithPrivilegeCheck( text, src, true );
}

int Cmd_ForwardToServerInternal( sizebuf_t *pBuf )
{
	sizebuf_t tempBuf;
	char tempData[4096];
	tempBuf.buffername = "Cmd_ForwardToServerInternal::tempBuf";
	tempBuf.data = (byte *)tempData;
	tempBuf.maxsize = sizeof( tempData );
	tempBuf.cursize = 0;
	tempBuf.flags = FSB_ALLOWOVERFLOW;

	if ( cls.state != ca_connected && cls.state != ca_uninitialized && cls.state != ca_active )
	{
		if ( Q_stricmp( Cmd_Argv( 0 ), "setinfo" ) )
			Con_Printf( "Can't \"%s\", not connected\n", Cmd_Argv( 0 ) );
		return 0;
	}
	if ( cls.demoplayback || g_bIsDedicatedServer )
		return 0;

	MSG_WriteByte( &tempBuf, 3 );
	if ( Q_strcasecmp( Cmd_Argv( 0 ), "cmd" ) )
	{
		SZ_Print( &tempBuf, Cmd_Argv( 0 ) );
		SZ_Print( &tempBuf, " " );
	}

	if ( Cmd_Argc() > 1 )
		SZ_Print( &tempBuf, Cmd_Args() );
	else
		SZ_Print( &tempBuf, "\n" );

	if ( !( tempBuf.flags & FSB_OVERFLOWED ) && pBuf->cursize + tempBuf.cursize <= pBuf->maxsize )
	{
		SZ_Write( pBuf, tempBuf.data, tempBuf.cursize );
		return 1;
	}
	return 0;
}

void Cmd_ForwardToServer( void )
{
	if ( !Q_strcasecmp( Cmd_Argv( 0 ), "cmd" ) && !Q_strcasecmp( Cmd_Argv( 1 ), "dlfile" ) )
		return;
	Cmd_ForwardToServerInternal( &cls.netchan.message );
}

int Cmd_ForwardToServerUnreliable( void )
{
	return Cmd_ForwardToServerInternal( &cls.datagram );
}

int Cmd_CheckParm( char *parm )
{
	int i;
	if ( !parm )
		Sys_Error( "Cmd_CheckParm: NULL" );
	for ( i = 1; i < Cmd_Argc(); i++ )
		if ( !Q_strcasecmp( parm, Cmd_Argv( i ) ) )
			return i;
	return 0;
}

void Cmd_CmdList_f( void )
{
	cmd_function_t *cmd;
	int iCmds = 0, iArgs;
	char *partial = NULL;
	int ipLen;
	FileHandle_t f;
	qboolean bLogging = false;

	iArgs = Cmd_Argc();
	if ( iArgs > 1 )
	{
		if ( !Q_strcasecmp( Cmd_Argv( 1 ), "?" ) )
		{
			Con_Printf( "CmdList           : List all commands\n"
				"CmdList [Partial] : List commands starting with 'Partial'\n"
				"CmdList log [Partial] : Logs commands to file \"cmdlist.txt\" in the gamedir.\n" );
			return;
		}

		if ( !Q_strcasecmp( Cmd_Argv( 1 ), "log" ) )
		{
			char szTemp[256];
			snprintf( szTemp, sizeof( szTemp ), "cmdlist.txt" );
			f = FS_Open( szTemp, "wt" );
			if ( f )
				bLogging = true;
			else
			{
				Con_Printf( "Couldn't open [%s] for writing!\n", szTemp );
				return;
			}
			if ( iArgs == 3 )
			{
				partial = Cmd_Argv( 2 );
				ipLen = Q_strlen( partial );
			}
		}
		else
		{
			partial = Cmd_Argv( 1 );
			ipLen = Q_strlen( partial );
		}
	}

	Con_Printf( "Command List\n--------------\n" );
	for ( cmd = cmd_functions; cmd; cmd = cmd->next )
	{
		if ( partial )
		{
			if ( !Q_strncasecmp( cmd->name, partial, ipLen ) )
			{
				Con_Printf( "%-16.16s\n", cmd->name );
				if ( bLogging )
					FS_FPrintf( f, "%-16.16s\n", cmd->name );
				iCmds++;
			}
		}
		else
		{
			Con_Printf( "%-16.16s\n", cmd->name );
			if ( bLogging )
				FS_FPrintf( f, "%-16.16s\n", cmd->name );
			iCmds++;
		}
	}

	if ( iArgs == 2 && partial && *partial )
		Con_Printf( "--------------\n%3i Commands for [%s]\nCmdList ? for syntax\n", iCmds, partial );
	else
		Con_Printf( "--------------\n%3i Total Commands\nCmdList ? for syntax\n", iCmds );
	if ( bLogging )
		FS_Close( f );
}

qboolean Cmd_CurrentCommandIsPrivileged()
{
	return s_bCurrentCommandIsPrivileged;
}
