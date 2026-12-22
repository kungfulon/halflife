#ifndef STEAMCOMMON_H
#define STEAMCOMMON_H
#ifdef _WIN32
#pragma once
#endif

#ifdef __cplusplus
typedef unsigned int SteamHandle_t;
typedef void *SteamUserIDTicketValidationHandle_t;
typedef unsigned int SteamCallHandle_t;

const SteamHandle_t STEAM_INVALID_HANDLE = 0;
const SteamCallHandle_t STEAM_INVALID_CALL_HANDLE = 0;
const SteamUserIDTicketValidationHandle_t STEAM_INACTIVE_USERIDTICKET_VALIDATION_HANDLE = 0;
const unsigned int STEAM_USE_LATEST_VERSION = -1;
#endif

typedef enum
{
	eSteamErrorNone = 0,
	eSteamErrorUnknown = 1,
	eSteamErrorLibraryNotInitialized = 2,
	eSteamErrorLibraryAlreadyInitialized = 3,
	eSteamErrorConfig = 4,
	eSteamErrorContentServerConnect = 5,
	eSteamErrorBadHandle = 6,
	eSteamErrorHandlesExhausted = 7,
	eSteamErrorBadArg = 8,
	eSteamErrorNotFound = 9,
	eSteamErrorRead = 10,
	eSteamErrorEOF = 11,
	eSteamErrorSeek = 12,
	eSteamErrorCannotWriteNonUserConfigFile = 13,
	eSteamErrorCacheOpen = 14,
	eSteamErrorCacheRead = 15,
	eSteamErrorCacheCorrupted = 16,
	eSteamErrorCacheWrite = 17,
	eSteamErrorCacheSession = 18,
	eSteamErrorCacheInternal = 19,
	eSteamErrorCacheBadApp = 20,
	eSteamErrorCacheVersion = 21,
	eSteamErrorCacheBadFingerPrint = 22,
	eSteamErrorNotFinishedProcessing = 23,
	eSteamErrorNothingToDo = 24,
	eSteamErrorCorruptEncryptedUserIDTicket = 25,
	eSteamErrorSocketLibraryNotInitialized = 26,
	eSteamErrorFailedToConnectToUserIDTicketValidationServer = 27,
	eSteamErrorBadProtocolVersion = 28,
	eSteamErrorReplayedUserIDTicketFromClient = 29,
	eSteamErrorReceiveResultBufferTooSmall = 30,
	eSteamErrorSendFailed = 31,
	eSteamErrorReceiveFailed = 32,
	eSteamErrorReplayedReplyFromUserIDTicketValidationServer = 33,
	eSteamErrorBadSignatureFromUserIDTicketValidationServer = 34,
	eSteamErrorValidationStalledSoAborted = 35,
	eSteamErrorInvalidUserIDTicket = 36,
	eSteamErrorClientLoginRateTooHigh = 37,
	eSteamErrorClientWasNeverValidated = 38,
	eSteamErrorInternalSendBufferTooSmall = 39,
	eSteamErrorInternalReceiveBufferTooSmall = 40,
	eSteamErrorUserTicketExpired = 41,
	eSteamErrorCDKeyAlreadyInUseOnAnotherClient = 42,
	eSteamErrorNotLoggedIn = 101,
	eSteamErrorAlreadyExists = 102,
	eSteamErrorAlreadySubscribed = 103,
	eSteamErrorNotSubscribed = 104,
	eSteamErrorAccessDenied = 105,
	eSteamErrorFailedToCreateCacheFile = 106,
	eSteamErrorCallStalledSoAborted = 107,
	eSteamErrorEngineNotRunning = 108,
	eSteamErrorEngineConnectionLost = 109,
	eSteamErrorLoginFailed = 110,
	eSteamErrorAccountPending = 111,
	eSteamErrorCacheWasMissingRetry = 112,
	eSteamErrorLocalTimeIncorrect = 113,
	eSteamErrorCacheNeedsDecryption = 114,
	eSteamErrorAccountDisabled = 115,
	eSteamErrorCacheNeedsRepair = 116,
	eSteamErrorRebootRequired = 117,
	eSteamErrorNetwork = 200,
	eSteamErrorOffline = 201,
} ESteamError;

typedef enum
{
	eNoDetailedErrorAvailable = 0,
	eStandardCerrno = 1,
	eWin32LastError = 2,
	eWinSockLastError = 3,
	eDetailedPlatformErrorCount = 4,
} EDetailedPlatformErrorType;

typedef struct
{
	ESteamError eSteamError;
	EDetailedPlatformErrorType eDetailedErrorType;
	int nDetailedErrorCode;
	char szDesc[255];
} TSteamError;

typedef struct TSteamProgress
{
	int bValid;
	unsigned int uPercentDone;
	char szProgress[255];
} TSteamProgress;

#include "steam/steamtypes.h"

typedef unsigned short SteamInstanceID_t;
typedef uint64 SteamLocalUserID_t;

#define INCLUDED_STEAM2_USERID_STRUCTS
typedef struct
{
	unsigned int Low32bits;
	unsigned int High32bits;
} TSteamSplitLocalUserID;

typedef struct
{
	SteamInstanceID_t m_SteamInstanceID;
	union
	{
		SteamLocalUserID_t As64bits;
		TSteamSplitLocalUserID Split;
	} m_SteamLocalUserID;
} TSteamGlobalUserID;

#endif // STEAMCOMMON_H
