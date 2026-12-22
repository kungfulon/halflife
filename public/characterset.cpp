#include "characterset.h"
#include <string.h>

void CharacterSetBuild( characterset_t *pSetBuffer, const char *pszSetString )
{
	if ( !pSetBuffer || !pszSetString ) return;
	memset( pSetBuffer, 0, sizeof( *pSetBuffer ) );
	int i;
	for ( i = 0; pszSetString[i]; ++i )
	{
		pSetBuffer->set[(int)pszSetString[i]] = 1;
	}
}
