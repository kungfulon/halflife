#include <string.h>
#include <stdlib.h>
#include "buildnum.h"

int Q_strncasecmp( const char *s1, const char *s2, int n );

char *date = ENGINE_BUILD_DATE;
char *mon[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
char mond[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

int build_number( void )
{
	int m, d = 0, y;
	static int b = 0;

	if ( b )
		return b;

	for ( m = 0; m < 11; m++ )
	{
		if ( !Q_strncasecmp( date, mon[m], 3 ) )
			break;
		d += mond[m];
	}
	d += atoi( date + 4 ) - 1;
	y = atoi( date + 7 ) - 1900;
	b = d + (int)( ( y - 1 ) * 365.25 );

	if ( !( y % 4 ) && m > 1 )
		b++;
	b -= 34995;
	return b;
}
