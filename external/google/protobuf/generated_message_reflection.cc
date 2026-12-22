#include <google/protobuf/generated_message_reflection.h>
#include <google/protobuf/repeated_field.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/extension_set.h>
#include <google/protobuf/descriptor.pb.h>
#include <algorithm>

namespace google {
namespace protobuf {
namespace internal {

namespace {
const string kEmptyString;
}

int StringSpaceUsedExcludingSelf( const string &s )
{
	const char *start = reinterpret_cast<const char *>( &s );
	const char *end = reinterpret_cast<const char *>( &s + 1 );
	if ( s.data() >= start && s.data() <= end )
		return 0;
	return s.capacity();
}

bool ParseNamedEnum( const EnumDescriptor *descriptor, const string &name, int *value )
{
	const EnumValueDescriptor *item = descriptor->FindValueByName( name );
	if ( !item )
		return false;
	*value = item->number();
	return true;
}

const string &NameOfEnum( const EnumDescriptor *descriptor, int number )
{
	static const string kEmptyString;
	const EnumValueDescriptor *value = descriptor->FindValueByNumber( number );
	if ( value )
		return value->name();
	return kEmptyString;
}

namespace {

void ReportReflectionUsageError( const Descriptor *descriptor, const FieldDescriptor *field,
	const char *method, const char *problem )
{
#line 86 "google/protobuf/generated_message_reflection.cc"
	GOOGLE_LOG( FATAL ) << "Protocol Buffer reflection usage error:\n  Method      : google::protobuf::Reflection::" << method
		<< "\n  Message type: " << descriptor->full_name() << "\n  Field       : " << field->full_name()
		<< "\n  Problem     : " << problem;
}

const char *cpptype_names_[] =
{
	"INVALID_CPPTYPE", "CPPTYPE_INT32", "CPPTYPE_INT64", "CPPTYPE_UINT32", "CPPTYPE_UINT64",
	"CPPTYPE_DOUBLE", "CPPTYPE_FLOAT", "CPPTYPE_BOOL", "CPPTYPE_ENUM", "CPPTYPE_STRING", "CPPTYPE_MESSAGE"
};

static void ReportReflectionUsageTypeError( const Descriptor *descriptor, const FieldDescriptor *field,
	const char *method, FieldDescriptor::CppType expected )
{
#line 112
	GOOGLE_LOG( FATAL ) << "Protocol Buffer reflection usage error:\n  Method      : google::protobuf::Reflection::" << method
		<< "\n  Message type: " << descriptor->full_name() << "\n  Field       : " << field->full_name()
		<< "\n  Problem     : Field is not the right type for this message:\n    Expected  : " << cpptype_names_[expected]
		<< "\n    Field type: " << cpptype_names_[field->cpp_type()];
}

static void ReportReflectionUsageEnumTypeError( const Descriptor *descriptor, const FieldDescriptor *field,
	const char *method, const EnumValueDescriptor *value )
{
#line 125
	GOOGLE_LOG( FATAL ) << "Protocol Buffer reflection usage error:\n  Method      : google::protobuf::Reflection::" << method
		<< "\n  Message type: " << descriptor->full_name() << "\n  Field       : " << field->full_name()
		<< "\n  Problem     : Enum value did not match field type:\n    Expected  : " << field->enum_type()->full_name()
		<< "\n    Actual    : " << value->full_name();
}

}

#define CHECK_OWNER( method ) \
	if ( field->containing_type() != descriptor_ ) \
		ReportReflectionUsageError( descriptor_, field, #method, "Field does not match message type." )

#define CHECK_SINGULAR( method ) \
	CHECK_OWNER( method ); \
	if ( field->label() == FieldDescriptor::LABEL_REPEATED ) \
		ReportReflectionUsageError( descriptor_, field, #method, "Field is repeated; the method requires a singular field." )

#define CHECK_REPEATED( method ) \
	CHECK_OWNER( method ); \
	if ( field->label() != FieldDescriptor::LABEL_REPEATED ) \
		ReportReflectionUsageError( descriptor_, field, #method, "Field is singular; the method requires a repeated field." )

#define CHECK_TYPE( method, kind ) \
	if ( field->cpp_type() != FieldDescriptor::CPPTYPE_##kind ) \
		ReportReflectionUsageTypeError( descriptor_, field, #method, FieldDescriptor::CPPTYPE_##kind )

#define CHECK_ENUM( method ) \
	if ( value->type() != field->enum_type() ) \
		ReportReflectionUsageEnumTypeError( descriptor_, field, #method, value )

GeneratedMessageReflection::GeneratedMessageReflection( const Descriptor *descriptor, const Message *instance,
	const int *offsets, int hasBits, int unknown, int extensions, const DescriptorPool *pool,
	MessageFactory *factory, int objectSize ) :
	descriptor_( descriptor ), default_instance_( instance ), offsets_( offsets ),
	has_bits_offset_( hasBits ), unknown_fields_offset_( unknown ), extensions_offset_( extensions ),
	object_size_( objectSize ), descriptor_pool_( pool ? pool : DescriptorPool::generated_pool() ), message_factory_( factory )
{
}

GeneratedMessageReflection::~GeneratedMessageReflection()
{
}

const UnknownFieldSet &GeneratedMessageReflection::GetUnknownFields( const Message &message ) const
{
	const char *ptr = reinterpret_cast<const char *>( &message ) + unknown_fields_offset_;
	return *reinterpret_cast<const UnknownFieldSet *>( ptr );
}

UnknownFieldSet *GeneratedMessageReflection::MutableUnknownFields( Message *message ) const
{
	char *ptr = reinterpret_cast<char *>( message ) + unknown_fields_offset_;
	return reinterpret_cast<UnknownFieldSet *>( ptr );
}

int GeneratedMessageReflection::SpaceUsed( const Message &message ) const
{
	int size = object_size_;
	size += GetUnknownFields( message ).SpaceUsedExcludingSelf();
	if ( extensions_offset_ != -1 )
		size += GetExtensionSet( message ).SpaceUsedExcludingSelf();

	for ( int i = 0; i < descriptor_->field_count(); ++i )
	{
		const FieldDescriptor *field = descriptor_->field( i );
		if ( field->is_repeated() )
		{
			switch ( field->cpp_type() )
			{
#define FIELD_SPACE( kind, ctype ) \
			case FieldDescriptor::CPPTYPE_##kind: \
				size += GetRaw<RepeatedField<ctype> >( message, field ).SpaceUsedExcludingSelf(); \
				break;
			FIELD_SPACE( INT32, int32 )
			FIELD_SPACE( INT64, int64 )
			FIELD_SPACE( UINT32, uint32 )
			FIELD_SPACE( UINT64, uint64 )
			FIELD_SPACE( DOUBLE, double )
			FIELD_SPACE( FLOAT, float )
			FIELD_SPACE( BOOL, bool )
			FIELD_SPACE( ENUM, int )
#undef FIELD_SPACE
			case FieldDescriptor::CPPTYPE_STRING:
				switch ( field->options().ctype() )
				{
				default:
					size += GetRaw<RepeatedPtrField<string> >( message, field ).SpaceUsedExcludingSelf();
					break;
				}
				break;
			case FieldDescriptor::CPPTYPE_MESSAGE:
				size += GetRaw<RepeatedPtrFieldBase>( message, field ).SpaceUsedExcludingSelf<GenericTypeHandler<Message> >();
				break;
			}
		}
		else
		{
			switch ( field->cpp_type() )
			{
			case FieldDescriptor::CPPTYPE_STRING:
				switch ( field->options().ctype() )
				{
				default:
					const string *value = GetField<const string *>( message, field );
					const string *default_value = DefaultRaw<const string *>( field );
					if ( value != default_value )
						size += sizeof( string ) + StringSpaceUsedExcludingSelf( *value );
					break;
				}
				break;
			case FieldDescriptor::CPPTYPE_MESSAGE:
				if ( &message != default_instance_ )
				{
					const Message *value = GetRaw<const Message *>( message, field );
					if ( value != NULL )
						size += value->SpaceUsed();
				}
				break;
			case FieldDescriptor::CPPTYPE_INT32:
			case FieldDescriptor::CPPTYPE_INT64:
			case FieldDescriptor::CPPTYPE_UINT32:
			case FieldDescriptor::CPPTYPE_UINT64:
			case FieldDescriptor::CPPTYPE_FLOAT:
			case FieldDescriptor::CPPTYPE_DOUBLE:
			case FieldDescriptor::CPPTYPE_BOOL:
			case FieldDescriptor::CPPTYPE_ENUM:
				break;
			}
		}
	}
	return size;
}

void GeneratedMessageReflection::Swap( Message *message1, Message *message2 ) const
{
	if ( message1 == message2 )
		return;
#line 318
	GOOGLE_CHECK_EQ( message1->GetReflection(), this )
		<< "First argument to Swap() (of type \"" << message1->GetDescriptor()->full_name()
		<< "\") is not compatible with this reflection object (which is for type \"" << descriptor_->full_name()
		<< "\").  Note that the exact same class is required; not just the same descriptor.";
#line 325
	GOOGLE_CHECK_EQ( message2->GetReflection(), this )
		<< "Second argument to Swap() (of type \"" << message1->GetDescriptor()->full_name()
		<< "\") is not compatible with this reflection object (which is for type \"" << descriptor_->full_name()
		<< "\").  Note that the exact same class is required; not just the same descriptor.";

	uint32 *bits1 = MutableHasBits( message1 );
	uint32 *bits2 = MutableHasBits( message2 );
	int count = ( descriptor_->field_count() + 31 ) / 32;
	for ( int i = 0; i < count; ++i )
		std::swap( bits1[i], bits2[i] );

	for ( int i = 0; i < descriptor_->field_count(); ++i )
	{
		const FieldDescriptor *field = descriptor_->field( i );
		if ( field->is_repeated() )
		{
			switch ( field->cpp_type() )
			{
#define SWAP_REPEATED( kind, ctype ) \
			case FieldDescriptor::CPPTYPE_##kind: \
				MutableRaw<RepeatedField<ctype> >( message1, field )->Swap( MutableRaw<RepeatedField<ctype> >( message2, field ) ); \
				break;
			SWAP_REPEATED( INT32, int32 )
			SWAP_REPEATED( INT64, int64 )
			SWAP_REPEATED( UINT32, uint32 )
			SWAP_REPEATED( UINT64, uint64 )
			SWAP_REPEATED( FLOAT, float )
			SWAP_REPEATED( DOUBLE, double )
			SWAP_REPEATED( BOOL, bool )
			SWAP_REPEATED( ENUM, int )
#undef SWAP_REPEATED
			case FieldDescriptor::CPPTYPE_STRING:
			case FieldDescriptor::CPPTYPE_MESSAGE:
				MutableRaw<RepeatedPtrFieldBase>( message1, field )->Swap( MutableRaw<RepeatedPtrFieldBase>( message2, field ) );
				break;
			default:
#line 368
				GOOGLE_LOG( FATAL ) << "Unimplemented type: " << field->cpp_type();
			}
		}
		else
		{
			switch ( field->cpp_type() )
			{
#define SWAP_SINGLE( kind, ctype ) \
			case FieldDescriptor::CPPTYPE_##kind: \
				std::swap( *MutableRaw<ctype>( message1, field ), *MutableRaw<ctype>( message2, field ) ); \
				break;
			SWAP_SINGLE( INT32, int32 )
			SWAP_SINGLE( INT64, int64 )
			SWAP_SINGLE( UINT32, uint32 )
			SWAP_SINGLE( UINT64, uint64 )
			SWAP_SINGLE( FLOAT, float )
			SWAP_SINGLE( DOUBLE, double )
			SWAP_SINGLE( BOOL, bool )
			SWAP_SINGLE( ENUM, int )
			SWAP_SINGLE( MESSAGE, Message * )
#undef SWAP_SINGLE
			case FieldDescriptor::CPPTYPE_STRING:
				switch ( field->options().ctype() )
				{
				default:
					std::swap( *MutableRaw<string *>( message1, field ), *MutableRaw<string *>( message2, field ) );
					break;
				}
				break;
			default:
#line 400
				GOOGLE_LOG( FATAL ) << "Unimplemented type: " << field->cpp_type();
			}
		}
	}

	if ( extensions_offset_ != -1 )
		MutableExtensionSet( message1 )->Swap( MutableExtensionSet( message2 ) );
	MutableUnknownFields( message1 )->Swap( MutableUnknownFields( message2 ) );
}

bool GeneratedMessageReflection::HasField( const Message &message, const FieldDescriptor *field ) const
{
	CHECK_SINGULAR( HasField );
	if ( field->is_extension() )
		return GetExtensionSet( message ).Has( field->number() );
	return HasBit( message, field );
}

int GeneratedMessageReflection::FieldSize( const Message &message, const FieldDescriptor *field ) const
{
	CHECK_REPEATED( FieldSize );
	if ( field->is_extension() )
		return GetExtensionSet( message ).ExtensionSize( field->number() );
	switch ( field->cpp_type() )
	{
#define FIELD_SIZE( kind, ctype ) \
	case FieldDescriptor::CPPTYPE_##kind: \
		return GetRaw<RepeatedField<ctype> >( message, field ).size();
	FIELD_SIZE( INT32, int32 )
	FIELD_SIZE( INT64, int64 )
	FIELD_SIZE( UINT32, uint32 )
	FIELD_SIZE( UINT64, uint64 )
	FIELD_SIZE( DOUBLE, double )
	FIELD_SIZE( FLOAT, float )
	FIELD_SIZE( BOOL, bool )
	FIELD_SIZE( ENUM, int )
#undef FIELD_SIZE
	case FieldDescriptor::CPPTYPE_STRING:
	case FieldDescriptor::CPPTYPE_MESSAGE:
		return GetRaw<RepeatedPtrFieldBase>( message, field ).size();
	}
#line 454
	GOOGLE_LOG( FATAL ) << "Can't get here.";
	return 0;
}

void GeneratedMessageReflection::ClearField( Message *message, const FieldDescriptor *field ) const
{
	CHECK_OWNER( ClearField );
	if ( field->is_extension() )
	{
		MutableExtensionSet( message )->ClearExtension( field->number() );
	}
	else if ( !field->is_repeated() )
	{
		if ( HasBit( *message, field ) )
		{
			ClearBit( message, field );
			switch ( field->cpp_type() )
			{
#define CLEAR_SINGLE( kind, ctype ) \
			case FieldDescriptor::CPPTYPE_##kind: \
				*MutableRaw<ctype>( message, field ) = field->default_value_##ctype(); \
				break;
			CLEAR_SINGLE( INT32, int32 )
			CLEAR_SINGLE( INT64, int64 )
			CLEAR_SINGLE( UINT32, uint32 )
			CLEAR_SINGLE( UINT64, uint64 )
			CLEAR_SINGLE( FLOAT, float )
			CLEAR_SINGLE( DOUBLE, double )
			CLEAR_SINGLE( BOOL, bool )
#undef CLEAR_SINGLE
			case FieldDescriptor::CPPTYPE_ENUM:
				*MutableRaw<int>( message, field ) = field->default_value_enum()->number();
				break;
			case FieldDescriptor::CPPTYPE_STRING:
				switch ( field->options().ctype() )
				{
				default:
				{
					const string *default_value = DefaultRaw<const string *>( field );
					string **value = MutableRaw<string *>( message, field );
					if ( *value != default_value )
					{
						if ( field->has_default_value() )
							( *value )->assign( field->default_value_string() );
						else
							( *value )->clear();
					}
					break;
				}
				}
				break;
			case FieldDescriptor::CPPTYPE_MESSAGE:
				( *MutableRaw<Message *>( message, field ) )->Clear();
				break;
			}
		}
	}
	else
	{
		switch ( field->cpp_type() )
		{
#define REPEATED_FIELD( kind, ctype ) \
		case FieldDescriptor::CPPTYPE_##kind: \
			MutableRaw<RepeatedField<ctype> >( message, field )->Clear(); \
			break;
		REPEATED_FIELD( INT32, int32 )
		REPEATED_FIELD( INT64, int64 )
		REPEATED_FIELD( UINT32, uint32 )
		REPEATED_FIELD( UINT64, uint64 )
		REPEATED_FIELD( DOUBLE, double )
		REPEATED_FIELD( FLOAT, float )
		REPEATED_FIELD( BOOL, bool )
		REPEATED_FIELD( ENUM, int )
#undef REPEATED_FIELD
		case FieldDescriptor::CPPTYPE_STRING:
			switch ( field->options().ctype() )
			{
			default:
				MutableRaw<RepeatedPtrField<string> >( message, field )->Clear();
				break;
			}
			break;
		case FieldDescriptor::CPPTYPE_MESSAGE:
			MutableRaw<RepeatedPtrFieldBase>( message, field )->Clear<GenericTypeHandler<Message> >();
			break;
		}
	}
}

void GeneratedMessageReflection::RemoveLast( Message *message, const FieldDescriptor *field ) const
{
	CHECK_REPEATED( RemoveLast );
	if ( field->is_extension() )
	{
		MutableExtensionSet( message )->RemoveLast( field->number() );
		return;
	}
	switch ( field->cpp_type() )
	{
#define REPEATED_FIELD( kind, ctype ) \
	case FieldDescriptor::CPPTYPE_##kind: \
		MutableRaw<RepeatedField<ctype> >( message, field )->RemoveLast(); \
		break;
	REPEATED_FIELD( INT32, int32 )
	REPEATED_FIELD( INT64, int64 )
	REPEATED_FIELD( UINT32, uint32 )
	REPEATED_FIELD( UINT64, uint64 )
	REPEATED_FIELD( DOUBLE, double )
	REPEATED_FIELD( FLOAT, float )
	REPEATED_FIELD( BOOL, bool )
	REPEATED_FIELD( ENUM, int )
#undef REPEATED_FIELD
	case FieldDescriptor::CPPTYPE_STRING:
		switch ( field->options().ctype() )
		{
		default:
			MutableRaw<RepeatedPtrField<string> >( message, field )->RemoveLast();
			break;
		}
		break;
	case FieldDescriptor::CPPTYPE_MESSAGE:
		MutableRaw<RepeatedPtrFieldBase>( message, field )->RemoveLast<GenericTypeHandler<Message> >();
		break;
	}
}

void GeneratedMessageReflection::SwapElements( Message *message, const FieldDescriptor *field, int a, int b ) const
{
	CHECK_REPEATED( Swap );
	if ( field->is_extension() )
	{
		MutableExtensionSet( message )->SwapElements( field->number(), a, b );
		return;
	}
	switch ( field->cpp_type() )
	{
#define SWAP_ELEMENTS( kind, ctype ) \
	case FieldDescriptor::CPPTYPE_##kind: \
		MutableRaw<RepeatedField<ctype> >( message, field )->SwapElements( a, b ); \
		break;
	SWAP_ELEMENTS( INT32, int32 )
	SWAP_ELEMENTS( INT64, int64 )
	SWAP_ELEMENTS( UINT32, uint32 )
	SWAP_ELEMENTS( UINT64, uint64 )
	SWAP_ELEMENTS( DOUBLE, double )
	SWAP_ELEMENTS( FLOAT, float )
	SWAP_ELEMENTS( BOOL, bool )
	SWAP_ELEMENTS( ENUM, int )
#undef SWAP_ELEMENTS
	case FieldDescriptor::CPPTYPE_STRING:
	case FieldDescriptor::CPPTYPE_MESSAGE:
		MutableRaw<RepeatedPtrFieldBase>( message, field )->SwapElements( a, b );
		break;
	}
}

namespace {
struct FieldNumberSorter
{
	bool operator()( const FieldDescriptor *a, const FieldDescriptor *b ) const;
};

bool FieldNumberSorter::operator()( const FieldDescriptor *a, const FieldDescriptor *b ) const
{
	return a->number() < b->number();
}
}

void GeneratedMessageReflection::ListFields( const Message &message, std::vector<const FieldDescriptor *> *output ) const
{
	output->clear();
	if ( &message == default_instance_ )
		return;
	for ( int i = 0; i < descriptor_->field_count(); ++i )
	{
		const FieldDescriptor *field = descriptor_->field( i );
		if ( field->is_repeated() )
		{
			if ( FieldSize( message, field ) > 0 )
				output->push_back( field );
		}
		else if ( HasBit( message, field ) )
		{
			output->push_back( field );
		}
	}
	if ( extensions_offset_ != -1 )
		GetExtensionSet( message ).AppendToList( descriptor_, descriptor_pool_, output );
	std::sort( output->begin(), output->end(), FieldNumberSorter() );
}

#define PRIMITIVE_FIELDS( kind, method, ctype ) \
ctype GeneratedMessageReflection::Get##method( const Message &message, const FieldDescriptor *field ) const \
{ \
	CHECK_SINGULAR( Get##method ); \
	CHECK_TYPE( Get##method, kind ); \
	if ( field->is_extension() ) \
		return GetExtensionSet( message ).Get##method( field->number(), field->default_value_##ctype() ); \
	return GetField<ctype>( message, field ); \
} \
 \
void GeneratedMessageReflection::Set##method( Message *message, const FieldDescriptor *field, ctype value ) const \
{ \
	CHECK_SINGULAR( Set##method ); \
	CHECK_TYPE( Set##method, kind ); \
	if ( field->is_extension() ) \
		MutableExtensionSet( message )->Set##method( field->number(), field->type(), value, field ); \
	else \
		SetField<ctype>( message, field, value ); \
} \
 \
ctype GeneratedMessageReflection::GetRepeated##method( const Message &message, const FieldDescriptor *field, int index ) const \
{ \
	CHECK_REPEATED( GetRepeated##method ); \
	CHECK_TYPE( GetRepeated##method, kind ); \
	if ( field->is_extension() ) \
		return GetExtensionSet( message ).GetRepeated##method( field->number(), index ); \
	return GetRepeatedField<ctype>( message, field, index ); \
} \
 \
void GeneratedMessageReflection::SetRepeated##method( Message *message, const FieldDescriptor *field, int index, ctype value ) const \
{ \
	CHECK_REPEATED( SetRepeated##method ); \
	CHECK_TYPE( SetRepeated##method, kind ); \
	if ( field->is_extension() ) \
		MutableExtensionSet( message )->SetRepeated##method( field->number(), index, value ); \
	else \
		SetRepeatedField<ctype>( message, field, index, value ); \
} \
 \
void GeneratedMessageReflection::Add##method( Message *message, const FieldDescriptor *field, ctype value ) const \
{ \
	CHECK_REPEATED( Add##method ); \
	CHECK_TYPE( Add##method, kind ); \
	if ( field->is_extension() ) \
		MutableExtensionSet( message )->Add##method( field->number(), field->type(), field->options().packed(), value, field ); \
	else \
		AddField<ctype>( message, field, value ); \
}
PRIMITIVE_FIELDS( INT32, Int32, int32 )
PRIMITIVE_FIELDS( INT64, Int64, int64 )
PRIMITIVE_FIELDS( UINT32, UInt32, uint32 )
PRIMITIVE_FIELDS( UINT64, UInt64, uint64 )
PRIMITIVE_FIELDS( FLOAT, Float, float )
PRIMITIVE_FIELDS( DOUBLE, Double, double )
PRIMITIVE_FIELDS( BOOL, Bool, bool )
#undef PRIMITIVE_FIELDS

string GeneratedMessageReflection::GetString( const Message &message, const FieldDescriptor *field ) const
{
	CHECK_SINGULAR( GetString );
	CHECK_TYPE( GetString, STRING );
	if ( field->is_extension() )
		return GetExtensionSet( message ).GetString( field->number(), field->default_value_string() );

	switch ( field->options().ctype() )
	{
	default:
		return *GetField<const string *>( message, field );
	}
	GOOGLE_LOG( FATAL ) << "Can't get here.";
	return kEmptyString;
}

const string &GeneratedMessageReflection::GetStringReference( const Message &message, const FieldDescriptor *field, string *scratch ) const
{
	CHECK_SINGULAR( GetStringReference );
	CHECK_TYPE( GetStringReference, STRING );
	if ( field->is_extension() )
		return GetExtensionSet( message ).GetString( field->number(), field->default_value_string() );

	switch ( field->options().ctype() )
	{
	default:
		return *GetField<const string *>( message, field );
	}
	GOOGLE_LOG( FATAL ) << "Can't get here.";
	return kEmptyString;
}

void GeneratedMessageReflection::SetString( Message *message, const FieldDescriptor *field, const string &value ) const
{
	CHECK_SINGULAR( SetString );
	CHECK_TYPE( SetString, STRING );
	if ( field->is_extension() )
	{
		MutableExtensionSet( message )->SetString( field->number(), field->type(), value, field );
	}
	else
	{
		switch ( field->options().ctype() )
		{
		default:
			string **ptr = MutableField<string *>( message, field );
			if ( *ptr == DefaultRaw<const string *>( field ) )
				*ptr = new string( value );
			else
				( *ptr )->assign( value );
			break;
		}
	}
}

string GeneratedMessageReflection::GetRepeatedString( const Message &message, const FieldDescriptor *field, int index ) const
{
	CHECK_REPEATED( GetRepeatedString );
	CHECK_TYPE( GetRepeatedString, STRING );
	if ( field->is_extension() )
		return GetExtensionSet( message ).GetRepeatedString( field->number(), index );

	switch ( field->options().ctype() )
	{
	default:
		return GetRepeatedPtrField<string>( message, field, index );
	}
	GOOGLE_LOG( FATAL ) << "Can't get here.";
	return kEmptyString;
}

const string &GeneratedMessageReflection::GetRepeatedStringReference( const Message &message, const FieldDescriptor *field, int index, string *scratch ) const
{
	CHECK_REPEATED( GetRepeatedStringReference );
	CHECK_TYPE( GetRepeatedStringReference, STRING );
	if ( field->is_extension() )
		return GetExtensionSet( message ).GetRepeatedString( field->number(), index );

	switch ( field->options().ctype() )
	{
	default:
		return GetRepeatedPtrField<string>( message, field, index );
	}
	GOOGLE_LOG( FATAL ) << "Can't get here.";
	return kEmptyString;
}

void GeneratedMessageReflection::SetRepeatedString( Message *message, const FieldDescriptor *field, int index, const string &value ) const
{
	CHECK_REPEATED( SetRepeatedString );
	CHECK_TYPE( SetRepeatedString, STRING );
	if ( field->is_extension() )
	{
		MutableExtensionSet( message )->SetRepeatedString( field->number(), index, value );
		return;
	}
	switch ( field->options().ctype() )
	{
	default:
		*MutableRepeatedField<string>( message, field, index ) = value;
		break;
	}
}

void GeneratedMessageReflection::AddString( Message *message, const FieldDescriptor *field, const string &value ) const
{
	CHECK_REPEATED( AddString );
	CHECK_TYPE( AddString, STRING );
	if ( field->is_extension() )
	{
		MutableExtensionSet( message )->AddString( field->number(), field->type(), value, field );
		return;
	}
	switch ( field->options().ctype() )
	{
	default:
		*AddField<string>( message, field ) = value;
		break;
	}
}

const EnumValueDescriptor *GeneratedMessageReflection::GetEnum( const Message &message, const FieldDescriptor *field ) const
{
	CHECK_SINGULAR( GetEnum );
	CHECK_TYPE( GetEnum, ENUM );
	int number;
	if ( field->is_extension() )
		number = GetExtensionSet( message ).GetEnum( field->number(), field->default_value_enum()->number() );
	else
		number = GetField<int>( message, field );

	const EnumValueDescriptor *result = field->enum_type()->FindValueByNumber( number );
#line 895
	GOOGLE_DCHECK( result != NULL );
	return result;
}

void GeneratedMessageReflection::SetEnum( Message *message, const FieldDescriptor *field, const EnumValueDescriptor *value ) const
{
	CHECK_SINGULAR( SetEnum );
	CHECK_TYPE( SetEnum, ENUM );
	CHECK_ENUM( SetEnum );
	if ( field->is_extension() )
		MutableExtensionSet( message )->SetEnum( field->number(), field->type(), value->number(), field );
	else
		SetField<int>( message, field, value->number() );
}

const EnumValueDescriptor *GeneratedMessageReflection::GetRepeatedEnum( const Message &message, const FieldDescriptor *field, int index ) const
{
	CHECK_REPEATED( GetRepeatedEnum );
	CHECK_TYPE( GetRepeatedEnum, ENUM );
	int number;
	if ( field->is_extension() )
		number = GetExtensionSet( message ).GetRepeatedEnum( field->number(), index );
	else
		number = GetRepeatedField<int>( message, field, index );

	const EnumValueDescriptor *result = field->enum_type()->FindValueByNumber( number );
#line 925
	GOOGLE_DCHECK( result != NULL );
	return result;
}

void GeneratedMessageReflection::SetRepeatedEnum( Message *message, const FieldDescriptor *field, int index, const EnumValueDescriptor *value ) const
{
	CHECK_REPEATED( SetRepeatedEnum );
	CHECK_TYPE( SetRepeatedEnum, ENUM );
	CHECK_ENUM( SetRepeatedEnum );
	if ( field->is_extension() )
		MutableExtensionSet( message )->SetRepeatedEnum( field->number(), index, value->number() );
	else
		SetRepeatedField<int>( message, field, index, value->number() );
}

void GeneratedMessageReflection::AddEnum( Message *message, const FieldDescriptor *field, const EnumValueDescriptor *value ) const
{
	CHECK_REPEATED( AddEnum );
	CHECK_TYPE( AddEnum, ENUM );
	CHECK_ENUM( AddEnum );
	if ( field->is_extension() )
		MutableExtensionSet( message )->AddEnum( field->number(), field->type(), field->options().packed(), value->number(), field );
	else
		AddField<int>( message, field, value->number() );
}

const Message &GeneratedMessageReflection::GetMessage( const Message &message, const FieldDescriptor *field, MessageFactory *factory ) const
{
	CHECK_SINGULAR( GetMessage );
	CHECK_TYPE( GetMessage, MESSAGE );
	if ( field->is_extension() )
		return static_cast<const Message &>( GetExtensionSet( message ).GetMessage(
			field->number(), field->message_type(), factory ? factory : message_factory_ ) );

	const Message *value = GetRaw<const Message *>( message, field );
	if ( !value )
		value = DefaultRaw<const Message *>( field );
	return *value;
}

Message *GeneratedMessageReflection::MutableMessage( Message *message, const FieldDescriptor *field, MessageFactory *factory ) const
{
	CHECK_SINGULAR( MutableMessage );
	CHECK_TYPE( MutableMessage, MESSAGE );
	if ( field->is_extension() )
		return static_cast<Message *>( MutableExtensionSet( message )->MutableMessage( field, factory ? factory : message_factory_ ) );

	Message **value = MutableField<Message *>( message, field );
	if ( !*value )
	{
		const Message *prototype = DefaultRaw<const Message *>( field );
		*value = prototype->New();
	}
	return *value;
}

const Message &GeneratedMessageReflection::GetRepeatedMessage( const Message &message, const FieldDescriptor *field, int index ) const
{
	CHECK_REPEATED( GetRepeatedMessage );
	CHECK_TYPE( GetRepeatedMessage, MESSAGE );
	if ( field->is_extension() )
		return static_cast<const Message &>( GetExtensionSet( message ).GetRepeatedMessage( field->number(), index ) );
	return GetRaw<RepeatedPtrFieldBase>( message, field ).Get<GenericTypeHandler<Message> >( index );
}

Message *GeneratedMessageReflection::MutableRepeatedMessage( Message *message, const FieldDescriptor *field, int index ) const
{
	CHECK_REPEATED( MutableRepeatedMessage );
	CHECK_TYPE( MutableRepeatedMessage, MESSAGE );
	if ( field->is_extension() )
		return static_cast<Message *>( MutableExtensionSet( message )->MutableRepeatedMessage( field->number(), index ) );
	return MutableRaw<RepeatedPtrFieldBase>( message, field )->Mutable<GenericTypeHandler<Message> >( index );
}

Message *GeneratedMessageReflection::AddMessage( Message *message, const FieldDescriptor *field, MessageFactory *factory ) const
{
	CHECK_REPEATED( AddMessage );
	CHECK_TYPE( AddMessage, MESSAGE );
	if ( !factory )
		factory = message_factory_;
	if ( field->is_extension() )
		return static_cast<Message *>( MutableExtensionSet( message )->AddMessage( field, factory ) );

	RepeatedPtrFieldBase *values = MutableRaw<RepeatedPtrFieldBase>( message, field );
	Message *result = values->AddFromCleared<GenericTypeHandler<Message> >();
	if ( !result )
	{
		const Message *prototype;
		if ( values->size() == 0 )
			prototype = factory->GetPrototype( field->message_type() );
		else
			prototype = &values->Get<GenericTypeHandler<Message> >( 0 );
		result = prototype->New();
		values->AddAllocated<GenericTypeHandler<Message> >( result );
	}
	return result;
}

const FieldDescriptor *GeneratedMessageReflection::FindKnownExtensionByName( const string &name ) const
{
	if ( extensions_offset_ == -1 )
		return NULL;
	const FieldDescriptor *field = descriptor_pool_->FindExtensionByName( name );
	if ( field && field->containing_type() == descriptor_ )
		return field;
	if ( descriptor_->options().message_set_wire_format() )
	{
		const Descriptor *type = descriptor_pool_->FindMessageTypeByName( name );
		if ( type )
		{
			for ( int i = 0; i < type->extension_count(); ++i )
			{
				const FieldDescriptor *extension = type->extension( i );
				if ( extension->containing_type() == descriptor_
					&& extension->type() == FieldDescriptor::TYPE_MESSAGE
					&& extension->is_optional() && extension->message_type() == type )
					return extension;
			}
		}
	}
	return NULL;
}

const FieldDescriptor *GeneratedMessageReflection::FindKnownExtensionByNumber( int number ) const
{
	if ( extensions_offset_ == -1 )
		return NULL;
	return descriptor_pool_->FindExtensionByNumber( descriptor_, number );
}

#undef CHECK_OWNER
#undef CHECK_SINGULAR
#undef CHECK_REPEATED
#undef CHECK_TYPE
#undef CHECK_ENUM

inline const uint32 *GeneratedMessageReflection::GetHasBits( const Message &message ) const
{
	const char *ptr = reinterpret_cast<const char *>( &message ) + has_bits_offset_;
	return reinterpret_cast<const uint32 *>( ptr );
}

inline uint32 *GeneratedMessageReflection::MutableHasBits( Message *message ) const
{
	char *ptr = reinterpret_cast<char *>( message ) + has_bits_offset_;
	return reinterpret_cast<uint32 *>( ptr );
}

inline const ExtensionSet &GeneratedMessageReflection::GetExtensionSet( const Message &message ) const
{
#line 1136 "google/protobuf/generated_message_reflection.cc"
	GOOGLE_DCHECK_NE( extensions_offset_, -1 );
	const char *ptr = reinterpret_cast<const char *>( &message ) + extensions_offset_;
	return *reinterpret_cast<const ExtensionSet *>( ptr );
}

inline ExtensionSet *GeneratedMessageReflection::MutableExtensionSet( Message *message ) const
{
#line 1143
	GOOGLE_DCHECK_NE( extensions_offset_, -1 );
	char *ptr = reinterpret_cast<char *>( message ) + extensions_offset_;
	return reinterpret_cast<ExtensionSet *>( ptr );
}

inline bool GeneratedMessageReflection::HasBit( const Message &message, const FieldDescriptor *field ) const
{
	return ( GetHasBits( message )[field->index() / 32] & ( 1 << ( field->index() % 32 ) ) ) != 0;
}

inline void GeneratedMessageReflection::SetBit( Message *message, const FieldDescriptor *field ) const
{
	MutableHasBits( message )[field->index() / 32] |= 1u << ( field->index() % 32 );
}

inline void GeneratedMessageReflection::ClearBit( Message *message, const FieldDescriptor *field ) const
{
	MutableHasBits( message )[field->index() / 32] &= ~( 1u << ( field->index() % 32 ) );
}

template<class T>
const T &GeneratedMessageReflection::GetRaw( const Message &message, const FieldDescriptor *field ) const
{
	const char *ptr = reinterpret_cast<const char *>( &message ) + offsets_[field->index()];
	return *reinterpret_cast<const T *>( ptr );
}

template<class T>
T *GeneratedMessageReflection::MutableRaw( Message *message, const FieldDescriptor *field ) const
{
	char *ptr = reinterpret_cast<char *>( message ) + offsets_[field->index()];
	return reinterpret_cast<T *>( ptr );
}

template<class T>
const T &GeneratedMessageReflection::DefaultRaw( const FieldDescriptor *field ) const
{
	const char *ptr = reinterpret_cast<const char *>( default_instance_ ) + offsets_[field->index()];
	return *reinterpret_cast<const T *>( ptr );
}

template<class T>
const T &GeneratedMessageReflection::GetField( const Message &message, const FieldDescriptor *field ) const
{
	return GetRaw<T>( message, field );
}

template<class T>
void GeneratedMessageReflection::SetField( Message *message, const FieldDescriptor *field, const T &value ) const
{
	*MutableRaw<T>( message, field ) = value;
	SetBit( message, field );
}

template<class T>
T *GeneratedMessageReflection::MutableField( Message *message, const FieldDescriptor *field ) const
{
	SetBit( message, field );
	return MutableRaw<T>( message, field );
}

template<class T>
const T &GeneratedMessageReflection::GetRepeatedField( const Message &message, const FieldDescriptor *field, int index ) const
{
	return GetRaw<RepeatedField<T> >( message, field ).Get( index );
}

template<class T>
const T &GeneratedMessageReflection::GetRepeatedPtrField( const Message &message, const FieldDescriptor *field, int index ) const
{
	return GetRaw<RepeatedPtrField<T> >( message, field ).Get( index );
}

template<class T>
void GeneratedMessageReflection::SetRepeatedField( Message *message, const FieldDescriptor *field, int index, T value ) const
{
	MutableRaw<RepeatedField<T> >( message, field )->Set( index, value );
}

template<class T>
T *GeneratedMessageReflection::MutableRepeatedField( Message *message, const FieldDescriptor *field, int index ) const
{
	RepeatedPtrField<T> *values = MutableRaw<RepeatedPtrField<T> >( message, field );
	return values->Mutable( index );
}

template<class T>
void GeneratedMessageReflection::AddField( Message *message, const FieldDescriptor *field, const T &value ) const
{
	MutableRaw<RepeatedField<T> >( message, field )->Add( value );
}

template<class T>
T *GeneratedMessageReflection::AddField( Message *message, const FieldDescriptor *field ) const
{
	RepeatedPtrField<T> *values = MutableRaw<RepeatedPtrField<T> >( message, field );
	return values->Add();
}

}
}
}
