#ifndef GOOGLE_PROTOBUF_WIRE_FORMAT_LITE_INL_H
#define GOOGLE_PROTOBUF_WIRE_FORMAT_LITE_INL_H

#include <google/protobuf/wire_format_lite.h>

namespace google {
namespace protobuf {
namespace internal {

#ifdef CHROMEHTML_DLL
static_assert( sizeof( RepeatedField<int> ) == 28, "i386 packed enum layout" );
#endif

// Inline the primitive readers and the generated message array writer before
// Scout estimates costs across the generated TU. The original unoptimized
// archive emits separate instantiations of these templates.
#if defined( __GNUC__ ) && defined( __OPTIMIZE__ )
#define GOOGLE_PROTOBUF_INLINE_TEMPLATE inline __attribute__((always_inline))
#else
#define GOOGLE_PROTOBUF_INLINE_TEMPLATE inline
#endif

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<int32, WireFormatLite::TYPE_INT32>( io::CodedInputStream *input, int32 *value )
{
	uint32 temp;
	if ( !input->ReadVarint32( &temp ) )
		return false;
	*value = temp;
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<int64, WireFormatLite::TYPE_INT64>( io::CodedInputStream *input, int64 *value )
{
	uint64 temp;
	if ( !input->ReadVarint64( &temp ) )
		return false;
	*value = temp;
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<uint32, WireFormatLite::TYPE_UINT32>( io::CodedInputStream *input, uint32 *value )
{
	return input->ReadVarint32( value );
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<uint64, WireFormatLite::TYPE_UINT64>( io::CodedInputStream *input, uint64 *value )
{
	return input->ReadVarint64( value );
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<int32, WireFormatLite::TYPE_SINT32>( io::CodedInputStream *input, int32 *value )
{
	uint32 temp;
	if ( !input->ReadVarint32( &temp ) )
		return false;
	*value = ZigZagDecode32( temp );
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<int64, WireFormatLite::TYPE_SINT64>( io::CodedInputStream *input, int64 *value )
{
	uint64 temp;
	if ( !input->ReadVarint64( &temp ) )
		return false;
	*value = ZigZagDecode64( temp );
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<uint32, WireFormatLite::TYPE_FIXED32>( io::CodedInputStream *input, uint32 *value )
{
	return input->ReadLittleEndian32( value );
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<uint64, WireFormatLite::TYPE_FIXED64>( io::CodedInputStream *input, uint64 *value )
{
	return input->ReadLittleEndian64( value );
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<int32, WireFormatLite::TYPE_SFIXED32>( io::CodedInputStream *input, int32 *value )
{
	uint32 temp;
	if ( !input->ReadLittleEndian32( &temp ) )
		return false;
	*value = temp;
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<int64, WireFormatLite::TYPE_SFIXED64>( io::CodedInputStream *input, int64 *value )
{
	uint64 temp;
	if ( !input->ReadLittleEndian64( &temp ) )
		return false;
	*value = temp;
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<float, WireFormatLite::TYPE_FLOAT>( io::CodedInputStream *input, float *value )
{
	uint32 temp;
	if ( !input->ReadLittleEndian32( &temp ) )
		return false;
	*value = DecodeFloat( temp );
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<double, WireFormatLite::TYPE_DOUBLE>( io::CodedInputStream *input, double *value )
{
	uint64 temp;
	if ( !input->ReadLittleEndian64( &temp ) )
		return false;
	*value = DecodeDouble( temp );
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<bool, WireFormatLite::TYPE_BOOL>( io::CodedInputStream *input, bool *value )
{
	uint32 temp;
	if ( !input->ReadVarint32( &temp ) )
		return false;
	*value = temp != 0;
	return true;
}

template<> GOOGLE_PROTOBUF_INLINE_TEMPLATE bool WireFormatLite::ReadPrimitive<int, WireFormatLite::TYPE_ENUM>( io::CodedInputStream *input, int *value )
{
	uint32 temp;
	if ( !input->ReadVarint32( &temp ) )
		return false;
	*value = temp;
	return true;
}

inline bool WireFormatLite::ReadGroup( int field, io::CodedInputStream *input, MessageLite *value )
{
	if ( !input->IncrementRecursionDepth() )
		return false;
	if ( !value->MergePartialFromCodedStream( input ) )
		return false;
	input->DecrementRecursionDepth();
	if ( !input->LastTagWas( MakeTag( field, WIRETYPE_END_GROUP ) ) )
		return false;
	return true;
}

inline bool WireFormatLite::ReadMessage( io::CodedInputStream *input, MessageLite *value )
{
	uint32 length;
	if ( !input->ReadVarint32( &length ) )
		return false;
	if ( !input->IncrementRecursionDepth() )
		return false;
	io::CodedInputStream::Limit limit = input->PushLimit( length );
	if ( !value->MergePartialFromCodedStream( input ) )
		return false;
	if ( !input->ConsumedEntireMessage() )
		return false;
	input->PopLimit( limit );
	input->DecrementRecursionDepth();
	return true;
}

template<class T> inline bool WireFormatLite::ReadMessageNoVirtual( io::CodedInputStream *input, T *value )
{
	uint32 length;
	if ( !input->ReadVarint32( &length ) )
		return false;
	if ( !input->IncrementRecursionDepth() )
		return false;
	io::CodedInputStream::Limit limit = input->PushLimit( length );
	if ( !value->T::MergePartialFromCodedStream( input ) )
		return false;
	if ( !input->ConsumedEntireMessage() )
		return false;
	input->PopLimit( limit );
	input->DecrementRecursionDepth();
	return true;
}

inline __attribute__((always_inline)) void WireFormatLite::WriteTag( int field, WireType type, io::CodedOutputStream *output )
{
	output->WriteTag( MakeTag( field, type ) );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteInt32NoTag( int32 value, io::CodedOutputStream *output )
{
	output->WriteVarint32SignExtended( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteInt64NoTag( int64 value, io::CodedOutputStream *output )
{
	output->WriteVarint64( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteUInt32NoTag( uint32 value, io::CodedOutputStream *output )
{
	output->WriteVarint32( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteUInt64NoTag( uint64 value, io::CodedOutputStream *output )
{
	output->WriteVarint64( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteSInt32NoTag( int32 value, io::CodedOutputStream *output )
{
	output->WriteVarint32( ZigZagEncode32( value ) );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteSInt64NoTag( int64 value, io::CodedOutputStream *output )
{
	output->WriteVarint64( ZigZagEncode64( value ) );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteFixed32NoTag( uint32 value, io::CodedOutputStream *output )
{
	output->WriteLittleEndian32( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteFixed64NoTag( uint64 value, io::CodedOutputStream *output )
{
	output->WriteLittleEndian64( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteSFixed32NoTag( int32 value, io::CodedOutputStream *output )
{
	output->WriteLittleEndian32( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteSFixed64NoTag( int64 value, io::CodedOutputStream *output )
{
	output->WriteLittleEndian64( value );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteFloatNoTag( float value, io::CodedOutputStream *output )
{
	output->WriteLittleEndian32( EncodeFloat( value ) );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteDoubleNoTag( double value, io::CodedOutputStream *output )
{
	output->WriteLittleEndian64( EncodeDouble( value ) );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteBoolNoTag( bool value, io::CodedOutputStream *output )
{
	output->WriteVarint32( value ? 1 : 0 );
}

inline __attribute__((always_inline)) void WireFormatLite::WriteEnumNoTag( int value, io::CodedOutputStream *output )
{
	output->WriteVarint32SignExtended( value );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteTagToArray( int field, WireType type, uint8 *p )
{
	return io::CodedOutputStream::WriteTagToArray( MakeTag( field, type ), p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteInt32NoTagToArray( int32 value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint32SignExtendedToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteInt64NoTagToArray( int64 value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint64ToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteUInt32NoTagToArray( uint32 value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint32ToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteUInt64NoTagToArray( uint64 value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint64ToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSInt32NoTagToArray( int32 value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint32ToArray( ZigZagEncode32( value ), p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSInt64NoTagToArray( int64 value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint64ToArray( ZigZagEncode64( value ), p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteFixed32NoTagToArray( uint32 value, uint8 *p )
{
	return io::CodedOutputStream::WriteLittleEndian32ToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteFixed64NoTagToArray( uint64 value, uint8 *p )
{
	return io::CodedOutputStream::WriteLittleEndian64ToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSFixed32NoTagToArray( int32 value, uint8 *p )
{
	return io::CodedOutputStream::WriteLittleEndian32ToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSFixed64NoTagToArray( int64 value, uint8 *p )
{
	return io::CodedOutputStream::WriteLittleEndian64ToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteFloatNoTagToArray( float value, uint8 *p )
{
	return io::CodedOutputStream::WriteLittleEndian32ToArray( EncodeFloat( value ), p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteDoubleNoTagToArray( double value, uint8 *p )
{
	return io::CodedOutputStream::WriteLittleEndian64ToArray( EncodeDouble( value ), p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteBoolNoTagToArray( bool value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint32ToArray( value ? 1 : 0, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteEnumNoTagToArray( int value, uint8 *p )
{
	return io::CodedOutputStream::WriteVarint32SignExtendedToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteInt32ToArray( int field, int32 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteInt32NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteInt64ToArray( int field, int64 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteInt64NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteUInt32ToArray( int field, uint32 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteUInt32NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteUInt64ToArray( int field, uint64 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteUInt64NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSInt32ToArray( int field, int32 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteSInt32NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSInt64ToArray( int field, int64 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteSInt64NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteFixed32ToArray( int field, uint32 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_FIXED32, p );
	return WriteFixed32NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteFixed64ToArray( int field, uint64 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_FIXED64, p );
	return WriteFixed64NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSFixed32ToArray( int field, int32 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_FIXED32, p );
	return WriteSFixed32NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteSFixed64ToArray( int field, int64 value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_FIXED64, p );
	return WriteSFixed64NoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteFloatToArray( int field, float value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_FIXED32, p );
	return WriteFloatNoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteDoubleToArray( int field, double value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_FIXED64, p );
	return WriteDoubleNoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteBoolToArray( int field, bool value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteBoolNoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteEnumToArray( int field, int value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_VARINT, p );
	return WriteEnumNoTagToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteStringToArray( int field, const string &value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_LENGTH_DELIMITED, p );
	p = io::CodedOutputStream::WriteVarint32ToArray( value.size(), p );
	return io::CodedOutputStream::WriteStringToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteBytesToArray( int field, const string &value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_LENGTH_DELIMITED, p );
	p = io::CodedOutputStream::WriteVarint32ToArray( value.size(), p );
	return io::CodedOutputStream::WriteStringToArray( value, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteGroupToArray( int field, const MessageLite &value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_START_GROUP, p );
	p = value.SerializeWithCachedSizesToArray( p );
	return WriteTagToArray( field, WIRETYPE_END_GROUP, p );
}

inline __attribute__((always_inline)) uint8 *WireFormatLite::WriteMessageToArray( int field, const MessageLite &value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_LENGTH_DELIMITED, p );
	p = io::CodedOutputStream::WriteVarint32ToArray( value.GetCachedSize(), p );
	return value.SerializeWithCachedSizesToArray( p );
}

template<class T> GOOGLE_PROTOBUF_INLINE_TEMPLATE uint8 *WireFormatLite::WriteMessageNoVirtualToArray( int field, const T &value, uint8 *p )
{
	p = WriteTagToArray( field, WIRETYPE_LENGTH_DELIMITED, p );
	p = io::CodedOutputStream::WriteVarint32ToArray( value.T::GetCachedSize(), p );
	return value.T::SerializeWithCachedSizesToArray( p );
}

#undef GOOGLE_PROTOBUF_INLINE_TEMPLATE

inline int WireFormatLite::Int32Size( int32 value )
{
	return io::CodedOutputStream::VarintSize32SignExtended( value );
}

inline int WireFormatLite::Int64Size( int64 value )
{
	return io::CodedOutputStream::VarintSize64( value );
}

inline int WireFormatLite::UInt32Size( uint32 value )
{
	return io::CodedOutputStream::VarintSize32( value );
}

inline int WireFormatLite::UInt64Size( uint64 value )
{
	return io::CodedOutputStream::VarintSize64( value );
}

inline int WireFormatLite::SInt32Size( int32 value )
{
	return io::CodedOutputStream::VarintSize32( ZigZagEncode32( value ) );
}

inline int WireFormatLite::SInt64Size( int64 value )
{
	return io::CodedOutputStream::VarintSize64( ZigZagEncode64( value ) );
}

inline int WireFormatLite::EnumSize( int value )
{
	return io::CodedOutputStream::VarintSize32SignExtended( value );
}

inline int WireFormatLite::StringSize( const string &value )
{
	return io::CodedOutputStream::VarintSize32( value.size() ) + value.size();
}

inline int WireFormatLite::BytesSize( const string &value )
{
	return io::CodedOutputStream::VarintSize32( value.size() ) + value.size();
}

inline int WireFormatLite::GroupSize( const MessageLite &value )
{
	return value.ByteSize();
}

inline int WireFormatLite::MessageSize( const MessageLite &value )
{
	int size = value.ByteSize();
	return size + io::CodedOutputStream::VarintSize32( size );
}

template<class T> inline int WireFormatLite::MessageSizeNoVirtual( const T &value )
{
	int size = value.T::ByteSize();
	return size + io::CodedOutputStream::VarintSize32( size );
}

}
}
}
#endif
