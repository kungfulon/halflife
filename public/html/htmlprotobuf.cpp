#include "htmlprotobuf.h"
#include "tier1/utlbuffer.h"
#include "tier0/vprof.h"
#include <google/protobuf/message_lite.h>

void CHTMLBaseProtoBufMsg::SerializeCrossProc( CUtlBuffer *pBuffer ) const
{
	VPROF( "CUIProtoBufMsg::SerializeCrossProc" );
	uint32 unSize = ((google::protobuf::MessageLite *)m_pMsg)->ByteSize();

	pBuffer->EnsureCapacity( pBuffer->TellPut() + unSize + 12 );
	pBuffer->PutUnsignedInt( unSize );
	if ( !unSize )
		return;

	uint8 *pBody = (uint8 *)pBuffer->PeekPut();
	((google::protobuf::MessageLite *)m_pMsg)->SerializeWithCachedSizesToArray( pBody );
	pBuffer->SeekPut( CUtlBuffer::SEEK_CURRENT, unSize );
}

bool CHTMLBaseProtoBufMsg::BDeserializeCrossProc( CUtlBuffer *pBuffer )
{
	VPROF( "CUIProtoBufMsg::BDeserialize" );
	if ( pBuffer->GetBytesRemaining() < (int)sizeof( uint32 ) )
		return false;
	uint32 unSize = pBuffer->GetUnsignedInt();

	if ( !unSize )
		return true;
	if ( (int)unSize > pBuffer->GetBytesRemaining() )
		return false;

	bool bSucccess = ((google::protobuf::MessageLite *)m_pMsg)->ParseFromArray( pBuffer->PeekGet(), unSize );
	pBuffer->SeekGet( CUtlBuffer::SEEK_CURRENT, unSize );
	return bSucccess;
}
