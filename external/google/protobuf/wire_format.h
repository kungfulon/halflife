#ifndef GOOGLE_PROTOBUF_WIRE_FORMAT_H
#define GOOGLE_PROTOBUF_WIRE_FORMAT_H

#include <google/protobuf/descriptor.h>
#include <google/protobuf/descriptor.pb.h>
#include <google/protobuf/wire_format_lite.h>
#include <google/protobuf/unknown_field_set.h>

namespace google {
namespace protobuf {
namespace internal {

class WireFormat
{
public:
	enum Operation
	{
		PARSE = 0,
		SERIALIZE = 1
	};

	static WireFormatLite::WireType WireTypeForField( const FieldDescriptor * );
	static WireFormatLite::WireType WireTypeForFieldType( FieldDescriptor::Type );
	static int TagSize( int, FieldDescriptor::Type );
	static bool ParseAndMergePartial( io::CodedInputStream *, Message * );
	static void SerializeWithCachedSizes( const Message &, int, io::CodedOutputStream * );
	static int ByteSize( const Message & );
	static bool SkipField( io::CodedInputStream *, uint32, UnknownFieldSet * );
	static bool SkipMessage( io::CodedInputStream *, UnknownFieldSet * );
	static void SerializeUnknownFields( const UnknownFieldSet &, io::CodedOutputStream * );
	static uint8 *SerializeUnknownFieldsToArray( const UnknownFieldSet &, uint8 * );
	static void SerializeUnknownMessageSetItems( const UnknownFieldSet &, io::CodedOutputStream * );
	static uint8 *SerializeUnknownMessageSetItemsToArray( const UnknownFieldSet &, uint8 * );
	static int ComputeUnknownFieldsSize( const UnknownFieldSet & );
	static int ComputeUnknownMessageSetItemsSize( const UnknownFieldSet & );
	static uint32 MakeTag( const FieldDescriptor * );
	static bool ParseAndMergeField( uint32, const FieldDescriptor *, Message *, io::CodedInputStream * );
	static void SerializeFieldWithCachedSizes( const FieldDescriptor *, const Message &, io::CodedOutputStream * );
	static int FieldByteSize( const FieldDescriptor *, const Message & );
	static bool ParseAndMergeMessageSetItem( io::CodedInputStream *, Message * );
	static void SerializeMessageSetItemWithCachedSizes( const FieldDescriptor *, const Message &, io::CodedOutputStream * );
	static int MessageSetItemByteSize( const FieldDescriptor *, const Message & );
	static int FieldDataOnlyByteSize( const FieldDescriptor *, const Message & );
	static void VerifyUTF8String( const char *, int, Operation );
	static void VerifyUTF8StringFallback( const char *, int, Operation );

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( WireFormat );
};

class UnknownFieldSetFieldSkipper : public FieldSkipper
{
public:
	explicit UnknownFieldSetFieldSkipper( UnknownFieldSet *fields ) : fields_( fields ) {}
	virtual ~UnknownFieldSetFieldSkipper() {}
	virtual bool SkipField( io::CodedInputStream *input, uint32 tag );
	virtual bool SkipMessage( io::CodedInputStream *input );
	virtual void SkipUnknownEnum( int field, int value );

private:
	UnknownFieldSet *fields_;
};

inline WireFormatLite::WireType WireFormat::WireTypeForFieldType( FieldDescriptor::Type type )
{
	return WireFormatLite::WireTypeForFieldType( static_cast<WireFormatLite::FieldType>( implicit_cast<int>( type ) ) );
}

inline int WireFormat::TagSize( int field, FieldDescriptor::Type type )
{
	return WireFormatLite::TagSize( field, static_cast<WireFormatLite::FieldType>( implicit_cast<int>( type ) ) );
}

inline void WireFormat::VerifyUTF8String( const char *data, int size, Operation op )
{
#ifndef NDEBUG
	VerifyUTF8StringFallback( data, size, op );
#endif
}

}
}
}
#endif
