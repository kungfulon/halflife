#include <google/protobuf/stubs/hash.h>
#include <google/protobuf/extension_set.h>
#include <google/protobuf/wire_format_lite_inl.h>
#include <google/protobuf/io/zero_copy_stream_impl_lite.h>
#include <google/protobuf/stubs/map-util.h>
#include <google/protobuf/stubs/once.h>

namespace google {
namespace protobuf {
namespace internal {

using io::CodedInputStream;
using io::CodedOutputStream;

namespace {

inline WireFormatLite::FieldType real_type( FieldType type )
{
#line 53 "google/protobuf/extension_set.cc"
	GOOGLE_DCHECK( type > 0 && type <= WireFormatLite::MAX_FIELD_TYPE );
	return static_cast<WireFormatLite::FieldType>( type );
}

inline WireFormatLite::CppType cpp_type( FieldType type )
{
	return WireFormatLite::FieldTypeToCppType( real_type( type ) );
}

typedef hash_map<std::pair<const MessageLite *, int>, ExtensionInfo> ExtensionRegistry;
ExtensionRegistry *registry_ = NULL;
GOOGLE_PROTOBUF_DECLARE_ONCE( registry_init_ );

void DeleteRegistry()
{
	delete registry_;
	registry_ = NULL;
}

void InitRegistry()
{
	registry_ = new ExtensionRegistry;
	OnShutdown( &DeleteRegistry );
}

void Register( const MessageLite *message, int number, ExtensionInfo info )
{
	GoogleOnceInit( &registry_init_, &InitRegistry );
	if ( !InsertIfNotPresent( registry_, std::make_pair( message, number ), info ) )
	{
#line 85
		GOOGLE_LOG( FATAL ) << "Multiple extension registrations for type \"" << message->GetTypeName()
			<< "\", field number " << number << ".";
	}
}

const ExtensionInfo *FindRegisteredExtension( const MessageLite *message, int number )
{
	if ( registry_ )
		return FindOrNull( *registry_, std::make_pair( message, number ) );
	return NULL;
}

enum Label { OPTIONAL, REPEATED };
}

ExtensionFinder::~ExtensionFinder()
{
}

bool GeneratedExtensionFinder::Find( int number, ExtensionInfo *output )
{
	const ExtensionInfo *info = FindRegisteredExtension( message_, number );
	if ( !info )
		return false;
	*output = *info;
	return true;
}

void ExtensionSet::RegisterExtension( const MessageLite *message, int number, FieldType type, bool repeated, bool packed )
{
#line 115
	GOOGLE_DCHECK_NE( type, WireFormatLite::TYPE_ENUM );
	GOOGLE_DCHECK_NE( type, WireFormatLite::TYPE_MESSAGE );
	GOOGLE_DCHECK_NE( type, WireFormatLite::TYPE_GROUP );
	ExtensionInfo info( type, repeated, packed );
	Register( message, number, info );
}

static bool CallNoArgValidityFunc( const void *arg, int value )
{
	return reinterpret_cast<bool (*)( int )>( const_cast<void *>( arg ) )( value );
}

void ExtensionSet::RegisterEnumExtension( const MessageLite *message, int number, FieldType type, bool repeated,
	bool packed, bool (*is_valid)( int ) )
{
#line 139
	GOOGLE_DCHECK_EQ( type, WireFormatLite::TYPE_ENUM );
	ExtensionInfo info( type, repeated, packed );
	info.enum_validity_check.func = &CallNoArgValidityFunc;
	info.enum_validity_check.arg = reinterpret_cast<const void *>( is_valid );
	Register( message, number, info );
}

void ExtensionSet::RegisterMessageExtension( const MessageLite *message, int number, FieldType type,
	bool repeated, bool packed, const MessageLite *prototype )
{
#line 152
	GOOGLE_DCHECK( type == WireFormatLite::TYPE_MESSAGE || type == WireFormatLite::TYPE_GROUP );
	ExtensionInfo info( type, repeated, packed );
	info.message_prototype = prototype;
	Register( message, number, info );
}

ExtensionSet::ExtensionSet()
{
}

ExtensionSet::~ExtensionSet()
{
	for ( ExtensionMap::iterator iter = extensions_.begin(); iter != extensions_.end(); ++iter )
		iter->second.Free();
}

bool ExtensionSet::Has( int number ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
	if ( iter == extensions_.end() )
		return false;
#line 179
	GOOGLE_DCHECK( !iter->second.is_repeated );
	return !iter->second.is_cleared;
}

int ExtensionSet::ExtensionSize( int number ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
	if ( iter == extensions_.end() )
		return 0;
	return iter->second.GetSize();
}

void ExtensionSet::ClearExtension( int number )
{
	ExtensionMap::iterator iter = extensions_.find( number );
	if ( iter == extensions_.end() )
		return;
	iter->second.Clear();
}

#define CHECK_EXTENSION( extension, label, kind ) \
	GOOGLE_DCHECK_EQ( (extension).is_repeated ? REPEATED : OPTIONAL, label ); \
	GOOGLE_DCHECK_EQ( cpp_type((extension).type), WireFormatLite::CPPTYPE_##kind )

#define CHECK_PRESENT() \
	GOOGLE_DCHECK( iter != extensions_.end() ) << "Index out-of-bounds (field is empty)."

#define PRIMITIVE_ACCESSORS( kind, method, ctype, member ) \
ctype ExtensionSet::Get##method( int number, ctype default_value ) const \
{ \
	ExtensionMap::const_iterator iter = extensions_.find( number ); \
	if ( iter == extensions_.end() || iter->second.is_cleared ) \
		return default_value; \
	CHECK_EXTENSION( iter->second, OPTIONAL, kind ); \
	return iter->second.member##_value; \
} \
 \
void ExtensionSet::Set##method( int number, FieldType type, ctype value, const FieldDescriptor *descriptor ) \
{ \
	Extension *extension; \
	if ( MaybeNewExtension( number, descriptor, &extension ) ) \
	{ \
		extension->type = type; \
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_##kind ); \
		extension->is_repeated = false; \
	} \
	else \
	{ \
		CHECK_EXTENSION( *extension, OPTIONAL, kind ); \
	} \
	extension->is_cleared = false; \
	extension->member##_value = value; \
} \
 \
ctype ExtensionSet::GetRepeated##method( int number, int index ) const \
{ \
	ExtensionMap::const_iterator iter = extensions_.find( number ); \
	CHECK_PRESENT(); \
	CHECK_EXTENSION( iter->second, REPEATED, kind ); \
	return iter->second.repeated_##member##_value->Get( index ); \
} \
 \
void ExtensionSet::SetRepeated##method( int number, int index, ctype value ) \
{ \
	ExtensionMap::iterator iter = extensions_.find( number ); \
	CHECK_PRESENT(); \
	CHECK_EXTENSION( iter->second, REPEATED, kind ); \
	iter->second.repeated_##member##_value->Set( index, value ); \
} \
 \
void ExtensionSet::Add##method( int number, FieldType type, bool packed, ctype value, const FieldDescriptor *descriptor ) \
{ \
	Extension *extension; \
	if ( MaybeNewExtension( number, descriptor, &extension ) ) \
	{ \
		extension->type = type; \
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_##kind ); \
		extension->is_repeated = true; \
		extension->is_packed = packed; \
		extension->repeated_##member##_value = new RepeatedField<ctype>; \
	} \
	else \
	{ \
		CHECK_EXTENSION( *extension, REPEATED, kind ); \
		GOOGLE_DCHECK_EQ( extension->is_packed, packed ); \
	} \
	extension->repeated_##member##_value->Add( value ); \
}

#line 274
PRIMITIVE_ACCESSORS( INT32, Int32, int32, int32 )
PRIMITIVE_ACCESSORS( INT64, Int64, int64, int64 )
PRIMITIVE_ACCESSORS( UINT32, UInt32, uint32, uint32 )
PRIMITIVE_ACCESSORS( UINT64, UInt64, uint64, uint64 )
PRIMITIVE_ACCESSORS( FLOAT, Float, float, float )
PRIMITIVE_ACCESSORS( DOUBLE, Double, double, double )
PRIMITIVE_ACCESSORS( BOOL, Bool, bool, bool )
#undef PRIMITIVE_ACCESSORS

int ExtensionSet::GetEnum( int number, int default_value ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
	if ( iter == extensions_.end() || iter->second.is_cleared )
		return default_value;
#line 293
	CHECK_EXTENSION( iter->second, OPTIONAL, ENUM );
	return iter->second.enum_value;
}

void ExtensionSet::SetEnum( int number, FieldType type, int value, const FieldDescriptor *descriptor )
{
	Extension *extension;
	if ( MaybeNewExtension( number, descriptor, &extension ) )
	{
		extension->type = type;
#line 303
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_ENUM );
		extension->is_repeated = false;
	}
	else
	{
#line 306
		CHECK_EXTENSION( *extension, OPTIONAL, ENUM );
	}
	extension->is_cleared = false;
	extension->enum_value = value;
}

int ExtensionSet::GetRepeatedEnum( int number, int index ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
#line 314
	CHECK_PRESENT();
#line 315
	CHECK_EXTENSION( iter->second, REPEATED, ENUM );
	return iter->second.repeated_enum_value->Get( index );
}

void ExtensionSet::SetRepeatedEnum( int number, int index, int value )
{
	ExtensionMap::iterator iter = extensions_.find( number );
#line 321
	CHECK_PRESENT();
#line 322
	CHECK_EXTENSION( iter->second, REPEATED, ENUM );
	iter->second.repeated_enum_value->Set( index, value );
}

void ExtensionSet::AddEnum( int number, FieldType type, bool packed, int value, const FieldDescriptor *descriptor )
{
	Extension *extension;
	if ( MaybeNewExtension( number, descriptor, &extension ) )
	{
		extension->type = type;
#line 332
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_ENUM );
		extension->is_repeated = true;
		extension->is_packed = packed;
		extension->repeated_enum_value = new RepeatedField<int>;
	}
	else
	{
#line 337
		CHECK_EXTENSION( *extension, REPEATED, ENUM );
#line 338
		GOOGLE_DCHECK_EQ( extension->is_packed, packed );
	}
	extension->repeated_enum_value->Add( value );
}

const string &ExtensionSet::GetString( int number, const string &default_value ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
	if ( iter == extensions_.end() || iter->second.is_cleared )
		return default_value;
#line 353
	CHECK_EXTENSION( iter->second, OPTIONAL, STRING );
	return *iter->second.string_value;
}

string *ExtensionSet::MutableString( int number, FieldType type, const FieldDescriptor *descriptor )
{
	Extension *extension;
	if ( MaybeNewExtension( number, descriptor, &extension ) )
	{
		extension->type = type;
#line 363
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_STRING );
		extension->is_repeated = false;
		extension->string_value = new string;
	}
	else
	{
#line 367
		CHECK_EXTENSION( *extension, OPTIONAL, STRING );
	}
	extension->is_cleared = false;
	return extension->string_value;
}

const string &ExtensionSet::GetRepeatedString( int number, int index ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
#line 375
	CHECK_PRESENT();
	CHECK_EXTENSION( iter->second, REPEATED, STRING );
	return iter->second.repeated_string_value->Get( index );
}

string *ExtensionSet::MutableRepeatedString( int number, int index )
{
	ExtensionMap::iterator iter = extensions_.find( number );
#line 382
	CHECK_PRESENT();
	CHECK_EXTENSION( iter->second, REPEATED, STRING );
	return iter->second.repeated_string_value->Mutable( index );
}

string *ExtensionSet::AddString( int number, FieldType type, const FieldDescriptor *descriptor )
{
	Extension *extension;
	if ( MaybeNewExtension( number, descriptor, &extension ) )
	{
		extension->type = type;
#line 392
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_STRING );
		extension->is_repeated = true;
		extension->is_packed = false;
		extension->repeated_string_value = new RepeatedPtrField<string>;
	}
	else
	{
#line 397
		CHECK_EXTENSION( *extension, REPEATED, STRING );
	}
	return extension->repeated_string_value->Add();
}

const MessageLite &ExtensionSet::GetMessage( int number, const MessageLite &default_value ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
	if ( iter == extensions_.end() )
		return default_value;
#line 412
	CHECK_EXTENSION( iter->second, OPTIONAL, MESSAGE );
	return *iter->second.message_value;
}

MessageLite *ExtensionSet::MutableMessage( int number, FieldType type, const MessageLite &prototype, const FieldDescriptor *descriptor )
{
	Extension *extension;
	if ( MaybeNewExtension( number, descriptor, &extension ) )
	{
		extension->type = type;
#line 428
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_MESSAGE );
		extension->is_repeated = false;
		extension->message_value = prototype.New();
	}
	else
	{
#line 432
		CHECK_EXTENSION( *extension, OPTIONAL, MESSAGE );
	}
	extension->is_cleared = false;
	return extension->message_value;
}

const MessageLite &ExtensionSet::GetRepeatedMessage( int number, int index ) const
{
	ExtensionMap::const_iterator iter = extensions_.find( number );
#line 446
	CHECK_PRESENT();
	CHECK_EXTENSION( iter->second, REPEATED, MESSAGE );
	return iter->second.repeated_message_value->Get( index );
}

MessageLite *ExtensionSet::MutableRepeatedMessage( int number, int index )
{
	ExtensionMap::iterator iter = extensions_.find( number );
#line 453
	CHECK_PRESENT();
	CHECK_EXTENSION( iter->second, REPEATED, MESSAGE );
	return iter->second.repeated_message_value->Mutable( index );
}

MessageLite *ExtensionSet::AddMessage( int number, FieldType type, const MessageLite &prototype, const FieldDescriptor *descriptor )
{
	Extension *extension;
	if ( MaybeNewExtension( number, descriptor, &extension ) )
	{
		extension->type = type;
#line 464
		GOOGLE_DCHECK_EQ( cpp_type(extension->type), WireFormatLite::CPPTYPE_MESSAGE );
		extension->is_repeated = true;
		extension->repeated_message_value = new RepeatedPtrField<MessageLite>;
	}
	else
	{
#line 469
		CHECK_EXTENSION( *extension, REPEATED, MESSAGE );
	}
	MessageLite *result = extension->repeated_message_value->AddFromCleared<GenericTypeHandler<MessageLite> >();
	if ( !result )
	{
		result = prototype.New();
		extension->repeated_message_value->AddAllocated( result );
	}
	return result;
}

#undef CHECK_EXTENSION

void ExtensionSet::RemoveLast( int number )
{
	ExtensionMap::iterator iter = extensions_.find( number );
#line 492
	CHECK_PRESENT();
	Extension *extension = &iter->second;
#line 495
	GOOGLE_DCHECK( extension->is_repeated );
	switch ( cpp_type( extension->type ) )
	{
#define REPEATED_OP( kind, member ) \
	case WireFormatLite::CPPTYPE_##kind: \
		extension->repeated_##member##_value->RemoveLast(); \
		break;
	REPEATED_OP( INT32, int32 )
	REPEATED_OP( INT64, int64 )
	REPEATED_OP( UINT32, uint32 )
	REPEATED_OP( UINT64, uint64 )
	REPEATED_OP( FLOAT, float )
	REPEATED_OP( DOUBLE, double )
	REPEATED_OP( BOOL, bool )
	REPEATED_OP( ENUM, enum )
	REPEATED_OP( STRING, string )
	case WireFormatLite::CPPTYPE_MESSAGE:
		extension->repeated_message_value->RemoveLast();
		break;
#undef REPEATED_OP
	}
}

void ExtensionSet::SwapElements( int number, int a, int b )
{
	ExtensionMap::iterator iter = extensions_.find( number );
#line 533
	CHECK_PRESENT();
	Extension *extension = &iter->second;
#line 536
	GOOGLE_DCHECK( extension->is_repeated );
	switch ( cpp_type( extension->type ) )
	{
#define REPEATED_OP( kind, member ) \
	case WireFormatLite::CPPTYPE_##kind: \
		extension->repeated_##member##_value->SwapElements( a, b ); \
		break;
	REPEATED_OP( INT32, int32 )
	REPEATED_OP( INT64, int64 )
	REPEATED_OP( UINT32, uint32 )
	REPEATED_OP( UINT64, uint64 )
	REPEATED_OP( FLOAT, float )
	REPEATED_OP( DOUBLE, double )
	REPEATED_OP( BOOL, bool )
	REPEATED_OP( ENUM, enum )
	REPEATED_OP( STRING, string )
	case WireFormatLite::CPPTYPE_MESSAGE:
		extension->repeated_message_value->SwapElements( a, b );
		break;
#undef REPEATED_OP
	}
}

#undef CHECK_PRESENT

void ExtensionSet::Clear()
{
	for ( ExtensionMap::iterator iter = extensions_.begin(); iter != extensions_.end(); ++iter )
		iter->second.Clear();
}

void ExtensionSet::MergeFrom( const ExtensionSet &other )
{
	for ( ExtensionMap::const_iterator iter = other.extensions_.begin(); iter != other.extensions_.end(); ++iter )
	{
		const Extension &other_extension = iter->second;
		if ( other_extension.is_repeated )
		{
			Extension *extension;
			bool is_new = MaybeNewExtension( iter->first, other_extension.descriptor, &extension );
			if ( is_new )
			{
				extension->type = other_extension.type;
				extension->is_repeated = true;
			}
			else
			{
#line 595
				GOOGLE_DCHECK_EQ( extension->type, other_extension.type );
				GOOGLE_DCHECK( extension->is_repeated );
			}
			switch ( cpp_type( other_extension.type ) )
			{
#define MERGE_REPEATED( kind, member, container ) \
			case WireFormatLite::CPPTYPE_##kind: \
				if ( is_new ) \
					extension->repeated_##member##_value = new container; \
				extension->repeated_##member##_value->MergeFrom( *other_extension.repeated_##member##_value ); \
				break;
			MERGE_REPEATED( INT32, int32, RepeatedField<int32> )
			MERGE_REPEATED( INT64, int64, RepeatedField<int64> )
			MERGE_REPEATED( UINT32, uint32, RepeatedField<uint32> )
			MERGE_REPEATED( UINT64, uint64, RepeatedField<uint64> )
			MERGE_REPEATED( FLOAT, float, RepeatedField<float> )
			MERGE_REPEATED( DOUBLE, double, RepeatedField<double> )
			MERGE_REPEATED( BOOL, bool, RepeatedField<bool> )
			MERGE_REPEATED( ENUM, enum, RepeatedField<int> )
			MERGE_REPEATED( STRING, string, RepeatedPtrField<string> )
#undef MERGE_REPEATED

			case WireFormatLite::CPPTYPE_MESSAGE:
			{
				if ( is_new )
					extension->repeated_message_value = new RepeatedPtrField<MessageLite>;
				const RepeatedPtrField<MessageLite> &values = *other_extension.repeated_message_value;
				for ( int i = 0; i < values.size(); ++i )
				{
					const MessageLite &value = values.Get( i );
					MessageLite *target = extension->repeated_message_value->AddFromCleared<GenericTypeHandler<MessageLite> >();
					if ( !target )
					{
						target = value.New();
						extension->repeated_message_value->AddAllocated( target );
					}
					target->CheckTypeAndMergeFrom( value );
				}
				break;
			}
			}
		}
		else if ( !other_extension.is_cleared )
		{
			switch ( cpp_type( other_extension.type ) )
			{
#define MERGE_SINGLE( kind, method, member ) \
			case WireFormatLite::CPPTYPE_##kind: \
				Set##method( iter->first, other_extension.type, other_extension.member##_value, other_extension.descriptor ); \
				break;
			MERGE_SINGLE( INT32, Int32, int32 )
			MERGE_SINGLE( INT64, Int64, int64 )
			MERGE_SINGLE( UINT32, UInt32, uint32 )
			MERGE_SINGLE( UINT64, UInt64, uint64 )
			MERGE_SINGLE( FLOAT, Float, float )
			MERGE_SINGLE( DOUBLE, Double, double )
			MERGE_SINGLE( BOOL, Bool, bool )
			MERGE_SINGLE( ENUM, Enum, enum )
#undef MERGE_SINGLE
			case WireFormatLite::CPPTYPE_STRING:
				SetString( iter->first, other_extension.type, *other_extension.string_value, other_extension.descriptor );
				break;
			case WireFormatLite::CPPTYPE_MESSAGE:
				MutableMessage( iter->first, other_extension.type, *other_extension.message_value, other_extension.descriptor )
					->CheckTypeAndMergeFrom( *other_extension.message_value );
				break;
			}
		}
	}
}

void ExtensionSet::Swap( ExtensionSet *other )
{
	extensions_.swap( other->extensions_ );
}

bool ExtensionSet::IsInitialized() const
{
	for ( ExtensionMap::const_iterator iter = extensions_.begin(); iter != extensions_.end(); ++iter )
	{
		const Extension &extension = iter->second;
		if ( cpp_type( extension.type ) == WireFormatLite::CPPTYPE_MESSAGE )
		{
			if ( extension.is_repeated )
			{
				for ( int i = 0; i < extension.repeated_message_value->size(); ++i )
					if ( !extension.repeated_message_value->Get( i ).IsInitialized() )
						return false;
			}
			else if ( !extension.is_cleared )
			{
				if ( !extension.message_value->IsInitialized() )
					return false;
			}
		}
	}
	return true;
}

bool ExtensionSet::ParseField( uint32 tag, CodedInputStream *input, ExtensionFinder *finder, FieldSkipper *skipper )
{
	int number = WireFormatLite::GetTagFieldNumber( tag );
	WireFormatLite::WireType wire_type = WireFormatLite::GetTagWireType( tag );
	ExtensionInfo info;
	bool unknown;
	if ( !finder->Find( number, &info ) )
		unknown = true;
	else if ( info.is_packed )
		unknown = wire_type != WireFormatLite::WIRETYPE_LENGTH_DELIMITED;
	else
	{
		WireFormatLite::WireType expected = WireFormatLite::WireTypeForFieldType( real_type( info.type ) );
		unknown = wire_type != expected;
	}

	if ( unknown )
	{
		skipper->SkipField( input, tag );
	}
	else if ( info.is_packed )
	{
		uint32 length;
		if ( !input->ReadVarint32( &length ) )
			return false;
		CodedInputStream::Limit limit = input->PushLimit( length );
		switch ( info.type )
		{
#define READ_PACKED( kind, ctype, method ) \
		case WireFormatLite::TYPE_##kind: \
			while ( input->BytesUntilLimit() > 0 ) \
			{ \
				ctype value; \
				if ( !WireFormatLite::ReadPrimitive<ctype, WireFormatLite::TYPE_##kind>( input, &value ) ) \
					return false; \
				Add##method( number, WireFormatLite::TYPE_##kind, true, value, info.descriptor ); \
			} \
			break;
		READ_PACKED( INT32, int32, Int32 )
		READ_PACKED( INT64, int64, Int64 )
		READ_PACKED( UINT32, uint32, UInt32 )
		READ_PACKED( UINT64, uint64, UInt64 )
		READ_PACKED( SINT32, int32, Int32 )
		READ_PACKED( SINT64, int64, Int64 )
		READ_PACKED( FIXED32, uint32, UInt32 )
		READ_PACKED( FIXED64, uint64, UInt64 )
		READ_PACKED( SFIXED32, int32, Int32 )
		READ_PACKED( SFIXED64, int64, Int64 )
		READ_PACKED( FLOAT, float, Float )
		READ_PACKED( DOUBLE, double, Double )
		READ_PACKED( BOOL, bool, Bool )
#undef READ_PACKED
		case WireFormatLite::TYPE_ENUM:
			while ( input->BytesUntilLimit() > 0 )
			{
				int value;
				if ( !WireFormatLite::ReadPrimitive<int, WireFormatLite::TYPE_ENUM>( input, &value ) )
					return false;
				if ( info.enum_validity_check.func( info.enum_validity_check.arg, value ) )
					AddEnum( number, WireFormatLite::TYPE_ENUM, true, value, info.descriptor );
			}
			break;
		case WireFormatLite::TYPE_STRING:
		case WireFormatLite::TYPE_GROUP:
		case WireFormatLite::TYPE_MESSAGE:
		case WireFormatLite::TYPE_BYTES:
#line 776
			GOOGLE_LOG( FATAL ) << "Non-primitive types can't be packed.";
			break;
		}
		input->PopLimit( limit );
	}
	else
	{
		switch ( info.type )
		{
#define READ_VALUE( kind, ctype, method ) \
		case WireFormatLite::TYPE_##kind: \
		{ \
			ctype value; \
			if ( !WireFormatLite::ReadPrimitive<ctype, WireFormatLite::TYPE_##kind>( input, &value ) ) \
				return false; \
			if ( info.is_repeated ) \
				Add##method( number, WireFormatLite::TYPE_##kind, false, value, info.descriptor ); \
			else \
				Set##method( number, WireFormatLite::TYPE_##kind, value, info.descriptor ); \
			break; \
		}
		READ_VALUE( INT32, int32, Int32 )
		READ_VALUE( INT64, int64, Int64 )
		READ_VALUE( UINT32, uint32, UInt32 )
		READ_VALUE( UINT64, uint64, UInt64 )
		READ_VALUE( SINT32, int32, Int32 )
		READ_VALUE( SINT64, int64, Int64 )
		READ_VALUE( FIXED32, uint32, UInt32 )
		READ_VALUE( FIXED64, uint64, UInt64 )
		READ_VALUE( SFIXED32, int32, Int32 )
		READ_VALUE( SFIXED64, int64, Int64 )
		READ_VALUE( FLOAT, float, Float )
		READ_VALUE( DOUBLE, double, Double )
		READ_VALUE( BOOL, bool, Bool )
#undef READ_VALUE
		case WireFormatLite::TYPE_ENUM:
		{
			int value;
			if ( !WireFormatLite::ReadPrimitive<int, WireFormatLite::TYPE_ENUM>( input, &value ) )
				return false;
			if ( !info.enum_validity_check.func( info.enum_validity_check.arg, value ) )
				skipper->SkipUnknownEnum( number, value );
			else if ( info.is_repeated )
				AddEnum( number, WireFormatLite::TYPE_ENUM, false, value, info.descriptor );
			else
				SetEnum( number, WireFormatLite::TYPE_ENUM, value, info.descriptor );
			break;
		}
		case WireFormatLite::TYPE_STRING:
		{
			string *value = info.is_repeated
				? AddString( number, WireFormatLite::TYPE_STRING, info.descriptor )
				: MutableString( number, WireFormatLite::TYPE_STRING, info.descriptor );
			if ( !WireFormatLite::ReadString( input, value ) )
				return false;
			break;
		}
		case WireFormatLite::TYPE_BYTES:
		{
			string *value = info.is_repeated
				? AddString( number, WireFormatLite::TYPE_STRING, info.descriptor )
				: MutableString( number, WireFormatLite::TYPE_STRING, info.descriptor );
			if ( !WireFormatLite::ReadBytes( input, value ) )
				return false;
			break;
		}
		case WireFormatLite::TYPE_GROUP:
		{
			MessageLite *value = info.is_repeated
				? AddMessage( number, WireFormatLite::TYPE_GROUP, *info.message_prototype, info.descriptor )
				: MutableMessage( number, WireFormatLite::TYPE_GROUP, *info.message_prototype, info.descriptor );
			if ( !WireFormatLite::ReadGroup( number, input, value ) )
				return false;
			break;
		}
		case WireFormatLite::TYPE_MESSAGE:
		{
			MessageLite *value = info.is_repeated
				? AddMessage( number, WireFormatLite::TYPE_MESSAGE, *info.message_prototype, info.descriptor )
				: MutableMessage( number, WireFormatLite::TYPE_MESSAGE, *info.message_prototype, info.descriptor );
			if ( !WireFormatLite::ReadMessage( input, value ) )
				return false;
			break;
		}
		}
	}
	return true;
}

bool ExtensionSet::ParseField( uint32 tag, CodedInputStream *input, const MessageLite *message )
{
	FieldSkipper skipper;
	GeneratedExtensionFinder finder( message );
	return ParseField( tag, input, &finder, &skipper );
}

bool ExtensionSet::ParseMessageSet( CodedInputStream *input, ExtensionFinder *finder, FieldSkipper *skipper )
{
	for ( ;; )
	{
		uint32 tag = input->ReadTag();
		switch ( tag )
		{
		case 0:
			return true;
		case WireFormatLite::kMessageSetItemStartTag:
			if ( !ParseMessageSetItem( input, finder, skipper ) )
				return false;
			break;
		default:
			if ( !ParseField( tag, input, finder, skipper ) )
				return false;
			break;
		}
	}
}

bool ExtensionSet::ParseMessageSet( CodedInputStream *input, const MessageLite *message )
{
	FieldSkipper skipper;
	GeneratedExtensionFinder finder( message );
	return ParseMessageSet( input, &finder, &skipper );
}

bool ExtensionSet::ParseMessageSetItem( CodedInputStream *input, ExtensionFinder *finder, FieldSkipper *skipper )
{
	uint32 type_tag = 0;
	string pending;
	for ( ;; )
	{
		uint32 tag = input->ReadTag();
		if ( tag == 0 )
			return false;
		switch ( tag )
		{
		case WireFormatLite::kMessageSetTypeIdTag:
		{
			uint32 type_id;
			if ( !input->ReadVarint32( &type_id ) )
				return false;
			type_tag = WireFormatLite::MakeTag( type_id, WireFormatLite::WIRETYPE_LENGTH_DELIMITED );
			if ( !pending.empty() )
			{
				CodedInputStream stream( reinterpret_cast<const uint8 *>( pending.data() ), pending.size() );
				if ( !ParseField( type_tag, &stream, finder, skipper ) )
					return false;
				pending.clear();
			}
			break;
		}
		case WireFormatLite::kMessageSetMessageTag:
			if ( type_tag == 0 )
			{
				string data;
				uint32 length;
				if ( !input->ReadVarint32( &length ) )
					return false;
				if ( !input->ReadString( &data, length ) )
					return false;
				pending.append( data );
			}
			else
			{
				if ( !ParseField( type_tag, input, finder, skipper ) )
					return false;
			}
			break;
		case WireFormatLite::kMessageSetItemEndTag:
			return true;
		default:
			if ( !skipper->SkipField( input, tag ) )
				return false;
		}
	}
}

void ExtensionSet::SerializeWithCachedSizes( int start, int end, CodedOutputStream *output ) const
{
	ExtensionMap::const_iterator iter;
	for ( iter = extensions_.lower_bound( start ); iter != extensions_.end() && iter->first < end; ++iter )
		iter->second.SerializeFieldWithCachedSizes( iter->first, output );
}

void ExtensionSet::SerializeMessageSetWithCachedSizes( CodedOutputStream *output ) const
{
	ExtensionMap::const_iterator iter;
	for ( iter = extensions_.begin(); iter != extensions_.end(); ++iter )
		iter->second.SerializeMessageSetItemWithCachedSizes( iter->first, output );
}

int ExtensionSet::ByteSize() const
{
	int size = 0;
	for ( ExtensionMap::const_iterator iter = extensions_.begin(); iter != extensions_.end(); ++iter )
		size += iter->second.ByteSize( iter->first );
	return size;
}

int ExtensionSet::MessageSetByteSize() const
{
	int size = 0;
	for ( ExtensionMap::const_iterator iter = extensions_.begin(); iter != extensions_.end(); ++iter )
		size += iter->second.MessageSetItemByteSize( iter->first );
	return size;
}

bool ExtensionSet::MaybeNewExtension( int number, const FieldDescriptor *descriptor, Extension **extension )
{
	std::pair<ExtensionMap::iterator, bool> result = extensions_.insert( std::make_pair( number, Extension() ) );
	*extension = &result.first->second;
	( *extension )->descriptor = descriptor;
	return result.second;
}

void ExtensionSet::Extension::Clear()
{
	if ( is_repeated )
	{
		switch ( cpp_type( type ) )
		{
#define CLEAR_REPEATED( kind, member ) \
		case WireFormatLite::CPPTYPE_##kind: \
			repeated_##member##_value->Clear(); \
			break;
		CLEAR_REPEATED( INT32, int32 )
		CLEAR_REPEATED( INT64, int64 )
		CLEAR_REPEATED( UINT32, uint32 )
		CLEAR_REPEATED( UINT64, uint64 )
		CLEAR_REPEATED( FLOAT, float )
		CLEAR_REPEATED( DOUBLE, double )
		CLEAR_REPEATED( BOOL, bool )
		CLEAR_REPEATED( ENUM, enum )
		CLEAR_REPEATED( STRING, string )
		CLEAR_REPEATED( MESSAGE, message )
#undef CLEAR_REPEATED
		}
	}
	else if ( !is_cleared )
	{
		switch ( cpp_type( type ) )
		{
		case WireFormatLite::CPPTYPE_STRING:
			string_value->clear();
			break;
		case WireFormatLite::CPPTYPE_MESSAGE:
			message_value->Clear();
			break;
		default:
			break;
		}
		is_cleared = true;
	}
}

void ExtensionSet::Extension::SerializeFieldWithCachedSizes( int number, CodedOutputStream *output ) const
{
	if ( is_repeated )
	{
		if ( is_packed )
		{
			if ( cached_size == 0 )
				return;
			WireFormatLite::WriteTag( number, WireFormatLite::WIRETYPE_LENGTH_DELIMITED, output );
			output->WriteVarint32( cached_size );
			switch ( real_type( type ) )
			{
#define WRITE_PACKED( kind, wire, member ) \
			case WireFormatLite::TYPE_##kind: \
				for ( int i = 0; i < repeated_##member##_value->size(); ++i ) \
					WireFormatLite::Write##wire##NoTag( repeated_##member##_value->Get( i ), output ); \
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
			case WireFormatLite::TYPE_STRING:
			case WireFormatLite::TYPE_GROUP:
			case WireFormatLite::TYPE_MESSAGE:
			case WireFormatLite::TYPE_BYTES:
#line 1139
				GOOGLE_LOG( FATAL ) << "Non-primitive types can't be packed.";
				break;
			}
		}
		else
		{
			switch ( real_type( type ) )
			{
#define WRITE_REPEATED( kind, wire, member ) \
			case WireFormatLite::TYPE_##kind: \
				for ( int i = 0; i < repeated_##member##_value->size(); ++i ) \
					WireFormatLite::Write##wire( number, repeated_##member##_value->Get( i ), output ); \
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
		case WireFormatLite::TYPE_##kind: \
			WireFormatLite::Write##wire( number, value, output ); \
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
}

void ExtensionSet::Extension::SerializeMessageSetItemWithCachedSizes( int number, CodedOutputStream *output ) const
{
	if ( type != WireFormatLite::TYPE_MESSAGE || is_repeated )
		return SerializeFieldWithCachedSizes( number, output );
	if ( is_cleared )
		return;

	output->WriteTag( WireFormatLite::kMessageSetItemStartTag );
	WireFormatLite::WriteUInt32( WireFormatLite::kMessageSetTypeIdNumber, number, output );
	WireFormatLite::WriteMessageMaybeToArray( WireFormatLite::kMessageSetMessageNumber, *message_value, output );
	output->WriteTag( WireFormatLite::kMessageSetItemEndTag );
}

int ExtensionSet::Extension::ByteSize( int number ) const
{
	int size = 0;
	if ( is_repeated )
	{
		if ( is_packed )
		{
			switch ( real_type( type ) )
			{
#define PACKED_VARINT_SIZE( kind, wire, member ) \
			case WireFormatLite::TYPE_##kind: \
				for ( int i = 0; i < repeated_##member##_value->size(); ++i ) \
					size += WireFormatLite::wire##Size( repeated_##member##_value->Get( i ) ); \
				break;
			PACKED_VARINT_SIZE( INT32, Int32, int32 )
			PACKED_VARINT_SIZE( INT64, Int64, int64 )
			PACKED_VARINT_SIZE( UINT32, UInt32, uint32 )
			PACKED_VARINT_SIZE( UINT64, UInt64, uint64 )
			PACKED_VARINT_SIZE( SINT32, SInt32, int32 )
			PACKED_VARINT_SIZE( SINT64, SInt64, int64 )
			PACKED_VARINT_SIZE( ENUM, Enum, enum )
#undef PACKED_VARINT_SIZE
#define PACKED_FIXED_SIZE( kind, wire, member ) \
			case WireFormatLite::TYPE_##kind: \
				size += WireFormatLite::k##wire##Size * repeated_##member##_value->size(); \
				break;
			PACKED_FIXED_SIZE( FIXED32, Fixed32, uint32 )
			PACKED_FIXED_SIZE( FIXED64, Fixed64, uint64 )
			PACKED_FIXED_SIZE( SFIXED32, SFixed32, int32 )
			PACKED_FIXED_SIZE( SFIXED64, SFixed64, int64 )
			PACKED_FIXED_SIZE( FLOAT, Float, float )
			PACKED_FIXED_SIZE( DOUBLE, Double, double )
			PACKED_FIXED_SIZE( BOOL, Bool, bool )
#undef PACKED_FIXED_SIZE
			case WireFormatLite::TYPE_STRING:
			case WireFormatLite::TYPE_GROUP:
			case WireFormatLite::TYPE_MESSAGE:
			case WireFormatLite::TYPE_BYTES:
#line 1273
				GOOGLE_LOG( FATAL ) << "Non-primitive types can't be packed.";
				break;
			}
			cached_size = size;
			if ( size > 0 )
			{
				size += CodedOutputStream::VarintSize32( size );
				size += CodedOutputStream::VarintSize32( WireFormatLite::MakeTag( number, WireFormatLite::WIRETYPE_LENGTH_DELIMITED ) );
			}
		}
		else
		{
			int tag_size = WireFormatLite::TagSize( number, real_type( type ) );
			switch ( real_type( type ) )
			{
#define REPEATED_VARIABLE_SIZE( kind, wire, member ) \
			case WireFormatLite::TYPE_##kind: \
				size += tag_size * repeated_##member##_value->size(); \
				for ( int i = 0; i < repeated_##member##_value->size(); ++i ) \
					size += WireFormatLite::wire##Size( repeated_##member##_value->Get( i ) ); \
				break;
			REPEATED_VARIABLE_SIZE( INT32, Int32, int32 )
			REPEATED_VARIABLE_SIZE( INT64, Int64, int64 )
			REPEATED_VARIABLE_SIZE( UINT32, UInt32, uint32 )
			REPEATED_VARIABLE_SIZE( UINT64, UInt64, uint64 )
			REPEATED_VARIABLE_SIZE( SINT32, SInt32, int32 )
			REPEATED_VARIABLE_SIZE( SINT64, SInt64, int64 )
			REPEATED_VARIABLE_SIZE( STRING, String, string )
			REPEATED_VARIABLE_SIZE( BYTES, Bytes, string )
			REPEATED_VARIABLE_SIZE( ENUM, Enum, enum )
			REPEATED_VARIABLE_SIZE( GROUP, Group, message )
			REPEATED_VARIABLE_SIZE( MESSAGE, Message, message )
#undef REPEATED_VARIABLE_SIZE
#define REPEATED_FIXED_SIZE( kind, wire, member ) \
			case WireFormatLite::TYPE_##kind: \
				size += ( tag_size + WireFormatLite::k##wire##Size ) * repeated_##member##_value->size(); \
				break;
			REPEATED_FIXED_SIZE( FIXED32, Fixed32, uint32 )
			REPEATED_FIXED_SIZE( FIXED64, Fixed64, uint64 )
			REPEATED_FIXED_SIZE( SFIXED32, SFixed32, int32 )
			REPEATED_FIXED_SIZE( SFIXED64, SFixed64, int64 )
			REPEATED_FIXED_SIZE( FLOAT, Float, float )
			REPEATED_FIXED_SIZE( DOUBLE, Double, double )
			REPEATED_FIXED_SIZE( BOOL, Bool, bool )
#undef REPEATED_FIXED_SIZE
			}
		}
	}
	else if ( !is_cleared )
	{
		size += WireFormatLite::TagSize( number, real_type( type ) );
		switch ( real_type( type ) )
		{
#define SINGLE_VARIABLE_SIZE( kind, wire, value ) \
		case WireFormatLite::TYPE_##kind: \
			size += WireFormatLite::wire##Size( value ); \
			break;
		SINGLE_VARIABLE_SIZE( INT32, Int32, int32_value )
		SINGLE_VARIABLE_SIZE( INT64, Int64, int64_value )
		SINGLE_VARIABLE_SIZE( UINT32, UInt32, uint32_value )
		SINGLE_VARIABLE_SIZE( UINT64, UInt64, uint64_value )
		SINGLE_VARIABLE_SIZE( SINT32, SInt32, int32_value )
		SINGLE_VARIABLE_SIZE( SINT64, SInt64, int64_value )
		SINGLE_VARIABLE_SIZE( STRING, String, *string_value )
		SINGLE_VARIABLE_SIZE( BYTES, Bytes, *string_value )
		SINGLE_VARIABLE_SIZE( ENUM, Enum, enum_value )
		SINGLE_VARIABLE_SIZE( GROUP, Group, *message_value )
		SINGLE_VARIABLE_SIZE( MESSAGE, Message, *message_value )
#undef SINGLE_VARIABLE_SIZE
#define SINGLE_FIXED_SIZE( kind, wire, member ) \
		case WireFormatLite::TYPE_##kind: \
			size += WireFormatLite::k##wire##Size; \
			break;
		SINGLE_FIXED_SIZE( FIXED32, Fixed32, uint32 )
		SINGLE_FIXED_SIZE( FIXED64, Fixed64, uint64 )
		SINGLE_FIXED_SIZE( SFIXED32, SFixed32, int32 )
		SINGLE_FIXED_SIZE( SFIXED64, SFixed64, int64 )
		SINGLE_FIXED_SIZE( FLOAT, Float, float )
		SINGLE_FIXED_SIZE( DOUBLE, Double, double )
		SINGLE_FIXED_SIZE( BOOL, Bool, bool )
#undef SINGLE_FIXED_SIZE
		}
	}
	return size;
}

int ExtensionSet::Extension::MessageSetItemByteSize( int number ) const
{
	if ( type != WireFormatLite::TYPE_MESSAGE || is_repeated )
		return ByteSize( number );
	if ( is_cleared )
		return 0;

	int size = WireFormatLite::kMessageSetItemTagsSize;
	size += CodedOutputStream::VarintSize32( number );
	int value_size = message_value->ByteSize();
	size += CodedOutputStream::VarintSize32( value_size );
	size += value_size;
	return size;
}

int ExtensionSet::Extension::GetSize() const
{
#line 1390
	GOOGLE_DCHECK( is_repeated );
	switch ( cpp_type( type ) )
	{
#define REPEATED_SIZE( kind, member ) \
	case WireFormatLite::CPPTYPE_##kind: \
		return repeated_##member##_value->size();
	REPEATED_SIZE( INT32, int32 )
	REPEATED_SIZE( INT64, int64 )
	REPEATED_SIZE( UINT32, uint32 )
	REPEATED_SIZE( UINT64, uint64 )
	REPEATED_SIZE( FLOAT, float )
	REPEATED_SIZE( DOUBLE, double )
	REPEATED_SIZE( BOOL, bool )
	REPEATED_SIZE( ENUM, enum )
	REPEATED_SIZE( STRING, string )
	REPEATED_SIZE( MESSAGE, message )
#undef REPEATED_SIZE
	}
#line 1409
	GOOGLE_LOG( FATAL ) << "Can't get here.";
	return 0;
}

void ExtensionSet::Extension::Free()
{
	if ( is_repeated )
	{
		switch ( cpp_type( type ) )
		{
#define DELETE_REPEATED( kind, member ) \
		case WireFormatLite::CPPTYPE_##kind: \
			delete repeated_##member##_value; \
			break;
		DELETE_REPEATED( INT32, int32 )
		DELETE_REPEATED( INT64, int64 )
		DELETE_REPEATED( UINT32, uint32 )
		DELETE_REPEATED( UINT64, uint64 )
		DELETE_REPEATED( FLOAT, float )
		DELETE_REPEATED( DOUBLE, double )
		DELETE_REPEATED( BOOL, bool )
		DELETE_REPEATED( ENUM, enum )
		DELETE_REPEATED( STRING, string )
		DELETE_REPEATED( MESSAGE, message )
#undef DELETE_REPEATED
		}
	}
	else
	{
		switch ( cpp_type( type ) )
		{
		case WireFormatLite::CPPTYPE_STRING:
			delete string_value;
			break;
		case WireFormatLite::CPPTYPE_MESSAGE:
			delete message_value;
			break;
		default:
			break;
		}
	}
}

}
}
}
