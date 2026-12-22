#ifndef UNICODEFILEHELPERS_H
#define UNICODEFILEHELPERS_H
#ifdef _WIN32
#pragma once
#endif

#include "basetypes.h"

class CUtlBuffer;

ucs2 *AdvanceOverWhitespace( ucs2 *Start );
// tokenBufferSize counts payload characters. Reserve one more for the terminator.
ucs2 *ReadUnicodeToken( ucs2 *start, ucs2 *token, int tokenBufferSize, bool &quoted );
ucs2 *ReadToEndOfLine( ucs2 *start );

void WriteUnicodeString( CUtlBuffer &buf, const wchar_t *string, bool addQuotes );
void WriteAsciiStringAsUnicode( CUtlBuffer &buf, const char *string, bool addQuotes );

#endif // UNICODEFILEHELPERS_H
