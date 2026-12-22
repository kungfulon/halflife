#include <vstdlib/stringnormalize.h>

void CStringNormalization::Initialize() {}

// Both Linux overloads return zero without touching the output buffer.
int CStringNormalization::Normalize( bool bAggressive, const wchar_t *pchSrc, wchar_t *pchDest, int cchDest )
{
	return 0;
}

int CStringNormalization::Normalize( bool bAggressive, const char *pchSrc, char *pchDest, int cchDest )
{
	return 0;
}

void CStringNormalization::ValidateStatics( CValidator &validator, char *pchName ) {}

bool CStringNormalization::Test_BValidateStructures()
{
	return false;
}
