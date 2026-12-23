#ifndef HLSDK_STRICMP_H
#define HLSDK_STRICMP_H

#ifdef _WIN32
#include <string.h>
#define stricmp _stricmp
#define strnicmp _strnicmp
#else
#include <strings.h>
// The SDK's Linux makefiles already supply these aliases.
#ifndef stricmp
#define stricmp strcasecmp
#endif
#ifndef strnicmp
#define strnicmp strncasecmp
#endif
#endif

#endif // HLSDK_STRICMP_H
