#ifndef GOOGLE_PROTOBUF_STUBS_SUBSTITUTE_H
#define GOOGLE_PROTOBUF_STUBS_SUBSTITUTE_H

#include <google/protobuf/stubs/strutil.h>

namespace google {
namespace protobuf {
namespace strings {

namespace internal {
class SubstituteArg
{
public:
	SubstituteArg( const char *s ) : data_( s ), size_( strlen( data_ ) ) {}
	SubstituteArg( const string &s ) : data_( s.data() ), size_( s.size() ) {}
	SubstituteArg() : data_( NULL ), size_( -1 ) {}
	SubstituteArg( int n ) : data_( FastInt32ToBuffer( n, scratch_ ) ), size_( strlen( data_ ) ) {}
	const char *data() const { return data_; }
	int size() const { return size_; }

private:
	const char *data_;
	int size_;
	char scratch_[kFastToBufferSize];
	GOOGLE_DISALLOW_EVIL_CONSTRUCTORS( SubstituteArg );
};
}

string Substitute( const char *format,
	const internal::SubstituteArg &a0 = internal::SubstituteArg(),
	const internal::SubstituteArg &a1 = internal::SubstituteArg(),
	const internal::SubstituteArg &a2 = internal::SubstituteArg(),
	const internal::SubstituteArg &a3 = internal::SubstituteArg(),
	const internal::SubstituteArg &a4 = internal::SubstituteArg(),
	const internal::SubstituteArg &a5 = internal::SubstituteArg(),
	const internal::SubstituteArg &a6 = internal::SubstituteArg(),
	const internal::SubstituteArg &a7 = internal::SubstituteArg(),
	const internal::SubstituteArg &a8 = internal::SubstituteArg(),
	const internal::SubstituteArg &a9 = internal::SubstituteArg() );
void SubstituteAndAppend( string *output, const char *format,
	const internal::SubstituteArg &a0 = internal::SubstituteArg(),
	const internal::SubstituteArg &a1 = internal::SubstituteArg(),
	const internal::SubstituteArg &a2 = internal::SubstituteArg(),
	const internal::SubstituteArg &a3 = internal::SubstituteArg(),
	const internal::SubstituteArg &a4 = internal::SubstituteArg(),
	const internal::SubstituteArg &a5 = internal::SubstituteArg(),
	const internal::SubstituteArg &a6 = internal::SubstituteArg(),
	const internal::SubstituteArg &a7 = internal::SubstituteArg(),
	const internal::SubstituteArg &a8 = internal::SubstituteArg(),
	const internal::SubstituteArg &a9 = internal::SubstituteArg() );

}
}
}
#endif
