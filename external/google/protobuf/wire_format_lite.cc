#include <google/protobuf/wire_format_lite_inl.h>

namespace google {
namespace protobuf {
namespace internal {

using io::CodedInputStream;
using io::CodedOutputStream;

const int WireFormatLite::kMessageSetItemStartTag;
const int WireFormatLite::kMessageSetItemEndTag;
const int WireFormatLite::kMessageSetTypeIdTag;
const int WireFormatLite::kMessageSetMessageTag;

const int WireFormatLite::kMessageSetItemTagsSize =
	CodedOutputStream::VarintSize32( kMessageSetItemStartTag ) +
	CodedOutputStream::VarintSize32( kMessageSetItemEndTag ) +
	CodedOutputStream::VarintSize32( kMessageSetTypeIdTag ) +
	CodedOutputStream::VarintSize32( kMessageSetMessageTag );

const WireFormatLite::CppType WireFormatLite::kFieldTypeToCppTypeMap[] =
{
	static_cast<CppType>( 0 ),
	CPPTYPE_DOUBLE, CPPTYPE_FLOAT, CPPTYPE_INT64, CPPTYPE_UINT64,
	CPPTYPE_INT32, CPPTYPE_UINT64, CPPTYPE_UINT32, CPPTYPE_BOOL,
	CPPTYPE_STRING, CPPTYPE_MESSAGE, CPPTYPE_MESSAGE, CPPTYPE_STRING,
	CPPTYPE_UINT32, CPPTYPE_ENUM, CPPTYPE_INT32, CPPTYPE_INT64,
	CPPTYPE_INT32, CPPTYPE_INT64
};

const WireFormatLite::WireType WireFormatLite::kWireTypeForFieldType[] =
{
	static_cast<WireType>( -1 ),
	WIRETYPE_FIXED64, WIRETYPE_FIXED32, WIRETYPE_VARINT, WIRETYPE_VARINT,
	WIRETYPE_VARINT, WIRETYPE_FIXED64, WIRETYPE_FIXED32, WIRETYPE_VARINT,
	WIRETYPE_LENGTH_DELIMITED, WIRETYPE_START_GROUP, WIRETYPE_LENGTH_DELIMITED, WIRETYPE_LENGTH_DELIMITED,
	WIRETYPE_VARINT, WIRETYPE_VARINT, WIRETYPE_FIXED32, WIRETYPE_FIXED64,
	WIRETYPE_VARINT, WIRETYPE_VARINT
};

bool WireFormatLite::SkipField( CodedInputStream *input, uint32 tag )
{
	switch ( GetTagWireType( tag ) )
	{
	case WIRETYPE_VARINT:
	{
		uint64 value;
		if ( !input->ReadVarint64( &value ) )
			return false;
		return true;
	}
	case WIRETYPE_FIXED64:
	{
		uint64 value;
		if ( !input->ReadLittleEndian64( &value ) )
			return false;
		return true;
	}
	case WIRETYPE_LENGTH_DELIMITED:
	{
		uint32 size;
		if ( !input->ReadVarint32( &size ) )
			return false;
		if ( !input->Skip( size ) )
			return false;
		return true;
	}
	case WIRETYPE_START_GROUP:
		if ( !input->IncrementRecursionDepth() )
			return false;
		if ( !SkipMessage( input ) )
			return false;
		input->DecrementRecursionDepth();
		if ( !input->LastTagWas( MakeTag( GetTagFieldNumber( tag ), WIRETYPE_END_GROUP ) ) )
			return false;
		return true;
	case WIRETYPE_END_GROUP:
		return false;
	case WIRETYPE_FIXED32:
	{
		uint32 value;
		if ( !input->ReadLittleEndian32( &value ) )
			return false;
		return true;
	}
	default:
		return false;
	}
}

bool WireFormatLite::SkipMessage( CodedInputStream *input )
{
	for ( ;; )
	{
		uint32 tag = input->ReadTag();
		if ( !tag )
			return true;
		WireType type = GetTagWireType( tag );
		if ( type == WIRETYPE_END_GROUP )
			return true;
		if ( !SkipField( input, tag ) )
			return false;
	}
}

bool FieldSkipper::SkipField( CodedInputStream *input, uint32 tag )
{
	return WireFormatLite::SkipField( input, tag );
}

bool FieldSkipper::SkipMessage( CodedInputStream *input )
{
	return WireFormatLite::SkipMessage( input );
}

void FieldSkipper::SkipUnknownEnum( int field, int value )
{
}

bool WireFormatLite::ReadPackedEnumNoInline( CodedInputStream *input, bool (*isValid)( int ), RepeatedField<int> *values )
{
	uint32 size;
	if ( !input->ReadVarint32( &size ) )
		return false;
	CodedInputStream::Limit limit = input->PushLimit( size );
	while ( input->BytesUntilLimit() > 0 )
	{
		int value;
		if ( !ReadPrimitive<int, TYPE_ENUM>( input, &value ) )
			return false;
		if ( isValid( value ) )
			values->Add( value );
	}
	input->PopLimit( limit );
	return true;
}

void WireFormatLite::WriteInt32( int field, int32 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteInt32NoTag( value, output );
}

void WireFormatLite::WriteInt64( int field, int64 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteInt64NoTag( value, output );
}

void WireFormatLite::WriteUInt32( int field, uint32 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteUInt32NoTag( value, output );
}

void WireFormatLite::WriteUInt64( int field, uint64 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteUInt64NoTag( value, output );
}

void WireFormatLite::WriteSInt32( int field, int32 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteSInt32NoTag( value, output );
}

void WireFormatLite::WriteSInt64( int field, int64 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteSInt64NoTag( value, output );
}

void WireFormatLite::WriteFixed32( int field, uint32 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_FIXED32, output );
	WriteFixed32NoTag( value, output );
}

void WireFormatLite::WriteFixed64( int field, uint64 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_FIXED64, output );
	WriteFixed64NoTag( value, output );
}

void WireFormatLite::WriteSFixed32( int field, int32 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_FIXED32, output );
	WriteSFixed32NoTag( value, output );
}

void WireFormatLite::WriteSFixed64( int field, int64 value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_FIXED64, output );
	WriteSFixed64NoTag( value, output );
}

void WireFormatLite::WriteFloat( int field, float value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_FIXED32, output );
	WriteFloatNoTag( value, output );
}

void WireFormatLite::WriteDouble( int field, double value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_FIXED64, output );
	WriteDoubleNoTag( value, output );
}

void WireFormatLite::WriteBool( int field, bool value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteBoolNoTag( value, output );
}

void WireFormatLite::WriteEnum( int field, int value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_VARINT, output );
	WriteEnumNoTag( value, output );
}

void WireFormatLite::WriteString( int field, const string &value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_LENGTH_DELIMITED, output );
	output->WriteVarint32( value.size() );
	output->WriteString( value );
}

void WireFormatLite::WriteBytes( int field, const string &value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_LENGTH_DELIMITED, output );
	output->WriteVarint32( value.size() );
	output->WriteString( value );
}

void WireFormatLite::WriteGroup( int field, const MessageLite &value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_START_GROUP, output );
	value.SerializeWithCachedSizes( output );
	WriteTag( field, WIRETYPE_END_GROUP, output );
}

void WireFormatLite::WriteMessage( int field, const MessageLite &value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_LENGTH_DELIMITED, output );
	const int size = value.GetCachedSize();
	output->WriteVarint32( size );
	value.SerializeWithCachedSizes( output );
}

void WireFormatLite::WriteGroupMaybeToArray( int field, const MessageLite &value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_START_GROUP, output );
	const int size = value.GetCachedSize();
	uint8 *target = output->GetDirectBufferForNBytesAndAdvance( size );
	if ( target )
	{
		uint8 *end = value.SerializeWithCachedSizesToArray( target );
#line 320
		GOOGLE_DCHECK_EQ( end - target, size );
	}
	else
	{
		value.SerializeWithCachedSizes( output );
	}
	WriteTag( field, WIRETYPE_END_GROUP, output );
}

void WireFormatLite::WriteMessageMaybeToArray( int field, const MessageLite &value, CodedOutputStream *output )
{
	WriteTag( field, WIRETYPE_LENGTH_DELIMITED, output );
	const int size = value.GetCachedSize();
	output->WriteVarint32( size );
	uint8 *target = output->GetDirectBufferForNBytesAndAdvance( size );
	if ( target )
	{
		uint8 *end = value.SerializeWithCachedSizesToArray( target );
#line 336
		GOOGLE_DCHECK_EQ( end - target, size );
	}
	else
	{
		value.SerializeWithCachedSizes( output );
	}
}

bool WireFormatLite::ReadString( CodedInputStream *input, string *value )
{
	uint32 size;
	if ( !input->ReadVarint32( &size ) )
		return false;
	if ( !input->InternalReadStringInline( value, size ) )
		return false;
	return true;
}

bool WireFormatLite::ReadBytes( CodedInputStream *input, string *value )
{
	uint32 size;
	if ( !input->ReadVarint32( &size ) )
		return false;
	return input->InternalReadStringInline( value, size );
}

}
}
}
