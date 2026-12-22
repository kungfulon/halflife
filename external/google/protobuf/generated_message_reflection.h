#ifndef GOOGLE_PROTOBUF_GENERATED_MESSAGE_REFLECTION_H
#define GOOGLE_PROTOBUF_GENERATED_MESSAGE_REFLECTION_H

#include <google/protobuf/message.h>
#include <google/protobuf/unknown_field_set.h>

namespace google {
namespace protobuf {
namespace internal {

template<class To, class From>
inline To dynamic_cast_if_available( From value )
{
#ifdef __GXX_RTTI
	return dynamic_cast<To>( value );
#else
	return static_cast<To>( value );
#endif
}


class ExtensionSet;

class GeneratedMessageReflection : public Reflection
{
public:
	GeneratedMessageReflection( const Descriptor *descriptor, const Message *instance, const int *offsets,
		int hasBits, int unknown, int extensions, const DescriptorPool *pool, MessageFactory *factory, int objectSize );
	virtual ~GeneratedMessageReflection();
	virtual const UnknownFieldSet &GetUnknownFields( const Message &message ) const;
	virtual UnknownFieldSet *MutableUnknownFields( Message *message ) const;
	virtual int SpaceUsed( const Message &message ) const;
	virtual bool HasField( const Message &message, const FieldDescriptor *field ) const;
	virtual int FieldSize( const Message &message, const FieldDescriptor *field ) const;
	virtual void ClearField( Message *message, const FieldDescriptor *field ) const;
	virtual void RemoveLast( Message *message, const FieldDescriptor *field ) const;
	virtual void Swap( Message *a, Message *b ) const;
	virtual void SwapElements( Message *message, const FieldDescriptor *field, int a, int b ) const;
	virtual void ListFields( const Message &message, std::vector<const FieldDescriptor *> *output ) const;
	virtual int32 GetInt32( const Message &message, const FieldDescriptor *field ) const;
	virtual int64 GetInt64( const Message &message, const FieldDescriptor *field ) const;
	virtual uint32 GetUInt32( const Message &message, const FieldDescriptor *field ) const;
	virtual uint64 GetUInt64( const Message &message, const FieldDescriptor *field ) const;
	virtual float GetFloat( const Message &message, const FieldDescriptor *field ) const;
	virtual double GetDouble( const Message &message, const FieldDescriptor *field ) const;
	virtual bool GetBool( const Message &message, const FieldDescriptor *field ) const;
	virtual string GetString( const Message &message, const FieldDescriptor *field ) const;
	virtual const EnumValueDescriptor *GetEnum( const Message &message, const FieldDescriptor *field ) const;
	virtual const Message &GetMessage( const Message &message, const FieldDescriptor *field, MessageFactory *factory = NULL ) const;
	virtual const string &GetStringReference( const Message &message, const FieldDescriptor *field, string *scratch ) const;
	virtual void SetInt32( Message *message, const FieldDescriptor *field, int32 value ) const;
	virtual void SetInt64( Message *message, const FieldDescriptor *field, int64 value ) const;
	virtual void SetUInt32( Message *message, const FieldDescriptor *field, uint32 value ) const;
	virtual void SetUInt64( Message *message, const FieldDescriptor *field, uint64 value ) const;
	virtual void SetFloat( Message *message, const FieldDescriptor *field, float value ) const;
	virtual void SetDouble( Message *message, const FieldDescriptor *field, double value ) const;
	virtual void SetBool( Message *message, const FieldDescriptor *field, bool value ) const;
	virtual void SetString( Message *message, const FieldDescriptor *field, const string &value ) const;
	virtual void SetEnum( Message *message, const FieldDescriptor *field, const EnumValueDescriptor *value ) const;
	virtual Message *MutableMessage( Message *message, const FieldDescriptor *field, MessageFactory *factory = NULL ) const;
	virtual int32 GetRepeatedInt32( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual int64 GetRepeatedInt64( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual uint32 GetRepeatedUInt32( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual uint64 GetRepeatedUInt64( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual float GetRepeatedFloat( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual double GetRepeatedDouble( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual bool GetRepeatedBool( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual string GetRepeatedString( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual const EnumValueDescriptor *GetRepeatedEnum( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual const Message &GetRepeatedMessage( const Message &message, const FieldDescriptor *field, int index ) const;
	virtual const string &GetRepeatedStringReference( const Message &message, const FieldDescriptor *field, int index, string *scratch ) const;
	virtual void SetRepeatedInt32( Message *message, const FieldDescriptor *field, int index, int32 value ) const;
	virtual void SetRepeatedInt64( Message *message, const FieldDescriptor *field, int index, int64 value ) const;
	virtual void SetRepeatedUInt32( Message *message, const FieldDescriptor *field, int index, uint32 value ) const;
	virtual void SetRepeatedUInt64( Message *message, const FieldDescriptor *field, int index, uint64 value ) const;
	virtual void SetRepeatedFloat( Message *message, const FieldDescriptor *field, int index, float value ) const;
	virtual void SetRepeatedDouble( Message *message, const FieldDescriptor *field, int index, double value ) const;
	virtual void SetRepeatedBool( Message *message, const FieldDescriptor *field, int index, bool value ) const;
	virtual void SetRepeatedString( Message *message, const FieldDescriptor *field, int index, const string &value ) const;
	virtual void SetRepeatedEnum( Message *message, const FieldDescriptor *field, int index, const EnumValueDescriptor *value ) const;
	virtual Message *MutableRepeatedMessage( Message *message, const FieldDescriptor *field, int index ) const;
	virtual void AddInt32( Message *message, const FieldDescriptor *field, int32 value ) const;
	virtual void AddInt64( Message *message, const FieldDescriptor *field, int64 value ) const;
	virtual void AddUInt32( Message *message, const FieldDescriptor *field, uint32 value ) const;
	virtual void AddUInt64( Message *message, const FieldDescriptor *field, uint64 value ) const;
	virtual void AddFloat( Message *message, const FieldDescriptor *field, float value ) const;
	virtual void AddDouble( Message *message, const FieldDescriptor *field, double value ) const;
	virtual void AddBool( Message *message, const FieldDescriptor *field, bool value ) const;
	virtual void AddString( Message *message, const FieldDescriptor *field, const string &value ) const;
	virtual void AddEnum( Message *message, const FieldDescriptor *field, const EnumValueDescriptor *value ) const;
	virtual Message *AddMessage( Message *message, const FieldDescriptor *field, MessageFactory *factory = NULL ) const;
	virtual const FieldDescriptor *FindKnownExtensionByName( const string &name ) const;
	virtual const FieldDescriptor *FindKnownExtensionByNumber( int number ) const;

private:

	const uint32 *GetHasBits( const Message &message ) const;
	uint32 *MutableHasBits( Message *message ) const;
	const ExtensionSet &GetExtensionSet( const Message &message ) const;
	ExtensionSet *MutableExtensionSet( Message *message ) const;
	bool HasBit( const Message &message, const FieldDescriptor *field ) const;
	void SetBit( Message *message, const FieldDescriptor *field ) const;
	void ClearBit( Message *message, const FieldDescriptor *field ) const;

	template<class T> const T &GetRaw( const Message &, const FieldDescriptor * ) const;
	template<class T> T *MutableRaw( Message *, const FieldDescriptor * ) const;
	template<class T> const T &DefaultRaw( const FieldDescriptor * ) const;
	template<class T> const T &GetField( const Message &, const FieldDescriptor * ) const;
	template<class T> void SetField( Message *, const FieldDescriptor *, const T & ) const;
	template<class T> T *MutableField( Message *, const FieldDescriptor * ) const;
	template<class T> const T &GetRepeatedField( const Message &, const FieldDescriptor *, int ) const;
	template<class T> const T &GetRepeatedPtrField( const Message &, const FieldDescriptor *, int ) const;
	template<class T> void SetRepeatedField( Message *, const FieldDescriptor *, int, T ) const;
	template<class T> T *MutableRepeatedField( Message *, const FieldDescriptor *, int ) const;
	template<class T> void AddField( Message *, const FieldDescriptor *, const T & ) const;
	template<class T> T *AddField( Message *, const FieldDescriptor * ) const;

	const Descriptor *const descriptor_;
	const Message *const default_instance_;
	const int *const offsets_;
	const int has_bits_offset_;
	const int unknown_fields_offset_;
	const int extensions_offset_;
	const int object_size_;
	const DescriptorPool *const descriptor_pool_;
	MessageFactory *const message_factory_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( GeneratedMessageReflection );
};

}
}
}
#endif
