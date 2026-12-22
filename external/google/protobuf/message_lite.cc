#include <google/protobuf/message_lite.h>
#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/io/zero_copy_stream_impl_lite.h>
#include <google/protobuf/stubs/stl_util-inl.h>

namespace google {
namespace protobuf {

MessageLite::~MessageLite() {}

string MessageLite::InitializationErrorString() const
{
	return "(cannot determine missing fields for lite message)";
}

namespace {
void ByteSizeConsistencyError( int byte_size_before_serialization,
	int byte_size_after_serialization, int bytes_produced_by_serialization )
{
#line 63 "google/protobuf/message_lite.cc"
	GOOGLE_CHECK_EQ( byte_size_before_serialization, byte_size_after_serialization )
		<< "Protocol message was modified concurrently during serialization.";
	GOOGLE_CHECK_EQ( bytes_produced_by_serialization, byte_size_before_serialization )
		<< "Byte size calculation and serialization were inconsistent.  This may indicate a bug in protocol buffers or it may be caused by concurrent modification of the message.";

#line 69
	GOOGLE_LOG( FATAL ) << "This shouldn't be called if all the sizes are equal.";
}

string InitializationErrorMessage( const char *operation, const MessageLite &message )
{
	string result;
	result += "Can't ";
	result += operation;
	result += " message of type \"";
	result += message.GetTypeName();
	result += "\" because it is missing required fields: ";
	result += message.InitializationErrorString();
	return result;
}

inline __attribute__((always_inline)) bool MergeCoded( io::CodedInputStream *input, MessageLite *message )
{
	if ( !message->MergePartialFromCodedStream( input ) )
		return false;
	if ( !message->IsInitialized() )
	{
#line 123
		GOOGLE_LOG( ERROR ) << InitializationErrorMessage( "parse", *message );
		return false;
	}
	return true;
}

inline __attribute__((always_inline)) bool ParseCoded( io::CodedInputStream *input, MessageLite *message )
{
	message->Clear();
	return MergeCoded( input, message );
}

inline __attribute__((always_inline)) bool ParsePartialCoded( io::CodedInputStream *input, MessageLite *message )
{
	message->Clear();
	return message->MergePartialFromCodedStream( input );
}

inline __attribute__((always_inline)) bool ParseArray( const void *data, int size, MessageLite *message )
{
	io::CodedInputStream stream( static_cast<const uint8 *>( data ), size );
	return ParseCoded( &stream, message ) && stream.ConsumedEntireMessage();
}

inline __attribute__((always_inline)) bool ParsePartialArray( const void *data, int size, MessageLite *message )
{
	io::CodedInputStream stream( static_cast<const uint8 *>( data ), size );
	return ParsePartialCoded( &stream, message ) && stream.ConsumedEntireMessage();
}
}

bool MessageLite::MergeFromCodedStream( io::CodedInputStream *input )
{
	return MergeCoded( input, this );
}

bool MessageLite::ParseFromCodedStream( io::CodedInputStream *input )
{
	return ParseCoded( input, this );
}

bool MessageLite::ParsePartialFromCodedStream( io::CodedInputStream *input )
{
	return ParsePartialCoded( input, this );
}

bool MessageLite::ParseFromZeroCopyStream( io::ZeroCopyInputStream *input )
{
	io::CodedInputStream stream( input );
	return ParseFromCodedStream( &stream ) && stream.ConsumedEntireMessage();
}

bool MessageLite::ParsePartialFromZeroCopyStream( io::ZeroCopyInputStream *input )
{
	io::CodedInputStream stream( input );
	return ParsePartialFromCodedStream( &stream ) && stream.ConsumedEntireMessage();
}

bool MessageLite::ParseFromBoundedZeroCopyStream( io::ZeroCopyInputStream *input, int size )
{
	io::CodedInputStream stream( input );
	stream.PushLimit( size );
	return ParseFromCodedStream( &stream ) && stream.ConsumedEntireMessage() && stream.BytesUntilLimit() == 0;
}

bool MessageLite::ParsePartialFromBoundedZeroCopyStream( io::ZeroCopyInputStream *input, int size )
{
	io::CodedInputStream stream( input );
	stream.PushLimit( size );
	return ParsePartialFromCodedStream( &stream ) && stream.ConsumedEntireMessage() && stream.BytesUntilLimit() == 0;
}

bool MessageLite::ParseFromString( const string &input )
{
	return ParseArray( input.data(), input.size(), this );
}

bool MessageLite::ParsePartialFromString( const string &input )
{
	return ParsePartialArray( input.data(), input.size(), this );
}

bool MessageLite::ParseFromArray( const void *data, int size )
{
	return ParseArray( data, size, this );
}

bool MessageLite::ParsePartialFromArray( const void *data, int size )
{
	return ParsePartialArray( data, size, this );
}

uint8 *MessageLite::SerializeWithCachedSizesToArray( uint8 *target ) const
{
	int size = GetCachedSize();
	io::ArrayOutputStream array( target, size );
	io::CodedOutputStream coded_out( &array );
	SerializeWithCachedSizes( &coded_out );
#line 224
	GOOGLE_CHECK( !coded_out.HadError() );
	return target + size;
}

bool MessageLite::SerializeToCodedStream( io::CodedOutputStream *output ) const
{
#line 229
	GOOGLE_CHECK( IsInitialized() ) << InitializationErrorMessage( "serialize", *this );
	return SerializePartialToCodedStream( output );
}

bool MessageLite::SerializePartialToCodedStream( io::CodedOutputStream *output ) const
{
	int size = ByteSize();
	uint8 *buffer = output->GetDirectBufferForNBytesAndAdvance( size );
	if ( buffer )
	{
		uint8 *end = SerializeWithCachedSizesToArray( buffer );
		if ( end - buffer != size )
			ByteSizeConsistencyError( size, ByteSize(), end - buffer );
		return true;
	}

	int start = output->ByteCount();
	SerializeWithCachedSizes( output );
	if ( output->HadError() )
		return false;

	int end = output->ByteCount();
	if ( end - start != size )
		ByteSizeConsistencyError( size, ByteSize(), end - start );
	return true;
}

bool MessageLite::SerializeToZeroCopyStream( io::ZeroCopyOutputStream *output ) const
{
	io::CodedOutputStream stream( output );
	return SerializeToCodedStream( &stream );
}

bool MessageLite::SerializePartialToZeroCopyStream( io::ZeroCopyOutputStream *output ) const
{
	io::CodedOutputStream stream( output );
	return SerializePartialToCodedStream( &stream );
}

bool MessageLite::AppendToString( string *output ) const
{
#line 273
	GOOGLE_CHECK( IsInitialized() ) << InitializationErrorMessage( "serialize", *this );
	return AppendPartialToString( output );
}

bool MessageLite::AppendPartialToString( string *output ) const
{
	int oldSize = output->size();
	int size = ByteSize();
	STLStringResizeUninitialized( output, oldSize + size );
	uint8 *start = reinterpret_cast<uint8 *>( string_as_array( output ) ) + oldSize;
	uint8 *end = SerializeWithCachedSizesToArray( start );
	if ( end - start != size )
		ByteSizeConsistencyError( size, ByteSize(), end - start );
	return true;
}

bool MessageLite::SerializeToString( string *output ) const
{
	output->clear();
	return AppendToString( output );
}

bool MessageLite::SerializePartialToString( string *output ) const
{
	output->clear();
	return AppendPartialToString( output );
}

bool MessageLite::SerializeToArray( void *data, int size ) const
{
#line 300
	GOOGLE_CHECK( IsInitialized() ) << InitializationErrorMessage( "serialize", *this );
	return SerializePartialToArray( data, size );
}

bool MessageLite::SerializePartialToArray( void *data, int size ) const
{
	int required = ByteSize();
	if ( size < required )
		return false;
	uint8 *start = static_cast<uint8 *>( data );
	uint8 *end = SerializeWithCachedSizesToArray( start );
	if ( end - start != required )
		ByteSizeConsistencyError( required, ByteSize(), end - start );
	return true;
}

string MessageLite::SerializeAsString() const
{
	string result;
	if ( !AppendToString( &result ) )
		result.clear();
	return result;
}

string MessageLite::SerializePartialAsString() const
{
	string result;
	if ( !AppendPartialToString( &result ) )
		result.clear();
	return result;
}

}
}
