#ifndef HL_ENGINE_TMESSAGE_H
#define HL_ENGINE_TMESSAGE_H

#include "Sequence.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_NETWORK_MESSAGES 4

extern client_textmessage_t gNetworkTextMessage[4];
extern char gNetworkTextMessageBuffer[4][512];
extern const char *gNetworkMessageNames[4];
void SetDemoMessage( const char *pszMessage, float fFadeInTime, float fFadeOutTime, float fHoldTime );
void TextMessageInit( void );
void TextMessageShutdown( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_TMESSAGE_H
