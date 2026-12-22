#ifndef TIER0_TESTTHREAD_H
#define TIER0_TESTTHREAD_H
#ifdef _WIN32
#pragma once
#endif

#include "platform.h"
typedef void ( *TestFunc )( void * );
PLATFORM_INTERFACE void Test_RunTest( TestFunc func, void *pvArg );
PLATFORM_INTERFACE void Test_RunFrame();
PLATFORM_INTERFACE void TestThread_Yield();
PLATFORM_INTERFACE void Test_SetFailed();
PLATFORM_INTERFACE bool Test_HasFailed();
PLATFORM_INTERFACE bool Test_HasFinished();
PLATFORM_INTERFACE bool Test_IsActive();
PLATFORM_INTERFACE void Test_TerminateThread();

#endif // TIER0_TESTTHREAD_H
