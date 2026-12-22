#include <google/protobuf/repeated_field.h>

namespace google {
namespace protobuf {
namespace internal {

void RepeatedPtrFieldBase::Reserve( int newSize )
{
	if ( total_size_ >= newSize )
		return;
	void **old = elements_;
	total_size_ = std::max( total_size_ * 2, newSize );
	elements_ = new void *[total_size_];
	memcpy( elements_, old, allocated_size_ * sizeof( void * ) );
	if ( old != initial_space_ )
		delete[] old;
}

void RepeatedPtrFieldBase::Swap( RepeatedPtrFieldBase *other )
{
	void **elements = elements_;
	int current = current_size_;
	int allocated = allocated_size_;
	int total = total_size_;
	void *initial[kInitialSize];
	memcpy( initial, initial_space_, sizeof( initial ) );

	elements_ = other->elements_;
	current_size_ = other->current_size_;
	allocated_size_ = other->allocated_size_;
	total_size_ = other->total_size_;
	memcpy( initial_space_, other->initial_space_, sizeof( initial ) );

	other->elements_ = elements;
	other->current_size_ = current;
	other->allocated_size_ = allocated;
	other->total_size_ = total;
	memcpy( other->initial_space_, initial, sizeof( initial ) );
	if ( elements_ == other->initial_space_ )
		elements_ = initial_space_;
	if ( other->elements_ == initial_space_ )
		other->elements_ = other->initial_space_;
}

string *StringTypeHandlerBase::New()
{
	return new string;
}

void StringTypeHandlerBase::Delete( string *s )
{
	delete s;
}

}
}
}
