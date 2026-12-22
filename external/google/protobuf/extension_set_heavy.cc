#include <google/protobuf/extension_set.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/wire_format.h>
#include <google/protobuf/wire_format_lite_inl.h>

namespace google {
namespace protobuf {
namespace internal {

using io::CodedInputStream;
using io::CodedOutputStream;

class DescriptorPoolExtensionFinder : public ExtensionFinder
{
public:
	DescriptorPoolExtensionFinder( const DescriptorPool *pool, MessageFactory *factory, const Descriptor *type ) :
		pool_( pool ), factory_( factory ), type_( type ) {}
	virtual ~DescriptorPoolExtensionFinder() {}
	virtual bool Find( int number, ExtensionInfo *output );

private:
	const DescriptorPool *pool_;
	MessageFactory *factory_;
	const Descriptor *type_;
};

void ExtensionSet::AppendToList( const Descriptor *type, const DescriptorPool *pool,
	std::vector<const FieldDescriptor *> *output ) const
{
	for ( ExtensionMap::const_iterator iter = extensions_.begin(); iter != extensions_.end(); ++iter )
	{
		bool present = false;
		if ( iter->second.is_repeated )
			present = iter->second.GetSize() > 0;
		else
			present = !iter->second.is_cleared;
		if ( present )
		{
			if ( iter->second.descriptor == NULL )
				output->push_back( pool->FindExtensionByNumber( type, iter->first ) );
			else
				output->push_back( iter->second.descriptor );
		}
	}
}

inline FieldDescriptor::Type real_type( FieldType type )
{
#line 97 "google/protobuf/extension_set_heavy.cc"
	GOOGLE_DCHECK( type > 0 && type <= FieldDescriptor::MAX_TYPE );
	return static_cast<FieldDescriptor::Type>( type );
}

inline FieldDescriptor::CppType cpp_type( FieldType type )
{
	return FieldDescriptor::TypeToCppType( static_cast<FieldDescriptor::Type>( type ) );
}

#define CHECK_MESSAGE( extension, label ) \
	GOOGLE_DCHECK_EQ( (extension).is_repeated ? FieldDescriptor::LABEL_REPEATED : FieldDescriptor::LABEL_OPTIONAL, FieldDescriptor::LABEL_##label ); \
	GOOGLE_DCHECK_EQ( cpp_type((extension).type), FieldDescriptor::CPPTYPE_MESSAGE )

const MessageLite &ExtensionSet::GetMessage( int number, const Descriptor *type, MessageFactory *factory ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
	if ( iter == extensions_.end() || iter->second.is_cleared )
		return *factory->GetPrototype( type );
#line 120
	CHECK_MESSAGE( iter->second, OPTIONAL );
	return *iter->second.message_value;
}

MessageLite *ExtensionSet::MutableMessage( const FieldDescriptor *field, MessageFactory *factory )
{
	Extension *extension;
	if ( MaybeNewExtension( field->number(), field, &extension ) )
	{
		extension->type = field->type();
#line 130
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), FieldDescriptor::CPPTYPE_MESSAGE );
		extension->is_repeated = false;
		extension->is_packed = false;
		const Message *prototype = factory->GetPrototype( field->message_type() );
#line 135
		GOOGLE_CHECK( prototype != NULL );
		extension->message_value = prototype->New();
	}
	else
	{
#line 138
		CHECK_MESSAGE( *extension, OPTIONAL );
	}
	extension->is_cleared = false;
	return extension->message_value;
}

MessageLite *ExtensionSet::AddMessage( const FieldDescriptor *field, MessageFactory *factory )
{
	Extension *extension;
	if ( MaybeNewExtension( field->number(), field, &extension ) )
	{
		extension->type = field->type();
#line 149
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), FieldDescriptor::CPPTYPE_MESSAGE );
		extension->is_repeated = true;
		extension->repeated_message_value = new RepeatedPtrField<MessageLite>;
	}
	else
	{
#line 154
		CHECK_MESSAGE( *extension, REPEATED );
	}
	MessageLite *result = extension->repeated_message_value->AddFromCleared<GenericTypeHandler<MessageLite> >();
	if ( !result )
	{
		const MessageLite *prototype;
		if ( extension->repeated_message_value->size() == 0 )
		{
			prototype = factory->GetPrototype( field->message_type() );
#line 165
			GOOGLE_CHECK( prototype != NULL );
		}
		else
			prototype = &extension->repeated_message_value->Get( 0 );
		result = prototype->New();
		extension->repeated_message_value->AddAllocated( result );
	}
	return result;
}
#undef CHECK_MESSAGE

static bool ValidateEnumUsingDescriptor( const void *arg, int number )
{
	return static_cast<const EnumDescriptor *>( arg )->FindValueByNumber( number ) != NULL;
}

bool DescriptorPoolExtensionFinder::Find( int number, ExtensionInfo *output )
{
	const FieldDescriptor *field = pool_->FindExtensionByNumber( type_, number );
	if ( !field )
		return false;
	output->type = field->type();
	output->is_repeated = field->is_repeated();
	output->is_packed = field->options().packed();
	output->descriptor = field;
	if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
	{
		output->message_prototype = factory_->GetPrototype( field->message_type() );
#line 193
		GOOGLE_CHECK( output->message_prototype != NULL )
			<< "Extension factory's GetPrototype() returned NULL for extension: " << field->full_name();
	}
	else if ( field->cpp_type() == FieldDescriptor::CPPTYPE_ENUM )
	{
		output->enum_validity_check.func = &ValidateEnumUsingDescriptor;
		output->enum_validity_check.arg = field->enum_type();
	}
	return true;
}

bool ExtensionSet::ParseField( uint32 tag, CodedInputStream *input, const Message *message, UnknownFieldSet *unknown )
{
	UnknownFieldSetFieldSkipper skipper( unknown );
	if ( input->GetExtensionPool() == NULL )
	{
		GeneratedExtensionFinder finder( message );
		return ParseField( tag, input, &finder, &skipper );
	}
	else
	{
		DescriptorPoolExtensionFinder finder( input->GetExtensionPool(), input->GetExtensionFactory(), message->GetDescriptor() );
		return ParseField( tag, input, &finder, &skipper );
	}
}

bool ExtensionSet::ParseMessageSet( CodedInputStream *input, const Message *message, UnknownFieldSet *unknown )
{
	UnknownFieldSetFieldSkipper skipper( unknown );
	if ( input->GetExtensionPool() == NULL )
	{
		GeneratedExtensionFinder finder( message );
		return ParseMessageSet( input, &finder, &skipper );
	}
	else
	{
		DescriptorPoolExtensionFinder finder( input->GetExtensionPool(), input->GetExtensionFactory(), message->GetDescriptor() );
		return ParseMessageSet( input, &finder, &skipper );
	}
}

int ExtensionSet::SpaceUsedExcludingSelf() const
{
	int total = sizeof( ExtensionMap::value_type ) * extensions_.size();
	ExtensionMap::const_iterator iter = extensions_.begin();
	ExtensionMap::const_iterator end = extensions_.end();
	for ( ; iter != end; ++iter )
		total += iter->second.SpaceUsedExcludingSelf();
	return total;
}

inline int ExtensionSet::RepeatedMessage_SpaceUsedExcludingSelf( RepeatedPtrFieldBase *base )
{
	return base->SpaceUsedExcludingSelf<GenericTypeHandler<Message> >();
}

int ExtensionSet::Extension::SpaceUsedExcludingSelf() const
{
	int size = 0;
	if ( is_repeated )
	{
		switch ( cpp_type( type ) )
		{
#define REPEATED_SPACE( kind, member ) \
		case FieldDescriptor::CPPTYPE_##kind: \
			size += sizeof( *repeated_##member##_value ) + repeated_##member##_value->SpaceUsedExcludingSelf(); \
			break;
		REPEATED_SPACE( INT32, int32 )
		REPEATED_SPACE( INT64, int64 )
		REPEATED_SPACE( UINT32, uint32 )
		REPEATED_SPACE( UINT64, uint64 )
		REPEATED_SPACE( FLOAT, float )
		REPEATED_SPACE( DOUBLE, double )
		REPEATED_SPACE( BOOL, bool )
		REPEATED_SPACE( ENUM, enum )
		REPEATED_SPACE( STRING, string )
#undef REPEATED_SPACE
		case FieldDescriptor::CPPTYPE_MESSAGE:
			size += sizeof( *repeated_message_value ) + RepeatedMessage_SpaceUsedExcludingSelf( repeated_message_value );
			break;
		}
	}
	else
	{
		switch ( cpp_type( type ) )
		{
		case FieldDescriptor::CPPTYPE_STRING:
			size += sizeof( string ) + StringSpaceUsedExcludingSelf( *string_value );
			break;
		case FieldDescriptor::CPPTYPE_MESSAGE:
			size += down_cast<Message *>( message_value )->SpaceUsed();
			break;
		default:
			break;
		}
	}
	return size;
}

uint8 *ExtensionSet::SerializeWithCachedSizesToArray( int start, int end, uint8 *target ) const
{
	ExtensionMap::const_iterator iter;
	for ( iter = extensions_.lower_bound( start ); iter != extensions_.end() && iter->first < end; ++iter )
		target = iter->second.SerializeFieldWithCachedSizesToArray( iter->first, target );
	return target;
}

uint8 *ExtensionSet::SerializeMessageSetWithCachedSizesToArray( uint8 *target ) const
{
	ExtensionMap::const_iterator iter;
	for ( iter = extensions_.begin(); iter != extensions_.end(); ++iter )
		target = iter->second.SerializeMessageSetItemWithCachedSizesToArray( iter->first, target );
	return target;
}


uint8 *ExtensionSet::Extension::SerializeFieldWithCachedSizesToArray( int number, uint8 *target ) const
{
	if ( is_repeated )
	{
		if ( is_packed )
		{
			if ( cached_size == 0 )
				return target;
			target = WireFormatLite::WriteTagToArray( number, WireFormatLite::WIRETYPE_LENGTH_DELIMITED, target );
			target = WireFormatLite::WriteInt32NoTagToArray( cached_size, target );
			switch ( real_type( type ) )
			{
#define WRITE_PACKED( kind, wire, member ) \
			case FieldDescriptor::TYPE_##kind: \
				for ( int i = 0; i < repeated_##member##_value->size(); ++i ) \
					target = WireFormatLite::Write##wire##NoTagToArray( repeated_##member##_value->Get( i ), target ); \
				break;
			WRITE_PACKED( INT32, Int32, int32 )
			WRITE_PACKED( INT64, Int64, int64 )
			WRITE_PACKED( UINT32, UInt32, uint32 )
			WRITE_PACKED( UINT64, UInt64, uint64 )
			WRITE_PACKED( SINT32, SInt32, int32 )
			WRITE_PACKED( SINT64, SInt64, int64 )
			WRITE_PACKED( FIXED32, Fixed32, uint32 )
			WRITE_PACKED( FIXED64, Fixed64, uint64 )
			WRITE_PACKED( SFIXED32, SFixed32, int32 )
			WRITE_PACKED( SFIXED64, SFixed64, int64 )
			WRITE_PACKED( FLOAT, Float, float )
			WRITE_PACKED( DOUBLE, Double, double )
			WRITE_PACKED( BOOL, Bool, bool )
			WRITE_PACKED( ENUM, Enum, enum )
#undef WRITE_PACKED
			case FieldDescriptor::TYPE_STRING:
			case FieldDescriptor::TYPE_GROUP:
			case FieldDescriptor::TYPE_MESSAGE:
			case FieldDescriptor::TYPE_BYTES:
#line 363
				GOOGLE_LOG( FATAL ) << "Non-primitive types can't be packed.";
				break;
			}
		}
		else
		{
			switch ( real_type( type ) )
			{
#define WRITE_REPEATED( kind, wire, member ) \
			case FieldDescriptor::TYPE_##kind: \
				for ( int i = 0; i < repeated_##member##_value->size(); ++i ) \
					target = WireFormatLite::Write##wire##ToArray( number, repeated_##member##_value->Get( i ), target ); \
				break;
			WRITE_REPEATED( INT32, Int32, int32 )
			WRITE_REPEATED( INT64, Int64, int64 )
			WRITE_REPEATED( UINT32, UInt32, uint32 )
			WRITE_REPEATED( UINT64, UInt64, uint64 )
			WRITE_REPEATED( SINT32, SInt32, int32 )
			WRITE_REPEATED( SINT64, SInt64, int64 )
			WRITE_REPEATED( FIXED32, Fixed32, uint32 )
			WRITE_REPEATED( FIXED64, Fixed64, uint64 )
			WRITE_REPEATED( SFIXED32, SFixed32, int32 )
			WRITE_REPEATED( SFIXED64, SFixed64, int64 )
			WRITE_REPEATED( FLOAT, Float, float )
			WRITE_REPEATED( DOUBLE, Double, double )
			WRITE_REPEATED( BOOL, Bool, bool )
			WRITE_REPEATED( STRING, String, string )
			WRITE_REPEATED( BYTES, Bytes, string )
			WRITE_REPEATED( ENUM, Enum, enum )
			WRITE_REPEATED( GROUP, Group, message )
			WRITE_REPEATED( MESSAGE, Message, message )
#undef WRITE_REPEATED
			}
		}
	}
	else if ( !is_cleared )
	{
		switch ( real_type( type ) )
		{
#define WRITE_SINGLE( kind, wire, value ) \
		case FieldDescriptor::TYPE_##kind: \
			target = WireFormatLite::Write##wire##ToArray( number, value, target ); \
			break;
		WRITE_SINGLE( INT32, Int32, int32_value )
		WRITE_SINGLE( INT64, Int64, int64_value )
		WRITE_SINGLE( UINT32, UInt32, uint32_value )
		WRITE_SINGLE( UINT64, UInt64, uint64_value )
		WRITE_SINGLE( SINT32, SInt32, int32_value )
		WRITE_SINGLE( SINT64, SInt64, int64_value )
		WRITE_SINGLE( FIXED32, Fixed32, uint32_value )
		WRITE_SINGLE( FIXED64, Fixed64, uint64_value )
		WRITE_SINGLE( SFIXED32, SFixed32, int32_value )
		WRITE_SINGLE( SFIXED64, SFixed64, int64_value )
		WRITE_SINGLE( FLOAT, Float, float_value )
		WRITE_SINGLE( DOUBLE, Double, double_value )
		WRITE_SINGLE( BOOL, Bool, bool_value )
		WRITE_SINGLE( STRING, String, *string_value )
		WRITE_SINGLE( BYTES, Bytes, *string_value )
		WRITE_SINGLE( ENUM, Enum, enum_value )
		WRITE_SINGLE( GROUP, Group, *message_value )
		WRITE_SINGLE( MESSAGE, Message, *message_value )
#undef WRITE_SINGLE
		}
	}
	return target;
}

uint8 *ExtensionSet::Extension::SerializeMessageSetItemWithCachedSizesToArray( int number, uint8 *target ) const
{
	if ( type != FieldDescriptor::TYPE_MESSAGE || is_repeated )
	{
#line 434
		GOOGLE_LOG( WARNING ) << "Invalid message set extension.";
		return SerializeFieldWithCachedSizesToArray( number, target );
	}
	if ( is_cleared )
		return target;

	target = CodedOutputStream::WriteTagToArray( WireFormatLite::kMessageSetItemStartTag, target );
	target = WireFormatLite::WriteUInt32ToArray( WireFormatLite::kMessageSetTypeIdNumber, number, target );
	target = WireFormatLite::WriteMessageToArray( WireFormatLite::kMessageSetMessageNumber, *message_value, target );
	target = CodedOutputStream::WriteTagToArray( WireFormatLite::kMessageSetItemEndTag, target );
	return target;
}

}
}
}
