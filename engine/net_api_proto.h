#ifndef HL_ENGINE_NET_API_PROTO_H
#define HL_ENGINE_NET_API_PROTO_H

#ifdef __cplusplus
extern "C" {
#endif

void Net_APIInit( void );
void Net_APIShutDown( void );

void Net_APICheckTimeouts( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_NET_API_PROTO_H
