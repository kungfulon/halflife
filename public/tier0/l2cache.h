#ifndef TIER0_L2CACHE_H
#define TIER0_L2CACHE_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"
class P4Event_BSQ_cache_reference;
PLATFORM_INTERFACE void InitPME();
PLATFORM_INTERFACE void ShutdownPME();

class CL2Cache
{
	int m_nID;
	P4Event_BSQ_cache_reference *m_pL2CacheEvent;
	int64 m_i64Start;
	int64 m_i64End;
	int m_iL2CacheMissCount;

public:
	CL2Cache( void );
	~CL2Cache( void );
	void Start( void );
	void End( void );
	int GetL2CacheMisses( void ) { return m_iL2CacheMissCount; }
};

#endif // TIER0_L2CACHE_H
