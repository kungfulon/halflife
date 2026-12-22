
#ifndef TIER0_BASETYPES_H
#define TIER0_BASETYPES_H
#ifdef _WIN32
#pragma once
#endif
typedef float vec_t;
// The original i386 implementation uses a 32-bit unsigned long for float bits.
inline unsigned long &FloatBits( vec_t &f )
{
	return *(unsigned long *)&f;
}
inline vec_t BitsToFloat( unsigned long i )
{
	return *(vec_t *)&i;
}
inline float FloatMakePositive( vec_t f )
{
	return BitsToFloat( FloatBits( f ) & 0x7fffffffUL );
}
#endif
