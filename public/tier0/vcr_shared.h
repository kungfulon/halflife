#ifndef TIER0_VCR_SHARED_H
#define TIER0_VCR_SHARED_H
#ifdef _WIN32
#pragma once
#endif

typedef enum
{
	VCREvent_Sys_FloatTime = 0,
	VCREvent_recvfrom = 1,
	VCREvent_SyncToken = 2,
	VCREvent_GetCursorPos = 3,
	VCREvent_SetCursorPos = 4,
	VCREvent_ScreenToClient = 5,
	VCREvent_Cmd_Exec = 6,
	VCREvent_CmdLine = 7,
	VCREvent_RegOpenKeyEx = 8,
	VCREvent_RegSetValueEx = 9,
	VCREvent_RegQueryValueEx = 10,
	VCREvent_RegCreateKeyEx = 11,
	VCREvent_RegCloseKey = 12,
	VCREvent_PeekMessage = 13,
	VCREvent_GameMsg = 14,
	VCREvent_GetNumberOfConsoleInputEvents = 15,
	VCREvent_ReadConsoleInput = 16,
	VCREvent_GetKeyState = 17,
	VCREvent_recv = 18,
	VCREvent_send = 19,
	VCREvent_Generic = 20,
	VCREvent_CreateThread = 21,
	VCREvent_WaitForSingleObject = 22,
	VCREvent_EnterCriticalSection = 23,
	VCREvent_Time = 24,
	VCREvent_LocalTime = 25,
	VCREvent_GenericString = 26,
	VCREvent_NUMEVENTS = 27,
} VCREvent;

#endif // TIER0_VCR_SHARED_H
