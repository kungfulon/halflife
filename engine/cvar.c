#define HL_ENGINE_CORE_ONLY

#include "engine_common.h"
#include "common.h"
#include "conprint.h"
#include "sys.h"
#include "mem.h"
#include "zone.h"
#include "cmd_internal.h"
#include "cvar_internal.h"
#include "sv_log.h"
#include "info.h"
#include "unicode_strtools_c.h"
#include "host.h"
#include "host_cmd.h"
#include "server.h"
#include "client.h"
#include "client_api.h"
#include "world.h"
#include "pr_dlls.h"
#include "pmove.h"
#include "pr_edict.h"
#include "delta.h"
#include "../common/stricmp.h"

#ifdef HW_ENGINE
#define clc_stringcmd 3
#endif

void Steam_SetCVar( const char *pchKey, const char *pchValue );
const char *Q_stristr( const char *pStr, const char *pSearch );

cvar_t *cvar_vars = NULL;
cvarhook_t *cvar_hooks = NULL;
char *cvar_null_string = "";

void Cvar_Init( void )
{
}

void Cvar_Shutdown( void )
{
	cvar_vars = NULL;
}

cvar_t *Cvar_FindVar( const char *var_name )
{
	cvar_t *var;
	g_engdstAddrs.pfnGetCvarPointer( &var_name );
	for ( var = cvar_vars; var; var = var->next )
		if ( !Q_stricmp( var_name, var->name ) )
			return var;
	return NULL;
}

cvar_t *Cvar_FindPrevVar( char *var_name )
{
	cvar_t *var;
	for ( var = cvar_vars; var->next; var = var->next )
		if ( !Q_stricmp( var_name, var->next->name ) )
			return var;
	return NULL;
}

float Cvar_VariableValue( char *var_name )
{
	cvar_t *var = Cvar_FindVar( var_name );
	if ( !var )
		return 0;
	return Q_atof( var->string );
}

int Cvar_VariableInt( char *var_name )
{
	cvar_t *var = Cvar_FindVar( var_name );
	if ( !var )
		return 0;
	return Q_atoi( var->string );
}

char *Cvar_VariableString( char *var_name )
{
	cvar_t *var = Cvar_FindVar( var_name );
	if ( !var )
		return cvar_null_string;
	return var->string;
}

char *Cvar_CompleteVariable( char *search, int forward )
{
	static char lastpartial[256];
	char partial[256];
	cvar_t *cvar;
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
		cvar = Cvar_FindVar( partial );
		if ( cvar )
		{
			if ( forward == 1 )
				cvar = cvar->next;
			else
				cvar = Cvar_FindPrevVar( cvar->name );
			if ( cvar )
			{
				Q_strncpy( lastpartial, cvar->name, sizeof( lastpartial ) - 1 );
				lastpartial[sizeof( lastpartial ) - 1] = 0;
				return cvar->name;
			}
		}
	}

	for ( cvar = cvar_vars; cvar; cvar = cvar->next )
	{
		if ( !Q_strncmp( partial, cvar->name, len ) )
		{
			if ( Q_strlen( cvar->name ) == len )
			{
				Q_strncpy( lastpartial, cvar->name, sizeof( lastpartial ) - 1 );
				lastpartial[sizeof( lastpartial ) - 1] = 0;
				return cvar->name;
			}
			pPartial = cvar->name;
			break;
		}
	}

	if ( !cvar )
		return NULL;

	Q_strncpy( lastpartial, pPartial, sizeof( lastpartial ) - 1 );
	lastpartial[sizeof( lastpartial ) - 1] = 0;
	return pPartial;
}

void Cvar_DirectSet( struct cvar_s *var, char *value )
{
	qboolean changed;
	char *pszValue = value;
	char szNew[1024];

	if ( !var || !value )
		return;

	if ( var->flags & FCVAR_NOBADPATHS )
	{
		if ( *value == '/' || Q_strstr( value, ":" ) || Q_strstr( value, ".." ) || Q_strstr( value, "\\" ) )
		{
			Con_Printf( "Refusing to set %s to %s (invalid path)\n", var->name, value );
			return;
		}
	}

	if ( var->flags & FCVAR_PRINTABLEONLY )
	{
		char *pS, *pD;
		szNew[0] = 0;
		pS = value;
		pD = szNew;
		if ( Q_UnicodeValidate( pS ) )
			Q_strncpy_s( pD, pS, sizeof( szNew ) );
		else
		{
			while ( *pS )
			{
				if ( *pS < 32 || *pS > 126 )
				{
					pS++;
					continue;
				}
				*pD++ = *pS++;
			}
			*pD = 0;
		}
		if ( !Q_UnicodeValidate( pD ) )
			Q_UnicodeRepair( pD );
		if ( !Q_strlen( szNew ) )
			Q_strcpy( szNew, "empty" );
		pszValue = szNew;
	}

	if ( var->flags & FCVAR_NOEXTRAWHITEPACE )
	{
		if ( pszValue != szNew )
		{
			Q_strncpy_s( szNew, pszValue, sizeof( szNew ) );
			pszValue = szNew;
		}
		Q_StripUnprintableAndSpace( pszValue );
	}

	if ( var->flags & FCVAR_FILTERCHARS )
	{
		const char *k_pchFilterChars = ";\n";
		if ( pszValue != szNew )
		{
			Q_strncpy_s( szNew, pszValue, sizeof( szNew ) );
			pszValue = szNew;
		}
		pszValue[strcspn( pszValue, k_pchFilterChars )] = 0;
	}

	changed = Q_strcmp( var->string, pszValue ) != 0;
	if ( var->flags & FCVAR_USERINFO )
	{
		if ( cls.state == ca_dedicated )
		{
			Info_SetValueForKey( Info_Serverinfo(), var->name, pszValue, 512 );
			SV_BroadcastCommand( "fullserverinfo \"%s\"\n", Info_Serverinfo() );
		}
#ifdef HW_ENGINE
		if ( cls.state != ca_dedicated )
		{
			Info_SetValueForKey( cls.userinfo, var->name, pszValue, sizeof( cls.userinfo ) );
			if ( changed && cls.state > ca_connecting )
			{
				MSG_WriteByte( &cls.netchan.message, clc_stringcmd );
				SZ_Print( &cls.netchan.message, va( "setinfo \"%s\" \"%s\"\n", var->name, pszValue ) );
			}
		}
#endif
	}

	if ( ( var->flags & FCVAR_SERVER ) && changed )
	{
		char *szVal;
		if ( !( var->flags & FCVAR_UNLOGGED ) )
		{
			if ( var->flags & FCVAR_PROTECTED )
			{
				Log_Printf( "Server cvar \"%s\" = \"%s\"\n", var->name, "***PROTECTED***" );
				SV_BroadcastPrintf( "\"%s\" changed to \"%s\"\n", var->name, "***PROTECTED***" );
			}
			else
			{
				Log_Printf( "Server cvar \"%s\" = \"%s\"\n", var->name, pszValue );
				SV_BroadcastPrintf( "\"%s\" changed to \"%s\"\n", var->name, pszValue );
			}
		}
		if ( var->flags & FCVAR_PROTECTED )
		{
			if ( Q_strlen( pszValue ) > 0 && Q_stricmp( pszValue, "none" ) )
				szVal = "1";
			else
				szVal = "0";
		}
		else
			szVal = pszValue;
		Steam_SetCVar( var->name, szVal );
	}
	Z_Free( var->string );
	var->string = Z_Malloc( Q_strlen( pszValue ) + 1 );
	Q_strcpy( var->string, pszValue );
	var->value = Q_atof( var->string );
}

void Cvar_Set( char *var_name, char *value )
{
	cvar_t *var = Cvar_FindVar( var_name );
	cvarhook_t *pHook;
	if ( !var )
	{
		Con_DPrintf( "Cvar_Set: variable %s not found\n", var_name );
		return;
	}

	Cvar_DirectSet( var, value );
	for ( pHook = cvar_hooks; pHook; pHook = pHook->next )
	{
		if ( pHook->cvar == var )
		{
			pHook->hook( var );
			break;
		}
	}
}

void Cvar_SetValue( char *var_name, float value )
{
	char val[32];
	g_engdstAddrs.Cvar_SetValue( &var_name, &value );

	if ( fabs( value - (int)value ) < 0.000001 )
		snprintf( val, sizeof( val ), "%d", (int)value );
	else
		snprintf( val, sizeof( val ), "%f", value );
	Cvar_Set( var_name, val );
}

void Cvar_RegisterVariable( cvar_t *variable )
{
	char *oldstr;
	cvar_t *dummy, *v, *n, dummyvar;
	if ( Cvar_FindVar( variable->name ) )
	{
		Con_Printf( "Can't register variable %s, already defined\n", variable->name );
		return;
	}
	if ( Cmd_Exists( variable->name ) )
	{
		Con_Printf( "Cvar_RegisterVariable: %s is a command\n", variable->name );
		return;
	}
	oldstr = variable->string;
	variable->string = Z_Malloc( Q_strlen( oldstr ) + 1 );
	Q_strcpy( variable->string, oldstr );
	variable->value = Q_atof( variable->string );

	dummy = &dummyvar;
	dummy->next = cvar_vars;
	dummy->name = " ";
	for ( v = dummy; ( n = v->next ) != NULL; v = n )
	{
		if ( stricmp( n->name, variable->name ) > 0 )
		{
			v->next = variable;
			variable->next = n;
			cvar_vars = dummy->next;
			return;
		}
	}
	v->next = variable;
	variable->next = NULL;
	cvar_vars = dummy->next;
}

void Cvar_RemoveHudCvars( void )
{
	cvar_t *pNewList = NULL, *pCvar, *pNext;
	for ( pCvar = cvar_vars; pCvar; pCvar = pNext )
	{
		pNext = pCvar->next;
		if ( pCvar->flags & FCVAR_CLIENTDLL )
		{
			Z_Free( pCvar->string );
			Z_Free( pCvar );
		}
		else
		{
			pCvar->next = pNewList;
			pNewList = pCvar;
		}
	}
	cvar_vars = NULL;
	for ( pCvar = pNewList; pCvar; pCvar = pNext )
	{
		pNext = pCvar->next;
		pCvar->next = cvar_vars;
		cvar_vars = pCvar;
	}
}

const char *Cvar_IsMultipleTokens( const char *varname )
{
	qboolean bret;
	static char firstToken[516];
	int tokens = 0;
	char *name = (char *)varname;
	firstToken[0] = 0;
	while ( 1 )
	{
		name = COM_Parse( name );
		if ( Q_strlen( com_token ) <= 0 )
			break;
		if ( !tokens )
		{
			Q_strncpy( firstToken, com_token, sizeof( firstToken ) - 1 );
			firstToken[sizeof( firstToken ) - 1] = 0;
		}
		tokens++;
	}
	bret = tokens != 1;
	return bret ? firstToken : NULL;
}

qboolean Cvar_CommandWithPrivilegeCheck( qboolean bIsPrivileged )
{
	const char *firstToken;
	cvar_t *v;
	firstToken = Cvar_IsMultipleTokens( Cmd_Argv( 0 ) );
	if ( firstToken )
	{
		v = Cvar_FindVar( firstToken );
		if ( !v )
			return false;
		Con_Printf( "\"%s\" is \"%s\"\n", v->name, v->string );
		return true;
	}

	v = Cvar_FindVar( Cmd_Argv( 0 ) );
	if ( !v )
		return false;
	if ( !bIsPrivileged )
	{
		if ( v->flags & FCVAR_PRIVILEGED )
		{
			Con_Printf( "%s is a privileged variable\n", v->name );
			return true;
		}
		if ( Cvar_VariableValue( "cl_filterstuffcmd" ) > 0 )
		{
			int i;
			const char *rgpchFilterPrefixes[] = { "cl_", "gl_", "m_", "r_", "hud_" };
			if ( v->flags & FCVAR_FILTERSTUFFTEXT )
			{
				Con_Printf( "%s is a privileged variable\n", v->name );
				return true;
			}
			for ( i = 0; i < sizeof( rgpchFilterPrefixes ) / sizeof( rgpchFilterPrefixes[0] ); i++ )
			{
				if ( Q_stristr( v->name, rgpchFilterPrefixes[i] ) == v->name )
				{
					Con_Printf( "%s is a privileged variable\n", v->name );
					return true;
				}
			}
		}
	}

	if ( Cmd_Argc() == 1 )
	{
		Con_Printf( "\"%s\" is \"%s\"\n", v->name, v->string );
		return true;
	}

	if ( ( v->flags & FCVAR_SPONLY ) && cls.state != ca_dedicated && cls.state != ca_disconnected &&
		( !( v->flags & FCVAR_SERVER ) || !Host_IsServerActive() ) && cl.maxclients > 1 )
	{
		Con_Printf( "Can't set %s in multiplayer\n", v->name );
		return true;
	}
	Cvar_Set( v->name, Cmd_Argv( 1 ) );
	return true;
}

qboolean Cvar_Command( void )
{
	return Cvar_CommandWithPrivilegeCheck( true );
}

void Cvar_WriteVariables( FileHandle_t f )
{
	cvar_t *var;
	for ( var = cvar_vars; var; var = var->next )
		if ( var->flags & FCVAR_ARCHIVE )
			FS_FPrintf( f, "%s \"%s\"\n", var->name, var->string );
}

void Cmd_CvarListPrintCvar( cvar_t *var, FileHandle_t f )
{
	char szOutstr[256];

	if ( var->value == (int)var->value )
		snprintf( szOutstr, 245, "%-15s : %8i", var->name, (int)var->value );
	else
		snprintf( szOutstr, 245, "%-15s : %8.3f", var->name, var->value );

	if ( var->flags & FCVAR_ARCHIVE )
		Q_strcat( szOutstr, ", a" );
	if ( var->flags & FCVAR_SERVER )
		Q_strcat( szOutstr, ", sv" );
	if ( var->flags & FCVAR_USERINFO )
		Q_strcat( szOutstr, ", i" );
	Q_strcat( szOutstr, "\n" );
	Con_Printf( "%s", szOutstr );
	if ( f )
		FS_FPrintf( f, "%s", szOutstr );
}

void Cmd_CvarList_f( void )
{
	cvar_t *var;
	int iCvars = 0, iArgs;
	char *partial = NULL;
	int ipLen = 0;
	qboolean bAOnly = false, bSOnly = false;
	char szTemp[256];
	FileHandle_t f = NULL, fp;
	qboolean bLogging = false;

	iArgs = Cmd_Argc();
	if ( iArgs > 1 )
	{
		if ( !Q_strcasecmp( Cmd_Argv( 1 ), "?" ) )
		{
			Con_Printf( "CvarList           : List all cvars\n"
				"CvarList [Partial] : List cvars starting with 'Partial'\n"
				"CvarList log [Partial] : Logs cvars to file \"cvarlist.txt\" in the gamedir.\n" );
			return;
		}

		if ( !Q_strcasecmp( Cmd_Argv( 1 ), "log" ) )
		{
			int i, found = 0;
			for ( i = 0; i < 100; i++ )
			{
				snprintf( szTemp, sizeof( szTemp ), "cvarlist%02d.txt", i );
				COM_FixSlashes( szTemp );
				fp = FS_Open( szTemp, "r" );
				if ( !fp )
				{
					found = 1;
					break;
				}
				FS_Close( fp );
			}
			if ( !found )
			{
				Con_Printf( "Can't cvarlist! Too many existing cvarlist output files in the gamedir!\n" );
				return;
			}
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
		else if ( !Q_stricmp( Cmd_Argv( 1 ), "-a" ) )
			bAOnly = true;
		else if ( !Q_stricmp( Cmd_Argv( 1 ), "-s" ) )
			bSOnly = true;
		else
		{
			partial = Cmd_Argv( 1 );
			ipLen = Q_strlen( partial );
		}
	}

	Con_Printf( "CVar List\n--------------\n" );
	for ( var = cvar_vars; var; var = var->next )
	{
		if ( bAOnly && !( var->flags & FCVAR_ARCHIVE ) )
			continue;
		if ( bSOnly && !( var->flags & FCVAR_SERVER ) )
			continue;
		if ( partial )
		{
			if ( !Q_strncasecmp( var->name, partial, ipLen ) )
			{
				Cmd_CvarListPrintCvar( var, f );
				iCvars++;
			}
		}
		else
		{
			Cmd_CvarListPrintCvar( var, f );
			iCvars++;
		}
	}

	if ( iArgs == 2 && partial && *partial )
		Con_Printf( "--------------\n%3i CVars for [%s]\nCvarList ? for syntax\n", iCvars, partial );
	else
		Con_Printf( "--------------\n%3i Total CVars\nCvarList ? for syntax\n", iCvars );
	if ( bLogging )
	{
		FS_Close( f );
		Con_Printf( "cvarlist logged to %s\n", szTemp );
	}
}

int Cvar_CountServerVariables()
{
	int i = 0;
	cvar_t *var;
	for ( var = cvar_vars; var; var = var->next )
		if ( var->flags & FCVAR_SERVER )
			i++;
	return i;
}

void Cvar_UnlinkExternals( void )
{
	cvar_t *pVar, **pList = &cvar_vars;
	for ( pVar = cvar_vars; *pList; pVar = pVar->next )
	{
		if ( pVar->flags & FCVAR_EXTDLL )
			*pList = pVar->next;
		else
			pList = &pVar->next;
	}
}

void Cvar_CmdInit( void )
{
	Cmd_AddCommand( "cvarlist", Cmd_CvarList_f );
}

qboolean Cvar_HookVariable( const char *var_name, cvarhook_t *pHook )
{
	cvar_t *cvar;

	if ( !pHook || !pHook->hook || pHook->cvar || pHook->next )
		return false;

	cvar = Cvar_FindVar( var_name );
	if ( !cvar )
		return false;
	pHook->cvar = cvar;
	if ( !cvar_hooks )
		cvar_hooks = pHook;
	else
	{
		cvarhook_t *pCur;
		for ( pCur = cvar_hooks; pCur->next; pCur = pCur->next )
			;
		pCur->next = pHook;
	}
	return true;
}
