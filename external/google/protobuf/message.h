#ifndef GOOGLE_PROTOBUF_MESSAGE_H
#define GOOGLE_PROTOBUF_MESSAGE_H

#include <google/protobuf/message_lite.h>
#include <vector>
#include <iosfwd>

namespace google {
namespace protobuf {

class Descriptor;
class DescriptorPool;
class FieldDescriptor;
class EnumDescriptor;
class EnumValueDescriptor;
class MessageFactory;
class Reflection;
class UnknownFieldSet;

struct Metadata
{
	const Descriptor *descriptor;
	const Reflection *reflection;
};

class Message : public MessageLite
{
public:
	typedef ::google::protobuf::Reflection Reflection;
	Message() {}
	virtual ~Message();
	virtual Message *New() const = 0;
	virtual void CopyFrom( const Message &other );
	virtual void MergeFrom( const Message &other );
	void CheckInitialized() const;
	void FindInitializationErrors( std::vector<string> *errors ) const;
	virtual void DiscardUnknownFields();
	virtual int SpaceUsed() const;
	string DebugString() const;
	string ShortDebugString() const;
	string Utf8DebugString() const;
	void PrintDebugString() const;

	bool ParseFromFileDescriptor( int fd );
	bool ParsePartialFromFileDescriptor( int fd );
	bool ParseFromIstream( std::istream *input );
	bool ParsePartialFromIstream( std::istream *input );
	bool SerializeToFileDescriptor( int fd ) const;
	bool SerializePartialToFileDescriptor( int fd ) const;
	bool SerializeToOstream( std::ostream *output ) const;
	bool SerializePartialToOstream( std::ostream *output ) const;

	virtual string GetTypeName() const;
	virtual void Clear();
	virtual bool IsInitialized() const;
	virtual string InitializationErrorString() const;
	virtual void CheckTypeAndMergeFrom( const MessageLite &other );
	virtual bool MergePartialFromCodedStream( io::CodedInputStream *input );
	virtual int ByteSize() const;
	virtual void SerializeWithCachedSizes( io::CodedOutputStream *output ) const;
	virtual void SetCachedSize( int size ) const;
	const Descriptor *GetDescriptor() const { return GetMetadata().descriptor; }
	virtual const Reflection *GetReflection() const { return GetMetadata().reflection; }

protected:
	virtual Metadata GetMetadata() const = 0;

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Message );
};

class Reflection
{
public:
	Reflection() {}
	virtual ~Reflection();
	virtual const UnknownFieldSet &GetUnknownFields( const Message &message ) const = 0;
	virtual UnknownFieldSet *MutableUnknownFields( Message *message ) const = 0;
	virtual int SpaceUsed( const Message &message ) const = 0;
	virtual bool HasField( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual int FieldSize( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual void ClearField( Message *message, const FieldDescriptor *field ) const = 0;
	virtual void RemoveLast( Message *message, const FieldDescriptor *field ) const = 0;
	virtual void Swap( Message *a, Message *b ) const = 0;
	virtual void SwapElements( Message *message, const FieldDescriptor *field, int a, int b ) const = 0;
	virtual void ListFields( const Message &message, std::vector<const FieldDescriptor *> *output ) const = 0;
	virtual int32 GetInt32( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual int64 GetInt64( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual uint32 GetUInt32( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual uint64 GetUInt64( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual float GetFloat( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual double GetDouble( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual bool GetBool( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual string GetString( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual const EnumValueDescriptor *GetEnum( const Message &message, const FieldDescriptor *field ) const = 0;
	virtual const Message &GetMessage( const Message &message, const FieldDescriptor *field, MessageFactory *factory = NULL ) const = 0;
	virtual const string &GetStringReference( const Message &message, const FieldDescriptor *field, string *scratch ) const = 0;
	virtual void SetInt32( Message *message, const FieldDescriptor *field, int32 value ) const = 0;
	virtual void SetInt64( Message *message, const FieldDescriptor *field, int64 value ) const = 0;
	virtual void SetUInt32( Message *message, const FieldDescriptor *field, uint32 value ) const = 0;
	virtual void SetUInt64( Message *message, const FieldDescriptor *field, uint64 value ) const = 0;
	virtual void SetFloat( Message *message, const FieldDescriptor *field, float value ) const = 0;
	virtual void SetDouble( Message *message, const FieldDescriptor *field, double value ) const = 0;
	virtual void SetBool( Message *message, const FieldDescriptor *field, bool value ) const = 0;
	virtual void SetString( Message *message, const FieldDescriptor *field, const string &value ) const = 0;
	virtual void SetEnum( Message *message, const FieldDescriptor *field, const EnumValueDescriptor *value ) const = 0;
	virtual Message *MutableMessage( Message *message, const FieldDescriptor *field, MessageFactory *factory = NULL ) const = 0;
	virtual int32 GetRepeatedInt32( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual int64 GetRepeatedInt64( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual uint32 GetRepeatedUInt32( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual uint64 GetRepeatedUInt64( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual float GetRepeatedFloat( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual double GetRepeatedDouble( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual bool GetRepeatedBool( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual string GetRepeatedString( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual const EnumValueDescriptor *GetRepeatedEnum( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual const Message &GetRepeatedMessage( const Message &message, const FieldDescriptor *field, int index ) const = 0;
	virtual const string &GetRepeatedStringReference( const Message &message, const FieldDescriptor *field, int index, string *scratch ) const = 0;
	virtual void SetRepeatedInt32( Message *message, const FieldDescriptor *field, int index, int32 value ) const = 0;
	virtual void SetRepeatedInt64( Message *message, const FieldDescriptor *field, int index, int64 value ) const = 0;
	virtual void SetRepeatedUInt32( Message *message, const FieldDescriptor *field, int index, uint32 value ) const = 0;
	virtual void SetRepeatedUInt64( Message *message, const FieldDescriptor *field, int index, uint64 value ) const = 0;
	virtual void SetRepeatedFloat( Message *message, const FieldDescriptor *field, int index, float value ) const = 0;
	virtual void SetRepeatedDouble( Message *message, const FieldDescriptor *field, int index, double value ) const = 0;
	virtual void SetRepeatedBool( Message *message, const FieldDescriptor *field, int index, bool value ) const = 0;
	virtual void SetRepeatedString( Message *message, const FieldDescriptor *field, int index, const string &value ) const = 0;
	virtual void SetRepeatedEnum( Message *message, const FieldDescriptor *field, int index, const EnumValueDescriptor *value ) const = 0;
	virtual Message *MutableRepeatedMessage( Message *message, const FieldDescriptor *field, int index ) const = 0;
	virtual void AddInt32( Message *message, const FieldDescriptor *field, int32 value ) const = 0;
	virtual void AddInt64( Message *message, const FieldDescriptor *field, int64 value ) const = 0;
	virtual void AddUInt32( Message *message, const FieldDescriptor *field, uint32 value ) const = 0;
	virtual void AddUInt64( Message *message, const FieldDescriptor *field, uint64 value ) const = 0;
	virtual void AddFloat( Message *message, const FieldDescriptor *field, float value ) const = 0;
	virtual void AddDouble( Message *message, const FieldDescriptor *field, double value ) const = 0;
	virtual void AddBool( Message *message, const FieldDescriptor *field, bool value ) const = 0;
	virtual void AddString( Message *message, const FieldDescriptor *field, const string &value ) const = 0;
	virtual void AddEnum( Message *message, const FieldDescriptor *field, const EnumValueDescriptor *value ) const = 0;
	virtual Message *AddMessage( Message *message, const FieldDescriptor *field, MessageFactory *factory = NULL ) const = 0;
	virtual const FieldDescriptor *FindKnownExtensionByName( const string &name ) const = 0;
	virtual const FieldDescriptor *FindKnownExtensionByNumber( int number ) const = 0;

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( Reflection );
};

class MessageFactory
{
public:
	MessageFactory() {}
	virtual ~MessageFactory();
	virtual const Message *GetPrototype( const Descriptor *type ) = 0;

	static MessageFactory *generated_factory();
	static void InternalRegisterGeneratedFile( const char *name, void (*registerFile)( const string & ) );
	static void InternalRegisterGeneratedMessage( const Descriptor *type, const Message *prototype );

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( MessageFactory );
};

}
}
#endif
