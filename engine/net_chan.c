#define HL_ENGINE_CORE_ONLY

#include "engine_common.h"
#include "engine_files.h"
#include "conprint.h"
#include "sys.h"
#include "mem.h"
#include "cmd_internal.h"
#include "cvar.h"
#include "host.h"
#include "server.h"
#include "client.h"
#include "client_api.h"
#include "delta.h"
#include "inst_baseline.h"
#include "net_chan.h"
#include "info.h"
#include "bzlib.h"
#include "../common/stricmp.h"

extern cvar_t scr_downloading;
#ifdef HW_ENGINE
extern cvar_t cl_allow_download;
#endif
extern modfuncs_t g_modfuncs;
qboolean IsSafeFileToDownload( const char *filename );

#define MAX_UDP_PACKET 6037
#define MAX_STREAMS 2
#define FRAG_NORMAL_STREAM 0
#define FRAG_FILE_STREAM 1
#define FRAG_GETID(f) ( ( (f) >> 16 ) & 0xffff )
#define FRAG_GETCOUNT(f) ( (f) & 0xffff )
#define FRAG_MAKEID(id, count) ( ( (id) << 16 ) | (count) )

int net_drop;
cvar_t net_log = { "net_log", "0" };
cvar_t net_showpackets = { "net_showpackets", "0" };
cvar_t net_showdrop = { "net_showdrop", "0" };
cvar_t net_drawslider = { "net_drawslider", "0" };
cvar_t net_chokeloopback = { "net_chokeloop", "0" };
cvar_t sv_filetransfercompression = { "sv_filetransfercompression", "1" };
cvar_t sv_filetransfermaxsize = { "sv_filetransfermaxsize", "10485760" };

void Netchan_UnlinkFragment( fragbuf_t *buf, fragbuf_t **list )
{
	fragbuf_t *search;

	if ( !list )
	{
		Con_Printf( "Netchan_UnlinkFragment:  Asked to unlink fragment from empty list, ignored\n" );
		return;
	}
	if ( *list == buf )
	{
		*list = buf->next;
		Mem_Free( buf );
		return;
	}
	for ( search = *list; search->next; search = search->next )
	{
		if ( search->next == buf )
		{
			search->next = buf->next;
			Mem_Free( buf );
			return;
		}
	}
	Con_Printf( "Netchan_UnlinkFragment:  Couldn't find fragment\n" );
}

void Netchan_OutOfBand( netsrc_t sock, netadr_t adr, int length, byte *data )
{
	sizebuf_t send;
	byte send_buf[MAX_UDP_PACKET];

	send.buffername = "Netchan_OutOfBand";
	send.data = send_buf;
	send.maxsize = sizeof( send_buf );
	send.cursize = 0;
	send.flags = FSB_ALLOWOVERFLOW;
	MSG_WriteLong( &send, -1 );
	SZ_Write( &send, data, length );
	if ( !cls.demoplayback )
		NET_SendPacket( sock, send.cursize, send.data, adr );
}

void Netchan_OutOfBandPrint( netsrc_t sock, netadr_t adr, char *format, ... )
{
	va_list argptr;
	static char string[8192];

	va_start( argptr, format );
	vsnprintf( string, sizeof( string ), format, argptr );
	va_end( argptr );
	Netchan_OutOfBand( sock, adr, Q_strlen( string ) + 1, (byte *)string );
}

void Netchan_ClearFragbufs( fragbuf_t **ppbuf )
{
	fragbuf_t *buf, *n;
	if ( !ppbuf )
		return;

	for ( buf = *ppbuf; buf; buf = n )
	{
		n = buf->next;
		Mem_Free( buf );
	}
	*ppbuf = NULL;
}

void Netchan_ClearFragments( netchan_t *chan )
{
	int i;

	for ( i = 0; i < MAX_STREAMS; i++ )
	{
		fragbufwaiting_t *wait, *next;
		for ( wait = chan->waitlist[i]; wait; wait = next )
		{
			next = wait->next;
			Netchan_ClearFragbufs( &wait->fragbufs );
			Mem_Free( wait );
		}
		chan->waitlist[i] = NULL;
		Netchan_ClearFragbufs( &chan->fragbufs[i] );
		Netchan_FlushIncoming( chan, i );
	}
}

void Netchan_Clear( netchan_t *chan )
{
	int i;
	Netchan_ClearFragments( chan );
	if ( chan->reliable_length )
	{
		Con_DPrintf( "Netchan_Clear() : reliable length not 0, reliable_sequence: %d, incoming_reliable_acknowledged: %d\n",
			chan->reliable_length, chan->incoming_reliable_acknowledged );
		chan->reliable_sequence ^= 1;
		chan->reliable_length = 0;
	}
	chan->cleartime = 0;
	for ( i = 0; i < MAX_STREAMS; i++ )
	{
		chan->reliable_fragid[i] = 0;
		chan->reliable_fragment[i] = 0;
		chan->fragbufcount[i] = 0;
		chan->frag_startpos[i] = 0;
		chan->frag_length[i] = 0;
		chan->incomingready[i] = false;
	}
	if ( chan->tempbuffer )
	{
		Mem_Free( chan->tempbuffer );
		chan->tempbuffer = NULL;
	}
	chan->tempbuffersize = 0;
}

void Netchan_Setup(netsrc_t socketnumber, netchan_t *chan, netadr_t adr, int player_slot, void *connection_status, qboolean (*pfnNetchan_Blocksize)(void *))
{
	Netchan_Clear( chan );
	Q_memset( chan, 0, sizeof( *chan ) );
	chan->player_slot = player_slot + 1;
	chan->sock = socketnumber;
	chan->remote_address = adr;
	chan->last_received = realtime;
	chan->connect_time = realtime;

	chan->message.data = chan->message_buf;
	chan->message.flags = FSB_ALLOWOVERFLOW;
	chan->message.maxsize = sizeof( chan->message_buf );
	chan->message.buffername = "netchan->message";
	chan->rate = 30000;
	chan->outgoing_sequence = 1;
	chan->connection_status = connection_status;
	chan->pfnNetchan_Blocksize = (int (*)( void * ))pfnNetchan_Blocksize;
}

qboolean Netchan_CanPacket( netchan_t *chan )
{
	if ( !net_chokeloopback.value && chan->remote_address.type == NA_LOOPBACK )
	{
		chan->cleartime = realtime;
		return true;
	}
	return chan->cleartime < realtime;
}

void Netchan_UpdateFlow( netchan_t *chan )
{
	int flow, start, i;
	int bytes = 0;
	float faccumulatedtime = 0;
	flow_t *pflow;
	flowstats_t *pstat, *pprev;

	if ( !chan )
		return;

	for ( flow = 0; flow < 2; flow++ )
	{
		pflow = &chan->flow[flow];
		if ( realtime - pflow->nextcompute < 0.1 )
			continue;
		pflow->nextcompute = realtime + 0.1;

		start = pflow->current - 1;
		pprev = &pflow->stats[start & 31];
		for ( i = 1; i < 16; i++ )
		{
			pstat = &pflow->stats[( start - i ) & 31];

			bytes += pstat->size;
			faccumulatedtime += pprev->time - pstat->time;
			pprev = pstat;
		}

		if ( faccumulatedtime == 0.0 )
			pflow->kbytespersec = 0;
		else
		{
			pflow->kbytespersec = bytes / faccumulatedtime;
			pflow->kbytespersec /= 1024.0;
		}

		pflow->avgkbytespersec = ( 2.0 / 3.0 ) * pflow->avgkbytespersec +
			( 1.0 - 2.0 / 3.0 ) * pflow->kbytespersec;
	}
}

void Netchan_Transmit( netchan_t *chan, int length, byte *data )
{
	sizebuf_t send;
	byte send_buf[MAX_UDP_PACKET];
	qboolean send_reliable, send_reliable_fragment, send_resending = false;
	int max_send_size;
	unsigned int w1, w2;
	int i, j;
	float fRate;

	send.buffername = "Netchan_Transmit";
	send.data = send_buf;
	send.maxsize = sizeof( send_buf );
	send.cursize = 0;
	send.flags = 0;
	if ( chan->message.flags & FSB_OVERFLOWED )
	{
		Con_Printf( "%s:Outgoing message overflow\n", NET_AdrToString( chan->remote_address ) );
		return;
	}

	send_reliable = false;
	if ( chan->incoming_acknowledged > chan->last_reliable_sequence &&
		 chan->incoming_reliable_acknowledged != chan->reliable_sequence )
	{
		send_reliable = true;
		send_resending = true;
	}

	if ( !chan->reliable_length )
	{
		qboolean send_frag = false;
		fragbuf_t *pbuf;
		int send_from_frag[MAX_STREAMS] = { 0, 0 };
		int send_from_regular = 0;

		Netchan_FragSend( chan );
		send_from_regular = chan->message.cursize != 0;
		for ( i = 0; i < MAX_STREAMS; i++ )
		{
			if ( chan->fragbufs[i] )
			{
				send_from_frag[i] = 1;
			}
		}

		if ( send_from_regular && send_from_frag[FRAG_NORMAL_STREAM] )
		{
			if ( chan->message.cursize > 1200 )
			{
				Netchan_CreateFragments( chan != &cls.netchan, chan, &chan->message );
				chan->message.cursize = 0;
			}
			send_from_regular = 0;
		}

		for ( i = 0; i < MAX_STREAMS; i++ )
		{
			chan->frag_startpos[i] = 0;
			chan->reliable_fragment[i] = 0;
			chan->reliable_fragid[i] = 0;
			chan->frag_length[i] = 0;
		}
		for ( i = 0; i < MAX_STREAMS; i++ )
		{
			if ( send_from_frag[i] )
				send_frag = true;
		}
		if ( send_from_regular || send_frag )
		{
			chan->reliable_sequence ^= 1;
			send_reliable = true;
		}
		if ( send_from_regular )
		{
			Q_memcpy( chan->reliable_buf, chan->message_buf, chan->message.cursize );
			chan->reliable_length = chan->message.cursize;
			chan->message.cursize = 0;
			for ( i = 0; i < MAX_STREAMS; i++ )
				chan->frag_startpos[i] = chan->reliable_length;
		}

		for ( i = 0; i < MAX_STREAMS; i++ )
		{
			int fragment_size;
			extern int host_framecount;

			pbuf = chan->fragbufs[i];
			if ( !pbuf )
				continue;
			fragment_size = pbuf->frag_message.cursize;
			if ( pbuf->isfile && !pbuf->isbuffer )
				fragment_size = pbuf->size;
			if ( !send_from_frag[i] || chan->reliable_length + fragment_size >= 1200 )
				continue;

			chan->reliable_fragid[i] = FRAG_MAKEID( pbuf->bufferid, chan->fragbufcount[i] & 0xffff );
			if ( pbuf->isfile && !pbuf->isbuffer )
			{
				FileHandle_t hfile;
				if ( pbuf->iscompressed )
				{
					char compressedfilename[260];
					snprintf( compressedfilename, sizeof( compressedfilename ), "%s.ztmp", pbuf->filename );
					hfile = FS_Open( compressedfilename, "rb" );
				}
				else
					hfile = FS_Open( pbuf->filename, "rb" );

				FS_Seek( hfile, pbuf->foffset, FILESYSTEM_SEEK_HEAD );
				FS_Read( pbuf->frag_message.data + pbuf->frag_message.cursize, pbuf->size, 1, hfile );
				pbuf->frag_message.cursize += pbuf->size;
				FS_Close( hfile );
			}

			Q_memcpy( &chan->reliable_buf[chan->reliable_length], pbuf->frag_message.data, pbuf->frag_message.cursize );
			chan->reliable_length += pbuf->frag_message.cursize;
			chan->frag_length[i] = pbuf->frag_message.cursize;
			Netchan_UnlinkFragment( pbuf, &chan->fragbufs[i] );
			chan->reliable_fragment[i] = true;
			for ( j = i + 1; j < MAX_STREAMS; j++ )
				chan->frag_startpos[j] += chan->frag_length[i];
		}
	}

	w1 = chan->outgoing_sequence | ( (unsigned int)send_reliable << 31 );
	w2 = chan->incoming_sequence | ( (unsigned int)chan->incoming_reliable_sequence << 31 );

	send_reliable_fragment = false;
	for ( i = 0; i < MAX_STREAMS; i++ )
	{
		if ( chan->reliable_fragment[i] )
		{
			send_reliable_fragment = true;
			break;
		}
	}

	if ( send_reliable_fragment && send_reliable )
		w1 |= ( 1U << 30 );

	chan->outgoing_sequence++;
	MSG_WriteLong( &send, w1 );
	MSG_WriteLong( &send, w2 );

	if ( send_reliable_fragment && send_reliable )
	{
		for ( i = 0; i < MAX_STREAMS; i++ )
		{
			if ( chan->reliable_fragment[i] )
			{
				MSG_WriteByte( &send, 1 );
				MSG_WriteLong( &send, chan->reliable_fragid[i] );
				MSG_WriteShort( &send, chan->frag_startpos[i] );
				MSG_WriteShort( &send, chan->frag_length[i] );
			}
			else
				MSG_WriteByte( &send, 0 );
		}
	}

	if ( send_reliable )
	{
		SZ_Write( &send, chan->reliable_buf, chan->reliable_length );
		chan->last_reliable_sequence = chan->outgoing_sequence - 1;
	}

	max_send_size = send_resending ? 1400 : send.maxsize;
	if ( max_send_size - send.cursize >= length )
		SZ_Write( &send, data, length );
	else
		Con_DPrintf( "Netchan_Transmit:  Unreliable would overfow, ignoring\n" );

	if ( send.cursize < 16 )
	{
		int i;
		for ( i = send.cursize; i < 16; i++ )
			MSG_WriteByte( &send, 1 );
	}

	chan->flow[0].stats[chan->flow[0].current & 31].size = send.cursize + 28;
	chan->flow[0].stats[chan->flow[0].current & 31].time = realtime;
	chan->flow[0].current++;
	Netchan_UpdateFlow( chan );

	if ( !cls.demoplayback )
	{
		Netchan_CompressPacket( &send );
		COM_Munge2( send.data + 8, send.cursize - 8, ( chan->outgoing_sequence - 1 ) & 0xff );
		if ( g_modfuncs.m_pfnProcessOutgoingNet )
			g_modfuncs.m_pfnProcessOutgoingNet( chan, &send );
		NET_SendPacket( chan->sock, send.cursize, send.data, chan->remote_address );
	}

	if ( sv.active && sv_lan.value && sv_lan_rate.value > 1000 )
		fRate = 1.0 / sv_lan_rate.value;
	else
		fRate = 1.0 / chan->rate;

	if ( chan->cleartime < realtime )
		chan->cleartime = realtime;
	chan->cleartime += fRate * ( send.cursize + 28 );

	if ( net_showpackets.value != 2 && net_showpackets.value )
	{
		char c;
		int mask = 63; // Unused packet display mask in the original debug records.
		(void)mask;
		c = chan == &cls.netchan ? 'c' : 's';
		Con_Printf( " %c --> sz=%i seq=%i ack=%i rel=%i tm=%f\n",
			c, send.cursize, chan->outgoing_sequence - 1, chan->incoming_sequence,
			send_reliable, (float)( chan == &cls.netchan ? cl.time : sv.time ) );
	}
}

fragbuf_t *Netchan_FindBufferById( fragbuf_t **pplist, int id, qboolean allocate )
{
	fragbuf_t *list, *pnewbuf;

	for ( list = *pplist; list; list = list->next )
		if ( list->bufferid == id )
			return list;
	if ( !allocate )
		return NULL;

	pnewbuf = Mem_ZeroMalloc( sizeof( fragbuf_t ) );
	pnewbuf->bufferid = id;
	pnewbuf->frag_message.cursize = 0;
	pnewbuf->frag_message.data = pnewbuf->frag_message_buf;
	pnewbuf->frag_message.maxsize = sizeof( pnewbuf->frag_message_buf );
	pnewbuf->frag_message.buffername = "Frag Buffer";
	pnewbuf->frag_message.flags = FSB_ALLOWOVERFLOW;

	Netchan_AddBufferToList( pplist, pnewbuf );
	return pnewbuf;
}

void Netchan_CheckForCompletion( netchan_t *chan, int stream, int intotalbuffers )
{
	int c = 0, size = 0, id;
	fragbuf_t *p;
	char szCommand[32];

	p = chan->incomingbufs[stream];
	if ( !p )
		return;

	while ( p )
	{
		c++;
		size += p->frag_message.cursize;
		id = FRAG_GETID( p->bufferid );
		if ( id != c && chan == &cls.netchan )
		{
			if ( cls.netchan.sock == NS_MULTICAST )
			{
				char buf[128];
				Q_strncpy_s( buf, NET_AdrToString( cls.netchan.remote_address ), sizeof( buf ) );
				buf[strcspn( buf, ";\n" )] = 0;
				snprintf( szCommand, sizeof( szCommand ), "listen %s\n", buf );
				Cbuf_AddText( szCommand );
				return;
			}
			Con_Printf( "Netchan_CheckForCompletion:  Lost/dropped fragment would cause stall, retrying connection\n" );
			Cbuf_AddText( "retry\n" );
		}
		p = p->next;
	}
	if ( c == intotalbuffers )
		chan->incomingready[stream] = true;
}

qboolean Netchan_Validate( netchan_t *chan, qboolean *frag_message, unsigned int *fragid, int *frag_offset, int *frag_length )
{
	int i, buffer, count;

	for ( i = 0; i < MAX_STREAMS; i++ )
	{
		if ( !frag_message[i] )
			continue;
		buffer = FRAG_GETID( fragid[i] );
		count = FRAG_GETCOUNT( fragid[i] );
		if ( buffer > 25000 )
			return false;
		if ( count > 25000 )
			return false;
		if ( frag_length[i] < 0 || frag_length[i] > 2048 )
			return false;
		if ( frag_offset[i] < 0 || frag_offset[i] > 16384 )
			return false;
	}
	return true;
}

qboolean Netchan_Process( netchan_t *chan )
{
	int i;
	unsigned int sequence, sequence_ack, reliable_ack, reliable_message;
	unsigned int fragid[MAX_STREAMS] = { 0, 0 };
	qboolean frag_message[MAX_STREAMS] = { false, false };
	int frag_offset[MAX_STREAMS] = { 0, 0 };
	int frag_length[MAX_STREAMS] = { 0, 0 };
	qboolean message_contains_fragments;

	if ( !cls.demoplayback && !cls.passive && !NET_CompareAdr( net_from, chan->remote_address ) )
		return false;

	chan->last_received = realtime;
	MSG_BeginReading();
	sequence = MSG_ReadLong();
	sequence_ack = MSG_ReadLong();

	if ( ( sequence_ack & ( 1U << 30 ) ) && !g_modfuncs.m_pfnProcessIncomingNet )
		return false;
	if ( g_modfuncs.m_pfnProcessIncomingNet && !g_modfuncs.m_pfnProcessIncomingNet( chan, &net_message ) )
		return false;

	COM_UnMunge2( net_message.data + 8, net_message.cursize - 8, sequence & 0xff );

	reliable_message = sequence >> 31;
	reliable_ack = sequence_ack >> 31;
	message_contains_fragments = sequence & ( 1U << 30 );
	if ( message_contains_fragments )
	{
		for ( i = 0; i < MAX_STREAMS; i++ )
		{
			if ( MSG_ReadByte() )
			{
				frag_message[i] = true;
				fragid[i] = MSG_ReadLong();
				frag_offset[i] = MSG_ReadShort();
				frag_length[i] = MSG_ReadShort();
			}
		}
		if ( !Netchan_Validate( chan, frag_message, fragid, frag_offset, frag_length ) )
			return false;
	}

	sequence &= ~( 3U << 30 );
	sequence_ack &= ~( 3U << 30 );
	if ( net_showpackets.value && net_showpackets.value != 3 )
	{
		char c;
		int mask = 63; // Unused packet display mask in the original debug records.
		(void)mask;
		c = chan == &cls.netchan ? 'c' : 's';
		Con_Printf( " %c <-- sz=%i seq=%i ack=%i rel=%i tm=%f\n",
			c, net_message.cursize, sequence, sequence_ack, reliable_message,
			(float)( chan == &cls.netchan ? cl.time : sv.time ) );
	}

	if ( sequence <= chan->incoming_sequence )
	{
		if ( net_showdrop.value )
		{
			if ( sequence == chan->incoming_sequence )
				Con_Printf( "%s:duplicate packet %i at %i\n", NET_AdrToString( chan->remote_address ),
					sequence, chan->incoming_sequence );
			else
				Con_Printf( "%s:out of order packet %i at %i\n", NET_AdrToString( chan->remote_address ),
					sequence, chan->incoming_sequence );
		}
		return false;
	}

	net_drop = sequence - ( chan->incoming_sequence + 1 );
	if ( net_drop > 0 && net_showdrop.value )
		Con_Printf( "%s:Dropped %i packets at %i\n", NET_AdrToString( chan->remote_address ), net_drop, sequence );

	if ( reliable_ack == chan->reliable_sequence && chan->incoming_acknowledged + 1 >= chan->last_reliable_sequence )
		chan->reliable_length = 0;

	chan->incoming_sequence = sequence;
	chan->incoming_acknowledged = sequence_ack;
	chan->incoming_reliable_acknowledged = reliable_ack;
	if ( reliable_message )
		chan->incoming_reliable_sequence ^= 1;

	chan->flow[1].stats[chan->flow[1].current & 31].size = net_message.cursize + 28;
	chan->flow[1].stats[chan->flow[1].current & 31].time = realtime;
	chan->flow[1].current++;
	Netchan_UpdateFlow( chan );

	if ( message_contains_fragments )
	{
		for ( i = 0; i < MAX_STREAMS; i++ )
		{
			int j;
			unsigned char *src, *dst;
			int len;
			fragbuf_t *pbuf;
			int inbufferid, intotalbuffers;

			if ( !frag_message[i] )
				continue;
			inbufferid = FRAG_GETID( fragid[i] );
			intotalbuffers = FRAG_GETCOUNT( fragid[i] );

			if ( fragid[i] )
			{
				pbuf = Netchan_FindBufferById( &chan->incomingbufs[i], fragid[i], true );
				if ( pbuf )
				{
					int nbytes = frag_length[i];
					SZ_Clear( &pbuf->frag_message );
					SZ_Write( &pbuf->frag_message, &net_message.data[msg_readcount + frag_offset[i]], nbytes );
					if ( pbuf->frag_message.flags & FSB_OVERFLOWED )
					{
						if ( chan != &cls.netchan )
							chan->message.flags |= FSB_OVERFLOWED;
						return false;
					}
				}
				else
					Con_Printf( "Netchan_Process:  Couldn't allocate or find buffer %i\n", inbufferid );
				Netchan_CheckForCompletion( chan, i, intotalbuffers );
			}

			src = &net_message.data[msg_readcount + frag_offset[i] + frag_length[i]];
			dst = &net_message.data[msg_readcount + frag_offset[i]];
			len = net_message.cursize - frag_length[i] - frag_offset[i] - msg_readcount;
			for ( j = 0; j < len; j++ )
				*dst++ = *src++;

			net_message.cursize -= frag_length[i];
			for ( j = i + 1; j < MAX_STREAMS; j++ )
				frag_offset[j] -= frag_length[i];
		}
		if ( net_message.cursize <= 16 )
			return false;
	}
	return true;
}

void Netchan_FragSend( netchan_t *chan )
{
	fragbufwaiting_t *wait;
	int i;

	if ( !chan )
		return;
	for ( i = 0; i < MAX_STREAMS; i++ )
	{
		if ( chan->fragbufs[i] )
			continue;
		if ( !chan->waitlist[i] )
			continue;

		wait = chan->waitlist[i];
		chan->waitlist[i] = wait->next;
		wait->next = NULL;
		chan->fragbufs[i] = wait->fragbufs;
		chan->fragbufcount[i] = wait->fragbufcount;
		Mem_Free( wait );
	}
}

void Netchan_AddBufferToList( fragbuf_t **pplist, fragbuf_t *pbuf )
{
	fragbuf_t *pprev, *n;
	int id1, id2;

	pbuf->next = NULL;
	if ( !pplist )
		return;
	if ( !*pplist )
	{
		*pplist = pbuf;
		return;
	}
	pprev = *pplist;
	while ( ( n = pprev->next ) != NULL )
	{
		id1 = FRAG_GETID( n->bufferid );
		id2 = FRAG_GETID( pbuf->bufferid );
		if ( id1 > id2 )
		{
			// The supplied engine replaces this entry in the out-of-order case.
			pbuf->next = n->next;
			pprev->next = pbuf;
			return;
		}
		pprev = n;
	}
	pprev->next = pbuf;
}

fragbuf_t *Netchan_AllocFragbuf( void )
{
	fragbuf_t *buf;
	buf = Mem_ZeroMalloc( sizeof( *buf ) );
	buf->bufferid = 0;
	buf->frag_message.cursize = 0;
	buf->frag_message.data = buf->frag_message_buf;
	buf->frag_message.maxsize = sizeof( buf->frag_message_buf );
	buf->frag_message.buffername = "Frag Buffer Alloc'd";
	buf->next = NULL;
	return buf;
}

void Netchan_AddFragbufToTail( fragbufwaiting_t *wait, fragbuf_t *buf )
{
	fragbuf_t *p;

	buf->next = NULL;
	wait->fragbufcount++;
	if ( !wait->fragbufs )
	{
		wait->fragbufs = buf;
		return;
	}
	for ( p = wait->fragbufs; p->next; p = p->next )
		;
	p->next = buf;
}

void Netchan_CreateFragments_( qboolean server, netchan_t *chan, sizebuf_t *msg )
{
	fragbuf_t *buf;
	int chunksize, send, remaining, pos, bufferid;
	fragbufwaiting_t *wait, *p;

	if ( !msg->cursize )
		return;

	if ( msg->data[0] != 'B' || msg->data[1] != 'Z' || msg->data[2] != '2' || msg->data[3] != 0 )
	{
		unsigned char compressed[65536];
		char hdr[4] = "BZ2";
		unsigned int compressedSize = msg->cursize - sizeof( hdr );

		if ( BZ2_bzBuffToBuffCompress( (char *)compressed, &compressedSize, (char *)msg->data,
				msg->cursize, 9, 0, 30 ) == BZ_OK )
		{
			Con_DPrintf( "Compressing split packet (%d -> %d bytes)\n", msg->cursize, compressedSize );
			memcpy( msg->data, hdr, sizeof( hdr ) );
			memcpy( msg->data + sizeof( hdr ), compressed, compressedSize );
			msg->cursize = compressedSize + sizeof( hdr );
		}
	}

	chunksize = chan->pfnNetchan_Blocksize( chan->connection_status );
	wait = Mem_ZeroMalloc( sizeof( *wait ) );
	remaining = msg->cursize;
	pos = 0;
	bufferid = 1;

	while ( remaining > 0 )
	{
		send = remaining < chunksize ? remaining : chunksize;
		remaining -= send;
		buf = Netchan_AllocFragbuf();
		if ( !buf )
		{
			Con_Printf( "Couldn't allocate fragbuf_t\n" );
			Mem_Free( wait );
			if ( server )
				SV_DropClient( host_client, false, "Malloc problem" );
			else
				CL_Disconnect_f();
			return;
		}
		buf->bufferid = bufferid++;
		SZ_Clear( &buf->frag_message );
		SZ_Write( &buf->frag_message, msg->data + pos, send );
		pos += send;
		Netchan_AddFragbufToTail( wait, buf );
	}

	if ( !chan->waitlist[FRAG_NORMAL_STREAM] )
		chan->waitlist[FRAG_NORMAL_STREAM] = wait;
	else
	{
		for ( p = chan->waitlist[FRAG_NORMAL_STREAM]; p->next; p = p->next )
			;
		p->next = wait;
	}
}

void Netchan_CreateFragments( qboolean server, netchan_t *chan, sizebuf_t *msg )
{
	if ( chan->message.cursize > 0 )
	{
		Netchan_CreateFragments_( server, chan, &chan->message );
		chan->message.cursize = 0;
	}
	Netchan_CreateFragments_( server, chan, msg );
}

void Netchan_CreateFileFragmentsFromBuffer( qboolean server, netchan_t *chan, char *filename, unsigned char *uncompressed_pbuf, int uncompressed_size )
{
	fragbuf_t *buf;
	int chunksize, send, remaining, pos, bufferid, filesize;
	qboolean firstfragment;
	fragbufwaiting_t *wait, *p;
	unsigned char *pbuf;
	int size = uncompressed_size;
	qboolean bCompressed;

	if ( !size )
		return;

	pbuf = Mem_Malloc( size );
	if ( BZ2_bzBuffToBuffCompress( (char *)pbuf, (unsigned int *)&size,
			(char *)uncompressed_pbuf, uncompressed_size, 9, 0, 30 ) == BZ_OK )
	{
		bCompressed = true;
		Con_DPrintf( "Compressed %s for transmission (%d -> %d)\n", filename, uncompressed_size, size );
	}
	else
	{
		bCompressed = false;
		Mem_Free( pbuf );
		pbuf = uncompressed_pbuf;
		size = uncompressed_size;
	}

	chunksize = chan->pfnNetchan_Blocksize( chan->connection_status );
	wait = Mem_ZeroMalloc( sizeof( *wait ) );
	remaining = size;
	pos = 0;
	firstfragment = true;
	bufferid = 1;

	while ( remaining > 0 )
	{
		send = remaining < chunksize ? remaining : chunksize;
		buf = Netchan_AllocFragbuf();
		if ( !buf )
		{
			Con_Printf( "Couldn't allocate fragbuf_t\n" );
			Mem_Free( wait );
			if ( server )
				SV_DropClient( host_client, false, "Malloc problem" );
			else
				CL_Disconnect_f();
			return;
		}

		buf->bufferid = bufferid++;
		SZ_Clear( &buf->frag_message );
		if ( firstfragment )
		{
			MSG_WriteString( &buf->frag_message, filename );
			if ( bCompressed )
				MSG_WriteString( &buf->frag_message, "bz2" );
			else
				MSG_WriteString( &buf->frag_message, "uncompressed" );
			MSG_WriteLong( &buf->frag_message, uncompressed_size );
			send -= buf->frag_message.cursize;
			firstfragment = false;
		}

		buf->isbuffer = true;
		buf->isfile = true;
		buf->size = send;
		buf->foffset = pos;
		MSG_WriteBuf( &buf->frag_message, send, pbuf + pos );
		pos += send;
		remaining -= send;
		Netchan_AddFragbufToTail( wait, buf );
	}

	if ( !chan->waitlist[FRAG_FILE_STREAM] )
		chan->waitlist[FRAG_FILE_STREAM] = wait;
	else
	{
		for ( p = chan->waitlist[FRAG_FILE_STREAM]; p->next; p = p->next )
			;
		p->next = wait;
	}
	// The original frees the compression buffer only on fallback.
}

int Netchan_CreateFileFragments( qboolean server, netchan_t *chan, char *filename )
{
	fragbuf_t *buf;
	int chunksize, send, remaining, pos, bufferid;
	FileHandle_t hfile = NULL;
	int filesize, uncompressed_size;
	qboolean bCompressed = false;
	qboolean firstfragment;
	char compressedfilename[260];
	int compressedFileTime, fileTime;
	fragbufwaiting_t *wait, *p;

	chunksize = chan->pfnNetchan_Blocksize( chan->connection_status );
	snprintf( compressedfilename, sizeof( compressedfilename ), "%s.ztmp", filename );
	compressedFileTime = FS_GetFileTime( compressedfilename );
	fileTime = FS_GetFileTime( filename );
	if ( compressedFileTime >= fileTime )
		hfile = FS_Open( compressedfilename, "rb" );

	if ( hfile )
	{
		filesize = FS_Size( hfile );
		FS_Close( hfile );
		bCompressed = true;

		hfile = FS_Open( filename, "rb" );
		if ( !hfile )
		{
			Con_Printf( "Warning:  Unable to open %s for transfer\n", filename );
			return 0;
		}

		uncompressed_size = FS_Size( hfile );
		if ( uncompressed_size > sv_filetransfermaxsize.value )
		{
			FS_Close( hfile );
			Con_Printf( "Warning:  File %s is too big to transfer from host %s\n",
				filename, NET_AdrToString( chan->remote_address ) );
			return 0;
		}

		FS_Close( hfile );
	}
	else
	{
		hfile = FS_Open( filename, "rb" );
		if ( !hfile )
		{
			Con_Printf( "Warning:  Unable to open %s for transfer\n", filename );
			return 0;
		}

		uncompressed_size = FS_Size( hfile );
		if ( uncompressed_size > sv_filetransfermaxsize.value )
		{
			FS_Close( hfile );
			Con_Printf( "Warning:  File %s is too big to transfer from host %s\n",
				filename, NET_AdrToString( chan->remote_address ) );
			return 0;
		}

		filesize = uncompressed_size;
		if ( sv_filetransfercompression.value )
		{
			unsigned char *uncompressed = Mem_Malloc( uncompressed_size );
			unsigned char *compressed = Mem_Malloc( uncompressed_size );
			int compressedSize = uncompressed_size;
			FS_Read( uncompressed, uncompressed_size, 1, hfile );
			if ( BZ2_bzBuffToBuffCompress( (char *)compressed, (unsigned int *)&compressedSize,
					(char *)uncompressed, uncompressed_size, 9, 0, 30 ) == BZ_OK )
			{
				FileHandle_t destFile = FS_Open( compressedfilename, "wb" );
				if ( destFile )
				{
					Con_DPrintf( "Creating compressed version of file %s (%d -> %d)\n",
						filename, uncompressed_size, compressedSize );
					FS_Write( compressed, compressedSize, 1, destFile );
					FS_Close( destFile );
					filesize = compressedSize;
					bCompressed = true;
				}
			}
			Mem_Free( uncompressed );
			Mem_Free( compressed );
		}
		FS_Close( hfile );
	}

	wait = Mem_ZeroMalloc( sizeof( *wait ) );
	remaining = filesize;
	pos = 0;
	firstfragment = true;
	bufferid = 1;

	while ( remaining > 0 )
	{
		send = remaining < chunksize ? remaining : chunksize;
		buf = Netchan_AllocFragbuf();
		if ( !buf )
		{
			Con_Printf( "Couldn't allocate fragbuf_t\n" );
			Mem_Free( wait );
			if ( server )
				SV_DropClient( host_client, false, "Malloc problem" );
			else
				CL_Disconnect_f();
			return 0;
		}

		buf->bufferid = bufferid++;
		SZ_Clear( &buf->frag_message );
		if ( firstfragment )
		{
			MSG_WriteString( &buf->frag_message, filename );
			if ( bCompressed )
				MSG_WriteString( &buf->frag_message, "bz2" );
			else
				MSG_WriteString( &buf->frag_message, "uncompressed" );
			MSG_WriteLong( &buf->frag_message, uncompressed_size );
			send -= buf->frag_message.cursize;
			firstfragment = false;
		}

		buf->isfile = true;
		buf->iscompressed = bCompressed;
		buf->size = send;
		buf->foffset = pos;
		Q_strncpy( buf->filename, filename, sizeof( buf->filename ) - 1 );
		buf->filename[sizeof( buf->filename ) - 1] = 0;
		pos += send;
		remaining -= send;
		Netchan_AddFragbufToTail( wait, buf );
	}

	if ( !chan->waitlist[FRAG_FILE_STREAM] )
		chan->waitlist[FRAG_FILE_STREAM] = wait;
	else
	{
		for ( p = chan->waitlist[FRAG_FILE_STREAM]; p->next; p = p->next )
			;
		p->next = wait;
	}
	return 1;
}

void Netchan_FlushIncoming( netchan_t *chan, int stream )
{
	fragbuf_t *p, *n;
	SZ_Clear( &net_message );
	msg_readcount = 0;
	for ( p = chan->incomingbufs[stream]; p; p = n )
	{
		n = p->next;
		Mem_Free( p );
	}
	chan->incomingbufs[stream] = NULL;
	chan->incomingready[stream] = false;
}

qboolean Netchan_CopyNormalFragments( netchan_t *chan )
{
	qboolean bSuccess = true;
	fragbuf_t *p, *n;

	if ( !chan->incomingready[FRAG_NORMAL_STREAM] )
		return false;
	p = chan->incomingbufs[FRAG_NORMAL_STREAM];
	if ( !p )
	{
		Con_Printf( "Netchan_CopyNormalFragments:  Called with no fragments readied\n" );
		chan->incomingready[FRAG_NORMAL_STREAM] = false;
		return false;
	}

	SZ_Clear( &net_message );
	MSG_BeginReading();
	for ( ; p; p = n )
	{
		n = p->next;
		if ( bSuccess )
		{
			if ( SZ_HasSpace( &net_message, p->frag_message.cursize ) )
				SZ_Write( &net_message, p->frag_message.data, p->frag_message.cursize );
			else
			{
				bSuccess = false;
				SZ_Clear( &net_message );
			}
		}
		Mem_Free( p );
	}

	if ( net_message.data[0] == 'B' && net_message.data[1] == 'Z' &&
		 net_message.data[2] == '2' && !net_message.data[3] )
	{
		unsigned char uncompressed[65536];
		unsigned int uncompressedSize = sizeof( uncompressed );
		BZ2_bzBuffToBuffDecompress( (char *)uncompressed, &uncompressedSize,
			(char *)net_message.data + 4, net_message.cursize - 4, 1, 0 );
		memcpy( net_message.data, uncompressed, uncompressedSize );
		net_message.cursize = uncompressedSize;
	}

	chan->incomingbufs[FRAG_NORMAL_STREAM] = NULL;
	chan->incomingready[FRAG_NORMAL_STREAM] = false;
	return bSuccess;
}

qboolean Netchan_CopyFileFragments( netchan_t *chan )
{
	char filename[260], compressor[32];
	qboolean bCompressed = false;
	fragbuf_t *p, *n;
	int nsize, uncompressedSize;
	unsigned char *buffer;
	int pos;

	if ( !chan->incomingready[FRAG_FILE_STREAM] )
		return false;
	p = chan->incomingbufs[FRAG_FILE_STREAM];
	if ( !p )
	{
		Con_Printf( "Netchan_CopyFileFragments:  Called with no fragments readied\n" );
		chan->incomingready[FRAG_FILE_STREAM] = false;
		return false;
	}

	SZ_Clear( &net_message );
	MSG_BeginReading();
	SZ_Write( &net_message, p->frag_message.data, p->frag_message.cursize );
	Q_strncpy( filename, MSG_ReadString(), sizeof( filename ) - 1 );
	filename[sizeof( filename ) - 1] = 0;
	Q_strncpy( compressor, MSG_ReadString(), sizeof( compressor ) - 1 );
	compressor[sizeof( compressor ) - 1] = 0;
	if ( !stricmp( compressor, "bz2" ) )
		bCompressed = true;
	uncompressedSize = MSG_ReadLong();

#ifdef HW_ENGINE
	if ( !g_bIsDedicatedServer && !Host_IsServerActive() && !cl_allow_download.value )
	{
		Con_Printf( "File fragment received but cl_allow_download set to 0, ignoring\n" );
		Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
		return false;
	}
#endif

	if ( Q_strlen( filename ) <= 0 )
	{
		Con_Printf( "File fragment received with no filename\nFlushing input queue\n" );
		Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
		return false;
	}

	if ( Q_strstr( filename, ".." ) )
	{
		Con_Printf( "File fragment received with relative path, ignoring\n" );
		Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
		return false;
	}
	if ( filename[0] != '!' && !IsSafeFileToDownload( filename ) )
	{
		Con_Printf( "File fragment received with bad path, ignoring\n" );
		Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
		return false;
	}
	if ( Host_IsServerActive() && filename[0] != '!' )
	{
		Con_Printf( "File fragment received with bad path, ignoring (2)\n" );
		Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
		return false;
	}

	Q_strncpy( chan->incomingfilename, filename, sizeof( chan->incomingfilename ) - 1 );
	chan->incomingfilename[sizeof( chan->incomingfilename ) - 1] = 0;
	if ( filename[0] != '!' && FS_FileExists( filename ) )
	{
		Con_Printf( "Can't download %s, already exists\n", filename );
		Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
		return true;
	}

	nsize = 0;
	while ( p )
	{
		nsize += p->frag_message.cursize;
		if ( chan->incomingbufs[FRAG_FILE_STREAM] == p )
			nsize -= msg_readcount;
		p = p->next;
	}
	buffer = Mem_ZeroMalloc( nsize + 1 );
	if ( !buffer )
	{
		Con_Printf( "Buffer allocation failed on %i bytes\n", nsize + 1 );
		Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
		return false;
	}

	p = chan->incomingbufs[FRAG_FILE_STREAM];
	pos = 0;
	while ( p )
	{
		n = p->next;
		if ( chan->incomingbufs[FRAG_FILE_STREAM] == p )
		{
			p->frag_message.cursize -= msg_readcount;
			Q_memcpy( buffer + pos, p->frag_message.data + msg_readcount, p->frag_message.cursize );
		}
		else
			Q_memcpy( buffer + pos, p->frag_message.data, p->frag_message.cursize );
		pos += p->frag_message.cursize;
		Mem_Free( p );
		p = n;
	}

	if ( bCompressed )
	{
		unsigned char *uncompressedBuffer = Mem_Malloc( uncompressedSize );
		Con_DPrintf( "Decompressing file %s (%d -> %d)\n", filename, nsize, uncompressedSize );
		BZ2_bzBuffToBuffDecompress( (char *)uncompressedBuffer, (unsigned int *)&uncompressedSize,
			(char *)buffer, nsize, 1, 0 );
		Mem_Free( buffer );
		buffer = uncompressedBuffer;
		pos = uncompressedSize;
	}

	if ( filename[0] == '!' )
	{
		if ( chan->tempbuffer )
		{
			Con_DPrintf( "Netchan_CopyFragments:  Freeing holdover tempbuffer\n" );
			Mem_Free( chan->tempbuffer );
		}
		chan->tempbuffersize = pos;
		chan->tempbuffer = buffer;
	}
	else
	{
		FileHandle_t handle;
		char filedir[260];
		char *pszFileName;

		strncpy( filedir, filename, sizeof( filedir ) );
		COM_FixSlashes( filedir );
		pszFileName = strrchr( filedir, '/' );
		if ( pszFileName )
		{
			*pszFileName = 0;
			FS_CreateDirHierarchy( filedir, "GAMEDOWNLOAD" );
		}
		handle = FS_OpenPathID( filename, "wb", "GAMEDOWNLOAD" );
		if ( !handle )
		{
			Con_Printf( "File open failed %s\n", filename );
			Netchan_FlushIncoming( chan, FRAG_FILE_STREAM );
			return false;
		}
		Sys_Printf( "COM_WriteFile: %s\n", filename );
		FS_Write( buffer, pos, 1, handle );
		FS_Close( handle );
		Mem_Free( buffer );
	}

	SZ_Clear( &net_message );
	msg_readcount = 0;
	chan->incomingbufs[FRAG_FILE_STREAM] = NULL;
	chan->incomingready[FRAG_FILE_STREAM] = false;
	return true;
}

qboolean Netchan_IsSending( netchan_t *chan )
{
	int i;
	for ( i = 0; i < MAX_STREAMS; i++ )
		if ( chan->fragbufs[i] )
			return true;
	return false;
}

qboolean Netchan_IsReceiving( netchan_t *chan )
{
	int i;
	for ( i = 0; i < MAX_STREAMS; i++ )
		if ( chan->incomingbufs[i] )
			return true;
	return false;
}

qboolean Netchan_IncomingReady( netchan_t *chan )
{
	int i;
	for ( i = 0; i < MAX_STREAMS; i++ )
		if ( chan->incomingready[i] )
			return true;
	return false;
}

char gDownloadFile[256];

void Netchan_UpdateProgress( netchan_t *chan )
{
	fragbuf_t *p;
	int c = 0, total, i;
	float bestpercent = 0;

	scr_downloading.value = -1;
	gDownloadFile[0] = 0;
	if ( net_drawslider.value != 1 && !chan->incomingbufs[FRAG_FILE_STREAM] )
		return;

	for ( i = MAX_STREAMS - 1; i >= 0; i-- )
	{
		if ( chan->incomingbufs[i] )
		{
			p = chan->incomingbufs[i];
			total = FRAG_GETCOUNT( p->bufferid );
			while ( p )
			{
				c++;
				p = p->next;
			}
			if ( total )
			{
				float percent = 100.0 * c / total;
				if ( percent > bestpercent )
					bestpercent = percent;
			}

			if ( i == FRAG_FILE_STREAM )
			{
				char sz[1024], *in, *out;
				int len = 0;
				in = (char *)chan->incomingbufs[i]->frag_message.data;
				out = sz;
				while ( *in )
				{
					*out++ = *in++;
					if ( ++len > 128 )
						break;
				}
				*out = 0;

				if ( Q_strlen( sz ) > 0 && ( sz[0] != '!' || !Q_strncmp( sz, "!ModuleC.dll", 11 ) ) )
				{
					Q_strncpy( gDownloadFile, sz, sizeof( gDownloadFile ) - 1 );
					gDownloadFile[sizeof( gDownloadFile ) - 1] = 0;
				}
			}
		}
		else if ( chan->fragbufs[i] && chan->fragbufcount[i] )
		{
			float percent = 100.0 * chan->fragbufs[i]->bufferid / chan->fragbufcount[i];
			if ( percent > bestpercent )
				bestpercent = percent;
		}
	}
	scr_downloading.value = bestpercent;
}

void Netchan_Init( void )
{
	Cvar_RegisterVariable( &net_log );
	Cvar_RegisterVariable( &net_showpackets );
	Cvar_RegisterVariable( &net_showdrop );
	Cvar_RegisterVariable( &net_chokeloopback );
	Cvar_RegisterVariable( &net_drawslider );
	Cvar_RegisterVariable( &sv_filetransfercompression );
	Cvar_RegisterVariable( &sv_filetransfermaxsize );
}

qboolean Netchan_CompressPacket( sizebuf_t *chan )
{
	return false;
}

qboolean Netchan_DecompressPacket( sizebuf_t *chan )
{
	return false;
}
