#ifndef VSTDLIB_ICOMMANDLINE_H
#define VSTDLIB_ICOMMANDLINE_H
#ifdef _WIN32
#pragma once
#endif

#include "vstdlib.h"
class CValidator;
typedef int HParam;
class ICommandLine
{
public:
	virtual void CreateCmdLine( const char * ) = 0;
	virtual void CreateCmdLine( int, char ** ) = 0;
	virtual const char *GetCmdLine( void ) const = 0;
	virtual const char *CheckParm( HParam, const char ** = 0 ) const = 0;
	virtual void RemoveParm( HParam ) = 0;
	virtual void AppendParm( HParam, const char * ) = 0;
	virtual const char *ParmValue( HParam, const char * ) const = 0;
	virtual int ParmValue( HParam, int ) const = 0;
	virtual float ParmValue( HParam, float ) const = 0;
	virtual int ParmCount( void ) const = 0;
	virtual int FindParm( HParam ) const = 0;
	virtual const char *GetParm( int ) const = 0;
	virtual HParam RegisterParam( const char *, const char * ) = 0;
	virtual void PrintCommandHelp( void ) = 0;
	virtual void Validate( CValidator &, char * ) = 0;
};

VSTDLIB_INTERFACE ICommandLine *CommandLine();

class VSTDLIB_CLASS CCommandLineParam
{
	HParam m_hParam;

public:
	CCommandLineParam( const char *, const char * );
	~CCommandLineParam( void );
	bool Exists()
	{
		return CommandLine()->CheckParm( m_hParam ) != 0;
	}
	HParam GetHParam()
	{
		return m_hParam;
	}
};

#endif // VSTDLIB_ICOMMANDLINE_H
