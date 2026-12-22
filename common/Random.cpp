#include "Random.h"
#include <time.h>

static int32 idum;

void SeedRandomNumberGenerator( long lSeed )
{
	if ( lSeed ) idum = lSeed;
	else idum = -time( NULL );
	if ( idum > 1000 ) idum = -idum;
	else if ( idum >= -999 ) idum -= 22261048;
}

int32 ran1()
{
	int j;
	int32 k;
	static int32 iy;
	static int32 iv[32];
	if ( idum <= 0 || !iy )
	{
		idum = (int32)( -(uint32)idum );
		if ( idum < 1 ) idum = 1;
		for ( j = 39; j >= 0; --j )
		{
			k = idum / 127773;
			idum = 16807 * ( idum - k * 127773 ) - 2836 * k;
			if ( idum < 0 ) idum += 2147483647;
			if ( j < 32 ) iv[j] = idum;
		}
		iy = iv[0];
	}
	k = idum / 127773;
	idum = 16807 * ( idum - k * 127773 ) - 2836 * k;
	if ( idum < 0 ) idum += 2147483647;
	j = iy / 67108864;
	iy = iv[j];
	iv[j] = idum;
	return iy;
}

float fran1()
{
	float temp = ran1() * ( 1.0f / 2147483647 );
	return temp > 0.99999988 ? 0.99999988f : temp;
}

float RandomFloat( float flLow, float flHigh )
{
	if ( !idum ) SeedRandomNumberGenerator( 0 );
	float fl = fran1();
	return fl * ( flHigh - flLow ) + flLow;
}

int32 RandomLong( int32 lLow, int32 lHigh )
{
	if ( !idum ) SeedRandomNumberGenerator( 0 );
	uint32 n = (uint32)lHigh - (uint32)lLow + 1;
	if ( (int32)( (uint32)lHigh - (uint32)lLow ) < 0 ) return lLow;
	uint32 maxAcceptable = 0x7FFFFFFF - ( 0x80000000u % n );
	uint32 x;
	do
	{
		x = ran1();
	}
	while ( x > maxAcceptable );
	return lLow + ( x % n );
}
