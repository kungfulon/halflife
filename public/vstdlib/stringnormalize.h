#ifndef VSTDLIB_STRINGNORMALIZE_H
#define VSTDLIB_STRINGNORMALIZE_H
#ifdef _WIN32
#pragma once
#endif

#include "vstdlib.h"
class CValidator;
class VSTDLIB_CLASS CStringNormalization
{
	static bool m_bInitialized;

public:
	static void Initialize( void );
	static int Normalize( bool, const wchar_t *, wchar_t *, int );
	static int Normalize( bool, const char *, char *, int );
	static void ValidateStatics( CValidator &, char * );
	static bool Test_BValidateStructures( void );
};

#endif // VSTDLIB_STRINGNORMALIZE_H
