#include <tier0/minidump.h>

void WriteMiniDump( const char *pchMsg, const char *pchFile, int nLine ) {}

void CatchAndWriteMiniDump( FnWMain pfn, int argc, tchar **argv )
{
	pfn( argc, argv );
}

void CatchAndWriteMiniDumpForVoidPtrFn( FnVoidPtrFn pfn, void *pv, bool bExitQuietly )
{
	pfn( pv );
}
