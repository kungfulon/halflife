#ifndef RANDOM_H
#define RANDOM_H
#ifdef _WIN32
#pragma once
#endif

#include "steam/steamtypes.h"

void SeedRandomNumberGenerator( long lSeed );
int32 ran1();
float fran1();
float RandomFloat( float flLow, float flHigh );
int32 RandomLong( int32 lLow, int32 lHigh );

#endif // RANDOM_H
