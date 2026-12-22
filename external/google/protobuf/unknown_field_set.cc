#include <google/protobuf/unknown_field_set.h>
#include <google/protobuf/io/zero_copy_stream_impl_lite.h>
#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/wire_format.h>
#include <google/protobuf/generated_message_util.h>

namespace google {
namespace protobuf {

using std::vector;

UnknownFieldSet::UnknownFieldSet() : fields_( NULL )
{
}

UnknownFieldSet::~UnknownFieldSet()
{
	Clear();
	delete fields_;
}

void UnknownFieldSet::ClearFallback()
{
#line 55
	GOOGLE_DCHECK( fields_ != NULL );
	for ( int i = 0; i < fields_->size(); ++i )
		(*fields_)[i].Delete();
	fields_->clear();
}

void UnknownFieldSet::MergeFrom( const UnknownFieldSet &other )
{
	for ( int i = 0; i < other.field_count(); ++i )
		AddField( other.field( i ) );
}

int UnknownFieldSet::SpaceUsedExcludingSelf() const
{
	if ( !fields_ )
		return 0;
	int size = sizeof( *fields_ ) + fields_->size() * sizeof( UnknownField );
	for ( int i = 0; i < fields_->size(); ++i )
	{
		const UnknownField &field = (*fields_)[i];
		switch ( field.type() )
		{
		case UnknownField::TYPE_LENGTH_DELIMITED:
			size += sizeof( string ) + internal::StringSpaceUsedExcludingSelf( *field.length_delimited_ );
			break;
		case UnknownField::TYPE_GROUP:
			size += field.group_->SpaceUsed();
			break;
		default:
			break;
		}
	}
	return size;
}

int UnknownFieldSet::SpaceUsed() const
{
	return sizeof( *this ) + SpaceUsedExcludingSelf();
}

void UnknownFieldSet::AddVarint( int number, uint64 value )
{
	if ( !fields_ )
		fields_ = new vector<UnknownField>;
	UnknownField field;
	field.number_ = number;
	field.type_ = UnknownField::TYPE_VARINT;
	field.varint_ = value;
	fields_->push_back( field );
}

void UnknownFieldSet::AddFixed32( int number, uint32 value )
{
	if ( !fields_ )
		fields_ = new vector<UnknownField>;
	UnknownField field;
	field.number_ = number;
	field.type_ = UnknownField::TYPE_FIXED32;
	field.fixed32_ = value;
	fields_->push_back( field );
}

void UnknownFieldSet::AddFixed64( int number, uint64 value )
{
	if ( !fields_ )
		fields_ = new vector<UnknownField>;
	UnknownField field;
	field.number_ = number;
	field.type_ = UnknownField::TYPE_FIXED64;
	field.fixed64_ = value;
	fields_->push_back( field );
}

string *UnknownFieldSet::AddLengthDelimited( int number )
{
	if ( !fields_ )
		fields_ = new vector<UnknownField>;
	UnknownField field;
	field.number_ = number;
	field.type_ = UnknownField::TYPE_LENGTH_DELIMITED;
	field.length_delimited_ = new string;
	fields_->push_back( field );
	return field.length_delimited_;
}

UnknownFieldSet *UnknownFieldSet::AddGroup( int number )
{
	if ( !fields_ )
		fields_ = new vector<UnknownField>;
	UnknownField field;
	field.number_ = number;
	field.type_ = UnknownField::TYPE_GROUP;
	field.group_ = new UnknownFieldSet;
	fields_->push_back( field );
	return field.group_;
}

void UnknownFieldSet::AddField( const UnknownField &field )
{
	if ( !fields_ )
		fields_ = new vector<UnknownField>;
	fields_->push_back( field );
	fields_->back().DeepCopy();
}

bool UnknownFieldSet::MergeFromCodedStream( io::CodedInputStream *input )
{
	UnknownFieldSet fields;
	if ( internal::WireFormat::SkipMessage( input, &fields ) && input->ConsumedEntireMessage() )
	{
		MergeFrom( fields );
		return true;
	}
	return false;
}

bool UnknownFieldSet::ParseFromCodedStream( io::CodedInputStream *input )
{
	Clear();
	return MergeFromCodedStream( input );
}

bool UnknownFieldSet::ParseFromZeroCopyStream( io::ZeroCopyInputStream *input )
{
	io::CodedInputStream coded( input );
	return ParseFromCodedStream( &coded ) && coded.ConsumedEntireMessage();
}

bool UnknownFieldSet::ParseFromArray( const void *data, int size )
{
	io::ArrayInputStream input( data, size );
	return ParseFromZeroCopyStream( &input );
}

void UnknownField::Delete()
{
	switch ( type() )
	{
	case TYPE_LENGTH_DELIMITED:
		delete length_delimited_;
		break;
	case TYPE_GROUP:
		delete group_;
		break;
	default:
		break;
	}
}

void UnknownField::DeepCopy()
{
	switch ( type() )
	{
	case TYPE_LENGTH_DELIMITED:
		length_delimited_ = new string( *length_delimited_ );
		break;
	case TYPE_GROUP:
	{
		UnknownFieldSet *copy = new UnknownFieldSet;
		copy->MergeFrom( *group_ );
		group_ = copy;
		break;
	}
	default:
		break;
	}
}

}
}
