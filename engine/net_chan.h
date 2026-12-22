#ifndef HL_ENGINE_NET_CHAN_H
#define HL_ENGINE_NET_CHAN_H

#include "net.h"

#ifdef __cplusplus
extern "C" {
#endif

qboolean Netchan_CompressPacket( sizebuf_t *chan );
void Netchan_AddBufferToList( fragbuf_t **pplist, fragbuf_t *pbuf );
void Netchan_AddFragbufToTail( fragbufwaiting_t *wait, fragbuf_t *buf );
fragbuf_t *Netchan_AllocFragbuf( void );
void Netchan_CheckForCompletion( netchan_t *chan, int stream, int intotalbuffers );
void Netchan_ClearFragbufs( fragbuf_t **ppbuf );
void Netchan_ClearFragments( netchan_t *chan );
void Netchan_CreateFragments_( qboolean server, netchan_t *chan, sizebuf_t *msg );
qboolean Netchan_DecompressPacket( sizebuf_t *chan );
fragbuf_t *Netchan_FindBufferById( fragbuf_t **pplist, int id, qboolean allocate );
void Netchan_FlushIncoming( netchan_t *chan, int stream );
qboolean Netchan_IsReceiving( netchan_t *chan );
qboolean Netchan_IsSending( netchan_t *chan );
void Netchan_OutOfBand( netsrc_t sock, netadr_t adr, int length, byte *data );
void Netchan_UnlinkFragment( fragbuf_t *buf, fragbuf_t **list );
void Netchan_UpdateFlow( netchan_t *chan );
void Netchan_UpdateProgress( netchan_t *chan );
qboolean Netchan_Validate( netchan_t *chan, qboolean *frag_message, unsigned int *fragid, int *frag_offset, int *frag_length );
extern cvar_t net_log;
extern cvar_t net_showpackets;
extern cvar_t net_showdrop;
extern cvar_t net_drawslider;
extern cvar_t net_chokeloopback;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_NET_CHAN_H
