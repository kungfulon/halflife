#include <google/protobuf/wire_format.h>
#include <google/protobuf/wire_format_lite_inl.h>
#include <google/protobuf/stubs/structurally_valid.h>
#include <google/protobuf/io/zero_copy_stream_impl_lite.h>

namespace google {
namespace protobuf {
namespace internal {

using io::CodedInputStream;
using io::CodedOutputStream;

bool UnknownFieldSetFieldSkipper::SkipField( CodedInputStream *input, uint32 tag )
{
	return WireFormat::SkipField( input, tag, fields_ );
}

bool UnknownFieldSetFieldSkipper::SkipMessage( CodedInputStream *input )
{
	return WireFormat::SkipMessage( input, fields_ );
}

void UnknownFieldSetFieldSkipper::SkipUnknownEnum( int field, int value )
{
	fields_->AddVarint( field, value );
}

bool WireFormat::SkipField( CodedInputStream *input, uint32 tag, UnknownFieldSet *unknown )
{
	const int number = WireFormatLite::GetTagFieldNumber( tag );
	switch ( WireFormatLite::GetTagWireType( tag ) )
	{
	case WireFormatLite::WIRETYPE_VARINT:
	{
		uint64 value;
		if ( !input->ReadVarint64( &value ) )
			return false;
		if ( unknown )
			unknown->AddVarint( number, value );
		return true;
	}
	case WireFormatLite::WIRETYPE_FIXED64:
	{
		uint64 value;
		if ( !input->ReadLittleEndian64( &value ) )
			return false;
		if ( unknown )
			unknown->AddFixed64( number, value );
		return true;
	}
	case WireFormatLite::WIRETYPE_LENGTH_DELIMITED:
	{
		uint32 size;
		if ( !input->ReadVarint32( &size ) )
			return false;
		if ( !unknown )
		{
			if ( !input->Skip( size ) )
				return false;
		}
		else
		{
			if ( !input->ReadString( unknown->AddLengthDelimited( number ), size ) )
				return false;
		}
		return true;
	}
	case WireFormatLite::WIRETYPE_START_GROUP:
		if ( !input->IncrementRecursionDepth() )
			return false;
		if ( !SkipMessage( input, unknown ? unknown->AddGroup( number ) : NULL ) )
			return false;
		input->DecrementRecursionDepth();
		if ( !input->LastTagWas( WireFormatLite::MakeTag( WireFormatLite::GetTagFieldNumber( tag ), WireFormatLite::WIRETYPE_END_GROUP ) ) )
			return false;
		return true;
	case WireFormatLite::WIRETYPE_END_GROUP:
		return false;
	case WireFormatLite::WIRETYPE_FIXED32:
	{
		uint32 value;
		if ( !input->ReadLittleEndian32( &value ) )
			return false;
		if ( unknown )
			unknown->AddFixed32( number, value );
		return true;
	}
	default:
		return false;
	}
}

bool WireFormat::SkipMessage( CodedInputStream *input, UnknownFieldSet *unknown )
{
	for ( ;; )
	{
		uint32 tag = input->ReadTag();
		if ( tag == 0 )
			return true;
		WireFormatLite::WireType type = WireFormatLite::GetTagWireType( tag );
		if ( type == WireFormatLite::WIRETYPE_END_GROUP )
			return true;
		if ( !SkipField( input, tag, unknown ) )
			return false;
	}
}

void WireFormat::SerializeUnknownFields( const UnknownFieldSet &unknown, CodedOutputStream *output )
{
	for ( int i = 0; i < unknown.field_count(); ++i )
	{
		const UnknownField &field = unknown.field( i );
		switch ( field.type() )
		{
		case UnknownField::TYPE_VARINT:
			output->WriteVarint32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_VARINT ) );
			output->WriteVarint64( field.varint() );
			break;
		case UnknownField::TYPE_FIXED32:
			output->WriteVarint32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_FIXED32 ) );
			output->WriteLittleEndian32( field.fixed32() );
			break;
		case UnknownField::TYPE_FIXED64:
			output->WriteVarint32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_FIXED64 ) );
			output->WriteLittleEndian64( field.fixed64() );
			break;
		case UnknownField::TYPE_LENGTH_DELIMITED:
			output->WriteVarint32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_LENGTH_DELIMITED ) );
			output->WriteVarint32( field.length_delimited().size() );
			output->WriteString( field.length_delimited() );
			break;
		case UnknownField::TYPE_GROUP:
			output->WriteVarint32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_START_GROUP ) );
			SerializeUnknownFields( field.group(), output );
			output->WriteVarint32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_END_GROUP ) );
			break;
		}
	}
}

uint8 *WireFormat::SerializeUnknownFieldsToArray( const UnknownFieldSet &unknown, uint8 *target )
{
	for ( int i = 0; i < unknown.field_count(); ++i )
	{
		const UnknownField &field = unknown.field( i );
		switch ( field.type() )
		{
		case UnknownField::TYPE_VARINT:
			target = WireFormatLite::WriteInt64ToArray( field.number(), field.varint(), target );
			break;
		case UnknownField::TYPE_FIXED32:
			target = WireFormatLite::WriteFixed32ToArray( field.number(), field.fixed32(), target );
			break;
		case UnknownField::TYPE_FIXED64:
			target = WireFormatLite::WriteFixed64ToArray( field.number(), field.fixed64(), target );
			break;
		case UnknownField::TYPE_LENGTH_DELIMITED:
			target = WireFormatLite::WriteBytesToArray( field.number(), field.length_delimited(), target );
			break;
		case UnknownField::TYPE_GROUP:
			target = WireFormatLite::WriteTagToArray( field.number(), WireFormatLite::WIRETYPE_START_GROUP, target );
			target = SerializeUnknownFieldsToArray( field.group(), target );
			target = WireFormatLite::WriteTagToArray( field.number(), WireFormatLite::WIRETYPE_END_GROUP, target );
			break;
		}
	}
	return target;
}

void WireFormat::SerializeUnknownMessageSetItems( const UnknownFieldSet &unknown, CodedOutputStream *output )
{
	for ( int i = 0; i < unknown.field_count(); ++i )
	{
		const UnknownField &field = unknown.field( i );
		if ( field.type() == UnknownField::TYPE_LENGTH_DELIMITED )
		{
			const string &value = field.length_delimited();
			output->WriteVarint32( WireFormatLite::kMessageSetItemStartTag );
			output->WriteVarint32( WireFormatLite::kMessageSetTypeIdTag );
			output->WriteVarint32( field.number() );
			output->WriteVarint32( WireFormatLite::kMessageSetMessageTag );
			output->WriteVarint32( value.size() );
			output->WriteString( value );
			output->WriteVarint32( WireFormatLite::kMessageSetItemEndTag );
		}
	}
}

uint8 *WireFormat::SerializeUnknownMessageSetItemsToArray( const UnknownFieldSet &unknown, uint8 *target )
{
	for ( int i = 0; i < unknown.field_count(); ++i )
	{
		const UnknownField &field = unknown.field( i );
		if ( field.type() == UnknownField::TYPE_LENGTH_DELIMITED )
		{
			const string &value = field.length_delimited();
			target = CodedOutputStream::WriteTagToArray( WireFormatLite::kMessageSetItemStartTag, target );
			target = CodedOutputStream::WriteTagToArray( WireFormatLite::kMessageSetTypeIdTag, target );
			target = CodedOutputStream::WriteVarint32ToArray( field.number(), target );
			target = CodedOutputStream::WriteTagToArray( WireFormatLite::kMessageSetMessageTag, target );
			target = CodedOutputStream::WriteVarint32ToArray( value.size(), target );
			target = CodedOutputStream::WriteStringToArray( value, target );
			target = CodedOutputStream::WriteTagToArray( WireFormatLite::kMessageSetItemEndTag, target );
		}
	}
	return target;
}

int WireFormat::ComputeUnknownFieldsSize( const UnknownFieldSet &unknown )
{
	int size = 0;
	for ( int i = 0; i < unknown.field_count(); ++i )
	{
		const UnknownField &field = unknown.field( i );
		switch ( field.type() )
		{
		case UnknownField::TYPE_VARINT:
			size += CodedOutputStream::VarintSize32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_VARINT ) );
			size += CodedOutputStream::VarintSize64( field.varint() );
			break;
		case UnknownField::TYPE_FIXED32:
			size += CodedOutputStream::VarintSize32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_FIXED32 ) );
			size += sizeof( uint32 );
			break;
		case UnknownField::TYPE_FIXED64:
			size += CodedOutputStream::VarintSize32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_FIXED64 ) );
			size += sizeof( uint64 );
			break;
		case UnknownField::TYPE_LENGTH_DELIMITED:
			size += CodedOutputStream::VarintSize32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_LENGTH_DELIMITED ) );
			size += CodedOutputStream::VarintSize32( field.length_delimited().size() );
			size += field.length_delimited().size();
			break;
		case UnknownField::TYPE_GROUP:
			size += CodedOutputStream::VarintSize32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_START_GROUP ) );
			size += ComputeUnknownFieldsSize( field.group() );
			size += CodedOutputStream::VarintSize32( WireFormatLite::MakeTag( field.number(), WireFormatLite::WIRETYPE_END_GROUP ) );
			break;
		}
	}
	return size;
}

int WireFormat::ComputeUnknownMessageSetItemsSize( const UnknownFieldSet &unknown )
{
	int size = 0;
	for ( int i = 0; i < unknown.field_count(); ++i )
	{
		const UnknownField &field = unknown.field( i );
		if ( field.type() == UnknownField::TYPE_LENGTH_DELIMITED )
		{
			size += WireFormatLite::kMessageSetItemTagsSize;
			size += CodedOutputStream::VarintSize32( field.number() );
			size += CodedOutputStream::VarintSize32( field.length_delimited().size() );
			size += field.length_delimited().size();
		}
	}
	return size;
}

bool WireFormat::ParseAndMergePartial( CodedInputStream *input, Message *message )
{
	const Descriptor *descriptor = message->GetDescriptor();
	const Reflection *reflection = message->GetReflection();
	for ( ;; )
	{
		uint32 tag = input->ReadTag();
		if ( tag == 0 )
			return true;
		if ( WireFormatLite::GetTagWireType( tag ) == WireFormatLite::WIRETYPE_END_GROUP )
			return true;

		const FieldDescriptor *field = NULL;
		if ( descriptor )
		{
			int number = WireFormatLite::GetTagFieldNumber( tag );
			field = descriptor->FindFieldByNumber( number );
			if ( !field && descriptor->IsExtensionNumber( number ) )
			{
				if ( !input->GetExtensionPool() )
					field = reflection->FindKnownExtensionByNumber( number );
				else
					field = input->GetExtensionPool()->FindExtensionByNumber( descriptor, number );
			}
			if ( !field && descriptor->options().message_set_wire_format() && tag == WireFormatLite::kMessageSetItemStartTag )
			{
				if ( !ParseAndMergeMessageSetItem( input, message ) )
					return false;
				continue;
			}
		}
		if ( !ParseAndMergeField( tag, field, message, input ) )
			return false;
	}
}

bool WireFormat::ParseAndMergeField( uint32 tag, const FieldDescriptor *field, Message *message, CodedInputStream *input )
{
	enum { UNKNOWN, NORMAL, PACKED } format;
	const Reflection *reflection = message->GetReflection();
	if ( !field )
		format = UNKNOWN;
	else if ( WireFormatLite::GetTagWireType( tag ) == WireTypeForFieldType( field->type() ) )
		format = NORMAL;
	else if ( field->is_packable() && WireFormatLite::GetTagWireType( tag ) == WireFormatLite::WIRETYPE_LENGTH_DELIMITED )
		format = PACKED;
	else
		format = UNKNOWN;

	if ( format == UNKNOWN )
		return SkipField( input, tag, reflection->MutableUnknownFields( message ) );

	if ( format == PACKED )
	{
		uint32 size;
		if ( !input->ReadVarint32( &size ) )
			return false;
		CodedInputStream::Limit limit = input->PushLimit( size );
		switch ( field->type() )
		{
#define PARSE_PACKED( fieldType, cppType, method ) \
		case FieldDescriptor::TYPE_##fieldType: \
			while ( input->BytesUntilLimit() > 0 ) \
			{ \
				cppType value; \
				if ( !WireFormatLite::ReadPrimitive<cppType, WireFormatLite::TYPE_##fieldType>( input, &value ) ) \
					return false; \
				reflection->Add##method( message, field, value ); \
			} \
			break;
		PARSE_PACKED( INT32, int32, Int32 )
		PARSE_PACKED( INT64, int64, Int64 )
		PARSE_PACKED( SINT32, int32, Int32 )
		PARSE_PACKED( SINT64, int64, Int64 )
		PARSE_PACKED( UINT32, uint32, UInt32 )
		PARSE_PACKED( UINT64, uint64, UInt64 )
		PARSE_PACKED( FIXED32, uint32, UInt32 )
		PARSE_PACKED( FIXED64, uint64, UInt64 )
		PARSE_PACKED( SFIXED32, int32, Int32 )
		PARSE_PACKED( SFIXED64, int64, Int64 )
		PARSE_PACKED( FLOAT, float, Float )
		PARSE_PACKED( DOUBLE, double, Double )
		PARSE_PACKED( BOOL, bool, Bool )
#undef PARSE_PACKED
		case FieldDescriptor::TYPE_ENUM:
			while ( input->BytesUntilLimit() > 0 )
			{
				int value;
				if ( !WireFormatLite::ReadPrimitive<int, WireFormatLite::TYPE_ENUM>( input, &value ) )
					return false;
				const EnumValueDescriptor *item = field->enum_type()->FindValueByNumber( value );
				if ( item )
					reflection->AddEnum( message, field, item );
			}
			break;
		case FieldDescriptor::TYPE_STRING:
		case FieldDescriptor::TYPE_BYTES:
		case FieldDescriptor::TYPE_GROUP:
		case FieldDescriptor::TYPE_MESSAGE:
			return false;
		}
		input->PopLimit( limit );
	}
	else
	{
		switch ( field->type() )
		{
#define PARSE_PRIMITIVE( fieldType, cppType, method ) \
		case FieldDescriptor::TYPE_##fieldType: \
		{ \
			cppType value; \
			if ( !WireFormatLite::ReadPrimitive<cppType, WireFormatLite::TYPE_##fieldType>( input, &value ) ) \
				return false; \
			if ( field->is_repeated() ) \
				reflection->Add##method( message, field, value ); \
			else \
				reflection->Set##method( message, field, value ); \
			break; \
		}
		PARSE_PRIMITIVE( INT32, int32, Int32 )
		PARSE_PRIMITIVE( INT64, int64, Int64 )
		PARSE_PRIMITIVE( SINT32, int32, Int32 )
		PARSE_PRIMITIVE( SINT64, int64, Int64 )
		PARSE_PRIMITIVE( UINT32, uint32, UInt32 )
		PARSE_PRIMITIVE( UINT64, uint64, UInt64 )
		PARSE_PRIMITIVE( FIXED32, uint32, UInt32 )
		PARSE_PRIMITIVE( FIXED64, uint64, UInt64 )
		PARSE_PRIMITIVE( SFIXED32, int32, Int32 )
		PARSE_PRIMITIVE( SFIXED64, int64, Int64 )
		PARSE_PRIMITIVE( FLOAT, float, Float )
		PARSE_PRIMITIVE( DOUBLE, double, Double )
		PARSE_PRIMITIVE( BOOL, bool, Bool )
#undef PARSE_PRIMITIVE
		case FieldDescriptor::TYPE_ENUM:
		{
			int value;
			if ( !WireFormatLite::ReadPrimitive<int, WireFormatLite::TYPE_ENUM>( input, &value ) )
				return false;
			const EnumValueDescriptor *item = field->enum_type()->FindValueByNumber( value );
			if ( item )
			{
				if ( field->is_repeated() )
					reflection->AddEnum( message, field, item );
				else
					reflection->SetEnum( message, field, item );
			}
			else
			{
				const int64 raw = value;
				reflection->MutableUnknownFields( message )->AddVarint( WireFormatLite::GetTagFieldNumber( tag ), raw );
			}
			break;
		}
		case FieldDescriptor::TYPE_STRING:
		{
			string value;
			if ( !WireFormatLite::ReadString( input, &value ) )
				return false;
			VerifyUTF8String( value.data(), value.length(), PARSE );
			if ( field->is_repeated() )
				reflection->AddString( message, field, value );
			else
				reflection->SetString( message, field, value );
			break;
		}
		case FieldDescriptor::TYPE_BYTES:
		{
			string value;
			if ( !WireFormatLite::ReadBytes( input, &value ) )
				return false;
			if ( field->is_repeated() )
				reflection->AddString( message, field, value );
			else
				reflection->SetString( message, field, value );
			break;
		}
		case FieldDescriptor::TYPE_GROUP:
		{
			Message *group;
			if ( field->is_repeated() )
				group = reflection->AddMessage( message, field, input->GetExtensionFactory() );
			else
				group = reflection->MutableMessage( message, field, input->GetExtensionFactory() );
			if ( !WireFormatLite::ReadGroup( WireFormatLite::GetTagFieldNumber( tag ), input, group ) )
				return false;
			break;
		}
		case FieldDescriptor::TYPE_MESSAGE:
		{
			Message *child;
			if ( field->is_repeated() )
				child = reflection->AddMessage( message, field, input->GetExtensionFactory() );
			else
				child = reflection->MutableMessage( message, field, input->GetExtensionFactory() );
			if ( !WireFormatLite::ReadMessage( input, child ) )
				return false;
			break;
		}
		}
	}
	return true;
}

bool WireFormat::ParseAndMergeMessageSetItem( CodedInputStream *input, Message *message )
{
	const Reflection *reflection = message->GetReflection();
	uint32 messageTag = 0;
	const FieldDescriptor *field = NULL;
	string data;
	for ( ;; )
	{
		uint32 tag = input->ReadTag();
		if ( tag == 0 )
			return false;
		switch ( tag )
		{
		case WireFormatLite::kMessageSetTypeIdTag:
		{
			uint32 id;
			if ( !input->ReadVarint32( &id ) )
				return false;
			messageTag = WireFormatLite::MakeTag( id, WireFormatLite::WIRETYPE_LENGTH_DELIMITED );
			field = reflection->FindKnownExtensionByNumber( id );
			if ( !data.empty() )
			{
				io::ArrayInputStream bytes( data.data(), data.size() );
				CodedInputStream stream( &bytes );
				if ( !ParseAndMergeField( messageTag, field, message, &stream ) )
					return false;
				data.clear();
			}
			break;
		}
		case WireFormatLite::kMessageSetMessageTag:
			if ( !messageTag )
			{
				string part;
				uint32 size;
				if ( !input->ReadVarint32( &size ) )
					return false;
				if ( !input->ReadString( &part, size ) )
					return false;
				data.append( part );
			}
			else
			{
				if ( !ParseAndMergeField( messageTag, field, message, input ) )
					return false;
			}
			break;
		case WireFormatLite::kMessageSetItemEndTag:
			return true;
		default:
			if ( !SkipField( input, tag, NULL ) )
				return false;
		}
	}
}


void WireFormat::SerializeWithCachedSizes( const Message &message, int size, CodedOutputStream *output )
{
	const Descriptor *descriptor = message.GetDescriptor();
	const Reflection *reflection = message.GetReflection();
	int expected_endpoint = output->ByteCount() + size;

	std::vector<const FieldDescriptor *> fields;
	reflection->ListFields( message, &fields );
	for ( int i = 0; i < fields.size(); ++i )
		SerializeFieldWithCachedSizes( fields[i], message, output );

	if ( descriptor->options().message_set_wire_format() )
		SerializeUnknownMessageSetItems( reflection->GetUnknownFields( message ), output );
	else
		SerializeUnknownFields( reflection->GetUnknownFields( message ), output );

#line 731 "google/protobuf/wire_format.cc"
	GOOGLE_DCHECK_EQ( output->ByteCount(), expected_endpoint )
		<< ": Protocol message serialized to a size different from what was originally expected.  "
		   "Perhaps it was modified by another thread during serialization?";
}

void WireFormat::SerializeFieldWithCachedSizes( const FieldDescriptor *field, const Message &message, CodedOutputStream *output )
{
	const Reflection *reflection = message.GetReflection();
	if ( field->is_extension() && field->containing_type()->options().message_set_wire_format()
		&& field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE && !field->is_repeated() )
	{
		SerializeMessageSetItemWithCachedSizes( field, message, output );
		return;
	}

	int count = 0;
	if ( field->is_repeated() )
		count = reflection->FieldSize( message, field );
	else if ( reflection->HasField( message, field ) )
		count = 1;
	const bool packed = field->options().packed();
	if ( packed && count > 0 )
	{
		WireFormatLite::WriteTag( field->number(), WireFormatLite::WIRETYPE_LENGTH_DELIMITED, output );
		int size = FieldDataOnlyByteSize( field, message );
		output->WriteVarint32( size );
	}

	for ( int i = 0; i < count; ++i )
	{
		switch ( field->type() )
		{
#define WRITE_PRIMITIVE( kind, wire, ctype, method ) \
		case FieldDescriptor::TYPE_##kind: \
		{ \
			ctype value = field->is_repeated() \
				? reflection->GetRepeated##method( message, field, i ) \
				: reflection->Get##method( message, field ); \
			if ( packed ) \
				WireFormatLite::Write##wire##NoTag( value, output ); \
			else \
				WireFormatLite::Write##wire( field->number(), value, output ); \
			break; \
		}
		WRITE_PRIMITIVE( INT32, Int32, int32, Int32 )
		WRITE_PRIMITIVE( INT64, Int64, int64, Int64 )
		WRITE_PRIMITIVE( SINT32, SInt32, int32, Int32 )
		WRITE_PRIMITIVE( SINT64, SInt64, int64, Int64 )
		WRITE_PRIMITIVE( UINT32, UInt32, uint32, UInt32 )
		WRITE_PRIMITIVE( UINT64, UInt64, uint64, UInt64 )
		WRITE_PRIMITIVE( FIXED32, Fixed32, uint32, UInt32 )
		WRITE_PRIMITIVE( FIXED64, Fixed64, uint64, UInt64 )
		WRITE_PRIMITIVE( SFIXED32, SFixed32, int32, Int32 )
		WRITE_PRIMITIVE( SFIXED64, SFixed64, int64, Int64 )
		WRITE_PRIMITIVE( FLOAT, Float, float, Float )
		WRITE_PRIMITIVE( DOUBLE, Double, double, Double )
		WRITE_PRIMITIVE( BOOL, Bool, bool, Bool )
#undef WRITE_PRIMITIVE

		case FieldDescriptor::TYPE_GROUP:
		{
			WireFormatLite::WriteGroup( field->number(), field->is_repeated()
				? reflection->GetRepeatedMessage( message, field, i )
				: reflection->GetMessage( message, field ), output );
			break;
		}

		case FieldDescriptor::TYPE_MESSAGE:
		{
			WireFormatLite::WriteMessage( field->number(), field->is_repeated()
				? reflection->GetRepeatedMessage( message, field, i )
				: reflection->GetMessage( message, field ), output );
			break;
		}

		case FieldDescriptor::TYPE_ENUM:
		{
			const EnumValueDescriptor *value = field->is_repeated()
				? reflection->GetRepeatedEnum( message, field, i )
				: reflection->GetEnum( message, field );
			if ( packed )
				WireFormatLite::WriteEnumNoTag( value->number(), output );
			else
				WireFormatLite::WriteEnum( field->number(), value->number(), output );
			break;
		}

		case FieldDescriptor::TYPE_STRING:
		{
			string scratch;
			const string &value = field->is_repeated()
				? reflection->GetRepeatedStringReference( message, field, i, &scratch )
				: reflection->GetStringReference( message, field, &scratch );
			VerifyUTF8String( value.data(), value.length(), SERIALIZE );
			WireFormatLite::WriteString( field->number(), value, output );
			break;
		}

		case FieldDescriptor::TYPE_BYTES:
		{
			string scratch;
			const string &value = field->is_repeated()
				? reflection->GetRepeatedStringReference( message, field, i, &scratch )
				: reflection->GetStringReference( message, field, &scratch );
			WireFormatLite::WriteBytes( field->number(), value, output );
			break;
		}
		}
	}
}

void WireFormat::SerializeMessageSetItemWithCachedSizes( const FieldDescriptor *field, const Message &message, CodedOutputStream *output )
{
	const Reflection *reflection = message.GetReflection();
	output->WriteVarint32( WireFormatLite::kMessageSetItemStartTag );
	output->WriteVarint32( WireFormatLite::kMessageSetTypeIdTag );
	output->WriteVarint32( field->number() );
	output->WriteVarint32( WireFormatLite::kMessageSetMessageTag );
	const Message &value = reflection->GetMessage( message, field );
	output->WriteVarint32( value.GetCachedSize() );
	value.SerializeWithCachedSizes( output );
	output->WriteVarint32( WireFormatLite::kMessageSetItemEndTag );
}

int WireFormat::ByteSize( const Message &message )
{
	const Descriptor *descriptor = message.GetDescriptor();
	const Reflection *reflection = message.GetReflection();
	int size = 0;
	std::vector<const FieldDescriptor *> fields;
	reflection->ListFields( message, &fields );
	for ( int i = 0; i < fields.size(); ++i )
		size += FieldByteSize( fields[i], message );

	if ( descriptor->options().message_set_wire_format() )
		size += ComputeUnknownMessageSetItemsSize( reflection->GetUnknownFields( message ) );
	else
		size += ComputeUnknownFieldsSize( reflection->GetUnknownFields( message ) );
	return size;
}

int WireFormat::FieldByteSize( const FieldDescriptor *field, const Message &message )
{
	const Reflection *reflection = message.GetReflection();
	if ( field->is_extension() && field->containing_type()->options().message_set_wire_format()
		&& field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE && !field->is_repeated() )
		return MessageSetItemByteSize( field, message );

	int count = 0;
	if ( field->is_repeated() )
		count = reflection->FieldSize( message, field );
	else if ( reflection->HasField( message, field ) )
		count = 1;

	int data_size = FieldDataOnlyByteSize( field, message );
	int size = data_size;
	if ( field->options().packed() )
	{
		if ( data_size > 0 )
		{
			size += TagSize( field->number(), FieldDescriptor::TYPE_STRING );
			size += CodedOutputStream::VarintSize32( data_size );
		}
	}
	else
	{
		size += TagSize( field->number(), field->type() ) * count;
	}
	return size;
}

int WireFormat::FieldDataOnlyByteSize( const FieldDescriptor *field, const Message &message )
{
	const Reflection *reflection = message.GetReflection();
	int count = 0;
	if ( field->is_repeated() )
		count = reflection->FieldSize( message, field );
	else if ( reflection->HasField( message, field ) )
		count = 1;

	int size = 0;
	switch ( field->type() )
	{
#define VARIABLE_SIZE( kind, wire, method ) \
	case FieldDescriptor::TYPE_##kind: \
		if ( field->is_repeated() ) \
		{ \
			for ( int i = 0; i < count; ++i ) \
				size += WireFormatLite::wire##Size( reflection->GetRepeated##method( message, field, i ) ); \
		} \
		else \
		{ \
			size += WireFormatLite::wire##Size( reflection->Get##method( message, field ) ); \
		} \
		break;
	VARIABLE_SIZE( INT32, Int32, Int32 )
	VARIABLE_SIZE( INT64, Int64, Int64 )
	VARIABLE_SIZE( SINT32, SInt32, Int32 )
	VARIABLE_SIZE( SINT64, SInt64, Int64 )
	VARIABLE_SIZE( UINT32, UInt32, UInt32 )
	VARIABLE_SIZE( UINT64, UInt64, UInt64 )
#define FIXED_SIZE( kind, wire ) \
	case FieldDescriptor::TYPE_##kind: \
		size += count * WireFormatLite::k##wire##Size; \
		break;
	FIXED_SIZE( FIXED32, Fixed32 )
	FIXED_SIZE( FIXED64, Fixed64 )
	FIXED_SIZE( SFIXED32, SFixed32 )
	FIXED_SIZE( SFIXED64, SFixed64 )
	FIXED_SIZE( FLOAT, Float )
	FIXED_SIZE( DOUBLE, Double )
	FIXED_SIZE( BOOL, Bool )
#undef FIXED_SIZE

	VARIABLE_SIZE( GROUP, Group, Message )
	VARIABLE_SIZE( MESSAGE, Message, Message )
#undef VARIABLE_SIZE

	case FieldDescriptor::TYPE_ENUM:
		if ( field->is_repeated() )
		{
			for ( int i = 0; i < count; ++i )
				size += WireFormatLite::EnumSize( reflection->GetRepeatedEnum( message, field, i )->number() );
		}
		else
		{
			size += WireFormatLite::EnumSize( reflection->GetEnum( message, field )->number() );
		}
		break;

	case FieldDescriptor::TYPE_STRING:
	case FieldDescriptor::TYPE_BYTES:
		for ( int i = 0; i < count; ++i )
		{
			string scratch;
			const string &value = field->is_repeated()
				? reflection->GetRepeatedStringReference( message, field, i, &scratch )
				: reflection->GetStringReference( message, field, &scratch );
			size += WireFormatLite::StringSize( value );
		}
		break;
	}
	return size;
}

int WireFormat::MessageSetItemByteSize( const FieldDescriptor *field, const Message &message )
{
	const Reflection *reflection = message.GetReflection();
	int size = WireFormatLite::kMessageSetItemTagsSize;
	size += CodedOutputStream::VarintSize32( field->number() );
	const Message &value = reflection->GetMessage( message, field );
	int data_size = value.ByteSize();
	size += CodedOutputStream::VarintSize32( data_size );
	size += data_size;
	return size;
}
void WireFormat::VerifyUTF8StringFallback( const char *data, int size, Operation op )
{
	if ( !IsStructurallyValidUTF8( data, size ) )
	{
		const char *action = NULL;
		switch ( op )
		{
		case PARSE: action = "parsing"; break;
		case SERIALIZE: action = "serializing"; break;
		}
#line 1059
		GOOGLE_LOG( ERROR ) << "Encountered string containing invalid UTF-8 data while " << action
			<< " protocol buffer. Strings must contain only UTF-8; use the 'bytes' type for raw bytes.";
	}
}

}
}
}
