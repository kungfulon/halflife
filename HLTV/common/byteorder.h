#ifndef BYTEORDER_H
#define BYTEORDER_H
#ifdef _WIN32
#pragma once
#endif

#include "steam/steamtypes.h"

short BigShort( short l );
short LittleShort( short l );
int BigLong( int l );
int LittleLong( int l );
float BigFloat( float l );
float LittleFloat( float l );
short ShortSwap( short l );
short ShortNoSwap( short l );
int32 LongSwap( int32 l );
int32 LongNoSwap( int32 l );
float FloatSwap( float f );
float FloatNoSwap( float f );

#endif // BYTEORDER_H
