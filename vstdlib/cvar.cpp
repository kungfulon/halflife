#include "../common/compiler.h"
#include <icvar.h>
#include <tier1/convar.h>
#include <vstdlib/icommandline.h>
#include <vstdlib/strtools.h>
#include <tier0/dbg.h>
#include HLSDK_ALLOCA_HEADER
#include <string.h>

class CDefaultCvar : public ICvar
{
	FnChangeCallback m_fnGlobalChangeCallback;

public:
	virtual bool Connect( CreateInterfaceFn );
	virtual void Disconnect( void );
	virtual void *QueryInterface( const char * );
	virtual void Shutdown( void );
	virtual void RegisterConCommandBase( ConCommandBase * );
	virtual const char *GetCommandLineValue( const char * );
	virtual ConVar *FindVar( const char * );
	virtual const ConVar *FindVar( const char * ) const;
	virtual ConCommandBase *GetCommands( void );
	virtual void UnlinkVariables( int ) {}
	virtual void InstallGlobalChangeCallback( FnChangeCallback );
	virtual void CallGlobalChangeCallback( ConVar *, const char * );
};

static CDefaultCvar s_Cvar;
CDefaultCvar *pCV = &s_Cvar;
static ICvar *g_pCustomICvarIF = pCV;

void SetCVarIF( ICvar *pCVarIF )
{
	if ( !pCVarIF )
		pCVarIF = pCV;
	g_pCustomICvarIF = pCVarIF;
}

ICvar *GetCVarIF()
{
	return g_pCustomICvarIF;
}

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CDefaultCvar, ICvar, VENGINE_CVAR_INTERFACE_VERSION, s_Cvar );

CreateInterfaceFn VStdLib_GetICVarFactory()
{
	return Sys_GetFactoryThis();
}

bool CDefaultCvar::Connect( CreateInterfaceFn factory )
{
	return true;
}

void CDefaultCvar::Disconnect() {}

void CDefaultCvar::Shutdown() {}

void *CDefaultCvar::QueryInterface( const char *pInterfaceName )
{
	if ( !Q_strncmp( pInterfaceName, VENGINE_CVAR_INTERFACE_VERSION, sizeof( VENGINE_CVAR_INTERFACE_VERSION ) ) )
		return this;
	return NULL;
}

const ConVar *CDefaultCvar::FindVar( const char *var_name ) const
{
	const ConCommandBase *var = ConCommandBase::FindCommand( var_name );
	if ( !var || var->IsCommand() )
		return NULL;
	return (const ConVar *)var;
}

ConVar *CDefaultCvar::FindVar( const char *var_name )
{
	const ConCommandBase *var = ConCommandBase::FindCommand( var_name );
	if ( !var || var->IsCommand() )
		return NULL;
	return (ConVar *)var;
}

void CDefaultCvar::RegisterConCommandBase( ConCommandBase *variable )
{
	if ( variable->GetNext() )
		return;
	if ( variable->IsRegistered() )
		return;
	const ConCommandBase *pOther = GetCVarIF()->FindVar( variable->GetName() );
	if ( pOther )
	{
		if ( variable->IsCommand() || pOther->IsCommand() )
		{
			Warning( "WARNING: unable to link %s and %s because one or more is a ConCommand.\n", variable->GetName(),
			    pOther->GetName() );
		}
		else
			( (ConVar *)variable )->m_pParent = ( (ConVar *)pOther )->m_pParent;
		return;
	}
	ConCommandBase::AddToList( variable );
}

const char *CDefaultCvar::GetCommandLineValue( const char *pVariableName )
{
	int nLen = strlen( pVariableName );
	// This temporary name is retained by the original command registry.
	char *pSearch = (char *)HLSDK_ALLOCA( nLen + 2 );
	pSearch[0] = '+';
	memcpy( pSearch + 1, pVariableName, nLen + 1 );
	HParam hParam = CommandLine()->RegisterParam( pSearch, "CDefaultCvar cvar" );
	return CommandLine()->ParmValue( hParam, (const char *)NULL );
}

ConCommandBase *CDefaultCvar::GetCommands()
{
	return (ConCommandBase *)ConCommandBase::GetCommands();
}

void CDefaultCvar::InstallGlobalChangeCallback( FnChangeCallback callback )
{
	m_fnGlobalChangeCallback = callback;
}

void CDefaultCvar::CallGlobalChangeCallback( ConVar *var, const char *pOldString )
{
	if ( m_fnGlobalChangeCallback )
		m_fnGlobalChangeCallback( var, pOldString );
}
