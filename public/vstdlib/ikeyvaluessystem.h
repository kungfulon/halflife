#ifndef VSTDLIB_IKEYVALUESSYSTEM_H
#define VSTDLIB_IKEYVALUESSYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "vstdlib.h"
#include <stddef.h>
typedef int HKeySymbol;
#define INVALID_KEY_SYMBOL ( -1 )
class IKeyValuesSystem
{
public:
	virtual void RegisterSizeofKeyValues( size_t ) = 0;
	virtual void *AllocKeyValuesMemory( size_t ) = 0;
	virtual void FreeKeyValuesMemory( void * ) = 0;
	virtual HKeySymbol GetSymbolForString( const char * ) = 0;
	virtual const char *GetStringForSymbol( HKeySymbol ) = 0;
	virtual void AddKeyValuesToMemoryLeakList( void *, HKeySymbol ) = 0;
	virtual void RemoveKeyValuesFromMemoryLeakList( void * ) = 0;
	virtual HKeySymbol GetSymbolForStringEx( const char *, const char ** ) = 0;
};

VSTDLIB_INTERFACE IKeyValuesSystem *KeyValuesSystem();

#endif // VSTDLIB_IKEYVALUESSYSTEM_H
