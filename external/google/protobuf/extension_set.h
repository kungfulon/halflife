#ifndef GOOGLE_PROTOBUF_EXTENSION_SET_H
#define GOOGLE_PROTOBUF_EXTENSION_SET_H

#include <google/protobuf/message_lite.h>
#include <map>
#include <vector>

// The browser and descriptor schemas define no typed extension identifiers.
#define GOOGLE_PROTOBUF_EXTENSION_ACCESSORS( message )

namespace google {
namespace protobuf {

template<class T> class RepeatedField;
template<class T> class RepeatedPtrField;
class Descriptor;
class DescriptorPool;
class FieldDescriptor;
class Message;
class MessageFactory;
class UnknownFieldSet;

namespace internal {

typedef uint8 FieldType;
class RepeatedPtrFieldBase;
class FieldSkipper;

struct ExtensionInfo
{
	ExtensionInfo() {}
	ExtensionInfo( FieldType t, bool repeated, bool packed ) :
		type( t ), is_repeated( repeated ), is_packed( packed ), descriptor( NULL ) {}

	FieldType type;
	bool is_repeated;
	bool is_packed;
	union
	{
		const MessageLite *message_prototype;
		struct
		{
			bool (*func)( const void *, int );
			const void *arg;
		} enum_validity_check;
	};
	const FieldDescriptor *descriptor;
};

class ExtensionFinder
{
public:
	ExtensionFinder() {}
	virtual ~ExtensionFinder();
	virtual bool Find( int number, ExtensionInfo *output ) = 0;

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ExtensionFinder );
};

class GeneratedExtensionFinder : public ExtensionFinder
{
public:
	explicit GeneratedExtensionFinder( const MessageLite *message ) : message_( message ) {}
	virtual ~GeneratedExtensionFinder() {}
	virtual bool Find( int number, ExtensionInfo *output );

private:
	const MessageLite *message_;
};

class ExtensionSet
{
public:
	ExtensionSet();
	~ExtensionSet();

	static void RegisterExtension( const MessageLite *, int, FieldType, bool, bool );
	static void RegisterEnumExtension( const MessageLite *, int, FieldType, bool, bool, bool (*)( int ) );
	static void RegisterMessageExtension( const MessageLite *, int, FieldType, bool, bool, const MessageLite * );
	void AppendToList( const Descriptor *, const DescriptorPool *, std::vector<const FieldDescriptor *> * ) const;

	bool Has( int number ) const;
	int ExtensionSize( int number ) const;
	void ClearExtension( int number );

	int32 GetInt32( int number, int32 default_value ) const;
	void SetInt32( int number, FieldType type, int32 value, const FieldDescriptor *descriptor );
	int32 GetRepeatedInt32( int number, int index ) const;
	void SetRepeatedInt32( int number, int index, int32 value );
	void AddInt32( int number, FieldType type, bool packed, int32 value, const FieldDescriptor *descriptor );
	int64 GetInt64( int number, int64 default_value ) const;
	void SetInt64( int number, FieldType type, int64 value, const FieldDescriptor *descriptor );
	int64 GetRepeatedInt64( int number, int index ) const;
	void SetRepeatedInt64( int number, int index, int64 value );
	void AddInt64( int number, FieldType type, bool packed, int64 value, const FieldDescriptor *descriptor );
	uint32 GetUInt32( int number, uint32 default_value ) const;
	void SetUInt32( int number, FieldType type, uint32 value, const FieldDescriptor *descriptor );
	uint32 GetRepeatedUInt32( int number, int index ) const;
	void SetRepeatedUInt32( int number, int index, uint32 value );
	void AddUInt32( int number, FieldType type, bool packed, uint32 value, const FieldDescriptor *descriptor );
	uint64 GetUInt64( int number, uint64 default_value ) const;
	void SetUInt64( int number, FieldType type, uint64 value, const FieldDescriptor *descriptor );
	uint64 GetRepeatedUInt64( int number, int index ) const;
	void SetRepeatedUInt64( int number, int index, uint64 value );
	void AddUInt64( int number, FieldType type, bool packed, uint64 value, const FieldDescriptor *descriptor );
	float GetFloat( int number, float default_value ) const;
	void SetFloat( int number, FieldType type, float value, const FieldDescriptor *descriptor );
	float GetRepeatedFloat( int number, int index ) const;
	void SetRepeatedFloat( int number, int index, float value );
	void AddFloat( int number, FieldType type, bool packed, float value, const FieldDescriptor *descriptor );
	double GetDouble( int number, double default_value ) const;
	void SetDouble( int number, FieldType type, double value, const FieldDescriptor *descriptor );
	double GetRepeatedDouble( int number, int index ) const;
	void SetRepeatedDouble( int number, int index, double value );
	void AddDouble( int number, FieldType type, bool packed, double value, const FieldDescriptor *descriptor );
	bool GetBool( int number, bool default_value ) const;
	void SetBool( int number, FieldType type, bool value, const FieldDescriptor *descriptor );
	bool GetRepeatedBool( int number, int index ) const;
	void SetRepeatedBool( int number, int index, bool value );
	void AddBool( int number, FieldType type, bool packed, bool value, const FieldDescriptor *descriptor );
	int GetEnum( int number, int default_value ) const;
	void SetEnum( int number, FieldType type, int value, const FieldDescriptor *descriptor );
	int GetRepeatedEnum( int number, int index ) const;
	void SetRepeatedEnum( int number, int index, int value );
	void AddEnum( int number, FieldType type, bool packed, int value, const FieldDescriptor *descriptor );

	const string &GetString( int number, const string &default_value ) const;
	string *MutableString( int number, FieldType type, const FieldDescriptor *descriptor );
	const string &GetRepeatedString( int number, int index ) const;
	string *MutableRepeatedString( int number, int index );
	string *AddString( int number, FieldType type, const FieldDescriptor *descriptor );
	void SetString( int number, FieldType type, const string &value, const FieldDescriptor *descriptor )
	{
		MutableString( number, type, descriptor )->assign( value );
	}
	void SetRepeatedString( int number, int index, const string &value )
	{
		MutableRepeatedString( number, index )->assign( value );
	}
	void AddString( int number, FieldType type, const string &value, const FieldDescriptor *descriptor )
	{
		AddString( number, type, descriptor )->assign( value );
	}

	const MessageLite &GetMessage( int, const MessageLite & ) const;
	MessageLite *MutableMessage( int, FieldType, const MessageLite &, const FieldDescriptor * );
	const MessageLite &GetRepeatedMessage( int, int ) const;
	MessageLite *MutableRepeatedMessage( int, int );
	MessageLite *AddMessage( int, FieldType, const MessageLite &, const FieldDescriptor * );
	const MessageLite &GetMessage( int, const Descriptor *, MessageFactory * ) const;
	MessageLite *MutableMessage( const FieldDescriptor *, MessageFactory * );
	MessageLite *AddMessage( const FieldDescriptor *, MessageFactory * );

	void RemoveLast( int number );
	void SwapElements( int number, int a, int b );
	void Clear();
	void MergeFrom( const ExtensionSet &other );
	void Swap( ExtensionSet *other );
	bool IsInitialized() const;
	bool ParseField( uint32, io::CodedInputStream *, ExtensionFinder *, FieldSkipper * );
	bool ParseField( uint32, io::CodedInputStream *, const MessageLite * );
	bool ParseField( uint32, io::CodedInputStream *, const Message *, UnknownFieldSet * );
	bool ParseMessageSet( io::CodedInputStream *, ExtensionFinder *, FieldSkipper * );
	bool ParseMessageSet( io::CodedInputStream *, const MessageLite * );
	bool ParseMessageSet( io::CodedInputStream *, const Message *, UnknownFieldSet * );
	void SerializeWithCachedSizes( int start, int end, io::CodedOutputStream *output ) const;
	void SerializeMessageSetWithCachedSizes( io::CodedOutputStream *output ) const;
	uint8 *SerializeWithCachedSizesToArray( int start, int end, uint8 *target ) const;
	uint8 *SerializeMessageSetWithCachedSizesToArray( uint8 *target ) const;
	int ByteSize() const;
	int MessageSetByteSize() const;
	int SpaceUsedExcludingSelf() const;

private:
	struct Extension
	{
		union
		{
			int32 int32_value;
			int64 int64_value;
			uint32 uint32_value;
			uint64 uint64_value;
			float float_value;
			double double_value;
			bool bool_value;
			int enum_value;
			string *string_value;
			MessageLite *message_value;
			RepeatedField<int32> *repeated_int32_value;
			RepeatedField<int64> *repeated_int64_value;
			RepeatedField<uint32> *repeated_uint32_value;
			RepeatedField<uint64> *repeated_uint64_value;
			RepeatedField<float> *repeated_float_value;
			RepeatedField<double> *repeated_double_value;
			RepeatedField<bool> *repeated_bool_value;
			RepeatedField<int> *repeated_enum_value;
			RepeatedPtrField<string> *repeated_string_value;
			RepeatedPtrField<MessageLite> *repeated_message_value;
		};
		FieldType type;
		bool is_repeated;
		bool is_cleared;
		bool is_packed;
		const FieldDescriptor *descriptor;
		mutable int cached_size;

		void Clear();
		void SerializeFieldWithCachedSizes( int, io::CodedOutputStream * ) const;
		void SerializeMessageSetItemWithCachedSizes( int, io::CodedOutputStream * ) const;
		uint8 *SerializeFieldWithCachedSizesToArray( int, uint8 * ) const;
		uint8 *SerializeMessageSetItemWithCachedSizesToArray( int, uint8 * ) const;
		int ByteSize( int number ) const;
		int MessageSetItemByteSize( int number ) const;
		int GetSize() const;
		int SpaceUsedExcludingSelf() const;
		void Free();
	};

	bool ParseMessageSetItem( io::CodedInputStream *, ExtensionFinder *, FieldSkipper * );
	bool MaybeNewExtension( int, const FieldDescriptor *, Extension ** );
	static int RepeatedMessage_SpaceUsedExcludingSelf( RepeatedPtrFieldBase *base );

	typedef std::map<int, Extension> ExtensionMap;
	ExtensionMap extensions_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( ExtensionSet );
};

}

}
}
#endif
