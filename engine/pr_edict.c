#include "quakedef.h"

#define SPAWNFLAG_NOT_DEATHMATCH 2048

static bool SuckOutClassname( char *szInputStream, edict_t *pEdict );

void ED_ClearEdict( edict_t *e )
{
	Q_memset( &e->v, 0, sizeof( e->v ) );
	e->free = false;
	ReleaseEntityDLLFields( e );
	InitEntityDLLFields( e );
}

edict_t *ED_Alloc( void )
{
	int i;
	edict_t *e;

	for ( i = svs.maxclients + 1; i < sv.num_edicts; i++ )
	{
		e = &sv.edicts[i];
		if ( e->free && (e->freetime < 2 || sv.time - e->freetime > 0.5) )
		{
			ED_ClearEdict( e );
			return e;
		}
	}

	if ( i >= sv.max_edicts )
	{
		if ( !sv.max_edicts )
			Sys_Error( "ED_Alloc: No edicts yet" );
		Sys_Error( "ED_Alloc: no free edicts" );
	}

	sv.num_edicts++;
	e = &sv.edicts[i];
	ED_ClearEdict( e );
	return e;
}

void ED_Free( edict_t *ed )
{
	if ( ed->free )
		return;

	SV_UnlinkEdict( ed );
	FreeEntPrivateData( ed );
	ed->free = true;
	ed->serialnumber++;
	ed->v.flags = 0;
	ed->v.model = 0;
	ed->v.takedamage = 0;
	ed->v.modelindex = 0;
	ed->v.colormap = 0;
	ed->v.skin = 0;
	ed->v.frame = 0;
	ed->v.scale = 0;
	ed->v.gravity = 0;
	VectorCopy( vec3_origin, ed->v.origin );
	VectorCopy( vec3_origin, ed->v.angles );
	ed->v.nextthink = -1;
	ed->v.solid = SOLID_NOT;
	ed->freetime = sv.time;
}

void ED_Count( void )
{
	int i;
	edict_t *ent;
	int active = 0, models = 0, solid = 0, step = 0;

	for ( i = 0; i < sv.num_edicts; i++ )
	{
		ent = &sv.edicts[i];
		if ( ent->free )
			continue;
		active++;
		if ( ent->v.solid )
			solid++;
		if ( ent->v.model )
			models++;
		if ( ent->v.movetype == MOVETYPE_STEP )
			step++;
	}

	Con_Printf( "num_edicts:%3i\n", sv.num_edicts );
	Con_Printf( "active    :%3i\n", active );
	Con_Printf( "view      :%3i\n", models );
	Con_Printf( "touch     :%3i\n", solid );
	Con_Printf( "step      :%3i\n", step );
}

char *ED_NewString( const char *string )
{
	char *new_s, *new_p;
	int i, l;

	l = Q_strlen( string ) + 1;
	new_s = Hunk_Alloc( l );
	new_p = new_s;
	for ( i = 0; i < l; i++ )
	{
		if ( string[i] == '\\' && i < l - 1 )
		{
			i++;
			if ( string[i] == 'n' )
				*new_p++ = '\n';
			else
				*new_p++ = '\\';
		}
		else
			*new_p++ = string[i];
	}

	return new_s;
}

char *ED_ParseEdict( char *data, edict_t *ent )
{
	qboolean init = false;
	char keyname[256];
	int n;
	ENTITYINIT pEntityInit;
	char *className;
	KeyValueData kvd;
	bool bRes;

	if ( ent != sv.edicts )
		Q_memset( &ent->v, 0, sizeof( ent->v ) );
	InitEntityDLLFields( ent );
	bRes = SuckOutClassname( data, ent );
	if ( !bRes )
	{
		ent->free = true;
		ent->serialnumber++;
		return data;
	}

	pEntityInit = GetEntityInit( pr_strings + ent->v.classname );
	if ( pEntityInit )
	{
		pEntityInit( &ent->v );
		init = true;
	}
	else
	{
		pEntityInit = GetEntityInit( "custom" );
		if ( pEntityInit )
		{
			pEntityInit( &ent->v );
			init = true;

			kvd.szClassName = "custom";
			kvd.szKeyName = "customclass";
			kvd.szValue = pr_strings + ent->v.classname;
			kvd.fHandled = 0;
			gEntityInterface.pfnKeyValue( ent, &kvd );
		}
		else
			Con_DPrintf( "Can't init %s\n", pr_strings + ent->v.classname );
	}

	while ( 1 )
	{
		data = COM_Parse( data );
		if ( com_token[0] == '}' )
			break;
		if ( !data )
			Sys_Error( "ED_ParseEntity: EOF without closing brace" );

		Q_strncpy( keyname, com_token, sizeof( keyname ) - 1 );
		keyname[sizeof( keyname ) - 1] = 0;
		n = Q_strlen( keyname );
		while ( n && keyname[n - 1] == ' ' )
			keyname[--n] = 0;

		data = COM_Parse( data );
		if ( !data )
			Host_Error( "ED_ParseEntity: EOF without closing brace" );
		if ( com_token[0] == '}' )
			Host_Error( "ED_ParseEntity: closing brace without data" );

		className = pr_strings + ent->v.classname;
		if ( className && !Q_strcmp( className, com_token ) )
			continue;

		if ( !Q_strcmp( keyname, "angle" ) )
		{
			float y = Q_atof( com_token );
			if ( y >= 0 )
				snprintf( com_token, sizeof( com_token ), "%f %f %f", ent->v.angles[0], y, ent->v.angles[2] );
			else if ( (int)y == -1 )
				snprintf( com_token, sizeof( com_token ), "-90 0 0" );
			else
				snprintf( com_token, sizeof( com_token ), "90 0 0" );

			Q_strcpy( keyname, "angles" );
		}

		kvd.szClassName = pr_strings + ent->v.classname;
		kvd.szKeyName = keyname;
		kvd.szValue = com_token;
		kvd.fHandled = 0;
		gEntityInterface.pfnKeyValue( ent, &kvd );
	}

	if ( !init )
	{
		ent->free = true;
		ent->serialnumber++;
	}
	return data;
}

void ED_LoadFromFile( char *data )
{
	edict_t *ent = NULL;
	int inhibit = 0;

	gGlobalVariables.time = sv.time;
	while ( 1 )
	{
		data = COM_Parse( data );
		if ( !data )
			break;
		if ( com_token[0] != '{' )
			Host_Error( "ED_LoadFromFile: found %s when expecting {", com_token );

		if ( ent )
			ent = ED_Alloc();
		else
		{
			ent = sv.edicts;
			ReleaseEntityDLLFields( ent );
			InitEntityDLLFields( ent );
		}
		data = ED_ParseEdict( data, ent );
		if ( ent->free )
			continue;

		if ( deathmatch.value && (ent->v.spawnflags & SPAWNFLAG_NOT_DEATHMATCH) )
		{
			ED_Free( ent );
			inhibit++;
			continue;
		}

		if ( !ent->v.classname )
		{
			Con_Printf( "No classname for:\n" );
			ED_Free( ent );
			continue;
		}

		if ( gEntityInterface.pfnSpawn( ent ) < 0 || (ent->v.flags & FL_KILLME) )
			ED_Free( ent );
	}

	Con_DPrintf( "%i entities inhibited\n", inhibit );
}

void PR_Init( void )
{
}

edict_t *EDICT_NUM( int n )
{
	if ( n < 0 || n >= sv.max_edicts )
		Sys_Error( "EDICT_NUM: bad number %i", n );
	return &sv.edicts[n];
}

int NUM_FOR_EDICT( const edict_t *e )
{
	int b = ((byte *)e - (byte *)sv.edicts) / sizeof( edict_t );
	if ( b < 0 || b >= sv.num_edicts )
		Sys_Error( "NUM_FOR_EDICT: bad pointer" );
	return b;
}

static bool SuckOutClassname( char *szInputStream, edict_t *pEdict )
{
	char szKeyName[256];
	KeyValueData kvd;
	char *pszLastString;

	kvd.szClassName = NULL;
	kvd.szKeyName = szKeyName;
	kvd.szValue = "";
	kvd.fHandled = 0;

	do
	{
		pszLastString = szInputStream;
		szInputStream = COM_Parse( szInputStream );
		if ( !szInputStream || com_token[0] == '}' )
			return false;

		Q_strncpy( szKeyName, com_token, sizeof( szKeyName ) - 1 );
		szKeyName[sizeof( szKeyName ) - 1] = 0;
		szInputStream = COM_Parse( szInputStream );
	} while ( szInputStream && Q_strcmp( szKeyName, "classname" ) );

	kvd.szValue = com_token;
	gEntityInterface.pfnKeyValue( pEdict, &kvd );
	if ( !kvd.fHandled )
		Host_Error( "SuckOutClassname: parse error" );
	return true;
}

void ReleaseEntityDLLFields( edict_t *pEdict )
{
	FreeEntPrivateData( pEdict );
}

void InitEntityDLLFields( edict_t *pEdict )
{
	pEdict->v.pContainingEntity = pEdict;
}

void *PvAllocEntPrivateData( edict_t *pEdict, int32 cb )
{
	FreeEntPrivateData( pEdict );
	if ( cb <= 0 )
		return NULL;
	pEdict->pvPrivateData = Mem_Calloc( 1, cb );
	return pEdict->pvPrivateData;
}

void *PvEntPrivateData( edict_t *pEdict )
{
	return pEdict ? pEdict->pvPrivateData : NULL;
}

void FreeEntPrivateData( edict_t *pEdict )
{
	if ( pEdict->pvPrivateData )
	{
		if ( gNewDLLFunctions.pfnOnFreeEntPrivateData )
			gNewDLLFunctions.pfnOnFreeEntPrivateData( pEdict );
		Mem_Free( pEdict->pvPrivateData );
	}
	pEdict->pvPrivateData = NULL;
}

void FreeAllEntPrivateData()
{
	int i;
	for ( i = 0; i < sv.num_edicts; i++ )
		FreeEntPrivateData( &sv.edicts[i] );
}

edict_t *PEntityOfEntOffset( int iEntOffset )
{
	return PROG_TO_EDICT( iEntOffset );
}

int EntOffsetOfPEntity( const edict_t *pEdict )
{
	return (byte *)pEdict - (byte *)sv.edicts;
}

int IndexOfEdict( const edict_t *pEdict )
{
	int index;
	if ( !pEdict )
		return 0;
	index = pEdict - sv.edicts;
	if ( index < 0 || index > sv.max_edicts )
		Sys_Error( "Bad entity in IndexOfEdict()" );
	return index;
}

static edict_t *PEntityOfEntIndexToMaxIndex( int iEntIndex, int iMaxIndex )
{
	if ( iEntIndex >= 0 && iEntIndex < sv.max_edicts )
	{
		edict_t *pEdict = EDICT_NUM( iEntIndex );
		if ( pEdict && !pEdict->free && pEdict->pvPrivateData )
			return pEdict;
		if ( iEntIndex >= iMaxIndex )
			return NULL;
		if ( pEdict->free )
			return NULL;
		return pEdict;
	}
	return NULL;
}

edict_t *PEntityOfEntIndex( int iEntIndex )
{
	return PEntityOfEntIndexToMaxIndex( iEntIndex, svs.maxclients );
}

edict_t *PEntityOfEntIndexAllEntities( int iEntIndex )
{
	return PEntityOfEntIndexToMaxIndex( iEntIndex, svs.maxclients + 1 );
}

const char *SzFromIndex( int iString )
{
	return pr_strings + iString;
}

entvars_t *GetVarsOfEnt( edict_t *pEdict )
{
	return &pEdict->v;
}

edict_t *FindEntityByVars( entvars_t *pvars )
{
	int i;
	for ( i = 0; i < sv.num_edicts; i++ )
	{
		edict_t *pEdict = &sv.edicts[i];
		if ( &pEdict->v == pvars )
			return pEdict;
	}
	return NULL;
}

float CVarGetFloat( const char *szVarName )
{
	return Cvar_VariableValue( (char *)szVarName );
}

const char *CVarGetString( const char *szVarName )
{
	return Cvar_VariableString( (char *)szVarName );
}

cvar_t *CVarGetPointer( const char *szVarName )
{
	return Cvar_FindVar( szVarName );
}

void CVarSetFloat( const char *szVarName, float flValue )
{
	Cvar_SetValue( (char *)szVarName, flValue );
}

void CVarSetString( const char *szVarName, const char *szValue )
{
	Cvar_Set( (char *)szVarName, (char *)szValue );
}

void CVarRegister( cvar_t *pCvar )
{
	if ( pCvar )
	{
		pCvar->flags |= FCVAR_EXTDLL;
		Cvar_RegisterVariable( pCvar );
	}
}

int AllocEngineString( const char *szValue )
{
	return ED_NewString( szValue ) - pr_strings;
}

void SaveSpawnParms( edict_t *pEdict )
{
	int eoffset = NUM_FOR_EDICT( pEdict );
	client_t *client;
	if ( eoffset < 1 || eoffset > svs.maxclients )
		Host_Error( "Entity is not a client" );
	client = &svs.clients[eoffset - 1];
}

void *GetModelPtr( edict_t *pEdict )
{
	if ( !pEdict )
		return NULL;
	return Mod_Extradata( sv.models[pEdict->v.modelindex] );
}
