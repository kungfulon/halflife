#ifndef GOOGLE_PROTOBUF_REPEATED_FIELD_H
#define GOOGLE_PROTOBUF_REPEATED_FIELD_H

#include <google/protobuf/stubs/common.h>
#include <algorithm>
#include <string.h>

namespace google {
namespace protobuf {

template<class T>
class RepeatedField
{
public:
	RepeatedField() : elements_( initial_space_ ), current_size_( 0 ), total_size_( kInitialSize ) {}
	~RepeatedField()
	{
		if ( elements_ != initial_space_ )
			delete[] elements_;
	}
	int size() const { return current_size_; }
	int Capacity() const { return total_size_; }
	const T &Get( int index ) const
	{
#line 458
		GOOGLE_DCHECK_LT( index, size() );
		return elements_[index];
	}
	T *Mutable( int index )
	{
#line 464
		GOOGLE_DCHECK_LT( index, size() );
		return elements_ + index;
	}
	void Set( int index, const T &value )
	{
#line 470
		GOOGLE_DCHECK_LT( index, size() );
		elements_[index] = value;
	}
	void Add( const T &value )
	{
		if ( current_size_ == total_size_ )
			Reserve( total_size_ + 1 );
		elements_[current_size_++] = value;
	}
	T *Add()
	{
		if ( current_size_ == total_size_ )
			Reserve( total_size_ + 1 );
		return &elements_[current_size_++];
	}
	void RemoveLast()
	{
#line 488
		GOOGLE_DCHECK_GT( current_size_, 0 );
		--current_size_;
	}
	void Clear() { current_size_ = 0; }
	void MergeFrom( const RepeatedField &other )
	{
		Reserve( current_size_ + other.current_size_ );
		CopyArray( elements_ + current_size_, other.elements_, other.current_size_ );
		current_size_ += other.current_size_;
	}
	T *mutable_data() { return elements_; }
	const T *data() const { return elements_; }
	void Swap( RepeatedField *other )
	{
		T *elements = elements_;
		int current = current_size_;
		int total = total_size_;
		T initial[kInitialSize];
		MoveArray( initial, initial_space_, kInitialSize );

		elements_ = other->elements_;
		current_size_ = other->current_size_;
		total_size_ = other->total_size_;
		MoveArray( initial_space_, other->initial_space_, kInitialSize );

		other->elements_ = elements;
		other->current_size_ = current;
		other->total_size_ = total;
		MoveArray( other->initial_space_, initial, kInitialSize );
		if ( elements_ == other->initial_space_ )
			elements_ = initial_space_;
		if ( other->elements_ == initial_space_ )
			other->elements_ = other->initial_space_;
	}
	void SwapElements( int a, int b ) { std::swap( elements_[a], elements_[b] ); }
	typedef T *iterator;
	typedef const T *const_iterator;
	iterator begin() { return elements_; }
	const_iterator begin() const { return elements_; }
	iterator end() { return elements_ + current_size_; }
	const_iterator end() const { return elements_ + current_size_; }

	int SpaceUsedExcludingSelf() const
	{
		return elements_ == initial_space_ ? 0 : total_size_ * sizeof( T );
	}
	void Reserve( int newSize )
	{
		if ( total_size_ >= newSize )
			return;
		T *old = elements_;
		total_size_ *= 2;
		if ( total_size_ < newSize )
			total_size_ = newSize;
		elements_ = new T[total_size_];
		MoveArray( elements_, old, current_size_ );
		if ( old != initial_space_ )
			delete[] old;
	}

private:
	static const int kInitialSize = 4;
	T *elements_;
	int current_size_;
	int total_size_;
	T initial_space_[kInitialSize];
	void MoveArray( T *dest, T *src, int n ) { memcpy( dest, src, n * sizeof( T ) ); }
	void CopyArray( T *dest, const T *src, int n ) { memcpy( dest, src, n * sizeof( T ) ); }
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( RepeatedField );
};

namespace internal {

class StringTypeHandlerBase
{
public:
	typedef string Type;
	static string *New();
	static void Delete( string *s );
	static void Clear( string *s ) { s->clear(); }
	static void Merge( const string &from, string *to ) { *to = from; }
};

int StringSpaceUsedExcludingSelf( const string &value );
class StringTypeHandler : public StringTypeHandlerBase
{
public:
	static int SpaceUsed( const string &s ) { return sizeof( s ) + StringSpaceUsedExcludingSelf( s ); }
};

template<class T> class RepeatedPtrIterator;
template<class T> class RepeatedPtrOverPtrsIterator;

class RepeatedPtrFieldBase
{
public:
	RepeatedPtrFieldBase() : elements_( initial_space_ ), current_size_( 0 ),
		allocated_size_( 0 ), total_size_( kInitialSize ) {}
	int size() const { return current_size_; }
	void Reserve( int newSize );
	int Capacity() const { return total_size_; }
	void *const *raw_data() const { return elements_; }
	void **raw_mutable_data() const { return elements_; }
	void Swap( RepeatedPtrFieldBase *other );
	void SwapElements( int a, int b ) { std::swap( elements_[a], elements_[b] ); }
	int ClearedCount() const { return allocated_size_ - current_size_; }

	template<class Handler> void Destroy();

	template<class Handler> const typename Handler::Type &Get( int index ) const
	{
#line 639
		GOOGLE_DCHECK_LT( index, size() );
		return *cast<Handler>( elements_[index] );
	}

	template<class Handler> typename Handler::Type *Mutable( int index )
	{
#line 646
		GOOGLE_DCHECK_LT( index, size() );
		return cast<Handler>( elements_[index] );
	}

	template<class Handler> typename Handler::Type *Add()
	{
		if ( current_size_ < allocated_size_ )
			return cast<Handler>( elements_[current_size_++] );
		if ( allocated_size_ == total_size_ )
			Reserve( total_size_ + 1 );
		++allocated_size_;
		typename Handler::Type *result = Handler::New();
		elements_[current_size_++] = result;
		return result;
	}

	template<class Handler> void RemoveLast()
	{
#line 664
		GOOGLE_DCHECK_GT( current_size_, 0 );
		Handler::Clear( cast<Handler>( elements_[--current_size_] ) );
	}

	template<class Handler> void Clear();

	template<class Handler> void MergeFrom( const RepeatedPtrFieldBase &other )
	{
		Reserve( current_size_ + other.current_size_ );
		for ( int i = 0; i < other.current_size_; ++i )
			Handler::Merge( other.Get<Handler>( i ), Add<Handler>() );
	}

	template<class Handler> int SpaceUsedExcludingSelf() const
	{
		int space = elements_ == initial_space_ ? 0 : total_size_ * sizeof( void * );
		for ( int i = 0; i < allocated_size_; ++i )
			space += Handler::SpaceUsed( *cast<Handler>( elements_[i] ) );
		return space;
	}

	template<class Handler> typename Handler::Type *AddFromCleared()
	{
		if ( current_size_ < allocated_size_ )
			return cast<Handler>( elements_[current_size_++] );
		return NULL;
	}

	template<class Handler> void AddAllocated( typename Handler::Type *value )
	{
		if ( current_size_ == total_size_ )
		{
			Reserve( total_size_ + 1 );
			++allocated_size_;
		}
		else if ( allocated_size_ == total_size_ )
		{
			Handler::Delete( cast<Handler>( elements_[current_size_] ) );
		}
		else if ( current_size_ < allocated_size_ )
		{
			elements_[allocated_size_] = elements_[current_size_];
			++allocated_size_;
		}
		else
		{
			++allocated_size_;
		}
		elements_[current_size_++] = value;
	}

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( RepeatedPtrFieldBase );
	static const int kInitialSize = 4;
	void **elements_;
	int current_size_;
	int allocated_size_;
	int total_size_;
	void *initial_space_[kInitialSize];

	template<class Handler> static typename Handler::Type *cast( void *ptr )
	{
		return static_cast<typename Handler::Type *>( ptr );
	}
};

template<class Handler>
void RepeatedPtrFieldBase::Destroy()
{
	for ( int i = 0; i < allocated_size_; ++i )
		Handler::Delete( cast<Handler>( elements_[i] ) );
	if ( elements_ != initial_space_ )
		delete[] elements_;
}

template<class Handler>
void RepeatedPtrFieldBase::Clear()
{
	for ( int i = 0; i < current_size_; ++i )
		Handler::Clear( cast<Handler>( elements_[i] ) );
	current_size_ = 0;
}

template<class T> class GenericTypeHandler
{
public:
	typedef T Type;
	static T *New() { return new T; }
	static void Delete( T *p ) { delete p; }
	static void Clear( T *p ) { p->Clear(); }
	static void Merge( const T &from, T *to ) { to->MergeFrom( from ); }
	static int SpaceUsed( const T &obj ) { return obj.SpaceUsed(); }
};

}

template<class T>
class RepeatedPtrField : public internal::RepeatedPtrFieldBase
{
	typedef internal::RepeatedPtrFieldBase Base;
	class TypeHandler;
public:
	typedef internal::RepeatedPtrIterator<T> iterator;
	typedef internal::RepeatedPtrIterator<const T> const_iterator;
	typedef internal::RepeatedPtrOverPtrsIterator<T> pointer_iterator;

	RepeatedPtrField() {}
	~RepeatedPtrField();
	int size() const { return Base::size(); }
	const T &Get( int index ) const { return Base::Get<TypeHandler>( index ); }
	T *Mutable( int index ) { return Base::Mutable<TypeHandler>( index ); }
	T *Add() { return Base::Add<TypeHandler>(); }
	void RemoveLast() { Base::RemoveLast<TypeHandler>(); }
	void Clear() { Base::Clear<TypeHandler>(); }
	void MergeFrom( const RepeatedPtrField &other ) { Base::MergeFrom<TypeHandler>( other ); }
	void Reserve( int n ) { Base::Reserve( n ); }
	int Capacity() const { return Base::Capacity(); }
	T **mutable_data() { return reinterpret_cast<T **>( raw_mutable_data() ); }
	const T *const *data() const { return reinterpret_cast<const T *const *>( raw_data() ); }
	void Swap( RepeatedPtrField *other );
	void SwapElements( int a, int b ) { Base::SwapElements( a, b ); }
	iterator begin();
	const_iterator begin() const;
	iterator end();
	const_iterator end() const;
	pointer_iterator pointer_begin();
	pointer_iterator pointer_end();
	int SpaceUsedExcludingSelf() const { return Base::SpaceUsedExcludingSelf<TypeHandler>(); }
	int SpaceUsedByArray() const;
	void AddAllocated( T *value ) { Base::AddAllocated<TypeHandler>( value ); }
	T *ReleaseLast();
	int ClearedCount() const { return Base::ClearedCount(); }
	void AddCleared( T *value );
	T *ReleaseCleared();

private:
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( RepeatedPtrField );
};

template<class T>
class RepeatedPtrField<T>::TypeHandler : public internal::GenericTypeHandler<T> {};

template<>
class RepeatedPtrField<string>::TypeHandler : public internal::StringTypeHandler {};

template<class T>
RepeatedPtrField<T>::~RepeatedPtrField()
{
	Base::Destroy<TypeHandler>();
}

template<class T>
void RepeatedPtrField<T>::Swap( RepeatedPtrField *other )
{
	Base::Swap( other );
}

}
}
#endif
