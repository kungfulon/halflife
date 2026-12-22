#ifndef HL_ISTEAMGAMESERVER_C_API_H
#define HL_ISTEAMGAMESERVER_C_API_H

#include "archtypes.h"

#ifdef __cplusplus
extern "C" bool ISteamApps_BIsSubscribedApp( uint32 appid );
#else
// The i386 C caller tests the low byte of the C++ bool for nonzero.
unsigned char ISteamApps_BIsSubscribedApp( uint32 appid );
#endif

#endif
