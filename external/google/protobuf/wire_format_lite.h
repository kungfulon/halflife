#ifndef GOOGLE_PROTOBUF_WIRE_FORMAT_LITE_H
#define GOOGLE_PROTOBUF_WIRE_FORMAT_LITE_H

#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/message_lite.h>
#include <google/protobuf/repeated_field.h>

namespace google {
namespace protobuf {
namespace internal {

class WireFormatLite
{
public:
	enum WireType
	{
		WIRETYPE_VARINT = 0,
		WIRETYPE_FIXED64 = 1,
		WIRETYPE_LENGTH_DELIMITED = 2,
		WIRETYPE_START_GROUP = 3,
		WIRETYPE_END_GROUP = 4,
		WIRETYPE_FIXED32 = 5
	};

	enum FieldType
	{
		TYPE_DOUBLE = 1,
		TYPE_FLOAT = 2,
		TYPE_INT64 = 3,
		TYPE_UINT64 = 4,
		TYPE_INT32 = 5,
		TYPE_FIXED64 = 6,
		TYPE_FIXED32 = 7,
		TYPE_BOOL = 8,
		TYPE_STRING = 9,
		TYPE_GROUP = 10,
		TYPE_MESSAGE = 11,
		TYPE_BYTES = 12,
		TYPE_UINT32 = 13,
		TYPE_ENUM = 14,
		TYPE_SFIXED32 = 15,
		TYPE_SFIXED64 = 16,
		TYPE_SINT32 = 17,
		TYPE_SINT64 = 18,
		MAX_FIELD_TYPE = 18
	};

	enum CppType
	{
		CPPTYPE_INT32 = 1,
		CPPTYPE_INT64 = 2,
		CPPTYPE_UINT32 = 3,
		CPPTYPE_UINT64 = 4,
		CPPTYPE_DOUBLE = 5,
		CPPTYPE_FLOAT = 6,
		CPPTYPE_BOOL = 7,
		CPPTYPE_ENUM = 8,
		CPPTYPE_STRING = 9,
		CPPTYPE_MESSAGE = 10,
		MAX_CPPTYPE = 10
	};

	static CppType FieldTypeToCppType( FieldType type );
	static WireType WireTypeForFieldType( FieldType type );
	static const int kTagTypeBits = 3;
	static const uint32 kTagTypeMask = 7;
	static uint32 MakeTag( int field, WireType type );
	static WireType GetTagWireType( uint32 tag );
	static int GetTagFieldNumber( uint32 tag );
	static int TagSize( int field, FieldType type );
	static bool SkipField( io::CodedInputStream *input, uint32 tag );
	static bool SkipMessage( io::CodedInputStream *input );

	static const int kMessageSetItemNumber = 1;
	static const int kMessageSetTypeIdNumber = 2;
	static const int kMessageSetMessageNumber = 3;
	static const int kMessageSetItemStartTag = ( kMessageSetItemNumber << kTagTypeBits ) | WIRETYPE_START_GROUP;
	static const int kMessageSetItemEndTag = ( kMessageSetItemNumber << kTagTypeBits ) | WIRETYPE_END_GROUP;
	static const int kMessageSetTypeIdTag = ( kMessageSetTypeIdNumber << kTagTypeBits ) | WIRETYPE_VARINT;
	static const int kMessageSetMessageTag = ( kMessageSetMessageNumber << kTagTypeBits ) | WIRETYPE_LENGTH_DELIMITED;
	static const int kMessageSetItemTagsSize;

	static uint32 EncodeFloat( float value );
	static float DecodeFloat( uint32 value );
	static uint64 EncodeDouble( double value );
	static double DecodeDouble( uint64 value );
	static uint32 ZigZagEncode32( int32 value );
	static int32 ZigZagDecode32( uint32 value );
	static uint64 ZigZagEncode64( int64 value );
	static int64 ZigZagDecode64( uint64 value );

	template<class T, FieldType type> static bool ReadPrimitive( io::CodedInputStream *input, T *value );
	static bool ReadPackedEnumNoInline( io::CodedInputStream *input, bool (*isValid)( int ), RepeatedField<int> *values );
	static bool ReadString( io::CodedInputStream *input, string *value );
	static bool ReadBytes( io::CodedInputStream *input, string *value );
	static bool ReadGroup( int field, io::CodedInputStream *input, MessageLite *value );
	static bool ReadMessage( io::CodedInputStream *input, MessageLite *value );
	template<class T> static bool ReadMessageNoVirtual( io::CodedInputStream *input, T *value );
	static void WriteTag( int field, WireType type, io::CodedOutputStream *output );
	static void WriteInt32NoTag( int32 value, io::CodedOutputStream *output );
	static void WriteInt64NoTag( int64 value, io::CodedOutputStream *output );
	static void WriteUInt32NoTag( uint32 value, io::CodedOutputStream *output );
	static void WriteUInt64NoTag( uint64 value, io::CodedOutputStream *output );
	static void WriteSInt32NoTag( int32 value, io::CodedOutputStream *output );
	static void WriteSInt64NoTag( int64 value, io::CodedOutputStream *output );
	static void WriteFixed32NoTag( uint32 value, io::CodedOutputStream *output );
	static void WriteFixed64NoTag( uint64 value, io::CodedOutputStream *output );
	static void WriteSFixed32NoTag( int32 value, io::CodedOutputStream *output );
	static void WriteSFixed64NoTag( int64 value, io::CodedOutputStream *output );
	static void WriteFloatNoTag( float value, io::CodedOutputStream *output );
	static void WriteDoubleNoTag( double value, io::CodedOutputStream *output );
	static void WriteBoolNoTag( bool value, io::CodedOutputStream *output );
	static void WriteEnumNoTag( int value, io::CodedOutputStream *output );
	static void WriteInt32( int field, int32 value, io::CodedOutputStream *output );
	static void WriteInt64( int field, int64 value, io::CodedOutputStream *output );
	static void WriteUInt32( int field, uint32 value, io::CodedOutputStream *output );
	static void WriteUInt64( int field, uint64 value, io::CodedOutputStream *output );
	static void WriteSInt32( int field, int32 value, io::CodedOutputStream *output );
	static void WriteSInt64( int field, int64 value, io::CodedOutputStream *output );
	static void WriteFixed32( int field, uint32 value, io::CodedOutputStream *output );
	static void WriteFixed64( int field, uint64 value, io::CodedOutputStream *output );
	static void WriteSFixed32( int field, int32 value, io::CodedOutputStream *output );
	static void WriteSFixed64( int field, int64 value, io::CodedOutputStream *output );
	static void WriteFloat( int field, float value, io::CodedOutputStream *output );
	static void WriteDouble( int field, double value, io::CodedOutputStream *output );
	static void WriteBool( int field, bool value, io::CodedOutputStream *output );
	static void WriteEnum( int field, int value, io::CodedOutputStream *output );
	static void WriteString( int field, const string &value, io::CodedOutputStream *output );
	static void WriteBytes( int field, const string &value, io::CodedOutputStream *output );
	static void WriteGroup( int field, const MessageLite &value, io::CodedOutputStream *output );
	static void WriteMessage( int field, const MessageLite &value, io::CodedOutputStream *output );
	static void WriteGroupMaybeToArray( int field, const MessageLite &value, io::CodedOutputStream *output );
	static void WriteMessageMaybeToArray( int field, const MessageLite &value, io::CodedOutputStream *output );
	static uint8 *WriteTagToArray( int field, WireType type, uint8 *p );
	static uint8 *WriteInt32NoTagToArray( int32 value, uint8 *p );
	static uint8 *WriteInt64NoTagToArray( int64 value, uint8 *p );
	static uint8 *WriteUInt32NoTagToArray( uint32 value, uint8 *p );
	static uint8 *WriteUInt64NoTagToArray( uint64 value, uint8 *p );
	static uint8 *WriteSInt32NoTagToArray( int32 value, uint8 *p );
	static uint8 *WriteSInt64NoTagToArray( int64 value, uint8 *p );
	static uint8 *WriteFixed32NoTagToArray( uint32 value, uint8 *p );
	static uint8 *WriteFixed64NoTagToArray( uint64 value, uint8 *p );
	static uint8 *WriteSFixed32NoTagToArray( int32 value, uint8 *p );
	static uint8 *WriteSFixed64NoTagToArray( int64 value, uint8 *p );
	static uint8 *WriteFloatNoTagToArray( float value, uint8 *p );
	static uint8 *WriteDoubleNoTagToArray( double value, uint8 *p );
	static uint8 *WriteBoolNoTagToArray( bool value, uint8 *p );
	static uint8 *WriteEnumNoTagToArray( int value, uint8 *p );
	static uint8 *WriteInt32ToArray( int field, int32 value, uint8 *p );
	static uint8 *WriteInt64ToArray( int field, int64 value, uint8 *p );
	static uint8 *WriteUInt32ToArray( int field, uint32 value, uint8 *p );
	static uint8 *WriteUInt64ToArray( int field, uint64 value, uint8 *p );
	static uint8 *WriteSInt32ToArray( int field, int32 value, uint8 *p );
	static uint8 *WriteSInt64ToArray( int field, int64 value, uint8 *p );
	static uint8 *WriteFixed32ToArray( int field, uint32 value, uint8 *p );
	static uint8 *WriteFixed64ToArray( int field, uint64 value, uint8 *p );
	static uint8 *WriteSFixed32ToArray( int field, int32 value, uint8 *p );
	static uint8 *WriteSFixed64ToArray( int field, int64 value, uint8 *p );
	static uint8 *WriteFloatToArray( int field, float value, uint8 *p );
	static uint8 *WriteDoubleToArray( int field, double value, uint8 *p );
	static uint8 *WriteBoolToArray( int field, bool value, uint8 *p );
	static uint8 *WriteEnumToArray( int field, int value, uint8 *p );
	static uint8 *WriteStringToArray( int field, const string &value, uint8 *p );
	static uint8 *WriteBytesToArray( int field, const string &value, uint8 *p );
	static uint8 *WriteMessageToArray( int field, const MessageLite &value, uint8 *p );
	static uint8 *WriteGroupToArray( int field, const MessageLite &value, uint8 *p );
	template<class T> static uint8 *WriteMessageNoVirtualToArray( int field, const T &value, uint8 *p );
	static int Int32Size( int32 value );
	static int Int64Size( int64 value );
	static int UInt32Size( uint32 value );
	static int UInt64Size( uint64 value );
	static int SInt32Size( int32 value );
	static int SInt64Size( int64 value );
	static const int kFixed32Size = sizeof( uint32 );
	static const int kFixed64Size = sizeof( uint64 );
	static const int kSFixed32Size = sizeof( int32 );
	static const int kSFixed64Size = sizeof( int64 );
	static const int kFloatSize = sizeof( float );
	static const int kDoubleSize = sizeof( double );
	static const int kBoolSize = sizeof( bool );
	static int EnumSize( int value );
	static int StringSize( const string &value );
	static int BytesSize( const string &value );
	static int GroupSize( const MessageLite &value );
	static int MessageSize( const MessageLite &value );
	template<class T> static int MessageSizeNoVirtual( const T &value );

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( WireFormatLite );
	static const CppType kFieldTypeToCppTypeMap[];
	static const WireType kWireTypeForFieldType[];
};

class FieldSkipper
{
public:
	virtual ~FieldSkipper() {}
	virtual bool SkipField( io::CodedInputStream *input, uint32 tag );
	virtual bool SkipMessage( io::CodedInputStream *input );
	virtual void SkipUnknownEnum( int field, int value );
};

inline WireFormatLite::CppType WireFormatLite::FieldTypeToCppType( FieldType type )
{
	return kFieldTypeToCppTypeMap[type];
}

inline WireFormatLite::WireType WireFormatLite::WireTypeForFieldType( FieldType type )
{
	return kWireTypeForFieldType[type];
}

inline uint32 WireFormatLite::MakeTag( int field, WireType type )
{
	return ( field << kTagTypeBits ) | type;
}

inline WireFormatLite::WireType WireFormatLite::GetTagWireType( uint32 tag )
{
	return static_cast<WireType>( tag & kTagTypeMask );
}

inline int WireFormatLite::GetTagFieldNumber( uint32 tag )
{
	return tag >> kTagTypeBits;
}

inline int WireFormatLite::TagSize( int field, FieldType type )
{
	int size = io::CodedOutputStream::VarintSize32( field << kTagTypeBits );
	return type == TYPE_GROUP ? 2 * size : size;
}

inline uint32 WireFormatLite::EncodeFloat( float value )
{
	union { float input; uint32 output; } bits;
	bits.input = value;
	return bits.output;
}

inline float WireFormatLite::DecodeFloat( uint32 value )
{
	union { uint32 input; float output; } bits;
	bits.input = value;
	return bits.output;
}

inline uint64 WireFormatLite::EncodeDouble( double value )
{
	union { double input; uint64 output; } bits;
	bits.input = value;
	return bits.output;
}

inline double WireFormatLite::DecodeDouble( uint64 value )
{
	union { uint64 input; double output; } bits;
	bits.input = value;
	return bits.output;
}

// Retain the i386 signed shifts in the recovered encoders. In particular,
// shifting negative values left is not portable C++.
inline uint32 WireFormatLite::ZigZagEncode32( int32 value )
{
	return ( value << 1 ) ^ ( value >> 31 );
}

inline int32 WireFormatLite::ZigZagDecode32( uint32 value )
{
	return ( value >> 1 ) ^ -static_cast<int32>( value & 1 );
}

inline uint64 WireFormatLite::ZigZagEncode64( int64 value )
{
	return ( value << 1 ) ^ ( value >> 63 );
}

inline int64 WireFormatLite::ZigZagDecode64( uint64 value )
{
	return ( value >> 1 ) ^ -static_cast<int64>( value & 1 );
}

}
}
}
#endif
