#ifndef TIER0_COMMONMACROS_H
#define TIER0_COMMONMACROS_H
#ifdef _WIN32
#pragma once
#endif

inline bool IsPowerOfTwo( int value )
{
	return value > 0 && !( value & ( value - 1 ) );
}

#endif // TIER0_COMMONMACROS_H
