#include <google/protobuf/io/coded_stream.h>
#include <google/protobuf/io/zero_copy_stream.h>
#include <algorithm>

namespace google {
namespace protobuf {
namespace io {

namespace {
const int kMaxVarintBytes = 10;
const int kMaxVarint32Bytes = 5;
}

void CodedInputStream::BackUpInputToCurrentPosition()
{
	int backup = BufferSize() + buffer_size_after_limit_ + overflow_bytes_;
	if ( backup > 0 )
	{
		input_->BackUp( backup );
		total_bytes_read_ -= BufferSize() + buffer_size_after_limit_;
		buffer_end_ = buffer_;
		buffer_size_after_limit_ = 0;
		overflow_bytes_ = 0;
	}
}

inline void CodedInputStream::RecomputeBufferLimits()
{
	buffer_end_ += buffer_size_after_limit_;
	int limit = std::min( current_limit_, total_bytes_limit_ );
	if ( total_bytes_read_ > limit )
	{
		buffer_size_after_limit_ = total_bytes_read_ - limit;
		buffer_end_ -= buffer_size_after_limit_;
	}
	else
		buffer_size_after_limit_ = 0;
}

CodedInputStream::Limit CodedInputStream::PushLimit( int byteLimit )
{
	int position = total_bytes_read_ - ( BufferSize() + buffer_size_after_limit_ );
	Limit oldLimit = current_limit_;
	if ( byteLimit >= 0 && byteLimit <= kint32max - position )
		current_limit_ = position + byteLimit;
	else
		current_limit_ = kint32max;
	current_limit_ = std::min( current_limit_, oldLimit );
	RecomputeBufferLimits();
	return oldLimit;
}

void CodedInputStream::PopLimit( Limit limit )
{
	current_limit_ = limit;
	RecomputeBufferLimits();
	legitimate_message_end_ = false;
}

int CodedInputStream::BytesUntilLimit()
{
	if ( current_limit_ == kint32max )
		return -1;
	int position = total_bytes_read_ - ( BufferSize() + buffer_size_after_limit_ );
	return current_limit_ - position;
}

void CodedInputStream::SetTotalBytesLimit( int total, int warning )
{
	int position = total_bytes_read_ - ( BufferSize() + buffer_size_after_limit_ );
	total_bytes_limit_ = std::max( position, total );
	total_bytes_warning_threshold_ = warning;
	RecomputeBufferLimits();
}

void CodedInputStream::PrintTotalBytesLimitError()
{
#line 147 "google/protobuf/io/coded_stream.cc"
	GOOGLE_LOG( ERROR ) << "A protocol message was rejected because it was too big (more than "
		<< total_bytes_limit_ << " bytes).  To increase the limit (or to disable these warnings), see "
		"CodedInputStream::SetTotalBytesLimit() in google/protobuf/io/coded_stream.h.";
}

bool CodedInputStream::Skip( int count )
{
	if ( count < 0 )
		return false;
	int available = BufferSize();
	if ( count <= available )
	{
		Advance( count );
		return true;
	}
	if ( buffer_size_after_limit_ > 0 )
	{
		Advance( available );
		return false;
	}
	count -= available;
	buffer_end_ = buffer_ = NULL;
	int limit = std::min( current_limit_, total_bytes_limit_ );
	int left = limit - total_bytes_read_;
	if ( left < count )
	{
		if ( left > 0 )
		{
			total_bytes_read_ = limit;
			input_->Skip( left );
		}
		return false;
	}
	total_bytes_read_ += count;
	return input_->Skip( count );
}

bool CodedInputStream::GetDirectBufferPointer( const void **data, int *size )
{
	if ( BufferSize() == 0 && !Refresh() )
		return false;
	*data = buffer_;
	*size = BufferSize();
	return true;
}

bool CodedInputStream::ReadRaw( void *data, int size )
{
	int available;
	while ( ( available = BufferSize() ) < size )
	{
		memcpy( data, buffer_, available );
		data = static_cast<uint8 *>( data ) + available;
		size -= available;
		Advance( available );
		if ( !Refresh() )
			return false;
	}
	memcpy( data, buffer_, size );
	Advance( size );
	return true;
}

bool CodedInputStream::ReadString( string *value, int size )
{
	if ( size < 0 )
		return false;
	return InternalReadStringInline( value, size );
}

bool CodedInputStream::ReadStringFallback( string *value, int size )
{
	if ( !value->empty() )
		value->clear();
	int available;
	while ( ( available = BufferSize() ) < size )
	{
		if ( available )
			value->append( reinterpret_cast<const char *>( buffer_ ), available );
		size -= available;
		Advance( available );
		if ( !Refresh() )
			return false;
	}
	value->append( reinterpret_cast<const char *>( buffer_ ), size );
	Advance( size );
	return true;
}

bool CodedInputStream::ReadLittleEndian32Fallback( uint32 *value )
{
	uint8 temp[sizeof( *value )];
	const uint8 *ptr;
	if ( BufferSize() >= sizeof( *value ) )
	{
		ptr = buffer_;
		Advance( sizeof( *value ) );
	}
	else
	{
		if ( !ReadRaw( temp, sizeof( temp ) ) )
			return false;
		ptr = temp;
	}
	ReadLittleEndian32FromArray( ptr, value );
	return true;
}

bool CodedInputStream::ReadLittleEndian64Fallback( uint64 *value )
{
	uint8 temp[sizeof( *value )];
	const uint8 *ptr;
	if ( BufferSize() >= sizeof( *value ) )
	{
		ptr = buffer_;
		Advance( sizeof( *value ) );
	}
	else
	{
		if ( !ReadRaw( temp, sizeof( temp ) ) )
			return false;
		ptr = temp;
	}
	ReadLittleEndian64FromArray( ptr, value );
	return true;
}

bool CodedInputStream::ReadVarint32Slow( uint32 *value )
{
	uint64 n;
	if ( !ReadVarint64Fallback( &n ) )
		return false;
	*value = static_cast<uint32>( n );
	return true;
}

namespace {
inline __attribute__((always_inline)) const uint8 *ReadVarint32FromArray( const uint8 *start, uint32 *value )
{
	const uint8 *p = start;
	uint32 byte = *p++;
	uint32 result = byte & 0x7f;
	if ( !( byte & 0x80 ) ) goto done;
	byte = *p++;
	result |= ( byte & 0x7f ) << 7;
	if ( !( byte & 0x80 ) ) goto done;
	byte = *p++;
	result |= ( byte & 0x7f ) << 14;
	if ( !( byte & 0x80 ) ) goto done;
	byte = *p++;
	result |= ( byte & 0x7f ) << 21;
	if ( !( byte & 0x80 ) ) goto done;
	byte = *p++;
	result |= byte << 28;
	if ( !( byte & 0x80 ) ) goto done;
	for ( int i = 0; i < kMaxVarintBytes - kMaxVarint32Bytes; ++i )
	{
		byte = *p++;
		if ( !( byte & 0x80 ) ) goto done;
	}
	return NULL;

done:
	*value = result;
	return p;
}
}

bool CodedInputStream::ReadVarint32Fallback( uint32 *value )
{
	if ( BufferSize() >= kMaxVarintBytes || ( buffer_end_ > buffer_ && buffer_end_[-1] < 0x80 ) )
	{
		const uint8 *end = ReadVarint32FromArray( buffer_, value );
		if ( !end )
			return false;
		buffer_ = end;
		return true;
	}
	return ReadVarint32Slow( value );
}

uint32 CodedInputStream::ReadTagSlow()
{
	if ( buffer_ == buffer_end_ )
	{
		if ( !Refresh() )
		{
			int position = total_bytes_read_ - buffer_size_after_limit_;
			if ( position >= total_bytes_limit_ )
				legitimate_message_end_ = current_limit_ == total_bytes_limit_;
			else
				legitimate_message_end_ = true;
			return 0;
		}
	}
	uint64 value;
	if ( !ReadVarint64( &value ) )
		return 0;
	return static_cast<uint32>( value );
}

uint32 CodedInputStream::ReadTagFallback()
{
	if ( BufferSize() >= kMaxVarintBytes || ( buffer_end_ > buffer_ && buffer_end_[-1] < 0x80 ) )
	{
		uint32 tag;
		const uint8 *end = ReadVarint32FromArray( buffer_, &tag );
		if ( !end )
			return 0;
		buffer_ = end;
		return tag;
	}
	if ( buffer_ == buffer_end_ && buffer_size_after_limit_ > 0 &&
		total_bytes_read_ - buffer_size_after_limit_ < total_bytes_limit_ )
	{
		legitimate_message_end_ = true;
		return 0;
	}
	return ReadTagSlow();
}

bool CodedInputStream::ReadVarint64Slow( uint64 *value )
{
	uint64 result = 0;
	int count = 0;
	uint32 byte;
	do
	{
		if ( count == kMaxVarintBytes )
			return false;
		while ( buffer_ == buffer_end_ )
		{
			if ( !Refresh() )
				return false;
		}
		byte = *buffer_;
		result |= static_cast<uint64>( byte & 0x7f ) << ( count * 7 );
		Advance( 1 );
		++count;
	} while ( byte & 0x80 );
	*value = result;
	return true;
}

bool CodedInputStream::ReadVarint64Fallback( uint64 *value )
{
	if ( BufferSize() >= kMaxVarintBytes || ( buffer_end_ > buffer_ && buffer_end_[-1] < 0x80 ) )
	{
		const uint8 *p = buffer_;
		uint32 low = 0, middle = 0, high = 0;
		uint32 byte;
		byte = *p++;
		low = byte & 0x7f;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		low |= ( byte & 0x7f ) << 7;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		low |= ( byte & 0x7f ) << 14;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		low |= ( byte & 0x7f ) << 21;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		middle = byte & 0x7f;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		middle |= ( byte & 0x7f ) << 7;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		middle |= ( byte & 0x7f ) << 14;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		middle |= ( byte & 0x7f ) << 21;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		high = byte & 0x7f;
		if ( !( byte & 0x80 ) ) goto done;
		byte = *p++;
		high |= ( byte & 0x7f ) << 7;
		if ( !( byte & 0x80 ) ) goto done;
		return false;
done:
		Advance( p - buffer_ );
		*value = static_cast<uint64>( low ) | ( static_cast<uint64>( middle ) << 28 ) | ( static_cast<uint64>( high ) << 56 );
		return true;
	}
	return ReadVarint64Slow( value );
}

bool CodedInputStream::Refresh()
{
#line 460
	GOOGLE_CHECK_EQ( 0, BufferSize() );
	if ( buffer_size_after_limit_ > 0 || overflow_bytes_ > 0 || total_bytes_read_ == current_limit_ )
	{
		int position = total_bytes_read_ - buffer_size_after_limit_;
		if ( position >= total_bytes_limit_ && total_bytes_limit_ != current_limit_ )
			PrintTotalBytesLimitError();
		return false;
	}

	if ( total_bytes_warning_threshold_ >= 0 && total_bytes_read_ >= total_bytes_warning_threshold_ )
	{
#line 478
		GOOGLE_LOG( WARNING ) << "Reading dangerously large protocol message.  If the message turns out to be larger than "
			<< total_bytes_limit_ << " bytes, parsing will be halted for security reasons.  To increase the limit (or to disable these warnings), see "
			"CodedInputStream::SetTotalBytesLimit() in google/protobuf/io/coded_stream.h.";
		total_bytes_warning_threshold_ = -1;
	}

	const void *data;
	int buffer_size;
	if ( input_->Next( &data, &buffer_size ) )
	{
		buffer_ = static_cast<const uint8 *>( data );
		buffer_end_ = buffer_ + buffer_size;
#line 495
		GOOGLE_CHECK_GE( buffer_size, 0 );
		if ( total_bytes_read_ <= kint32max - buffer_size )
			total_bytes_read_ += buffer_size;
		else
		{
			overflow_bytes_ = total_bytes_read_ - ( kint32max - buffer_size );
			buffer_end_ -= overflow_bytes_;
			total_bytes_read_ = kint32max;
		}
		RecomputeBufferLimits();
		return true;
	}
	buffer_ = NULL;
	buffer_end_ = NULL;
	return false;
}

CodedOutputStream::CodedOutputStream( ZeroCopyOutputStream *output ) :
	output_( output ), buffer_( NULL ), buffer_size_( 0 ), total_bytes_( 0 ), had_error_( false )
{
	Refresh();
	had_error_ = false;
}

CodedOutputStream::~CodedOutputStream()
{
	if ( buffer_size_ > 0 )
		output_->BackUp( buffer_size_ );
}

bool CodedOutputStream::Skip( int count )
{
	if ( count < 0 )
		return false;
	while ( buffer_size_ < count )
	{
		count -= buffer_size_;
		if ( !Refresh() )
			return false;
	}
	Advance( count );
	return true;
}

bool CodedOutputStream::GetDirectBufferPointer( void **data, int *size )
{
	if ( buffer_size_ == 0 && !Refresh() )
		return false;
	*data = buffer_;
	*size = buffer_size_;
	return true;
}

void CodedOutputStream::WriteRaw( const void *data, int size )
{
	while ( buffer_size_ < size )
	{
		memcpy( buffer_, data, buffer_size_ );
		size -= buffer_size_;
		data = static_cast<const uint8 *>( data ) + buffer_size_;
		if ( !Refresh() )
			return;
	}
	memcpy( buffer_, data, size );
	Advance( size );
}

uint8 *CodedOutputStream::WriteRawToArray( const void *data, int size, uint8 *p )
{
	memcpy( p, data, size );
	return p + size;
}

void CodedOutputStream::WriteLittleEndian32( uint32 value )
{
	uint8 temp[sizeof( value )];
	bool direct = buffer_size_ >= sizeof( value );
	uint8 *dest = direct ? buffer_ : temp;
	WriteLittleEndian32ToArray( value, dest );
	if ( direct )
		Advance( sizeof( value ) );
	else
		WriteRaw( temp, sizeof( temp ) );
}

void CodedOutputStream::WriteLittleEndian64( uint64 value )
{
	uint8 temp[sizeof( value )];
	bool direct = buffer_size_ >= sizeof( value );
	uint8 *dest = direct ? buffer_ : temp;
	WriteLittleEndian64ToArray( value, dest );
	if ( direct )
		Advance( sizeof( value ) );
	else
		WriteRaw( temp, sizeof( temp ) );
}

inline __attribute__((always_inline)) uint8 *CodedOutputStream::WriteVarint32FallbackToArrayInline( uint32 value, uint8 *p )
{
	p[0] = value | 0x80;
	if ( value < ( 1u << 7 ) ) goto one;
	p[1] = ( value >> 7 ) | 0x80;
	if ( value < ( 1u << 14 ) ) goto two;
	p[2] = ( value >> 14 ) | 0x80;
	if ( value < ( 1u << 21 ) ) goto three;
	p[3] = ( value >> 21 ) | 0x80;
	if ( value < ( 1u << 28 ) ) goto four;
	p[4] = value >> 28;
	return p + 5;

four:
	p[3] &= 0x7f;
	return p + 4;
three:
	p[2] &= 0x7f;
	return p + 3;
two:
	p[1] &= 0x7f;
	return p + 2;
one:
	p[0] &= 0x7f;
	return p + 1;
}

void CodedOutputStream::WriteVarint32( uint32 value )
{
	if ( buffer_size_ >= kMaxVarint32Bytes )
	{
		uint8 *start = buffer_;
		uint8 *end = WriteVarint32FallbackToArrayInline( value, start );
		int size = end - start;
		Advance( size );
	}
	else
	{
		uint8 temp[kMaxVarint32Bytes];
		int size = 0;
		while ( value > 0x7f )
		{
			temp[size++] = value | 0x80;
			value >>= 7;
		}
		temp[size++] = value & 0x7f;
		WriteRaw( temp, size );
	}
}

uint8 *CodedOutputStream::WriteVarint32FallbackToArray( uint32 value, uint8 *p )
{
	return WriteVarint32FallbackToArrayInline( value, p );
}

inline __attribute__((always_inline)) uint8 *CodedOutputStream::WriteVarint64ToArrayInline( uint64 value, uint8 *p )
{
	uint32 low = static_cast<uint32>( value );
	uint32 middle = static_cast<uint32>( value >> 28 );
	uint32 high = static_cast<uint32>( value >> 56 );
	int size;
	if ( high == 0 )
	{
		if ( middle == 0 )
		{
			if ( low < ( 1u << 14 ) )
			{
				if ( low < ( 1u << 7 ) ) { size = 1; goto one; }
				size = 2;
				goto two;
			}
			if ( low < ( 1u << 21 ) ) { size = 3; goto three; }
			size = 4;
			goto four;
		}
		if ( middle < ( 1u << 14 ) )
		{
			if ( middle < ( 1u << 7 ) ) { size = 5; goto five; }
			size = 6;
			goto six;
		}
		if ( middle < ( 1u << 21 ) ) { size = 7; goto seven; }
		size = 8;
		goto eight;
	}
	if ( high < ( 1u << 7 ) ) { size = 9; goto nine; }
	size = 10;
	goto ten;

	// Inferred unreachable diagnostic. The inlined writer keeps both logging
	// temporaries in its stack frame, with no live call or message literal.
	GOOGLE_LOG( FATAL ) << "Invalid varint size";
ten:
	p[9] = ( high >> 7 ) | 0x80;
nine:
	p[8] = high | 0x80;
eight:
	p[7] = ( middle >> 21 ) | 0x80;
seven:
	p[6] = ( middle >> 14 ) | 0x80;
six:
	p[5] = ( middle >> 7 ) | 0x80;
five:
	p[4] = middle | 0x80;
four:
	p[3] = ( low >> 21 ) | 0x80;
three:
	p[2] = ( low >> 14 ) | 0x80;
two:
	p[1] = ( low >> 7 ) | 0x80;
one:
	p[0] = low | 0x80;
	p[size - 1] &= 0x7f;
	return p + size;
}

void CodedOutputStream::WriteVarint64( uint64 value )
{
	if ( buffer_size_ >= kMaxVarintBytes )
	{
		uint8 *start = buffer_;
		uint8 *end = WriteVarint64ToArrayInline( value, start );
		int size = end - start;
		Advance( size );
	}
	else
	{
		uint8 temp[kMaxVarintBytes];
		int size = 0;
		while ( value > 0x7f )
		{
			temp[size++] = value | 0x80;
			value >>= 7;
		}
		temp[size++] = value & 0x7f;
		WriteRaw( temp, size );
	}
}

uint8 *CodedOutputStream::WriteVarint64ToArray( uint64 value, uint8 *p )
{
	return WriteVarint64ToArrayInline( value, p );
}

bool CodedOutputStream::Refresh()
{
	void *data;
	if ( output_->Next( &data, &buffer_size_ ) )
	{
		buffer_ = static_cast<uint8 *>( data );
		total_bytes_ += buffer_size_;
		return true;
	}
	buffer_ = NULL;
	buffer_size_ = 0;
	had_error_ = true;
	return false;
}

int CodedOutputStream::VarintSize32Fallback( uint32 value )
{
	if ( value < ( 1u << 7 ) ) return 1;
	if ( value < ( 1u << 14 ) ) return 2;
	if ( value < ( 1u << 21 ) ) return 3;
	if ( value < ( 1u << 28 ) ) return 4;
	return 5;
}

int CodedOutputStream::VarintSize64( uint64 value )
{
	if ( value < ( 1ULL << 35 ) )
	{
		if ( value < ( 1ULL << 7 ) ) return 1;
		if ( value < ( 1ULL << 14 ) ) return 2;
		if ( value < ( 1ULL << 21 ) ) return 3;
		if ( value < ( 1ULL << 28 ) ) return 4;
		return 5;
	}
	if ( value < ( 1ULL << 42 ) ) return 6;
	if ( value < ( 1ULL << 49 ) ) return 7;
	if ( value < ( 1ULL << 56 ) ) return 8;
	if ( value < ( 1ULL << 63 ) ) return 9;
	return 10;
}

}
}
}
