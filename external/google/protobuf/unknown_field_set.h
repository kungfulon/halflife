#ifndef GOOGLE_PROTOBUF_UNKNOWN_FIELD_SET_H
#define GOOGLE_PROTOBUF_UNKNOWN_FIELD_SET_H

#include <google/protobuf/stubs/common.h>
#include <vector>
#include <algorithm>

namespace google {
namespace protobuf {

namespace io {
class CodedInputStream;
class ZeroCopyInputStream;
}

class UnknownField;

class UnknownFieldSet
{
public:
	UnknownFieldSet();
	~UnknownFieldSet();
	void Clear();
	bool empty() const;
	void MergeFrom( const UnknownFieldSet &other );
	void Swap( UnknownFieldSet *other );
	int SpaceUsedExcludingSelf() const;
	int SpaceUsed() const;
	int field_count() const;
	const UnknownField &field( int index ) const;
	UnknownField *mutable_field( int index );

	void AddVarint( int number, uint64 value );
	void AddFixed32( int number, uint32 value );
	void AddFixed64( int number, uint64 value );
	void AddLengthDelimited( int number, const string &value );
	string *AddLengthDelimited( int number );
	UnknownFieldSet *AddGroup( int number );
	void AddField( const UnknownField &field );

	bool MergeFromCodedStream( io::CodedInputStream *input );
	bool ParseFromCodedStream( io::CodedInputStream *input );
	bool ParseFromZeroCopyStream( io::ZeroCopyInputStream *input );
	bool ParseFromArray( const void *data, int size );
	bool ParseFromString( const string &data ) { return ParseFromArray( data.data(), data.size() ); }

private:
	void ClearFallback();
	std::vector<UnknownField> *fields_;
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( UnknownFieldSet );
};

class UnknownField
{
public:
	enum Type
	{
		TYPE_VARINT, TYPE_FIXED32, TYPE_FIXED64, TYPE_LENGTH_DELIMITED, TYPE_GROUP
	};

	int number() const;
	Type type() const;
	uint64 varint() const;
	uint32 fixed32() const;
	uint64 fixed64() const;
	const string &length_delimited() const;
	const UnknownFieldSet &group() const;
	void set_varint( uint64 value );
	void set_fixed32( uint32 value );
	void set_fixed64( uint64 value );
	void set_length_delimited( const string &value );
	string *mutable_length_delimited();
	UnknownFieldSet *mutable_group();

private:
	friend class UnknownFieldSet;
	void Delete();
	void DeepCopy();

	unsigned int number_ : 29;
	unsigned int type_ : 3;
	union
	{
		uint64 varint_;
		uint32 fixed32_;
		uint64 fixed64_;
		string *length_delimited_;
		UnknownFieldSet *group_;
	};
};

inline void UnknownFieldSet::Clear()
{
	if ( fields_ )
		ClearFallback();
}

inline bool UnknownFieldSet::empty() const
{
	return !fields_ || fields_->empty();
}

inline void UnknownFieldSet::Swap( UnknownFieldSet *other )
{
	std::swap( fields_, other->fields_ );
}

inline int UnknownFieldSet::field_count() const
{
	return fields_ ? fields_->size() : 0;
}

inline const UnknownField &UnknownFieldSet::field( int index ) const
{
	return (*fields_)[index];
}

inline UnknownField *UnknownFieldSet::mutable_field( int index )
{
	return &(*fields_)[index];
}

inline void UnknownFieldSet::AddLengthDelimited( int number, const string &value )
{
	AddLengthDelimited( number )->assign( value );
}

inline int UnknownField::number() const
{
	return number_;
}

inline UnknownField::Type UnknownField::type() const
{
	return static_cast<Type>( type_ );
}

inline uint64 UnknownField::varint() const
{
#line 220
	GOOGLE_DCHECK_EQ( type_, TYPE_VARINT );
	return varint_;
}

inline uint32 UnknownField::fixed32() const
{
#line 224
	GOOGLE_DCHECK_EQ( type_, TYPE_FIXED32 );
	return fixed32_;
}

inline uint64 UnknownField::fixed64() const
{
#line 228
	GOOGLE_DCHECK_EQ( type_, TYPE_FIXED64 );
	return fixed64_;
}

inline const string &UnknownField::length_delimited() const
{
#line 232
	GOOGLE_DCHECK_EQ( type_, TYPE_LENGTH_DELIMITED );
	return *length_delimited_;
}

inline const UnknownFieldSet &UnknownField::group() const
{
#line 236
	GOOGLE_DCHECK_EQ( type_, TYPE_GROUP );
	return *group_;
}

inline void UnknownField::set_varint( uint64 value )
{
	GOOGLE_DCHECK_EQ( type_, TYPE_VARINT );
	varint_ = value;
}

inline void UnknownField::set_fixed32( uint32 value )
{
	GOOGLE_DCHECK_EQ( type_, TYPE_FIXED32 );
	fixed32_ = value;
}

inline void UnknownField::set_fixed64( uint64 value )
{
	GOOGLE_DCHECK_EQ( type_, TYPE_FIXED64 );
	fixed64_ = value;
}

inline void UnknownField::set_length_delimited( const string &value )
{
	GOOGLE_DCHECK_EQ( type_, TYPE_LENGTH_DELIMITED );
	*length_delimited_ = value;
}

inline string *UnknownField::mutable_length_delimited()
{
	GOOGLE_DCHECK_EQ( type_, TYPE_LENGTH_DELIMITED );
	return length_delimited_;
}

inline UnknownFieldSet *UnknownField::mutable_group()
{
	GOOGLE_DCHECK_EQ( type_, TYPE_GROUP );
	return group_;
}

}
}
#endif
