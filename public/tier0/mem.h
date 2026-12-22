#ifndef TIER0_MEM_H
#define TIER0_MEM_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"
#include <stddef.h>
PLATFORM_INTERFACE void *MemAllocScratch( int nMemSize );
PLATFORM_INTERFACE void MemFreeScratch();
PLATFORM_INTERFACE void ZeroMemory( void *mem, size_t length );

#endif // TIER0_MEM_H
