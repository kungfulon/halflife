#ifndef FILESYSTEM_HELPERS_H
#define FILESYSTEM_HELPERS_H
#ifdef _WIN32
#pragma once
#endif

#include "characterset.h"

const char *ParseFile( const char *pFileBytes, char *pToken, bool *pWasQuoted, characterset_t *charset );
char *ParseFile( char *pFileBytes, char *pToken, bool *pWasQuoted );

#endif // FILESYSTEM_HELPERS_H
