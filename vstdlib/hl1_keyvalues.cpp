#include <IKeyValues.h>

IKeyValues *g_pKeyValuesInterface;

IKeyValues *keyvalues()
{
	return g_pKeyValuesInterface;
}
