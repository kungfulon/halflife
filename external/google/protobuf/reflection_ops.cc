#include <google/protobuf/reflection_ops.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/unknown_field_set.h>
#include <google/protobuf/stubs/strutil.h>

namespace google {
namespace protobuf {
namespace internal {

void ReflectionOps::Copy( const Message &from, Message *to )
{
	if ( &from == to )
		return;
	Clear( to );
	Merge( from, to );
}

void ReflectionOps::Merge( const Message &from, Message *to )
{
#line 51 "google/protobuf/reflection_ops.cc"
	GOOGLE_DCHECK_NE( &from, to );

	const Descriptor *descriptor = from.GetDescriptor();
	GOOGLE_CHECK_EQ( to->GetDescriptor(), descriptor ) << "Tried to merge messages of different types.";
	const Reflection *source = from.GetReflection();
	const Reflection *dest = to->GetReflection();
	std::vector<const FieldDescriptor *> fields;
	source->ListFields( from, &fields );
	for ( int i = 0; i < fields.size(); ++i )
	{
		const FieldDescriptor *field = fields[i];
		if ( field->is_repeated() )
		{
			int count = source->FieldSize( from, field );
			for ( int j = 0; j < count; ++j )
			{
				switch ( field->cpp_type() )
				{
#define APPEND( type, method ) \
				case FieldDescriptor::CPPTYPE_##type: \
					dest->Add##method( to, field, source->GetRepeated##method( from, field, j ) ); \
					break;
				APPEND( INT32, Int32 )
				APPEND( INT64, Int64 )
				APPEND( UINT32, UInt32 )
				APPEND( UINT64, UInt64 )
				APPEND( FLOAT, Float )
				APPEND( DOUBLE, Double )
				APPEND( BOOL, Bool )
				APPEND( STRING, String )
				APPEND( ENUM, Enum )
#undef APPEND
				case FieldDescriptor::CPPTYPE_MESSAGE:
					dest->AddMessage( to, field )->MergeFrom( source->GetRepeatedMessage( from, field, j ) );
					break;
				}
			}
		}
		else
		{
			switch ( field->cpp_type() )
			{
#define SET( type, method ) \
			case FieldDescriptor::CPPTYPE_##type: \
				dest->Set##method( to, field, source->Get##method( from, field ) ); \
				break;
			SET( INT32, Int32 )
			SET( INT64, Int64 )
			SET( UINT32, UInt32 )
			SET( UINT64, UInt64 )
			SET( FLOAT, Float )
			SET( DOUBLE, Double )
			SET( BOOL, Bool )
			SET( STRING, String )
			SET( ENUM, Enum )
#undef SET
			case FieldDescriptor::CPPTYPE_MESSAGE:
				dest->MutableMessage( to, field )->MergeFrom( source->GetMessage( from, field ) );
				break;
			}
		}
	}

	dest->MutableUnknownFields( to )->MergeFrom( source->GetUnknownFields( from ) );
}

void ReflectionOps::Clear( Message *message )
{
	const Reflection *reflection = message->GetReflection();
	std::vector<const FieldDescriptor *> fields;
	reflection->ListFields( *message, &fields );
	for ( int i = 0; i < fields.size(); ++i )
		reflection->ClearField( message, fields[i] );
	reflection->MutableUnknownFields( message )->Clear();
}

bool ReflectionOps::IsInitialized( const Message &message )
{
	const Descriptor *descriptor = message.GetDescriptor();
	const Reflection *reflection = message.GetReflection();
	for ( int i = 0; i < descriptor->field_count(); ++i )
	{
		if ( descriptor->field( i )->is_required() )
			if ( !reflection->HasField( message, descriptor->field( i ) ) )
				return false;
	}

	std::vector<const FieldDescriptor *> fields;
	reflection->ListFields( message, &fields );
	for ( int i = 0; i < fields.size(); ++i )
	{
		const FieldDescriptor *field = fields[i];
		if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
		{
			if ( field->is_repeated() )
			{
				int count = reflection->FieldSize( message, field );
				for ( int j = 0; j < count; ++j )
					if ( !reflection->GetRepeatedMessage( message, field, j ).IsInitialized() )
						return false;
			}
			else
			{
				if ( !reflection->GetMessage( message, field ).IsInitialized() )
					return false;
			}
		}
	}
	return true;
}

void ReflectionOps::DiscardUnknownFields( Message *message )
{
	const Reflection *reflection = message->GetReflection();
	reflection->MutableUnknownFields( message )->Clear();

	std::vector<const FieldDescriptor *> fields;
	reflection->ListFields( *message, &fields );
	for ( int i = 0; i < fields.size(); ++i )
	{
		const FieldDescriptor *field = fields[i];
		if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
		{
			if ( field->is_repeated() )
			{
				int count = reflection->FieldSize( *message, field );
				for ( int j = 0; j < count; ++j )
					reflection->MutableRepeatedMessage( message, field, j )->DiscardUnknownFields();
			}
			else
			{
				reflection->MutableMessage( message, field )->DiscardUnknownFields();
			}
		}
	}
}

static string SubMessagePrefix( const string &prefix, const FieldDescriptor *field, int index )
{
	string result( prefix );
	if ( field->is_extension() )
	{
		result.append( "(" );
		result.append( field->full_name() );
		result.append( ")" );
	}
	else
	{
		result.append( field->name() );
	}
	if ( index != -1 )
	{
		result.append( "[" );
		result.append( SimpleItoa( index ) );
		result.append( "]" );
	}
	result.append( "." );
	return result;
}

void ReflectionOps::FindInitializationErrors( const Message &message, const string &prefix, std::vector<string> *errors )
{
	const Descriptor *descriptor = message.GetDescriptor();
	const Reflection *reflection = message.GetReflection();
	for ( int i = 0; i < descriptor->field_count(); ++i )
	{
		if ( descriptor->field( i )->is_required() )
			if ( !reflection->HasField( message, descriptor->field( i ) ) )
				errors->push_back( prefix + descriptor->field( i )->name() );
	}

	std::vector<const FieldDescriptor *> fields;
	reflection->ListFields( message, &fields );
	for ( int i = 0; i < fields.size(); ++i )
	{
		const FieldDescriptor *field = fields[i];
		if ( field->cpp_type() == FieldDescriptor::CPPTYPE_MESSAGE )
		{
			if ( field->is_repeated() )
			{
				int count = reflection->FieldSize( message, field );
				for ( int j = 0; j < count; ++j )
				{
					const Message &child = reflection->GetRepeatedMessage( message, field, j );
					FindInitializationErrors( child, SubMessagePrefix( prefix, field, j ), errors );
				}
			}
			else
			{
				const Message &child = reflection->GetMessage( message, field );
				FindInitializationErrors( child, SubMessagePrefix( prefix, field, -1 ), errors );
			}
		}
	}
}

}
}
}
