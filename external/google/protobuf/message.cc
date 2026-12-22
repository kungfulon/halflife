#include <google/protobuf/message.h>
#include <google/protobuf/wire_format.h>
#include <google/protobuf/reflection_ops.h>
#include <google/protobuf/io/zero_copy_stream_impl.h>
#include <google/protobuf/stubs/strutil.h>
#include <google/protobuf/stubs/once.h>
#include <google/protobuf/stubs/hash.h>
#include <google/protobuf/stubs/map-util.h>
#include <istream>
#include <ostream>

namespace google {
namespace protobuf {

using internal::ReflectionOps;
using internal::WireFormat;
using internal::Mutex;
using internal::MutexLock;

Message::~Message()
{
}

void Message::MergeFrom( const Message &from )
{
	const Descriptor *descriptor = GetDescriptor();
#line 62 "google/protobuf/message.cc"
	GOOGLE_CHECK_EQ( from.GetDescriptor(), descriptor )
		<< ": Tried to merge from a message with a different type.  to: "
		<< descriptor->full_name() << ", from:" << from.GetDescriptor()->full_name();
	ReflectionOps::Merge( from, this );
}

void Message::CheckTypeAndMergeFrom( const MessageLite &from )
{
	MergeFrom( *internal::down_cast<const Message *>( &from ) );
}

void Message::CopyFrom( const Message &from )
{
	const Descriptor *descriptor = GetDescriptor();
#line 75
	GOOGLE_CHECK_EQ( from.GetDescriptor(), descriptor )
		<< ": Tried to copy from a message with a different type.to: "
		<< descriptor->full_name() << ", from:" << from.GetDescriptor()->full_name();
	ReflectionOps::Copy( from, this );
}

string Message::GetTypeName() const
{
	return GetDescriptor()->full_name();
}

void Message::Clear()
{
	ReflectionOps::Clear( this );
}

bool Message::IsInitialized() const
{
	return ReflectionOps::IsInitialized( *this );
}

void Message::FindInitializationErrors( std::vector<string> *errors ) const
{
	ReflectionOps::FindInitializationErrors( *this, "", errors );
}

string Message::InitializationErrorString() const
{
	std::vector<string> errors;
	FindInitializationErrors( &errors );
	return JoinStrings( errors, ", " );
}

void Message::CheckInitialized() const
{
#line 105
	GOOGLE_CHECK( IsInitialized() ) << "Message of type \"" << GetDescriptor()->full_name()
		<< "\" is missing required fields: " << InitializationErrorString();
}

void Message::DiscardUnknownFields()
{
	ReflectionOps::DiscardUnknownFields( this );
}

bool Message::MergePartialFromCodedStream( io::CodedInputStream *input )
{
	return WireFormat::ParseAndMergePartial( input, this );
}

bool Message::ParseFromFileDescriptor( int fd )
{
	io::FileInputStream input( fd );
	return ParseFromZeroCopyStream( &input ) && input.GetErrno() == 0;
}

bool Message::ParsePartialFromFileDescriptor( int fd )
{
	io::FileInputStream input( fd );
	return ParsePartialFromZeroCopyStream( &input ) && input.GetErrno() == 0;
}

bool Message::ParseFromIstream( std::istream *input )
{
	io::IstreamInputStream stream( input );
	return ParseFromZeroCopyStream( &stream ) && input->eof();
}

bool Message::ParsePartialFromIstream( std::istream *input )
{
	io::IstreamInputStream stream( input );
	return ParsePartialFromZeroCopyStream( &stream ) && input->eof();
}

void Message::SerializeWithCachedSizes( io::CodedOutputStream *output ) const
{
	WireFormat::SerializeWithCachedSizes( *this, GetCachedSize(), output );
}

int Message::ByteSize() const
{
	int size = WireFormat::ByteSize( *this );
	SetCachedSize( size );
	return size;
}

void Message::SetCachedSize( int size ) const
{
#line 151
	GOOGLE_LOG( FATAL ) << "Message class \"" << GetDescriptor()->full_name()
		<< "\" implements neither SetCachedSize() nor ByteSize().  Must implement one or the other.";
}

int Message::SpaceUsed() const
{
	return GetReflection()->SpaceUsed( *this );
}

bool Message::SerializeToFileDescriptor( int fd ) const
{
	io::FileOutputStream output( fd );
	return SerializeToZeroCopyStream( &output );
}

bool Message::SerializePartialToFileDescriptor( int fd ) const
{
	io::FileOutputStream output( fd );
	return SerializePartialToZeroCopyStream( &output );
}

bool Message::SerializeToOstream( std::ostream *output ) const
{
	{
		io::OstreamOutputStream stream( output );
		if ( !SerializeToZeroCopyStream( &stream ) )
			return false;
	}
	return output->good();
}

bool Message::SerializePartialToOstream( std::ostream *output ) const
{
	io::OstreamOutputStream stream( output );
	return SerializePartialToZeroCopyStream( &stream );
}

Reflection::~Reflection()
{
}

MessageFactory::~MessageFactory()
{
}

namespace {

class GeneratedMessageFactory : public MessageFactory
{
public:
	typedef void (*RegisterFunction)( const string & );
	GeneratedMessageFactory();
	virtual ~GeneratedMessageFactory();
	static GeneratedMessageFactory *singleton();
	void RegisterFile( const char *filename, RegisterFunction function );
	void RegisterType( const Descriptor *descriptor, const Message *prototype );
	virtual const Message *GetPrototype( const Descriptor *descriptor );

private:
	hash_map<const char *, RegisterFunction, hash<const char *>, streq> files_;
	Mutex mutex_;
	hash_map<const Descriptor *, const Message *> types_;
};

GeneratedMessageFactory *generated_message_factory_ = NULL;
GOOGLE_PROTOBUF_DECLARE_ONCE( generated_message_factory_once_init_ );

void ShutdownGeneratedMessageFactory()
{
	delete generated_message_factory_;
}

void InitGeneratedMessageFactory()
{
	generated_message_factory_ = new GeneratedMessageFactory;
	internal::OnShutdown( &ShutdownGeneratedMessageFactory );
}

GeneratedMessageFactory::GeneratedMessageFactory()
{
}

GeneratedMessageFactory::~GeneratedMessageFactory()
{
}

GeneratedMessageFactory *GeneratedMessageFactory::singleton()
{
	GoogleOnceInit( &generated_message_factory_once_init_, &InitGeneratedMessageFactory );
	return generated_message_factory_;
}

void GeneratedMessageFactory::RegisterFile( const char *filename, RegisterFunction function )
{
	if ( !InsertIfNotPresent( &files_, filename, function ) )
#line 241
		GOOGLE_LOG( DFATAL ) << "File is already registered: " << filename;
}

void GeneratedMessageFactory::RegisterType( const Descriptor *descriptor, const Message *prototype )
{
#line 247
	GOOGLE_DCHECK_EQ( descriptor->file()->pool(), DescriptorPool::generated_pool() )
		<< "Tried to register a non-generated type with the generated type registry.";

	mutex_.AssertHeld();
	if ( !InsertIfNotPresent( &types_, descriptor, prototype ) )
#line 256
		GOOGLE_LOG( DFATAL ) << "Type is already registered: " << descriptor->full_name();
}

const Message *GeneratedMessageFactory::GetPrototype( const Descriptor *descriptor )
{
	{
		MutexLock lock( &mutex_ );
		const Message *result = FindPtrOrNull( types_, descriptor );
		if ( result != NULL )
			return result;
	}

	if ( descriptor->file()->pool() != DescriptorPool::generated_pool() )
		return NULL;

	RegisterFunction function = FindPtrOrNull( files_, descriptor->file()->name().c_str() );
	if ( !function )
	{
#line 275
		GOOGLE_LOG( DFATAL ) << "File appears to be in generated pool but wasn't registered: "
			<< descriptor->file()->name();
		return NULL;
	}

	MutexLock lock( &mutex_ );
	const Message *result = FindPtrOrNull( types_, descriptor );
	if ( !result )
	{
		function( descriptor->file()->name() );
		result = FindPtrOrNull( types_, descriptor );
	}
	if ( !result )
#line 292
		GOOGLE_LOG( DFATAL ) << "Type appears to be in generated pool but wasn't "
			<< "registered: " << descriptor->full_name();
	return result;
}

}

MessageFactory *MessageFactory::generated_factory()
{
	return GeneratedMessageFactory::singleton();
}

void MessageFactory::InternalRegisterGeneratedFile( const char *name, void (*registerFile)( const string & ) )
{
	GeneratedMessageFactory::singleton()->RegisterFile( name, registerFile );
}

void MessageFactory::InternalRegisterGeneratedMessage( const Descriptor *type, const Message *prototype )
{
	GeneratedMessageFactory::singleton()->RegisterType( type, prototype );
}

}
}
